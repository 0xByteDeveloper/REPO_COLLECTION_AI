// vmd — shellrun.cpp (Mod 4, D11-a — kabuk koşum provası: katı mini-x64 yorumlayıcı)
// Görev: "kabuğun canlı-VM doğrulaması (vmtoolsd vekilinde koşum)". Vekil koşum
// provası: RIP-hijack'ten (KTRAP_FRAME+0x168'e mağara VA'sı yazımı) uyanan
// vmtoolsd thread'inin yerine geçen KOMUT-SEVİYESİ yürütme — shellbuild.cpp'in
// kapalı yönerge setini TAM yürütür; beyaz liste dışı tek bayt = prova hatası.
//
// Yürütme modeli (UI:1783-1790 akışına uygun):
//   RIP  = CAVE_VA (.text sonu mağara — PTE Exec doğrulamasından geçen)
//   RSP  = KTRAP kullanıcı yığını; (rsp&0xF)==8 parite deyimi
//   [RSP]= özgün çağıranın dönüş adresi (kesilen Nt* çağrısının yığını)
//   kabuk: NtOpenKey → NtSetValueKey(REG_SZ) → NtClose → ret (özgün dönüşe)
//
// Sahte NT çekirdeği: syscall (0F 05) yakalanır; r10/rdx/r8/r9/[rsp+0x28]/[rsp+0x30]
// argümanları Windows x64 syscall ABI'sinden okunur (mov r10,rcx deseni). SSN'ler
// prova çağıranından alınır — kabuğa gömülüyle eşleşmezse "BILINMEYEN SSN" hatası.
//
// Kanıt çıktısı: çağrı sırası (open→svk→close) + UTF-16'dan çözülen yol/değer/veri +
// hKullanıcı yaşam döngüsü + ret = özgün dönüş adresi + yığın paritesi + rbx/rbp
// korunumu. Linux'ta ve MSVC CI'de koşar (tam taşınabilir — nesnesiz SEH yok).
#include "vmd/vmrealpc.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace vmd {
namespace realpc {

namespace {

// ------------------------------------------------------------------ sahte bellek
// İki bölge: mağara görüntüsü (kabuk baytları — RIP-göreli veri burada) ve kullanıcı
// yığını. Bölge dışı erişim = prova hatası (katı bellek modeli).
constexpr uint64_t CAVE_VA      = 0x0000000140003A00ull;   // .text sonu mağara (tipik)
constexpr uint64_t STACK_BASE   = 0x0000000000100000ull;
constexpr uint32_t STACK_BYTES  = 0x8000;
constexpr uint64_t RSP_ENTRY    = STACK_BASE + 0x7008;    // (x&0xF)==8 parite deyimi
constexpr uint64_t ORIGINAL_RET = 0x0000000140001234ull;   // özgün çağıran dönüşü
constexpr uint64_t RBX_MAGIC    = 0xDEAD0001ull, RBP_MAGIC = 0xDEAD0002ull;
constexpr uint64_t MOCK_HANDLE  = 0x00DE0001ull;           // sahte çekirdek kullanıcı
constexpr uint64_t MAX_STEPS    = 4096;

struct SimMem {
    uint64_t caveVa = 0, stackBase = 0;
    std::vector<uint8_t> image, stack;
    bool rd(uint64_t va, void* out, uint32_t n) const {
        if (va >= caveVa && va + n >= va && va + n <= caveVa + image.size()) {
            std::memcpy(out, image.data() + (size_t)(va - caveVa), n);
            return true;
        }
        if (va >= stackBase && va + n >= va && va + n <= stackBase + stack.size()) {
            std::memcpy(out, stack.data() + (size_t)(va - stackBase), n);
            return true;
        }
        return false;
    }
    bool wr(uint64_t va, const void* in, uint32_t n) {
        if (va >= stackBase && va + n >= va && va + n <= stackBase + stack.size()) {
            std::memcpy(stack.data() + (size_t)(va - stackBase), in, n);
            return true;
        }
        if (va >= caveVa && va + n >= va && va + n <= caveVa + image.size()) {
            std::memcpy(image.data() + (size_t)(va - caveVa), in, n);
            return true;
        }
        return false;
    }
    bool in_image(uint64_t va) const {
        return va >= caveVa && va < caveVa + image.size();
    }
};

// x64 kayıt kodlama sırası: 0=rax 1=rcx 2=rdx 3=rbx 4=rsp 5=rbp 6=rsi 7=rdi 8..15=r8..r15
struct Cpu {
    uint64_t r[16] = {0};
    uint64_t rip = 0;
    bool sf = false;      // test eax,eax sonucu işaret bayrağı
};

// UTF-16LE bayt dizisinden dar dizeye (ASCII aralığı; kalan '?')
void u16_to_narrow(const uint8_t* p, uint32_t bytes, char* out, size_t outCap) {
    size_t k = 0;
    for (uint32_t i = 0; i + 1 < bytes && k + 1 < outCap; i += 2) {
        uint16_t ch = (uint16_t)(p[i] | ((uint16_t)p[i + 1] << 8));
        if (ch == 0) break;
        out[k++] = (ch < 0x80) ? (char)ch : '?';
    }
    out[k] = 0;
}

enum class Step { Ok, Ret, Err };

// hata kayıtları (rapora yaz)
void fail_mem(ShellRunReport& rep) {
    std::snprintf(rep.error, sizeof(rep.error), "bellek erisimi reddedildi (bolge disi)");
}
void fail_unknown(ShellRunReport& rep, const uint8_t* img, size_t n) {
    std::snprintf(rep.error, sizeof(rep.error), "BILINMEYEN YONERGE: %02X %02X %02X ...",
                  n > 0 ? img[0] : 0, n > 1 ? img[1] : 0, n > 2 ? img[2] : 0);
}

// ------------------------------------------------------------------ sahte NT çekirdeği
struct MockNt {
    bool     openFails = false;    // NtOpenKey hatası senaryosu (0xC0000034)
    uint64_t handle = 0;           // verilen kullanıcı
};

// syscall anı: r10=arg1, rdx=arg2, r8=arg3, r9=arg4, [rsp+0x28]=arg5, [rsp+0x30]=arg6
// (Windows x64 syscall ABI — kabuk `mov r10,rcx` ile bu şekli kurar.)
static bool mock_syscall(SimMem& m, Cpu& c, uint32_t ssnOpen, uint32_t ssnSvk,
                         uint32_t ssnClose, MockNt& nt, ShellRunReport& rep) {
    const uint32_t ssn = (uint32_t)c.r[0];   // rax = SSN
    const uint64_t a1 = c.r[1];              // rcx (mov r10,rcx ile r10'ya kopyalanmış)
    const uint64_t r10 = c.r[10];
    ShellRunCall* rec = nullptr;
    if (rep.nCalls >= (int)(sizeof(rep.calls) / sizeof(rep.calls[0]))) {
        std::snprintf(rep.error, sizeof(rep.error), "cagri kaydi tasti");
        return false;
    }
    rec = &rep.calls[rep.nCalls];

    if (ssn == ssnOpen && ssnOpen != 0) {
        // NtOpenKey(PHANDLE out[arg1=r10], ACCESS_MASK desired[arg2=rdx],
        //           OBJECT_ATTRIBUTES* oa[arg3=r8])
        rec->ssn = ssn;
        std::snprintf(rec->name, sizeof(rec->name), "NtOpenKey");
        rec->arg1 = a1; rec->arg2 = c.r[2];
        // OBJECT_ATTRIBUTES @ r8: Length@+0 Root@+8 ObjectName*@+0x10 Attr@+0x18
        const uint64_t oaPtr = c.r[8];
        uint32_t oaLen = 0; uint64_t namePtr = 0;
        #ifdef VMD_SHELLRUN_DEBUG
        {
            std::fprintf(stderr, "[dbg] NtOpenKey: rax=%llX rcx=%llX rdx=%llX r8=%llX r10=%llX rsp=%llX\n",
                         (unsigned long long)c.r[0], (unsigned long long)c.r[1],
                         (unsigned long long)c.r[2], (unsigned long long)c.r[8],
                         (unsigned long long)c.r[10], (unsigned long long)c.r[4]);
        }
        #endif
        if (!m.rd(oaPtr, &oaLen, 4) || oaLen != 48) {
            std::snprintf(rep.error, sizeof(rep.error), "NtOpenKey: OA.Length != 48");
            #ifdef VMD_SHELLRUN_DEBUG
            std::fprintf(stderr, "[dbg] OA read fail: ptr=%llX len=%u\n",
                          (unsigned long long)oaPtr, oaLen);
            #endif
            return false;
        }
        if (!m.rd(oaPtr + 0x10, &namePtr, 8) || !namePtr) {
            std::snprintf(rep.error, sizeof(rep.error), "NtOpenKey: OA.ObjectName bos");
            return false;
        }
        // UNICODE_STRING @ namePtr: Length@+0 (u16) Max@+2 Buffer@+8
        uint16_t usLen = 0; uint64_t buf = 0;
        if (!m.rd(namePtr, &usLen, 2)) {
            std::snprintf(rep.error, sizeof(rep.error), "NtOpenKey: US.Length okunamadi");
            return false;
        }
        if (!m.rd(namePtr + 8, &buf, 8) || !buf) {
            std::snprintf(rep.error, sizeof(rep.error), "NtOpenKey: US.Buffer bos");
            return false;
        }
        uint8_t raw[192] = {};
        if (usLen > sizeof(raw)) usLen = sizeof(raw) & ~1u;
        if (!m.rd(buf, raw, usLen)) {
            std::snprintf(rep.error, sizeof(rep.error), "NtOpenKey: yol okunamadi");
            return false;
        }
        u16_to_narrow(raw, usLen, rec->keyPath, sizeof(rec->keyPath));
        rep.nCalls++;
        if (nt.openFails) { c.r[0] = 0xC0000034ull; return true; }   // OBJECT_NAME_NOT_FOUND
        if (!m.wr(r10, &MOCK_HANDLE, 8)) {
            std::snprintf(rep.error, sizeof(rep.error), "NtOpenKey: hKey yazilamadi");
            return false;
        }
        nt.handle = MOCK_HANDLE;
        c.r[0] = 0;                                                  // STATUS_SUCCESS
        return true;
    }
    if (ssn == ssnSvk && ssnSvk != 0) {
        // NtSetValueKey(hKey, UNICODE_STRING* name, TitleIndex, Type, Data, Size)
        if (r10 != nt.handle) {
            std::snprintf(rep.error, sizeof(rep.error), "NtSetValueKey: hKey eslesmiyor");
            return false;
        }
        rec->ssn = ssn;
        std::snprintf(rec->name, sizeof(rec->name), "NtSetValueKey");
        rec->arg1 = a1; rec->arg2 = c.r[2];
        uint16_t usLen = 0; uint64_t buf = 0;
        if (!m.rd(c.r[2], &usLen, 2)) {
            std::snprintf(rep.error, sizeof(rep.error), "NtSetValueKey: US.Length okunamadi");
            return false;
        }
        if (!m.rd(c.r[2] + 8, &buf, 8) || !buf) {
            std::snprintf(rep.error, sizeof(rep.error), "NtSetValueKey: US.Buffer bos");
            return false;
        }
        uint8_t raw[128] = {};
        if (usLen > sizeof(raw)) usLen = sizeof(raw) & ~1u;
        if (!m.rd(buf, raw, usLen)) {
            std::snprintf(rep.error, sizeof(rep.error), "NtSetValueKey: deger adi okunamadi");
            return false;
        }
        u16_to_narrow(raw, usLen, rec->valueName, sizeof(rec->valueName));
        // arg5/arg6: [rsp+0x28] veri işaretçisi, [rsp+0x30] uzunluk
        uint64_t dataPtr = 0, dataLen = 0;
        if (!m.rd(c.r[4] + 0x28, &dataPtr, 8) || !dataPtr) {
            std::snprintf(rep.error, sizeof(rep.error), "NtSetValueKey: arg5 yok");
            return false;
        }
        if (!m.rd(c.r[4] + 0x30, &dataLen, 8) || !dataLen) {
            std::snprintf(rep.error, sizeof(rep.error), "NtSetValueKey: arg6 yok");
            return false;
        }
        uint8_t draw[192] = {};
        if (dataLen > sizeof(draw)) dataLen = sizeof(draw) & ~1ull;
        if (!m.rd(dataPtr, draw, (uint32_t)dataLen)) {
            std::snprintf(rep.error, sizeof(rep.error), "NtSetValueKey: veri okunamadi");
            return false;
        }
        u16_to_narrow(draw, (uint32_t)dataLen, rec->valueData, sizeof(rec->valueData));
        rec->arg5 = dataPtr; rec->arg6 = dataLen;
        rep.valueType = (uint32_t)c.r[9];   // r9 = Type (REG_SZ(1) beklenir)
        rep.nCalls++;
        c.r[0] = 0;
        return true;
    }
    if (ssn == ssnClose && ssnClose != 0) {
        // NtClose(hKey)
        if (r10 != nt.handle) {
            std::snprintf(rep.error, sizeof(rep.error), "NtClose: hKey eslesmiyor");
            return false;
        }
        rec->ssn = ssn;
        std::snprintf(rec->name, sizeof(rec->name), "NtClose");
        rec->arg1 = a1;
        rep.nCalls++;
        c.r[0] = 0;
        return true;
    }
    std::snprintf(rep.error, sizeof(rep.error), "BILINMEYEN SSN 0x%X", ssn);
    return false;
}

// ------------------------------------------------------------------ çözümleyici
// Tek yönerge çözümle-yürüt. Beyaz liste: shellbuild.cpp yayıcısının ürettiği
// formlar. Bilinmeyen opcode/modrm/sib = katı hata (yalancı yönerge yakalanır).
static Step exec_one(SimMem& m, Cpu& c, MockNt& nt, ShellRunReport& rep,
                     uint32_t ssnOpen, uint32_t ssnSvk, uint32_t ssnClose) {
    if (!m.in_image(c.rip)) {
        std::snprintf(rep.error, sizeof(rep.error), "RIP magara disinda (%llX)",
                      (unsigned long long)c.rip);
        return Step::Err;
    }
    #ifdef VMD_SHELLRUN_DEBUG
    std::fprintf(stderr, "[trace] rip=%llX off=%llu op=%02X %02X %02X rsp=%llX\n",
                 (unsigned long long)c.rip,
                 (unsigned long long)(c.rip - m.caveVa),
                 (unsigned)(m.image[(size_t)(c.rip - m.caveVa)]),
                 (unsigned)(m.image.size() > (size_t)(c.rip - m.caveVa) + 1 ?
                            m.image[(size_t)(c.rip - m.caveVa) + 1] : 0),
                 (unsigned)(m.image.size() > (size_t)(c.rip - m.caveVa) + 2 ?
                            m.image[(size_t)(c.rip - m.caveVa) + 2] : 0),
                 (unsigned long long)c.r[4]);
    #endif
    const uint8_t* img = m.image.data() + (size_t)(c.rip - m.caveVa);
    const size_t cap = m.image.size() - (size_t)(c.rip - m.caveVa);
    auto need = [&](size_t n) { return cap >= n; };

    auto push64 = [&](uint64_t v) -> bool {
        c.r[4] -= 8;
        return m.wr(c.r[4], &v, 8);
    };
    auto pop64 = [&](uint64_t* v) -> bool {
        if (!m.rd(c.r[4], v, 8)) return false;
        c.r[4] += 8;
        return true;
    };

    const uint8_t op = img[0];
    switch (op) {
    case 0x53:   // push rbx
        if (!push64(c.r[3])) { fail_mem(rep); return Step::Err; }
        c.rip += 1; return Step::Ok;
    case 0x55:   // push rbp
        if (!push64(c.r[5])) { fail_mem(rep); return Step::Err; }
        c.rip += 1; return Step::Ok;
    case 0x5B: { // pop rbx
        uint64_t v;
        if (!pop64(&v)) { fail_mem(rep); return Step::Err; }
        c.r[3] = v; c.rip += 1; return Step::Ok;
    }
    case 0x5D: { // pop rbp
        uint64_t v;
        if (!pop64(&v)) { fail_mem(rep); return Step::Err; }
        c.r[5] = v; c.rip += 1; return Step::Ok;
    }
    case 0xC3: { // ret → özgün çağıranın dönüş adresi
        uint64_t dst;
        if (!pop64(&dst)) { fail_mem(rep); return Step::Err; }
        rep.retTo = dst;
        return Step::Ret;
    }
    case 0x0F:  // syscall (0F 05) | js rel32 (0F 88 — D12 uzun-menzil hata dalı)
        if (need(2) && img[1] == 0x05) {
            rep.nSyscall++;
            if (!mock_syscall(m, c, ssnOpen, ssnSvk, ssnClose, nt, rep)) return Step::Err;
            c.rip += 2;
            return Step::Ok;
        }
        if (need(6) && img[1] == 0x88) {      // js rel32 (SF set → dallan)
            int32_t d;
            std::memcpy(&d, img + 2, 4);
            c.rip += c.sf ? (6 + (int64_t)d) : 6;
            return Step::Ok;
        }
        fail_unknown(rep, img, 2);
        return Step::Err;
    case 0x85:  // test eax, eax → sf
        if (!need(2) || img[1] != 0xC0) { fail_unknown(rep, img, 2); return Step::Err; }
        c.sf = ((int32_t)(uint32_t)c.r[0]) < 0;   // NTSTATUS hata kodu → js alınır
        c.rip += 2;
        return Step::Ok;
    case 0x7C:  // js rel8 (NtOpenKey hatası → epilogue)
        if (!need(2)) { fail_unknown(rep, img, 2); return Step::Err; }
        if (c.sf) c.rip += 2 + (int8_t)img[1];
        else c.rip += 2;
        return Step::Ok;
    case 0xB8:  // mov eax, imm32
        if (!need(5)) { fail_mem(rep); return Step::Err; }
        { uint32_t v; std::memcpy(&v, img + 1, 4); c.r[0] = v; }
        c.rip += 5;
        return Step::Ok;
    case 0xBA:  // mov edx, imm32
        if (!need(5)) { fail_mem(rep); return Step::Err; }
        { uint32_t v; std::memcpy(&v, img + 1, 4); c.r[2] = v; }
        c.rip += 5;
        return Step::Ok;
    case 0x66:  // mov [rsp+d8], ax — 5 bayt: 66 89 44 24 d8
        if (!need(5) || img[1] != 0x89 || img[2] != 0x44 || img[3] != 0x24) {
            fail_unknown(rep, img, 5); return Step::Err;
        }
        { uint16_t ax = (uint16_t)c.r[0];
          if (!m.wr(c.r[4] + (int8_t)img[4], &ax, 2)) { fail_mem(rep); return Step::Err; } }
        c.rip += 5;
        return Step::Ok;
    case 0xC7:  // mov dword [rsp+d8], imm32
        if (!need(8) || img[1] != 0x44 || img[2] != 0x24) {
            fail_unknown(rep, img, 8); return Step::Err;
        }
        { uint32_t v; std::memcpy(&v, img + 4, 4);
          if (!m.wr(c.r[4] + (int8_t)img[3], &v, 4)) { fail_mem(rep); return Step::Err; } }
        c.rip += 8;
        return Step::Ok;
    default: break;
    }

    // ---- REX önekli formlar (0x40-0x4F)
    if ((op & 0xF0) == 0x40 && need(2)) {
        const uint8_t rex = op, op2 = img[1];
        // REX bitleri: W=0x8 (64-bit) · R=0x4 (ModRM.reg uzantısı!) · X=0x2 (SIB
        // indeks) · B=0x1 (RM/SIB taban). D11-a düzeltmesi: R bit2'dir — bit1 X'tir.
        const bool W = (rex & 0x8) != 0, R = (rex & 0x4) != 0, B = (rex & 0x1) != 0;
        #ifdef VMD_SHELLRUN_DEBUG
        std::fprintf(stderr, "[rex] rex=%02X op2=%02X W=%d R=%d B=%d\n",
                     (unsigned)rex, (unsigned)op2, W ? 1 : 0, R ? 1 : 0, B ? 1 : 0);
        #endif
        if (op2 == 0x83) {                        // sub/add rsp, imm8 (İŞARET-uzatılmış)
            if (!need(4) || (img[2] != 0xEC && img[2] != 0xC4)) {
                fail_unknown(rep, img, 4); return Step::Err;
            }
            const int8_t v = (int8_t)img[3];
            c.r[4] = (img[2] == 0xEC) ? (c.r[4] - (uint64_t)(int64_t)v)
                                      : (c.r[4] + (uint64_t)(int64_t)v);
            c.rip += 4;
            return Step::Ok;
        }
        if (op2 == 0x81) {                        // sub/add rsp, imm32 — 7 bayt
            if (!need(7) || (img[2] != 0xEC && img[2] != 0xC4)) {
                fail_unknown(rep, img, 7); return Step::Err;
            }
            int32_t v; std::memcpy(&v, img + 3, 4);
            c.r[4] = (img[2] == 0xEC) ? (c.r[4] - (uint64_t)(int64_t)v)
                                      : (c.r[4] + (uint64_t)(int64_t)v);
            c.rip += 7;
            return Step::Ok;
        }
        if (op2 == 0x8D) {                        // lea
            if (!need(3)) { fail_mem(rep); return Step::Err; }
            const uint8_t modrm = img[2];
            if (modrm == 0x05 && !R && W) {      // lea rax, [rip+disp32] — 7 bayt
                if (!need(7)) { fail_mem(rep); return Step::Err; }
                int32_t d; std::memcpy(&d, img + 3, 4);
                c.r[0] = c.rip + 7 + d;          // RIP-göreli: yönerge başından
                c.rip += 7;
                return Step::Ok;
            }
            if ((modrm & 0xC7) == 0x44) {        // lea reg, [rsp+d8] — 5 bayt
                if (!need(5) || img[3] != 0x24) { fail_unknown(rep, img, 5); return Step::Err; }
                const uint8_t reg = ((modrm >> 3) & 7) | (R ? 8u : 0u);
                c.r[reg] = c.r[4] + (int8_t)img[4];
                c.rip += 5;
                return Step::Ok;
            }
            fail_unknown(rep, img, 6);
            return Step::Err;
        }
        if (op2 == 0x89 && need(3)) {            // mov [rsp+d8], reg — 5 bayt
            const uint8_t modrm = img[2];
            if ((modrm & 0xC7) == 0x44 && need(5) && img[3] == 0x24) {
                const uint8_t reg = ((modrm >> 3) & 7) | (R ? 8u : 0u);
                uint64_t v = c.r[reg];
                if (!m.wr(c.r[4] + (int8_t)img[4], &v, W ? 8 : 4)) {
                    fail_mem(rep); return Step::Err;
                }
                c.rip += 5;
                return Step::Ok;
            }
            fail_unknown(rep, img, 5);
            return Step::Err;
        }
        if (op2 == 0x8B && need(3)) {             // mov reg,[rsp+d8](5 bayt) | reg,reg(3)
            const uint8_t modrm = img[2];
            if ((modrm & 0xC0) == 0xC0) {         // reg←reg (4C 8B D1: r10←rcx)
                const uint8_t dst = ((modrm >> 3) & 7) | (R ? 8u : 0u);
                const uint8_t src = (modrm & 7) | (B ? 8u : 0u);
                c.r[dst] = c.r[src];
                c.rip += 3;
                return Step::Ok;
            }
            if ((modrm & 0xC7) == 0x44 && need(5) && img[3] == 0x24) {
                const uint8_t reg = ((modrm >> 3) & 7) | (R ? 8u : 0u);
                uint64_t v = 0;
                if (!m.rd(c.r[4] + (int8_t)img[4], &v, W ? 8 : 4)) {
                    fail_mem(rep); return Step::Err;
                }
                c.r[reg] = v;
                c.rip += 5;
                return Step::Ok;
            }
            fail_unknown(rep, img, 5);
            return Step::Err;
        }
        if (op2 == 0xC7 && need(3)) {             // mov [rsp+d8], imm32/64 — 9 bayt
            const uint8_t modrm = img[2];
            if ((modrm & 0xC7) == 0x44 && need(9) && img[3] == 0x24) {
                int32_t v; std::memcpy(&v, img + 5, 4);   // imm32 @ +5 (disp8 @ +4)
                if (W) {                           // qword, işaret-uzatılmış imm32
                    uint64_t q = (uint64_t)(int64_t)v;
                    if (!m.wr(c.r[4] + (int8_t)img[4], &q, 8)) { fail_mem(rep); return Step::Err; }
                } else {
                    if (!m.wr(c.r[4] + (int8_t)img[4], &v, 4)) { fail_mem(rep); return Step::Err; }
                }
                c.rip += 9;
                return Step::Ok;
            }
            fail_unknown(rep, img, 9);
            return Step::Err;
        }
        if (op2 == 0x31 && need(3) && (img[2] & 0xC0) == 0xC0) {  // xor r32,r32 (45 31 C0)
            const uint8_t modrm = img[2];
            const uint8_t dst = ((modrm >> 3) & 7) | (R ? 8u : 0u);
            const uint8_t src = (modrm & 7) | (B ? 8u : 0u);
            c.r[dst] = (uint32_t)(c.r[dst] ^ c.r[src]);   // 32-bit → sıfır-uzatılır
            c.rip += 3;
            return Step::Ok;
        }
        if ((op2 & 0xF8) == 0xB8) {               // mov r32, imm32 (41 B9: r9d)
            if (!need(6)) { fail_mem(rep); return Step::Err; }
            const uint8_t reg = (op2 & 7) | (B ? 8u : 0u);
            uint32_t v; std::memcpy(&v, img + 2, 4);
            c.r[reg] = v;
            c.rip += 6;
            return Step::Ok;
        }
        fail_unknown(rep, img, 6);
        return Step::Err;
    }
    fail_unknown(rep, img, 1);
    return Step::Err;
}

}  // namespace

// ------------------------------------------------------------------ prova (D11-a)
// Kabuğu vekil koşum senaryosunda yürütür. openKeyFails = true → sahte çekirdek
// NtOpenKey'te 0xC0000034 döndürür (kabuğun js güvenlik dalı sınanır).
ShellRunReport shellrun_rehearse(const ShellLayout& shell, uint32_t ssnOpenKey,
                                 uint32_t ssnSetValueKey, uint32_t ssnClose,
                                 bool openKeyFails) {
    ShellRunReport rep;
    std::memset(&rep, 0, sizeof(rep));
    if (shell.bytes.empty()) {
        std::snprintf(rep.error, sizeof(rep.error), "kabuk baytlari bos");
        return rep;
    }

    SimMem m;
    m.caveVa = CAVE_VA;
    m.stackBase = STACK_BASE;
    m.image = shell.bytes;
    m.stack.assign(STACK_BYTES, 0);

    Cpu c;
    c.rip = CAVE_VA;
    c.r[4] = RSP_ENTRY;                       // KTRAP kullanıcı yığını (parite 8)
    c.r[3] = RBX_MAGIC;                       // rbx — korunmalı (callee-saved)
    c.r[5] = RBP_MAGIC;                       // rbp — korunmalı
    rep.rbx0 = RBX_MAGIC; rep.rbp0 = RBP_MAGIC;
    if (!m.wr(c.r[4], &ORIGINAL_RET, 8)) {    // [RSP] = özgün dönüş adresi
        std::snprintf(rep.error, sizeof(rep.error), "yigin kurulumu basarisiz");
        return rep;
    }
    rep.rspEntry = RSP_ENTRY;

    MockNt nt;
    nt.openFails = openKeyFails;

    uint64_t steps = 0;
    for (;;) {
        if (steps++ > MAX_STEPS) {
            std::snprintf(rep.error, sizeof(rep.error), "adim siniri asildi (sonsuz dongu?)");
            return rep;
        }
        const Step s = exec_one(m, c, nt, rep, ssnOpenKey, ssnSetValueKey, ssnClose);
        if (s == Step::Err) return rep;
        if (s == Step::Ret) {
            // kabuk bitti: özgün dönüş adresine dönmüş olmalı
            rep.rspExit = c.r[4];
            rep.parityOk = (rep.rspExit == rep.rspEntry + 8);
            rep.calleeSavedOk = (c.r[3] == RBX_MAGIC && c.r[5] == RBP_MAGIC);
            rep.ok = (rep.retTo == ORIGINAL_RET && rep.parityOk && rep.calleeSavedOk);
            if (rep.retTo != ORIGINAL_RET) {
                std::snprintf(rep.error, sizeof(rep.error),
                              "donus adresi bozuk (%llX != %llX)",
                              (unsigned long long)rep.retTo,
                              (unsigned long long)ORIGINAL_RET);
            }
            // mock kayıt defteri durumu: yol NtOpenKey çağrısından, değer/veri
            // NtSetValueKey çağrısından (son yazılan — geçerli komut)
            for (int i = 0; i < rep.nCalls; ++i)
                if (ssnOpenKey && rep.calls[i].ssn == ssnOpenKey)
                    std::snprintf(rep.keyPath, sizeof(rep.keyPath), "%s",
                                  rep.calls[i].keyPath);
            for (int i = rep.nCalls - 1; i >= 0; --i) {
                if (rep.calls[i].ssn == ssnSetValueKey) {
                    std::snprintf(rep.valueName, sizeof(rep.valueName), "%s",
                                  rep.calls[i].valueName);
                    std::snprintf(rep.valueData, sizeof(rep.valueData), "%s",
                                  rep.calls[i].valueData);
                    break;
                }
            }
            return rep;
        }
    }
}

}  // namespace realpc
}  // namespace vmd
