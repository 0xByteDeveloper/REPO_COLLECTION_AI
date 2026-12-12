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
std::atomic<long> g_sayac{0}, g_kan{0}, g_engel{0}, g_bilgi{0}, g_guncelleme{0};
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
    if (util::contains(e.tur, "GÜNCELLEME")) ++g_guncelleme;
    if (!e.aksiyon.empty()) ++g_engel;
    std::lock_guard<std::mutex> lk(g_mtx);
    g_buf.push_back(std::move(e));
    if (g_buf.size() > 3000) g_buf.pop_front();
}

// sınıf → hüküm (netmon::classify_remote çıktısından)
std::string hukum_of(const std::string& sinif) {
    if (util::contains(sinif, "TELEMETRİ") || util::contains(sinif, "ÜÇÜNCÜ PARTİ") ||
        util::contains(sinif, "MS-ARALIK"))
        return "KAN EMİCİ";
    if (sinif == "BİLİNMİYEN") return "ŞÜPHELİ";
    return "BİLGİ";   // NCSI / CRL / DoH / FCM / WU-DO → bilgi akışı
}

// x11: svchost'un içindeki servise göre hüküm + neden (AKILLI KORUMA mantığı)
// hayati servis taşıyan svchost ASLA kesilmez: DNS İstemcisi (Dnscache), DHCP,
// Ağ Konumu (NlaSvc)... kesilirse İNTERNET GİDER (senin gözlemin — araştırıldı:
// forum kanıtları + docs/ARASTIRMA_svchost_ms_baglantilari.md)
std::string svchost_hukum(const std::string& services, std::string& hukum,
                           std::string& neden) {
    std::string hayati = msip::hayati_servis(services);
    std::string s = util::lower(services);
    if (!hayati.empty()) {
        hukum = "BİLGİ";
        neden = "AKILLI KORUMA: bu svchost hayati servis taşıyor (" + hayati +
                ") — kesilirse internet gider (ad çözümleme/ağ kurulumu ölür); "
                "svchost'un TAMAMINI kapatmak YANLIŞ YÖNTEM, telemetri servisi "
                "tek tek kapatılır (DiagTrack...) + uçlar hosts bloğunda";
        return hayati;
    }
    // x13: WpnService — SÜREKLİ BAĞLI WNS bildirim kanalı (senin 'svchost sürekli
    // Microsoft'a bağlı' gözleminin asıl sahibi): *.notify.windows.com:443'ye
    // kalıcı bağlantı tutar. İnterneti taşıMAZ; kapatınca yalnız bildirimler
    // ölür (4·OPTIMIZER → 'WpnService'). Otomatik kesim listesine girmez.
    if (util::contains(s, "wpnservice") || util::contains(s, "wpnuserservice")) {
        hukum = "BİLGİ";
        neden = "SÜREKLİ BAĞLI KANAL: WNS bildirim servisi (*.notify.windows.com:443) "
                "— Windows'un kalıcı bağlantı tutan tek masum svchost'u. İnternet "
                "taşıyıcı DEĞİLDİR; kesmek istersen 4·OPTIMIZER 'WpnService' "
                "(bildirimler ölür, internet etkilenmez) — otomatik kesilmez";
        return "WpnService";
    }
    if (util::contains(s, "diagtrack") || util::contains(s, "dmwappush") ||
        util::contains(s, "wercs") || util::contains(s, "usosvc") ||
        util::contains(s, "wuauserv") || util::contains(s, "dosvc")) {
        hukum = "KAN EMİCİ";
        neden = "svchost içindeki telemetri/güncelleme servisi Microsoft'a bağlıyor "
                "(ad çözümle: izleyiciFinder atama) — kapatma: 2·KAPATAN (servis tek tek "
                "+ hosts 0.0.0.0 uç bloğu + servise özel güvenlik duvarı kuralı)";
        return "";
    }
    return "";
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
        // x13: NCSI — 'internet var mı' yoklaması (masum ama Microsoft'a gider):
        // tek paket bile gitmesin istiyorsan 4·OPTIMIZER 'NCSI pasif mod' —
        // EnableActiveProbing=0 → Windows durumu trafiğin akışından çıkarır (MS resmî)
        if (util::contains(sinif, "NCSI"))
            neden = "NCSI 'internet var mı' yoklaması (www.msftconnecttest.com) — "
                    "internet taşıyıcı DEĞİL, ölçer. Servis ASLA kapatılmaz: kapatınca "
                    "Windows 'internet yok' der ve UWP/Store uygulamaları reddeder "
                    "(senin 'kapatınca internet gitti' gizemi). Microsoft'a gitmesini "
                    "istemiyorsan: 4·OPTIMIZER 'NCSI pasif mod' — tek paket sıfırlanır";
        std::string aksiyon;
        bool svchost = util::contains(util::lower(c.process), "svchost");
        bool ms_aralik = util::contains(sinif, "MS-ARALIK");
        // x11: SVCHOST→MS bağlantısı — "svchost benden izinsiz MS'e bağlanıyor mu?"
        if (svchost && (ms_aralik || hukum == "KAN EMİCİ")) {
            std::string hayati = svchost_hukum(c.svchost_services, hukum, neden);
            (void)hayati;
            tur = "SVCHOST→MS";
        }
        // x11 AKILLI KORUMA: hayati servis taşıyan svchost ASLA kesilmez
        // x15 KRİTİK KALKAN: PID kesimi yalnız VETTED izinli süreç adına —
        // yanlış atıf/PID yeniden kullanımı kritik sürece isabet ederse mavi
        // ekran (0xEF) olur; vetted olmayan ad yalnız LOGLANIR.
        if (hukum == "KAN EMİCİ" && g_otomatik && c.pid > 4) {
            if (svchost && !msip::hayati_servis(c.svchost_services).empty()) {
                aksiyon = "AKILLI KORUMA: süreç KESİLMEDİ — içinde DNS/DHCP/ağ servisi "
                          "taşıyor (internet giderdi); yalnız uç/telemetri servisi bloğlanır";
            } else if (!kalkan::kapatilabilir(c.process)) {
                aksiyon = "KRİTİK KALKAN: " + c.process + " vetted izin listesinde değil — "
                          "PID kesimi YOK (0xEF koruması); olay loglandı, uçlar hosts/duvar "
                          "katmanında bloklanır";
            } else {
                std::string cmd = "taskkill /F /PID " + std::to_string(c.pid) + " >nul 2>&1";
                aksiyon = (std::system(cmd.c_str()) == 0)
                    ? "ENGELLENDİ: süreç kesildi (taskkill PID " + std::to_string(c.pid) + ")"
                    : "engelleme BAŞARISIZ — yönetici olarak çalıştır";
            }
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
            // x11 AKILLI KORUMA: svchost asla /IM ile kesilmez (DNS/DHCP ölür)
            if (util::contains(key, "svchost")) {
                aksiyon = "AKILLI KORUMA: svchost süreçleri TOPTAN kesilmez — "
                          "DNS İstemcisi (Dnscache)/DHCP/Ağ Konumu (NlaSvc) aynı süreçte "
                          "çalışır, kesilirse internet gider; telemetri servisi tek tek kapatılır";
            } else if (!kalkan::kapatilabilir(pr)) {
                // x15 KRİTİK KALKAN: 'setup/update/updater' gibi geniş eşleşmeler
                // kullanıcı uygulamalarını yakalayabilirdi — vetted olmayan ad
                // yalnız LOGLANIR, kesilmez.
                aksiyon = "KRİTİK KALKAN: " + pr + " vetted izin listesinde değil — "
                          "başlangıç kesimi YOK (0xEF koruması; yalnız log)";
            } else {
                std::string cmd = "taskkill /F /IM \"" + pr + "\" >nul 2>&1";
                aksiyon = (std::system(cmd.c_str()) == 0)
                    ? "ENGELLENDİ: süreç başlar başlamaz kesildi (taskkill /IM " + pr + ")"
                    : "engelleme BAŞARISIZ — yönetici olarak çalıştır";
            }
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
     "NCSI 'internet var mı' yoklaması — internet taşıyıcı DEĞİL, ölçer. Servis ASLA kapatılmaz: kapatınca Windows 'internet yok' der ve UWP/Store reddeder (senin 'kapatınca internet gitti' gizemi). Microsoft'a gitmesini sıfırlamak istersen: 4·OPTIMIZER → SIFIR GÜVEN → 'NCSI pasif mod' (EnableActiveProbing=0 — MS resmî pasif yoklama)", "BİLGİ"},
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
    // x11: MS-IP AKILLI sahneleri — kullanıcının svchost/Microsoft sorusundan
    {"SVCHOST→MS", "svchost.exe (DiagTrack)", "13.104.144.16:443",
     "MS-ARALIK — MS — uç ailesi (13.104 bloğu: settings/telemetri uçları) [resmî ServiceTags · gömülü anlık görüntü — `izleyiciFinder msip guncelle` ile tazele · IP'ler haftalık değişir]",
     "senin iznin dışında svchost→Microsoft bağlantısı: DiagTrack servisi telemetri uçlarına bağlıyor — Microsoft IP'leri HAFTALIK değiştiği için IP değil ALAN ADI (hosts 0.0.0.0) + servise özel kural kapatır", "KAN EMİCİ"},
    {"SVCHOST→MS", "svchost.exe (Dnscache, NlaSvc)", "23.103.64.12:443",
     "MS-ARALIK — MS — Exchange/Office 365 [resmî ServiceTags · gömülü anlık görüntü]",
     "bu svchost DNS İstemcisi + Ağ Konumu taşıyor — internetin yaşam damarı; MS uçlarına giden bağlantı servis içindeki başka bir kanaldan, YALNIZ uç bloğu kapatılır", "BİLGİ"},
    {"SVCHOST→MS", "svchost.exe (WpnService — WNS)", "notify.windows.com:443",
     "MS — WNS anlık bildirim (FQDN sabit, IP aralıkları Microsoft tarafından yayınlanmaz)",
     "SÜREKLİ BAĞLI KANAL: WNS bildirim servisi Windows'un kalıcı bağlantı tutan tek masum svchost'u (*.notify.windows.com:443) — senin 'svchost sürekli Microsoft'a bağlı' gözleminin asıl sahibi. İnternet ASLA etkilenmez; kesmek istersen 4·OPTIMIZER → SIFIR GÜVEN → 'WpnService' (bildirimler ölür) — otomatik kesilmez", "BİLGİ"},
    {"GÜNCELLEME", "svchost.exe (wuauserv)", "40.90.8.52:443",
     "MS-ARALIK — MS — Windows Update teslim ağı (Delivery Optimization) [resmî ServiceTags]",
     "Windows Update senin iznin dışında güncelleme çekiyor — wuauserv/UsoSvc/WaaSMedicSvc üçlüsü + DoSvc kapatılır, hosts bloğu update uçlarını 0.0.0.0 yapar", "KAN EMİCİ"},
};

void tur_demo() {
    static size_t i = 0;
    const size_t N = sizeof(SAHNELER) / sizeof(SAHNELER[0]);
    // her tıkta 2 sahne; her 5. tıkta +1 BİLGİ olayı
    for (int k = 0; k < 2 && g_calisiyor; ++k) {
        const Sahne& s = SAHNELER[i % N];
        ++i;
        std::string aksiyon;
        if (g_otomatik && std::string(s.hukum) == "KAN EMİCİ") {
            aksiyon = util::contains(std::string(s.surec), "svchost")
                ? "AKILLI KORUMA (demo): svchost KESİLMEDİ — telemetri servisi tek tek "
                  "kapatılır + uç hosts bloğunda (0.0.0.0); hayati svchost asla kesilmez"
                : "ENGELLENDİ (demo): süreç kesildi + uç hosts bloğunda (0.0.0.0)";
        }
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
long guncelleme_sayisi() { return g_guncelleme; }   // x11: izinsiz güncelleme denemesi

// ---------------------------------------------------------------------------
// x11 GÜNCELLEME RADARI — "şu an kim güncelliyor?"
// Windows Update / tarayıcı / uygulama / otomatik zamanlayıcı / süreç — canlı
// anlık görüntüden tarar; Linux'ta demo satırları döner (UI için)
// ---------------------------------------------------------------------------
namespace {
void radar_satir(std::vector<GuncellemeDurum>& out, const std::string& kategori,
                 const std::string& oge, const std::string& durum,
                 const std::string& hukum, const std::string& neden) {
    GuncellemeDurum g;
    g.kategori = kategori; g.oge = oge; g.durum = durum;
    g.hukum = hukum; g.neden = neden;
    out.push_back(std::move(g));
}

const char* servis_kapali_yazi(long start) {
    if (start == 4) return "KAPATILMIŞ (GOD kilidi)";
    if (start == 2) return "otomatik başlatmaya açık — çağrılabilir durumda";
    if (start == 3) return "istek üzerine başlatılabilir — çağrılabilir durumda";
    return "durum bilinmiyor";
}
}  // namespace

std::vector<GuncellemeDurum> guncelleme_durumu() {
    std::vector<GuncellemeDurum> out;
#ifdef _WIN32
    auto snap = make_live_snapshot();
    if (snap) {
        // a) servislere göre — Windows Update üçlüsü + BITS/DO + tarayıcı güncelleyicileri
        struct RadarSvc { const char* kategori, *ad, *aciklama; };
        static const RadarSvc SVCLAR[] = {
            {"Windows Update", "wuauserv",    "Windows Update ana servisi"},
            {"Windows Update", "UsoSvc",      "Update Session Orchestrator — güncelleme oturumu"},
            {"Windows Update", "WaaSMedicSvc", "WU 'kendini onarma' servisi (geri açma vektörü)"},
            {"Windows Update", "DoSvc",       "Delivery Optimization — eşler arası güncelleme dağıtımı"},
            {"Windows Update", "BITS",        "Arka Plan Aktarım (güncelleme indirmelerinde kullanılır)"},
            {"Tarayıcı",       "edgeupdate",   "Edge güncelleyici servisi"},
            {"Tarayıcı",       "edgeupdatem", "Edge güncelleyici (eski kanal)"},
            {"Tarayıcı",       "BraveUpdateService", "Brave güncelleyici servisi"},
            {"Tarayıcı",       "gupdate",     "Google güncelleyici servisi (Chrome)"},
            {"Tarayıcı",       "gupdatem",    "Google güncelleyici (eski kanal)"},
            {"Uygulama",       "MozillaMaintenance", "Firefox bakım/güncelleme servisi"},
            {"Uygulama",       "NVDisplay.ContainerLocalSystem", "NVIDIA sürücü/konteyner servisi (NvTelemetry)"},
        };
        for (auto& rs : SVCLAR) {
            const ServiceSnapshot* bul = nullptr;
            for (auto& s : snap->services())
                if (util::iequals(s.name, rs.ad)) { bul = &s; break; }
            if (!bul) continue;   // kurulu değil → rapor dışı (temiz)
            if (bul->running)
                radar_satir(out, rs.kategori, std::string(rs.ad) + " — " + rs.aciklama,
                            "ÇALIŞIYOR", "KAN EMİCİ",
                            "senin iznin dışında güncelleme kanalı AÇIK — kapatma: 2·KAPATAN");
            else
                radar_satir(out, rs.kategori, std::string(rs.ad) + " — " + rs.aciklama,
                            servis_kapali_yazi(bul->start),
                            bul->start == 4 ? "TEMİZ" : "ŞÜPHELİ",
                            bul->start == 4 ? "izleyiciFinder kilidi yerinde"
                                             : "duruyor ama geri açılabilir — kapat+perm önerilir");
        }
        // b) otomatik zamanlayıcı — güncelleme görevleri
        for (auto& t : snap->tasks()) {
            std::string p = util::lower(t.path);
            if (!util::contains(p, "update") && !util::contains(p, "upgrade") &&
                !util::contains(p, "appraiser") && !util::contains(p, "consolidator"))
                continue;
            std::string durum = t.enabled ?
                (t.last_run.empty() || t.last_run.find("-") == 0 ?
                    "etkin — henüz çalışmamış" : "etkin — son çalışma: " + t.last_run) :
                "devre dışı";
            radar_satir(out, "Zamanlayıcı", t.path, durum,
                        t.enabled ? "KAN EMİCİ" : "TEMİZ",
                        t.enabled ? "otomatik zamanlayıcı güncelleme denetimi yapıyor"
                                  : "izleyiciFinder kapatmış");
        }
        // c) çalışan güncelleme/telemetri SÜREÇLERİ
        for (auto& pr : snap->processes()) {
            if (!kan_emici_surec_mi(pr)) continue;
            radar_satir(out, "Süreç", pr, "ÇALIŞIYOR", "KAN EMİCİ",
                        "güncelleme/telemetri süreci şimdi çalışıyor — otomatik engelle keser");
        }
        return out;
    }
#endif
    // Demo satırları (Linux geliştirme + UI denemesi)
    radar_satir(out, "Windows Update", "wuauserv — Windows Update ana servisi",
                "ÇALIŞIYOR", "KAN EMİCİ",
                "[DEMO] senin iznin dışında güncelleme kanalı açık — kapatma: 2·KAPATAN");
    radar_satir(out, "Windows Update", "UsoSvc — Update Session Orchestrator",
                "ÇALIŞIYOR", "KAN EMİCİ", "[DEMO] güncelleme oturumu sürüyor");
    radar_satir(out, "Windows Update", "WaaSMedicSvc — WU kendini onarma",
                "KAPATILMIŞ (GOD kilidi)", "TEMİZ", "[DEMO] izleyiciFinder kilidi yerinde");
    radar_satir(out, "Windows Update", "DoSvc — Delivery Optimization",
                "otomatik başlatmaya açık — çağrılabilir durumda", "ŞÜPHELİ",
                "[DEMO] duruyor ama geri açılabilir — kapat+perm önerilir");
    radar_satir(out, "Tarayıcı", "BraveUpdateService — Brave güncelleyici",
                "ÇALIŞIYOR", "KAN EMİCİ", "[DEMO] tarayıcı kendini sormadan güncelliyor");
    radar_satir(out, "Tarayıcı", "edgeupdate — Edge güncelleyici",
                "KAPATILMIŞ (GOD kilidi)", "TEMİZ", "[DEMO] izleyiciFinder kapatmış");
    radar_satir(out, "Zamanlayıcı",
                "\\Microsoft\\Edge\\Update\\MicrosoftEdgeUpdateTaskMachineUA",
                "etkin — son çalışma: bugün 04:12", "KAN EMİCİ",
                "[DEMO] tarayıcı güncelleme görevi periyodik tetikleniyor");
    radar_satir(out, "Zamanlayıcı",
                "\\Microsoft\\Windows\\WindowsUpdate\\Automatic App Update",
                "devre dışı", "TEMİZ", "[DEMO] izleyiciFinder kapatmış");
    radar_satir(out, "Süreç", "MoUsoCoreWorker.exe", "ÇALIŞIYOR", "KAN EMİCİ",
                "[DEMO] WU tarama işçisi şimdi çalışıyor — otomatik engelle keser");
    return out;
}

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
