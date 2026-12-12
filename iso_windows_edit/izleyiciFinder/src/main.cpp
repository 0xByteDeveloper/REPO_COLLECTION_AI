// main.cpp — izleyiciFinder CLI
// Kullanım: izleyici <komut> [seçenekler]
#include "iz.hpp"
#include <cstring>

using namespace iz;

static void print_version() {
    std::cout << "izleyiciFinder — CANLI Windows kan emici tarayıcısı v" << VERSION
              << "\n" << CODENAME << " · tek ikili · gömülü bilgi bankası\n"
              << "211.351 repo tarandı (x9.1: tier-2 153.255 %100 + tier-3 8.253 + taze 943)\n"
              << "1.144.765 bilgi bankası girişi (x11: +316 resmî MS IP aralığı + 8 hayati servis)"
              << " · demo 1.134.802 kan emici tanımı\n"
              << "x12: GENİŞ OPTİMIZER — Tarayıcı · Kapatan · Canlı İzleme + 90+ ince ayar menü\n"
              << "x13: SIFIR GÜVEN — NCSI pasif mod · DoH kilidi · WNS kanalı · DEFAULT-DENY giden duvar\n"
              << "x14: 5·PERFORMANS ÖLÇER — kan emiciler AÇIK (ÖNCE) ve KAPALI (SONRA)\n"
              << "     durumda aynı 12 metrik ölçülür — kan maliyeti MB/%/ms görünür\n"
              << "x15: KRİTİK KALKAN — 0xEF koruması: taskkill yalnız vetted izinli\n"
              << "     listeden üretilir (svchost/dwm/csrss... DOKUNMA — `izleyiciFinder kalkan` ile denetle)\n";
}

static void print_help() {
    print_version();
    std::cout <<
        "\nNE YAPAR\n"
        "  ISO'ya ihtiyaç YOKTUR: çalışan Windows'un üzerindeki TÜM telemetri/kan emicileri\n"
        "  bulur (svchost, servisler, zamanlayıcı, regedit, kernel/ETW, sürücüler,\n"
        "  ağ [Wireshark gözlemi], NVIDIA/VS/Edge/Google/Office) ve kapatır.\n"
        "  x5 katmanlar: başlangıç (Run/klasör/Winlogon hijack), WMI gizli abonelikleri,\n"
        "  GDID/reklam kimliği + adli depolar (Amcache/ShimCache/Prefetch/Activities),\n"
        "  MS/Google port bankası ve IP aileleri.\n"
        "  x6 ALTYAPI katmanı: paket yakalama (wireshark sınıfı: npcap/netsh trace/pktmon),\n"
        "  kernel minifilterler + DB-dışı alarm, MDM/Azure AD kaydı, DLL enjeksiyon\n"
        "  kanalları (AppInit/LSA/yazdırma), DNS (NRPT/DoH/WPAD), olay yönlendirme\n"
        "  (WEC/Sysmon), MITM kök sertifikaları + GDID sınıfı 17 kimlik + 43 port +\n"
        "  52 üçüncü-parti telemetri ailesi.\n"
        "  x8 KATMANLAR: UÇ katmanı — 466k izlenecek uç (hosts blok listesi; prov>=2\n"
        "  veya güvenilir hosts kaynağı) + GÜVENLİK DUVARI — giden ikili engelleri\n"
        "  (kernel/WFP: CompatTelRunner/EdgeUpdate/BraveUpdate/NvTelemetry...).\n"
        "  x9.1 BİLGİ EVRENİ (211.351 repo): uç 1.113.436 · sürücü 9.005 ·\n"
        "  servis 4.994 · görev 4.999 · reg 6.310 · ETW 224 · appx 4.801 ·\n"
        "  WMI 7 · güvenlik duvarı 18 · GDID/kimlik 17 — toplam 1.144.765\n"
        "  bilgi bankası girişi (demo: 1.134.802 kan emici).\n"
        "  x11 MS-IP AKILLI: Microsoft'in resmî (haftalık değişen) IP aralıkları\n"
        "  (Azure Service Tags · 316 CIDR) + hayati svchost koruması (Dnscache/\n"
        "  Dhcp/NlaSvc taşıyan svchost ASLA kesilmez — internet giderdi).\n"
        "\nKOMUTLAR — 5 MOD\n"
        "  1·tarayici [--demo|--temiz] [--log YOL]\n"
        "                        KAN EMİCİLERİ TARAYICI: tara + katman kırılımı.\n"
        "                        --log YOL: bulgu listesini seçtiğin dosyaya yaz\n"
        "                        (TXT/CSV/JSON — uzantıdan)\n"
        "  2·kapatan / kapat [--dry|--uygula] [--perm] [--sec DOSYA]\n"
        "                        KAN EMİCİLERİ KAPATAN — Optimizer/winutil tarzı.\n"
        "                        --sec DOSYA: yalnız dosyadaki ID'leri kapat\n"
        "                        (satır satın ID; 'hosts' ve 'port' anahtar kelime)\n"
        "  3·izle|canli [--sn N]  CANLI İZLEME: bağlantıları sınıflandır (TELEMETRİ/\n"
        "                         NCSI/LLMNR/CRL/BİLİNMİYEN) — svchost atfıyla\n"
        "  4·optimizer [--dry|--uygula] [--onerilen] [--geri-al]\n"
        "             [--id id1,id2] [--kat \"Sürücü & Donanım\"] [--demo|--temiz]\n"
        "                        GENİŞ OPTİMIZER — winutil Optimizer tarzı geniş\n"
        "                        menü: 70+ ince ayar (telemetri · güncelleme · gizlilik ·\n"
        "                        güvenlik · performans · SÜRÜCÜ DONANIM [NVIDIA · Intel ·\n"
        "                        Logitech · Razer] · tarayıcılar · Windows 11 · uygulama)\n"
        "                        her satır: UYGULANMIŞ/AÇIK durumu · ★ önerilen ·\n"
        "                        risk · GERİ AL komutu\n"
        "  5·performans [--once|--sonra|--karsilastir] [--demo|--temiz] [--rapor YOL]\n"
        "                        PERFORMANS ÖLÇER — 12 metrik: CPU % · RAM · süreç ·\n"
        "                        kan emici süreç+RAM · çalışan servis · disk yazma/\n"
        "                        okuma MB/s · işlemci mikro skoru · DNS ms · TCP ms ·\n"
        "                        uptime. Akış: --once (ÖLÇÜM 1, kan emiciler AÇIK) →\n"
        "                        2·KAPATAN/4·OPTIMIZER ile kapat → --sonra (ÖLÇÜM 2) →\n"
        "                        --karsilastir: fark tablosu + kan maliyeti cümlesi\n"
        "  kalkan                KRİTİK KALKAN öz-denetimi (x15 · v1.5.1): 0xEF\n"
        "                        korumasının 5 katman testi — yasak süreçler\n"
        "                        (svchost/csrss/dwm/MsMpEng...) DB'den ve plandan\n"
        "                        sızamaz (VM kazası dersi; exit 0 = sağlam)\n"
        "  gui [--port N] [--demo|--temiz]\n"
        "                         WEB PANELİ — 127.0.0.1:BOŞ PORT: 5 mod birden\n"
        "                         (tarayıcı+log, seçerek kapat, canlı izleme +\n"
        "                         otomatik engelleme, GENİŞ OPTİMIZER, PERFORMANS\n"
        "                         ÖLÇER) — panel ikilinin içinde (argümansız da açılır)\n"
        "\nKOMUTLAR — diğer\n"
        "  bul [--demo|--temiz]   tara + rapor. Varsayılan: CANLI sistem (Windows).\n"
        "                         Linux'ta: --demo (vanilla, kan emiciler AÇIK) veya\n"
        "                         --temiz (GOD SSS TIER sonrası) simülasyonu\n"
        "  kapat [--dry|--uygula] GOD SSS TIER planı. --dry: komutları göster;\n"
        "        [--perm]         --uygula: admin haklarıyla ÇALIŞTIR;\n"
        "                         --perm: ACL kilidi + bekci (WaaSMedicSvc geri açma\n"
        "                         vektörüne karşı — x3.3)\n"
        "  izle [--sn N]          canlı ağ izleme: bağlantıları sınıflandır (TELEMETRİ/\n"
        "                         NCSI/LLMNR/CRL/MS-ARALIK/BİLİNMİYEN) — svchost atfıyla\n"
        "  msip [guncelle|dene IP] Microsoft resmî IP aralıkları (haftalık değişir!):\n"
        "                         durum · guncelle: resmî ServiceTags JSON'u indir ·\n"
        "                         dene IP: CIDR eşleştirme testi\n"
        "  dogrula [--demo|--temiz]  x6: GOD döngüsünü KİLİTLE — kapat --uygula sonrası\n"
        "                         kalıp kalmadığını denetler: kalan kan emiciler modül\n"
        "                         modül listelenir + hosts engel sayısı + geri açılma\n"
        "                         tespiti (exit 0 = GOD, 1 = açık kan emici kaldı)\n"
        "  atama                  PID → svchost servisleri haritası (x3.3: hangi svchost\n"
        "                         hangi servisi taşıyor, hangisi MS'ye bağlanıyor)\n"
        "  bekci kur|calis        WU geri açılma bekçisi: kur → 60 sn'de bir görev;\n"
        "                         calis → tek seferlik kontrol\n"
        "  gui [--port N]         web paneli — 127.0.0.1:BOŞ PORT (port verilmezse\n"
        "                         işletim sistemi boş port atar)\n"
        "  db <liste>             bilgi bankası: services|tasks|registry|etw|drivers|\n"
        "                         domains|thirdparty|svchost|net|kimlik|port|baslangic|wmi\n"
        "  selfcheck              gömülü DB doğrula\n";
}

static std::shared_ptr<SystemSnapshot> pick_snapshot(const char* const* argv, int argc,
                                                     int& i) {
    // --demo → dirty; --temiz → god-tier-sonrası; --canli → gerçek
    std::string mode = "canli";
    for (int k = i; k < argc; ++k) {
        if (util::contains(argv[k], "--demo")) mode = "demo";
        if (util::contains(argv[k], "--temiz")) mode = "temiz";
        if (util::contains(argv[k], "--canli")) mode = "canli";
    }
    if (mode == "demo") return make_demo_snapshot(true);
    if (mode == "temiz") return make_demo_snapshot(false);
    auto live = make_live_snapshot();
    if (live) return live;
    std::cerr << "UYARI: canlı toplama yalnızca Windows'ta — DEMO (vanilla) kullanılıyor\n";
    return make_demo_snapshot(true);
}

static int cmd_db(const std::string& what) {
    auto& db = data::db();
    if (what == "services") {
        for (auto& j : db.services)
            std::cout << "  " << j->get_str("name") << " — " << j->get_str("display")
                      << " [" << j->get_str("family") << "] " << (j->get_bool("perm", false) ? " (perm)" : "") << "\n";
    } else if (what == "tasks") {
        for (auto& j : db.tasks)
            std::cout << "  " << j->get_str("path") << " [" << j->get_str("family", "Windows")
                      << "]\n      " << j->get_str("risk") << "\n";
    } else if (what == "registry") {
        for (auto& j : db.registry)
            std::cout << "  " << j->get_str("hive") << "\\" << j->get_str("path")
                      << " :: " << j->get_str("value") << " → iyi: " << j->get_str("good")
                      << (j->get_str("family").empty() ? "" : " [" + j->get_str("family") + "]") << "\n";
    } else if (what == "etw") {
        for (auto& j : db.autologgers)
            std::cout << "  " << j->get_str("name") << " — " << j->get_str("risk") << "\n";
    } else if (what == "drivers") {
        for (auto& j : db.drivers)
            std::cout << "  " << j->get_str("name") << " [" << j->get_str("family", "?")
                      << "] → " << j->get_str("verdict") << "\n      " << j->get_str("risk") << "\n";
    } else if (what == "domains") {
        if (db.domains) {
            auto dump = [&](const char* k) {
                if (const Json* a = db.domains->get(k)) {
                    std::cout << "  [" << k << "]\n";
                    for (auto& e : a->arr) if (e->is_str())
                        std::cout << "    " << e->str << "\n";
                }
            };
            dump("ms_telemetry"); dump("ncsi"); dump("crl_ocsp"); dump("update");
            if (const Json* hd = db.domains->get("hosts_derived")) {
                // x8: 466k uç — ilk 60 + toplam sayısı
                std::cout << "  [hosts_derived — derin analiz (306k-repo) — ilk 60/"
                          << hd->arr.size() << "]\n";
                size_t shown = 0;
                for (auto& e : hd->arr) {
                    if (e && e->is_str()) std::cout << "    " << e->str << "\n";
                    if (++shown >= 60) { std::cout << "    … (tamamı hosts bloğunda — kapat --uygula)\n"; break; }
                }
            }
            if (const Json* tp = db.domains->get("thirdparty"))
                for (auto& fam : tp->obj) {
                    std::cout << "  [üçüncü parti/" << fam.first << "]\n";
                    for (auto& e : fam.second->arr) if (e->is_str())
                        std::cout << "    " << e->str << "\n";
                }
        }
    } else if (what == "firewall") {
        // x8: giden ikili engelleri (kernel/WFP katmanı)
        for (auto& j : db.firewall)
            std::cout << "  " << j->get_str("id") << " [" << j->get_str("verdict")
                      << "] " << j->get_str("prog") << "\n      " << j->get_str("why") << "\n";
    } else if (what == "thirdparty") {
        if (db.thirdparty)
            for (auto& fam : db.thirdparty->obj) {
                std::cout << "  [" << fam.first << "]\n    kaynaklar: "
                          << fam.second->get_str("sources")
                          << "\n    kapatma: " << fam.second->get_str("close") << "\n";
            }
    } else if (what == "svchost") {
        if (db.svchost_groups)
            for (auto& g : db.svchost_groups->arr) {
                // x8: members dizi VEYA dizge olabilir
                std::string mem;
                if (const Json* mm = g->get("members")) {
                    if (mm->is_str()) mem = mm->str;
                    else if (mm->is_arr()) {
                        bool first = true;
                        for (auto& x : mm->arr) {
                            if (!x || !x->is_str()) continue;
                            if (!first) mem += ", ";
                            mem += x->str;
                            first = false;
                        }
                    }
                }
                std::cout << "  " << g->get_str("group") << ": "
                          << (mem.empty() ? "(atama: izle --atama)" : mem)
                          << "\n      " << g->get_str("note") << "\n";
            }
    } else if (what == "net") {
        if (db.net_class.size() == 0) { std::cout << "  (yok)\n"; return 0; }
        for (auto& j : db.net_class) {
            std::cout << "  " << j->get_str("pattern") << " → " << j->get_str("class")
                      << " [" << j->get_str("verdict") << "]\n      " << j->get_str("why") << "\n";
        }
    } else if (what == "kimlik") {
        for (auto& j : db.identifiers)
            std::cout << "  [" << j->get_str("kind") << "] " << j->get_str("name")
                      << (j->get_str("where") == "file" ? " (dosya)" : "") << "\n      "
                      << j->get_str("key") << "\n      " << j->get_str("why") << "\n";
    } else if (what == "port") {
        for (auto& j : db.ports)
            std::cout << "  :" << j->get_str("port") << " [" << j->get_str("cls") << "] "
                      << j->get_str("service") << " → " << j->get_str("verdict")
                      << (j->get_bool("deep", false) ? " (derin)" : "") << "\n      "
                      << j->get_str("why") << "\n";
    } else if (what == "baslangic") {
        for (auto& j : db.startup)
            std::cout << "  " << j->get_str("hive") << "\\" << j->get_str("path")
                      << " :: " << j->get_str("value") << " → " << j->get_str("verdict")
                      << (j->get_bool("deep", false) ? " (derin)" : "") << "\n      "
                      << j->get_str("why") << "\n";
    } else if (what == "wmi") {
        for (auto& j : db.wmi)
            std::cout << "  " << j->get_str("name") << " [" << j->get_str("kind")
                      << (j->get_bool("deep", false) ? ", derin" : "") << "]\n      "
                      << j->get_str("why") << "\n";
    } else {
        std::cout << "bilinmeyen liste: " << what << "\n";
        return 1;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
#ifdef _WIN32
        // çift tıklama → doğrudan 3 MODLU panel (boş port + tarayıcıda aç)
        std::cout << "izleyiciFinder — panel açılıyor (komut satırı için: izleyiciFinder.exe help)\n";
        return web::serve(0, "canli");
#else
        print_help(); return 0;
#endif
    }
    std::string cmd = argv[1];
    if (cmd == "help" || cmd == "--help" || cmd == "-h") { print_help(); return 0; }
    if (cmd == "version" || cmd == "--version") { print_version(); return 0; }

    if (cmd == "selfcheck") {
        auto& db = data::db();
        int errs = 0;
        if (db.services.empty()) { std::cerr << "HATA: services boş\n"; ++errs; }
        if (db.tasks.empty())    { std::cerr << "HATA: tasks boş\n"; ++errs; }
        if (db.registry.empty()) { std::cerr << "HATA: registry boş\n"; ++errs; }
        if (!db.domains)         { std::cerr << "HATA: domains yok\n"; ++errs; }
        if (!db.wu_res)          { std::cerr << "HATA: wu_resilience yok\n"; ++errs; }
        if (!db.thirdparty)      { std::cerr << "HATA: thirdparty yok\n"; ++errs; }
        if (db.firewall.empty()) { std::cerr << "UYARI: firewall boş (x8 katmanı)\n"; }
        std::cout << (errs == 0 ?
            "OK — bilgi bankası bütün: " + std::to_string(db.services.size()) + " servis, " +
            std::to_string(db.tasks.size()) + " görev, " + std::to_string(db.registry.size()) +
            " reg, " + std::to_string(db.autologgers.size()) + " ETW oturumu, " +
            std::to_string(db.drivers.size()) + " sürücü\n" :
            "BOZUK — " + std::to_string(errs) + " hata\n");
        return errs == 0 ? 0 : 1;
    }

    if (cmd == "db") {
        return cmd_db(argc > 2 ? argv[2] : "");
    }

    if (cmd == "bul" || cmd == "tarayici") {
        int i = 2;
        std::string log_yol;
        for (int k = 2; k < argc; ++k)
            if (util::starts_with(argv[k], "--log")) {
                std::string v = argv[k] + 5;
                if (!v.empty() && v[0] == '=' ) v = v.substr(1);
                if (v.empty() && k + 1 < argc) log_yol = argv[++k];
                else log_yol = v;
            }
        auto snap = pick_snapshot(argv, argc, i);
        auto r = find::run(snap);
        int rc = report::console(r, snap->label());
        if (cmd == "tarayici") {   // 1. MOD: katman kırılımı
            std::cout << "\nKatman katman tarama (1·KAN EMİCİLERİ TARAYICI):\n";
            std::map<std::string, std::array<int, 2>> mod;
            for (auto& f : r.findings) {
                if (f.verdict == Verdict::KAN_EMICI) ++mod[f.module][0];
                else if (f.verdict == Verdict::SUPHELI) ++mod[f.module][1];
            }
            for (auto& kv : mod)
                std::cout << "  " << std::left << std::setw(16) << kv.first
                          << " kan emici: " << std::setw(7) << kv.second[0]
                          << " şüpheli: " << kv.second[1] << "\n";
            std::cout << "\nLOG: izleyici tarayici --demo --log C:\\rapor\\kan_emici.txt\n";
        }
        if (!log_yol.empty()) {
            auto [ok, satir, boyut, hata] = report::save_log(r, log_yol, "");
            if (ok)
                std::cout << "\nLOG kaydedildi: " << log_yol << " (" << satir
                          << " satır · " << boyut << " bayt)\n";
            else
                std::cerr << "LOG hatası: " << hata << "\n";
        }
        return rc;
    }

    if (cmd == "dogrula") {
        // x6: GOD döngüsü kilitleyici — kapat --uygula sonrası artık denetim
        int i = 2;
        auto snap = pick_snapshot(argv, argc, i);
        auto r = find::run(snap);
        std::cout << "=== izleyiciFinder GOD DOĞRULAMA ===\n";
        std::cout << "Mod: " << snap->label() << "\n\n";
        if (r.kan_emici == 0) {
            std::cout << "[GOD] TÜM KAN EMİCİLER KAPALI — doğrulandı (skor " << r.score << "/100)\n";
        } else {
            std::cout << "[!!] HENÜZ AÇIK KAN EMİCİ: " << r.kan_emici << " (skor " << r.score
                      << "/100)\n";
            std::cout << "kapat --uygula yarıda mı kaldı, yoksa WaaSMedicSvc geri mi açtı?\n";
        }
        // modül modül döküm
        std::cout << "\nModül bazında kalan kan emici:\n";
        std::map<std::string, int> per_mod;
        for (auto& f : r.findings)
            if (f.verdict == Verdict::KAN_EMICI) ++per_mod[f.module];
        for (auto& kv : per_mod)
            std::cout << "  " << std::left << std::setw(14) << kv.first << " " << kv.second << "\n";
        if (per_mod.empty()) std::cout << "  (yok — hepsi kapalı)\n";
        // hosts engel sayımı (canlı modda dosyadan, demo'da plan teorik değeri)
        auto& db = data::db();
        int hosts_total = 0;
        if (db.domains) {
            auto count = [](const Json* arr) {
                return arr ? (int)arr->arr.size() : 0;
            };
            hosts_total += count(db.domains->get("ms_telemetry"));
            hosts_total += count(db.domains->get("hosts_derived"));
            if (const Json* tp = db.domains->get("thirdparty"))
                for (auto& fam : tp->obj) hosts_total += count(fam.second.get());
        }
        std::cout << "\nhosts kanonu: " << hosts_total << " alan adı (kapat --uygula yazar)\n";
#ifdef _WIN32
        {
            const char* sysroot = std::getenv("SystemRoot");
            fs::path hosts = fs::path(sysroot ? sysroot : "C:\\Windows") / "System32" /
                             "drivers" / "etc" / "hosts";
            std::ifstream hf(hosts);
            int blocked = 0;
            std::string line;
            while (hf && std::getline(hf, line))
                if (util::starts_with(util::lower(util::trim(line)), "0.0.0.0 ") ||
                    util::starts_with(util::lower(util::trim(line)), "0.0.0.0\t"))
                    ++blocked;
            std::cout << "hosts dosyasında 0.0.0.0 engeli: " << blocked << " satır\n";
            if (hosts_total > 0) {
                int pct = blocked * 100 / (hosts_total ? hosts_total : 1);
                std::cout << "kapsama: ~" << pct << "%/kanon (engellenen/gönderilecek)\n";
            }
        }
#endif
        std::cout << "\nSonraki adım: " << (r.kan_emici == 0
              ? "izleyici dogrula (bekçiyle birlikte 60 sn'de bir çalışır — kalıcı kilit)"
              : "izleyici kapat --uygula --perm  (ACL kilidi + bekci kurulumu)") << "\n";
        return r.kan_emici == 0 ? 0 : 1;
    }

    if (cmd == "kapat" || cmd == "kapatan") {   // 2. MOD: KAN EMİCİLERİ KAPATAN
        bool dry = false, apply_ = false, perm = false;
        std::string mode = "canli";
        std::string sec_dosya;
        for (int k = 2; k < argc; ++k) {
            if (util::contains(argv[k], "--dry")) dry = true;
            if (util::contains(argv[k], "--uygula")) apply_ = true;
            if (util::contains(argv[k], "--perm")) perm = true;
            if (util::contains(argv[k], "--demo")) mode = "demo";
            if (util::contains(argv[k], "--temiz")) mode = "temiz";
            if (util::starts_with(argv[k], "--sec")) {
                std::string v = argv[k] + 5;
                if (!v.empty() && v[0] == '=') v = v.substr(1);
                if (v.empty() && k + 1 < argc) v = argv[++k];
                sec_dosya = v;
            }
        }
        auto snap = mode == "demo" ? make_demo_snapshot(true)
                  : mode == "temiz" ? make_demo_snapshot(false)
                  : ([] { auto l = make_live_snapshot(); return l ? l : make_demo_snapshot(true); })();
        auto r = find::run(snap);
        bool hosts = true, portlar = true;
        std::set<std::string> sec_ids;
        if (!sec_dosya.empty()) {   // x10: seçmeli kapatma — --sec dosyası ID listesi
            std::ifstream sf(sec_dosya);
            if (!sf) { std::cerr << "--sec dosyası açılamadı: " << sec_dosya << "\n"; return 1; }
            hosts = portlar = false;
            std::string satir;
            while (std::getline(sf, satir)) {
                satir = util::trim(satir);
                if (satir.empty() || satir[0] == '#') continue;
                if (util::iequals(satir, "hosts")) hosts = true;
                else if (util::iequals(satir, "port")) portlar = true;
                else sec_ids.insert(satir);
            }
            std::cout << "Seçim dosyası: " << sec_dosya << " — " << sec_ids.size()
                      << " ID · hosts=" << (hosts ? "evet" : "hayır")
                      << " · port=" << (portlar ? "evet" : "hayır") << "\n";
        }
        find::Result sec;
        if (!sec_ids.empty()) {
            for (auto& f : r.findings)
                if (sec_ids.count(f.id)) sec.findings.push_back(f);
            if (sec.findings.empty()) {
                std::cerr << "uyarı: seçimde eşleşen bulgu yok — boş plan\n";
            }
        }
        auto plan = closer::build_god_plan(sec_ids.empty() ? r : sec, perm, portlar, hosts);
        std::cout << (sec_ids.empty() ? "GOD SSS TIER planı" : "SEÇMELİ plan")
                  << ": " << plan.count() << " adım"
                  << (perm ? " (perm: ACL + bekci)" : "") << "\n\n";
        for (auto& it : plan.items) {
            std::cout << "  [" << it.kind << "] " << it.cmd
                      << (it.explain.empty() ? "" : "\n        # " + it.explain) << "\n";
        }
        if (dry || !apply_) {
            std::cout << "\nUygulamak için: izleyici kapat --uygula"
                      << (perm ? " --perm" : "")
                      << (!sec_dosya.empty() ? " --sec " + sec_dosya : "")
                      << "  (yönetici olarak)\n";
            report::write_all(r, plan, fs::path("rapor_izleyici"));
            std::cout << "Rapor: rapor_izleyici/ (rapor.json, rapor.html, plan.cmd)\n";
            return 0;
        }
        return closer::apply(plan, false);
    }

    if (cmd == "izle" || cmd == "canli") {   // 3. MOD: CANLI İZLEME
        int sn = 60;
        for (int k = 2; k < argc; ++k)
            if (util::starts_with(argv[k], "--sn")) {
                std::string v = argv[k] + 4;
                if (!v.empty() && v[0] == '=') v = v.substr(1);
                if (v.empty() && k + 1 < argc) v = argv[++k];
                sn = atoi(v.c_str());
            }
        return netmon::live_loop(sn, "izleyici_akis.tsv");
    }

    if (cmd == "optimizer" || cmd == "genis" || cmd == "opt") {   // 4. MOD
        return optimizer::cli_calistir(argc, argv);
    }

    if (cmd == "performans" || cmd == "perf") {   // 5. MOD: PERFORMANS ÖLÇER (x14)
        return perf::cli_calistir(argc, argv);
    }

    if (cmd == "kalkan") {   // x15: KRİTİK KALKAN öz-denetimi — 0xEF koruması
        return kalkan::kalkan_test();
    }

    if (cmd == "msip") {   // x11: resmî MS IP aralıkları motoru
        std::string alt = argc > 2 ? argv[2] : "";
        if (alt == "guncelle") {
            std::string mesaj;
            int rc = msip::guncelle(mesaj);
            std::cout << (rc == 0 ? "GÜNCELLENDİ\n" : "GÜNCELLEME YAPILAMADI\n")
                      << mesaj << "\n";
            return rc == 0 ? 0 : (rc == -1 ? 0 : 1);
        }
        if (util::starts_with(alt, "dene")) {
            std::string ip = argc > 3 ? argv[3] : "";
            if (ip.empty()) { std::cerr << "kullanım: izleyiciFinder msip dene 13.104.144.16\n"; return 1; }
            std::string e = msip::classify(ip);
            std::cout << ip << " → " << (e.empty() ? "resmî MS aralığında DEĞİL" : e) << "\n";
            return e.empty() ? 1 : 0;
        }
        std::cout << "=== Microsoft resmî IP aralıkları (MS-IP AKILLI) ===\n"
                  << msip::durum_ozeti() << "\n\n"
                  << "NEDEN ÖNEMLİ: Microsoft IP'leri HAFTALIK değişir (resmî Azure\n"
                     "Service Tags JSON'u) — eski listemizdeki 13.107.x (vortex) ve\n"
                     "20.190.x/20.191.x (WNS) blokları 2026-12-07 resmî dosyasında YOK.\n"
                     "O yüzden asıl çözüm IP değil ALAN ADI (hosts 0.0.0.0) bloğu +\n"
                     "servise özel güvenlik duvarı kuralıdır.\n\n"
                  << "Komutlar: msip guncelle (Windows: haftalık resmî dosyayı indir)\n"
                     "           msip dene 13.104.144.16 (IP testi)\n";
        return 0;
    }

    if (cmd == "atama") {
        auto live = make_live_snapshot();
        if (!live) { std::cerr << "Windows'ta çalışır (netstat + tasklist /svc)\n"; return 1; }
        std::cout << "PID → svchost servis haritası (atama)\n";
        std::cout << "==========================================================\n";
        for (auto& c : live->connections()) {
            if (c.pid == 0) continue;
            std::string svcs = netmon::svchost_attribution(c.pid);
            if (!util::contains(util::lower(c.process), "svchost") && svcs.empty()) continue;
            std::cout << "  PID " << c.pid << " " << c.process
                      << (svcs.empty() ? "" : " :: " + svcs)
                      << " → " << c.remote << " [" << c.state << "]\n";
        }
        return 0;
    }

    if (cmd == "bekci") {
        std::string sub = argc > 2 ? argv[2] : "calis";
        if (sub == "kur") return closer::install_watchdog();
        std::cerr << "tek seferlik kontrol: Windows'ta bekci PS1 çalışır\n";
        return 1;
    }

    if (cmd == "gui") {
        int port = 0;
        std::string mod = "canli";
        for (int k = 2; k < argc; ++k) {
            if (util::starts_with(argv[k], "--port")) {
                std::string v = argv[k] + 6;
                if (!v.empty() && v[0] == '=') v = v.substr(1);
                if (v.empty() && k + 1 < argc) v = argv[++k];
                port = atoi(v.c_str());
            }
            if (util::contains(argv[k], "--demo")) mod = "demo";
            if (util::contains(argv[k], "--temiz")) mod = "temiz";
        }
#ifndef _WIN32
        if (mod == "canli") {
            std::cerr << "UYARI: canlı toplama yalnızca Windows'ta — panel DEMO veriyle çalışır\n";
            mod = "demo";
        }
#endif
        return web::serve(port, mod);
    }

    std::cerr << "bilinmeyen komut: " << cmd << " (yardım: izleyici help)\n";
    return 1;
}
