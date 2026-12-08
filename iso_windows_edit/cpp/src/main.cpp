// main.cpp — iwx CLI girişi: denetle → kilitle → üret → izle → doğrula → GUI
// Kullanım: iwx <komut> [seçenekler]   (yardım: iwx help)
#include "modules.hpp"
#include <cstring>

namespace iwx {

static void print_version() {
    std::cout << "iso_windows_edit (IWX) — Windows ISO kontrolcüsü v" << VERSION
              << "\nC++ tek ikili · gömülü veri tabanı · gömülü web arayüzü\n";
}

static void print_help() {
    print_version();
    std::cout <<
        "\nKOMUTLAR\n"
        "  selfcheck          gömülü veri tabanını doğrula\n"
        "  list <ne>          listeleri göster: services|tasks|registry|appx|perf|\n"
        "                     svchost|drivers|watchdog|vanilla|domains\n"
        "  audit <hedef>      imaj/canlı döküm denetle\n"
        "                     hedef: iwx-live.json (canlı döküm) | uygulanmış imaj\n"
        "                     dizini | demo (mock simülasyon)\n"
        "  demo               örnek denetim raporları üret (vanilla + editli)\n"
        "  gen <ne> -o dosya  üret: hosts|firewall|powershell|reg|simplewall|\n"
        "                     adguard|unattend|playbook|watchdog\n"
        "  iso scan <iso>     ISO'yu ayıkla + özet (editli kestirme tespit)\n"
        "  iso wiminfo <wim>  WIM/ESD sürüm/editions dökümü\n"
        "  iso apply <wim> <dizin> [index]   WIM'i dizine uygula\n"
        "  iso esd2wim <esd> <wim>           ESD → WIM (LZX) dönüşümü\n"
        "  iso capture <dizin> <wim>         dizinden WIM üret\n"
        "  iso capture-live <wim> [ad]        MEVCUT YÜKLÜ Windows'u (C:\) yakala —\n"
        "                                     dism /Capture-Image (yöntemler §13.2)\n"
        "  iso rebuild <dizin> <iso>         ISO'yu yeniden üret (oscdmg/xorriso)\n"
        "  monitor net        canlı ağ süreç haritası (svchost atfıyla)\n"
        "  monitor wuwatch    update geri açılma bekçisi (x3.3, Windows)\n"
        "  monitor etw        ETW/autologger kernel denetimi (x3.3)\n"
        "  verify [--seconds N] [--from-tsv dosya]   tshark doğrulama döngüsü\n"
        "  verify delta [taban.json]                sysdelta regresyon tespiti\n"
        "  gui [--port N]     web arayüzü — 127.0.0.1:BOŞ PORT (port verilmezse\n"
        "                     işletim sistemi boş port atar ve adresi yazar)\n"
        "\nSEÇENEKLER\n"
        "  --profile safe|aggressive|maximum   kapanış profili (varsayılan aggressive)\n"
        "  --permanent                         servis ACL kilitleri kalıcı\n"
        "  --scope spy,extra,update,thirdparty hosts kapsamı\n";
}

static int cmd_selfcheck() {
    auto& db = data::db();
    int errors = 0;
    if (db.services.empty() || db.tasks.empty() || db.policies.empty()) {
        std::cerr << "HATA: temel listeler boş\n";
        errors++;
    }
    for (auto& p : db.policies)
        if (p.hive != "HKLM" && p.hive != "HKCU") {
            std::cerr << "HATA: politika kovanı bozuk: " << p.hive << "\n";
            errors++;
        }
    if (db.spy.empty() || db.update.empty()) {
        std::cerr << "HATA: alan adı listeleri boş\n";
        errors++;
    }
    if (errors) return 1;
    std::cout << "Veri tabanı doğrulandı:\n"
              << "  servisler            " << db.services.size() << "\n"
              << "  görevler             " << db.tasks.size() << "\n"
              << "  politikalar          " << db.policies.size() << "\n"
              << "  appx                 " << db.appx.size() << "\n"
              << "  perf                 " << db.perf.size() << "\n"
              << "  svchost eşleme       " << db.svchost.size() << "\n"
              << "  spy alan adı         " << db.spy.size() << "\n"
              << "  extra alan adı       " << db.extra.size() << "\n"
              << "  update alan adı      " << db.update.size() << "\n"
              << "  3.parti alan adı     " << db.thirdparty_domains.size() << "\n"
              << "  TOPLAM               " << db.total_entries() << " kayıt\n";
    return 0;
}

static int cmd_list(const std::vector<std::string>& args) {
    if (args.empty()) { std::cerr << "ne: services|tasks|registry|appx|perf|svchost|drivers|watchdog|vanilla|domains\n"; return 1; }
    auto& db = data::db();
    const std::string& what = args[0];
    if (what == "services") {
        std::cout << "SERVİS                                        TİER         NE İŞE YARAR\n";
        for (auto& s : db.services)
            std::cout << std::left << std::setw(46) << s.name << std::setw(13)
                      << s.tier << s.role << "\n";
    } else if (what == "tasks") {
        for (auto& t : db.tasks)
            std::cout << "[" << std::setw(11) << t.tier << "] " << t.path
                      << "  — " << t.purpose << "\n";
    } else if (what == "registry") {
        for (auto& p : db.policies)
            std::cout << "[" << std::setw(11) << p.tier << "] " << p.hive << "\\"
                      << p.path << "\\" << p.name << " = " << p.value
                      << "  — " << p.purpose << "\n";
    } else if (what == "appx") {
        for (auto& a : db.appx)
            std::cout << "[" << std::setw(9) << a.tier << "] " << a.name << "\n";
    } else if (what == "perf") {
        std::cout << "PERF TWEAK                                   TİER       RAM            ETKİ\n";
        for (auto& p : db.perf)
            std::cout << std::left << std::setw(45) << p.name.substr(0, 44)
                      << std::setw(11) << p.tier << std::setw(15) << p.ram
                      << p.effect << "\n";
    } else if (what == "svchost") {
        std::cout << "KULLANICI GÖZLEMİ ÇÖZÜMÜ (x3.3): svchost bir kılıftır, suçlu İÇİNDEKİ servistir\n\n";
        for (auto& m : db.svchost) {
            std::cout << "▸ " << m.service << "  (" << m.group << ")\n"
                      << "  ne: " << m.what << "\n"
                      << "  uçlar: " << util::join(m.endpoints, ", ") << "\n"
                      << "  çözüm: " << m.fix << "\n\n";
        }
    } else if (what == "drivers") {
        std::cout << "KERNEL/ETW TARAFI (x3.3) — 'kernel telemetri sürücüsü' YOK, ETW oturumları VAR\n\n";
        if (const Json* entries = data::db().drivers_j->get("entries"))
            for (auto& e : entries->arr)
                std::cout << "▸ " << e->get_str("name") << " [" << e->get_str("kind") << "]\n"
                          << "  ne: " << e->get_str("what") << "\n"
                          << "  denetle: " << e->get_str("check") << "\n"
                          << "  çözüm: " << e->get_str("fix") << "\n"
                          << "  risk: " << e->get_str("risk") << "\n\n";
    } else if (what == "watchdog") {
        const Json* w = data::db().watchdog_j.get();
        std::cout << "UPDATE GERİ AÇMA VEKTÖRLERİ (x3.3 — 'kapatsan bile zorla açması')\n"
                  << w->get_str("purpose") << "\n\n";
        if (const Json* v = w->get("vectors"))
            for (auto& e : v->arr) {
                std::cout << "▸ " << e->get_str("vector") << "\n"
                          << "  nasıl: " << e->get_str("how") << "\n"
                          << "  önlem: " << e->get_str("counter") << "\n\n";
            }
        std::cout << "Bekçi: gen watchdog → IWX-Watchdog.ps1 (5 dk'da bir denetler)\n";
    } else if (what == "vanilla") {
        std::cout << "VANILLA DIFF — fabrika değerleri vs kilitli değerler\n";
        if (const Json* entries = data::db().vanilla_j->get("entries"))
            for (auto& e : entries->arr)
                std::cout << "▸ " << e->get_str("policy") << ": vanilla="
                          << e->get_str("vanilla") << " → kilitli="
                          << e->get_str("locked") << "  (" << e->get_str("meaning") << ")\n";
    } else if (what == "domains") {
        std::string scope = args.size() > 1 ? args[1] : "spy";
        if (scope == "spy")
            for (auto& d : data::db().spy) std::cout << d << "\n";
        else if (scope == "extra")
            for (auto& d : data::db().extra) std::cout << d << "\n";
        else if (scope == "update")
            for (auto& d : data::db().update) std::cout << d << "\n";
        else if (scope == "thirdparty")
            for (size_t i = 0; i < data::db().thirdparty_domains.size(); ++i)
                std::cout << data::db().thirdparty_domains[i] << " ("
                          << data::db().thirdparty_labels[i] << ")\n";
        else { std::cerr << "kapsam: spy|extra|update|thirdparty\n"; return 1; }
    } else {
        std::cerr << "bilinmeyen liste: " << what << "\n";
        return 1;
    }
    return 0;
}

static std::unique_ptr<SystemView> make_view(const std::string& target) {
    fs::path p(target);
    if (target == "demo-vanilla")
        return std::make_unique<MockSystemView>(false, "", "vanilla Windows 11 (demo)");
    if (target == "demo-editli" || target == "demo")
        return std::make_unique<MockSystemView>(true, "AtlasOS", "editli imaj (demo)");
    if (p.extension() == ".json")
        return std::make_unique<JsonDumpView>(p);
    if (fs::is_directory(p))
        return std::make_unique<JsonDumpView>(p / "iwx-live.json");  // offline döküm beklentisi
    throw std::runtime_error(
        "hedef anlaşılamadı: " + target +
        " (.json canlı döküm · demo · dizin imaj kökü — önce tools/IWX-OfflineDump.ps1)");
}

static int cmd_audit(const std::vector<std::string>& args) {
    std::string target, profile = "aggressive", out = "iwx-rapor";
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--profile" && i + 1 < args.size()) profile = args[++i];
        else if (args[i] == "--out" && i + 1 < args.size()) out = args[++i];
        else target = args[i];
    }
    if (target.empty()) { std::cerr << "hedef ver (iwx audit <hedef>)\n"; return 1; }
    try {
        auto view = make_view(target);
        auto rep = audit::run_audit(*view, profile);
        audit::write_report(rep, out);
        std::cout << "Skor: " << rep.score << "/100 · açık: " << rep.failed
                  << " · kapalı: " << rep.passed << " · uyarı: " << rep.warned << "\n";
        for (auto& f : rep.fingerprints)
            std::cout << "  Parmak izi: " << f.distro << " (" << f.confidence
                      << ", skor " << f.score << "/" << f.max_score << ")\n";
        std::cout << "Rapor: " << out << "/index.html + rapor.json\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}

static int cmd_demo(const std::vector<std::string>& args) {
    std::string profile = "aggressive", out = "reports/demo";
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--profile" && i + 1 < args.size()) profile = args[++i];
        else if (args[i] == "--out" && i + 1 < args.size()) out = args[++i];
    }
    for (auto& [label, edited, distro, sub] :
         std::vector<std::tuple<std::string, bool, std::string, std::string>>{
             {"vanilla Windows 11 (denetim)", false, "", "vanilla"},
             {"editli imaj — Atlas benzeri (denetim)", true, "AtlasOS", "editli"}}) {
        MockSystemView view(edited, distro, label);
        auto rep = audit::run_audit(view, profile);
        audit::write_report(rep, out + "/" + sub);
        std::cout << "[" << label << "] skor " << rep.score << "/100 · açık "
                  << rep.failed << " · kapalı " << rep.passed << "\n";
    }
    // uygulama paketi
    util::write_file(out + "/apply/IWX-Apply.ps1", gen::powershell_full(profile, false));
    util::write_file(out + "/apply/IWX-Harden.reg", gen::reg_file(profile));
    util::write_file(out + "/apply/hosts", gen::hosts("spy,extra,thirdparty"));
    util::write_file(out + "/apply/firewall.ps1", gen::firewall());
    util::write_file(out + "/apply/IWX-Watchdog.ps1", gen::watchdog_ps1());
    util::write_file(out + "/apply/simplewall.xml", gen::simplewall_xml());
    util::write_file(out + "/apply/adguard.txt", gen::adguard_filter());
    util::write_file(out + "/apply/autounattend.xml", gen::unattend_xml());
    util::write_file(out + "/apply/iwx-playbook.ame.json", gen::ame_playbook(profile));
    std::cout << "Demo + uygulama paketi: " << out << "/\n";
    return 0;
}

static int cmd_gen(const std::vector<std::string>& args) {
    if (args.empty()) { std::cerr << "ne üretilecek: hosts|firewall|powershell|reg|simplewall|adguard|unattend|playbook|watchdog\n"; return 1; }
    std::string what = args[0], out, profile = "aggressive", scope = "spy,extra,thirdparty";
    bool permanent = false;
    for (size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "-o" && i + 1 < args.size()) out = args[++i];
        else if (args[i] == "--profile" && i + 1 < args.size()) profile = args[++i];
        else if (args[i] == "--scope" && i + 1 < args.size()) scope = args[++i];
        else if (args[i] == "--permanent") permanent = true;
    }
    if (out.empty()) { std::cerr << "-o dosya gerekli\n"; return 1; }
    std::string text;
    if (what == "hosts") text = gen::hosts(scope);
    else if (what == "firewall") text = gen::firewall();
    else if (what == "powershell") text = gen::powershell_full(profile, permanent);
    else if (what == "reg") text = gen::reg_file(profile);
    else if (what == "simplewall") text = gen::simplewall_xml();
    else if (what == "adguard") text = gen::adguard_filter();
    else if (what == "unattend") text = gen::unattend_xml();
    else if (what == "playbook") text = gen::ame_playbook(profile);
    else if (what == "watchdog") text = gen::watchdog_ps1();
    else { std::cerr << "bilinmeyen: " << what << "\n"; return 1; }
    if (!util::write_file(out, text)) { std::cerr << "yazılamadı: " << out << "\n"; return 1; }
    std::cout << "üretildi: " << out << " (" << text.size() << " bayt, "
              << std::count(text.begin(), text.end(), '\n') << " satır)\n";
    return 0;
}

static int cmd_iso(const std::vector<std::string>& args) {
    if (args.empty()) { std::cerr << "iwx iso scan|wiminfo|apply|esd2wim|capture|rebuild ...\n"; return 1; }
    try {
        const std::string& what = args[0];
        if (what == "scan" && args.size() >= 3) {
            auto j = iso::quick_scan(args[1], args[2]);
            std::cout << j->dump(1) << "\n";
        } else if (what == "wiminfo" && args.size() >= 2) {
            std::cout << iso::wim_info(args[1]) << "\n";
        } else if (what == "apply" && args.size() >= 3) {
            int index = args.size() > 3 ? std::atoi(args[3].c_str()) : 1;
            iso::apply_wim(args[1], args[2], index);
            std::cout << "uygulandı: " << args[2] << "\n";
        } else if (what == "esd2wim" && args.size() >= 3) {
            iso::esd_to_wim(args[1], args[2]);
            std::cout << "WIM üretildi: " << args[2] << "\n";
        } else if (what == "capture" && args.size() >= 4) {
            iso::capture_wim(args[1], args[2], args[3]);
            std::cout << "WIM yakalandı: " << args[2] << "\n";
        } else if (what == "capture-live" && args.size() >= 3) {
            iso::capture_live(args[1], args.size() >= 4 ? args[2] : "CanliWindows");
            std::cout << "CANLI Windows WIM'e yakalandı: " << args[1]
                      << "\nSonraki: iwx iso rebuild <dizin> <iso> (boot.wim ekle!)\n";
        } else if (what == "rebuild" && args.size() >= 3) {
            iso::rebuild_iso(args[1], args[2]);
            std::cout << "ISO üretildi: " << args[2] << "\n";
        } else {
            std::cerr << "eksik parametre\n";
            return 1;
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}

static int cmd_monitor(const std::vector<std::string>& args) {
    if (args.empty()) { std::cerr << "iwx monitor net|wuwatch|etw\n"; return 1; }
    if (args[0] == "net") {
        std::cout << monitor::net_snapshot()->dump(1) << "\n";
        return 0;
    }
    if (args[0] == "wuwatch") {
        int interval = 300;
        for (size_t i = 1; i + 1 < args.size(); ++i)
            if (args[i] == "--interval") interval = std::atoi(args[i + 1].c_str());
        return monitor::wu_watchdog_loop(interval, false);
    }
    if (args[0] == "etw") return monitor::etw_audit();
    std::cerr << "bilinmeyen: " << args[0] << "\n";
    return 1;
}

static int cmd_verify(const std::vector<std::string>& args) {
    if (!args.empty() && args[0] == "delta") {
        fs::path baseline = "iwx-delta-taban.json", out = "iwx-delta-rapor.txt";
        LiveView view("canlı");
        return verify::sysdelta(view, baseline, out);
    }
    int seconds = 120;
    fs::path from_tsv, out_json = "iwx-verify.json";
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--seconds" && i + 1 < args.size()) seconds = std::atoi(args[++i].c_str());
        else if (args[i] == "--from-tsv" && i + 1 < args.size()) from_tsv = args[++i];
        else if (args[i] == "-o" && i + 1 < args.size()) out_json = args[++i];
    }
    return verify::tshark_verify(seconds, from_tsv, out_json);
}

static int cmd_gui(const std::vector<std::string>& args) {
    uint16_t port = 0;  // 0 = boş port (kullanıcı isteği: otomatik boş port)
    for (size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == "--port") port = static_cast<uint16_t>(std::atoi(args[i + 1].c_str()));
    return gui::run_gui(port);
}

}  // namespace iwx

int main(int argc, char** argv) {
    using namespace iwx;
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty()) { print_help(); return 0; }

    const std::string& cmd = args[0];
    std::vector<std::string> rest(args.begin() + 1, args.end());
    try {
        if (cmd == "help" || cmd == "--help" || cmd == "-h") { print_help(); return 0; }
        if (cmd == "version" || cmd == "--version" || cmd == "-v") { print_version(); return 0; }
        if (cmd == "selfcheck") return cmd_selfcheck();
        if (cmd == "list") return cmd_list(rest);
        if (cmd == "audit") return cmd_audit(rest);
        if (cmd == "demo") return cmd_demo(rest);
        if (cmd == "gen") return cmd_gen(rest);
        if (cmd == "iso") return cmd_iso(rest);
        if (cmd == "monitor") return cmd_monitor(rest);
        if (cmd == "verify") return cmd_verify(rest);
        if (cmd == "gui") return cmd_gui(rest);
    } catch (const std::exception& e) {
        std::cerr << "hata: " << e.what() << "\n";
        return 1;
    }
    std::cerr << "bilinmeyen komut: " << cmd << " (yardım: iwx help)\n";
    return 1;
}
