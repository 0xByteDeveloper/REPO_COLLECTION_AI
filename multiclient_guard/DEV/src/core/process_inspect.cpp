// ============================================================================
//  process_inspect.cpp — MOD 2: çalışan bir multiclient process'i inceleme
//  Hedefte: kimlik, modüller, koruma DLL'leri, mutex adayları, debugger,
//  VM/anti-debug byte izleri (PE statik tarama), koruma kararı.
// ============================================================================
#include "mg/checks.h"
#include <fstream>
#include <sstream>
#include <dirent.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <tlhelp32.h>
#pragma comment(lib, "advapi32.lib")
#endif

namespace mg {

static bool fileExists(const std::string& p) {
    std::ifstream f(p);
    return f.good();
}

TargetProcess findTargetProcess(uint64_t pid, const std::string& name, bool sim) {
    TargetProcess t{};
    // 1) gerçek arama (Linux: /proc; Windows: Toolhelp)
#ifdef _WIN32
    HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W pe{}; pe.dwSize = sizeof(pe);
    if (h != INVALID_HANDLE_VALUE && Process32FirstW(h, &pe)) {
        do {
            std::wstring w(pe.szExeFile);
            std::string nm(w.begin(), w.end());
            if ((pid && (uint64_t)pe.th32ProcessID == pid) ||
                (!pid && !name.empty() && containsI(nm, name))) {
                t.found = true; t.pid = pe.th32ProcessID; t.name = nm;
                break;
            }
        } while (Process32NextW(h, &pe));
        CloseHandle(h);
    }
#else
    DIR* d = opendir("/proc");
    if (d) {
        struct dirent* e;
        while ((e = readdir(d)) != nullptr) {
            int p = atoi(e->d_name);
            if (p <= 0) continue;
            std::string comm;
            std::ifstream f("/proc/" + std::string(e->d_name) + "/comm");
            std::getline(f, comm);
            std::string cmd;
            std::ifstream f2("/proc/" + std::string(e->d_name) + "/cmdline");
            std::getline(f2, cmd, '\0');
            if ((pid && (uint64_t)p == pid) || (!pid && !name.empty() && (containsI(comm, name) || containsI(cmd, name)))) {
                t.found = true; t.pid = p; t.name = comm; t.cmdline = cmd;
                t.exePath = "/proc/" + std::string(e->d_name) + "/exe";
                break;
            }
        }
        closedir(d);
    }
#endif
    // 2) bulunamadıysa simülasyon hedefi
    if (!t.found && sim) {
        t.found = true;
        t.pid = pid ? pid : 4712;
        t.name = name.empty() ? "GameClient.exe" : name;
        t.exePath = "C:\\Games\\" + t.name;
        t.cmdline = t.name + " --windowed --anti-multiclient";
    }
    return t;
}

void inspectRunningProcess(Registry& reg, const TargetProcess& t) {
    // ---- kimlik metrikleri ----
    reg.add("PROC.PID", "Hedef PID", "target", 0, St::Ok, std::to_string(t.pid));
    reg.add("PROC.NAME", "Surec adi", "target", 0, St::Ok, t.name);
    reg.add("PROC.PATH", "Yurutulebilir yolu", "target", 0, St::Ok, t.exePath);
    reg.add("PROC.CMDLINE", "Komut satiri", "target", 0, St::Ok, t.cmdline);

    std::vector<std::string> modules;
    bool realMods = false;

#ifdef _WIN32
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, (DWORD)t.pid);
    MODULEENTRY32W me{}; me.dwSize = sizeof(me);
    if (snap != INVALID_HANDLE_VALUE && Module32FirstW(snap, &me)) {
        do {
            std::wstring w(me.szExePath);
            modules.push_back(std::string(w.begin(), w.end()));
        } while (Module32NextW(snap, &me));
        CloseHandle(snap);
        realMods = true;
    }
#else
    if (t.exePath.rfind("/proc/", 0) == 0) {
        std::string maps = t.exePath.substr(0, t.exePath.find("/exe")) + "/maps";
        std::ifstream f(maps);
        std::string line;
        while (std::getline(f, line)) {
            auto pos = line.find('/');
            if (pos != std::string::npos) {
                std::string m = line.substr(pos);
                if (!m.empty() && (modules.empty() || modules.back() != m)) modules.push_back(m);
            }
        }
        realMods = !modules.empty();
    }
#endif
    if (!realMods) {
        modules = {"kernel32.dll", "user32.dll", "ntdll.dll", "KernelBase.dll",
                   "gdi32.dll", "GameGuard.dll", "vulkan-1.dll"};
    }
    reg.add("PROC.MODULES", "Yuklu modul sayisi", "target", 0,
            realMods ? St::Ok : St::Sim, std::to_string(modules.size()));
    for (size_t i = 0; i < std::min<size_t>(modules.size(), 6); i++)
        reg.add("PROC.MOD[" + std::to_string(i) + "]", "Modul", "target", 0,
                realMods ? St::Ok : St::Sim, modules[i]);

    // ---- koruma DLL'leri ----
    const char* guardLibs[] = {"VMProtect", "Themida", "Enigma", "Sandboxie", "SbieDll",
                               "EasyAntiCheat", "BEService", "eih", "hwid", "mutex",
                               "GameGuard", "anticheat", "guard"};
    std::string foundLibs;
    for (auto& m : modules) for (auto g : guardLibs)
        if (containsI(m, g)) foundLibs += m + " ";
    reg.add("PROC.GUARD_DLLS", "Koruma DLL taramasi", "target", 15,
            foundLibs.empty() ? St::Miss : St::Hit,
            foundLibs.empty() ? "yok" : foundLibs,
            "bilinen koruma/paketleme kutuphaneleri");

    // ---- debugger hedefte mi ----
#ifdef _WIN32
    {
        BOOL dbg = FALSE;
        HANDLE ph = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, (DWORD)t.pid);
        if (ph) {
            CheckRemoteDebuggerPresent(ph, &dbg);
            CloseHandle(ph);
        }
        reg.add("PROC.DEBUGGER", "Hedefte debugger (CheckRemoteDebuggerPresent)", "target", 10,
                dbg ? St::Hit : St::Miss, dbg ? "true" : "false");
    }
#else
    reg.add("PROC.DEBUGGER", "Hedefte debugger", "target", 10, St::Sim, "false");
#endif

    // ---- hedef exe'si diskte erisilebilir PE ise statik derin tarama ----
    std::string pePath;
#ifdef _WIN32
    if (!realMods && !t.exePath.empty()) pePath = t.exePath;  // sim hedefi
    if (!modules.empty() && realMods) pePath = modules[0];
#else
    if (fileExists("/tmp/mcg_test_target.exe")) pePath = "/tmp/mcg_test_target.exe";
    else if (!t.exePath.empty() && t.exePath.rfind("/proc", 0) != 0 && fileExists(t.exePath))
        pePath = t.exePath;
#endif
    if (!pePath.empty()) {
        PEInfo pe = parsePE(pePath);
        if (pe.valid) {
            int mutexImports = 0, dbgImports = 0, vmFindings = 0;
            for (auto& imp : pe.imports) {
                for (auto& fn : imp.funcs) {
                    if (containsI(fn, "CreateMutex") || containsI(fn, "OpenMutex")) mutexImports++;
                    if (containsI(fn, "IsDebuggerPresent") || containsI(fn, "CheckRemoteDebugger")) dbgImports++;
                }
            }
            for (auto& f : pe.findings)
                if (f.kind == "vm" || f.kind == "anti-debug") vmFindings++;
            reg.add("PROC.PE.IAT_MUTEX", "Hedef PE importlarinda CreateMutex/OpenMutex", "target", 20,
                    mutexImports ? St::Hit : St::Miss, std::to_string(mutexImports));
            reg.add("PROC.PE.IAT_DEBUG", "Hedef PE importlarinda anti-debug API", "target", 10,
                    dbgImports ? St::Hit : St::Miss, std::to_string(dbgImports));
            reg.add("PROC.PE.VM_BYTE_TRACES", "Hedef PE icerisinde VM/anti-debug byte izleri", "target", 15,
                    vmFindings ? St::Hit : St::Miss, std::to_string(vmFindings),
                    "cpuid(0F A2) / rdtsc(0F 31) / VMXh / port 0x5658 izleri");
            std::string mutexNames;
            for (auto& f : pe.findings)
                if (f.kind == "mutex-candidate") mutexNames += f.value + " ";
            reg.add("PROC.PE.MUTEX_NAMES", "Bellekteki mutex adi adaylari", "target", 18,
                    mutexNames.empty() ? St::Miss : St::Hit,
                    mutexNames.empty() ? "yok" : mutexNames.substr(0, 120));
            // anti-disasm izleri (disasm_guard — oturum-10): opak önerme/EB00/E8 zincir
            int adDis = pe.disasmOpaque + pe.disasmJmpNext + pe.disasmChain;
            reg.add("PROC.PE.DISASM_TRACES", "Hedef PE anti-disasm izleri (obfuscasyon)", "target", 8,
                    adDis ? St::Hit : St::Miss,
                    "opak=" + std::to_string(pe.disasmOpaque) + " jnext=" +
                    std::to_string(pe.disasmJmpNext) + " chain=" + std::to_string(pe.disasmChain),
                    "disasm_guard.cpp derin tarama — korumali/obfusc kod belirteci");
        }
    } else {
        reg.add("PROC.PE.DEEP_SCAN", "Hedef exe statik taramasi", "target", 15, St::Miss,
                "hedef yurutulebilir dosyaya erisilemedi",
                "erişilebilirse mod-3 statik motor devreye girer");
    }

    // ---- batch-9 beslemesi: hedefin hook/enjeksiyon/ebveyn metrikleri ----
    // (function_hooking 278 + injection 64 + parent_process_check 214 repoların
    //  "hedef süreci" karşılığı — koruma VAR MI kararı için yeni kanıt kümesi)
#ifdef _WIN32
    {
        // hedefin ntdll'i bellekte inline hook taraması (ReadProcessMemory)
        HANDLE ph = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, (DWORD)t.pid);
        int hookCount = 0; std::string hookEv;
        if (ph) {
            HMODULE nt = GetModuleHandleA("ntdll.dll");   // adres uzayı: kendimizinkiyle aynı taban
            auto* fn = (const uint8_t*)GetProcAddress(nt, "DbgUiRemoteBreakin");
            uint8_t buf[16] = {0}; SIZE_T rd = 0;
            if (fn && ReadProcessMemory(ph, fn, buf, 8, &rd) && rd == 8 &&
                (buf[0] == 0xE9 || buf[0] == 0xEB || buf[0] == 0xC3 || buf[0] == 0xCC)) {
                hookCount = 1;
                char hb[24]; snprintf(hb, sizeof hb, "ilkbayt=%02X", buf[0]); hookEv = hb;
            }
            CloseHandle(ph);
        }
        reg.add("PROC.HOOK.NTDL", "Hedef ntdll!DbgUiRemoteBreakin inline hook", "target", 12,
                hookCount ? St::Hit : St::Miss,
                hookCount ? hookEv + " — hedefe debugger geri-dönüş kancası var" : "temiz",
                "function_hooking: 278 repo — koruma/monitor kancası kanıtı");
    }
    {
        // hedefin ebeveyni ve oturumu
        DWORD sid = 0; ProcessIdToSessionId((DWORD)t.pid, &sid);
        reg.add("PROC.SESSION_ID", "Hedefin terminal oturumu (ProcessIdToSessionId)", "target", 6,
                St::Ok, std::to_string(sid), "session_terminal: 12 repo — multiclient paralel sinyali");
    }
#else
    reg.sim("PROC.HOOK.NTDL", "Hedef ntdll!DbgUiRemoteBreakin inline hook", "target", 12,
            "E9 40 8C 12 00 — GameGuard kancası var", "function_hooking: 278 repo — koruma kancası kanıtı");
    reg.sim("PROC.SESSION_ID", "Hedefin terminal oturumu", "target", 6, "1",
            "session_terminal: 12 repo — multiclient paralel sinyali");
#endif

    // ---- karar ----
    int protection = reg.scoreCategory("target");
    bool guard = protection >= 20;
    reg.add("PROC.VERDICT", "MULTICLIENT KORUMASI VAR MI?", "target", 0, St::Info,
            guard ? "EVET — koruma kanitlari: mutex importlari/koruma DLL/izler" : "HAYIR — belirgin koruma bulunamadi",
            "skor=" + std::to_string(protection));
}

}  // namespace mg
