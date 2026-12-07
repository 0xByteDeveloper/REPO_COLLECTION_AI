// gui.cpp — Web arayüzü API yönlendirici: /, /api/version, /api/stats, /api/plan,
// /api/audit (mock demo), /api/svchost, /api/drivers, /api/gen/watchdog, /api/data/*
#include "modules.hpp"
#include "dashboard.h"

namespace iwx {
namespace gui {

static http::Response json_response(const JsonPtr& j) {
    http::Response r;
    r.content_type = "application/json; charset=utf-8";
    r.body = j->dump(1);
    return r;
}

static JsonPtr mk_str(const std::string& s) {
    auto j = std::make_shared<Json>();
    j->type = Json::Type::Str; j->str = s;
    return j;
}
static JsonPtr mk_num(double n) {
    auto j = std::make_shared<Json>();
    j->type = Json::Type::Num; j->num = n;
    return j;
}
static JsonPtr mk_arr() {
    auto j = std::make_shared<Json>();
    j->type = Json::Type::Arr;
    return j;
}
static JsonPtr mk_obj() {
    auto j = std::make_shared<Json>();
    j->type = Json::Type::Obj;
    return j;
}

// --- /api/stats -------------------------------------------------------------
static JsonPtr stats_json() {
    auto& db = data::db();
    auto root = mk_obj();
    root->obj.emplace_back("servis", mk_num(db.services.size()));
    root->obj.emplace_back("zamanlanmış görev", mk_num(db.tasks.size()));
    root->obj.emplace_back("kayıt politikası", mk_num(db.policies.size()));
    root->obj.emplace_back("appx listesi", mk_num(db.appx.size()));
    root->obj.emplace_back("perf tweak", mk_num(db.perf.size()));
    root->obj.emplace_back("svchost eşleme", mk_num(db.svchost.size()));
    root->obj.emplace_back("spy alan adı", mk_num(db.spy.size()));
    root->obj.emplace_back("extra alan adı", mk_num(db.extra.size()));
    root->obj.emplace_back("update alan adı", mk_num(db.update.size()));
    root->obj.emplace_back("3.parti alan adı", mk_num(db.thirdparty_domains.size()));
    return root;
}

// --- /api/plan ---------------------------------------------------------------
static JsonPtr plan_json(const std::string& profile) {
    const auto& tiers = data::profile_tiers(profile);
    std::set<std::string> ts(tiers.begin(), tiers.end());
    auto root = mk_obj();
    root->obj.emplace_back("profile", mk_str(profile));

    auto modules = mk_arr();
    auto add_module = [&](const char* name, const char* scope, int count) {
        auto m = mk_obj();
        m->obj.emplace_back("module", mk_str(name));
        m->obj.emplace_back("scope", mk_str(scope));
        m->obj.emplace_back("count", mk_num(count));
        modules->arr.push_back(m);
    };
    auto count_tier = [&](const auto& list, auto&& tier_of) {
        int n = 0;
        for (auto& e : list) if (ts.count(tier_of(e))) n++;
        return n;
    };
    add_module("servis kilidi", "Start=4 + ACL DENY (kill switch)",
               count_tier(data::db().services, [](auto& s) { return s.tier; }));
    add_module("görev silme", "Unregister-ScheduledTask",
               count_tier(data::db().tasks, [](auto& t) { return t.tier; }));
    add_module("politika matrisi", "reg add / .reg dosyası",
               count_tier(data::db().policies, [](auto& p) { return p.tier; }));
    add_module("appx söküm", "Remove-AppxPackage -AllUsers",
               static_cast<int>(data::db().appx.size()));
    add_module("performans", "perf.json toggle'ları (FR33THY ölçüm disiplini)",
               static_cast<int>(data::db().perf.size()));
    add_module("update kilidi", "3 kuşak + watchdog (x3.3)", 1);
    add_module("hosts", "0.0.0.0 <domain> satırları",
               static_cast<int>(data::db().spy.size() + data::db().extra.size() +
                                data::db().update.size() +
                                data::db().thirdparty_domains.size()));
    root->obj.emplace_back("modules", modules);
    return root;
}

// --- istek işleyici ------------------------------------------------------------
http::Response handle(const http::Request& req) {
    http::Response r;
    const std::string& p = req.path;

    if (p == "/" || p == "/index.html") {
        r.body = gui::DASHBOARD_HTML;
        return r;
    }
    if (p == "/api/version") {
        auto j = mk_obj();
        j->obj.emplace_back("version", mk_str(VERSION));
        j->obj.emplace_back("engine", mk_str("C++ tek ikili (iwx)"));
        auto& db = data::db();
        j->obj.emplace_back("entries", mk_num(db.total_entries()));
        j->obj.emplace_back("domains",
            mk_num(db.spy.size() + db.extra.size() + db.update.size() +
                   db.thirdparty_domains.size()));
        return json_response(j);
    }
    if (p == "/api/stats") return json_response(stats_json());
    if (p == "/api/plan") {
        std::string profile = "aggressive";
        if (util::contains(req.query, "profile=")) {
            profile = req.query.substr(req.query.find("profile=") + 8);
            profile = profile.substr(0, profile.find('&'));
        }
        return json_response(plan_json(profile));
    }
    if (p == "/api/svchost") {
        auto arr = mk_arr();
        for (auto& m : data::db().svchost) {
            auto j = mk_obj();
            j->obj.emplace_back("service", mk_str(m.service));
            j->obj.emplace_back("group", mk_str(m.group));
            j->obj.emplace_back("what", mk_str(m.what));
            j->obj.emplace_back("fix", mk_str(m.fix));
            arr->arr.push_back(j);
        }
        auto root = mk_obj();
        root->obj.emplace_back("mappings", arr);
        return json_response(root->get("mappings") ? arr : arr);
    }
    if (p == "/api/drivers") {
        auto arr = mk_arr();
        if (const Json* entries = data::db().drivers_j->get("entries"))
            for (auto& e : entries->arr) arr->arr.push_back(e);
        return json_response(arr);
    }
    if (p == "/api/audit") {
        // mode=vanilla|editli — mock denetim (dashboard ② sekmesi)
        bool edited = util::contains(req.query, "mode=editli");
        std::string profile = "aggressive";
        if (util::contains(req.query, "profile=")) {
            profile = req.query.substr(req.query.find("profile=") + 8);
            profile = profile.substr(0, profile.find('&'));
        }
        MockSystemView view(edited, edited ? "AtlasOS" : "",
                            edited ? "editli imaj — Atlas benzeri (simülasyon)"
                                   : "vanilla Windows 11 (simülasyon)");
        auto rep = audit::run_audit(view, profile);
        return json_response(audit::report_json(rep));
    }
    if (p == "/api/gen/watchdog") {
        std::string ps = gen::watchdog_ps1();
        auto j = mk_obj();
        j->obj.emplace_back("file", mk_str("IWX-Watchdog.ps1"));
        j->obj.emplace_back("bytes", mk_num(static_cast<double>(ps.size())));
        j->obj.emplace_back("preview", mk_str(ps.substr(0, 1600)));
        util::write_file("IWX-Watchdog.ps1", ps);
        return json_response(j);
    }
    if (util::starts_with(p, "/api/data/")) {
        std::string what = p.substr(10);
        auto& db = data::db();
        JsonPtr src;
        if (what == "services") src = db.services_j;
        else if (what == "tasks") src = db.tasks_j;
        else if (what == "registry") src = db.registry_j;
        else if (what == "perf") src = db.perf_j;
        else if (what == "drivers") src = db.drivers_j;
        else if (what == "vanilla") src = db.vanilla_j;
        else if (what == "watchdog") src = db.watchdog_j;
        else if (what == "svchost") src = db.svchost_j;
        if (src) return json_response(src);
        r.status = 404;
        r.body = "{\"error\":\"bilinmeyen liste\"}";
        r.content_type = "application/json";
        return r;
    }

    r.status = 404;
    r.body = "<h1>404</h1><p>IWX: <code>/</code> ana sayfa, <code>/api/*</code> uçları</p>";
    return r;
}

int run_gui(uint16_t preferred_port) {
    http::Server server(&handle);
    return server.listen_loop(preferred_port);
}

}  // namespace gui
}  // namespace iwx
