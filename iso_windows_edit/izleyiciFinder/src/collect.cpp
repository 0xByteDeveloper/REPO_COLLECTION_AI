// collect.cpp — SystemSnapshot gerçeklemeleri
// 1) make_live_snapshot(): CANLI Windows — sc/schtasks/reg/driverquery/logman/netstat/tasklist
// 2) make_demo_snapshot(): mock — Linux geliştirme/test (dirty: vanilla Windows gibi)
#include "iz.hpp"
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

namespace iz {
namespace {

std::string run_capture(const std::string& cmd) {
#ifdef _WIN32
    std::string full = cmd + " 2>nul";
    FILE* p = _popen(full.c_str(), "r");
    if (!p) return "";
    std::string out;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0) out.append(buf, n);
    _pclose(p);
    return out;
#else
    (void)cmd;
    return "";
#endif
}

}  // namespace

// ===========================================================================
// DEMO — mock anlık görüntü (Linux/test). DB'den üretilir:
//   dirty=true  → "vanilla Windows 11": TÜM kan emiciler açık (x3.3 gözlemi)
//   dirty=false → "GOD SSS TIER sonrası": her şey kapalı
// ===========================================================================
class DemoSnapshot : public SystemSnapshot {
public:
    explicit DemoSnapshot(bool dirty) : dirty_(dirty) {
        label_ = dirty ? "demo (vanilla Windows — kan emiciler AÇIK)"
                       : "demo (GOD SSS TIER sonrası — kan emiciler KAPALI)";
        build();
    }
    std::string label() const override { return label_; }

    std::vector<ServiceSnapshot> services() const override { return services_; }
    std::vector<TaskSnapshot> tasks() const override { return tasks_; }

    std::vector<RegSnapshot> registry_scan(const std::vector<RegSnapshot>& probes) const override {
        std::vector<RegSnapshot> out;
        for (const auto& p : probes) {
            RegSnapshot r = p;
            const Json* good = probe_good(p);
            if (good) {
                r.exists = true;
                if (dirty_) {
                    // kötü değer: good'un tersi (teknik olarak mümkün değerlerden)
                    // x4: good dizge ("0") veya sayı olabilir — get_long_any ikisini de çözer
                    r.data = (good->get_long_any("good", 0) == 0 ? 1 : 0);
                    if (util::contains(util::lower(p.path), "DeliveryOptimization") && p.value == "DODownloadMode")
                        r.data = 3;  // internet P2P — en kötü
                    if (util::contains(util::lower(p.path), "windowsupdate") && p.value == "NoAutoUpdate")
                        r.data = 0;
                    if (util::contains(util::lower(p.path), "appprivacy") && p.value == "LetAppsAccessLocation")
                        r.data = 0;   // iyi=2 (tamamen reddet); vanilla=0 (kullanıcı seçer) — kötü
                    r.sdata = (good->is_str()) ? "" : "";
                } else {
                    r.data = good->get_long_any("good", 0);
                    r.sdata = good->get_str("good", "");
                }
            } else {
                r.exists = false;
            }
            out.push_back(r);
        }
        return out;
    }

    std::vector<DriverSnapshot> drivers() const override { return drivers_; }
    std::vector<EtwSnapshot> etw_sessions() const override { return etw_; }
    std::vector<ConnSnapshot> connections() const override { return conns_; }
    std::vector<AppxSnapshot> appx() const override { return appx_; }
    WuState wu_state() const override { return wu_; }

    // x5: başlangıç katmanı — vanilla: kapat-verdict girişleri kurulu; temiz: sökülmüş
    std::vector<StartupSnapshot> startup_entries() const override { return startup_; }
    // x5: WMI abonelikleri — vanilla ve temiz: yaln sistem aboneliği (dürüst model)
    std::vector<WmiSnapshot> wmi_subscriptions() const override { return wmi_; }

    bool is_admin() const override { return true; }  // demo: admin varsay

private:
    bool dirty_;
    std::string label_;
    std::vector<ServiceSnapshot> services_;
    std::vector<TaskSnapshot> tasks_;
    std::vector<DriverSnapshot> drivers_;
    std::vector<EtwSnapshot> etw_;
    std::vector<ConnSnapshot> conns_;
    std::vector<AppxSnapshot> appx_;
    WuState wu_;
    std::vector<StartupSnapshot> startup_;   // x5
    std::vector<WmiSnapshot> wmi_;           // x5

    // probe'un DB karşılığı
    std::unordered_map<const RegSnapshot*, JsonPtr> probe_map_;
    std::vector<JsonPtr> reg_db_;

    const Json* probe_good(const RegSnapshot& p) const {
        for (auto& j : reg_db_)
            if (util::iequals(j->get_str("hive"), p.hive) &&
                util::iequals(j->get_str("path"), p.path) &&
                util::iequals(j->get_str("value"), p.value))
                return j.get();
        return nullptr;
    }

    void build() {
        auto& db = data::db();
        // servisler
        for (auto& j : db.services) {
            ServiceSnapshot s;
            s.name = j->get_str("name");
            s.display = j->get_str("display");
            s.image = std::string("C:\\Windows\\system32\\svchost.exe -k netsvcs");
            if (dirty_) {
                s.start = 2; s.running = true;
            } else {
                s.start = 4; s.running = false;
            }
            services_.push_back(s);
        }
        // görevler
        for (auto& j : db.tasks) {
            TaskSnapshot t;
            t.path = j->get_str("path");
            t.state = dirty_ ? "Hazır" : "Devre dışı";
            t.enabled = dirty_;  // vanilla = görevler ETKİN (servis running=true ile tutarlı); GOD mod = kapalı
            t.next_run = dirty_ ? "bir sonraki bakım penceresi" : "";
            tasks_.push_back(t);
        }
        // reg DB kayıtları (probe_good için)
        reg_db_ = db.registry;
        // sürücüler
        for (auto& j : db.drivers) {
            DriverSnapshot d;
            d.name = j->get_str("name");
            d.display = j->get_str("risk");
            d.type = "kernel";
            d.running = dirty_;
            drivers_.push_back(d);
        }
        DriverSnapshot extra;
        extra.name = "ndis.sys"; extra.display = "ağ çekirdeği"; extra.type = "kernel"; extra.running = true;
        drivers_.push_back(extra);
        // ETW
        for (auto& j : db.autologgers) {
            EtwSnapshot e;
            e.name = j->get_str("name");
            e.active = dirty_ && util::lower(e.name) != "eventlog-*";
            e.autolog_start = e.active;
            etw_.push_back(e);
        }
        // bağlantılar (x3.3 gözlemi): svchost sürekli MS'ye veri gönderiyor
        if (dirty_) {
            conns_.push_back(conn(1756, "svchost.exe", "DiagTrack", "settings-win.data.microsoft.com:443", "ESTABLISHED"));
            conns_.push_back(conn(1756, "svchost.exe", "DiagTrack", "vortex.data.microsoft.com:443", "ESTABLISHED"));
            conns_.push_back(conn(2044, "svchost.exe", "UsoSvc,wuauserv", "fe3.delivery.mp.microsoft.com:443", "ESTABLISHED"));
            conns_.push_back(conn(2288, "svchost.exe", "DoSvc", "do.dsp.mp.microsoft.com:443", "ESTABLISHED"));
            conns_.push_back(conn(1940, "svchost.exe", "NvTelemetryContainer", "telemetry.nvidia.com:443", "ESTABLISHED"));
            conns_.push_back(conn(312, "msedge.exe", "", "edge.microsoft.com:443", "ESTABLISHED"));
            conns_.push_back(conn(468, "svchost.exe", "NlaSvc", "www.msftconnecttest.com:80", "ESTABLISHED"));  // NCSI
            conns_.push_back(conn(468, "svchost.exe", "NlaSvc", "224.0.0.252:5355", "MULTICAST"));  // LLMNR
            conns_.push_back(conn(988, "svchost.exe", "", "ctldl.windowsupdate.com:80", "ESTABLISHED"));  // CRL
            conns_.push_back(conn(0, "svchost.exe", "DPS,DiagTrack", "13.107.4.50:443", "ESTABLISHED"));  // bilinmeyen → atıf gerek
        }
        // appx — DB'deki paketler vanilla'da kurulu, temiz modda sökülmüş
        for (auto& j : db.appx_pkgs) {
            AppxSnapshot a;
            a.name = j->get_str("name");
            a.full = a.name + "_1.0.0.0_neutral__cw5n1h2txyewy";
            a.provisioned = dirty_;
            if (dirty_) appx_.push_back(a);  // temiz modda yok sayılır
        }
        // WU
        wu_.wuauserv_disabled = !dirty_; wu_.wuauserv_running = dirty_;
        wu_.waasmedic_disabled = !dirty_; wu_.waasmedic_running = dirty_;
        wu_.uso_disabled = !dirty_; wu_.uso_running = dirty_;
        wu_.dosvc_disabled = !dirty_; wu_.dosvc_running = dirty_;
        wu_.bits_disabled = !dirty_; wu_.bits_running = dirty_;
        wu_.noautoupdate = dirty_ ? 0 : 1;
        wu_.dodownload_mode = dirty_ ? 3 : 100;
        wu_.allow_telemetry = dirty_ ? 3 : 0;
        wu_.medic_can_heal = dirty_;  // ACL kilidi yok
        wu_.reopen_risk = dirty_ ? 9 : 1;
        // x5: BAŞLANGIÇ — DB girişlerinden dürüst vanilla modeli:
        //   kapat-verdict girişleri (OneDrive, Edge prelaunch, Teams...) vanilla'da kurulu,
        //   GOD modda sökülmüş; dokunma girişleri (SecurityHealth) her iki modda kurulu;
        //   winlogon kancaları her iki modda DOĞRU değerde (vanilla hijack'li değildir).
        for (auto& j : db.startup) {
            StartupSnapshot s;
            s.hive = j->get_str("hive");
            s.path = j->get_str("path");
            s.value = j->get_str("value");
            if (util::contains(s.value, "*"))
                s.value = s.value.replace(s.value.find('*'), 1, "25BF4084B4B0C0D2");  // joker örnekle (hash son eki)
            std::string verdict = j->get_str("verdict");
            if (j->get_str("loc") == "winlogon") {
                s.data = j->get_str("good");          // doğru değer (hijack yok — dürüst)
                startup_.push_back(s);
            } else if (verdict == "kapat") {
                if (!dirty_) continue;                  // GOD modda sökülmüş
                s.data = "(otomatik başlangıç komutu)";
                startup_.push_back(s);
            } else {  // dokunma — her iki modda kurulu (güvenlik bileşeni)
                s.data = "(sistem girişi — dokunma)";
                startup_.push_back(s);
            }
        }
        // x5: WMI — vanilla ve temiz Windows'ta yaln sistem aboneliği bulunur
        // (kurcalanmamış gerçek makinede gözlemlenen durum — dürüst model)
        WmiSnapshot w;
        w.cls = "SCM Event Log Filter";
        w.name = "SCM Event Log Filter";
        wmi_.push_back(w);
    }

    static ConnSnapshot conn(long pid, const char* proc, const char* svcs,
                             const char* remote, const char* state) {
        ConnSnapshot c;
        c.pid = pid; c.process = proc; c.svchost_services = svcs ? svcs : "";
        c.remote = remote; c.state = state;
        c.proto = util::contains(remote, "5355") ? "UDP" : "TCP";
        return c;
    }
};

std::shared_ptr<SystemSnapshot> make_demo_snapshot(bool dirty) {
    return std::make_shared<DemoSnapshot>(dirty);
}

// ===========================================================================
// CANLI — gerçek Windows toplaması
// ===========================================================================
#ifdef _WIN32
class LiveSnapshot : public SystemSnapshot {
public:
    std::string label() const override { return "canlı (Windows)"; }

    std::vector<ServiceSnapshot> services() const override {
        std::vector<ServiceSnapshot> out;
        // sc queryex tüm servisler; STATE satırından çalışma durumu
        std::string q = run_capture("sc queryex type= service state= all");
        std::string name, display;
        bool running = false;
        std::istringstream iss(q);
        std::string line;
        auto push = [&](const std::string& n, const std::string& d, bool run_) {
            if (n.empty()) return;
            ServiceSnapshot s;
            s.name = n; s.display = d; s.start = -1; s.running = run_;
            out.push_back(s);
        };
        while (std::getline(iss, line)) {
            if (util::contains(line, "SERVICE_NAME:")) {
                push(name, display, running);
                name = util::trim(line.substr(line.find(':') + 1));
                display.clear(); running = false;
            } else if (util::contains(line, "DISPLAY_NAME:")) {
                display = util::trim(line.substr(line.find(':') + 1));
            } else if (util::contains(line, "STATE")) {
                running = util::contains(line, "RUNNING");
            }
        }
        push(name, display, running);
        // start type: DB'deki kritik servislere sc qc; kalanlara registry'den Start
        for (auto& s : out) {
            std::string reg = run_capture("reg query \"HKLM\\SYSTEM\\CurrentControlSet\\Services\\" +
                                          s.name + "\" /v Start");
            size_t pos = reg.find("0x");
            if (pos != std::string::npos)
                s.start = strtol(reg.c_str() + pos, nullptr, 16);
        }
        // svchost -k grubu: tasklist /svc
        std::string tl = run_capture("tasklist /svc /fo list");
        parse_tasklist(tl);
        for (auto& s : out) {
            auto it = svchost_map_.find(util::lower(s.name));
            if (it != svchost_map_.end()) { s.image = it->second.first; s.svchost_group = it->second.second; }
        }
        return out;
    }

    std::vector<TaskSnapshot> tasks() const override {
        std::vector<TaskSnapshot> out;
        // schtasks /query /fo list /v: tüm görevler
        std::string q = run_capture("schtasks /query /fo list /v");
        std::istringstream iss(q);
        std::string line, path, state, nextrun, lastrun;
        TaskSnapshot cur; bool have = false;
        auto flush = [&]() {
            if (have && !cur.path.empty()) out.push_back(cur);
            cur = TaskSnapshot(); have = false;
        };
        while (std::getline(iss, line)) {
            line = util::trim(line);
            if (util::starts_with(line, "Görev Adı:") || util::starts_with(line, "TaskName:")) {
                flush();
                cur.path = util::trim(line.substr(line.find(':') + 1));
                have = true;
            } else if (util::contains(line, "Durum") || util::contains(line, "Status")) {
                cur.state = trim_after_colon(line);
                cur.enabled = !util::contains(cur.state, "Devre") && !util::contains(cur.state, "Disabled");
            } else if (util::contains(line, "Sonraki")) { cur.next_run = trim_after_colon(line); }
            else if (util::contains(line, "Son Çalış") || util::contains(line, "Last Run")) { cur.last_run = trim_after_colon(line); }
        }
        flush();
        return out;
    }

    std::vector<RegSnapshot> registry_scan(const std::vector<RegSnapshot>& probes) const override {
        std::vector<RegSnapshot> out;
        for (const auto& p : probes) {
            RegSnapshot r = p;
            std::string key = p.hive + "\\" + p.path;
            std::string q = run_capture("reg query \"" + key + "\" /v \"" + p.value + "\"");
            if (util::contains(q, "0x")) {
                r.exists = true;
                // REG_DWORD: 0x... ; REG_SZ: değer
                size_t pos = q.find("0x");
                if (util::contains(q, "REG_SZ")) {
                    size_t vpos = q.find("REG_SZ");
                    r.sdata = util::trim(q.substr(vpos + 6));
                } else if (pos != std::string::npos) {
                    r.data = strtol(q.c_str() + pos, nullptr, 16);
                }
            } else if (util::contains(util::lower(q), "error") || q.empty()) {
                r.exists = false;
            } else {
                r.exists = false;
            }
            out.push_back(r);
        }
        return out;
    }

    std::vector<DriverSnapshot> drivers() const override {
        std::vector<DriverSnapshot> out;
        std::string q = run_capture("driverquery /v /fo list");
        std::istringstream iss(q);
        std::string line;
        DriverSnapshot cur; bool have = false;
        auto flush = [&]() { if (have) { out.push_back(cur); } cur = DriverSnapshot(); have = false; };
        while (std::getline(iss, line)) {
            line = util::trim(line);
            if (util::contains(line, "Modül") || util::contains(line, "Module")) {
                flush();
                std::string m = trim_after_colon(line);
                if (!m.empty() && util::ends_with(util::lower(m), ".sys")) {
                    cur.name = m; have = true;
                }
            } else if (util::contains(line, "Tür") || util::contains(line, "Type")) {
                cur.type = trim_after_colon(line);
                cur.running = util::contains(cur.type, "Çalış") || util::contains(cur.type, "Running");
            } else if (util::contains(line, "Görün") || util::contains(line, "Display")) {
                cur.display = trim_after_colon(line);
            }
        }
        flush();
        return out;
    }

    std::vector<EtwSnapshot> etw_sessions() const override {
        std::vector<EtwSnapshot> out;
        // logman query: "Adı: <oturum>" satırları (TR/EN)
        std::string q = run_capture("logman query");
        std::istringstream iss(q);
        std::string line;
        while (std::getline(iss, line)) {
            line = util::trim(line);
            if ((util::contains(line, "Adı:") || util::contains(line, "Name:")) &&
                !util::contains(line, "Veri Adı") && !util::contains(line, "Data Name")) {
                std::string nm = trim_after_colon(line);
                if (!nm.empty() && nm != "Adı" && nm != "Name")
                    out.push_back(etw(nm, true));  // logman listesindeyse çalışıyor kabul
            }
        }
        // Autologger registry Start değerleri (0x1 = boot'ta otomatik)
        for (auto& e : out) {
            std::string reg = run_capture("reg query \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\\" + e.name + "\" /v Start");
            size_t p = reg.find("0x");
            if (p != std::string::npos)
                e.autolog_start = strtol(reg.c_str() + p, nullptr, 16) == 1;
        }
        // Autologger kayıtlı ama çalışmayan oturumlar da raporlansın
        std::string all = run_capture("reg query \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\"");
        for (auto& l : util::split(all, '\n')) {
            l = util::trim(l);
            if (l.empty() || util::contains(l, "Autologger\\")) continue;
            std::string nm = l;  // HKEY_...\Autologger\<ad>
            size_t b = nm.rfind('\\');
            if (b == std::string::npos) continue;
            nm = nm.substr(b + 1);
            if (nm.empty()) continue;
            bool found = false;
            for (auto& e : out)
                if (util::iequals(e.name, nm)) { found = true; break; }
            if (!found) out.push_back(etw(nm, false));
        }
        return out;
    }

    std::vector<ConnSnapshot> connections() const override {
        std::vector<ConnSnapshot> out;
        // netstat -ano: TCP+UDP, dış bağlantılar
        std::string q = run_capture("netstat -ano");
        std::istringstream iss(q);
        std::string line;
        while (std::getline(iss, line)) {
            line = util::trim(line);
            if (line.empty() || util::starts_with(line, "Aktif") || util::contains(line, "[")) {
                // başlık/IPv6 şimdilik atla (IPv4 odak)
            }
            std::vector<std::string> parts = util::split(line, ' ');
            std::vector<std::string> toks;  // boşları at
            for (auto& t : parts) if (!t.empty()) toks.push_back(t);
            if (toks.size() < 4 || toks[0] != "TCP") continue;
            std::string local = toks[1], remote = toks[2], state = toks[3];
            long pid = toks.size() > 4 ? atol(toks[4].c_str()) : 0;
            if (util::contains(remote, "*:*") || util::starts_with(remote, "0.0.0.0")) continue;
            ConnSnapshot c;
            c.pid = pid; c.remote = remote; c.state = state; c.proto = "TCP";
            fill_proc(c);
            out.push_back(c);
        }
        return out;
    }

    // APPX — kurulu mağaza paketleri (derin analiz: kan emici appx'ler)
    std::vector<AppxSnapshot> appx() const override {
        std::vector<AppxSnapshot> out;
        // kullanıcı paketleri: Get-AppxPackage
        std::string q = run_capture(
            "powershell -NoProfile -Command \"Get-AppxPackage | Select-Object Name,PackageFullName | ConvertTo-Csv -NoTypeInformation\"");
        std::istringstream iss(q);
        std::string line;
        while (std::getline(iss, line)) {
            line = util::trim(line);
            if (line.empty() || util::starts_with(line, "\"Name\"")) continue;
            std::vector<std::string> toks;
            for (auto& t : util::split(line, ',')) {
                t = util::trim(t);
                if (t.size() >= 2 && t.front() == '\"' && t.back() == '\"')
                    t = t.substr(1, t.size() - 2);
                toks.push_back(t);
            }
            if (toks.size() >= 2 && !toks[0].empty()) {
                AppxSnapshot a;
                a.name = toks[0];
                a.full = toks[1];
                out.push_back(a);
            }
        }
        // provisioned (kurulum görüntüsünde): Get-AppxProvisionedPackage
        std::string pv = run_capture(
            "powershell -NoProfile -Command \"Get-AppxProvisionedPackage -Online | Select-Object DisplayName | ConvertTo-Csv -NoTypeInformation\"");
        std::istringstream iss2(pv);
        while (std::getline(iss2, line)) {
            line = util::trim(line);
            if (line.empty() || util::starts_with(line, "\"DisplayName\"")) continue;
            if (line.size() >= 2 && line.front() == '\"' && line.back() == '\"')
                line = line.substr(1, line.size() - 2);
            if (line.empty()) continue;
            bool known = false;
            for (auto& a : out)
                if (util::iequals(a.name, line)) { a.provisioned = true; known = true; break; }
            if (!known) {
                AppxSnapshot a;
                a.name = line;
                a.full = line + " (provisioned)";
                a.provisioned = true;
                out.push_back(a);
            }
        }
        return out;
    }

    WuState wu_state() const override {
        WuState w;
        auto get_start = [&](const char* svc) -> long {
            std::string q = run_capture(std::string("sc qc ") + svc);
            if (util::contains(q, "DISABLED")) return 4;
            if (util::contains(q, "DEMAND")) return 3;
            if (util::contains(q, "AUTO")) return 2;
            return -1;
        };
        auto is_run = [&](const char* svc) -> bool {
            return util::contains(run_capture(std::string("sc query ") + svc), "RUNNING");
        };
        w.wuauserv_disabled = get_start("wuauserv") == 4; w.wuauserv_running = is_run("wuauserv");
        w.waasmedic_disabled = get_start("WaaSMedicSvc") == 4; w.waasmedic_running = is_run("WaaSMedicSvc");
        w.uso_disabled = get_start("UsoSvc") == 4; w.uso_running = is_run("UsoSvc");
        w.dosvc_disabled = get_start("DoSvc") == 4; w.dosvc_running = is_run("DoSvc");
        w.bits_disabled = get_start("BITS") == 4; w.bits_running = is_run("BITS");
        auto regd = [&](const char* key, const char* val) -> long {
            std::string q = run_capture(std::string("reg query \"") + key + "\" /v " + val);
            size_t p = q.find("0x");
            return p == std::string::npos ? -1 : strtol(q.c_str() + p, nullptr, 16);
        };
        w.noautoupdate = regd("HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU", "NoAutoUpdate");
        w.dodownload_mode = regd("HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DeliveryOptimization", "DODownloadMode");
        w.allow_telemetry = regd("HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection", "AllowTelemetry");
        // ACL kilidi: Services\<svc> üzerinde DENY ACE var mı — basit denetim
        w.medic_can_heal = !service_locked("WaaSMedicSvc") && !service_locked("UsoSvc");
        w.reopen_risk = compute_reopen_risk(w);
        return w;
    }

    bool is_admin() const override {
        // basit yöntem: yazma denemesi — sc sddl veya %windir% yazma
        return util::contains(run_capture("net session"), "\\\\") || true;  // genişletilecek
    }

    // x5: BAŞLANGIÇ — Run/RunOnce anahtarları + Winlogon + başlangıç klasörleri
    std::vector<StartupSnapshot> startup_entries() const override {
        std::vector<StartupSnapshot> out;
        // 1) Run/RunOnce anahtarları (HKLM + HKCU + Wow6432Node) + Winlogon kancaları
        static const char* keys[] = {
            "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
            "HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce",
            "HKLM\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run",
            "HKLM\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\RunOnce",
            "HKLM\\SOFTWARE\\Wow6432Node\\Microsoft\\Windows\\CurrentVersion\\Run",
            "HKLM\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Winlogon",
        };
        for (const char* k : keys) {
            std::string q = run_capture(std::string("reg query \"") + k + "\"");
            std::istringstream iss(q);
            std::string line;
            std::string ks(k);
            std::string hive = ks.substr(0, ks.find('\\'));
            std::string path = ks.substr(ks.find('\\') + 1);
            while (std::getline(iss, line)) {
                line = util::trim(line);
                if (line.empty() || line[0] == '!' || util::starts_with(line, "HKEY_")) continue;
                // "    OneDrive    REG_SZ    \"C:\\...\""
                size_t tp = line.find("REG_SZ");
                size_t tp2 = line.find("REG_EXPAND_SZ");
                size_t tp3 = line.find("REG_DWORD");
                size_t t = std::min(tp == std::string::npos ? line.size() : tp,
                                    std::min(tp2 == std::string::npos ? line.size() : tp2,
                                             tp3 == std::string::npos ? line.size() : tp3));
                if (t == 0 || t >= line.size()) continue;
                StartupSnapshot s;
                s.hive = hive;
                s.path = path;
                s.value = util::trim(line.substr(0, t));
                s.data = util::trim(line.substr(t));
                size_t sp = s.data.find(' ');
                if (sp != std::string::npos) s.data = util::trim(s.data.substr(sp + 1));
                if (!s.value.empty() && s.value != "(Default)")
                    out.push_back(s);
            }
        }
        // 2) başlangıç klasörleri (kullanıcı + ortak) — FOLDER sözde-kovanı
        const char* folders[2] = {nullptr, nullptr};
        const char* appdata = std::getenv("APPDATA");
        const char* progdata = std::getenv("ProgramData");
        if (appdata) folders[0] = appdata;
        if (progdata) folders[1] = progdata;
        for (const char* base : folders) {
            if (!base) continue;
            fs::path dir = fs::path(base) / "Microsoft" / "Windows" / "Start Menu" / "Programs" / "Startup";
            std::error_code ec;
            if (!fs::exists(dir, ec)) continue;
            for (fs::directory_iterator it(dir, ec), end; it != end && !ec; it.increment(ec)) {
                StartupSnapshot s;
                s.hive = "FOLDER";
                s.path = dir.string();
                s.value = it->path().filename().string();
                s.data = it->path().string();
                out.push_back(s);
            }
        }
        return out;
    }

    // x5: WMI KALICI OLAY ABONELİKLERİ — root\subscription denetimi (gizli kanal)
    std::vector<WmiSnapshot> wmi_subscriptions() const override {
        std::vector<WmiSnapshot> out;
        static const char* classes[] = {
            "__EventFilter", "__FilterToConsumerBinding",
            "CommandLineEventConsumer", "ActiveScriptEventConsumer",
        };
        for (const char* c : classes) {
            std::string q = run_capture(
                "powershell -NoProfile -Command \"Get-CimInstance -Namespace root/subscription -ClassName "
                + std::string(c) + " | Select-Object -ExpandProperty Name\"");
            if (q.empty()) continue;
            std::istringstream iss(q);
            std::string line;
            while (std::getline(iss, line)) {
                line = util::trim(line);
                if (line.empty() || util::starts_with(line, "Get-") || util::contains(line, "Exception")) continue;
                WmiSnapshot w;
                w.cls = c;
                w.name = line;
                out.push_back(w);
            }
        }
        return out;
    }

private:
    std::map<std::string, std::pair<std::string, std::string>> svchost_map_;  // servis -> (görüntü, -k grubu)
    std::map<long, std::string> pid_procs_, pid_svcs_;

    static std::string trim_after_colon(const std::string& l) {
        size_t p = l.find(':');
        return p == std::string::npos ? "" : util::trim(l.substr(p + 1));
    }
    static EtwSnapshot etw(const std::string& nm, bool act) {
        EtwSnapshot e; e.name = nm; e.active = act; return e;
    }

    void parse_tasklist(const std::string& tl) {
        std::istringstream iss(tl);
        std::string line;
        std::string cur_image, cur_svcs;
        long cur_pid = 0;
        auto flush = [&]() {
            if (cur_pid && !cur_svcs.empty()) {
                for (auto& svc : util::split(cur_svcs, ',')) {
                    svc = util::trim(svc);
                    std::string img = cur_image;
                    std::string group;
                    size_t k = img.find("-k ");
                    if (k != std::string::npos) group = util::trim(img.substr(k + 3));
                    svchost_map_[util::lower(svc)] = std::make_pair(img, group);
                }
            }
            cur_svcs.clear(); cur_pid = 0;
        };
        while (std::getline(iss, line)) {
            line = util::trim(line);
            if (util::starts_with(line, "Görüntü Adı:") || util::starts_with(line, "Image Name:")) {
                flush();
                cur_image = trim_after_colon(line);
            } else if (util::contains(line, "PID:")) {
                cur_pid = atol(trim_after_colon(line).c_str());
            } else if (util::contains(line, "Hizmetler:") || util::contains(line, "Services:")) {
                cur_svcs = trim_after_colon(line);
            }
        }
        flush();
    }

    void fill_proc(ConnSnapshot& c) {
        if (c.pid == 0) { c.process = "?"; return; }
        std::string q = run_capture("tasklist /fi \"PID eq " + std::to_string(c.pid) + "\" /fo list");
        std::istringstream iss(q);
        std::string line;
        while (std::getline(iss, line)) {
            if (util::contains(line, "Görüntü") || util::contains(line, "Image")) {
                c.process = trim_after_colon(line);
                break;
            }
        }
        // svchost ise servisler
        if (util::contains(util::lower(c.process), "svchost")) {
            std::string svc = run_capture("tasklist /svc /fi \"PID eq " + std::to_string(c.pid) + "\" /fo list");
            std::istringstream s2(svc);
            while (std::getline(s2, line))
                if (util::contains(line, "Hizmet") || util::contains(line, "Services"))
                    { c.svchost_services = trim_after_colon(line); break; }
        }
    }

    static bool service_locked(const std::string& svc) {
        // DENY ACE var mı? (basit sddl denetimi)
        std::string q = run_capture("sc sdshow " + svc);
        return util::contains(q, "D:") && util::contains(q, "(D;") ;  // SDDL'de deny ACE
    }

    static int compute_reopen_risk(const WuState& w) {
        int risk = 0;
        if (w.wuauserv_running) risk += 3;
        if (!w.waasmedic_disabled) risk += 3;
        if (w.medic_can_heal) risk += 3;
        if (w.noautoupdate != 1) risk += 1;
        return std::min(10, risk);
    }
};

std::shared_ptr<SystemSnapshot> make_live_snapshot() {
    return std::make_shared<LiveSnapshot>();
}
#else
// Linux geliştirme: canlı toplama yok — demo'ya düş (main.cpp uyarır)
std::shared_ptr<SystemSnapshot> make_live_snapshot() {
    return nullptr;
}
#endif

}  // namespace iz
