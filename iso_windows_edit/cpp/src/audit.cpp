// audit.cpp — denetim motoru: servisler, görevler, politikalar, alan adları,
// appx, parmak izleri, update hattı, 3. parti, kernel/ETW sürücüler,
// svchost ağ atfı (x3.3), vanilla diff, performans durumu
#include "modules.hpp"

namespace iwx {

namespace audit {

static std::string now_str() {
    char buf[32];
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
    return buf;
}

static void add_check(AuditReport& rep, const std::string& module,
                      const std::string& id, const std::string& status,
                      const std::string& detail) {
    CheckResult c{module, id, status, detail};
    rep.checks.push_back(std::move(c));
    rep.total++;
    if (status == "pass") rep.passed++;
    else if (status == "fail") rep.failed++;
    else if (status == "warn") rep.warned++;
}

// --- servisler -------------------------------------------------------------
static void audit_services(AuditReport& rep, SystemView& view,
                           const std::vector<std::string>& tiers) {
    auto states = view.services();
    std::map<std::string, ServiceState> by_name;
    for (auto& s : states) by_name[s.name] = s;

    for (auto& svc : data::db().services) {
        if (std::find(tiers.begin(), tiers.end(), svc.tier) == tiers.end()) continue;
        auto it = by_name.find(svc.name);
        if (it == by_name.end()) {
            // şablonlu servis (CDPUserSvc_* gibi): önek eşleşmesi ara
            bool template_found = false;
            for (auto& [n, st] : by_name)
                if (util::starts_with(n, svc.name + "_")) { template_found = true; break; }
            add_check(rep, "servisler", svc.name, template_found ? "fail" : "pass",
                      template_found ? svc.name + "_* hâlâ kurulu" : "yok (kaldırılmış)");
        } else {
            bool dead = it->second.start == 4 && !it->second.running;
            add_check(rep, "servisler", svc.name, dead ? "pass" : "fail",
                      dead ? "kilitli (Start=4)"
                           : "AÇIK (Start=" + std::to_string(it->second.start) + ")");
        }
    }
}

// --- görevler --------------------------------------------------------------
static void audit_tasks(AuditReport& rep, SystemView& view,
                        const std::vector<std::string>& tiers) {
    for (auto& t : data::db().tasks) {
        if (std::find(tiers.begin(), tiers.end(), t.tier) == tiers.end()) continue;
        bool exists = view.task_exists(t.path);
        add_check(rep, "görevler", t.path, exists ? "fail" : "pass",
                  exists ? "görev kayıtlı" : "silinmiş");
    }
}

// --- kayıt defteri politikaları --------------------------------------------
static void audit_policies(AuditReport& rep, SystemView& view,
                           const std::vector<std::string>& tiers) {
    for (auto& p : data::db().policies) {
        if (std::find(tiers.begin(), tiers.end(), p.tier) == tiers.end()) continue;
        auto v = view.reg_dword(p.hive, p.path, p.name);
        if (!v) {
            add_check(rep, "politikalar", p.hive + "\\" + p.path + "\\" + p.name,
                      "fail", "anahtar/değer yok (varsayılan = açık)");
        } else if (*v == p.value) {
            add_check(rep, "politikalar", p.hive + "\\" + p.path + "\\" + p.name,
                      "pass", "kilitli (=" + std::to_string(p.value) + ")");
        } else {
            add_check(rep, "politikalar", p.hive + "\\" + p.path + "\\" + p.name,
                      "fail", "değer " + std::to_string(*v) + " (hedef " +
                      std::to_string(p.value) + ")");
        }
    }
}

// --- alan adları (hosts) ----------------------------------------------------
static void audit_domains(AuditReport& rep, SystemView& view,
                          const std::vector<std::string>& tiers) {
    auto hosts = view.hosts_entries();
    std::string all;
    for (auto& h : hosts) all += util::to_lower(h) + "\n";

    struct Scope { const char* name; std::vector<std::string>* list; };
    std::vector<Scope> scopes;
    scopes.push_back({"spy", &data::db().spy});
    scopes.push_back({"extra", &data::db().extra});
    if (std::find(tiers.begin(), tiers.end(), "update") != tiers.end())
        scopes.push_back({"update", &data::db().update});
    scopes.push_back({"thirdparty", &data::db().thirdparty_domains});

    for (auto& sc : scopes) {
        int covered = 0;
        for (auto& d : *sc.list)
            if (util::contains(all, util::to_lower(d))) covered++;
        int pct = sc.list->empty() ? 100 : covered * 100 / static_cast<int>(sc.list->size());
        add_check(rep, "alan-adları", std::string(sc.name) + "-hosts",
                  pct >= 95 ? "pass" : (pct >= 50 ? "warn" : "fail"),
                  std::to_string(covered) + "/" + std::to_string(sc.list->size()) +
                  " alan adı hosts'ta");
    }
}

// --- appx -------------------------------------------------------------------
static void audit_appx(AuditReport& rep, SystemView& view) {
    auto installed = view.appx_installed();
    std::string all;
    for (auto& a : installed) all += util::to_lower(a) + " ";
    int leaked = 0, total = 0;
    for (auto& a : data::db().appx) {
        if (a.tier == "protect") continue;
        total++;
        if (util::contains(all, util::to_lower(a.name))) leaked++;
    }
    add_check(rep, "appx", "bloatware", leaked == 0 ? "pass" : "fail",
              std::to_string(leaked) + "/" + std::to_string(total) +
              " söküm listesi uygulaması hâlâ kurulu");
}

// --- parmak izleri (editli ISO tespiti) ------------------------------------
static void audit_fingerprints(AuditReport& rep, SystemView& view) {
    auto files = view.files_present();
    std::string files_joined;
    for (auto& f : files) files_joined += util::to_lower(f) + "\n";
    const Json* entries = data::db().fingerprints_j->get("entries");

    if (entries && entries->is_arr()) {
        for (auto& fp : entries->arr) {
            FingerprintHit hit;
            hit.distro = fp->get_str("distro");
            const Json* markers = fp->get("markers");
            if (!markers || !markers->is_arr()) continue;
            for (auto& m : markers->arr) {
                int weight = static_cast<int>(m->get_num("weight", 1));
                hit.max_score += weight;
                std::string kind = m->get_str("kind");
                bool matched = false;
                if (kind == "registry") {
                    auto v = view.reg_dword(m->get_str("hive"), m->get_str("path"),
                                            m->get_str("name", "Start"));
                    matched = v.has_value();
                    // varlık işareti: değer okunabiliyorsa anahtar var
                } else if (kind == "file") {
                    matched = util::contains(files_joined,
                                             util::to_lower(m->get_str("path")));
                } else if (kind == "product_string") {
                    matched = util::contains(util::to_lower(view.product_string()),
                                             util::to_lower(m->get_str("value")));
                }
                if (matched) hit.score += weight;
            }
            double ratio = hit.max_score ? static_cast<double>(hit.score) / hit.max_score : 0;
            hit.confidence = ratio >= 0.7 ? "yüksek" : (ratio >= 0.4 ? "orta" : "düşük");
            if (hit.score > 0) rep.fingerprints.push_back(hit);
        }
    }
    std::sort(rep.fingerprints.begin(), rep.fingerprints.end(),
              [](const FingerprintHit& a, const FingerprintHit& b) {
                  return a.score > b.score; });
}

// --- update hattı (x3.3: geri açılma vektörleri dahil) ---------------------
static void audit_updates(AuditReport& rep, SystemView& view) {
    auto states = view.services();
    std::map<std::string, ServiceState> by_name;
    for (auto& s : states) by_name[s.name] = s;

    const char* update_services[] = {"wuauserv", "UsoSvc", "DoSvc", "BITS",
                                     "WaaSMedicSvc"};
    for (auto* name : update_services) {
        auto it = by_name.find(name);
        if (it == by_name.end())
            add_check(rep, "update-hattı", name, "pass", "yok");
        else
            add_check(rep, "update-hattı", name,
                      (it->second.start == 4 && !it->second.running) ? "pass" : "fail",
                      std::string("Start=") + std::to_string(it->second.start) +
                      (it->second.running ? " ÇALIŞIYOR" : ""));
    }
    // politikalar
    const char* policies[][3] = {
        {"HKLM", "SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU", "NoAutoUpdate"},
        {"HKLM", "SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate",
         "DoNotConnectToWindowsUpdateInternetLocations"},
    };
    for (auto& p : policies) {
        auto v = view.reg_dword(p[0], p[1], p[2]);
        add_check(rep, "update-hattı", p[2], (v && *v == 1) ? "pass" : "fail",
                  (v && *v == 1) ? "kilitli" : "açık");
    }
    // geri açma görevleri
    const char* reenable_tasks[] = {
        "\\Microsoft\\Windows\\WindowsUpdate\\Scheduled Start",
        "\\Microsoft\\Windows\\UpdateOrchestrator\\Schedule Scan",
        "\\Microsoft\\Windows\\WaaSMedic\\PerformRemediation",
    };
    for (auto* t : reenable_tasks)
        add_check(rep, "update-hattı", std::string("görev: ") + t,
                  view.task_exists(t) ? "fail" : "pass",
                  view.task_exists(t) ? "GERİ AÇMA vektörü duruyor" : "silinmiş");
}

// --- kernel/ETW tarafı (x3.3) -----------------------------------------------
static void audit_drivers(AuditReport& rep, SystemView& view) {
    auto loggers = view.autologgers();
    const char* wanted[] = {"AutoLogger-Diagtrack-Listener", "SQMLogger"};
    for (auto* w : wanted) {
        bool found = false; long start = -1;
        for (auto& [name, st] : loggers)
            if (util::contains(util::to_lower(name), util::to_lower(w))) {
                found = true; start = st;
            }
        if (!found) {
            // görünümden doğrudan registry oku (JsonDump 'autologgers' vermeyebilir)
            auto v = view.reg_dword("HKLM",
                "SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\\" + std::string(w),
                "Start");
            if (v) { found = true; start = *v; }
        }
        add_check(rep, "kernel-etw", w, (found && start == 0) ? "pass" : "fail",
                  found ? ("Start=" + std::to_string(start) +
                           (start == 0 ? " (kernel toplayıcı kapalı)" : " AÇIK"))
                        : "bilinmiyor (dökümde yok — kapatmak için registry)");
    }
    auto drivers = view.filter_drivers();
    std::string dj;
    for (auto& d : drivers) dj += util::to_lower(d) + "\n";
    bool wdfilter = util::contains(dj, "wdfilter");
    add_check(rep, "kernel-etw", "WdFilter (Defender filtresi)",
              wdfilter ? "warn" : "pass",
              wdfilter ? "yüksek (dosya erişimi taranıyor — perf etkisi; kapatmak extreme)"
                       : "kapalı/yok");
}

// --- svchost ağ atfı (x3.3 — kullanıcının bizzat gördüğü durum) -------------
static void audit_svchost_net(AuditReport& rep, SystemView& view) {
    auto conns = view.net_connections();
    auto pids = view.svchost_pids();
    if (conns.empty()) {
        add_check(rep, "svchost-ağ", "bağlantı", "pass", "dışarı açık bağlantı yok");
        return;
    }
    for (auto& c : conns) {
        ClassifiedConn cc;
        cc.conn = c;
        auto it = pids.find(c.pid);
        if (it != pids.end()) cc.services_in_pid = it->second;
        // bilinen servis → uç nokta eşleşmesi
        for (auto& m : data::db().svchost) {
            bool svc_match = false;
            for (auto& s : cc.services_in_pid)
                if (util::to_lower(s) == util::to_lower(m.service)) svc_match = true;
            if (svc_match) {
                cc.attribution = m.service + " — " + m.what;
                cc.verdict = m.fix;
                break;
            }
        }
        if (cc.attribution.empty() && util::contains(util::to_lower(c.process), "svchost"))
            cc.attribution = "svchost içindeki servis(ler): " +
                             util::join(cc.services_in_pid, ", ") +
                             " — tasklist /svc ile teyit et";
        if (cc.verdict.empty()) cc.verdict = "izle";
        rep.connections.push_back(cc);
    }
    int attributed = 0;
    for (auto& cc : rep.connections) if (!cc.attribution.empty()) attributed++;
    add_check(rep, "svchost-ağ", "atıf",
              rep.connections.empty() ? "pass" : (attributed ? "warn" : "fail"),
              std::to_string(rep.connections.size()) + " dış bağlantı, " +
              std::to_string(attributed) + " tanesi servis'e atfedildi");
}

// --- vanilla diff ------------------------------------------------------------
static void audit_vanilla_diff(AuditReport& rep, SystemView& view) {
    // değer-düzeyi fark: politika değerleri vanilla referansıyla karşılaştırılır
    int edited_marks = 0, checked = 0;
    for (auto& p : data::db().policies) {
        auto v = view.reg_dword(p.hive, p.path, p.name);
        if (!v) continue;  // anahtar yok: politika uygulanmamış (vanilla davranışı)
        checked++;
        if (*v == p.value && p.value != 0) edited_marks++;
        else if (*v == p.value) edited_marks++;
    }
    add_check(rep, "vanilla-diff", "imaj özgünlüğü",
              edited_marks > 8 ? "warn" : "pass",
              std::to_string(checked) + " politika değeri okundu, " +
              std::to_string(edited_marks) + " tanesi kilitli değerde — " +
              (edited_marks > 8 ? "bu imaj editli olabilir (parmak izlerine bak)"
                                : "vanilla'ya yakın"));
}

// --- performans durumu (x3) ---------------------------------------------------
static void audit_perf(AuditReport& rep, SystemView& view) {
    // registry bazlı perf girdileri: uygulanmış mı?
    int applied = 0, applicable = 0;
    for (auto& p : data::db().policies) {
        if (p.tier != "perf") continue;
        applicable++;
        auto v = view.reg_dword(p.hive, p.path, p.name);
        if (v && *v == p.value) applied++;
    }
    add_check(rep, "performans", "perf-tier politikalar",
              applicable == 0 ? "skip" : (applied == applicable ? "pass" : "warn"),
              applicable == 0 ? "perf kaydı yok" :
              std::to_string(applied) + "/" + std::to_string(applicable) +
              " uygulanmış (bkz. perf listesi — FR33THY: ölçmeden uygulama)");
}

// --- orkestrasyon --------------------------------------------------------------
AuditReport run_audit(SystemView& view, const std::string& profile) {
    AuditReport rep;
    rep.target = view.label();
    rep.profile = profile;
    rep.generated = now_str();
    const auto& tiers = data::profile_tiers(profile);

    audit_services(rep, view, tiers);
    audit_tasks(rep, view, tiers);
    audit_policies(rep, view, tiers);
    audit_domains(rep, view, tiers);
    audit_appx(rep, view);
    audit_fingerprints(rep, view);
    audit_updates(rep, view);
    audit_drivers(rep, view);
    audit_svchost_net(rep, view);
    audit_vanilla_diff(rep, view);
    audit_perf(rep, view);

    // skor: pass=1, warn=0.5
    double s = rep.passed + 0.5 * rep.warned;
    double max_s = rep.total;
    rep.score = max_s > 0 ? static_cast<int>(100.0 * s / max_s) : 100;
    return rep;
}

// --- rapor üretimi ---------------------------------------------------------------
static std::string html_escape(const std::string& s) {
    return util::replace_all(util::replace_all(util::replace_all(s, "&", "&amp;"),
                                               "<", "&lt;"), ">", "&gt;");
}

JsonPtr report_json(const AuditReport& rep) {
    auto root = std::make_shared<Json>();
    root->type = Json::Type::Obj;
    auto put = [&root](const std::string& k, const std::string& v) {
        auto j = std::make_shared<Json>();
        j->type = Json::Type::Str; j->str = v;
        root->obj.emplace_back(k, j);
    };
    put("target", rep.target);
    put("profile", rep.profile);
    put("generated", rep.generated);
    auto mk_num = [](double n) {
        auto j = std::make_shared<Json>();
        j->type = Json::Type::Num; j->num = n;
        return j;
    };
    root->obj.emplace_back("score", mk_num(rep.score));
    root->obj.emplace_back("passed", mk_num(rep.passed));
    root->obj.emplace_back("failed", mk_num(rep.failed));
    root->obj.emplace_back("warned", mk_num(rep.warned));
    root->obj.emplace_back("total", mk_num(rep.total));

    auto checks = std::make_shared<Json>();
    checks->type = Json::Type::Arr;
    for (auto& c : rep.checks) {
        auto j = std::make_shared<Json>();
        j->type = Json::Type::Obj;
        auto s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = c.module;
        j->obj.emplace_back("module", s);
        s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = c.id;
        j->obj.emplace_back("id", s);
        s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = c.status;
        j->obj.emplace_back("status", s);
        s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = c.detail;
        j->obj.emplace_back("detail", s);
        checks->arr.push_back(j);
    }
    root->obj.emplace_back("checks", checks);

    auto fps = std::make_shared<Json>();
    fps->type = Json::Type::Arr;
    for (auto& f : rep.fingerprints) {
        auto j = std::make_shared<Json>();
        j->type = Json::Type::Obj;
        auto s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = f.distro;
        j->obj.emplace_back("distro", s);
        s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = f.confidence;
        j->obj.emplace_back("confidence", s);
        auto n = std::make_shared<Json>(); n->type = Json::Type::Num; n->num = f.score;
        j->obj.emplace_back("score", n);
        n = std::make_shared<Json>(); n->type = Json::Type::Num; n->num = f.max_score;
        j->obj.emplace_back("max", n);
        fps->arr.push_back(j);
    }
    root->obj.emplace_back("fingerprints", fps);

    auto conns = std::make_shared<Json>();
    conns->type = Json::Type::Arr;
    for (auto& cc : rep.connections) {
        auto j = std::make_shared<Json>();
        j->type = Json::Type::Obj;
        auto s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = cc.conn.process;
        j->obj.emplace_back("process", s);
        s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = cc.conn.remote;
        j->obj.emplace_back("remote", s);
        s = std::make_shared<Json>(); s->type = Json::Type::Str;
        s->str = util::join(cc.services_in_pid, ",");
        j->obj.emplace_back("services", s);
        s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = cc.attribution;
        j->obj.emplace_back("attribution", s);
        s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = cc.verdict;
        j->obj.emplace_back("verdict", s);
        conns->arr.push_back(j);
    }
    root->obj.emplace_back("connections", conns);
    return root;
}

std::string report_html(const AuditReport& rep) {
    std::ostringstream o;
    o << "<!DOCTYPE html><html lang=\"tr\"><head><meta charset=\"utf-8\">"
      << "<title>IWX Denetim Raporu — " << html_escape(rep.target) << "</title>"
      << "<style>"
      << "body{font-family:system-ui,sans-serif;background:#0d1117;color:#e6edf3;"
         "margin:0;padding:24px;line-height:1.5}"
      << "h1,h2{color:#58a6ff} .card{background:#161b22;border:1px solid #30363d;"
         "border-radius:8px;padding:16px;margin:12px 0}"
      << ".pass{color:#3fb950}.fail{color:#f85149}.warn{color:#d29922}.skip{color:#8b949e}"
      << "table{width:100%;border-collapse:collapse;font-size:14px}"
      << "td,th{padding:6px 10px;border-bottom:1px solid #21262d;text-align:left}"
      << ".bar{height:10px;background:#21262d;border-radius:5px;overflow:hidden}"
      << ".bar>div{height:100%;background:linear-gradient(90deg,#f85149,#d29922,#3fb950)}"
      << "</style></head><body>";
    o << "<h1>IWX — Windows ISO Kontrolcüsü</h1>";
    o << "<div class=\"card\"><b>Hedef:</b> " << html_escape(rep.target)
      << " · <b>Profil:</b> " << html_escape(rep.profile)
      << " · <b>Tarih:</b> " << html_escape(rep.generated) << "<br>"
      << "<b>Skor:</b> " << rep.score << "/100 · geçti " << rep.passed
      << " · KALDI " << rep.failed << " · uyarı " << rep.warned
      << "<div class=\"bar\"><div style=\"width:" << rep.score << "%\"></div></div></div>";

    if (!rep.fingerprints.empty()) {
        o << "<div class=\"card\"><h2>Editli ISO parmak izleri</h2><ul>";
        for (auto& f : rep.fingerprints)
            o << "<li><b>" << html_escape(f.distro) << "</b> — güven " << f.confidence
              << " (skor " << f.score << "/" << f.max_score << ")</li>";
        o << "</ul></div>";
    }
    if (!rep.connections.empty()) {
        o << "<div class=\"card\"><h2>svchost ağ atfı (x3.3)</h2><table>"
          << "<tr><th>Süreç</th><th>Uzak</th><th>İçindeki servisler</th><th>Teşhis</th></tr>";
        for (auto& cc : rep.connections)
            o << "<tr><td>" << html_escape(cc.conn.process) << "</td><td>"
              << html_escape(cc.conn.remote) << "</td><td>"
              << html_escape(util::join(cc.services_in_pid, ", ")) << "</td><td>"
              << html_escape(cc.attribution) << "</td></tr>";
        o << "</table></div>";
    }
    o << "<div class=\"card\"><h2>Denetim kalemleri</h2><table>"
      << "<tr><th>Modül</th><th>Kalem</th><th>Durum</th><th>Detay</th></tr>";
    for (auto& c : rep.checks)
        o << "<tr><td>" << html_escape(c.module) << "</td><td>" << html_escape(c.id)
          << "</td><td class=\"" << c.status << "\">" << c.status << "</td><td>"
          << html_escape(c.detail) << "</td></tr>";
    o << "</table></div>";
    o << "<p style=\"color:#8b949e\">IWX v" << VERSION
      << " — tek ikili C++ motor · isowx</p></body></html>";
    return o.str();
}

bool write_report(const AuditReport& rep, const fs::path& outdir) {
    std::error_code ec;
    fs::create_directories(outdir, ec);
    bool ok = util::write_file(outdir / "rapor.json", rep.target.empty()
        ? report_json(rep)->dump(1) : report_json(rep)->dump(1));
    ok = util::write_file(outdir / "index.html", report_html(rep)) && ok;
    return ok;
}

}  // namespace audit
}  // namespace iwx
