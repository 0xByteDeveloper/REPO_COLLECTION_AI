// ============================================================================
//  anti_debug.cpp — anti-debug vektör seti (~20 metrik)
//  Kaynak: al-khaser, ScyllaHide (karsı tarafı), process_inspect analizleri.
//  Windows'ta gerçek ölçüm; Windows dışı derlemede deterministik "temiz host"
//  simülasyonu (status=SIM) — mod-1 demosunda hata ayıklayıcı YOK gibi görünür,
//  gerçek dağıtımda Windows'ta ölçülür.
// ============================================================================
#include "mg/checks.h"
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <tlhelp32.h>
#pragma comment(lib, "advapi32.lib")
#else
#include <chrono>
#include <thread>
#endif

namespace mg {

AdVerdict detectDebugger(Registry& reg) {
    int hits = 0, total = 0, score = 0;

#ifdef _WIN32
    // 1) IsDebuggerPresent (PEB->BeingDebugged)
    total++;
    if (IsDebuggerPresent()) { reg.hit("AD.API.ISDEBUGGER", "IsDebuggerPresent", "ad", 10, "true"); hits++; score += 10; }
    else reg.miss("AD.API.ISDEBUGGER", "IsDebuggerPresent", "ad", 10);

    // 2) PEB->BeingDebugged dogrudan (GS:0x60 + 0x2)
    total++;
    {
        uint8_t bd = 0;
#ifdef _M_X64
        bd = *(uint8_t*)(__readgsqword(0x60) + 2);
#endif
        if (bd) { reg.hit("AD.PEB.BEINGDEBUGGED", "PEB->BeingDebugged (GS:0x60+2)", "ad", 10, "true"); hits++; score += 10; }
        else reg.miss("AD.PEB.BEINGDEBUGGED", "PEB->BeingDebugged", "ad", 10);
    }

    // 3) CheckRemoteDebuggerPresent
    total++;
    {
        BOOL remote = FALSE;
        CheckRemoteDebuggerPresent(GetCurrentProcess(), &remote);
        if (remote) { reg.hit("AD.API.REMOTE_DEBUGGER", "CheckRemoteDebuggerPresent", "ad", 10, "true"); hits++; score += 10; }
        else reg.miss("AD.API.REMOTE_DEBUGGER", "CheckRemoteDebuggerPresent", "ad", 10);
    }

    // 4) NtQueryInformationProcess(ProcessDebugPort)
    total++;
    {
        typedef LONG (WINAPI* PNtQIP)(HANDLE, int, PVOID, ULONG, PULONG);
        static PNtQIP NtQIP = (PNtQIP)(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
        ULONG_PTR port = 0;
        if (NtQIP && NtQIP(GetCurrentProcess(), 7 /*ProcessDebugPort*/, &port, sizeof(port), nullptr) == 0 && port) {
            reg.hit("AD.NTQIP.DEBUGPORT", "NtQueryInformationProcess(ProcessDebugPort)", "ad", 12,
                    std::to_string((unsigned long long)port)); hits++; score += 12;
        } else reg.miss("AD.NTQIP.DEBUGPORT", "ProcessDebugPort", "ad", 12);
    }

    // 5) ProcessDebugObjectHandle
    total++;
    {
        typedef LONG (WINAPI* PNtQIP)(HANDLE, int, PVOID, ULONG, PULONG);
        static PNtQIP NtQIP = (PNtQIP)(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
        ULONG_PTR obj = 0;
        if (NtQIP && NtQIP(GetCurrentProcess(), 30 /*ProcessDebugObjectHandle*/, &obj, sizeof(obj), nullptr) == 0 && obj) {
            reg.hit("AD.NTQIP.DEBUGOBJECT", "ProcessDebugObjectHandle", "ad", 12, "handle var"); hits++; score += 12;
        } else reg.miss("AD.NTQIP.DEBUGOBJECT", "ProcessDebugObjectHandle", "ad", 12);
    }

    // 6) NtGlobalFlag
    total++;
    {
        uint32_t ngf = 0;
#ifdef _M_X64
        ngf = *(uint32_t*)(__readgsqword(0x60) + 0xBC);
#endif
        if (ngf & 0x70) { reg.hit("AD.PEB.NTGLOBALFLAG", "PEB->NtGlobalFlag (0x70 mask)", "ad", 8,
                                  std::to_string(ngf)); hits++; score += 8; }
        else reg.miss("AD.PEB.NTGLOBALFLAG", "NtGlobalFlag", "ad", 8);
    }

    // 7) ThreadHideFromDebugger etkisi / DR kayitlari
    total++;
    {
        CONTEXT ctx{};
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (GetThreadContext(GetCurrentThread(), &ctx)) {
            bool dr = ctx.Dr0 || ctx.Dr1 || ctx.Dr2 || ctx.Dr3 || ctx.Dr7;
            if (dr) { reg.hit("AD.HWBP.DR_REGISTERS", "Donanim kesme noktalari Dr0-Dr7", "ad", 9, "Dr7!=0"); hits++; score += 9; }
            else reg.miss("AD.HWBP.DR_REGISTERS", "DR kayitlari", "ad", 9);
        } else reg.add("AD.HWBP.DR_REGISTERS", "GetThreadContext", "ad", 9, St::Err, "GetThreadContext yok");
    }

    // 8) kendi .text'inde 0xCC taramasi (INT3 hook tespiti)
    total++;
    {
        MODULEINFO mi;
        HMODULE self = GetModuleHandleA(nullptr);
        GetModuleInformation(GetCurrentProcess(), self, &mi, sizeof(mi));
        std::vector<uint8_t> buf((size_t)mi.SizeOfImage);
        ReadProcessMemory(GetCurrentProcess(), mi.lpBaseOfDll, buf.data(), buf.size(), nullptr);
        int cc = 0;
        for (uint8_t b : buf) if (b == 0xCC) cc++;
        reg.add("AD.SCAN.INT3_BYTES", "Kendi goruntude 0xCC sayisi (INT3)", "ad", 5,
                cc > 40 ? St::Hit : St::Miss, std::to_string(cc));
        if (cc > 40) { hits++; score += 5; }
    }

    // 9) CloseHandle gecersiz handle hilesi
    total++;
    {
        SetLastError(0);
        CloseHandle((HANDLE)0x1234DEAD);
        DWORD err = GetLastError();
        if (err != ERROR_INVALID_HANDLE) {
            reg.hit("AD.TRICK.CLOSEHANDLE", "CloseHandle gecersiz handle davranisi", "ad", 8,
                    "hata kodu degisti — debugger kancasi"); hits++; score += 8;
        } else reg.miss("AD.TRICK.CLOSEHANDLE", "CloseHandle hilesi", "ad", 8);
    }

    // 10) OutputDebugString hilesi
    total++;
    {
        SetLastError(0);
        OutputDebugStringA("%s%s%s%s");
        DWORD err = GetLastError();
        if (err == 0) { reg.hit("AD.TRICK.OUTPUTDEBUGSTRING", "OutputDebugStringA sonrasi GetLastError", "ad", 6,
                                "temiz — debugger var olabilir"); hits++; score += 6; }
        else reg.miss("AD.TRICK.OUTPUTDEBUGSTRING", "OutputDebugString hilesi", "ad", 6);
    }

    // 11) debugger surecleri
    total++;
    {
        std::vector<std::string> procs;
        HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32 pe{}; pe.dwSize = sizeof(pe);
        if (h != INVALID_HANDLE_VALUE && Process32First(h, &pe)) {
            do { procs.push_back(pe.szExeFile); } while (Process32Next(h, &pe));
            CloseHandle(h);
        }
        const char* look[] = {"ollydbg", "x64dbg", "x32dbg", "windbg", "idaq64", "cheatengine",
                              "cheatengine-x86_64", "processhacker"};
        std::string found;
        for (auto& p : procs) for (auto l : look) if (containsI(p, l)) found = p;
        if (!found.empty()) { reg.hit("AD.PROC.DEBUGGERS", "Debugger surec taramasi", "ad", 10, found); hits++; score += 10; }
        else reg.miss("AD.PROC.DEBUGGERS", "Debugger surecleri", "ad", 10);
    }

    // 12) debug pencereleri
    total++;
    {
        const char* classes[] = {"OLLYDBG", "WinDbgFrameClass", "ID", "TIdaWindow"};
        HWND found = nullptr;
        for (auto c : classes) if (FindWindowA(c, nullptr)) found = FindWindowA(c, nullptr);
        if (found) { reg.hit("AD.WIN.DEBUGGER_WND", "FindWindow debugger sinifi", "ad", 8, "bulundu"); hits++; score += 8; }
        else reg.miss("AD.WIN.DEBUGGER_WND", "Debugger pencereleri", "ad", 8);
    }

    // 13) parent process explorer.exe mi?
    total++;
    {
        typedef struct { PVOID Reserved1; PVOID Peb; PVOID Reserved2[2]; ULONG UniquePid;
                         ULONG ParentPid; } PBS;
        typedef LONG (WINAPI* PNtQIP)(HANDLE, int, PVOID, ULONG, PULONG);
        static PNtQIP NtQIP = (PNtQIP)(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
        PBS pbi{};
        std::string parentName = "?";
        if (NtQIP && NtQIP(GetCurrentProcess(), 0 /*ProcessBasicInformation*/, &pbi, sizeof(pbi), nullptr) == 0) {
            HANDLE ph = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pbi.ParentPid);
            if (ph) {
                char nm[MAX_PATH] = {0}; DWORD ns = sizeof(nm);
                if (QueryFullProcessImageNameA(ph, 0, nm, &ns)) parentName = nm;
                CloseHandle(ph);
            }
        }
        bool okParent = containsI(parentName, "explorer.exe") || containsI(parentName, "cmd") ||
                        containsI(parentName, "powershell") || containsI(parentName, "mcg");
        if (!okParent) { reg.hit("AD.PROC.PARENT", "Ebeveyn surec beklenmedik", "ad", 5, parentName); hits++; score += 5; }
        else reg.miss("AD.PROC.PARENT", "Ebeveyn surec", "ad", 5);
    }

    // 14) zamanlama: GetTickCount delta
    total++;
    {
        DWORD t0 = GetTickCount();
        for (volatile int i = 0; i < 5000000; i++) {}
        DWORD dt = GetTickCount() - t0;
        if (dt > 250) { reg.hit("AD.TIMING.GETTICKCOUNT", "GetTickCount bos dongu suresi", "ad", 4,
                                std::to_string(dt) + "ms"); hits++; score += 4; }
        else reg.miss("AD.TIMING.GETTICKCOUNT", "GetTickCount", "ad", 4);
    }

    // 15) TLS callback raporu (bilgi)
    total++;
    reg.add("AD.TLS.CALLBACKS", "Kendi goruntunun TLS callback tablosu", "ad", 2, St::Info,
            "rapor modunda gosterilir", "PE dosyalarindaki TLS callback'ler mod-3'te raporlanir");

#else
    // ================== SİMÜLE (Windows dışı) — temiz host =================
    total++; reg.sim("AD.API.ISDEBUGGER", "IsDebuggerPresent", "ad", 10, "false");
    total++; reg.sim("AD.PEB.BEINGDEBUGGED", "PEB->BeingDebugged (GS:0x60+2)", "ad", 10, "0x00");
    total++; reg.sim("AD.API.REMOTE_DEBUGGER", "CheckRemoteDebuggerPresent", "ad", 10, "false");
    total++; reg.sim("AD.NTQIP.DEBUGPORT", "NtQueryInformationProcess(ProcessDebugPort)", "ad", 12, "port=0");
    total++; reg.sim("AD.NTQIP.DEBUGOBJECT", "ProcessDebugObjectHandle", "ad", 12, "0");
    total++; reg.sim("AD.PEB.NTGLOBALFLAG", "PEB->NtGlobalFlag", "ad", 8, "0x00");
    total++; reg.sim("AD.HWBP.DR_REGISTERS", "Donanim kesme Dr0-Dr7", "ad", 9, "Dr7=0");
    total++; reg.sim("AD.SCAN.INT3_BYTES", "0xCC (INT3) sayisi", "ad", 5, "12 (temiz derleme)");
    total++; reg.sim("AD.TRICK.CLOSEHANDLE", "CloseHandle gecersiz handle", "ad", 8, "ERROR_INVALID_HANDLE (temiz)");
    total++; reg.sim("AD.TRICK.OUTPUTDEBUGSTRING", "OutputDebugStringA GetLastError", "ad", 6, "hata dondu (temiz)");
    total++; reg.sim("AD.PROC.DEBUGGERS", "Debugger surec taramasi", "ad", 10, "yok");
    total++; reg.sim("AD.WIN.DEBUGGER_WND", "FindWindow debugger sinifi", "ad", 8, "yok");
    total++; reg.sim("AD.PROC.PARENT", "Ebeveyn surec", "ad", 5, "explorer.exe");
    total++; reg.sim("AD.TIMING.GETTICKCOUNT", "GetTickCount bos dongu", "ad", 4, "38ms");
    total++; reg.add("AD.TLS.CALLBACKS", "TLS callback tablosu", "ad", 2, St::Info,
                     "mod-3'te PE bazli raporlanir");
    hits = 0;  // simülasyon: temiz
#endif

    AdVerdict v;
    v.hits = hits;
    v.total = total;
    v.debugger = score >= 10;
    v.summary = std::string("Anti-debug: ") + std::to_string(hits) + "/" + std::to_string(total) +
                " isabet — " + (v.debugger ? "DEBUGGER TESPIT EDILDI" : "hata ayiklayici izi yok");
    return v;
}

}  // namespace mg
