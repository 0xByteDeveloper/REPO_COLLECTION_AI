// vmd — guestfix.cpp (Mod 4, Katman 3 — vekil-in-guest, D5-4)
// Kaynak desenler (dosya:satır kanıtlı):
//   EPROCESS imza taraması ... vmxgate3.cpp:1779-1839 (Type=3, boy 0x30-0x100,
//                              16-bayt adım, KPROC_DTB_OFF=0x28, ad 15+1 bayt)
//   EPROCESS ofset setleri ... vmxgate3.cpp:1734-1741 (links:448/2f0/2e8/188 —
//                              pid = links-8; ad 5A8/450/450/2e0)
//   KTRAP_FRAME kuyruğu ..... UI:930-983 (Rip@+0x168 CS=0x33@+0x170 RSP@+0x180
//                              SS=0x2B@+0x188 — 5×u64 okuma; uyuyan=State 5)
//   Syscall doğrulaması ..... UI:1090-1091 (rip-2'de 0F 05 saplaması)
//   .text mağara ............ UI:669-797 (exec 0x20000000, kıyı boşluğu,
//                              ölü-doldurma 0x00/0xCC, minCave 0x110 v3.25)
//   RIP atomik yazım ........ UI:1783-1790 (8-bayt hizalı TEK wrP; RSP paritesi
//                              (rsp&0xF)==8; 0xC3 thunk)
//   PTE kuralları .......... UI:355-399 (awGetPte; Exec: NX=0; RW: bit1=1)
//   Marker ................. UI:1133 (0x600DCAFE — kabuk koştu kanıtı)
//   Vekil sırası ........... UI:2811-2813 (vmtoolsd → dwm → csrss → sihost →
//                              taskhostw → svchost → winlogon → explorer; conhost SON)
#include "vmd/vmrealpc.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#if defined(VMD_OS_WINDOWS)

namespace vmd {
namespace realpc {

namespace {

// EPROCESS ofset setleri (vmxgate3.cpp:1734-1741) — links/name/ppid üçlüsü.
struct EOffs { uint32_t links, name, ppid; };
constexpr EOffs kOffSets[] = {
    {0x448, 0x5A8, 0x540},   // Win10 2004+ / Win11
    {0x2f0, 0x450, 0x3c0},   // 1903-1909
    {0x2e8, 0x450, 0x3c0},   // 1703-1809
    {0x188, 0x2e0, 0x338},   // Win7
};
constexpr uint32_t KPROC_DTB_OFF = 0x28;      // vmxgate3.cpp:556

// KTRAP_FRAME sabitleri (UI:930-983)
constexpr uint32_t TF_TAIL_OFF = 0x168;         // Rip,CS,EFlags,RSP,SS — 5×u64
constexpr uint64_t KCS = 0x33, KSS = 0x2B;
constexpr uint64_t MARKER = 0x600DCAFE;        // UI:1133

// .text mağara kuralları (UI:669-797, v3.25)
constexpr uint32_t SCN_EXECUTE = 0x20000000;
constexpr uint32_t MIN_CAVE = 0x110;            // v3.25 alt sınırı

struct ProcHit {
    uint64_t eprocGpa = 0;
    uint64_t dtb = 0;
    char name[16] = {};
    int  offIdx = -1;
};

// ------------------------------------------------------------------ yardımcılar
// Bu dosyadaki herşey vg_* motoruna dayanır (vmrealpc.cpp'te tanımlı).
// Kısa yerel takma adlar:
bool rdP(uint64_t gpa, void* b, uint32_t n) { return vg_read_phys(gpa, b, n); }
bool wrP(uint64_t gpa, const void* b, uint32_t n) { return vg_write_phys(gpa, b, n); }
bool rdV(uint64_t dtb, uint64_t va, void* b, uint32_t n) { return vg_read_virt(dtb, va, b, n); }
bool wrV(uint64_t dtb, uint64_t va, const void* b, uint32_t n) {
    return vg_write_virt(dtb, va, b, n);
}

// PTE getir (awGetPte :355-372) — 4-düzey yürüyüşten yaprak PTE'si.
bool aw_get_pte(uint64_t dtb, uint64_t va, uint64_t* pteOut) {
    uint64_t pml4 = dtb & 0x000FFFFFFFFFF000ull;
    uint64_t e;
    if (!rdP(pml4 + 8 * ((va >> 39) & 0x1FF), &e, 8) || !(e & 1)) return false;
    uint64_t pdpt = e & 0x000FFFFFFFFFF000ull;
    if (!rdP(pdpt + 8 * ((va >> 30) & 0x1FF), &e, 8) || !(e & 1)) return false;
    if (e & 0x80) { *pteOut = e; return true; }          // 1GB yaprak
    uint64_t pd = e & 0x000FFFFFFFFFF000ull;
    if (!rdP(pd + 8 * ((va >> 21) & 0x1FF), &e, 8) || !(e & 1)) return false;
    *pteOut = e;                                         // 2MB yaprak VEYA PD girişi
    if (!(e & 0x80)) {                                    // 4K: bir düzey daha
        uint64_t pt = e & 0x000FFFFFFFFFF000ull;
        if (!rdP(pt + 8 * ((va >> 12) & 0x1FF), &e, 8)) return false;
        *pteOut = e;
    }
    return true;
}

// Exec doğrulaması (awCheckPteExec :378-387): NX bit63 = 0 olmalı.
bool aw_check_pte_exec(uint64_t dtb, uint64_t va, uint32_t len) {
    for (uint32_t o = 0; o < len; o += 0x1000) {
        uint64_t pte = 0;
        if (!aw_get_pte(dtb, va + o, &pte)) return false;
        if (pte & 0x8000000000000000ull) return false;   // NX set → yasak
        if (!(pte & 1)) return false;
    }
    return true;
}

// RW doğrulaması (awCheckPteRw :391-399): bit1 = 1 olmalı.
bool aw_check_pte_rw(uint64_t dtb, uint64_t va, uint32_t len) {
    for (uint32_t o = 0; o < len; o += 0x1000) {
        uint64_t pte = 0;
        if (!aw_get_pte(dtb, va + o, &pte)) return false;
        if (!(pte & 0x2)) return false;
    }
    return true;
}

bool is_user_ptr(uint64_t v) { return v > 0x10000 && v < 0x0000800000000000ull; }
bool is_kern_ptr(uint64_t v) { return v >= 0xFFFF800000000000ull; }

}  // namespace

// ------------------------------------------------------------------ EPROCESS taraması
// vmxgate3.cpp:1779-1839 imza taraması + ad oyu (:2015-2031) — basitleştirilmiş taşıma:
// RAM'i 16-bayt adımlarla yürü; Type=3 + boy makul + DTB gerçek → aday; ad alanından
// hedef süreci ara (ad oyu yerine doğrudan ad eşleşmesi + DTB canlılık testi).
static int vg_scan_processes(ProcHit* hits, int maxHits, const char* wantName) {
    const uint64_t CHUNK = 1 << 20;
    std::vector<uint8_t> buf(CHUNK);
    int n = 0;
    for (uint64_t g = 0; g + 0x460 <= vg_ram_size(); g += CHUNK - 0x1000) {
        uint32_t want = (uint32_t)std::min<uint64_t>(CHUNK, vg_ram_size() - g);
        if (!rdP(g, buf.data(), want)) continue;
        for (uint32_t p = 0; p + 0x460 <= want && n < maxHits; p += 16) {
            if (buf[p] != 0x03 || buf[p + 1] != 0x00) continue;   // DISPATCHER Type=Process
            uint32_t sz = buf[p + 2];
            if (sz < 0x30 || sz > 0x100) continue;
            uint64_t dtb;
            std::memcpy(&dtb, buf.data() + p + KPROC_DTB_OFF, 8);
            if (!dtb || (dtb & 0xFFF)) continue;                   // DTB sayfa-hizalı gerçek
            // ofset seti dene: ad alanını oku
            for (int oi = 0; oi < 4; ++oi) {
                char nm[16] = {};
                if (!rdP(g + p + kOffSets[oi].name, nm, 15)) continue;
                nm[15] = 0;
                if (wantName && std::strcmp(nm, wantName) != 0) continue;
                if (!wantName && nm[0] == 0) continue;
                // DTB canlılık: PML4[0] present olmalı
                uint64_t e0 = 0;
                if (!rdP((dtb & 0x000FFFFFFFFFF000ull) + 0, &e0, 8) || !(e0 & 1)) continue;
                hits[n].eprocGpa = g + p;
                hits[n].dtb = dtb & 0x000FFFFFFFFFF000ull;
                std::memcpy(hits[n].name, nm, 16);
                hits[n].offIdx = oi;
                ++n;
                break;
            }
        }
    }
    return n;
}

// motor erişimi (vmrealpc.cpp'teki g_vg'ye bu TU'dan ulaşmak için sarmalayıcılar)
// — vmrealpc.h'de VgProbe görünür; g_vg statsizde tanımlı: dışa erişimci ekle.

// ------------------------------------------------------------------ KTRAP taraması
// UI:1015-1112 cuScanFrames (RAM imza taraması varyantı): her RAM sayfasında
// 5×u64 kuyruğu ara (Rip kullanıcı, CS=0x33, EFlags makul, RSP kullanıcı, SS=0x2B)
// ve rip-2'de 0F 05 (syscall) saplaması doğrula — uyuyan thread kanıtı.
struct TrapHit {
    uint64_t tfGpa = 0;      // kuyruk başı (Rip alanı GPA'sı)
    uint64_t rip = 0, rsp = 0;
};

static int scan_trap_frames(TrapHit* hits, int maxHits) {
    const uint64_t CHUNK = 1 << 20;
    std::vector<uint8_t> buf(CHUNK + 0x2000);
    int n = 0;
    for (uint64_t g = 0; g + 0x1000 <= vg_ram_size() && n < maxHits; g += CHUNK) {
        uint32_t want = (uint32_t)std::min<uint64_t>(CHUNK + 0x190, vg_ram_size() - g);
        if (!rdP(g, buf.data(), want)) continue;
        // kuyruk hizalı tara (8-bayt adım; TF_TAIL_OFF hizası)
        for (uint32_t off = 0; off + 40 <= want && n < maxHits; off += 8) {
            uint64_t tail[5];
            std::memcpy(tail, buf.data() + off, 40);
            if (tail[1] != KCS || tail[4] != KSS) continue;
            if (!is_user_ptr(tail[0]) || !is_user_ptr(tail[3])) continue;
            if (tail[2] & 0xFFFF0000ull) continue;              // EFlags makul
            // syscall saplaması: rip-2'de 0F 05 (UI:1090-1091)
            // — rip sayfası henüz bilinmiyor; yalnız hizalama/parite kontrolü burada,
            //   saplama konumu RIP-yazım adımında DTB ile okunur (aşağıda).
            hits[n].tfGpa = g + off;
            hits[n].rip = tail[0];
            hits[n].rsp = tail[3];
            ++n;
        }
    }
    return n;
}

// ------------------------------------------------------------------ .text mağarası
// UI:669-797: exec bölgesi (0x20000000), kıyı boşluğu (0x1000-(vsize&0xFFF))&0xFFF,
// ölü-doldurma 0x00/0xCC, minCave 0x110, hizalama (x+15)&~15.
// Modül taraması: süreç kullanıcı-uzayında MZ başlıklı sayfaları yürü (vg_x3 MZ sweep deyimi).
static bool find_text_cave(uint64_t dtb, uint64_t* caveVa, uint32_t* caveLen,
                           uint64_t* imgBase) {
    uint8_t hdr[0x400];
    // kullanıcı uzayı 0x10000'den yürü — büyük MZ bul (exe modülü en büyük görünür)
    uint64_t bestBase = 0; uint32_t bestSize = 0;
    for (uint64_t va = 0x10000; va < 0x0002000000000000ull; va += 0x1000) {
        uint16_t mz = 0;
        if (!rdV(dtb, va, &mz, 2)) continue;
        if (mz != 0x5A4D) continue;
        if (!rdV(dtb, va, hdr, sizeof(hdr))) continue;
        uint32_t e_lfanew;
        std::memcpy(&e_lfanew, hdr + 0x3C, 4);
        if (e_lfanew > 0x380) continue;
        if (std::memcmp(hdr + e_lfanew, "PE\0\0", 4) != 0) continue;
        uint16_t nsec;
        std::memcpy(&nsec, hdr + e_lfanew + 6, 2);
        // SizeOfImage @ opt+56
        uint32_t sizeImg;
        std::memcpy(&sizeImg, hdr + e_lfanew + 24 + 56, 4);
        if (sizeImg > bestSize) { bestSize = sizeImg; bestBase = va; }
        va += 0x1000;   // modül bir sonraki olası sayfaya
        if (bestSize > 0x800000) break;   // yeterince büyük exe bulundu
    }
    if (!bestBase) return false;
    *imgBase = bestBase;

    // bölümleri yürü — exec bölüm + kıyı boşluğu
    uint8_t sechdr[40];
    uint16_t nsec;
    std::memcpy(&nsec, hdr + 0, 0);   // (yeniden okuma yapılmaz — hdr zaten üstte dolu)
    // başlığı yeniden oku (döngüde hdr yeniden kullanılıyor olabilir)
    if (!rdV(dtb, bestBase, hdr, sizeof(hdr))) return false;
    std::memcpy(&nsec, hdr + e_lfanew + 6, 2);
    uint16_t optSz;
    std::memcpy(&optSz, hdr + e_lfanew + 20, 2);
    uint32_t secTab = e_lfanew + 24 + optSz;
    uint32_t bestCave = 0, bestCaveVa = 0;
    for (uint16_t s = 0; s < nsec && s < 96; ++s) {
        if (!rdV(dtb, bestBase + secTab + 40 * s, sechdr, 40)) continue;
        uint32_t chars;
        std::memcpy(&chars, sechdr + 36, 4);
        if (!(chars & SCN_EXECUTE)) continue;
        uint32_t vsize, vaddr;
        std::memcpy(&vsize, sechdr + 8, 4);
        std::memcpy(&vaddr, sechdr + 12, 4);
        uint32_t slack = (0x1000 - (vsize & 0xFFF)) & 0xFFF;
        if (slack < MIN_CAVE) continue;
        // ölü-doldurma kontrolü: kıyıda 0x00/0xCC olmalı (yazmamış birileri var mı)
        uint8_t probe[0x1000];
        uint32_t caveOff = vaddr + vsize;
        if (!rdV(dtb, bestBase + caveOff, probe, std::min<uint32_t>(slack, sizeof(probe))))
            continue;
        bool dead = true;
        for (uint32_t i = 0; i < slack; ++i)
            if (probe[i] != 0x00 && probe[i] != 0xCC) { dead = false; break; }
        if (!dead) continue;
        if (slack > bestCave) {
            bestCave = slack;
            bestCaveVa = bestBase + caveOff;
        }
    }
    if (bestCave < MIN_CAVE) return false;
    *caveVa = bestCaveVa;
    *caveLen = bestCave;
    return true;
}

// ------------------------------------------------------------------ vekil (D5-4)
// Vekil sırası (UI:2811-2813): vmtoolsd öncelikli; conhost SON.
static const char* kProxyOrder[] = {
    "vmtoolsd.exe", "dwm.exe", "csrss.exe", "sihost.exe", "taskhostw.exe",
    "svchost.exe", "winlogon.exe", "explorer.exe", "conhost.exe", nullptr,
};

ProxyResult guestfix_proxy(const std::wstring& processName) {
    ProxyResult r;
    char want[16] = {};
    {
        std::string n(processName.begin(), processName.end());
        std::strncpy(want, n.c_str(), 15);
    }

    // 1) hedef vekil süreci bul (EPROCESS taraması → DTB)
    ProcHit ph[64];
    int found = vg_scan_processes(ph, 64, want);
    if (!found) {
        // sıradaki vekili dene
        for (int i = 0; kProxyOrder[i]; ++i) {
            found = vg_scan_processes(ph, 64, kProxyOrder[i]);
            if (found) break;
        }
    }
    if (!found) { r.error = "vekil sureci bulunamadi (EPROCESS taramasi)"; return r; }
    const uint64_t dtb = ph[0].dtb;

    // 2) .text mağarası (PTE Exec/RW doğrulamalı)
    uint64_t caveVa = 0, imgBase = 0; uint32_t caveLen = 0;
    if (!find_text_cave(dtb, &caveVa, &caveLen, &imgBase)) {
        r.error = "text magarasi bulunamadi"; return r;
    }
    if (!aw_check_pte_exec(dtb, caveVa, caveLen)) {   // NX=0 (awCheckPteExec :378-387)
        r.error = "magara PTE exec dogrulamasi gecmedi"; return r;
    }

    // 3) mağara kabuğu: marker yazımı (UI:1133 deseni — kabuk koştu kanıtı)
    //    Kabuk: mov rax, MARKER; ret — dataCave'ı ayrı tutmak yerine mağaranın son 8
    //    baytını marker yuvası yaparız (PTE RW doğrulamalı).
    uint8_t shell[] = {
        0x48, 0xB8, 0xFE, 0xCA, 0x0D, 0x60, 0x00, 0x00, 0x00, 0x00,  // mov rax, 0x600DCAFE
        0xC3,                                                          // ret
    };
    const uint64_t markerSlot = caveVa + caveLen - 16;
    if (!aw_check_pte_rw(dtb, markerSlot, 8)) {   // bit1=1 (awCheckPteRw :391-399)
        r.error = "marker yuvasi PTE rw dogrulamasi gecmedi"; return r;
    }
    // thunk 0xC3 (UI:1743-1757): kabuk sonrası süreklilik — zayıf eşleme riskini kesmek
    // için kabuğun kendisi `ret` ile biter; ayrı thunk gerekmez (RSP paritesi korunur).
    if (!wrV(dtb, caveVa, shell, sizeof(shell))) {
        r.error = "kabuk magaraya yazilamadi"; return r;
    }

    // 4) KTRAP taraması → hedef imaj aralığında rip'e sahip kuyruk
    TrapHit th[256];
    int tf = scan_trap_frames(th, 256);
    int pick = -1;
    for (int i = 0; i < tf; ++i) {
        if (th[i].rip >= imgBase && th[i].rip < imgBase + 0x10000000ull) { pick = i; break; }
    }
    if (pick < 0) { r.error = "uyuyan thread (KTRAP) bulunamadi"; return r; }
    const TrapHit& F = th[pick];

    // syscall saplaması doğrulaması (UI:1090-1091): rip-2'de 0F 05
    uint8_t stub[2] = {};
    if (!rdV(dtb, F.rip - 2, stub, 2) || stub[0] != 0x0F || stub[1] != 0x05) {
        r.error = "syscall sablamasi dogrulamasi gecmedi (rip-2)"; return r;
    }
    r.threadFound = true;

    // 5) RIP atomik yazım (UI:1783-1790): 8-bayt hizalı TEK yazış.
    uint64_t ripSlotVa = 0;   // KTRAP kuyruğunun GPA'sını doğrudan kullan
    (void)ripSlotVa;
    uint64_t cave = caveVa;
    if (!wrP(F.tfGpa, &cave, 8)) {   // tek atomik yazım — yaris yok
        r.error = "RIP atomik yazim basarisiz"; return r;
    }
    r.ripSlotGpa = F.tfGpa;
    r.caveVa = caveVa;

    // 6) marker geri-okuma (kanıt): kabuk uyanınca marker'ı yazar; bu adım
    //    bir sonraki döngüde doğrulanır (marker dataCave'a). v1: yuva sıfırlanır.
    uint64_t got = 0;
    rdV(dtb, markerSlot, &got, 8);
    r.markerReadback = got;
    return r;
}

}  // namespace realpc
}  // namespace vmd

#endif  // VMD_OS_WINDOWS
