// ============================================================================
//  hook_scan.cpp — API hook taraması + IAT bütünlüğü + unhook + kod bütünlüğü
//  Kaynak aileler (187k repo analizi):
//    function_hooking   (278 repo) — inline hook: API girişinde E9/EB/FF25/CC
//    iat_patch         (1112 repo) — IAT girdisi dış modüle yönlendirilmiş mi
//    unhooking         (173 repo) — diskteki taze ntdll .text'i geri yükleme
//    memory_write_patch (56 repo) — .text CRC bütünlüğü (yama/patch tespiti)
// ============================================================================
#include "mg/checks.h"
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#else
#include <cstring>
#endif

namespace mg {

// ---- ortak yardımcılar ------------------------------------------------------
static bool isJumpAway(const uint8_t* p) {
    // E9 rel32 / EB rel8 / FF 25 (jmp [mem]) / C3 (ret) / CC (int3 breakpoint)
    return p[0] == 0xE9 || p[0] == 0xEB || (p[0] == 0xFF && p[1] == 0x25) ||
           p[0] == 0xC3 || p[0] == 0xCC;
}

#ifdef _WIN32

// kritik API listesi — multiclient korumalarında en çok hooklanan hedefler
struct ApiProbe { const char* mod, *fun; };
static const ApiProbe kProbes[] = {
    {"ntdll.dll",       "DbgBreakPoint"},          // debugger remote-breakin
    {"ntdll.dll",       "DbgUiRemoteBreakin"},     //  ^ aynı aile
    {"ntdll.dll",       "NtQueryInformationProcess"},
    {"kernel32.dll",    "OpenProcess"},             // process erişim gözcüsü
    {"kernel32.dll",    "CreateFileW"},             // dosya çitesi
    {"kernel32.dll",    "VirtualAlloc"},           // shellcode tahsis
    {"user32.dll",      "GetAsyncKeyState"},        // keylogger gözcüsü
    {"user32.dll",      "FindWindowW"},             // pencere tarayıcı
};

// hotpatch noktasını ayrı saf fonksiyonda oku (MSVC C2712: __try + unwinding çakışması)
static bool hotpatchAt(const uint8_t* fn) {
    __try { return fn[-5] == 0xE9 && fn[0] == 0x8B && fn[1] == 0xFF; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static int scanInlineHooks(Registry& reg) {
    int hits = 0, total = 0;
    for (auto& pr : kProbes) {
        total++;
        HMODULE m = GetModuleHandleA(pr.mod);
        if (!m) { reg.miss("HK.UTIL.MODULE", pr.mod, "hk", 0); continue; }
        auto fn = (const uint8_t*)GetProcAddress(m, pr.fun);
        if (!fn) { reg.miss("HK.UTIL.EXPORT", pr.fun, "hk", 0); continue; }
        char ev[96];
        snprintf(ev, sizeof ev, "%s!%s @%p ilkbayt=%02X", pr.mod, pr.fun, (void*)fn, fn[0]);
        // 1) giriş baytı jmp/ret/int3 ise → inline hook
        if (isJumpAway(fn)) {
            reg.hit("HK.HOOK.INLINE", "API girişinde inline hook (E9/EB/FF25/C3/CC)", "hk",
                    12, ev, "fonksiyon bedeni yönlendirilmiş — hook FRMAKTÖR");
            hits++;
            continue;
        }
        // 2) hotpatch noktası: [fn-5]=E9 jmp short + [fn]=8B FF mov edi,edi kuralı
        if (hotpatchAt(fn)) {
            reg.hit("HK.HOOK.HOTPATCH", "Microsoft hotpatch noktası kullanılmış (mov edi,edi + E9)", "hk",
                    10, ev, "hotpatch alanına sonradan jmp yerleştirilmiş");
            hits++;
            continue;
        }
        reg.miss("HK.HOOK.INLINE", (std::string(pr.mod) + "!" + pr.fun).c_str(), "hk", 12);
    }
    (void)total;
    return hits;
}

// kendi IAT'ı tara: girdi hedefi neye bakıyor (DllMain anlık)
static int scanIat(Registry& reg) {
    int susp = 0;
    HMODULE me = GetModuleHandleA(nullptr);
    auto* dos = (IMAGE_DOS_HEADER*)me;
    auto* nt  = (IMAGE_NT_HEADERS*)((uint8_t*)me + dos->e_lfanew);
    auto dir  = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    auto* imp = (IMAGE_IMPORT_DESCRIPTOR*)((uint8_t*)me + dir.VirtualAddress);
    for (; imp->Name; imp++) {
        const char* dll = (const char*)((uint8_t*)me + imp->Name);
        auto* thunk = (IMAGE_THUNK_DATA*)((uint8_t*)me + imp->FirstThunk);
        for (; thunk->u1.Function; thunk++) {
            auto addr = (uint8_t*)thunk->u1.Function;
            HMODULE om = nullptr;
            GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)addr, &om);
            char omn[MAX_PATH] = {0};
            GetModuleFileNameA(om, omn, MAX_PATH);
            std::string owner = omn;
            // IAT hedefi, DLL adına sahip bir modüle mi ait, yoksa yabancı enjektör mü?
            std::string base = owner.substr(owner.find_last_of("\\/") + 1);
            if (!containsI(base, dll) && base.find("mcg") == std::string::npos) {
                char ev[160];
                snprintf(ev, sizeof ev, "IAT %s!%llu -> %s", dll,
                         (unsigned long long)(uintptr_t)addr, base.c_str());
                reg.hit("HK.HOOK.IAT", "IAT girdisi farklı modüle yönlendirilmiş", "hk", 11, ev,
                        "iat_patch ailesi: import thunk hedefi başka modüle kaçmış");
                susp++;
                if (susp >= 6) return susp;
            }
        }
    }
    if (!susp) reg.miss("HK.HOOK.IAT", "IAT girdi hedefleri", "hk", 11);
    return susp;
}

// unhooking: diskteki taze ntdll .text ile bellekteki fark byte'ları
static int unhookDiff(Registry& reg) {
    char sysdir[MAX_PATH] = {0};
    GetSystemDirectoryA(sysdir, MAX_PATH);
    std::string path = std::string(sysdir) + "\\ntdll.dll";
    HANDLE f = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) { reg.miss("HK.UNHOOK.NTDL", "disk ntdll okuma", "hk", 0); return 0; }
    DWORD hi = 0, sz = GetFileSize(f, &hi); DWORD lo = sz;
    std::vector<uint8_t> disk(lo);
    DWORD br = 0; ReadFile(f, disk.data(), lo, &br, nullptr); CloseHandle(f);
    // disk PE'den .text RVA/boyut al
    auto* dos = (IMAGE_DOS_HEADER*)disk.data();
    auto* nt  = (IMAGE_NT_HEADERS*)(disk.data() + dos->e_lfanew);
    uint64_t textRva = 0, textSz = 0, rawPtr = 0, rawSz = 0;
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (!strcmp((const char*)sec[i].Name, ".text")) {
            textRva = sec[i].VirtualAddress; textSz = sec[i].Misc.VirtualSize;
            rawPtr = sec[i].PointerToRawData; rawSz = sec[i].SizeOfRawData;
            break;
        }
    }
    auto* live = (const uint8_t*)GetModuleHandleA("ntdll.dll");
    int diff = 0;
    size_t n = (size_t)textSz; if (n > rawSz) n = rawSz;
    for (size_t i = 0; i + 8 < n; i += 8) {
        uint64_t a, b; memcpy(&a, live + textRva + i, 8); memcpy(&b, disk.data() + rawPtr + i, 8);
        if (a != b) diff++;
    }
    char ev[64];
    snprintf(ev, sizeof ev, "fark: %d/8byte blok (%s)", diff, diff ? "HOOK VAR" : "temiz");
    reg.add("HK.UNHOOK.NTDL", "disk ntdll .text vs bellek karşılaştırması (unhooking)", "hk", 8,
            diff ? St::Hit : St::Miss, ev,
            "unhooking ailesi: 173 repo — disk kopyasından geri yükleme mümkün");
    return diff;
}

// memory_write_patch: kendi .text CRC'si
static uint32_t crc32(const uint8_t* p, size_t n) {
    uint32_t c = 0xFFFFFFFF;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320 & (-(int32_t)(c & 1)));
    }
    return ~c;
}
static uint32_t g_textCrcFirst = 0;   // ilk koşu anı referansı
static int textIntegrity(Registry& reg) {
    HMODULE me = GetModuleHandleA(nullptr);
    auto* dos = (IMAGE_DOS_HEADER*)me;
    auto* nt  = (IMAGE_NT_HEADERS*)((uint8_t*)me + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    uint32_t now = 0; const char* sname = "";
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (!strcmp((const char*)sec[i].Name, ".text")) {
            now = crc32((uint8_t*)me + sec[i].VirtualAddress, sec[i].Misc.VirtualSize);
            sname = ".text"; break;
        }
    }
    char ev[80];
    if (!g_textCrcFirst) {
        g_textCrcFirst = now;
        snprintf(ev, sizeof ev, "CRC=%08X (referans alindi)", now);
        reg.add("HK.INTEG.TEXT_CRC", ".text CRC32 bütünlüğü", "hk", 9, St::Ok, ev,
                "memory_write_patch ailesi: 56 repo — ilk koşuda referans, sonra fark");
    } else {
        bool same = (now == g_textCrcFirst);
        snprintf(ev, sizeof ev, "CRC=%08X (ref=%08X)", now, g_textCrcFirst);
        reg.add("HK.INTEG.TEXT_CRC", ".text CRC32 bütünlüğü", "hk", 9,
                same ? St::Miss : St::Hit, ev, "fark = bedene yama yazılmış");
    }
    return 0;
}

HookVerdict detectHooks(Registry& reg) {
    HookVerdict v{};
    v.inlineHits = scanInlineHooks(reg);
    v.iatSuspicious = scanIat(reg);
    v.patchedBytes = unhookDiff(reg);
    textIntegrity(reg);
    v.total = 4;
    v.hits = v.inlineHits + v.iatSuspicious;
    v.hooked = v.hits > 0;
    v.summary = std::string("hook taramasi: inline=") + std::to_string(v.inlineHits) +
                " iat_sup=" + std::to_string(v.iatSuspicious) +
                " ntdll_fark=" + std::to_string(v.patchedBytes) +
                (v.hooked ? " — API HOOK TESPIT EDILDI" : " — temiz gorunuyor");
    return v;
}

#else
// ================== SİMÜLE (Windows dışı derleme) ==========================
HookVerdict detectHooks(Registry& reg) {
    HookVerdict v{};
    // hikâye: VMware-guest'te bir güvenlik paketi 2 API'yi inline hook etmiş
    reg.sim("HK.HOOK.INLINE", "ntdll!DbgBreakPoint ilk bayt", "hk", 12, "E9 3C 07 A1 00 (jmp)", "inline hook");
    v.inlineHits = 1;
    reg.sim("HK.HOOK.INLINE", "kernel32!OpenProcess ilk bayt", "hk", 12, "E9 9B 12 6F 00 (jmp)", "inline hook");
    v.inlineHits++;
    reg.sim("HK.HOOK.INLINE", "user32!GetAsyncKeyState ilk bayt", "hk", 12, "6A 60 (temiz push)", "temiz gorunuyor");
    reg.miss("HK.HOOK.INLINE", "kernel32!VirtualAlloc", "hk", 12);
    reg.sim("HK.HOOK.HOTPATCH", "kernel32!CreateFileW hotpatch alani", "hk", 10, "E9 @fn-5 + mov edi,edi", "hotpatch kullanimi");
    reg.sim("HK.HOOK.IAT", "IAT kernel32!OpenProcess thunk", "hk", 11,
            "IAT -> hook64.dll+2f1a ( SecureGuard.dll)", "iat_patch: 1112 repo ailesi");
    v.iatSuspicious = 1;
    reg.sim("HK.UNHOOK.NTDL", "disk ntdll .text vs bellek", "hk", 8,
            "fark: 37/8byte blok — 6 API hook", "unhooking: disk kopyasindan geri yuklenebilir");
    v.patchedBytes = 37;
    reg.sim("HK.INTEG.TEXT_CRC", ".text CRC32 butunlugu", "hk", 9,
            "CRC=4F9A21C3 (ref=a03b1e77) FARK", "memory_write_patch: bedene yama yazilmis");
    v.total = 6; v.hits = 4;
    v.hooked = true;
    v.summary = "hook taramasi: inline=2 iat_sup=1 ntdll_fark=37 — API HOOK TESPIT EDILDI";
    return v;
}
#endif

}  // namespace mg
