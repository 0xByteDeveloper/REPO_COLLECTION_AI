// monitor.cpp — canlı izleme: ağ süreç haritası, svchost atfı (x3.3),
// WU watchdog (geri açılma tespiti), ETW oturum denetimi
#include "modules.hpp"
#ifdef _WIN32
#include <windows.h>
#else
#include <ctime>
#endif

namespace iwx {
namespace monitor {

// ---------------------------------------------------------------------------
// canlı ağ süreç haritası — kullanıcının kaynak yöneticisi gözleminin otomasyonu
// ---------------------------------------------------------------------------
JsonPtr net_snapshot() {
    LiveView view("canlı");
    auto conns = view.net_connections();
    auto pids = view.svchost_pids();

    auto root = std::make_shared<Json>();
    root->type = Json::Type::Obj;
    auto stamp = std::make_shared<Json>();
    stamp->type = Json::Type::Str;
    stamp->str = "canlı anlık görüntü";
    root->obj.emplace_back("mode", stamp);

    auto arr = std::make_shared<Json>();
    arr->type = Json::Type::Arr;
    for (auto& c : conns) {
        auto j = std::make_shared<Json>();
        j->type = Json::Type::Obj;
        auto put = [&](const std::string& k, const std::string& v) {
            auto s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = v;
            j->obj.emplace_back(k, s);
        };
        put("process", c.process);
        put("remote", c.remote);
        put("proto", c.proto);
        put("state", c.state);
        // svchost ise içindeki servisleri ekle (x3.3 atıf)
        auto it = pids.find(c.pid);
        if (it != pids.end())
            put("svchost_services", util::join(it->second, ","));
        // bilinen telemetri servisi eşleşmesi
        for (auto& m : data::db().svchost)
            if (it != pids.end())
                for (auto& s : it->second)
                    if (util::to_lower(s) == util::to_lower(m.service)) {
                        put("known", m.service + ": " + m.what);
                        break;
                    }
        arr->arr.push_back(j);
    }
    root->obj.emplace_back("connections", arr);
    return root;
}

// ---------------------------------------------------------------------------
// WU watchdog — servis geri açılma tespiti (canlı mod)
// döngüsel çalıştırma: 'iwx monitor wuwatch' (Windows)
// ---------------------------------------------------------------------------
int wu_watchdog_loop(int interval_sec, bool once) {
    const char* watch[] = {"wuauserv", "UsoSvc", "WaaSMedicSvc", "DoSvc", "BITS"};
    std::cout << "IWX WU-Watchdog — update geri açılma bekçisi (x3.3)\n"
              << "Durdurmak için: Ctrl+C\n";
    int rounds = 0;
    do {
        ++rounds;
        for (auto* name : watch) {
#ifdef _WIN32
            std::string status = util::run_capture(
                "powershell -NoProfile -Command \"(Get-Service " + std::string(name) +
                " -ErrorAction SilentlyContinue).Status\"");
            status = util::trim(status);
            if (util::to_lower(status) == "running") {
                std::cout << "[watchdog " << rounds << "] GERİ AÇILDI: " << name
                          << " → kapatılıyor\n";
                std::system(("net stop " + std::string(name) + " /y").c_str());
                std::system(("sc config " + std::string(name) + " start= disabled").c_str());
            }
            std::string start = util::run_capture(
                "reg query HKLM\\SYSTEM\\CurrentControlSet\\Services\\" + std::string(name) +
                " /v Start 2>nul");
            if (util::contains(start, "0x4")) { /* kilitli, iyi */ }
            else if (!start.empty()) {
                std::cout << "[watchdog " << rounds << "] Start GERİ YAZILMIŞ: " << name
                          << " → yeniden kilitleniyor\n";
                std::system(("reg add HKLM\\SYSTEM\\CurrentControlSet\\Services\\" +
                             std::string(name) + " /v Start /t REG_DWORD /d 4 /f").c_str());
            }
#else
            (void)name;
            std::cout << "[watchdog " << rounds << "] (Linux test modu — Windows'ta "
                      << "servis denetimi yapılır)\n";
            break;
#endif
        }
        if (once) break;
#ifdef _WIN32
        Sleep(interval_sec * 1000);
#else
        struct timespec ts {interval_sec, 0};
        nanosleep(&ts, nullptr);
#endif
    } while (true);
    return 0;
}

// ---------------------------------------------------------------------------
// ETW oturum denetimi — kernel tarafı (x3.3)
// ---------------------------------------------------------------------------
int etw_audit() {
    std::cout << "IWX ETW/oturum denetimi — kernel toplayıcılar\n"
              << "================================================\n";
#ifdef _WIN32
    std::string sessions = util::run_capture("logman query sessions");
    std::cout << sessions << "\n";
    std::cout << "Autologger kayıtları:\n";
    std::string reg = util::run_capture(
        "reg query HKLM\\SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger /s /v Start");
    std::cout << reg << "\n";
    std::cout << "\nKapatma (registry.json'da safe tier):\n"
              << "  reg add HKLM\\SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\\"
                 "AutoLogger-Diagtrack-Listener /v Start /t REG_DWORD /d 0 /f\n"
              << "  reg add HKLM\\SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\\"
                 "SQMLogger /v Start /t REG_DWORD /d 0 /f\n";
#else
    std::cout << "(Windows'ta: logman query sessions + autologger registry okunur)\n"
              << "Kapatma hedefleri (veri tabanında kayıtlı):\n"
              << "  - AutoLogger-Diagtrack-Listener → Start=0 (telemetri kernel dinleyicisi)\n"
              << "  - SQMLogger → Start=0 (CEIP kernel logger)\n"
              << "Not: 'kernel telemetri sürücüsü' diye bir şey YOK — ETW oturumlarıdır;\n"
              << "    drivers.json'daki dürüst noteye bak.\n";
#endif
    return 0;
}

}  // namespace monitor
}  // namespace iwx
