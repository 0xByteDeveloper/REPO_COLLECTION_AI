// ============================================================================
//  inject_guard.cpp — DLL enjeksiyon tespiti + pencere taraması
//  Kaynak aileler:
//    injection          (64 repo) — CreateRemoteThread/LoadLibrary enjeksiyonu
//    findwindow_scan    (47 repo) — pencere sınıf/başlık taraması
// ============================================================================
#include "mg/checks.h"
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#else
#endif

namespace mg {

#ifdef _WIN32

static std::string baseOf(const std::string& p) {
    size_t s = p.find_last_of("\\/");
    return s == std::string::npos ? p : p.substr(s + 1);
}

InjVerdict checkInjection(Registry& reg) {
    InjVerdict v{};
    HMODULE me = GetModuleHandleA(nullptr);
    MODULEINFO mi{};
    GetModuleInformation(GetCurrentProcess(), me, &mi, sizeof(mi));
    uint8_t* lo = (uint8_t*)mi.lpBaseOfDll;
    uint8_t* hi = lo + mi.SizeOfImage;

    // 1) kendi thread'lerimin başlangıç adresi kendi görüntümün içinde mi?
    //    CreateRemoteThread(LoadLibrary) enjeksiyonunda thread start, enjekte
    //    DLL'in DllMain'ine düşer → görüntü dışı başlangıç = enjeksiyon kanıtı
    HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 te{}; te.dwSize = sizeof(te);
    DWORD pid = GetCurrentProcessId();
    v.foreignThreads = 0;
    std::string fNames;
    if (h != INVALID_HANDLE_VALUE && Thread32First(h, &te)) {
        do {
            if (te.th32OwnerProcessID != pid) continue;
            HANDLE th = OpenThread(THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
            if (!th) continue;
            void* start = nullptr;
            // NtQueryInformationThread(ThreadQuerySetWin32StartAddress=9)
            typedef LONG (WINAPI* PNtQIT)(HANDLE, int, PVOID, ULONG, PULONG);
            static PNtQIT NtQIT = (PNtQIT)(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"),
                                            "NtQueryInformationThread");
            if (NtQIT) NtQIT(th, 9, &start, sizeof(start), nullptr);
            CloseHandle(th);
            if (start && (start < lo || start >= hi)) {
                v.foreignThreads++;
                fNames += std::to_string(te.th32ThreadID) + " ";
            }
        } while (Thread32Next(h, &te));
        CloseHandle(h);
    }
    char ev[96];
    snprintf(ev, sizeof ev, "%d thread baslangici modul disinda (%s)",
             v.foreignThreads, fNames.c_str());
    reg.add("INJ.THREAD.START", "thread baslangic adresi denetimi", "inj", 12,
            v.foreignThreads ? St::Hit : St::Miss, ev,
            "injection: 64 repo — LoadLibrary+CreateRemoteThread imzasi");

    // 2) beklenmeyen modül: rasgele adlı DLL'ler (enjektör damgası)
    std::vector<HMODULE> mods(512);
    DWORD need = 0;
    EnumProcessModules(GetCurrentProcess(), mods.data(), sizeof(HMODULE) * 512, &need);
    int n = need / sizeof(HMODULE); if (n > 512) n = 512;
    v.unknownMods = 0;
    std::string unk;
    const char* known[] = {"ntdll.dll", "kernel32.dll", "kernelbase.dll", "user32.dll",
                           "ucrtbase.dll", "advapi32.dll", "msvcrt.dll", "gdi32.dll",
                           "shell32.dll", "ole32.dll", "combase.dll", "ws2_32.dll",
                           "iphlpapi.dll", "oleaut32.dll", "wbemcomn", "sechost.dll",
                           "rpcrt4.dll", "msvcp", "vcruntime", "psapi.dll", "dbghelp.dll",
                           "win32u.dll", "imm32.dll", "uxtheme.dll"};
    for (int i = 0; i < n; i++) {
        char mp[MAX_PATH] = {0};
        GetModuleFileNameA(mods[i], mp, MAX_PATH);
        std::string b = toLower(baseOf(mp));
        bool ok = false;
        for (auto k : known) if (containsI(b, k)) ok = true;
        if (!ok && (b.find("mcg") == std::string::npos)) {
            v.unknownMods++;
            unk += b + " ";
        }
    }
    snprintf(ev, sizeof ev, "%d bilinmeyen modul: %s", v.unknownMods, unk.c_str());
    reg.add("INJ.MOD.UNKNOWN", "yabanci DLL modul listesi", "inj", 10,
            v.unknownMods ? St::Hit : St::Miss, ev,
            "rasgele adli DLL = manual map / enjeksiyon izi");

    // 3) AppInit_DLLs (klasik global enjeksiyon vektörü)
    char ab[256] = {0}; DWORD an = sizeof(ab) - 1;
    std::string appInit = "-";
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Windows",
                     "AppInit_DLLs", RRF_RT_REG_SZ, ab, &an) == ERROR_SUCCESS)
        appInit = ab;
    reg.add("INJ.REG.APPINIT", "AppInit_DLLs kayit defteri", "inj", 8,
            (appInit != "-" && !appInit.empty()) ? St::Hit : St::Miss, appInit,
            "bos olmali — doluysa her surece DLL enjekte edilir");

    // 4) findwindow_scan: debugger/analiz pencere başlıkları
    struct FW { const char* cls; const char* title; };
    const FW fw[] = {
        {"OLLYDBG", "OLYDBG"}, {"WinDbgFrameClass", "WinDbg"},
        {"ID", "ida"}, {"TApplication", "x64dbg"}, {"Qt5152QWindowIcon", "x32dbg"},
        {"Zeta Debugger", "Zeta"}, {"Windows forms", "GHIDRA"}, {"ProcessHacker", "PE "}
    };
    std::string found;
    for (auto& w : fw)
        if (FindWindowA(w.cls, nullptr) || FindWindowA(nullptr, w.title)) found += w.title + " ";
    reg.add("INJ.WIN.FINDWINDOW", "FindWindow analiz araclari taramasi", "inj", 9,
            found.empty() ? St::Miss : St::Hit,
            found.empty() ? "-" : found, "findwindow_scan: 47 repo");

    v.injected = v.foreignThreads > 0 || v.unknownMods > 0;
    v.summary = std::string("yabanci thread=") + std::to_string(v.foreignThreads) +
                " bilinmeyen modul=" + std::to_string(v.unknownMods) +
                (v.injected ? " — ENJEKSIYON TESPIT EDILDI" : " — temiz");
    return v;
}

#else
// ================== SİMÜLE (Windows dışı derleme) ==========================
InjVerdict checkInjection(Registry& reg) {
    InjVerdict v{};
    // hikâye: overlay/anticheat DLL'i inject edilmiş (SecureGuard.dll), thread start dışarıda
    reg.sim("INJ.THREAD.START", "thread baslangic adresi denetimi", "inj", 12,
            "1 thread (TID 5237) baslangic: SecureGuard.dll!DllMain",
            "injection: 64 repo — CreateRemoteThread+LoadLibrary imzasi");
    v.foreignThreads = 1;
    reg.sim("INJ.MOD.UNKNOWN", "yabanci DLL modul listesi", "inj", 10,
            "1 bilinmeyen modul: SecureGuard.dll",
            "rasgele adli DLL = manual map / enjeksiyon izi");
    v.unknownMods = 1;
    reg.sim("INJ.REG.APPINIT", "AppInit_DLLs kayit defteri", "inj", 8,
            "SecureGuard.dll (HIT)",
            "dolu — her surece DLL enjekte edilir");
    reg.sim("INJ.WIN.FINDWINDOW", "FindWindow analiz araclari taramasi", "inj", 9,
            "x64dbg | ProcessHacker penceresi bulundu",
            "findwindow_scan: 47 repo");
    v.injected = true;
    v.summary = "yabanci thread=1 bilinmeyen modul=1 — ENJEKSIYON TESPIT EDILDI";
    return v;
}
#endif

}  // namespace mg
