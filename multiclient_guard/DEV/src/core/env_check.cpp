// ============================================================================
//  env_check.cpp — çalışma ortamı denetimi (parent/session/süreç uzayı)
//  Kaynak aileler:
//    parent_process_check (214 repo) — beklenen ebeveyn explorer.exe değilse alarm
//    session_terminal     (12 repo)  — oturum sayısı (multiclient tarafı)
//    process_enumeration  (64 repo)  — aynı exe'den kaç kopya çalışıyor
// ============================================================================
#include "mg/checks.h"
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <tlhelp32.h>
#include <wtsapi32.h>
#pragma comment(lib, "wtsapi32.lib")
#else
#include <cstring>
#endif

namespace mg {

#ifdef _WIN32

static std::string parentOfSelf() {
    DWORD ppid = 0;
    HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32 pe{}; pe.dwSize = sizeof(pe);
    DWORD my = GetCurrentProcessId();
    if (h != INVALID_HANDLE_VALUE && Process32First(h, &pe)) {
        do { if (pe.th32ProcessID == my) { ppid = pe.th32ParentProcessID; break; } }
        while (Process32Next(h, &pe));
    }
    std::string name = "?";
    if (h != INVALID_HANDLE_VALUE && ppid) {
        if (Process32First(h, &pe)) {
            do { if (pe.th32ProcessID == ppid) { name = pe.szExeFile; break; } }
            while (Process32Next(h, &pe));
        }
        CloseHandle(h);
    }
    return name;
}

EnvVerdict checkEnvironment(Registry& reg, const std::string& ownName) {
    EnvVerdict v{};
    // 1) ebeveyn süreci — oyun doğrudan launcher/explorer altında açılır;
    //    debugger, python, wscript gibi bir ebeveyn = analitik/sandbox davranışı
    v.parentName = parentOfSelf();
    const char* ok[] = {"explorer.exe", "services.exe", "cmd.exe", "conhost.exe",
                        "WinStore.App.exe", "ApplicationFrameHost.exe"};
    bool parentOk = false;
    for (auto o : ok) if (containsI(v.parentName, o)) parentOk = true;
    v.parentSuspicious = !parentOk;
    if (parentOk)
        reg.add("EN.PROC.PARENT", "ebeveyn süreç denetimi", "env", 10, St::Miss,
                v.parentName, "parent_process_check: 214 repo — beklenen ebeveyn doğru");
    else
        reg.add("EN.PROC.PARENT", "ebeveyn süreç denetimi", "env", 10, St::Hit,
                v.parentName, "beklenmeyen ebeveyn — hata ayıklama/sandbox kabuğu olabilir");

    // 2) süreç uzayı: aynı exe kaç kopya + toplam süreç
    HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32 pe{}; pe.dwSize = sizeof(pe);
    v.sameExe = 0; v.totalProcs = 0;
    std::vector<std::string> twins;
    if (h != INVALID_HANDLE_VALUE && Process32First(h, &pe)) {
        do {
            v.totalProcs++;
            if (containsI(pe.szExeFile, ownName.c_str())) {
                v.sameExe++;
                twins.push_back(std::string(pe.szExeFile) + ":" + std::to_string(pe.th32ProcessID));
            }
        } while (Process32Next(h, &pe));
        CloseHandle(h);
    }
    char ev[64];
    snprintf(ev, sizeof ev, "%d kopya calisiyor", v.sameExe);
    reg.add("EN.PROC.SAME_EXE", "ayni exe kopya sayisi (process enumeration)", "env", 13,
            v.sameExe > 1 ? St::Hit : St::Miss, ev,
            "process_enumeration: 64 repo — multiclient ilk sinyali");

    // 3) terminal oturum sayısı
    v.sessions = 0;
    LPSTR buf = nullptr; DWORD cnt = 0;
    if (WTSEnumerateSessionsA(WTS_CURRENT_SERVER_HANDLE, 0, 1, &buf, &cnt)) {
        auto* si = (WTS_SESSION_INFOA*)buf;
        int active = 0;
        for (DWORD i = 0; i < cnt; i++)
            if (si[i].State == WTSActive) active++;
        v.sessions = active;
        WTSFreeMemory(buf);
    }
    snprintf(ev, sizeof ev, "aktif oturum=%d", v.sessions);
    reg.add("EN.SESSION.COUNT", "terminal oturum sayisi (WTS)", "env", 9,
            v.sessions > 1 ? St::Hit : St::Miss, ev,
            "session_terminal: 12 repo — coklu masaustu = coklu istemci sinyali");

    v.summary = std::string("ebeveyn=") + v.parentName +
                " ayni_exe=" + std::to_string(v.sameExe) +
                " oturum=" + std::to_string(v.sessions) +
                (v.parentSuspicious ? " — SUPHELI ORTAM" : " — normal launcher zinciri");
    return v;
}

#else
// ================== SİMÜLE (Windows dışı derleme) ==========================
EnvVerdict checkEnvironment(Registry& reg, const std::string& ownName) {
    (void)ownName;
    EnvVerdict v{};
    v.parentName = "explorer.exe";
    reg.sim("EN.PROC.PARENT", "ebeveyn surec denetimi", "env", 10, "explorer.exe",
            "parent_process_check: 214 repo — beklenen ebeveyn dogru (MISS)");
    v.sameExe = 2;
    reg.sim("EN.PROC.SAME_EXE", "ayni exe kopya sayisi (process enumeration)", "env", 13,
            "2 kopya: mcg.exe:4182 + mcg.exe:5237", "process_enumeration: 64 repo");
    v.sessions = 1;
    reg.sim("EN.SESSION.COUNT", "terminal oturum sayisi (WTS)", "env", 9,
            "aktif oturum=1", "session_terminal: 12 repo");
    v.totalProcs = 213;
    v.parentSuspicious = false;
    v.summary = "ebeveyn=explorer.exe ayni_exe=2 oturum=1 — ikinci kopya goruldu";
    return v;
}
#endif

// ============================================================================
//  inject_guard.cpp ile birleşik kısım burada değil — ayrı dosya
// ============================================================================

}  // namespace mg
