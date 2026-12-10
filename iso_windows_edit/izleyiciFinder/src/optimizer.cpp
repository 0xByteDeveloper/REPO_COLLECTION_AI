// optimizer.cpp — 4. MOD: GENİŞ OPTİMIZER (winutil Optimizer tarzı geniş menü)
//   Tek ekranda ONLARCA seçenek: kategori çipleri + arama + yoğun kart ızgarası.
//   Her ince ayar (tweak): uygula komutu + GERİ AL komutu + önerilen bayrağı +
//   risk düzeyi + kaynak (211.351 repo evreninden: winutil/Optimizer/winhance/...).
//   Sürücü & Donanım kategorisi: NVIDIA/Intel/Logitech/Razer/SteelSeries/Corsair
//   telemetri + güncelleme servisleri (x12 — kullanıcı donanım sorusu).
// Durum tespiti: registry_scan sorguları (servis Start=4? reg iyi değer? görev devre
//   dışı?) — canlı Windows'ta gerçek, demo modda vanilla/temiz modeli.
#include "iz.hpp"

namespace iz {
namespace optimizer {

// ---------------------------------------------------------------------------
// Tweak modeli — winutil Optimizer satırının C++ karşılığı
// ---------------------------------------------------------------------------
struct Tweak {
    const char* id;
    const char* kategori;    // Telemetri · Güncelleme · Gizlilik · Güvenlik ·
                             // Performans · Sürücü & Donanım · Tarayıcılar ·
                             // Windows 11 · Uygulama
    const char* ad;          // seçenek adı (menüde görünür)
    const char* aciklama;    // ne yapar / neden
    const char* komut;       // uygula (cmd /c — && ile çoklu)
    const char* geri_al;     // "" → geri al yok
    bool onerilen;           // winutil "recommended" karşılığı
    const char* risk;        // "" | orta | yüksek — neyi bozabilir
    const char* kaynak;      // izleyici-db · winutil · Optimizer · winhance · ...
    // ---- durum tespiti (birincil) ----
    const char* reg_hive;    // "HKLM"/"HKCU" ("" → reg tespiti yok)
    const char* reg_yol;
    const char* reg_deger;
    long iyi_deger;          // reg tespiti: data == iyi_deger → UYGULANMIŞ
    const char* gorev;       // görev yolu ("" yok) — devre dışı → UYGULANMIŞ
};

// ---------------------------------------------------------------------------
// Tweak bankası — 72 seçenek · 9 kategori (winutil Optimizer ruhunda)
// Komutlar: sc config / reg add / schtasks / powercfg — closer::apply ile
// std::system üzerinden Windows'ta gerçek çalışır, Linux'ta kuru çalıştırma.
// ---------------------------------------------------------------------------
static const Tweak TWEAKS[] = {
// ============================ TELEMETRİ ============================
{"tel_diagtrack","Telemetri","DiagTrack servisini tamamen kapat",
 "Bağlı Kullanıcı Deneyimleri ve Telemetri (Connected User Experiences) — Windows'un ana telemetri pompası. Kapatınca vortex.data.microsoft.com'a veri gitmez.",
 "sc stop DiagTrack >nul 2>&1 && sc config DiagTrack start= disabled",
 "sc config DiagTrack start= demand", true,"","izleyici-db · 482 repo",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\DiagTrack","Start",4,""},
{"tel_dmwap","Telemetri","dmwappushservice'i kapat (WAP itmesi)",
 "WAP Push Message Routing — cihaz yönetimi (MDM) ve sessiz kurulum kanalı; telemetri değil ama uzaktan komut kapısıdır.",
 "sc stop dmwappushservice >nul 2>&1 && sc config dmwappushservice start= disabled",
 "sc config dmwappushservice start= demand", true,"","izleyici-db · 300+ repo",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\dmwappushservice","Start",4,""},
{"tel_sebeke","Telemetri","AllowTelemetry = 0 (Security seviyesi)",
 "Grup ilkesiyle telemetriyi en düşük seviyeye sabitler: 0 = yalnız güvenlik verisi (Enterprise'da tam sıfır), 1 = Temel, 3 = Tam. DiagTrack'ten bağımsız ikinci kilit.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection\" /v AllowTelemetry /t REG_DWORD /d 0 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection\" /v AllowTelemetry /f", true,"","izleyici-db · 482 repo",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection","AllowTelemetry",0,""},
{"tel_compatappraiser","Telemetri","Program Uyumluluk Değerlendiricisi görevlerini kapat",
 "Microsoft Compatibility Appraiser: her hafta diskinizi tarar, kurulu program envanterini Microsoft'a yükler (Wireshark'ta en çok görülen 'gizli sabah trafiği' kaynağı). 8 zamanlanmış görev.",
 "schtasks /change /tn \"\\Microsoft\\Windows\\Application Experience\\Microsoft Compatibility Appraiser\" /disable >nul 2>&1 && schtasks /change /tn \"\\Microsoft\\Windows\\Application Experience\\ProgramDataUpdater\" /disable >nul 2>&1 && schtasks /change /tn \"\\Microsoft\\Windows\\Application Experience\\StartupAppTask\" /disable >nul 2>&1",
 "schtasks /change /tn \"\\Microsoft\\Windows\\Application Experience\\Microsoft Compatibility Appraiser\" /enable", true,"","izleyici-db · winutil",
 "","","",0,"\\Microsoft\\Windows\\Application Experience\\Microsoft Compatibility Appraiser"},
{"tel_ceip","Telemetri","Müşteri Deneyimi İyileştirme Programı'nı kapat (CEIP)",
 "Consolidator/UsbCeip/OsBackup... görevleri: kullanım alışkanlıklarını toplar. Windows 10/11'de CEIP 'kapatıldı' denir ama görevler durmaz — elle devre dışı bırakılır.",
 "schtasks /change /tn \"\\Microsoft\\Windows\\Customer Experience Improvement Program\\Consolidator\" /disable >nul 2>&1 && schtasks /change /tn \"\\Microsoft\\Windows\\Customer Experience Improvement Program\\UsbCeip\" /disable >nul 2>&1 && schtasks /change /tn \"\\Microsoft\\Windows\\Customer Experience Improvement Program\\BthSQM\" /disable >nul 2>&1",
 "schtasks /change /tn \"\\Microsoft\\Windows\\Customer Experience Improvement Program\\Consolidator\" /enable", true,"","izleyici-db · tron/winutil",
 "","","",0,"\\Microsoft\\Windows\\Customer Experience Improvement Program\\Consolidator"},
{"tel_wer","Telemetri","Windows Hata Raporlama (WER) gönderimini kapat",
 "WerSvc + wercplsupport: çöken programların mini-dökümünü Microsoft'a yollar (içinde açık dosya adları/bellek parçaları olabilir).",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\Windows\\Windows Error Reporting\" /v Disabled /t REG_DWORD /d 1 /f",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\Windows\\Windows Error Reporting\" /v Disabled /t REG_DWORD /d 0 /f", true,"","izleyici-db · winhance",
 "HKLM","SOFTWARE\\Microsoft\\Windows\\Windows Error Reporting","Disabled",1,""},
{"tel_sqm","Telemetri","SQM topluca yükleme görevini kapat (wsqmcons)",
 "\\Microsoft\\Windows\\SQM dört görevi: CEIP verilerini toplu yükler — güvenlik duvarında 'wsqmcons.exe' gidişi budur.",
 "schtasks /change /tn \"\\Microsoft\\Windows\\SQM\\ consolidated\" /disable >nul 2>&1 & schtasks /change /tn \"\\Microsoft\\Windows\\SQM\\consolidated-usb\" /disable >nul 2>&1",
 "", true,"","izleyici-db · güvenlik duvarı katmanı",
 "","","",0,"\\Microsoft\\Windows\\SQM\\Consolidator"},
{"tel_imeact","Telemetri","Etkinlik geçmişini (Timeline/Zaman Çizelgesi) kapat",
 "PublishUserActivities + UploadUserActivity: hangi uygulamayı, hangi belgeyle, ne kadar açtığını kaydeder ve buluta yükler (Adli depo 'ActivitiesCache.db').",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\System\" /v PublishUserActivities /t REG_DWORD /d 0 /f && reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\System\" /v UploadUserActivity /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\System\" /v PublishUserActivities /t REG_DWORD /d 1 /f", true,"","izleyici-db · winhance",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Windows\\System","PublishUserActivities",0,""},
{"tel_silentupload","Telemetri","'Sessiz' tanılama otomatik yüklemesini kapat",
 "Silme/geri yükleme anında bile tanılama paketi yükler (DoNotSilentlyUploadLogs=0'dan 1'e).",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\Diagnostics\\Performance\" /v DisableDiagnosticTracing /t REG_DWORD /d 1 /f",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\Diagnostics\\Performance\" /v DisableDiagnosticTracing /t REG_DWORD /d 0 /f", true,"","Optimizer (repo)",
 "","","",0,""},
{"tel_wpnroot","Telemetri","Windows Insider kaydını ve deneyim işaretlerini sıfırla",
 "Insider kanalında değilseniz bile deneyim/telemetri bayrakları taşınabilir; telemetri seviyesini yükseltir.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection\" /v DoNotShowFeedbackNotifications /t REG_DWORD /d 1 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection\" /v DoNotShowFeedbackNotifications /f", true,"","winutil",
 "","","",0,""},
{"tel_remoteass","Telemetri","Uzak Yardım (Remote Assistance) davetini kapat",
 "Gelen uzaktan yardım davetleri — hem saldırı yüzeyi hem 'uzaktan izleme' kapısıdır.",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\Remote Assistance\" /v fAllowToGetHelp /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\Remote Assistance\" /v fAllowToGetHelp /t REG_DWORD /d 1 /f", true,"orta","winutil",
 "HKLM","SYSTEM\\CurrentControlSet\\Control\\Remote Assistance","fAllowToGetHelp",0,""},
{"tel_smartcreenopt","Telemetri","Tanılama ve kullanım verilerini (Gizlilik ayarı) kilitler",
 "HKCU Responses\\InstanceId kimlikleri + TailoredExperiences: 'önerilen deneyim' = hedefli reklam kimliği zinciri.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Privacy\" /v TailoredExperiencesWithDiagnosticDataEnabled /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Privacy\" /v TailoredExperiencesWithDiagnosticDataEnabled /t REG_DWORD /d 1 /f", true,"","izleyici-db · GDID katmanı",
 "HKCU","SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Privacy","TailoredExperiencesWithDiagnosticDataEnabled",0,""},

// ============================ GÜNCELLEME ============================
{"gun_waasmedic","Güncelleme","WaaSMedicSvc'yi kapat (geri açma tamircisi)",
 "Windows Update'in 'doktoru': kapatılan WU servislerini geri açar, hosts satırlarını düzeltmeye çalışır. Kalıcı kilit için önce bu kesilir.",
 "sc stop WaaSMedicSvc >nul 2>&1 && sc config WaaSMedicSvc start= disabled",
 "sc config WaaSMedicSvc start= demand", true,"","izleyici-db · x3.3 vektör",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\WaaSMedicSvc","Start",4,""},
{"gun_uso","Güncelleme","UsoSvc'yi kapat (Update Session Orchestrator)",
 "Güncelleme oturumlarını yönetir; wuauserv kapalıyken UsoSvc onu kendisi başlatabilir — WU zincirinin ikinci halkası.",
 "sc stop UsoSvc >nul 2>&1 && sc config UsoSvc start= disabled",
 "sc config UsoSvc start= demand", true,"orta","izleyici-db · 900+ repo",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\UsoSvc","Start",4,""},
{"gun_wuauserv","Güncelleme","Windows Update servisini DURDUR (wuauserv)",
 "Güncelleme motorunun kendisi. RİSK: güvenlik güncellemeleri de almazsınız — kan emici değil güvenlik kararıdır; genelde UsoSvc+Medic kapatmak yeter.",
 "sc stop wuauserv >nul 2>&1 && sc config wuauserv start= disabled",
 "sc config wuauserv start= demand", false,"yüksek","winutil · kullanıcı kararı",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\wuauserv","Start",4,""},
{"gun_dodownload","Güncelleme","Delivery Optimization P2P paylaşımını kapat",
 "Güncelleme parçalarını İNTERNETTEKİ yabancılara (grup ilkesiyle: LAN-only=1, kapalı=0) torrent gibi paylaştırır — hem trafik hem IP sızıntısı.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DeliveryOptimization\" /v DODownloadMode /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DeliveryOptimization\" /v DODownloadMode /t REG_DWORD /d 3 /f", true,"","izleyici-db · 1200+ repo",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Windows\\DeliveryOptimization","DODownloadMode",0,""},
{"gun_autoreboot","Güncelleme","Oturum açıkken otomatik yeniden başlatmayı yasakla",
 "NoAutoRebootWithLoggedOnUsers=1: 'Güncelleme için 13:00'da yeniden başlatılacak' kabusu biter.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU\" /v NoAutoRebootWithLoggedOnUsers /t REG_DWORD /d 1 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU\" /v NoAutoRebootWithLoggedOnUsers /f", true,"","winhance",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU","NoAutoRebootWithLoggedOnUsers",1,""},
{"gun_reserved","Güncelleme","Ayrılmış depolamayı (7 GB) bırak",
 "Windows'un 'güncelleme garantisi' için diskte tuttuğu 7 GB. Kapatınca güncellemeler yine iner, alanı geri gelir.",
 "DISM /Online /Set-ReservedStorageState /State:Disabled", "DISM /Online /Set-ReservedStorageState /State:Enabled", false,"orta","winutil",
 "","","",0,""},
{"gun_medictasks","Güncelleme","WU yeniden başlatan zamanlanmış görevleri kapat",
 "\\Microsoft\\Windows\\WindowsUpdate\\ Scheduled Start + sihhealthbeat: wuauserv'i siz kapatmış olsanız bile kaldırıp yeniden kurar.",
 "schtasks /change /tn \"\\Microsoft\\Windows\\WindowsUpdate\\Scheduled Start\" /disable >nul 2>&1 && schtasks /change /tn \"\\Microsoft\\Windows\\WindowsUpdate\\sihhealthboot\" /disable >nul 2>&1",
 "schtasks /change /tn \"\\Microsoft\\Windows\\WindowsUpdate\\Scheduled Start\" /enable", true,"","izleyici-db · watchdog kanıtı",
 "","","",0,"\\Microsoft\\Windows\\WindowsUpdate\\Scheduled Start"},
{"gun_shutdownflag","Güncelleme","Güç tuşunda 'Güncelle ve kapat' dayatmasını kapat",
 "Kapat/Kilitle düğmesini güncelleme tuzağına çeviren UX zorlaması.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU\" /v NoAUAsDefaultShutdownOption /t REG_DWORD /d 1 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU\" /v NoAUAsDefaultShutdownOption /f", true,"","winhance",
 "","","",0,""},

// ============================ GİZLİLİK ============================
{"giz_gdid","Gizlilik","Reklam Kimliğini (GDID/ADID) kapat",
 "Allowtelemetry'den bağımsız: uygulamalara satılan benzersiz reklam takip kimliği. Kapalıyken her yeni kimlik isteği boş döner.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo\" /v Enabled /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo\" /v Enabled /t REG_DWORD /d 1 /f", true,"","izleyici-db · GDID katmanı",
 "HKCU","SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AdvertisingInfo","Enabled",0,""},
{"giz_konum","Gizlilik","Uygulamalara konum erişimini tamamen reddet",
 "LetAppsAccessLocation=2 (política 'force deny'): uygulamalar ve sistem bileşenleri konum göremez; hatta yerel saat dilimi sızıntısı da durur.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\AppPrivacy\" /v LetAppsAccessLocation /t REG_DWORD /d 2 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\AppPrivacy\" /v LetAppsAccessLocation /f", true,"","izleyici-db · winhance",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Windows\\AppPrivacy","LetAppsAccessLocation",2,""},
{"giz_ink","Gizlilik","El yazısı ve daktilo metni toplamayı kapat",
 "RestrictImplicitInkCollection/RestrictImplicitTextCollection: IME 'kişiselleştirme' adı altında yazdıklarınızı toplar (tuş vuruşu telemetrisi).",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\InputPersonalization\" /v RestrictImplicitInkCollection /t REG_DWORD /d 1 /f && reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\InputPersonalization\" /v RestrictImplicitTextCollection /t REG_DWORD /d 1 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\InputPersonalization\" /v RestrictImplicitInkCollection /t REG_DWORD /d 0 /f", true,"","winutil",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\InputPersonalization","RestrictImplicitInkCollection",1,""},
{"giz_bingsearch","Gizlilik","Başlat menüsü aramasında web/Bing sonuçlarını kapat",
 "DisableSearchBoxSuggestions=1: yazdığınız her şeyin Bing'e gönderilip 'arama önerisi' olarak dönmesi biter (Wireshark'ta bing.com sızıntısı).",
 "reg add \"HKCU\\SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer\" /v DisableSearchBoxSuggestions /t REG_DWORD /d 1 /f",
 "reg add \"HKCU\\SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer\" /v DisableSearchBoxSuggestions /t REG_DWORD /d 0 /f", true,"","izleyici-db · hosts kanıtı",
 "HKCU","SOFTWARE\\Policies\\Microsoft\\Windows\\Explorer","DisableSearchBoxSuggestions",1,""},
{"giz_clipsync","Gizlilik","Pano geçmişinin cihazlar arası senkronunu kapat",
 "CrossDevice: kopyaladığınız metin/qr kodu Microsoft hesabınız üzerinden diğer cihazlara gider (clipboard bulut kanalı).",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\System\" /v AllowCrossDeviceClipboard /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\System\" /v AllowCrossDeviceClipboard /t REG_DWORD /d 1 /f", true,"orta","winhance",
 "","","",0,""},
{"giz_cortana","Gizlilik","Cortana'yı tamamen kapat",
 "AllowCortana=0: arama asistanı buluta 'hey cortana' dinleme ve konuşma metni yollamaz. Web araması zaten giz_bingsearch'te kapandı.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search\" /v AllowCortana /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search\" /v AllowCortana /t REG_DWORD /d 1 /f", true,"","izleyici-db · 300+ repo",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search","AllowCortana",0,""},
{"giz_wifisense","Gizlilik","Wi-Fi Sense (bağlantı paylaşımı) kalıntılarını kapat",
 "WiFiProfileSharing/OpenHotspot kardeşleri: kayıtlı Wi-Fi parolalarını 'arkadaşlarınıza' paylaşma kanalı (Win10 kalıntısı, Win11'de politika hâlâ okunur).",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\WcmSvc\\wifinetworkmanager\\config\" /v AutoConnectAllowedOEM /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\WcmSvc\\wifinetworkmanager\\config\" /v AutoConnectAllowedOEM /t REG_DWORD /d 1 /f", false,"","winutil (kalıntı)",
 "","","",0,""},
{"giz_speechprivacy","Gizlilik","Uygulamalara konuşma tanımayı reddet",
 "LetAppsAccessSpeech=2: mikrofon konuşma verisi yalnız sizin onayladığınız uygulamalarda, buluta değil.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\AppPrivacy\" /v LetAppsAccessSpeech /t REG_DWORD /d 2 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\AppPrivacy\" /v LetAppsAccessSpeech /f", false,"orta","winhance",
 "","","",0,""},
{"giz_hosts","Gizlilik","HOSTS bloğu: 1.1M+ telemetri ucunu 0.0.0.0'a yaz",
 "Bilgi bankasındaki tüm uçlar (ms_telemetry + hosts_derived + üçüncü parti) DNS düzeyinde çöker: IP'ler haftalık değişse de alan adı sabittir — svchost'un MS trafiği burada boğulur (canlı modda 2·KAPATAN'daki hosts kutusuyla aynı motor).",
 "izleyiciFinder kapat --uygula (hosts bloğu)", "izleyiciFinder hosts temizle (manuel)", true,"","izleyici-db · uç katmanı",
 "","","",0,""},
{"giz_contentdelivery","Gizlilik","Mağaza 'önerilen' içerik/otomatik indirmeyi kapat",
 "ContentDeliveryManager: Başlat menüsüne reklam uygulaması (Candy Crush...), kilit ekranına reklam, taskbar sokak propaganda pencereleri.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager\" /v SilentInstalledAppsEnabled /t REG_DWORD /d 0 /f && reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager\" /v SubscribedContent-338388Enabled /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager\" /v SilentInstalledAppsEnabled /t REG_DWORD /d 1 /f", true,"","izleyici-db · appx katmanı",
 "HKCU","SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager","SilentInstalledAppsEnabled",0,""},
{"giz_feedbacknotif","Gizlilik","'Windows'u sevdim mi?' bildirimlerini kapat",
 "Siuf rules: periyodik istek bildirimleri; bildirim merkezini telemetri anketine çevirir.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Siuf\\Rules\" /v NumberOfSIUFInPeriod /t REG_DWORD /d 0 /f",
 "reg delete \"HKCU\\SOFTWARE\\Microsoft\\Siuf\\Rules\" /v NumberOfSIUFInPeriod /f", true,"","winutil",
 "","","",0,""},
{"giz_biometricsvc","Gizlilik","Biyometri telemetri paketlemesini kapat",
 "WbioSrvc kalır ama parmak izi/ yüz olay paketlerinin 'kalite istatistiği' yüklemesi durur (Enterprise symptom FD).",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Biometrics\" /v Enabled /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Biometrics\" /v Enabled /t REG_DWORD /d 1 /f", false,"yüksek","winutil (parmak izi oturumu bozulur)",
 "","","",0,""},
{"giz_appdiagnostic","Gizlilik","Uygulamalara tanılama erişimini reddet",
 "LetAppsGetDiagnosticInfo=2: uygulamalar sizin adınıza sistem tanılama verisi çekemez.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\AppPrivacy\" /v LetAppsGetDiagnosticInfo /t REG_DWORD /d 2 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\AppPrivacy\" /v LetAppsGetDiagnosticInfo /f", true,"","winhance",
 "","","",0,""},
{"giz_accountnotifications","Gizlilik","Hesap ayarları reklam/bildirim önerilerini kapat",
 "SystemPaneSuggestionsAdviceEnabled=0: ayarlar sayfasındaki 'Microsoft hesabı öner'.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\SystemSettings\\AccountNotifications\" /v EnableAccountNotifications /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\SystemSettings\\AccountNotifications\" /v EnableAccountNotifications /t REG_DWORD /d 1 /f", true,"","winhance",
 "","","",0,""},
{"giz_malwareneat","Gizlilik","Tanılama verisi görüntüleyicisi arka izini kapat",
 "DiagnosticLogView yüklemeleri: SettingSync telemetri görüntüleyici arka plan etkinliği.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection\" /v DisableOneSettingsDownloads /t REG_DWORD /d 1 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection\" /v DisableOneSettingsDownloads /t REG_DWORD /d 0 /f", true,"","izleyici-db (OneSettings kanalı)",
 "","","",0,""},

// ============================ GÜVENLİK ============================
{"guv_llmnr","Güvenlik","LLMNR çok noktaya yayın ad çözümlemesini kapat",
 "DNS başarısız olduğunda herkese 'kim bu isim?' diye bağırır — ortadaki adam (Responder) saldırısının bir numaralı kapısı.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows NT\\DNSClient\" /v EnableMulticast /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows NT\\DNSClient\" /v EnableMulticast /t REG_DWORD /d 1 /f", true,"","izleyici-db · ağ katmanı",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Windows NT\\DNSClient","EnableMulticast",0,""},
{"guv_wpad","Güvenlik","WPAD otomatik proxy keşfini kapat",
 "Ağdaki 'wpad' adını arar; sahte bir WPAD sunucusu tüm trafiğinizi kendi proxy'sine çekebilir.",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\WinHttp\" /v DisableWPAD /t REG_DWORD /d 1 /f",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Internet Settings\\WinHttp\" /v DisableWPAD /t REG_DWORD /d 0 /f", true,"","izleyici-db · dns katmanı",
 "","","",0,""},
{"guv_appinit","Güvenlik","AppInit_DLLs enjeksiyon kanalını boşalt",
 "Her GUI süreçine DLL yükleterek kod enjekte etmenin klasik yolu — kötü amaçlı yazılımlar da aynısını kullanır.",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Windows\" /v AppInit_DLLs /t REG_SZ /d \"\" /f",
 "", true,"","izleyici-db · lsp katmanı",
 "HKLM","SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Windows","AppInit_DLLs",0,""},
{"guv_smbv1","Güvenlik","SMBv1 protokolünü kapat",
 "WannaCry/EternalBlue'nun kapısı. Yerel ağda yalnız SMB2/3 kalır.",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Services\\mrxsmb10\" /v Start /t REG_DWORD /d 4 /f",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Services\\mrxsmb10\" /v Start /t REG_DWORD /d 1 /f", true,"","tron/winutil",
 "","","",0,""},
{"guv_spynet","Güvenlik","Defender örnek gönderimini (MAPS/Spynet) kapat",
 "Şüpheli dosyalarınızı Microsoft'a yükler. RİSK: bulut koruma hızlanması azalır — kararı siz verin.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Spynet\" /v SpynetReporting /t REG_DWORD /d 0 /f && reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Spynet\" /v SubmitSamplesConsent /t REG_DWORD /d 2 /f",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Spynet\" /v SpynetReporting /t REG_DWORD /d 2 /f", false,"orta","izleyici-db · 400+ repo",
 "","","",0,""},
{"guv_diagtrack_persistence","Güvenlik","Telemetri servisi ACL kilidi (geri açılamaz)",
 "DiagTrack kayıt anahtarına SYSTEM/Everyone yazma yasağı: Microsoft kurulumları 'net start DiagTrack' dese de geri açamaz. closer --perm motorunun aynısı.",
 "powershell -NoProfile -Command \"$k='HKLM:\\SYSTEM\\CurrentControlSet\\Services\\DiagTrack'; $a=Get-Acl $k; $a.SetAccessRuleProtection($true,$true); $r=New-Object System.Security.AccessControl.RegistrySecurity; foreach($s in $a.Access){ if($s.IdentityReference -match 'SYSTEM|TrustedInstaller'){ $r.AddAccessRule($s) } }; Set-Acl $k $r\"",
 "", true,"orta","izleyici-db · perm kilidi (x3.3)",
 "","","",0,""},
{"guv_svchosttask","Güvenlik","svchost-split: telemetri servislerini yalıt",
 "SvcHostSplitThresholdInSvcRegistry=0x400: svchost süreçleri ayrılır → Wireshark'ta hangi SERVİSİN bağlandığı net görünür (tüm svchost'u kesme hatasını önler).",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\" /v SvcHostSplitThresholdInSvcRegistry /t REG_DWORD /d 1024 /f",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\" /v SvcHostSplitThresholdInSvcRegistry /t REG_DWORD /d 3670016 /f", false,"","winutil",
 "","","",0,""},
{"guv_defender_scan_only","Güvenlik","Defender'ı yalnız tarama moduna al (gerçek zamanlı kapalı)",
 "MsMpEng CPU koruması vs gizlilik: RT koruması kapalı kalır, elle tarama çalışır. RİSKLİ — yalnız izole/analiz makinede.",
 "powershell -NoProfile -Command \"Set-MpPreference -DisableRealtimeMonitoring $true\"",
 "powershell -NoProfile -Command \"Set-MpPreference -DisableRealtimeMonitoring $false\"", false,"yüksek","kullanıcı kararı (izolasyon)",
 "","","",0,""},

// ============================ PERFORMANS ============================
{"perf_transparency","Performans","Şeffaflık/acrylic efektlerini kapat",
 "EnableTransparency=0: Taskbar/Start bulanık cam — GPU'da sabit maliyet (DWM %4-8 CPU).",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize\" /v EnableTransparency /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize\" /v EnableTransparency /t REG_DWORD /d 1 /f", false,"","winutil",
 "HKCU","SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize","EnableTransparency",0,""},
{"perf_gamedvr","Performans","Game Bar ve Game DVR kaydını kapat",
 "Xbox sürekli arka plan kaydı yüzünden oyunlarda %5-10 FPS kaybı + oyun adı/ekran görüntüsü telemetrisi gönderir.",
 "reg add \"HKCU\\System\\GameConfigStore\" /v GameDVR_Enabled /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\System\\GameConfigStore\" /v GameDVR_Enabled /t REG_DWORD /d 1 /f", true,"","izleyici-db · xbox katmanı",
 "HKCU","System\\GameConfigStore","GameDVR_Enabled",0,""},
{"perf_sysmain","Performans","SysMain'i (Superfetch) kapat",
 "SSD'de faydasız, HDD'de tartışmalı: öngörülü yükleme diski sürekli meşgul eder.",
 "sc stop SysMain >nul 2>&1 && sc config SysMain start= disabled",
 "sc config SysMain start= auto", false,"","winutil",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\SysMain","Start",4,""},
{"perf_searchindex","Performans","Windows Search dizinlemeyi durdur (WSearch)",
 "Her dosya değişiminde indeks günceller — CPU+disk. Sonuç: arama dosya adıyla çalışmaz, Everything gibi araç kullanılır. RİSK orta.",
 "sc stop WSearch >nul 2>&1 && sc config WSearch start= disabled",
 "sc config WSearch start= delayed-auto", false,"orta","winutil",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\WSearch","Start",4,""},
{"perf_storagesense","Performans","Storage Sense otomatik temizliğini kapat",
 "Silinmemiş dosyaları(Dépoto) kendisi boşaltır — bazen istenmeyen dosyalar gider; disk de meşgul olur.",
 "schtasks /change /tn \"\\Microsoft\\Windows\\StorageSense\\StorageSense\" /disable",
 "schtasks /change /tn \"\\Microsoft\\Windows\\StorageSense\\StorageSense\" /enable", false,"","winutil",
 "","","",0,"\\Microsoft\\Windows\\StorageSense\\StorageSense"},
{"perf_visualfx","Performans","Görsel efektleri performansa ayarla",
 "Menu animation/shadows kapanır — sistem 'hissedilir' hızlanır (ölçülemeyen ama görsel gecikme azalır).",
 "reg add \"HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VisualEffects\" /v VisualFXSetting /t REG_DWORD /d 2 /f",
 "reg add \"HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VisualEffects\" /v VisualFXSetting /t REG_DWORD /d 0 /f", false,"","Optimizer",
 "","","",0,""},
{"perf_powerplan","Performans","Güç planı: Yüksek performans",
 "powercfg: CPU minimum hız %100'e kilitlenir — masaüstünde fark edilir; dizüstünde pil tüketir.",
 "powercfg /setactive 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c",
 "powercfg /setactive 381b4222-f694-41f0-9685-ff5bb260df2e", false,"orta (piller)","winutil",
 "","","",0,""},
{"perf_bwlimit","Performans","Arka plan indirme bant genişliğini sınırla",
 "BITS/DO güncelleme ve telemetri yüklemeleri artık boş bant genişliğini 'fırsatçı' kullanmaz; 10 Mbit sınıra düşer.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\BITS\" /v MaxTransferRateOnOffNet /t REG_DWORD /d 1000 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\BITS\" /v MaxTransferRateOnOffNet /f", false,"","Optimizer (repo)",
 "","","",0,""},

// ============================ SÜRÜCÜ & DONANIM ============================
{"sur_nvtelemetry","Sürücü & Donanım","NVIDIA Telemetry Container'ı kapat",
 "NvTelemetryContainer.exe/NvTelemetryNetworkService: sürücü paketinden kurulur; hangi oyunu kaç dakika oynadığınızı, GPU sıcaklık eğrilerinizi NVIDIA'ya (telemetry.gfe.nvidia.com/GFE) yollar. Ekran kartı TELEMetrininin ana kanalı — kan emicidir.",
 "sc stop NvTelemetryContainer >nul 2>&1 && sc config NvTelemetryContainer start= disabled",
 "sc config NvTelemetryContainer start= demand", true,"","izleyici-db · nvidia ailesi (12 repo)",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\NvTelemetryContainer","Start",4,""},
{"sur_nvtelemetrynetwork","Sürücü & Donanım","NvTelemetryNetworkService'i kapat",
 "Aynı paketin ağ bacağı: günde birkaç kez telemetry.gfe.nvidia.com'a bağlanır — Wireshark'ta görünür.",
 "sc stop NvTelemetryNetworkService >nul 2>&1 && sc config NvTelemetryNetworkService start= disabled",
 "sc config NvTelemetryNetworkService start= demand", true,"","izleyici-db · nvidia ailesi",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\NvTelemetryNetworkService","Start",4,""},
{"sur_nvgfe_tasks","Sürücü & Donanım","NVIDIA zamanlanmış telemetri görevlerini kapat",
 "NvTmMon_* / NvTmRep_* / NvTmRep_CrashReport_*: saat başı 'rapor toplama' görevleri — ekran kartı sürücüsü arkasında bu yüzden 7/24 ağ trafiği yapar.",
 "schtasks /change /tn \"\\NVIDIA Corporation\\NvTmMon task\" /disable >nul 2>&1 && schtasks /change /tn \"\\NVIDIA Corporation\\NvTmRep_CrashReport2\" /disable >nul 2>&1 && schtasks /change /tn \"\\NVIDIA Corporation\\NvTmRep_OnIdle\" /disable >nul 2>&1",
 "schtasks /change /tn \"\\NVIDIA Corporation\\NvTmMon task\" /enable", true,"","izleyici-db · nvidia görevleri",
 "","","",0,"\\NVIDIA Corporation\\NvTmMon task"},
{"sur_nvgeforce_off","Sürücü & Donanım","GeForce Experience otomatik sürücü indirmesini kapat",
 "GFE otomatik driver araması + login zorlaması. Driver versiyon 'phoning home' anahtarı: nvidia güncelleme uçları hosts bloğunda.",
 "reg add \"HKLM\\SOFTWARE\\NVIDIA Corporation\\Global\\FTS\" /v EnableRID44231 /t REG_DWORD /d 0 /f >nul 2>&1 & reg add \"HKLM\\SOFTWARE\\NVIDIA Corporation\\Global\\NvBackend\" /v EnableOTA /t REG_DWORD /d 0 /f",
 "", false,"orta","guru3d/NVCleanstall kaynak",
 "","","",0,""},
{"sur_intelcip","Sürücü & Donanım","Intel Computing Improvement Program'ı kaldır (CIP)",
 "Intel CIP (ESRV_SVC_QUEENCREEK, esrv.exe): 'Intel deneyimini iyileştirmek için' kullanım ölçümleri toplar — Intel GPU sürücüsü yüklenirken sessizce kurulur. Sızıntı: sur_queencreek dizini + günlükteki kullanıcı aktivitesi.",
 "sc stop ESRV_SVC_QUEENCREEK >nul 2>&1 && sc config ESRV_SVC_QUEENCREEK start= disabled && sc stop USER_ESRV_SVC_QUEENCREEK >nul 2>&1 && sc config USER_ESRV_SVC_QUEENCREEK start= disabled",
 "sc config ESRV_SVC_QUEENCREEK start= demand", true,"","izleyici-db · intel ailesi",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\ESRV_SVC_QUEENCREEK","Start",4,""},
{"sur_inteldsa","Sürücü & Donanım","Intel Driver & Support Assistant'ı kapat (DSA)",
 "DSAService/DSAUpdateService: sürücü tarayıcı gibi görünür, arkada 'Intel Telemetry Brief' uçlarına sistem envanteri yollar.",
 "sc stop DSAService >nul 2>&1 && sc config DSAService start= disabled && sc stop DSAUpdateService >nul 2>&1 && sc config DSAUpdateService start= disabled",
 "sc config DSAService start= demand", true,"orta (sürücü güncellemesi manuel kalır)","izleyici-db · intel ailesi",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\DSAService","Start",4,""},
{"sur_intelaudio","Sürücü & Donanım","IntelAudioService telemetri profilini kapat",
 "Intel GPU ses sürücüsünün yan servisi; 'Intel Smart Sound' istatistik yüklemeleri yapar (kaynağında da onay: IntelAudioService 2-repo kanıtı).",
 "sc stop IntelAudioService >nul 2>&1 && sc config IntelAudioService start= disabled",
 "sc config IntelAudioService start= demand", true,"","izleyici-db · intel ailesi",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\IntelAudioService","Start",4,""},
{"sur_intel_gputelemetry","Sürücü & Donanım","Intel Arc Control telemetri katmanını kapat",
 "Arc Control (eski Graphics Command Center) performans telemetrisi: overlay/fps ölçüm verisi Intel'e yollar; sürücünün 'phone home' bacasıdır.",
 "reg add \"HKLM\\SOFTWARE\\Intel\\IGFX\" /v TelemetryEnabled /t REG_DWORD /d 0 /f >nul 2>&1 & reg add \"HKCU\\SOFTWARE\\Intel\\Display\\igfxcui\\telemetry\" /v Enabled /t REG_DWORD /d 0 /f",
 "", true,"","Intel topluluk tespiti (Arc Control açık kapalı)",
 "","","",0,""},
{"sur_logitech","Sürücü & Donanım","Logitech LGHUB güncelleme/telemetri servisini kapat",
 "Klavye/fare sürücü YAZILIMI (Options+/G Hub) yalnız makro/RGB değil: LGHUBUpdaterService arka planda Logitech telemetri uçlarına bağlanır (aynı zamanda 125 GB log şişirme hatasıyla ünlü).",
 "sc stop LGHUBUpdaterService >nul 2>&1 && sc config LGHUBUpdaterService start= disabled",
 "sc config LGHUBUpdaterService start= demand", false,"orta (yazılım güncellenmez)","izleyici-db · logitech ailesi (6 repo)",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\LGHUBUpdaterService","Start",4,""},
{"sur_razer","Sürücü & Donanım","Razer Synapse bulut/güncelleme servislerini kapat",
 "RazerSynapse/RazerCentralService + GameScannerService görevi: Razer bulut senkronu (tuş yapılandırmalarınız bile Razer sunucusunda).",
 "sc stop RazerSynapseSvc >nul 2>&1 && sc config RazerSynapseSvc start= disabled && sc stop RazerCentralService >nul 2>&1 && sc config RazerCentralService start= disabled",
 "sc config RazerSynapseSvc start= demand", false,"orta (bulut senkron bozulur)","izleyici-db · razer ailesi (9 repo)",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\RazerCentralService","Start",4,""},
{"sur_steelseries","Sürücü & Donanım","SteelSeries GG servislerini kapat",
 "SteelSeriesGGClient/UpdateService: yazılım 'engine' verilerini (oyun tarama, mikrofon ölçümleri) toplar; oynanan oyun tespit listesi SteelSeries'e gider.",
 "sc stop SteelSeriesGGClient >nul 2>&1 && sc config SteelSeriesGGClient start= disabled && sc stop SteelSeriesUpdateService >nul 2>&1 && sc config SteelSeriesUpdateService start= disabled",
 "sc config SteelSeriesGGClient start= demand", false,"orta","izleyici-db · steelseries ailesi (4 repo)",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\SteelSeriesGGClient","Start",4,""},
{"sur_icue","Sürücü & Donanım","Corsair iCUE güncelleme/telemetri kanalını kapat",
 "iCUE: ckb-next alternatifi yok; 'stats' bildirimi cihaz kullanım verilerini Corsair'e yollar. Servis adı makinada farklı olabilir (izleyiciFinder tarayıcı bulgusundan işaretlenir).",
 "sc stop CorsairService >nul 2>&1 && sc config CorsairService start= disabled",
 "sc config CorsairService start= demand", false,"orta","izleyici-db · topluluk (2 repo)",
 "","","",0,""},
{"sur_amd","Sürücü & Donanım","AMD Radeon yazılım telemetri görevlerini kapat",
 "AMD Updater + RadeonSoftware telemetri görevleri (aynı aile: AMDSAFD topluluk kanıtı).",
 "schtasks /change /tn \"\\AMDInstallLauncher\\AMDDriverUpdateCheck\" /disable >nul 2>&1 && schtasks /change /tn \"\\AMDLinkUpdate\" /disable >nul 2>&1",
 "schtasks /change /tn \"\\AMDInstallLauncher\\AMDDriverUpdateCheck\" /enable", false,"orta","izleyici-db · amd ailesi",
 "","","",0,"\\AMDInstallLauncher\\AMDDriverUpdateCheck"},
{"sur_usbforensic","Sürücü & Donanım","USB cihaz adli izlerini azalt (USBSTOR kaydı)",
 "TAKTIĞINIZ FLASH BELLEK: sürücüsü telemetri yollamaz (USB sınıf sürücüsü usbstor.sys ağa çıkmaz) ama WINDOWS her takmayı seri numarasıyla kaydeder (USBSTOR/MountedDevices/setupapi.dev.log — adli takip hazinesi). Bunlar sistem İÇİ kayıttır, telemetri DEĞİLDİR; temizlemek yeniden takınca geri yazılır. Araç taramada bunları 'adli iz' olarak listeler, silmez.",
 "", "", false,"","araştırma: docs/ARASTIRMA_surucu_klavye_flashbellek.md",
 "","","",0,""},

// ============================ TARAYICILAR ============================
{"tar_edgeupdate","Tarayıcılar","Edge güncelleme görev/servislerini kapat",
 "MicrosoftEdgeUpdateTaskMachineCore/UA: Edge'i arka planda yeniden kurar, 'msedge.exe --type=crashpad' telemetri paketleri yollar. Kullanmıyorsanız Edge'i tamamen kaldırmak en temizi.",
 "schtasks /change /tn \"\\MicrosoftEdgeUpdateTaskMachineCore\" /disable >nul 2>&1 && schtasks /change /tn \"\\MicrosoftEdgeUpdateTaskMachineUA\" /disable >nul 2>&1 && sc stop edgeupdate >nul 2>&1 && sc config edgeupdate start= disabled",
 "schtasks /change /tn \"\\MicrosoftEdgeUpdateTaskMachineCore\" /enable", true,"","izleyici-db · edge ailesi",
 "","","",0,"\\MicrosoftEdgeUpdateTaskMachineCore"},
{"tar_edgetelemetry","Tarayıcılar","Edge deneyim/tanılama verilerini kapat",
 "Grup ilkesi: MetricsReportingEnabled=0 + PersonalizationReportingEnabled=0 → Edge 'Enterprise Site Discovery' kanalı kapanır.",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Edge\" /v MetricsReportingEnabled /t REG_DWORD /d 0 /f && reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Edge\" /v PersonalizationReportingEnabled /t REG_DWORD /d 0 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Edge\" /v MetricsReportingEnabled /f", true,"","izleyici-db · edge ailesi",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Edge","MetricsReportingEnabled",0,""},
{"tar_brave","Tarayıcılar","Brave güncelleme görevini kapat",
 "BraveUpdate (Yukarıdaki paket için Omaha ailesi): haftalık omahastats requests — kullanmadığınız sürüm için veri analizi kanallarını açık tutar.",
 "schtasks /change /tn \"\\BraveUpdateTaskMachineCore\" /disable >nul 2>&1 && schtasks /change /tn \"\\BraveUpdateTaskMachineUA\" /disable >nul 2>&1",
 "schtasks /change /tn \"\\BraveUpdateTaskMachineCore\" /enable", false,"orta (Brave elle güncellenir)","izleyici-db · brave ailesi",
 "","","",0,"\\BraveUpdateTaskMachineCore"},
{"tar_chrome","Tarayıcılar","GoogleUpdate görev/servislerini kapat",
 "GoogleUpdateTaskMachineCore/UA: Chrome kapalıyken bile iki Google Update süreci çalışır (background mode + Safe Browsing anketleri).",
 "schtasks /change /tn \"\\GoogleUpdateTaskMachineCore\" /disable >nul 2>&1 && schtasks /change /tn \"\\GoogleUpdateTaskMachineUA\" /disable >nul 2>&1 && sc stop gupdate >nul 2>&1 && sc config gupdate start= disabled",
 "schtasks /change /tn \"\\GoogleUpdateTaskMachineCore\" /enable", false,"orta (Chrome elle güncellenir)","izleyici-db · google ailesi",
 "","","",0,"\\GoogleUpdateTaskMachineCore"},
{"tar_jusched","Tarayıcılar","Java otomatik güncelleme (jusched) sök",
 "Java 8 güncelleme kontrolcüsü: başlangıçta çalışıp java.com'a 'deployment' istatistiği yollar (anonim olsa da sızıntı kanalıdır).",
 "schtasks /change /tn \"\\Adobe Java Update\" /disable >nul 2>&1 & reg delete \"HKLM\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run\" /v \"SunJavaUpdateSched\" /f >nul 2>&1",
 "", true,"","izleyici-db · üçüncü parti ailesi",
 "","","",0,""},
{"tar_flashauto","Tarayıcılar","Autoplay/otomatik tarayıcı bildirim kanalını kapat",
 "Web'li web push (notification endpoint): Microsoft Push Notification Service uçları (browser bildirim spamlarına kapı).",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\PushNotifications\" /v ToastEnabled /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\PushNotifications\" /v ToastEnabled /t REG_DWORD /d 1 /f", false,"","winutil",
 "","","",0,""},

// ============================ WINDOWS 11 ============================
{"w11_widgets","Windows 11","Widgets panelini kapat (haberler + hava durumu)",
 "TaskbarDa=0: hava durumu kartı haber widget'ları MSN uçlarından çeker — sürekli içerik toplama + reklam.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\" /v TaskbarDa /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\" /v TaskbarDa /t REG_DWORD /d 1 /f", true,"","winutil/Winhance",
 "","","",0,""},
{"w11_copilot","Windows 11","Copilot'u kapat (görev çubuğu + politik)",
 "TurnOffWindowsCopilot=1 + ShowCopilotButton=0: WebLLM kanalı kapanır; yazdığınız her şey bir bulut modeline gitmez.",
 "reg add \"HKCU\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsCopilot\" /v TurnOffWindowsCopilot /t REG_DWORD /d 1 /f && reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\" /v ShowCopilotButton /t REG_DWORD /d 0 /f",
 "reg delete \"HKCU\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsCopilot\" /v TurnOffWindowsCopilot /f", true,"","winutil · Copilot ailesi",
 "HKCU","SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsCopilot","TurnOffWindowsCopilot",1,""},
{"w11_chat","Windows 11","Teams/Chat simgesini kaldır",
 "TaskbarMn=0: görev çubuğundaki sohbet simgesi; arkadaki 'Microsoft Teams consumer' oturum hizmeti kesilir.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\" /v TaskbarMn /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\" /v TaskbarMn /t REG_DWORD /d 1 /f", true,"","winutil",
 "","","",0,""},
{"w11_bingappx","Windows 11","MSN hava/gazete/spor mağaza paketlerini sök",
 "BingWeather/BingNews/BingSports/Money...: başlangıçta haber çekip canlı kutu (Live Tile) verir; kullanılmasa da uç noktalara bağlanır.",
 "powershell -NoProfile -Command \"Get-AppxPackage Microsoft.BingWeather,Microsoft.BingNews,Microsoft.BingSports,Microsoft.Money* | Remove-AppxPackage\"",
 "", true,"","izleyici-db · appx katmanı (4801 paket)",
 "","","",0,""},
{"w11_onedrive","Windows 11","OneDrive'ı sök (başlangıç + süreç)",
 "OneDrive.exe başlangıçta çalışır, OneDrive.settingsdata/yapılandırma uçlarına sürekli bağlanır; dosya adlarınız bile meta veri olarak gider.",
 "taskkill /f /im OneDrive.exe >nul 2>&1 & %SystemRoot%\\System32\\OneDriveSetup.exe /uninstall",
 "%SystemRoot%\\System32\\OneDriveSetup.exe /install", false,"orta (dosya senkronu durur)","winutil · 342 bulgu",
 "","","",0,""},
{"w11_irissuggestion","Windows 11","'Önerilen' içerik önerilerini kapat",
 "Start_IrisRecommendations=0: başlat menüsündeki MSN öneri kutuları — arkasında düzenli haber çağrıları.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\" /v Start_IrisRecommendations /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced\" /v Start_IrisRecommendations /t REG_DWORD /d 1 /f", true,"","winutil/Winhance",
 "","","",0,""},
{"w11_recall","Windows 11","Recall (anlık görüntü hafızası) kanalını kapat",
 "DisableAIDataAnalysis=1: Windows 11 Recall her uygulamada ekran/metin anlık görüntüsü alıp arama veritabanına yazar (Copilot+ PC'lerde).",
 "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI\" /v DisableAIDataAnalysis /t REG_DWORD /d 1 /f",
 "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI\" /v DisableAIDataAnalysis /f", true,"","WindowsAI politika kanıtı (2024+)",
 "HKLM","SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI","DisableAIDataAnalysis",1,""},
{"w11_lockscreenads","Windows 11","Kilit ekranı reklam/spot ışığını kapat",
 "RotatingLockScreenOverlayEnabled=0 + SubscribedContent-310093Enabled=0: 'Windows Spot' = periyodik reklam görüntüsü indirme kanalı.",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager\" /v RotatingLockScreenOverlayEnabled /t REG_DWORD /d 0 /f",
 "reg add \"HKCU\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager\" /v RotatingLockScreenOverlayEnabled /t REG_DWORD /d 1 /f", true,"","izleyici-db · appx",
 "","","",0,""},

// ============================ UYGULAMA ============================
{"app_officetel","Uygulama","Office telemetri ajanlarını kapat (VSCEIP/msoia)",
 "Office Telemetry Agent: hangi belge adını, hangi eki, kaç dakika açık tuttuğunuzu kurumsal 'telemetri' olarak toplar; VSCEIP.exe + msoia.exe kan emicileridir (512 repo kanıtı).",
 "schtasks /change /tn \"\\Microsoft\\Office\\Office ClickToRun Service Monitor\" /disable >nul 2>&1 & reg add \"HKCU\\SOFTWARE\\Policies\\Microsoft\\office\\16.0\\osm\" /v EnableMonitoring /t REG_DWORD /d 0 /f >nul 2>&1 & reg add \"HKCU\\SOFTWARE\\Policies\\Microsoft\\office\\16.0\\common\\clienttelemetry\" /v SendTelemetry /t REG_DWORD /d 3 /f",
 "reg add \"HKCU\\SOFTWARE\\Policies\\Microsoft\\office\\16.0\\osm\" /v EnableMonitoring /t REG_DWORD /d 1 /f", true,"","izleyici-db · office ailesi (512 repo)",
 "","","",0,""},
{"app_xboxsave","Uygulama","Xbox bulut kayıt/görevlerini kapat",
 "XblGameSaveTask + Xbox ölçüm kanalları: oyun oynamadığınızda bile oturum açar (xboxlive uçları).",
 "schtasks /change /tn \"\\Microsoft\\XblGameSave\\XblGameSaveTask\" /disable >nul 2>&1 && schtasks /change /tn \"\\Microsoft\\XblGameSave\\XblGameSaveTaskLoginPage\" /disable >nul 2>&1",
 "schtasks /change /tn \"\\Microsoft\\XblGameSave\\XblGameSaveTask\" /enable", true,"","izleyici-db · xbox ailesi",
 "","","",0,"\\Microsoft\\XblGameSave\\XblGameSaveTask"},
{"app_feedbackhub","Uygulama","Feedback Hub + 'Kullanmaya başlayın' paketlerini sök",
 "Microsoft.FeedbackHub / Microsoft.GetStarted / Microsoft.Todos: arada bir bildirim çeker, 'Deneyimlerinizi paylaşın' anketi yollar.",
 "powershell -NoProfile -Command \"Get-AppxPackage Microsoft.FeedbackHub,Microsoft.GetStarted,Microsoft.Todos | Remove-AppxPackage\"",
 "", true,"","izleyici-db · appx katmanı",
 "","","",0,""},
{"app_mapsupdate","Uygulama","Haritalar çevrimdışı otomatik güncelleme görevini kapat",
 "\\Microsoft\\Windows\\Maps\\MapsUpdateTask + MapsToastTask: çevrimdışı harita indirmeye çalışır (konum izleriyle beraber).",
 "schtasks /change /tn \"\\Microsoft\\Windows\\Maps\\MapsUpdateTask\" /disable >nul 2>&1 && schtasks /change /tn \"\\Microsoft\\Windows\\Maps\\MapsToastTask\" /disable >nul 2>&1",
 "schtasks /change /tn \"\\Microsoft\\Windows\\Maps\\MapsUpdateTask\" /enable", true,"","izleyici-db · görev katmanı",
 "","","",0,"\\Microsoft\\Windows\\Maps\\MapsUpdateTask"},
{"app_autologgers","Uygulama","Kernel ETW oturumlarını sustur (AutoLoggers)",
 "DiagLog/ReadyBoot/AutoLogger: önyüklemeden itibaren kernel düzeyinde olay kaydı (Wireshark göremediği katman). Araç 'etw' katmanında bulur, burada susturur.",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\\DiagLog\" /v Start /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\\DiagLog\" /v Start /t REG_DWORD /d 1 /f", true,"orta","izleyici-db · etw katmanı (224 oturum)",
 "HKLM","SYSTEM\\CurrentControlSet\\Control\\WMI\\Autologger\\DiagLog","Start",0,""},
{"app_watson","Uygulama","Watson agnotik kilit + kilit uyandırıcı sil",
 "Watson kimliği + Fault Reporting zombisi çökmeleri kullanıcı adına paketler — kilitli değilse her çökme raporu 1 kan emici paketidir.",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\Windows\\Windows Error Reporting\" /v DontShowUI /t REG_DWORD /d 1 /f",
 "reg add \"HKLM\\SOFTWARE\\Microsoft\\Windows\\Windows Error Reporting\" /v DontShowUI /t REG_DWORD /d 0 /f", true,"","izleyici-db · 400+ repo",
 "","","",0,""},
{"sg_bilgi","Sıfır Güven","KATEGORİ REHBERİ — 'Microsoft'a %0.1 şans' profili",
 "Sıra: (1) NCSI pasif mod + NCSI hosts çift kilidi → Windows'un 'internet var mı' yoklaması Microsoft'a tek paket bile gitmez; (2) DoH kapatma + DoH IP engeli → hosts'u atlayan şifreli DNS kösteklenir; (3) WpnService → sürekli açık WNS bildirim bağlantısı kesilir (internet etkilenmez); (4) DEFAULT-DENY giden duvar → YARIN Microsoft'un ekleyeceği yeni uç ne olursa olsun zaten kapalıdır. Kalan %4 puanlık fizik (kernel ETW, Intel AMT/ME firmware) PUANLAMA dokümanında madde madde dökülüdür.",
 "", "", true,"","izleyiciFinder v1.4.0 · x13",
 "","","",0,""},
{"sg_ncsi_pasif","Sıfır Güven","NCSI pasif mod — Microsoft yoklamasını SIFIRLA (EnableActiveProbing=0)",
 "Windows periyodik olarak www.msftconnecttest.com/connecttest.txt + dns.msftncsi.com'a 'internet var mı' yoklaması atar (senin 'sürekli Microsoft'a bağlı' gözleminin kaynaklarından). EnableActiveProbing=0 → PASİF MOD: MS resmî dokümanına göre Windows bağlantı durumunu trafiğin akışından çıkarır (paket/TTL istatistikleri), Microsoft'a TEK PAKET gitmez. Servis kapatılmaz → Windows 'internet yok' ikonu basmaz, UWP uygulamaları reddetmez — 'kapatınca internet gidiyordu' gizemi çözülür.",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Services\\NlaSvc\\Parameters\\Internet\" /v EnableActiveProbing /t REG_DWORD /d 0 /f",
 "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Services\\NlaSvc\\Parameters\\Internet\" /v EnableActiveProbing /t REG_DWORD /d 1 /f", true,"","MS Learn — NCSI troubleshooting (resmî · pasif yoklama)",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\NlaSvc\\Parameters\\Internet","EnableActiveProbing",0,""},
{"sg_ncsi_hosts","Sıfır Güven","NCSI uçlarını hosts'a 0.0.0.0 yaz (çift kilit)",
 "msftconnecttest.com + msftncsi.com ailesini hosts'ta 0.0.0.0'a çiviler: pasif mod bir güncellemeyle yenilense bile yoklama DNS düzeyinde boğulur. NCSI servisi kapatılmadığı için internet çalışmaya devam eder; yalnız görev çubuğu durumu ilk gerçek trafik gelene kadar gecikebilir (passive poll ~15 sn).",
 "findstr /C:\"msftconnecttest\" \"%SystemRoot%\\System32\\drivers\\etc\\hosts\" >nul 2>&1 || (>>\"%SystemRoot%\\System32\\drivers\\etc\\hosts\" echo 0.0.0.0 msftconnecttest.com & >>\"%SystemRoot%\\System32\\drivers\\etc\\hosts\" echo 0.0.0.0 www.msftconnecttest.com & >>\"%SystemRoot%\\System32\\drivers\\etc\\hosts\" echo 0.0.0.0 ipv6.msftconnecttest.com & >>\"%SystemRoot%\\System32\\drivers\\etc\\hosts\" echo 0.0.0.0 dns.msftncsi.com & >>\"%SystemRoot%\\System32\\drivers\\etc\\hosts\" echo 0.0.0.0 www.msftncsi.com)",
 "powershell -NoProfile -Command \"(Get-Content $env:SystemRoot\\System32\\drivers\\etc\\hosts) | Where-Object {$_ -notmatch 'msftconnecttest|msftncsi'} | Set-Content $env:SystemRoot\\System32\\drivers\\etc\\hosts\"",
 false,"orta (bağlantı ikonu ilk trafikte düzelir)","izleyici-db · NCSI uç katmanı",
 "","","",0,""},
{"sg_doh_sistem","Sıfır Güven","Windows 11 yerleşik DoH'u kapat (netsh dnsclient doh=no)",
 "Windows 11 DNS sorgularını HTTPS'e sarabilir (DoH): hangi sunucunun sorgandığını görmeyi ve hosts-düzeyi müdahaleyi zorlaştırır. resmî komut: 'netsh dnsclient set global doh=no' — Microsoft dokümantasyonu: 'Forbids the use of DoH by the DNS client' (istemcide DoH'u tamamen yasaklar).",
 "netsh dnsclient set global doh=no",
 "netsh dnsclient set global doh=yes", true,"","MS Learn — netsh dnsclient (resmî)",
 "","","",0,""},
{"sg_doh_engelle","Sıfır Güven","Bilinen DoH çözümleyici IP'lerine 443/853 engeli (hosts atlatma kösteği)",
 "Uygulamaların KENDİ DoH çözümleyicileri (Chrome Secure DNS, Firefox DoH, NextDNS...) hosts dosyasını dinlemez: şifreli DNS'i 1.1.1.1/8.8.8.8 gibi bilinen DoH IP'lerine taşır. Bu kural o IP'lerin DoH (TCP 443 + QUIC UDP 443) ve DoT (TCP 853) portlarını keser — düz DNS (53) serbest kalır → internet bozulmaz, DoH kaçışı kurur.",
 "netsh advfirewall firewall add rule name=\"IZF-DoH-443\" dir=out action=block protocol=TCP remoteport=443 remoteip=1.1.1.1,1.0.0.1,8.8.8.8,8.8.4.4,9.9.9.9,149.112.112.112,208.67.222.222,208.67.220.220,94.140.14.14,94.140.15.15,76.76.2.11,76.76.2.22 enable=yes && netsh advfirewall firewall add rule name=\"IZF-DoH-853\" dir=out action=block protocol=TCP remoteport=853 remoteip=1.1.1.1,1.0.0.1,8.8.8.8,8.8.4.4,9.9.9.9,149.112.112.112 enable=yes && netsh advfirewall firewall add rule name=\"IZF-DoH-QUIC\" dir=out action=block protocol=UDP remoteport=443 remoteip=1.1.1.1,1.0.0.1,8.8.8.8,8.8.4.4,9.9.9.9,149.112.112.112 enable=yes",
 "netsh advfirewall firewall delete rule name=\"IZF-DoH-443\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-DoH-853\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-DoH-QUIC\" >nul 2>&1", false,"orta","izleyici-db · dns katmanı (x6 · DoH)",
 "","","",0,""},
{"sg_wns","Sıfır Güven","WpnService — sürekli bağlı WNS bildirim kanalını kes",
 "svchost içindeki WpnService, Windows'un çekirdek bildirim kanalıdır: *.notify.windows.com:443'ye SÜREKLİ AÇIK bağlantı tutar (senin 'svchost sürekli Microsoft'a bağlı' gözleminin asıl sahibi budur). Kapatınca internet ASLA etkilenmez — yalnız Mağaza/uygulama bildirimleri gelmez (CIS Windows 11 kıyaslama seti de 'Disabled' önerir). Canlı izlemede bu bağlantı artık 'BİLGİ — sürekli bağlı kanal' olarak adlandırılır, otomatik kesilmez.",
 "sc stop WpnService >nul 2>&1 & sc config WpnService start= disabled",
 "sc config WpnService start= auto", false,"orta (bildirimler ölür)","Tenable CIS Win11 · MS WNS (resmî)",
 "HKLM","SYSTEM\\CurrentControlSet\\Services\\WpnService","Start",4,""},
{"sg_giden_default_deny","Sıfır Güven","DEFAULT-DENY giden duvar — 'Microsoft'a %0.1 şans' profilinin fiziği",
 "Kural basit: 'izin listede yoksa giden bağlantı ENGELLENİR' (blockoutbound). Yarın Microsoft hangi yeni telemetri ucunu eklerse eklesin, hangi imzalı ikili hangi IP'ye direkt bağlanırsa bağlansın — ZATEN KAPALIDIR. Otomatik izinler: yerel ağ DNS (53) + DHCP (67/68) + NTP (123) ve yaygın tarayıcılar. Sonuç: Windows Update/Mağaza/Defender bulut/launcherlar internet GÖREMEZ (bilerek). Yeni izin eklemek: netsh advfirewall firewall add rule name=\"...\" dir=out action=allow program=\"C:\\yol\\uygulama.exe\". Doğrulama: netsh advfirewall show allprofiles firewallpolicy.",
 "netsh advfirewall set allprofiles firewallpolicy blockinbound,blockoutbound && netsh advfirewall firewall add rule name=\"IZF-SIFIR-DNS\" dir=out action=allow protocol=UDP remoteport=53 remoteip=LocalSubnet enable=yes && netsh advfirewall firewall add rule name=\"IZF-SIFIR-DNS-TCP\" dir=out action=allow protocol=TCP remoteport=53 remoteip=LocalSubnet enable=yes && netsh advfirewall firewall add rule name=\"IZF-SIFIR-DHCP\" dir=out action=allow protocol=UDP localport=68 remoteport=67 enable=yes && netsh advfirewall firewall add rule name=\"IZF-SIFIR-NTP\" dir=out action=allow protocol=UDP remoteport=123 remoteip=LocalSubnet enable=yes & netsh advfirewall firewall add rule name=\"IZF-SIFIR-Edge\" dir=out action=allow program=\"%ProgramFiles(x86)%\\Microsoft\\Edge\\Application\\msedge.exe\" enable=yes & netsh advfirewall firewall add rule name=\"IZF-SIFIR-Chrome\" dir=out action=allow program=\"%ProgramFiles%\\Google\\Chrome\\Application\\chrome.exe\" enable=yes & netsh advfirewall firewall add rule name=\"IZF-SIFIR-Chrome86\" dir=out action=allow program=\"%ProgramFiles(x86)%\\Google\\Chrome\\Application\\chrome.exe\" enable=yes & netsh advfirewall firewall add rule name=\"IZF-SIFIR-ChromeUser\" dir=out action=allow program=\"%LOCALAPPDATA%\\Google\\Chrome\\Application\\chrome.exe\" enable=yes & netsh advfirewall firewall add rule name=\"IZF-SIFIR-Firefox\" dir=out action=allow program=\"%ProgramFiles%\\Mozilla Firefox\\firefox.exe\" enable=yes & netsh advfirewall firewall add rule name=\"IZF-SIFIR-Brave\" dir=out action=allow program=\"%LOCALAPPDATA%\\BraveSoftware\\Brave-Browser\\Application\\brave.exe\" enable=yes & netsh advfirewall firewall add rule name=\"IZF-SIFIR-Opera\" dir=out action=allow program=\"%LOCALAPPDATA%\\Programs\\Opera\\opera.exe\" enable=yes & netsh advfirewall firewall add rule name=\"IZF-SIFIR-Vivaldi\" dir=out action=allow program=\"%LOCALAPPDATA%\\Vivaldi\\Application\\vivaldi.exe\" enable=yes",
 "netsh advfirewall set allprofiles firewallpolicy blockinbound,allowoutbound & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-DNS\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-DNS-TCP\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-DHCP\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-NTP\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-Edge\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-Chrome\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-Chrome86\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-ChromeUser\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-Firefox\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-Brave\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-Opera\" >nul 2>&1 & netsh advfirewall firewall delete rule name=\"IZF-SIFIR-Vivaldi\" >nul 2>&1", false,"yüksek (izin verilmeyen her programın interneti kesilir)","netsh advfirewall (resmî · firewallpolicy)",
 "","","",0,""},
};
static const int TWEAK_ADET = (int)(sizeof(TWEAKS) / sizeof(TWEAKS[0]));

const Tweak* bul(const std::string& id) {
    for (int i = 0; i < TWEAK_ADET; ++i)
        if (id == TWEAKS[i].id) return &TWEAKS[i];
    return nullptr;
}

// ---------------------------------------------------------------------------
// Durum tespiti — tweak uygulanmış mı?
//   "acik"       → uygulanmamış (kan emici / ayar açık)
//   "uygulanmis" → zaten yapılmış (yeşil)
//   "bilinmiyor" → canlı sistemde sorgulanamaz (ör. DISM/appx) — "?" göster
// ---------------------------------------------------------------------------
struct DurumListesi {
    std::map<std::string, std::string> durum;   // id → acik|uygulanmis|bilinmiyor
    std::string kaynak;                          // snapshot etiketi
};

DurumListesi durum_hesapla(const std::shared_ptr<SystemSnapshot>& snap) {
    DurumListesi dl;
    if (!snap) return dl;
    dl.kaynak = snap->label();
    std::string etiket_l = util::lower(dl.kaynak);
    bool temiz_demo = util::contains(etiket_l, "god sss tier sonrası");
    bool demo_mu = util::contains(etiket_l, "demo");

    // 1) reg probları tek registry_scan çağrısında topla
    std::vector<RegSnapshot> probes;
    std::map<std::string, int> probe_ix;   // tweak id → probe sırası
    for (int i = 0; i < TWEAK_ADET; ++i) {
        const Tweak& t = TWEAKS[i];
        if (!t.reg_hive || !*t.reg_hive) continue;
        RegSnapshot r;
        r.hive = t.reg_hive; r.path = t.reg_yol; r.value = t.reg_deger;
        probe_ix[t.id] = (int)probes.size();
        probes.push_back(r);
    }
    auto regs = snap->registry_scan(probes);
    // 2) görevler (tek tasks() çağrısı)
    std::map<std::string, bool> gorev_aktif;   // lower(path) → enabled
    for (auto& tk : snap->tasks()) {
        gorev_aktif[util::lower(util::trim(tk.path))] = tk.enabled;
    }

    for (int i = 0; i < TWEAK_ADET; ++i) {
        const Tweak& t = TWEAKS[i];
        std::string id = t.id;
        if (std::string(t.komut).empty()) {   // eylem değil, açıklama satırı
            dl.durum[id] = "bilinmiyor";
            continue;
        }
        if (t.reg_hive && *t.reg_hive && probe_ix.count(id)) {
            const RegSnapshot& r = regs[probe_ix[id]];
            if (r.exists)
                dl.durum[id] = (r.data == t.iyi_deger) ? "uygulanmis" : "acik";
            else
                dl.durum[id] = temiz_demo ? "uygulanmis" : "acik";
        } else if (t.gorev && *t.gorev) {
            auto it = gorev_aktif.find(util::lower(t.gorev));
            if (it != gorev_aktif.end())
                dl.durum[id] = it->second ? "acik" : "uygulanmis";
            else
                dl.durum[id] = temiz_demo ? "uygulanmis"
                            : demo_mu ? "acik" : "bilinmiyor";
        } else {
            // algılama alanı yok (sc/appx/powershell/DISM):
            // demo → dürüst model (vanilla: hiçbiri uygulanmamış), canlı → ?
            dl.durum[id] = temiz_demo ? "uygulanmis"
                        : demo_mu ? "acik" : "bilinmiyor";
        }
    }
    return dl;
}

// ---------------------------------------------------------------------------
// Plan üretimi — seçilen tweak'lerden closer::Plan (aynı apply motoru!)
// ---------------------------------------------------------------------------
closer::Plan plan_yap(const std::set<std::string>& ids, bool geri_al) {
    closer::Plan p;
    {
        closer::PlanItem not_;
        not_.kind = "note";
        not_.cmd = "# GENİŞ OPTİMIZER — " + std::to_string(ids.size()) + " seçenek "
                 + (geri_al ? "(GERİ AL)" : "(uygula)");
        not_.explain = geri_al ? "Seçilen ince ayarları fabrika değerine döndür"
                               : "Seçilen ince ayarları uygula (4·GENİŞ OPTİMIZER)";
        p.items.push_back(not_);
    }
    for (auto& id : ids) {
        const Tweak* t = bul(id);
        if (!t) continue;
        std::string cmd = geri_al ? t->geri_al : t->komut;
        if (cmd.empty()) {
            closer::PlanItem it;
            it.kind = "note";
            it.cmd = "# " + std::string(t->ad) + ": " +
                     (geri_al ? "geri al komutu yok (elle eski değeri yazın)"
                              : "özel adım — " + std::string(t->komut));
            it.explain = t->aciklama;
            p.items.push_back(it);
            continue;
        }
        closer::PlanItem it;
        it.kind = geri_al ? "tweak-geri" : "tweak";
        it.cmd = cmd;
        it.explain = std::string(t->ad) + " — " + (t->risk && *t->risk ? std::string("[risk: ") + t->risk + "] " : "") + t->aciklama;
        it.risky = t->risk && std::string(t->risk) == "yüksek";
        p.items.push_back(it);
    }
    return p;
}

int uygula(const std::set<std::string>& ids, bool gerceklestir, bool geri_al,
           std::vector<std::string>* log_cikti) {
    auto plan = plan_yap(ids, geri_al);
    if (!gerceklestir) {
        std::cout << "GENİŞ OPTİMIZER planı: " << plan.count() << " adım (önizleme --dry)\n";
        for (auto& it : plan.items)
            std::cout << "  [" << it.kind << "] " << it.cmd
                      << (it.explain.empty() ? "" : "\n        # " + it.explain) << "\n";
        return 0;
    }
    return closer::apply(plan, false, log_cikti);
}

// ---------------------------------------------------------------------------
// CLI dökümü — `izleyiciFinder optimizer`
// ---------------------------------------------------------------------------
void cli_yazdir(const DurumListesi& dl, const std::string& kat_filtre) {
    std::cout << "=== 4·GENİŞ OPTİMIZER — " << TWEAK_ADET << " ince ayar (winutil Optimizer tarzı) ===\n"
              << "durum kaynağı: " << dl.kaynak << "\n\n";
    std::string son_kat;
    int uygulanan = 0, acik = 0, bilinmeyen = 0;
    for (int i = 0; i < TWEAK_ADET; ++i) {
        const Tweak& t = TWEAKS[i];
        if (!kat_filtre.empty() && kat_filtre != t.kategori) continue;
        if (son_kat != t.kategori) {
            son_kat = t.kategori;
            std::cout << "\n--- " << son_kat << " ---\n";
        }
        std::string d = dl.durum.count(t.id) ? dl.durum.at(t.id) : "bilinmiyor";
        if (d == "uygulanmis") ++uygulanan; else if (d == "acik") ++acik; else ++bilinmeyen;
        std::cout << "  [" << (d == "uygulanmis" ? "UYGULANMIŞ" : d == "acik" ? "AÇIK      " : "?         ")
                  << "] " << (t.onerilen ? "★ " : "  ") << t.ad << "\n";
        if (std::string(t.komut).empty())
            std::cout << "        (bilgi satırı — uygulama yok)\n";
        std::cout << "        " << t.aciklama << "\n"
                  << "        risk: " << (t.risk && *t.risk ? t.risk : "düşük") << " · kaynak: " << t.kaynak << "\n";
    }
    std::cout << "\nözet: " << uygulanan << " uygulanmış · " << acik << " açık (uygulanabilir) · "
              << bilinmeyen << " bilinmiyor\n"
              << "kullanım: izleyiciFinder optimizer --uygula --onerilen   (★ olanları uygula)\n"
              << "          izleyiciFinder optimizer --uygula --id tel_diagtrack,giz_gdid\n"
              << "          izleyiciFinder optimizer --geri-al --id giz_gdid (tekniği geri al)\n"
              << "          izleyiciFinder optimizer --kat \"Sürücü & Donanım\" (kategori listesi)\n";
}

int cli_calistir(int argc, char* argv[]) {
    bool dry = true, uygula_ = false, geri_al = false, onerilen = false;
    std::string mod = "canli", kat, ids_satir;
    for (int k = 2; k < argc; ++k) {
        std::string a = argv[k];
        if (util::contains(a, "--uygula")) { uygula_ = true; dry = false; }
        if (util::contains(a, "--dry")) dry = true;
        if (util::contains(a, "--geri-al")) geri_al = true;
        if (util::contains(a, "--onerilen")) onerilen = true;
        if (util::contains(a, "--demo")) mod = "demo";
        if (util::contains(a, "--temiz")) mod = "temiz";
        if (util::starts_with(a, "--kat")) {
            std::string v = a.substr(5);
            if (!v.empty() && v[0] == '=') v = v.substr(1);
            if (v.empty() && k + 1 < argc) v = argv[++k];
            kat = v;
        }
        if (util::starts_with(a, "--id")) {
            std::string v = a.substr(4);
            if (!v.empty() && v[0] == '=') v = v.substr(1);
            if (v.empty() && k + 1 < argc) v = argv[++k];
            ids_satir = v;
        }
    }
    auto snap = mod == "demo" ? make_demo_snapshot(true)
              : mod == "temiz" ? make_demo_snapshot(false)
              : ([] { auto l = make_live_snapshot(); return l ? l : make_demo_snapshot(true); })();
    auto dl = durum_hesapla(snap);

    std::set<std::string> ids;
    if (onerilen) {
        for (int i = 0; i < TWEAK_ADET; ++i)
            if (TWEAKS[i].onerilen && std::string(TWEAKS[i].komut) != "")
                ids.insert(TWEAKS[i].id);
    }
    if (!ids_satir.empty()) {
        for (auto& s : util::split(ids_satir, ','))
            if (!s.empty()) ids.insert(s);
    }
    if (ids.empty()) { cli_yazdir(dl, kat); return 0; }

    for (auto& id : ids) {
        const Tweak* t = bul(id);
        if (!t) { std::cerr << "bilinmeyen tweak: " << id << "\n"; return 1; }
    }
    std::cout << "GENİŞ OPTİMIZER: " << ids.size() << " seçenek"
              << (geri_al ? " GERİ AL" : "") << (dry ? " (DRY)" : " (UYGULA)") << "\n";
    std::vector<std::string> log;
    int rc = uygula(ids, !dry, geri_al, &log);
    if (!dry)
        std::cout << "\nipucu: durum değişikliğini izleyiciFinder optimizer ile (UYGULANMIŞ/AÇIK) doğrula\n";
    return rc;
}

// ---------------------------------------------------------------------------
// Web API JSON dökümü — /api/optimizer
// ---------------------------------------------------------------------------
static std::string q(const std::string& s) {   // JSON dizgesi: tırnak + kaçış
    return "\"" + Json::escape(s) + "\"";
}

std::string api_json(const DurumListesi& dl) {
    std::string j = "{\"kaynak\":" + q(dl.kaynak) + ",\"toplam\":" +
                    std::to_string(TWEAK_ADET) + ",\"tweaks\":[";
    std::map<std::string, int> kat_sayac;
    for (int i = 0; i < TWEAK_ADET; ++i) {
        const Tweak& t = TWEAKS[i];
        if (i) j += ",";
        std::string d = dl.durum.count(t.id) ? dl.durum.at(t.id) : "bilinmiyor";
        ++kat_sayac[t.kategori];
        j += "{\"id\":" + q(t.id) +
             ",\"kategori\":" + q(t.kategori) +
             ",\"ad\":" + q(t.ad) +
             ",\"aciklama\":" + q(t.aciklama) +
             ",\"onerilen\":" + std::string(t.onerilen ? "true" : "false") +
             ",\"risk\":" + q(t.risk) +
             ",\"kaynak\":" + q(t.kaynak) +
             ",\"durum\":" + q(d) +
             ",\"geri_al_var\":" + std::string(*t.geri_al ? "true" : "false") +
             ",\"komut\":" + q(t.komut) + "}";
    }
    j += "],\"kategoriler\":{";
    bool ilk = true;
    for (auto& [k, v] : kat_sayac) {
        if (!ilk) j += ",";
        ilk = false;
        j += q(k) + ":" + std::to_string(v);
    }
    return j + "}}";
}

// ---------------------------------------------------------------------------
// Web API — iz.hpp'de ilan edilen iki giriş noktası
// ---------------------------------------------------------------------------
std::string api_json_durum(const std::string& mod) {
    std::shared_ptr<SystemSnapshot> snap;
    std::string m = util::lower(mod);
    if (m == "demo") snap = make_demo_snapshot(true);
    else if (m == "temiz") snap = make_demo_snapshot(false);
    else {
        snap = make_live_snapshot();
        if (!snap) snap = make_demo_snapshot(true);
    }
    auto dl = durum_hesapla(snap);
    return api_json(dl);
}

Sonuc api_uygula(const std::set<std::string>& ids, bool gerceklestir, bool geri_al) {
    Sonuc s;
    // tanınmayan ID'leri ayıkla
    std::set<std::string> gecerli;
    for (auto& id : ids)
        if (bul(id)) gecerli.insert(id);
    auto plan = plan_yap(gecerli, geri_al);
    s.adim = plan.count();

    std::vector<std::string> log;
#ifdef _WIN32
    bool gercek = gerceklestir;
#else
    bool gercek = false;   // Linux: yalnız plan göster
#endif
    if (gercek) {
        closer::apply(plan, false, &log);
        s.uygulandi = true;
        for (auto& l : log) {
            if (util::starts_with(l, "[OK ]") || util::starts_with(l, "[DRY]")) ++s.ok;
            else if (util::starts_with(l, "[HATA")) ++s.hata;
        }
    }

    std::string j = "{\"ok\":true,\"plan_adim\":" + std::to_string(s.adim) +
                    ",\"uygulandi\":" + (s.uygulandi ? "true" : "false") +
                    ",\"uygulanan\":" + std::to_string(s.ok) +
                    ",\"hata\":" + std::to_string(s.hata) +
                    ",\"geri_al\":" + (geri_al ? "true" : "false");
#ifndef _WIN32
    j += ",\"not\":\"Linux'ta komutlar çalıştırılmaz (önizleme) — Windows'ta yönetici olarak UYGULA gerçekleştirir\"";
#endif
    j += ",\"plan\":[";
    for (size_t i = 0; i < plan.items.size(); ++i) {
        auto& it = plan.items[i];
        if (i) j += ",";
        bool tamam = false, belli = gercek && i < log.size();
        if (belli) tamam = util::starts_with(log[i], "[OK ]");
        j += "{\"tur\":" + q(it.kind) +
             ",\"komut\":" + q(it.cmd) +
             ",\"aciklama\":" + q(it.explain);
        if (belli) j += ",\"tamam\":" + std::string(tamam ? "true" : "false");
        j += "}";
    }
    s.json = j + "]}";
    return s;
}

}  // namespace optimizer
}  // namespace iz
