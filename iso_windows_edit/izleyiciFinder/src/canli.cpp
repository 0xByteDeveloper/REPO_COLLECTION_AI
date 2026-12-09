// canli.cpp — 3. MOD: CANLI İZLEME olay motoru (x10 UI · VETERAN)
// Senin iznin dışındaki TCP bağlantılarını, İZİNSİZ GÜNCELLEME denemelerini
// (süreç BAŞLARKEN yakalar: wuauclt/TrustedInstaller/BraveUpdate/GoogleUpdate/...),
// tetiklenen gizli görevleri (CEIP: offline topla → internet gelince gönder),
// başlayan servisleri ve süreçleri gerçek zamanlı yakalar.
// Windows: gerçek toplama (netstat/svc/tasklist diff) · Linux: demo senaryo akışı
#include "iz.hpp"
#include <atomic>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <set>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#else
#include <ctime>
#endif

namespace iz {
namespace canli {

namespace {

std::mutex g_mtx;
std::deque<Event> g_buf;                    // son 3000 olay
std::atomic<bool> g_calisiyor{false};
std::atomic<bool> g_otomatik{false};
std::atomic<long> g_sayac{0}, g_kan{0}, g_engel{0}, g_bilgi{0};
std::atomic<int> g_sn{5};
std::thread g_th;

std::string simdi() {
    char b[32];
    time_t t = time(nullptr);
    struct tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    strftime(b, sizeof b, "%H:%M:%S", &lt);
    return b;
}

void bekle(int sn) {   // kesilebilir uyku (durdur komutu anında işlesin)
    for (int i = 0; i < sn * 10 && g_calisiyor; ++i) {
#ifdef _WIN32
        Sleep(100);
#else
        struct timespec ts{0, 100 * 1000 * 1000};
        nanosleep(&ts, nullptr);
#endif
    }
}

void olay_ekle(std::string tur, std::string surec, std::string hedef, std::string sinif,
               std::string hukum, std::string neden, std::string aksiyon = "") {
    Event e;
    e.id = ++g_sayac;
    e.saat = simdi();
    e.tur = std::move(tur); e.surec = std::move(surec); e.hedef = std::move(hedef);
    e.sinif = std::move(sinif); e.hukum = std::move(hukum); e.neden = std::move(neden);
    e.aksiyon = std::move(aksiyon);
    if (e.hukum == "KAN EMİCİ") ++g_kan;
    if (e.hukum == "BİLGİ") ++g_bilgi;
    if (!e.aksiyon.empty()) ++g_engel;
    std::lock_guard<std::mutex> lk(g_mtx);
    g_buf.push_back(std::move(e));
    if (g_buf.size() > 3000) g_buf.pop_front();
}

// sınıf → hüküm (netmon::classify_remote çıktısından)
std::string hukum_of(const std::string& sinif) {
    if (util::contains(sinif, "TELEMETRİ") || util::contains(sinif, "ÜÇÜNCÜ PARTİ"))
        return "KAN EMİCİ";
    if (sinif == "BİLİNMİYEN") return "ŞÜPHELİ";
    return "BİLGİ";   // NCSI / CRL / DoH / FCM / WU-DO → bilgi akışı
}

bool gunceci_mi(const std::string& proc) {   // izinsiz güncelleme ailesi
    std::string p = util::lower(proc);
    return util::contains(p, "uso") || util::contains(p, "wuau") ||
           util::contains(p, "waas") || util::contains(p, "update") ||
           util::contains(p, "trustedinstaller") || util::contains(p, "setup") ||
           util::contains(p, "upgrade") || util::contains(p, "installer");
}

// VETERAN: güncelleme/telemetri SÜREÇ ailesi — süreç adı + telemetri toplayıcılar
// (bağlantı kurmadan ÖNCE yakalanır: en erken izinsiz güncelleme sinyali)
bool kan_emici_surec_mi(const std::string& proc) {
    std::string p = util::lower(proc);
    static const char* AILE[] = {
        // güncelleme deneyicileri (sana sorulmadan kendini güncelleyenler)
        "wuauclt", "trustedinstaller", "usoclient", "waasmedic", "setup",  // MS/WU
        "braveupdate", "googleupdate", "edgeupdate", "opupdateupdate",       // tarayıcı
        "update.exe", "updater", "upgrade",                                     // genel
        "jusched", "adobearm", "acrobat",                                        // Java/Adobe
        "nvtelemetry", "nvsmiter", "nvcontainer",                               // NVIDIA
        // telemetri toplayıcıları (VS/Office/SQM)
        "vsceip", "msoia", "wsqmcons", "compattelrunner", "diagtrack",
        "svchost.exe (diagtrack)",
        "celpprov", "devicecensus", "percossession",                            // CEIP
        "officeclicktorun", "integrator",                                        // Office
    };
    for (auto* a : AILE)
        if (util::contains(p, a)) return true;
    return gunceci_mi(proc);
}

// ---------------------------------------------------------------------------
// Windows — gerçek polis: snapshot farklarından olay üret
// ---------------------------------------------------------------------------
#ifdef _WIN32
void tur_windows() {
    static std::set<std::string> onceki_conn;
    static std::set<std::string> onceki_servis;
    static std::map<std::string, std::string> onceki_gorev;
    auto snap = make_live_snapshot();
    if (!snap) return;

    // 1) TCP bağlantıları — senin iznin dışında kurulan her bağlantı
    for (auto& c : snap->connections()) {
        if (c.state != "ESTABLISHED") continue;
        std::string key = std::to_string(c.pid) + "|" + c.remote;
        if (onceki_conn.count(key)) continue;
        onceki_conn.insert(key);
        std::string sinif = netmon::classify_remote(c.remote);
        if (sinif == "temiz") continue;
        std::string who = c.process + (c.svchost_services.empty() ? "" : " (" + c.svchost_services + ")");
        std::string hukum = hukum_of(sinif);
        std::string tur = gunceci_mi(c.process) ? "GÜNCELLEME" : "TCP";
        std::string neden = hukum == "KAN EMİCİ"
            ? "senin iznin dışında giden bağlantı — hosts bloğu + güvenlik duvarı kapatır"
            : "sınıflandırılmış bağlantı (Wireshark gözlemi)";
        std::string aksiyon;
        if (hukum == "KAN EMİCİ" && g_otomatik && c.pid > 4) {
            std::string cmd = "taskkill /F /PID " + std::to_string(c.pid) + " >nul 2>&1";
            aksiyon = (std::system(cmd.c_str()) == 0)
                ? "ENGELLENDİ: süreç kesildi (taskkill PID " + std::to_string(c.pid) + ")"
                : "engelleme BAŞARISIZ — yönetici olarak çalıştır";
        }
        olay_ekle(tur, who, c.remote, sinif, hukum, neden, aksiyon);
    }

    // 2) servis başlangıçları — kan emici DB eşleşmesi
    auto& db = data::db();
    for (auto& s : snap->services()) {
        if (!s.running) continue;
        std::string key = util::lower(s.name);
        if (onceki_servis.count(key)) continue;
        onceki_servis.insert(key);
        for (auto& j : db.services) {
            if (!util::iequals(j->get_str("name"), s.name)) continue;
            if (j->get_str("verdict") != "kapat") continue;
            std::string fix = j->get_str("close");
            std::string aksiyon;
            if (g_otomatik && !fix.empty()) {
                aksiyon = (std::system((fix + " >nul 2>&1").c_str()) == 0)
                    ? "ENGELLENDİ: " + fix : "engelleme BAŞARISIZ (yönetici?)";
            }
            olay_ekle("SERVİS", s.name + " — " + j->get_str("display"),
                      "çalışmaya başladı", "TELEMETRİ servisi", "KAN EMİCİ",
                      j->get_str("risk"), aksiyon);
            break;
        }
    }

    // 3) görev tetiklenmeleri — CEIP "offline topla → internet gelince gönder"
    for (auto& t : snap->tasks()) {
        std::string key = util::lower(t.path);
        auto it = onceki_gorev.find(key);
        bool yeni = (it == onceki_gorev.end());
        bool degisti = !yeni && it->second != t.last_run;
        if (degisti) it->second = t.last_run;
        if (yeni) onceki_gorev.emplace(key, t.last_run);
        if (!degisti) continue;
        for (auto& j : db.tasks) {
            if (!util::iequals(j->get_str("path"), t.path)) continue;
            std::string hukum = j->get_str("verdict") == "kapat" ? "KAN EMİCİ" : "ŞÜPHELİ";
            std::string aksiyon;
            if (hukum == "KAN EMİCİ" && g_otomatik) {
                std::string fix = j->get_str("close");
                if (!fix.empty())
                    aksiyon = (std::system((fix + " >nul 2>&1").c_str()) == 0)
                        ? "ENGELLENDİ: görev devre dışı" : "engelleme BAŞARISIZ (yönetici?)";
            }
            olay_ekle("GÖREV", "Görev Zamanlayıcı", t.path,
                      "zamanlanmış görev tetiklendi", hukum, j->get_str("risk"), aksiyon);
            break;
        }
    }

    // 4) VETERAN: SÜREÇ BAŞLANGIÇLARI — izinsiz güncelleme/telemetri süreci
    //    BAŞLADIĞI anda yakala (bağlantı kurmadan önce — en erken sinyal)
    static std::set<std::string> onceki_surec;
    for (auto& pr : snap->processes()) {
        std::string key = util::lower(pr);   // ProcessSnapshot: süreç adı listesi
        if (onceki_surec.count(key)) continue;
        onceki_surec.insert(key);
        if (!kan_emici_surec_mi(pr)) continue;
        std::string aksiyon;
        if (g_otomatik) {
            std::string cmd = "taskkill /F /IM \"" + pr + "\" >nul 2>&1";
            aksiyon = (std::system(cmd.c_str()) == 0)
                ? "ENGELLENDİ: süreç başlar başlamaz kesildi (taskkill /IM " + pr + ")"
                : "engelleme BAŞARISIZ — yönetici olarak çalıştır";
        }
        std::string tur = gunceci_mi(pr) ? "GÜNCELLEME DENEMESİ" : "TELEMETRİ SÜRECİ";
        olay_ekle(tur, pr, "süreç başladı", "izinsiz süreç ailesi", "KAN EMİCİ",
                  "senin iznin dışında güncelleme/telemetri süreci ayağa kalktı "
                  "(bağlantı kurmadan yakalandı)", aksiyon);
    }
}
#endif  // _WIN32

// ---------------------------------------------------------------------------
// Demo senaryo akışı — kullanıcının gerçek gözlemlerinden sahne sahne
// (Linux'ta UI'ı denemek için; ekranda DEMO etiketi taşır)
// ---------------------------------------------------------------------------
struct Sahne {
    const char* tur, *surec, *hedef, *sinif, *neden;
    const char* hukum;   // "KAN EMİCİ" | "ŞÜPHELİ" | "BİLGİ"
};

const Sahne SAHNELER[] = {
    {"TCP", "svchost.exe (DiagTrack)", "settings-win.data.microsoft.com:443", "TELEMETRİ",
     "tüm programlar kapalıyken bile Wireshark'ta görünen bağlantı — bağlı kullanıcı deneyimi telemetrisi", "KAN EMİCİ"},
    {"TCP", "CompatTelRunner.exe", "telecommand.telemetry.microsoft.com:443", "TELEMETRİ",
     "uyumluluk telemetrisi toplayıcısı — kapanırsa veri toplayamaz", "KAN EMİCİ"},
    {"GÜNCELLEME", "UsoSvc (Update Session Orchestrator)", "update.microsoft.com:443", "WU/DO",
     "sana sorulmadan güncelleme oturumu — WU üçlüsü (wuauserv/UsoSvc/WaaSMedicSvc) yeniden tetiklendi", "KAN EMİCİ"},
    {"GÖREV", "Görev Zamanlayıcı", "\\Microsoft\\Windows\\Customer Experience Improvement Program\\Consolidator",
     "CEIP: veri paketi gönderimi", "internet yokken toplanan veriler internet gelince gönderilir (CEIP üçlemesi: Consolidator/UsbCeip/Proxy)", "KAN EMİCİ"},
    {"GÖREV", "Görev Zamanlayıcı", "\\Microsoft\\Windows\\Application Experience\\AitAgent",
     "CEIP: uygulama kullanım sayımı", "uygulama kullanımı offline birikiyor, AitAgent periyodik olarak gönderiyor", "KAN EMİCİ"},
    {"TCP", "BraveUpdate.exe", "update.googleapis.com:443", "ÜÇÜNCÜ PARTİ (browser-update)",
     "tarayıcı kendini sormadan güncellemeye çalışıyor — görev + servis ikilisi kapatılır", "KAN EMİCİ"},
    {"TCP", "GoogleUpdate.exe", "clients2.google.com:443", "ÜÇÜNCÜ PARTİ (google-update)",
     "Google güncelleme servisi arka planda bağlantı kuruyor", "KAN EMİCİ"},
    {"TCP", "EdgeUpdate.exe", "msedge.api.cdp.microsoft.com:443", "ÜÇÜNCÜ PARTİ (edge-update)",
     "Edge güncelleyici — svchost içinde değil, kendi süreçlerinde gezer", "KAN EMİCİ"},
    {"TCP", "VSCEIP.exe (Visual Studio 2019)", "vortex.data.microsoft.com:443", "TELEMETRİ",
     "VS 2019'da program derlerken 'telemetri' adı altında bağlantı kuran CEIP süreci", "KAN EMİCİ"},
    {"TCP", "msoia.exe (Office)", "officeclient.microsoft.com:443", "TELEMETRİ",
     "Office kullanım telemetrisi (Msoia = Office Insights)", "KAN EMİCİ"},
    {"TCP", "wsqmcons.exe", "telemetry.appex.bing.net:443", "TELEMETRİ",
     "Windows SQM konsolidasyonu — müşteri deneyimi verisi", "KAN EMİCİ"},
    {"TCP", "NvTelemetryContainer.exe", "telemetry.nvidia.com:443", "ÜÇÜNCÜ PARTİ (nvidia)",
     "NVIDIA sürücü telemetrisi — sürücü kurulumunda görevleri beraber gelir", "KAN EMİCİ"},
    {"TCP", "AdobeGCClient.exe", "gcs.adobe.io:443", "ÜÇÜNCÜ PARTİ (adobe)",
     "Adobe Genuine Service — ARM (Auto Updater) ailesi", "KAN EMİCİ"},
    {"SERVİS", "DiagTrack — Bağlı Kullanıcı Deneyimleri ve Telemetri", "çalışmaya başladı", "TELEMETRİ servisi",
     "kan emici anası: veri toplayıp Settings/Telemedium uçlarına gönderir", "KAN EMİCİ"},
    {"TCP", "rundll32.exe", "20.55.13x.x:443", "BİLİNMİYEN",
     "tanımsız süreç giden bağlantı kurdu — süreci ve hedefi izleyiciFinder'dan sorgula", "ŞÜPHELİ"},
    {"TCP", "svchost.exe (NlaSvc — NCSI)", "www.msftconnecttest.com:80", "NCSI",
     "ağ bağlantı denetimi (normalde masum ama kapatılabilir)", "BİLGİ"},
    {"GÖREV", "Görev Zamanlayıcı", "\\Microsoft\\Windows\\WindowsUpdate\\Automatic App Update",
     "mağaza uygulaması güncellemesi", "Store uygulamaları arka planda kendi kendine güncellenir", "KAN EMİCİ"},
    {"TCP", "jusched.exe (Java)", "java.com:443", "ÜÇÜNCÜ PARTİ (java)",
     "Java güncelleme denetimi — klasik arka plan kan emicisi", "KAN EMİCİ"},
    {"GÜNCELLEME DENEMESİ", "wuauclt.exe (Windows Update)", "süreç başladı",
     "izinsiz süreç ailesi",
     "izinsiz güncelleme denemesi: süreç BAŞLARKEN yakalandı (bağlantı kurmadan) — otomatik engelle açıkken anında kesilir", "KAN EMİCİ"},
    {"GÜNCELLEME DENEMESİ", "TrustedInstaller.exe (Moduler Windows Installer)", "süreç başladı",
     "izinsiz süreç ailesi",
     "WU kurulum motoru ayağa kalktı — wuauserv/UsoSvc tetiklemesiyle bir güncelleme paketi kuruluyor", "KAN EMİCİ"},
    {"GÜNCELLEME DENEMESİ", "BraveUpdate.exe (Brave Tarayıcı)", "süreç başladı",
     "izinsiz süreç ailesi",
     "tarayıcı kendi güncelleyicisini başlattı — BraveUpdate görev+servis ikilisi kapatılmalı", "KAN EMİCİ"},
    {"TELEMETRİ SÜRECİ", "VSCEIP.exe (Visual Studio 2019)", "süreç başladı",
     "izinsiz süreç ailesi",
     "VS 2019'da program derlerken 'telemetri' adı altında bağlantı kuran CEIP süreci — derleme sırasında dahi izlemede", "KAN EMİCİ"},
};

void tur_demo() {
    static size_t i = 0;
    const size_t N = sizeof(SAHNELER) / sizeof(SAHNELER[0]);
    // her tıkta 2 sahne; her 5. tıkta +1 BİLGİ olayı
    for (int k = 0; k < 2 && g_calisiyor; ++k) {
        const Sahne& s = SAHNELER[i % N];
        ++i;
        std::string aksiyon;
        if (g_otomatik && std::string(s.hukum) == "KAN EMİCİ")
            aksiyon = "ENGELLENDİ (demo): süreç kesildi + uç hosts bloğunda (0.0.0.0)";
        olay_ekle(s.tur, std::string("[DEMO] ") + s.surec, s.hedef, s.sinif, s.hukum, s.neden, aksiyon);
    }
    if (i % 5 == 0)
        olay_ekle("SİSTEM", "izleyiciFinder", "izleme turu tamamlandı", "CANLI İZLEME",
                 "BİLGİ", "son turda yeni kan emici olay yakalandı — otomatik engelleme "
                 + std::string(g_otomatik ? "AÇIK" : "KAPALI"));
}

void dongu() {
    // açılış olayı: mod etiketi
#ifdef _WIN32
    olay_ekle("SİSTEM", "izleyiciFinder", "CANLI Windows izlemesi başladı", "CANLI İZLEME", "BİLGİ",
              "gerçek sistemden: TCP bağlantıları, servis başlangıçları ve görev tetiklenmeleri izleniyor");
#else
    olay_ekle("SİSTEM", "izleyiciFinder", "DEMO izleme akışı başladı", "CANLI İZLEME", "BİLGİ",
              "Linux'ta demo senaryolar akıyor — Windows'ta gerçek sistemden izler");
#endif
    while (g_calisiyor) {
#ifdef _WIN32
        tur_windows();
#else
        tur_demo();
#endif
        bekle(g_sn.load());
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Genel API — web paneli ve CLI buradan yönetir
// ---------------------------------------------------------------------------
void basla(int sn) {
    if (g_calisiyor) return;
    if (sn >= 1 && sn <= 60) g_sn = sn;
    g_calisiyor = true;
    g_th = std::thread(dongu);
}

void durdur() {
    g_calisiyor = false;
    if (g_th.joinable()) g_th.join();
    olay_ekle("SİSTEM", "izleyiciFinder", "izleme durduruldu", "CANLI İZLEME", "BİLGİ",
              "izleme duraklatıldı — olaylar bellekte ve kaydedilebilir");
}

bool calisiyor() { return g_calisiyor; }

void otomatik_engelle(bool on) {
    g_otomatik = on;
    olay_ekle("SİSTEM", "izleyiciFinder",
              on ? "OTOMATİK ENGELLEME AÇIK" : "OTOMATİK ENGELLEME KAPALI",
              "CANLI İZLEME", "BİLGİ",
              on ? "yakalanan her kan emici olay anında kesilir (taskkill + sc + schtasks)"
                 : "olaylar yalnızca raporlanır");
}

bool otomatik_mi() { return g_otomatik; }

std::vector<Event> olaylar(long son_id, int azami) {
    std::lock_guard<std::mutex> lk(g_mtx);
    std::vector<Event> out;
    for (auto it = g_buf.rbegin(); it != g_buf.rend(); ++it) {   // en yeni önce
        if ((long long)out.size() >= (long long)(azami > 0 ? azami : 100)) break;
        if (it->id <= son_id) break;
        out.push_back(*it);
    }
    return out;
}

long sayac() { return g_sayac; }
long kan_sayisi() { return g_kan; }
long engellenen_sayisi() { return g_engel; }
long bilgi_sayisi() { return g_bilgi; }

int kaydet(const fs::path& yol, const std::string& bicim) {
    std::vector<Event> kopya;
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        for (auto& e : g_buf) kopya.push_back(e);
    }
    std::string b = util::lower(bicim);
    std::string uz = util::lower(yol.string());
    bool csv = util::contains(b, "csv") || util::ends_with(uz, ".csv");
    bool json = util::contains(b, "json") || util::ends_with(uz, ".json");
    std::ofstream f(yol, std::ios::binary);
    if (!f) return -1;
    if (json) {   // VETERAN: makine okur JSON (makine okur entegrasyon)
        f << "{\"olaylar\":[\n";
        for (size_t i = 0; i < kopya.size(); ++i) {
            auto& e = kopya[i];
            f << "  {\"id\":" << e.id << ",\"saat\":\"" << Json::escape(e.saat)
              << "\",\"tur\":\"" << Json::escape(e.tur) << "\",\"surec\":\"" << Json::escape(e.surec)
              << "\",\"hedef\":\"" << Json::escape(e.hedef) << "\",\"sinif\":\"" << Json::escape(e.sinif)
              << "\",\"hukum\":\"" << Json::escape(e.hukum) << "\",\"neden\":\"" << Json::escape(e.neden)
              << "\",\"aksiyon\":\"" << Json::escape(e.aksiyon) << "\"}"
              << (i + 1 < kopya.size() ? ",\n" : "\n");
        }
        f << "]}\n";
    } else if (csv) {
        f << "saat;tur;surec;hedef;sinif;hukum;neden;aksiyon\n";
        for (auto& e : kopya) {
            auto q = [](std::string s) {
                for (size_t p = s.find('"'); p != std::string::npos; p = s.find('"', p + 2))
                    s.insert(p, "\"");
                return s;
            };
            f << q(e.saat) << ";" << q(e.tur) << ";" << q(e.surec) << ";" << q(e.hedef)
              << ";" << q(e.sinif) << ";" << q(e.hukum) << ";" << q(e.neden)
              << ";" << q(e.aksiyon) << "\n";
        }
    } else {
        f << "saat\ttur\tsurec\thedef\tsinif\thukum\tneden\taksiyon\n";
        for (auto& e : kopya)
            f << e.saat << "\t" << e.tur << "\t" << e.surec << "\t" << e.hedef
              << "\t" << e.sinif << "\t" << e.hukum << "\t" << e.neden
              << "\t" << e.aksiyon << "\n";
    }
    return (int)kopya.size();
}

void kapat() {   // süreç kapanırken thread'i temizle
    g_calisiyor = false;
    if (g_th.joinable()) g_th.join();
}

}  // namespace canli
}  // namespace iz
