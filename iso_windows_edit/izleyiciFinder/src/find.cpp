// find.cpp — ana bulucu: her kan emici ailesini DB × anlık görüntü ile karşılaştır
// Aileler: servis(ler) | görev(ler) | reg | etw | sürücü(ler) | ağ | wu | üçüncü taraf
#include "iz.hpp"

namespace iz {
namespace find {
namespace {

void tally(Result& r, const Finding& f) {
    r.findings.push_back(f);
    switch (f.verdict) {
        case Verdict::KAN_EMICI: ++r.kan_emici; break;
        case Verdict::SUPHELI:   ++r.supheli;   break;
        case Verdict::BILGI:     ++r.bilgi;     break;
        default:                 ++r.temiz;     break;
    }
}

std::string host_of(const std::string& remote) {
    size_t p = remote.find(':');
    return (p == std::string::npos) ? remote : remote.substr(0, p);
}

std::string reg_fix(const JsonPtr& j) {
    std::string type = j->get_str("type") == "dword" ? "REG_DWORD" : "REG_SZ";
    return "reg add \"" + j->get_str("hive") + "\\" + j->get_str("path") +
           "\" /v " + j->get_str("value") + " /t " + type +
           " /d " + j->get_str("good") + " /f";
}

// ---------------------------------------------------------------------------
// 1) SERVİSLER — svchost'taki ve sc'deki kan emiciler
// ---------------------------------------------------------------------------
void find_services(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    // ASAN FIX: snap->services() değer döndürür — tek kopya al, sarkan işaretçi olmasın
    const auto services = snap->services();
    // DB'de adı geçen servisler
    std::set<std::string> known;
    for (auto& j : db.services) {
        std::string name = j->get_str("name");
        known.insert(util::lower(name));
        // anlık görüntüde ara
        const ServiceSnapshot* hit = nullptr;
        for (auto& s : services)
            if (util::iequals(s.name, name)) { hit = &s; break; }
        Finding f;
        f.module = "servis"; f.id = "svc:" + name;
        f.title = name + " — " + j->get_str("display");
        f.source = j->get_str("family") + " ailesi";
        if (!hit) {
            // sistemde yok — çoktan sökülmüş ya da bu Windows'ta mevcut değil
            f.verdict = Verdict::TEMIZ;
            f.detail = "sistemde mevcut değil (sökülmüş ya da bu sürümde yok)";
            tally(r, f);
            continue;
        }
        bool disabled = hit->start == 4;
        if (disabled && !hit->running) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "devre dışı — kapalı";
            f.fix = "";
            tally(r, f);
        } else {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = (j->get_str("family") == "telemetri") ? 9 : 7;
            std::string start_str = hit->start == 2 ? "OTOMATİK" :
                                     hit->start == 3 ? "ELLE" : "?";
            f.detail = "ÇALIŞIYOR/AYAKTA (" + start_str + (hit->running ? ", çalışıyor" : "") + ")";
            if (!hit->svchost_group.empty())
                f.detail += " · svchost grubu: -k " + hit->svchost_group;
            f.why = j->get_str("risk");
            f.fix = "sc stop \"" + name + "\" & sc config \"" + name + "\" start= disabled";
            tally(r, f);
        }
    }
    // DB dışı şüpheli isim taraması (telemetri kelimesi geçen servisler)
    for (auto& s : services) {
        if (known.count(util::lower(s.name))) continue;
        std::string lname = util::lower(s.name + " " + s.display);
        if (util::contains(lname, "telemetry") || util::contains(lname, "telemetri") ||
            util::contains(lname, "diagtrack") || util::contains(lname, "ceip")) {
            Finding f;
            f.module = "servis"; f.id = "svc?: " + s.name;
            f.title = s.name + " — " + s.display;
            f.verdict = Verdict::SUPHELI;
            f.severity = 6;
            f.detail = "adında telemetri izi taşıyor — DB dışı";
            f.why = "bilgi bankamda yok ama adı telemetri çağrıştıyor — incele";
            f.fix = "sc qc \"" + s.name + "\"";
            tally(r, f);
        }
    }
}

// ---------------------------------------------------------------------------
// 2) GÖREVLER — zamanlayıcı kan emicileri
// ---------------------------------------------------------------------------
void find_tasks(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    const auto tasks = snap->tasks();  // ASAN FIX: tek kopya
    for (auto& j : db.tasks) {
        std::string path = j->get_str("path");
        std::string fam = j->get_str("family");
        const TaskSnapshot* hit = nullptr;
        for (auto& t : tasks) {
            if (util::iequals(t.path, path)) { hit = &t; break; }
            // joker: InstallService\*
            if (util::ends_with(path, "\\*") &&
                util::starts_with(util::lower(t.path), util::lower(path.substr(0, path.size() - 1)))) {
                hit = &t; break;
            }
        }
        Finding f;
        f.module = "görev"; f.id = "task:" + path;
        f.title = path;
        f.source = fam.empty() ? "Windows" : fam;
        if (!hit) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "görev mevcut değil";
            tally(r, f);
            continue;
        }
        if (!hit->enabled || util::contains(util::lower(hit->state), "devre")) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "devre dışı";
            tally(r, f);
        } else {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = 7;
            f.detail = "ETKİN — " + hit->state + (hit->next_run.empty() ? "" : " · sonraki: " + hit->next_run);
            f.why = j->get_str("risk");
            f.fix = "schtasks /change /tn \"" + path + "\" /disable";
            tally(r, f);
        }
    }
}

// ---------------------------------------------------------------------------
// 3) KAYIT DEFTERİ — regedit kayıtları
// ---------------------------------------------------------------------------
void find_registry(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    std::vector<RegSnapshot> probes;
    for (auto& j : db.registry) {
        RegSnapshot p;
        p.hive = j->get_str("hive");
        p.path = j->get_str("path");
        p.value = j->get_str("value");
        probes.push_back(p);
    }
    auto results = snap->registry_scan(probes);
    // probe -> db eşlemesi (aynı sıra)
    for (size_t i = 0; i < results.size() && i < db.registry.size(); ++i) {
        auto& j = db.registry[i];
        auto& res = results[i];
        Finding f;
        // x4 katman: cat etiketi varsa modül adı o kategori olur (kimlik/reklam/gizlilik)
        std::string cat = j->get_str("cat");
        f.module = cat.empty() ? "reg" : cat;
        if (!cat.empty()) f.source = cat == "kimlik" ? "kimlik-avı" : (cat == "reklam" ? "reklam-içerik" : "gizlilik-davranış");
        f.id = f.module + ":" + j->get_str("value") + "@" + j->get_str("path");
        f.title = j->get_str("value") + " @ " + j->get_str("hive") + "\\" + j->get_str("path");
        if (f.source.empty()) f.source = j->get_str("family").empty() ? "Windows" : j->get_str("family");
        else if (!j->get_str("family").empty()) f.source += " (" + j->get_str("family") + ")";
        std::string good = j->get_str("good");
        if (!res.exists) {
            f.verdict = Verdict::SUPHELI;
            f.severity = 4;
            f.detail = "değer YOK — politika uygulanmamış";
            f.why = j->get_str("why").empty() ? j->get_str("risk") : j->get_str("why");
            f.fix = reg_fix(j);
            tally(r, f);
            continue;
        }
        // değer karşılaştır (x4: good dizge/sayı polimorf — get_long_any)
        bool ok = false;
        if (j->get_str("type") == "dword") ok = (res.data == j->get_long_any("good", 0));
        else ok = util::iequals(res.sdata, good);
        if (ok) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "iyi değerde: " + std::to_string(res.data) + (res.sdata.empty() ? "" : "/" + res.sdata);
            tally(r, f);
        } else {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = 6;
            std::string cur = j->get_str("type") == "dword" ?
                ("0x" + [] (long v) { char b[16]; snprintf(b, sizeof b, "%lx", v); return std::string(b); }(res.data))
                : res.sdata;
            f.detail = "KÖTÜ değerde: " + cur + " (iyisi: " + good + ")";
            f.why = j->get_str("why").empty() ? j->get_str("risk") : j->get_str("why");
            f.fix = reg_fix(j);
            tally(r, f);
        }
    }
}

// ---------------------------------------------------------------------------
// 4) ETW / AUTOLOGGER — kernel tarafı (x3.3: "kerneldeki kan emiciler")
// ---------------------------------------------------------------------------
void find_etw(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    const auto etw_sessions = snap->etw_sessions();  // ASAN FIX: tek kopya
    for (auto& j : db.autologgers) {
        std::string name = j->get_str("name");
        const EtwSnapshot* hit = nullptr;
        for (auto& e : etw_sessions)
            if (util::iequals(e.name, name) ||
                util::starts_with(util::lower(e.name), util::lower(name))) { hit = &e; break; }
        Finding f;
        f.module = "etw"; f.id = "etw:" + name;
        f.title = "OTURUM: " + name;
        f.source = "kernel/ETW";
        bool untouchable = util::contains(name, "EventLog");
        if (untouchable) {
            f.verdict = Verdict::BILGI;
            f.detail = "sistem oturumu — DOKUNMA";
            f.why = "Olay günlüğü sistemin kendisi; kapatan kırar";
            tally(r, f);
            continue;
        }
        if (!hit) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "oturum mevcut değil";
            tally(r, f);
            continue;
        }
        if (hit->active || hit->autolog_start) {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = 8;
            f.detail = "AKTİF" + std::string(hit->autolog_start ? " · boot'ta otomatik (Autologger Start=1)" : "");
            f.why = j->get_str("risk");
            f.fix = "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\\" +
                    name + "\" /v Start /t REG_DWORD /d 0 /f  &  logman stop \"" + name + "\"";
            tally(r, f);
        } else {
            f.verdict = Verdict::TEMIZ;
            f.detail = "kapalı";
            tally(r, f);
        }
    }
}

// ---------------------------------------------------------------------------
// 5) SÜRÜCÜLER — driver katmanı
// ---------------------------------------------------------------------------
void find_drivers(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    const auto drivers = snap->drivers();  // ASAN FIX: tek kopya
    for (auto& j : db.drivers) {
        std::string name = j->get_str("name");
        const DriverSnapshot* hit = nullptr;
        for (auto& d : drivers)
            if (util::iequals(d.name, name)) { hit = &d; break; }
        Finding f;
        f.module = "sürücü"; f.id = "drv:" + name;
        f.title = name;
        f.source = j->get_str("family", "ucuncuparti");
        if (!hit) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "yüklü değil";
            tally(r, f);
            continue;
        }
        std::string verdict_s = j->get_str("verdict");
        if (verdict_s == "kapat" || verdict_s == "kaldir") {
            if (hit->running) {
                f.verdict = Verdict::KAN_EMICI;
                f.severity = 6;
                f.detail = "yüklü ve ÇALIŞIYOR — AKTİF";
                f.why = j->get_str("risk");
                f.fix = "sc stop \"" + name + "\" (varsa) — sürücü kaldırma: pnputil /delete-driver";
            } else {
                f.verdict = Verdict::SUPHELI;
                f.severity = 4;
                f.detail = "yüklü ama duruyor — pasif taşıcı";
                f.why = j->get_str("risk") + " (aktif değil; kalkmalı)";
                f.fix = "sürücü kaldırma: pnputil /delete-driver (yedekle)";
            }
            tally(r, f);
        } else if (verdict_s == "izle") {
            f.verdict = Verdict::BILGI;
            f.severity = 3;
            f.detail = std::string("yüklü (") + (hit->running ? "çalışıyor" : "duruyor") + ")";
            f.why = j->get_str("risk") + " — sürücü kendisi veri GÖNDERMEZ; telemetriyi besleyen servis/göreve bak";
            tally(r, f);
        } else {  // bilgi / ayar
            f.verdict = Verdict::BILGI;
            f.detail = hit->display;
            f.why = j->get_str("risk");
            tally(r, f);
        }
    }
}

// ---------------------------------------------------------------------------
// 5b) APPX — mağaza paketi kan emicileri (derin analiz: 306k repo birikimi)
// ---------------------------------------------------------------------------
void find_appx(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    const auto pkgs = snap->appx();  // ASAN FIX: tek kopya
    for (auto& j : db.appx_pkgs) {
        std::string name = j->get_str("name");
        const AppxSnapshot* hit = nullptr;
        for (auto& a : pkgs)
            if (util::iequals(a.name, name) || util::contains(util::lower(a.name), util::lower(name))) {
                hit = &a; break;
            }
        Finding f;
        f.module = "appx"; f.id = "appx:" + name;
        f.title = name;
        f.source = "mağaza paketi";
        if (!hit) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "kurulu değil";
            tally(r, f);
            continue;
        }
        f.verdict = Verdict::KAN_EMICI;
        f.severity = 6;
        f.detail = std::string("KURULU") + (hit->provisioned ? " · sağlanmış (provisioned — yeni hesaplarda da geri gelir)" : "") +
                   " — " + hit->full;
        f.why = j->get_str("risk");
        f.fix = "powershell -c \"Get-AppxPackage " + name + " | Remove-AppxPackage\"" +
                (hit->provisioned ? " & powershell -c \"Remove-AppxProvisionedPackage -Online -DisplayName " + name + "\"" : "");
        tally(r, f);
    }
    // süreç bulucusu (derin analiz: taskkill hedefleri)
    // x15 KRİTİK KALKAN (v1.5.1 — VM kazasının kök nedeni buradaydı):
    //   iz_deep.py madenciliği db.processes'e svchost.exe, dwm.exe, MsMpEng.exe,
    //   TrustedInstaller.exe gibi sistem süreçlerini sokabiliyordu; süreç ağa
    //   bağlı görününce KAN_EMİCİ sayılıp taskkill üretiliyor, kapatan
    //   --uygula da kesiyordu → tüm svchostlar öldü → 0xEF mavi ekran.
    //   Çözüm: POZİTİF GÜVENLİK — taskkill YALNIZ vetted izinli listeden;
    //   kritik/sistem süreçleri DOKUNMA bulgusu (yanlış suçlama yok, 0xEF yok).
    for (auto& j : db.processes) {
        std::string name = j->get_str("name");
        Finding f;
        f.module = "süreç"; f.id = "proc:" + name;
        f.title = name;
        f.source = "derin analiz";
        f.verdict = Verdict::BILGI;
        f.severity = 3;
        f.why = j->get_str("risk");
        if (kalkan::yasakli(name)) {
            f.detail = std::string("DOKUNMA — KRİTİK KALKAN: ") + kalkan::kategori(name) +
                       " süreci, taskkill listesine ASLA girmez (" + kalkan::neden(name) + ")";
            tally(r, f);
            continue;
        }
        if (!kalkan::izinli(name)) {
            f.detail = "DOKUNMA — vetted izinli listede değil (yanlış suçlama yok)";
            tally(r, f);
            continue;
        }
        f.fix = "taskkill /f /im \"" + name + "\"";
        f.detail = "vetted izinli hedef — çalışıyorsa kapatma adayı";
        // yalnızca ağ bağlantısında görünenler kan emici sayılır
        for (auto& c : snap->connections())
            if (util::iequals(c.process, name)) {
                f.verdict = Verdict::KAN_EMICI;
                f.detail = "ÇALIŞIYOR ve ağa bağlı — " + c.remote;
                f.severity = 7;
                break;
            }
        tally(r, f);
    }
}

// ---------------------------------------------------------------------------
// 5f) KİMLİK AVI — GDID sınıfı gizli takip kimlikleri (x4: kan emici katmanı)
//     MachineGuid/ADID/SQM ID/UserAssist: "kapalı" görünse de iz bırakanlar
// ---------------------------------------------------------------------------
void find_identities(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    for (auto& j : db.identifiers) {
        std::string name = j->get_str("name");
        std::string key = j->get_str("key");
        std::string kind = j->get_str("kind");
        std::string why = j->get_str("why");
        std::string reset = j->get_str("reset");
        Finding f;
        f.module = "kimlik"; f.id = "ident:" + j->get_str("id");
        f.title = name;
        f.source = "kimlik-avı (GDID katmanı)";
        f.why = why;
        // varlık tespiti: canlı modda reg query (probe); demo'da vanilla=var
        bool present = false;
        bool live = util::contains(snap->label(), "canlı");
        std::string where = j->get_str("where");   // "" (registry) | "file" (x5: adli depo)
        if (live && where == "file") {
            // x5: dosya-düzeyi kimlik (Amcache/Prefetch/ActivitiesCache...) — %VAR% genişlet
            std::string p = key;
            size_t pa;
            bool ok_env = true;
            while ((pa = p.find('%')) != std::string::npos) {
                size_t pb = p.find('%', pa + 1);
                if (pb == std::string::npos) break;
                std::string var = p.substr(pa + 1, pb - pa - 1);
                const char* v = std::getenv(var.c_str());
                if (!v) { ok_env = false; break; }
                p.replace(pa, pb - pa + 1, v);
            }
            if (!ok_env) {
                present = false;
            } else if (util::contains(p, "*")) {
                // joker yol (ActivitiesCache L_*\...): üst dizini tara
                fs::path base = fs::path(p.substr(0, p.find('*'))).parent_path();
                std::error_code ec;
                present = fs::exists(base, ec);
                if (present) {
                    std::string tail = p.substr(p.find('*') + 1);
                    while (!tail.empty() && (tail.front() == '\\' || tail.front() == '/'))
                        tail.erase(0, 1);
                    present = false;
                    if (!tail.empty())
                        for (fs::recursive_directory_iterator it(base, ec), end; it != end && !ec; it.increment(ec))
                            if (util::contains(it->path().string(), tail)) { present = true; break; }
                }
            } else {
                std::error_code ec;
                present = fs::exists(p, ec);
            }
        } else if (live) {
            // "HKCU\Software\...\Id" -> hive / path / value üçlüsü
            size_t bs1 = key.find('\\');
            size_t bsl = key.rfind('\\');
            if (bs1 != std::string::npos && bsl != bs1) {
                RegSnapshot p;
                p.hive = key.substr(0, bs1);
                p.path = key.substr(bs1 + 1, bsl - bs1 - 1);
                p.value = key.substr(bsl + 1);
                auto res = snap->registry_scan({p});
                present = !res.empty() && res[0].exists;
            } else {
                present = true;   // anahtar-düzeyi kimlik (UserAssist gibi) — var kabul
            }
        } else {
            // demo: vanilla = kurulumda üretilmiş kabul — x6: demo_absent işaretliyse
            // (Chrome/Firefox gibi "kurulursa olur" kimlikler) dürüst modelde YOK say
            present = util::contains(util::lower(snap->label()), "vanilla") &&
                      !j->get_bool("demo_absent", false);
        }
        if (kind == "rapor") {
            f.verdict = Verdict::BILGI;
            f.severity = 3;
            f.detail = present ? "mevcut (kurulum kimliği)" : "yok";
            f.fix = reset;   // "(silme — aktivasyon bozulur)" gibi açıklamalar
        } else if (!present) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "iz yok";
        } else {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = kind == "rotate" ? 7 : 5;
            f.detail = kind == "rotate" ? "KİMLİK DURUYOR — döndür/sil" : "birikmiş kullanım günlüğü";
            f.fix = reset;
        }
        tally(r, f);
    }
}

// ---------------------------------------------------------------------------
// 5g) BAŞLANGIÇ KATMANI — Run/RunOnce + klasörler + Winlogon (x5)
//      Vanilla'da OneDrive/Edge-prelaunch/Teams girişleri; Winlogon hijack denetimi;
//      canlı modda DB-DIŞI girişler ayrıca ŞÜPHELİ işaretlenir (autoruns etkisi).
// ---------------------------------------------------------------------------
void find_startups(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    const auto entries = snap->startup_entries();
    for (auto& j : db.startup) {
        std::string loc = j->get_str("loc");
        std::string value = j->get_str("value");
        std::string verdict = j->get_str("verdict");
        bool prefix = j->get_bool("prefix", false);
        std::string stem = util::contains(value, "*") ? value.substr(0, value.find('*')) : value;

        // (a) winlogon kancaları — değerin KENDİSİ denetlenir (hijack tespiti)
        if (loc == "winlogon") {
            RegSnapshot p;
            p.hive = j->get_str("hive"); p.path = j->get_str("path"); p.value = value;
            auto res = snap->registry_scan({p});
            std::string good = j->get_str("good");
            auto tok_count = [](const std::string& s) {
                int n = 0; bool in = false;
                for (char c : s) {
                    if (c == ' ' || c == '\t' || c == ',' || c == '\0') { in = false; }
                    else if (!in) { in = true; ++n; }
                }
                return n;
            };
            Finding f;
            f.module = "başlangıç"; f.id = "st:" + j->get_str("id");
            f.title = value + " @ " + j->get_str("hive") + "\\" + j->get_str("path");
            f.source = "winlogon oturum kancası";
            f.why = j->get_str("why");
            if (res.empty() || !res[0].exists) {
                f.verdict = Verdict::BILGI;
                f.detail = "değer yok — varsayılan bozulmamış";
            } else if (util::contains(util::lower(res[0].sdata), util::lower(good)) &&
                       tok_count(res[0].sdata) <= tok_count(good)) {
                f.verdict = Verdict::TEMIZ;
                f.detail = "doğru değerde: " + res[0].sdata;
            } else {
                f.verdict = Verdict::KAN_EMICI;
                f.severity = 9;
                f.detail = "HIJACK! " + res[0].sdata + " (beklenen: " + good + ")";
                f.fix = j->get_str("close");
            }
            tally(r, f);
            continue;
        }

        // (b) run/klasör girişleri — varlık tespiti
        const StartupSnapshot* hit = nullptr;
        for (auto& s : entries) {
            bool m = prefix ? util::starts_with(util::lower(s.value), util::lower(stem))
                            : util::iequals(s.value, value);
            if (m && util::iequals(s.hive, j->get_str("hive"))) { hit = &s; break; }
        }
        Finding f;
        f.module = "başlangıç"; f.id = "st:" + j->get_str("id");
        f.title = value + " @ " + j->get_str("hive") + "\\" + j->get_str("path");
        f.source = "Run anahtarı";
        f.why = j->get_str("why");
        if (!hit) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "giriş yok";
        } else if (verdict == "kapat") {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = 6;
            f.detail = "GİRİŞ KURULU — " + hit->data;
            f.fix = j->get_str("close");
        } else {  // dokunma
            f.verdict = Verdict::BILGI;
            f.detail = "meşru sistem girişi kurulu — DOKUNMA";
        }
        tally(r, f);
    }
    // (c) DB-DIŞI girişler — canlı sistemde her bilinmeyen başlangıç girişi rapora girer
    for (auto& s : entries) {
        bool matched = false;
        for (auto& j : db.startup) {
            if (!util::iequals(s.hive, j->get_str("hive"))) continue;
            std::string value = j->get_str("value");
            std::string stem = util::contains(value, "*") ? value.substr(0, value.find('*')) : value;
            bool m = j->get_bool("prefix", false)
                     ? util::starts_with(util::lower(s.value), util::lower(stem))
                     : util::iequals(s.value, value);
            if (m) { matched = true; break; }
        }
        if (matched) continue;
        Finding f;
        f.module = "başlangıç"; f.id = "st?:" + s.hive + "|" + s.value;
        f.title = s.value + " @ " + (s.hive == "FOLDER" ? s.path : s.hive + "\\" + s.path);
        f.source = s.hive == "FOLDER" ? "başlangıç klasörü" : "Run anahtarı";
        f.verdict = Verdict::SUPHELI;
        f.severity = 5;
        f.detail = "DB dışı başlangıç girişi: " + s.data;
        f.why = "bilgi bankamda yok — bu programın otomatik başlamasına gerçekten ihtiyacın var mı?";
        f.fix = s.hive == "FOLDER"
                ? "denetle: explorer \"" + s.path + "\" · kaldır: del \"" + s.data + "\""
                : "denetle: reg query \"" + s.hive + "\\" + s.path + "\" /v \"" + s.value +
                  "\" · kaldır: reg delete \"" + s.hive + "\\" + s.path + "\" /v \"" + s.value + "\" /f";
        tally(r, f);
    }
}

// ---------------------------------------------------------------------------
// 5h) WMI KATMANI — kalıcı olay abonelikleri: GİZLİ kan emici kanalı (x5)
//      Görev Yöneticisi'nde görünmeyen, kurcalanmamış Windows'ta yaln sistem
//      aboneliği bulunan katman — canlı sistemde fazlası YAKALANIR.
// ---------------------------------------------------------------------------
void find_wmi(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    const auto subs = snap->wmi_subscriptions();
    for (auto& j : db.wmi) {
        std::string cls = j->get_str("cls");
        std::string kind = j->get_str("kind");
        std::vector<const WmiSnapshot*> hits;
        for (auto& w : subs)
            if (util::iequals(w.cls, cls) || util::contains(util::lower(w.cls), util::lower(cls)))
                hits.push_back(&w);
        Finding f;
        f.module = "wmi"; f.id = "wmi:" + j->get_str("id");
        f.title = j->get_str("name");
        f.source = "gizli abonelik kanalı";
        f.why = j->get_str("why");
        if (hits.empty()) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "abonelik yok";
        } else if (kind == "legit") {
            f.verdict = Verdict::BILGI;
            f.detail = "sistem aboneliği kurulu: " + hits[0]->name + " — DOKUNMA";
        } else {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = kind == "consumer" ? 9 : 7;
            f.detail = "ABONELİK KURULU (" + std::to_string(hits.size()) + "): " + hits[0]->name;
            f.fix = j->get_str("close");
        }
        tally(r, f);
    }
}

// ---------------------------------------------------------------------------
// 5i) ALTYAPI KATMANI (x6) — 7 gizli gözetim ailesi:
//   yakalama: paket yakalama altyapısı (wireshark sınıfı: npcap/netsh trace/pktmon/NDIS ETW)
//   minifilter: kernel dosya/ağ filtreleri + DB-dışı filtre tespiti
//   mdm: kurumsal cihaz kaydı/izleme (Enrollments/AAD/PolicyManager)
//   lsp: DLL enjeksiyon kanalları (AppInit/LSA/ağ sağlayıcı/yazdırma/Winlogon Notify)
//   dns: NRPT gizli yönlendirme + DoH + WPAD
//   olay: WEC abonelikleri (log dışa akışı) + Sysmon
//   sertifika: MITM kök sertifikaları (Zscaler/Fortinet ailesi)
// ---------------------------------------------------------------------------
const char* infra_module(const std::string& kind) {
    if (kind == "capture")    return "yakalama";
    if (kind == "minifilter")  return "minifilter";
    if (kind == "mdm")         return "mdm";
    if (kind == "lsp")         return "lsp";
    if (kind == "dns")         return "dns";
    if (kind == "olay")        return "olay";
    if (kind == "sertifika")   return "sertifika";
    return "altyapı";
}

void find_infra(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    const auto infra = snap->infra_scan();
    for (auto& j : db.infra) {
        std::string kind = j->get_str("kind");
        std::string id = j->get_str("id");
        std::string good = j->get_str("good");
        // anlık görüntüde ara
        const InfraSnapshot* hit = nullptr;
        for (auto& i : infra)
            if (i.kind == kind && i.id == id) { hit = &i; break; }
        Finding f;
        f.module = infra_module(kind);
        f.id = "infra:" + id;
        f.title = j->get_str("name");
        f.source = "altyapı katmanı (x6)";
        f.why = j->get_str("why");
        if (!hit || hit->state == "yok") {
            // sistemde görülmedi — kanal kapalı / meşru durum
            f.verdict = Verdict::TEMIZ;
            f.detail = "iz yok";
            tally(r, f);
            continue;
        }
        // durum: good ile eşleşiyorsa güvenli
        std::string st = hit->state;
        if (st == good || st == "iyi") {
            f.verdict = Verdict::BILGI;
            f.detail = st + (hit->extra.empty() ? "" : " — " + hit->extra);
            tally(r, f);
            continue;
        }
        // kanal açık/kurulu/aktif — DB kararı uygulanır
        std::string verdict = j->get_str("verdict");
        f.severity = (int)j->get_long("sev", 5);
        f.verdict = verdict == "KAN_EMICI" ? Verdict::KAN_EMICI : Verdict::SUPHELI;
        f.detail = "DURUM: " + st + (hit->extra.empty() ? "" : " · " + hit->extra);
        // özel eşikleme: aktif oturumlar/enjeksiyon/fazla giriş en ağır cezayı alır
        if (st == "aktif" || st == "enjekte" || st == "fazlası") {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = std::max(f.severity, 9);
            if (st == "aktif")   f.detail = "ŞU AN ÇALIŞIYOR — " + f.detail;
            if (st == "enjekte") f.detail = "ENJEKSİYON TESPİT EDİLDİ — " + f.detail;
            if (st == "fazlası") f.detail = "BEKLENEN DIŞI GİRİŞ: " + hit->extra + " — " + f.detail;
        }
        f.fix = j->get_str("fix");
        tally(r, f);
    }
    // DB-DIŞI minifilter (canlı): bilinmeyen çekirdek filtre = her dosya/ağ işlemini görebilir
    bool live = util::contains(snap->label(), "canlı");
    if (live) {
        std::set<std::string> known;
        for (auto& j : db.infra) {
            std::string p = j->get_str("probe");
            if (util::starts_with(p, "minifilter:"))
                known.insert(util::lower(p.substr(strlen("minifilter:"))));
        }
        for (auto& i : infra) {
            if (i.kind != "minifilter" || i.state != "kurulu") continue;
            // canlı toplama formatı: id = "mini:<sürücü-adı>"
            if (util::starts_with(i.id, "mini:")) {
                std::string drv = util::lower(i.id.substr(5));
                if (known.count(drv) || known.count(drv + ".sys")) continue;
                Finding f;
                f.module = "minifilter"; f.id = "infra?:" + i.id;
                f.title = i.id.substr(5) + " — DB DIŞI çekirdek filtresi";
                f.source = "altyapı katmanı (x6) — DB-dışı tarama";
                f.verdict = Verdict::SUPHELI;
                f.severity = 6;
                f.detail = "bilgi bankamda olmayan minifilter: " + i.extra;
                f.why = "Her dosya/ağ işlemi bu filtreden geçiyor — ne yaptığını kimse doğrulayamıyor "
                        "(fltmc instances → geliştiricisini gör)";
                f.fix = "fltmc instances | findstr /i " + i.id.substr(5) +
                        " · doğrulayamıyorsan: sc stop " + i.id.substr(5) +
                        " & sc config " + i.id.substr(5) + " start= disabled";
                tally(r, f);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 6) AĞ — Wireshark gözleminin otomasyonu (x3.3)
// ---------------------------------------------------------------------------
void find_net(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    for (auto& c : snap->connections()) {
        std::string remote_l = util::lower(c.remote);
        std::string cls = netmon::classify_remote(c.remote);
        if (cls == "temiz") continue;   // rapora gerek yok
        Finding f;
        f.module = "ağ"; f.id = "net:" + c.process + ":" + c.remote;
        std::string who = c.process;
        if (!c.svchost_services.empty()) who += " (" + c.svchost_services + ")";
        f.title = who + " → " + c.remote + " [" + c.state + "]";
        f.detail = "sınıf: " + cls;
        if (cls == "TELEMETRİ" || util::starts_with(cls, "MS — telemetri")) {
            f.verdict = Verdict::KAN_EMICI;
            f.severity = 10;   // x3.3: svchost sürekli MS'ye veri gönderiyor
            f.why = "KAN EMİCİ ucu — DiagTrack/telemetri ailesi buraya GÖNDERİYOR (Wireshark gözlemi)";
            f.fix = "hosts'a ekle: 0.0.0.0 " + host_of(c.remote) +
                    " — sonra: izleyici kapat --uygula";
            f.detail += " · süreç: " + who;
        } else if (cls == "LLMNR" || cls == "mDNS") {
            f.verdict = Verdict::SUPHELI;
            f.severity = 5;
            f.why = "Yerel ad çözümleme yayınları — gizlilik sızıntısı + spoofing riski";
            f.fix = "gpedit: Bilgisayar Yapılandırması → Yönetim Şablonları → Ağ → DNS → 'Çok noktaya yayın ad çözümlemesini kapat'";
        } else if (cls == "NCSI") {
            f.verdict = Verdict::BILGI;
            f.why = "Ağ bağlantı durumu bildirimi — telemetri DEĞİL (wireshark'ta 'kaynağı belirsiz' görünen trafiğin büyük kısmı bu)";
            f.fix = "kapatmak istersen: gpedit 'NCSI' ilkesi (bağlantı ikonu bozulur)";
        } else if (cls == "CRL/OCSP") {
            f.verdict = Verdict::BILGI;
            f.why = "Sertifika iptal listesi — normal güvenlik trafiği";
            f.fix = "";
        } else {  // BİLİNMİYEN
            f.verdict = Verdict::SUPHELI;
            f.severity = 7;
            f.why = "Kaynağı belirsiz trafik (x3.3) — atıf yap: pktmon start --comp nics; pktmon etl2pcapng";
            f.fix = "izleyici izle --atama → süreç haritası çıkarır";
        }
        tally(r, f);
    }
}

// ---------------------------------------------------------------------------
// 7) WU DAYANIKLILIĞI — "kapatsan bile geri açar" vektörleri (x3.3)
// ---------------------------------------------------------------------------
void find_wu(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    WuState w = snap->wu_state();
    auto& db = data::db();
    Finding f;
    f.module = "wu"; f.id = "wu:dayaniklilik";
    f.title = "Windows Update geri açılma riski: " + std::to_string(w.reopen_risk) + "/10";
    f.source = "wu_resilience";
    f.detail = "wuauserv: " + std::string(w.wuauserv_running ? "ÇALIŞIYOR" : (w.wuauserv_disabled ? "devre dışı" : "?")) +
               " · WaaSMedicSvc: " + std::string(w.waasmedic_disabled ? "devre dışı" : "AYAKTA") +
               " · UsoSvc: " + std::string(w.uso_disabled ? "devre dışı" : "AYAKTA") +
               " · DoSvc: " + std::string(w.dosvc_disabled ? "devre dışı" : (w.dosvc_running ? "ÇALIŞIYOR" : "ayakta")) +
               " · NoAutoUpdate=" + (w.noautoupdate < 0 ? "?" : std::to_string(w.noautoupdate)) +
               " · DODownloadMode=" + (w.dodownload_mode < 0 ? "?" : std::to_string(w.dodownload_mode));
    if (w.reopen_risk >= 6) {
        f.verdict = Verdict::KAN_EMICI;
        f.severity = 9;
        f.why = db.wu_res ? db.wu_res->get_str("problem") :
                "WaaSMedicSvc kendini onarıp WU'yu GERİ AÇAR (x3.3 gözlemi: 'kapatsan bile zorla açması')";
        f.fix = "izleyici kapat --perm  (ACL kilidi) + bekci kur";
        tally(r, f);
    } else if (w.reopen_risk >= 3) {
        f.verdict = Verdict::SUPHELI;
        f.severity = 5;
        f.why = "Kısmi kilit — medic ACL'i yoksa geri açabilir";
        f.fix = "izleyici kapat --perm";
        tally(r, f);
    } else {
        f.verdict = Verdict::TEMIZ;
        f.detail += " · kilitli";
        tally(r, f);
    }
    // DoSvc P2P upload özel uyarısı
    if (w.dodownload_mode != 100 && w.dodownload_mode != 1 && w.dodownload_mode != 0) {
        Finding g;
        g.module = "wu"; g.id = "wu:dosvc";
        g.title = "Delivery Optimization P2P modu AÇIK";
        g.verdict = Verdict::KAN_EMICI;
        g.severity = 8;
        g.detail = "DODownloadMode=" + std::to_string(w.dodownload_mode) + " — internetten gelen YÜKLER, İNTERNETE GÖNDERİR (upload)";
        g.why = "PC'n hem indiriyor hem DİĞER İPERE PC'LERE paket DAĞITIYOR — senin bant genişliğin MS'nin CDN'i";
        g.fix = "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DeliveryOptimization\" /v DODownloadMode /t REG_DWORD /d 100 /f";
        tally(r, g);
    }
}

// ---------------------------------------------------------------------------
// 8) ÜÇÜNCÜ PARTİ — NVIDIA / VS / Edge / Google / Office aileleri (özet)
// ---------------------------------------------------------------------------
void find_thirdparty(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    if (!db.thirdparty) return;
    const Json* tp = db.thirdparty.get();
    // x6: aileler sabit liste DEĞIL — bilgi bankasındaki her aile dinamik taranır
    //     (nvidia/visualstudio/edge/google/office/amd_intel + x6 madencilik: spotify/
    //      mozilla/brave/opera/adobe/ea/ubisoft/blizzard/epic/steam/zoom/dropbox/...)
    std::vector<std::string> fams;
    for (auto& kv : tp->obj)
        if (kv.second && kv.second->is_obj())
            fams.push_back(kv.first);
    for (auto& fam : fams) {
        const Json* f = tp->get(fam);
        if (!f) continue;
        // aile bulgularını topla: servis+görev+reg'lerde family == fam olan kaç açık?
        int open = 0, total = 0;
        for (auto& x : r.findings) {
            if (util::iequals(x.source, fam)) {
                ++total;
                if (x.verdict == Verdict::KAN_EMICI) ++open;
            }
        }
        if (total == 0) continue;
        Finding g;
        g.module = "üçüncü parti"; g.id = "tp:" + std::string(fam);
        g.title = std::string(fam) + " telemetri ailesi";
        g.detail = std::to_string(open) + "/" + std::to_string(total) + " bileşen açık";
        // x6: sources dizge VEYA dizi olabilir — birleştir
        if (const Json* srcs = f->get("sources")) {
            if (srcs->is_str()) g.why = srcs->str;
            else if (srcs->is_arr())
                for (auto& e : srcs->arr) {
                    if (!e->is_str()) continue;
                    if (!g.why.empty()) g.why += " · ";
                    g.why += e->str;
                }
        }
        if (open > 0) {
            g.verdict = Verdict::KAN_EMICI;
            g.severity = 7;
            g.fix = f->get_str("close");
        } else {
            g.verdict = Verdict::TEMIZ;
            g.fix = "";
        }
        tally(r, g);
    }
}

// ---------------------------------------------------------------------------
// x8: canlı güvenlik duvarı kuralları (Windows: netsh; başka platformda boş)
// ---------------------------------------------------------------------------
std::string firewall_show_all() {
#ifdef _WIN32
    FILE* p = _popen("netsh advfirewall firewall show rule name=all 2>nul", "r");
    if (!p) return "";
    std::string out;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0) out.append(buf, n);
    _pclose(p);
    return util::lower(out);
#else
    return "";
#endif
}

// ---------------------------------------------------------------------------
// x8: UÇ KATMANI — hosts blok listesi kapsamı (Wireshark sınıfı gözlem)
// hosts_derived birikimi (prov>=2 | trusted). demo vanilla = uçlar AÇIK;
// temiz = kapat --uygula hosts'u yazdı; canlı = gerçek hosts dosyası okunur.
// ---------------------------------------------------------------------------
void find_endpoints(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    if (!db.domains) return;
    const Json* hd = db.domains->get("hosts_derived");
    if (!hd || !hd->is_arr()) return;

    // canlı modda gerçek hosts içeriği; demo'da dürüst model
    std::set<std::string> blocked;
    bool live = false;
#ifdef _WIN32
    if (!util::contains(util::lower(snap->label()), "demo")) {
        live = true;
        const char* sysroot = std::getenv("SystemRoot");
        fs::path hp = fs::path(sysroot ? sysroot : "C:\\Windows") /
                      "System32" / "drivers" / "etc" / "hosts";
        std::ifstream hf(hp);
        std::string line;
        while (hf && std::getline(hf, line)) {
            line = util::lower(util::trim(line));
            if (line.empty() || line[0] == '#') continue;
            size_t sp = line.find(' ');
            if (sp == std::string::npos) continue;
            std::string first = line.substr(0, sp);
            if (first == "0.0.0.0" || first == "127.0.0.1") {
                std::string dom = util::trim(line.substr(sp));
                if (!dom.empty()) blocked.insert(dom);
            }
        }
    }
#endif
    bool vanilla = util::contains(util::lower(snap->label()), "vanilla");
    static const char* WHY =
        "bağımsız blok listesi birikimi (prov>=2 veya güvenilir hosts kaynağı — 306k-repo derin analiz)";
    for (auto& e : hd->arr) {
        if (!e || !e->is_str()) continue;
        const std::string& dom = e->str;
        Finding f;
        f.module = "uç"; f.id = "uç:" + dom;
        f.title = dom + " — izlenecek uç (blok listesi)";
        f.source = "hosts_derived";
        f.severity = 4;
        bool is_blocked = live ? blocked.count(util::lower(dom)) > 0 : !vanilla;
        if (is_blocked) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "hosts ile engelli (0.0.0.0) — Wireshark'ta bile sessiz";
        } else {
            f.verdict = Verdict::KAN_EMICI;
            f.detail = "AÇIK uç — bu adrese bağlantı kurulabilir (Wireshark gözlemi)";
            f.why = WHY;
            f.fix = "0.0.0.0 " + dom + "   (hosts satırı — kapat --uygula yazar)";
        }
        tally(r, f);
    }
}

// ---------------------------------------------------------------------------
// x8: GÜVENLİK DUVARI KATMANI — giden ikili engelleri (kernel/WFP)
// Program düzeyi: hosts + servis kapatma yetmezse ikili ağa çıkamaz.
// demo vanilla = engel yok; temiz = kural kuruldu; canlı = netsh show.
// ---------------------------------------------------------------------------
void find_firewall(const std::shared_ptr<SystemSnapshot>& snap, Result& r) {
    auto& db = data::db();
    std::string fwshow;
#ifdef _WIN32
    if (!util::contains(util::lower(snap->label()), "demo"))
        fwshow = firewall_show_all();
#endif
    bool vanilla = util::contains(util::lower(snap->label()), "vanilla");
    for (auto& j : db.firewall) {
        std::string id = j->get_str("id");
        std::string verdict = j->get_str("verdict");
        Finding f;
        f.module = "güvenlik duvarı"; f.id = "fw:" + id;
        f.title = j->get_str("prog") + " — giden bağlantı";
        f.source = "guvenlik_duvari";
        f.why = j->get_str("why");
        f.severity = 8;
        bool blocked = vanilla ? false
                      : (fwshow.empty() ? true
                                        : util::contains(fwshow, "izleyici: " + util::lower(id)));
        if (blocked) {
            f.verdict = Verdict::TEMIZ;
            f.detail = "giden bağlantı kuralıyla engelli (kernel/WFP düzeyi)";
        } else if (verdict == "izle") {
            f.verdict = Verdict::SUPHELI;
            f.detail = "giden bağlantı AÇIK — engellemek davranışı değiştirir (kullanıcı kararına bağlı)";
            f.fix = j->get_str("close");
        } else {
            f.verdict = Verdict::KAN_EMICI;
            f.detail = "giden bağlantı AÇIK — ikili serbestçe ağa çıkıyor";
            f.fix = j->get_str("close");
        }
        tally(r, f);
    }
}

}  // namespace

Result run(const std::shared_ptr<SystemSnapshot>& snap) {
    Result r;
    find_services(snap, r);
    find_tasks(snap, r);
    find_registry(snap, r);
    find_identities(snap, r);   // x4: GDID/kimlik avı + x5: adli depolar
    find_etw(snap, r);
    find_drivers(snap, r);
    find_appx(snap, r);
    find_startups(snap, r);     // x5: başlangıç katmanı (Run/klasör/Winlogon)
    find_wmi(snap, r);          // x5: gizli WMI abonelik kanalı
    find_infra(snap, r);        // x6: 7 altyapı ailesi (yakalama/kernel/mdm/lsp/dns/olay/sertifika)
    find_net(snap, r);
    find_wu(snap, r);
    find_thirdparty(snap, r);
    find_endpoints(snap, r);   // x8: uç katmanı — hosts blok listesi kapsamı
    find_firewall(snap, r);    // x8: giden ikili engelleri (kernel/WFP)
    // skor: kan emici azaltıcı
    int bad = r.kan_emici;
    r.score = bad == 0 ? 100 : std::max(0, 100 - bad * 7 - r.supheli * 2);
    return r;
}

}  // namespace find
}  // namespace iz
