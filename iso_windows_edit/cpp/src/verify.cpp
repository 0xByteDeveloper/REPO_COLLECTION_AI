// verify.cpp — doğrulama döngüsü (DEV_Arastirma E.3):
// 1) tshark ile N dakika dinle → 2) DNS/SNI'dan alan adı çıkar →
// 3) liste karşılaştır → 4) kalan telemetriyi sınıfla → rapor
// + sysdelta yaklaşımı: snapshot → diff → Microsoft geri açma tespiti
#include "modules.hpp"

namespace iwx {
namespace verify {

// tshark alan adı çıkarımı: DNS sorguları + TLS SNI
static std::vector<std::string> extract_domains_from_tsv(const std::string& tsv) {
    std::vector<std::string> out;
    std::set<std::string> seen;
    for (auto& line : util::split(tsv, '\n')) {
        auto t = util::trim(line);
        if (t.empty() || t[0] == '#') continue;
        // beklenen format: <alan adı> (tshark -T fields -e dns.qry.name -e tls.handshake.extensions_server_name)
        auto cols = util::split(t, '\t');
        for (auto& c : cols) {
            std::string d = util::to_lower(util::trim(c));
            if (d.empty()) continue;
            // FQDN filtresi
            if (d.find('.') == std::string::npos) continue;
            if (d.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-_") !=
                std::string::npos)
                continue;
            // alt alan adlarını köke indir (settings-win.data.microsoft.com → microsoft.com)
            if (seen.insert(d).second) out.push_back(d);
        }
    }
    return out;
}

static bool domain_matches(const std::string& observed, const std::string& blocked) {
    return observed == blocked || util::ends_with(observed, "." + blocked);
}

JsonPtr classify_domains(const std::vector<std::string>& observed) {
    auto root = std::make_shared<Json>();
    root->type = Json::Type::Obj;

    struct ClassList {
        const char* name;
        std::vector<std::string>* list;
        const char* verdict;
    };
    std::vector<ClassList> classes = {
        {"spy_bloke", &data::db().spy, "ENGELLENMELİYDİ — hosts/firewall kaçtı"},
        {"extra_bloke", &data::db().extra, "ek Microsoft ucu — blok önerilir"},
        {"update_bloke", &data::db().update, "update hattı — kilit profilindeysem kaçak"},
        {"thirdparty_bloke", &data::db().thirdparty_domains, "3. parti telemetri (NVIDIA/VS/Chrome)"},
    };

    std::set<std::string> classified;
    auto mk_arr = [&](const char* key) {
        auto a = std::make_shared<Json>();
        a->type = Json::Type::Arr;
        root->obj.emplace_back(key, a);
        return a;
    };
    auto unclassified = mk_arr("bilinen_disi");

    for (auto& obs : observed) {
        bool matched = false;
        for (auto& cl : classes) {
            for (auto& b : *cl.list) {
                if (domain_matches(obs, b)) {
                    auto j = std::make_shared<Json>();
                    j->type = Json::Type::Obj;
                    auto s = std::make_shared<Json>(); s->type = Json::Type::Str;
                    s->str = obs;
                    j->obj.emplace_back("domain", s);
                    s = std::make_shared<Json>(); s->type = Json::Type::Str;
                    s->str = cl.verdict;
                    j->obj.emplace_back("verdict", s);
                    // hangi listeye ekleneceğini bul
                    for (auto& [k, v] : root->obj) {
                        if (k == cl.name) { v->arr.push_back(j); break; }
                    }
                    matched = true;
                    break;
                }
            }
            if (matched) break;
        }
        if (!matched) {
            // beyaz liste (login/saat/sertifika) kontrolü
            static const char* whitelist[] = {"time.windows.com", "crl.microsoft.com",
                                              "ocsp.digicert.com", "crt.verisign.com",
                                              "login.live.com", "licensing.mp.microsoft.com"};
            bool white = false;
            for (auto* w : whitelist)
                if (domain_matches(obs, w)) white = true;
            auto j = std::make_shared<Json>();
            j->type = Json::Type::Str;
            j->str = obs + (white ? " (beyaz liste: beklenen)" : " (ARAŞTIR — kim bağlı?)");
            unclassified->arr.push_back(j);
        }
    }
    // boş sınıf anahtarlarını garanti et
    for (auto& cl : classes) {
        bool found = false;
        for (auto& [k, v] : root->obj) if (k == cl.name) found = true;
        if (!found) mk_arr(cl.name);
    }
    return root;
}

// tshark döngüsü: ya pcap dinle ya hazır TSV oku
int tshark_verify(int seconds, const fs::path& from_tsv, const fs::path& out_json) {
    std::string tsv;
    if (!from_tsv.empty()) {
        if (!util::read_file(from_tsv, tsv)) {
            std::cerr << "okunamadı: " << from_tsv << "\n";
            return 1;
        }
    } else {
        if (!util::have_tool("tshark")) {
            std::cerr << "tshark yok — kur: sudo apt install tshark "
                         "(veya Windows'ta Wireshark) — ya da --from-tsv ile hazır veri ver\n";
            return 1;
        }
        std::cout << "tshark dinleniyor (" << seconds << " sn)... tarayıcı/uygulama kullan\n";
        std::string cmd = "timeout " + std::to_string(seconds) +
            " tshark -i any -T fields -e dns.qry.name "
            "-e tls.handshake.extensions_server_name -Y 'dns || tls.handshake.type==1' 2>/dev/null";
        tsv = util::run_capture(cmd);
    }
    auto domains = extract_domains_from_tsv(tsv);
    std::cout << domains.size() << " benzersiz alan adı gözlendi\n";

    auto result = classify_domains(domains);
    // özet
    auto summary = std::make_shared<Json>();
    summary->type = Json::Type::Obj;
    auto mk = [&](const char* k, double n) {
        auto j = std::make_shared<Json>(); j->type = Json::Type::Num; j->num = n;
        summary->obj.emplace_back(k, j);
    };
    for (auto& [k, v] : result->obj)
        mk(k.c_str(), static_cast<double>(v->is_arr() ? v->arr.size() : 0));
    result->obj.emplace_back("ozet", summary);

    std::string out = result->dump(1);
    if (out_json.empty()) {
        std::cout << out << "\n";
    } else {
        util::write_file(out_json, out);
        std::cout << "yazıldı: " << out_json << "\n";
    }
    return 0;
}

// ---------------------------------------------------------------------------
// sysdelta — regresyon tespiti: durum anlık görüntüsü → sonra karşılaştır
// ---------------------------------------------------------------------------
static JsonPtr snapshot(SystemView& view) {
    auto root = std::make_shared<Json>();
    root->type = Json::Type::Obj;
    auto svcs = std::make_shared<Json>();
    svcs->type = Json::Type::Obj;
    for (auto& s : view.services()) {
        auto j = std::make_shared<Json>();
        j->type = Json::Type::Num;
        j->num = static_cast<double>(s.start);
        svcs->obj.emplace_back(s.name, j);
    }
    root->obj.emplace_back("services", svcs);

    auto regs = std::make_shared<Json>();
    regs->type = Json::Type::Obj;
    for (auto& p : data::db().policies) {
        auto v = view.reg_dword(p.hive, p.path, p.name);
        if (!v) continue;
        auto j = std::make_shared<Json>();
        j->type = Json::Type::Num;
        j->num = static_cast<double>(*v);
        regs->obj.emplace_back(p.hive + "\\" + p.path + "\\" + p.name, j);
    }
    root->obj.emplace_back("registry", regs);
    return root;
}

int sysdelta(SystemView& view, const fs::path& baseline, const fs::path& out) {
    if (!fs::exists(baseline)) {
        // anlık görüntü al
        auto snap = snapshot(view);
        util::write_file(baseline, snap->dump(1));
        std::cout << "taban anlık görüntü alındı: " << baseline
                  << "\n(şimdi bir süre bekle / yeniden başlat, sonra tekrar çalıştır)\n";
        return 0;
    }
    JsonPtr base = json_load(baseline);
    if (!base) { std::cerr << "taban bozuk\n"; return 1; }
    auto now = snapshot(view);

    std::ostringstream report;
    report << "IWX sysdelta — regresyon raporu (geri açılma tespiti)\n"
           << "=====================================================\n";
    int regressions = 0;

    auto bs = base->get("services"), ns = now->get("services");
    if (bs && ns) {
        for (auto& [name, bv] : ns->obj) {
            const Json* b = nullptr;
            for (auto& [n2, v2] : bs->obj) if (n2 == name) b = v2.get();
            if (!b) continue;
            long bval = static_cast<long>(b->num), nval =
                static_cast<long>(bv->num);
            if (bval == 4 && nval != 4) {
                report << "[SERVİS GERİ AÇILDI] " << name << ": Start "
                       << bval << " → " << nval << "\n";
                regressions++;
            }
        }
    }
    auto br = base->get("registry"), nr = now->get("registry");
    if (br && nr) {
        for (auto& [key, nv] : nr->obj) {
            const Json* b = nullptr;
            for (auto& [k2, v2] : br->obj) if (k2 == key) b = v2.get();
            if (!b) continue;
            if (static_cast<long>(b->num) != static_cast<long>(nv->num)) {
                report << "[POLİTİKA DEĞİŞTİ] " << key << ": "
                       << static_cast<long>(b->num) << " → "
                       << static_cast<long>(nv->num) << "\n";
                regressions++;
            }
        }
    }
    if (regressions == 0) report << "geri açılma YOK — kilitler dayanıyor\n";
    else report << "\n" << regressions << " geri açılma! → IWX-Watchdog'u kur "
                << "(gen watchdog) ve ACL kilitlerini yenile\n";
    std::cout << report.str();
    util::write_file(out, report.str());
    return regressions == 0 ? 0 : 2;
}

}  // namespace verify
}  // namespace iwx
