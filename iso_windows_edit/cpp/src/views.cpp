// views.cpp — SystemView uygulamaları: Mock (demo), JsonDump (döküm), Live (canlı)
#include "iwx.hpp"
#include <cstdlib>

namespace iwx {

// ---------------------------------------------------------------------------
// MockSystemView — demo/test: editli imaj (Atlas benzeri) veya vanilla simülasyonu
// ---------------------------------------------------------------------------
MockSystemView::MockSystemView(bool ed, const std::string& dist, const std::string& lbl)
    : edited(ed), distro(dist), label_(lbl) {
    product_ = edited ? "Windows 11 Pro (Atlas benzeri edit)" : "Windows 11 Pro (vanilla)";
}

std::vector<ServiceState> MockSystemView::services() const {
    // vanilla: hepsi çalışıyor (Start=2/3); editli: safe/aggressive tier kapalı
    std::vector<ServiceState> out;
    std::set<std::string> killed;
    if (edited) {
        for (auto& s : data::db().services)
            if (s.tier == "safe" || s.tier == "aggressive" || s.tier == "update")
                killed.insert(s.name);
    }
    for (auto& s : data::db().services) {
        ServiceState st;
        st.name = s.name;
        bool dead = killed.count(s.name) > 0;
        st.start = dead ? 4 : 3;
        st.running = !dead;
        out.push_back(st);
    }
    return out;
}

bool MockSystemView::task_exists(const std::string& path) const {
    if (!edited) return true;  // vanilla: hepsi kayıtlı
    // editli: safe + update tier görevleri silinmiş
    for (auto& t : data::db().tasks)
        if (t.path == path)
            return !(t.tier == "safe" || t.tier == "update");
    return true;
}

std::optional<long> MockSystemView::reg_dword(const std::string& hive,
                                              const std::string& path,
                                              const std::string& name) const {
    // hedef değeri bul
    for (auto& p : data::db().policies)
        if (p.hive == hive && util::to_lower(p.path) == util::to_lower(path) &&
            util::to_lower(p.name) == util::to_lower(name))
            return edited ? std::optional<long>(p.value)  // editli: uygulanmış
                          : std::optional<long>(p.value == 0 ? 1 : 0);  // vanilla: tersi
    return std::nullopt;
}

std::vector<std::string> MockSystemView::hosts_entries() const {
    if (!edited) return {};
    std::vector<std::string> out;
    for (auto& d : data::db().spy)
        if (d.find("settings-win.data") == std::string::npos)  // vanilla'da da 0 olanlar hariç değil, mock basit
            out.push_back("0.0.0.0 " + d);
    return out;
}

std::vector<std::string> MockSystemView::appx_installed() const {
    std::vector<std::string> out;
    for (auto& a : data::db().appx) {
        if (a.tier == "protect") { out.push_back(a.name); continue; }
        if (!edited) out.push_back(a.name);
    }
    return out;
}

std::vector<NetConn> MockSystemView::net_connections() const {
    if (edited) return {};  // editli + kilitli: kalan yok
    // vanilla: kullanıcı gözlemi simülasyonu — svchost'un içinde telemetri servisi
    return {
        {1234, "svchost.exe", "51.103.128.54:443", "TCP", "ESTABLISHED"},
        {1234, "svchost.exe", "20.42.65.92:443", "TCP", "ESTABLISHED"},
        {1300, "svchost.exe", "13.107.4.50:443", "TCP", "ESTABLISHED"},
        {999, "MsMpEng.exe", "20.50.1.1:443", "TCP", "ESTABLISHED"},
    };
}

std::map<long, std::vector<std::string>> MockSystemView::svchost_pids() const {
    if (edited) return {};
    return {{1234, {"DiagTrack", "BITS", "DoSvc"}}, {1300, {"WerSvc"}}};
}

std::vector<std::pair<std::string, long>> MockSystemView::autologgers() const {
    if (edited)
        return {{"AutoLogger-Diagtrack-Listener", 0}, {"SQMLogger", 0}};
    return {{"AutoLogger-Diagtrack-Listener", 1}, {"SQMLogger", 1},
            {"Circular Kernel Context Logger", 1}};
}

std::vector<std::string> MockSystemView::filter_drivers() const {
    if (edited) return {"WdFilter (kapalı - extreme)", "bindflt"};
    return {"WdFilter", "WdNisDrv", "bindflt", "luafv"};
}

std::vector<std::string> MockSystemView::files_present() const {
    if (edited && distro == "AtlasOS")
        return {"Windows\\AtlasModules", "sources\\$OEM$"};
    if (edited) return {"sources\\$OEM$"};
    return {};
}

// ---------------------------------------------------------------------------
// JsonDumpView — IWX-LiveAudit.ps1 veya isowx collectors'ın ürettiği döküm
// Biçim: {"services":[{name,start,running}], "tasks":["\\Microsoft\\..."],
//         "registry":{"HKLM\\path\\name": değer}, "hosts":["0.0.0.0 x"],
//         "appx":[...], "product":"...", "net":[{pid,process,remote,proto,state}],
//         "svchost":{"1234":["DiagTrack","BITS"]},
//         "autologgers":{"AutoLogger-Diagtrack-Listener":1}, "drivers":["WdFilter"]}
// ---------------------------------------------------------------------------
JsonDumpView::JsonDumpView(const fs::path& json_path) {
    root = json_load(json_path);
    if (!root)
        throw std::runtime_error("JSON dökümü okunamadı: " + json_path.string());
    label_ = root->get_str("label", json_path.filename().string());

    if (const Json* s = root->get("services"); s && s->is_arr())
        for (auto& x : s->arr) {
            ServiceState st;
            st.name = x->get_str("name");
            st.start = x->get_long("start", -1);
            st.running = x->get_num("running", 0) != 0;
            svc_[st.name] = st;
        }
    for (auto& t : root->get_str_list("tasks")) tasks_.insert(t);
    if (const Json* r = root->get("registry"); r && r->is_obj())
        for (auto& [k, v] : r->obj)
            if (v->is_num()) regs_[k] = static_cast<long>(v->num);
    hosts_ = root->get_str_list("hosts");
    appx_ = root->get_str_list("appx");
    product_ = root->get_str("product");
    if (const Json* n = root->get("net"); n && n->is_arr())
        for (auto& x : n->arr) {
            NetConn c;
            c.pid = x->get_long("pid");
            c.process = x->get_str("process");
            c.remote = x->get_str("remote");
            c.proto = x->get_str("proto", "TCP");
            c.state = x->get_str("state", "ESTABLISHED");
            conns_.push_back(c);
        }
}

std::vector<ServiceState> JsonDumpView::services() const {
    std::vector<ServiceState> out;
    for (auto& [_, s] : svc_) out.push_back(s);
    return out;
}
bool JsonDumpView::task_exists(const std::string& path) const {
    if (!tasks_.empty()) return tasks_.count(path) > 0;
    return true;  // dökümde görev listesi yoksa varsayılan: var
}
std::optional<long> JsonDumpView::reg_dword(const std::string& hive,
                                            const std::string& path,
                                            const std::string& name) const {
    auto it = regs_.find(hive + "\\" + path + "\\" + name);
    if (it != regs_.end()) return it->second;
    it = regs_.find(hive + "\\" + path + "\\" + util::to_lower(name));
    if (it != regs_.end()) return it->second;
    return std::nullopt;
}
std::vector<std::string> JsonDumpView::hosts_entries() const { return hosts_; }
std::vector<std::string> JsonDumpView::appx_installed() const { return appx_; }
std::string JsonDumpView::product_string() const { return product_; }
std::vector<NetConn> JsonDumpView::net_connections() const { return conns_; }

// ---------------------------------------------------------------------------
// LiveView — canlı komut çıktısını okur (Windows: netstat/tasklist/sc/reg)
// Linux'ta yalnız hosts + netstat kısmi çalışır (test için)
// ---------------------------------------------------------------------------
LiveView::LiveView(std::string lbl) : label_(std::move(lbl)) {}

std::vector<ServiceState> LiveView::services() const {
    std::vector<ServiceState> out;
#ifdef _WIN32
    std::string q = util::run_capture(
        "powershell -NoProfile -Command \"Get-CimInstance Win32_Service | "
        "Select-Object Name,StartMode,State | ConvertTo-Json -Compress\"");
    if (JsonPtr j = json_parse(q)) {
        auto arr = j->is_arr() ? j->arr : std::vector<JsonPtr>{j};
        for (auto& x : arr) {
            ServiceState st;
            st.name = x->get_str("Name", x->get_str("name"));
            std::string mode = util::to_lower(x->get_str("StartMode", x->get_str("startmode")));
            std::string state = util::to_lower(x->get_str("State", x->get_str("state")));
            st.start = mode == "disabled" ? 4 : (mode == "manual" ? 3 : 2);
            st.running = state == "running";
            if (!st.name.empty()) out.push_back(st);
        }
    }
#endif
    return out;
}

bool LiveView::task_exists(const std::string& path) const {
#ifdef _WIN32
    std::string name = path.substr(path.find_last_of('\\') + 1);
    std::string parent = path.substr(0, path.find_last_of('\\'));
    std::string q = "powershell -NoProfile -Command \"(Get-ScheduledTask -TaskName '" +
        name + "' -TaskPath '" + parent + "\\' -ErrorAction SilentlyContinue) -ne $null\"";
    return util::contains(util::to_lower(util::run_capture(q)), "true");
#else
    (void)path;
    return false;
#endif
}

std::optional<long> LiveView::reg_dword(const std::string& hive,
                                        const std::string& path,
                                        const std::string& name) const {
#ifdef _WIN32
    std::string q = "reg query \"" + hive + "\\" + path + "\" /v " + name + " 2>nul";
    std::string out = util::run_capture(q);
    size_t pos = out.find("0x");
    if (pos == std::string::npos) return std::nullopt;
    return static_cast<long>(std::strtoul(out.c_str() + pos, nullptr, 16));
#else
    (void)hive; (void)path; (void)name;
    return std::nullopt;
#endif
}

std::vector<std::string> LiveView::hosts_entries() const {
    std::vector<std::string> out;
#ifdef _WIN32
    std::string h = util::to_lower(
        util::run_capture("type %SystemRoot%\\System32\\drivers\\etc\\hosts"));
#else
    std::string h;
    util::read_file("/etc/hosts", h);
    h = util::to_lower(h);
#endif
    for (auto& line : util::split(h, '\n')) {
        auto t = util::trim(line);
        if (!t.empty() && t[0] != '#') out.push_back(t);
    }
    return out;
}

std::vector<std::string> LiveView::appx_installed() const {
    std::vector<std::string> out;
#ifdef _WIN32
    std::string q = util::run_capture(
        "powershell -NoProfile -Command \"Get-AppxProvisionedPackage -Online | "
        "Select-Object DisplayName | ConvertTo-Json -Compress\"");
    if (JsonPtr j = json_parse(q)) {
        auto arr = j->is_arr() ? j->arr : std::vector<JsonPtr>{j};
        for (auto& x : arr) {
            std::string n = x->get_str("DisplayName", x->get_str("displayName"));
            if (!n.empty()) out.push_back(n);
        }
    }
#endif
    return out;
}

std::string LiveView::product_string() const {
#ifdef _WIN32
    std::string q = util::run_capture(
        "powershell -NoProfile -Command \"(Get-CimInstance Win32_OperatingSystem)."
        "Caption + ' ' + (Get-ItemProperty 'HKLM:\\SOFTWARE\\Microsoft\\Windows NT\\"
        "CurrentVersion').DisplayVersion\"");
    return util::trim(q);
#else
    return "Linux (geliştirme ortamı)";
#endif
}

std::vector<NetConn> LiveView::net_connections() const {
    std::vector<NetConn> out;
    // Windows: netstat -ano; Linux: ss -tnp (test için)
#ifdef _WIN32
    std::string raw = util::run_capture("netstat -ano");
#else
    std::string raw = util::run_capture("ss -tnp 2>/dev/null");
#endif
    for (auto& line : util::split(raw, '\n')) {
        auto t = util::trim(line);
        if (!util::contains(t, ":")) continue;
        auto parts = util::split(t, ' ');
        std::vector<std::string> cols;
        for (auto& p : parts) if (!p.empty()) cols.push_back(p);
        if (cols.size() < 4) continue;
        std::string proto = cols[0];
        if (!util::starts_with(util::to_lower(proto), "tcp")) continue;
        std::string remote = cols[2];
        std::string state = cols[3];
        long pid = cols.size() > 4 ? std::atol(cols[4].c_str()) : 0;
        if (state != "ESTABLISHED") continue;
        if (util::starts_with(remote, "127.") || util::starts_with(remote, "[::1]")) continue;
        NetConn c;
        c.pid = pid;
        c.remote = remote;
        c.proto = "TCP";
        c.state = state;
#ifdef _WIN32
        c.process = pid ? "pid:" + std::to_string(pid) : "";
#else
        // "users:(("proc",pid=X,fd=Y))"
        size_t up = t.find("users:");
        if (up != std::string::npos) {
            size_t q1 = t.find('"', up);
            if (q1 != std::string::npos)
                c.process = t.substr(q1 + 1, t.find('"', q1 + 1) - q1 - 1);
        }
#endif
        out.push_back(c);
    }
    return out;
}

std::map<long, std::vector<std::string>> LiveView::svchost_pids() const {
    std::map<long, std::vector<std::string>> out;
#ifdef _WIN32
    std::string raw = util::run_capture("tasklist /svc /fi \"IMAGENAME eq svchost.exe\"");
    for (auto& line : util::split(raw, '\n')) {
        auto t = util::trim(line);
        if (!util::starts_with(t, "svchost.exe")) continue;
        auto cols = util::split(t, ',');
        if (cols.size() < 3) continue;
        long pid = std::atol(util::trim(cols[1]).c_str());
        std::string svcs = cols[2];
        for (auto& s : util::split(svcs, ','))
            if (pid) out[pid].push_back(util::trim(s));
    }
#endif
    return out;
}

}  // namespace iwx
