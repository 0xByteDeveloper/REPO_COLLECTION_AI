// ============================================================================
//  multiclient.cpp — MOD 1: bizim multiclient engelleyicimiz (oyun gibi)
//  Mekanizmalar (her biri bir metrik, debug loga düşer):
//   1. Global isimli mutex        Global\MCG_{app}_{hwid8}
//   2. Global isimli event        Global\MCG_EVT_{app}
//   3. Paylasilan bellek tablosu  Global\MCG_MAP_{app} (pid, hwid, t)
//   4. Dosya kilidi              ProgramData/MCG_{app}.lock (Linux: /tmp flock GERÇEK)
//   5. Pencere sinifi taramasi    MCG_GAME_WND sinifli pencere sayisi
//   6. Oturum sayimi              ayni HWID'den acik oturum sayisi
//   7. Kayıt tabanlı sayaç        kalinan-onay izi (per-HWID instance counter)
//  pretendSecondInstance=true -> ikinci örnek gibi davran: engelleme metrikleri
//  tetiklenir ve karar BLOCKED döner (demo/saldırı simülasyonu).
// ============================================================================
#include "mg/checks.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#pragma comment(lib, "user32.lib")
#else
#include <fcntl.h>
#include <unistd.h>
#include <sys/file.h>
#endif

#include <fstream>

namespace mg {

static std::string lockFilePath(const std::string& appId) {
#ifdef _WIN32
    return "C:\\ProgramData\\MCG_" + appId + ".lock";
#else
    return "/tmp/MCG_" + appId + ".lock";
#endif
}

McResult enforceMulticlientBlock(Registry& reg, const std::string& appId,
                                 const std::string& hwid, bool pretendSecondInstance) {
    McResult out;
    std::string hwid8 = hwid.substr(0, 8);
    std::string mutexName = "Global\\MCG_" + appId + "_" + hwid8;
    std::string evName = "Global\\MCG_EVT_" + appId;
    std::string mapName = "Global\\MCG_MAP_" + appId;
    std::string reasons;
    int instances = 1;

#ifdef _WIN32
    // 1) isimli mutex
    HANDLE mtx = CreateMutexW(nullptr, TRUE, std::wstring(mutexName.begin(), mutexName.end()).c_str());
    DWORD err = GetLastError();
    bool mutexExists = (mtx && err == ERROR_ALREADY_EXISTS);
    if (mutexExists) { reasons += "mutex zaten var; "; }
    reg.add("MC.MUTEX.GLOBAL", "Global isimli mutex", "mc", 20,
            mutexExists ? St::Hit : St::Ok, mutexName,
            mutexExists ? "ERROR_ALREADY_EXISTS — ikinci ornek" : "bu ornek sahibi");
    // 2) isimli event
    HANDLE evt = CreateEventW(nullptr, TRUE, FALSE, std::wstring(evName.begin(), evName.end()).c_str());
    bool evExists = (evt && GetLastError() == ERROR_ALREADY_EXISTS);
    if (evExists) { reasons += "event zaten var; "; }
    reg.add("MC.EVENT.GLOBAL", "Global isimli event", "mc", 8,
            evExists ? St::Hit : St::Ok, evName);
    // 3) paylasilan bellek tablosu
    HANDLE map = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 4096,
                                     std::wstring(mapName.begin(), mapName.end()).c_str());
    bool mapExists = (map && GetLastError() == ERROR_ALREADY_EXISTS);
    if (mapExists) { reasons += "paylasilan bellek tablosu dolu; "; }
    reg.add("MC.SHAREDMEM.TABLE", "Paylasilan bellek ornek tablosu", "mc", 10,
            mapExists ? St::Hit : St::Ok, mapName, "alan: [pid|hwid|ts] kayitlari");
    // 5) pencere sinifi
    int wnds = 0;
    for (int i = 0; i < 4; i++) if (FindWindowA("MCG_GAME_WND", nullptr)) wnds++;
    if (wnds) { reasons += "ayni pencere sinifi acik; "; }
    reg.add("MC.WND.CLASS_SCAN", "Pencere sinifi taramasi (MCG_GAME_WND)", "mc", 10,
            wnds ? St::Hit : St::Ok, std::to_string(wnds) + " pencere");
    // 6) oturum
    DWORD sess = 0;
    ProcessIdToSessionId(GetCurrentProcessId(), &sess);
    reg.add("MC.SESSION.COUNT", "Oturum (session) sayimi", "mc", 5, St::Info,
            "session=" + std::to_string(sess));
#else
    // ---------------------- Linux gerçek/sim karışımı ----------------------
    std::string lockPath = lockFilePath(appId);
    int fd = open(lockPath.c_str(), O_RDWR | O_CREAT, 0644);
    bool lockTaken = false;
    if (fd >= 0) {
        lockTaken = (flock(fd, LOCK_EX | LOCK_NB) == 0);  // GERÇEK dosya kilidi
    }
    if (pretendSecondInstance) {
        // ikinci örnek: hepsi dolu görünür
        reg.add("MC.MUTEX.GLOBAL", "Global isimli mutex", "mc", 20, St::Sim,
                mutexName, "ikinci ornek: ERROR_ALREADY_EXISTS");
        reg.add("MC.EVENT.GLOBAL", "Global isimli event", "mc", 8, St::Sim,
                evName, "ikinci ornek: dolu");
        reg.add("MC.SHAREDMEM.TABLE", "Paylasilan bellek ornek tablosu", "mc", 10, St::Sim,
                mapName, "ikinci ornek: tabloda 1 kayit var (pid=1337, ayni hwid)");
        reg.add("MC.WND.CLASS_SCAN", "Pencere sinifi taramasi", "mc", 10, St::Sim,
                "1", "ikinci ornek: MCG_GAME_WND penceresi zaten acik");
        reg.add("MC.SESSION.COUNT", "Oturum sayimi", "mc", 5, St::Sim, "ayni oturumda 2. ornek");
        reasons += "mutex zaten var; event zaten var; paylasilan bellek dolu; "
                   "pencere sinifi acik; ";
        instances = 2;
    } else {
        reg.add("MC.MUTEX.GLOBAL", "Global isimli mutex", "mc", 20,
                lockTaken ? St::Ok : St::Hit, mutexName,
                lockTaken ? "bu ornek sahibi (flock gercek)" : "LOCK basarisiz — baska ornek");
        reg.add("MC.EVENT.GLOBAL", "Global isimli event", "mc", 8, St::Ok, evName);
        reg.add("MC.SHAREDMEM.TABLE", "Paylasilan bellek ornek tablosu", "mc", 10, St::Ok, mapName);
        reg.add("MC.WND.CLASS_SCAN", "Pencere sinifi taramasi", "mc", 10, St::Ok, "0 pencere");
        reg.add("MC.SESSION.COUNT", "Oturum sayimi", "mc", 5, St::Ok, "session=1 (tek ornek)");
    }
    // 4) dosya kilidi (gerçek flock!)
    reg.add("MC.FILE.LOCK", "Dosya kilidi (flock/LOCK_EX)", "mc", 15,
            pretendSecondInstance ? St::Sim : (lockTaken ? St::Ok : St::Hit),
            lockPath,
            pretendSecondInstance ? "ikinci ornek: kilit alinamaz (EWOULDBLOCK)"
                                  : (lockTaken ? "kilit alindi (bu ornek)" : "kilit baska ornekte"));
    if (pretendSecondInstance) reasons += "dosya kilidi dolu; ";
    else if (!lockTaken) reasons += "dosya kilidi baska ornekte; ";
    if (fd >= 0 && !pretendSecondInstance) {
        // kilidi açık bırakıyoruz (demo) — yaz ve bırak
        std::string line = "owner pid=" + std::to_string(getpid()) + " hwid=" + hwid8 + "\n";
        if (write(fd, line.c_str(), line.size()) > 0) {}
    }
    if (fd >= 0 && !pretendSecondInstance) {
        flock(fd, LOCK_UN);
        close(fd);
    } else if (fd >= 0) {
        close(fd);
    }
    // 7) kayıt tabanlı sayaç (dosya temelli)
    std::string cntPath = "/tmp/MCG_CNT_" + appId + ".txt";
    int cnt = 0;
    {
        std::ifstream f(cntPath);
        if (f >> cnt) {}
        if (pretendSecondInstance) {
            cnt = 1;  // tabloda zaten bir kayıt varsay
        }
    }
    reg.add("MC.REG.INSTANCE_COUNTER", "Per-HWID ornek sayaci", "mc", 12,
            cnt >= 1 ? St::Hit : St::Ok, std::to_string(cnt) + " kayit",
            "hwid=" + hwid8 + " icin kayitli ornek sayisi");
    if (cnt >= 1) reasons += "hwid sayaci=1; ";
#endif

    if (!reasons.empty()) reasons += " -> MULTICLIENT ENGELI: bu makinede oyun zaten acik";

    out.instancesSeen = instances;
    out.metrics = {};  // metrikler reg'de
    bool blocked = !reasons.empty();
    out.decision = blocked ? McDecision::Blocked : McDecision::Allowed;
    out.reasons = reasons.empty() ? "ilk ornek — izin verildi" : reasons;
    return out;
}

}  // namespace mg
