// kalkan.hpp — KRİTİK KALKAN (x15 · v1.5.1) — 0xEF CRITICAL_PROCESS_DIED koruması
//
// KÖK NEDEN (Clone of Admib VM kazası, 2026-12-11):
//   iz_deep.py'nin 306k-repo madenciliği db.processes listesine svchost.exe,
//   dwm.exe, sihost.exe, MsMpEng.exe, TrustedInstaller.exe... gibi sistem
//   süreçlerini sokmuştu. find.cpp süreç modülü bu adları "ÇALIŞIYOR ve ağa
//   bağlı" görünce KAN EMİCİ sayıp `taskkill /f /im` üretiyor, kapatan
//   --uygula da komutu çalıştırıyordu. VM'de svchost.exe HER ZAMAN ağa bağlı
//   olduğundan plan `taskkill /f /im "svchost.exe"` içerdi → tüm servis
//   taşıyıcıları bir anda öldü → 0xEF CRITICAL_PROCESS_DIED (mavi ekran,
//   Arg2=0: süreç çökmedi, sonlandırıldı). Sürüm notlarındaki "svchost
//   bilinçli dışarıda" sözü yalnız 5·PERFORMANS'ın kendi 25'lik ölçüm
//   listesinde geçerliydi; kapatma zinciri kirlenmiş DB'yi kullanıyordu.
//
// ÇÖZÜM — POZİTİF GÜVENLİK MODELİ (4 katman):
//   Katman 1  db_kalkan.py/iz_deep.py: kritik süreçler DB'ye giremez
//   Katman 2  find.cpp: yalnız vetted İZİNLİ süreçlere taskkill üretilir,
//             kritik/sistem süreçleri "DOKUNMA" bulgusuna döner
//   Katman 3  closer.cpp: plana yine de yasak ad sızarsa düşürülür
//   Katman 4  closer::apply: komut çalıştırılmadan önce /IM hedefi denetlenir
//   (+ canli.cpp: otomatik engellemede PID/IM kesimi yalnız vetted ada)
//
// NOT: bu başlık iz.hpp'ün SON satırından include edilir — util:: yardımcıları
// ve Verdict/find/closer bildirimleri o noktada hazır olur (tek yönlü bağlılık).

namespace iz {
namespace kalkan {

// ---------------------------------------------------------------------------
// Ad normalizasyonu: kırp + tırnak soyma + küçük harf + ".exe"/".dll" soyma
// ---------------------------------------------------------------------------
inline std::string norm(std::string s) {
    s = util::trim(s);
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
        s = s.substr(1, s.size() - 2);
    size_t par = s.find(" (");
    if (par != std::string::npos) s.resize(par);   // "svchost.exe (diagtrack)" → "svchost.exe"
    for (auto& c : s) c = static_cast<char>(::tolower(static_cast<unsigned char>(c)));
    if (util::ends_with(s, ".exe")) s.resize(s.size() - 4);
    else if (util::ends_with(s, ".dll")) s.resize(s.size() - 4);
    return s;
}

// ---------------------------------------------------------------------------
// YASAK — kesilmesi 0xEF / kabuk ölümü / güvenlik zaafı doğuran süreçler.
// Bu tablo AYNI ZAMANDA tools/iz_deep.py KRITIK_PROCESS_YASAK ve
// tools/db_kalkan.py yasak kümesiyle eş tutulmalıdır.
// ---------------------------------------------------------------------------
struct Yasak { const char* ad; const char* kat; const char* neden; };
inline const Yasak YASAKLAR[] = {
    // 0xEF kritik seti — Windows'un yaşamsal süreçleri (bugcheck 0xEF bu seti korur)
    {"smss",               "KRİTİK", "oturum yöneticisi — ölürse 0xEF"},
    {"csrss",              "KRİTİK", "istemci/kenar çalışma zamanı — ölürse 0xEF"},
    {"wininit",            "KRİTİK", "oturum açılış kökü — ölürse 0xEF"},
    {"winlogon",           "KRİTİK", "oturum açma anahtarı — ölürse 0xEF"},
    {"services",           "KRİTİK", "servis denetleyicisi — ölürse 0xEF"},
    {"lsass",              "KRİTİK", "yerel güvenlik otoritesi — ölürse 0xEF"},
    {"system",             "KRİTİK", "PID 4 — çekirdek süreci"},
    {"registry",           "KRİTİK", "yapılandırma yöneticisi — ölürse 0xEF"},
    {"memory compression", "KRİTİK", "RAM sıkıştırma deposu — ölürse 0xEF"},
    {"memcompression",     "KRİTİK", "RAM sıkıştırma deposu — ölürse 0xEF"},
    {"idle",               "KRİTİK", "PID 0"},
    {"secure system",      "KRİTİK", "VBS ana makinesi"},
    // servis taşıyıcısı — VM kazasının faili: TOPTAN kesmek mavi ekran verir
    {"svchost",            "TAŞIYICI", "tüm sistem servislerini taşır — toptan kesmek 0xEF (VM kazası)"},
    // kabuk/oturum katmanı — kesilirse masaüstü/oturum ölür
    {"dwm",                "KABUK", "masaüstü pencereleri"},
    {"dwminit",            "KABUK", "masaüstü başlatıcısı (dll)"},
    {"sihost",             "KABUK", "Shell Infrastructure Host"},
    {"taskhostw",          "KABUK", "görev ana bilgisayarı"},
    {"taskhost",           "KABUK", "görev ana bilgisayarı"},
    {"explorer",           "KABUK", "kabuk — hedef değil"},
    {"userinit",           "KABUK", "oturum açma başlatıcısı"},
    {"conhost",            "KABUK", "konsol konağı"},
    {"fontdrvhost",        "KABUK", "yazı tipi sürücüsü konağı"},
    {"dllhost",            "KABUK", "COM yardımcısı"},
    {"runtimebroker",      "KABUK", "UWP yetki aracısı"},
    {"shellhost",          "KABUK", "kabuk ana bilgisayarı"},
    {"startmenuexperiencehost", "KABUK", "başlat menüsü deneyimi"},
    {"searchhost",         "KABUK", "arama kabuğu"},
    {"searchapp",          "KABUK", "arama uygulaması"},
    {"searchui",           "KABUK", "arama arayüzü"},
    {"textinputhost",      "KABUK", "metin girişi konağı"},
    {"ctfmon",             "KABUK", "metin hizmeti çerçevesi"},
    {"applicationframehost", "KABUK", "UWP uygulama çerçevesi"},
    {"systemsettings",     "KABUK", "sistem ayarları"},
    // sistem hizmetleri
    {"audiodg",            "SİSTEM", "ses grafiği"},
    {"wudfhost",           "SİSTEM", "kullanıcı modu sürücü konağı"},
    {"spoolsv",            "SİSTEM", "yazdırma biriktirici"},
    {"wermgr",             "SİSTEM", "hata raporu yöneticisi"},
    {"sppsvc",             "SİSTEM", "yazılım koruma"},
    {"searchindexer",      "SİSTEM", "arama dizinleyici (saf yerel — yanlış suçlama)"},
    {"gamingservices",     "SİSTEM", "mağaza oyun hizmetleri"},
    {"gamingservicesnet",  "SİSTEM", "mağaza oyun hizmetleri (net)"},
    // güvenlik/bakım — savunmayı düşürmek/bozmak yok
    {"msmpeng",            "GÜVENLİK", "Defender gerçek zamanlı motoru"},
    {"nissrv",             "GÜVENLİK", "Defender ağ denetimi"},
    {"securityhealthservice", "GÜVENLİK", "güvenlik sağlığı hizmeti"},
    {"securityhealthsystray", "GÜVENLİK", "güvenlik sağlığı tepsisi"},
    {"trustedinstaller",   "GÜVENLİK", "Modül Yükleyici — sistem bakımı"},
    {"tiworker",           "GÜVENLİK", "Modül Yükleyici işçisi — bakım yarıda kalır"},
    {"wusa",               "GÜVENLİK", "güncelleme tek başına yükleyici"},
    // VM entegrasyonu (test ortamı dostu)
    {"vmtoolsd",           "VM", "VMware Tools — VM entegrasyonu"},
    {"vm3dservice",        "VM", "VMware 3D hizmeti"},
    {"vmwaretray",         "VM", "VMware tepsi"},
    {"vmwareuser",         "VM", "VMware kullanıcı süreci"},
};
inline const int YASAK_SAYI = static_cast<int>(sizeof(YASAKLAR) / sizeof(YASAKLAR[0]));

// ---------------------------------------------------------------------------
// İZİNLİ — vetted telemetri/güncelleme/gözlemci süreçleri.
// YALNIZ bu tablodaki isimlere taskkill üretilir (pozitif güvenlik).
// Çakışmada YASAK kazanır (örn. TiWorker: 5·PERFORMANS ölçebilir, kapatamaz).
// Kaynak: 5·PERFORMANS küratör listesi (perf.cpp KAN_SUREC_LISTESI) +
// 3·CANLI İZLEME izinsiz-güncelleme ailesinin güvenli alt kümesi.
// ---------------------------------------------------------------------------
inline const char* IZINLILER[] = {
    // MS telemetri gövdesi
    "compattelrunner", "wsqmcons", "msoia", "vsceip", "wuauclt",
    "mousocoreworker",
    // MS bulut/arka plan izleyicileri
    "onedrive", "widgets",
    // NVIDIA
    "nvtelemetrycontainer", "nvbackend", "nvcontainer", "nvsmiter",
    // tarayıcı güncelleme kanalları + çökme raporcusu
    "googleupdate", "googleupdater", "googlecrashhandler", "googlecrashhandler64",
    "microsoftedgeupdate", "edgeupdate", "braveupdate", "opera_autoupdate",
    // Java / Adobe güncelleme kanalları
    "jusched", "adobearm",
    // Intel DSA (resmî dokümanı elle silmeyi öneriyor)
    "esrv",
    // çevre birimi "oyun arkadaşı" arka plan ajanları
    "lghub_agent", "logioptionsplus_agent", "razersynapse",
    "steelseriesgg", "steelseriesggclient",
    // WU istemci/serbest çalışanları (tek başına yeniden doğar)
    "usoclient", "waasmedic",
    // CEIP gözlemcileri
    "devicecensus", "celpprov", "percossession",
    // Office iz/kazı yardımcıları
    "officeclicktorun", "integrator",
    // OneDrive bağımsız güncelleyici
    "onedrivestandaloneupdater",
};
inline const int IZIN_SAYI = static_cast<int>(sizeof(IZINLILER) / sizeof(IZINLILER[0]));

// ---------------------------------------------------------------------------
// Sorgular
// ---------------------------------------------------------------------------
inline bool yasakli(const std::string& ad) {
    const std::string n = norm(ad);
    for (int i = 0; i < YASAK_SAYI; ++i)
        if (n == YASAKLAR[i].ad) return true;
    return false;
}

inline bool izinli(const std::string& ad) {
    const std::string n = norm(ad);
    for (int i = 0; i < IZIN_SAYI; ++i)
        if (n == IZINLILER[i]) return true;
    return false;
}

// kapatılabilir = İZİNLİ ve YASAK değil (çakışmada yasak kazanır)
inline bool kapatilabilir(const std::string& ad) {
    return !ad.empty() && izinli(ad) && !yasakli(ad);
}

// rapor yardımcıları — bulgu açıklamaları için
inline std::string kategori(const std::string& ad) {
    const std::string n = norm(ad);
    for (int i = 0; i < YASAK_SAYI; ++i)
        if (n == YASAKLAR[i].ad) return YASAKLAR[i].kat;
    return izinli(ad) ? "VETTED" : "DOKUNMA";
}

inline std::string neden(const std::string& ad) {
    const std::string n = norm(ad);
    for (int i = 0; i < YASAK_SAYI; ++i)
        if (n == YASAKLAR[i].ad) return YASAKLAR[i].neden;
    return "vetted izinli listede değil (yanlış suçlama yok)";
}

// ---------------------------------------------------------------------------
// apply katmanı için son savunma: taskkill komutunun /IM hedefini çıkar ve
// vetted mi diye bak. /IM'siz komutlar (PID kesimi) plan düzeyinde serbest
// değildir — planlar yalnız adla, vetted hedefe keser.
// ---------------------------------------------------------------------------
inline bool taskkill_hedefi_serbest_mi(const std::string& cmd, std::string& hedef_adi) {
    hedef_adi.clear();
    std::string k = util::lower(cmd);
    size_t im = k.find("/im");
    if (im == std::string::npos) return false;          // /PID vb. — plan düzeyinde yok
    std::string rest = cmd.substr(im + 3);
    size_t b = rest.find_first_not_of(" \t:");
    if (b == std::string::npos) return false;
    if (rest[b] == '"') {
        size_t e = rest.find('"', b + 1);
        hedef_adi = rest.substr(b + 1, e == std::string::npos ? std::string::npos : e - b - 1);
    } else {
        size_t e = rest.find_first_of(" \t>&", b + 1);
        hedef_adi = rest.substr(b, e == std::string::npos ? std::string::npos : e - b);
    }
    if (hedef_adi.empty()) return false;
    return kapatilabilir(hedef_adi);
}

// öz-denetim — kalkan_test.cpp (`izleyiciFinder kalkan`)
int kalkan_test();

}  // namespace kalkan
}  // namespace iz
