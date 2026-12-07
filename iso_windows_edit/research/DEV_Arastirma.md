# DEV_Arastirma — Windows Telemetri + İzleme + Performans: TAM Kapanış Listesi, Editli Windows Analizi ve Tek Proje Mimarisi

> **Tarih:** 7 Aralık 2026
> **Hedef (senin cümlen):** "Elimdeki Win ISO'daki tüm telemetri ayarlarını — Windows'a, Microsoft'a, Google'a, Visual Studio'ya, Edge'e, Wireshark'tan baktığımda giden TCP/HTTP/dahil her şeye, arka planda ne gidiyorsa + performansı düşüren her şeye — kapatmak."
> **Yöntem:** GitHub API (59 sorgu, 3.063 repo) + resmî Microsoft dokümanları + Atlas/Revi resmî dokümantasyonu + WindowsSpyBlocker'ın ham engel listeleri (spy 347 / extra 400 / update 539 alan adı) + Arastirma.md'deki 90+ araçlık katalog.
> **Kardeş dokümanlar:** [Arastirma.md](Arastirma.md) (araç kataloğu) · [Cantsee.md](Cantsee.md) (anti-takip araçları kataloğu)

---

## İçindekiler

1. [Yönetici Özeti — 3 Soruya 3 Cevap](#1-yönetici-özeti--3-soruya-3-cevap)
2. [Bölüm A — Telemetri ve İzleme Envanteri (TAM LİSTE)](#2-bölüm-a--telemetri-ve-izleme-envanteri-tam-liste)
3. [Bölüm B — Performans Katilleri Envanteri](#3-bölüm-b--performans-katilleri-envanteri)
4. [Bölüm C — ISO'ya Offline Uygulama İş Akışı (komut komut)](#4-bölüm-c--isoya-offline-uygulama-iş-akışı-komut-komut)
5. [Bölüm D — Editli Windows'lar Ne Yapıyor? (Atlas / Revi / Tiny11 / AME / Ghost)](#5-bölüm-d--editli-windowslar-ne-yapıyor-atlas--revi--tiny11--ame--ghost)
6. [Bölüm E — Denetim (Audit): Editli ISO'yu Görme, Değiştirme ve Kalanı Kapatma](#6-bölüm-e--denetim-audit-editli-isoyu-görme-değiştirme-ve-kalanı-kapatma)
7. [Bölüm F — Tek Proje Mimarisi: "Hepsini Birleştirelim mi?"](#7-bölüm-f--tek-proje-mimarisi-hepsini-birleştirelim-mi)
8. [Kaynaklar](#8-kaynaklar)

---

## 1. Yönetici Özeti — 3 Soruya 3 Cevap

**Soru 1: "Arastirma.md'deki en iyisi hangisi?"**
Senin hedefin (kendi ISO'n + telemetri + performans + Wireshark doğrulaması) için tek "en iyi" yok; ama podyum belli:

| Sıra | Araç | Neden |
|---|---|---|
| 1 | **[Winhance](https://github.com/memstechtips/winhance)** (15.500 ★) | Açık kaynak sahnenin bir numarası: debloat + gizlilik tweak'i + **ISO üretimi (WIMUtil)** + autounattend üretimi tek çatı. NTLite'ın ücretsiz, açık karşılığı. |
| 2 | **[NTLite](https://ntlite.com)** (€40–€250) | Parayla ama hâlâ en derin bileşen silme + offline imaj editörü. Bütçe varsa en garantisi. |
| 3 | **[Sophia Script](https://github.com/farag2/Sophia-Script-for-Windows)** (10.013 ★) | Canlı sistemde uygulanacak en kapsamlı ince ayar motoru (ISO sonrası tamamlayıcı). |

Destek takımı: **[WindowsSpyBlocker](https://github.com/crazy-max/WindowsSpyBlocker)** (ağ katmanı) + **[Win11Debloat](https://github.com/Raphire/Win11Debloat)** (64.826 ★, hızlı temizlik) + **[O&O ShutUp10++](https://www.oo-software.com/en/shutup10)** (denetim + yedek). Tam yığın: Cantsee.md Bölüm 12'de.

**Soru 2: "Hepsini birleştirip tek proje mi kodlamak lazım?"**
Kodları birleştirmek: **hayır** (20+ proje farklı dilde, lisanslar çakışık, bakım imkânsız). Tek proje: **evet — ama orkestratör olarak.** Bölüm F'de modüler mimari + hangi repodan hangi algoritmanın alınacağı tablosu + MVP yol haritası var. Kısa cevap: 6 modüllü bir PowerShell projesi (audit → kill → perf → shield → verify → report) hem editli ISO'ları denetler hem kalan telemetriyi kapatır hem de Wireshark ile kanıtlar.

**Soru 3: "Editli Windows'ları Arastirma.md'deki repolar görebilir/değiştirebilir mi? Yapamadıklarını algılayıp kapatabilir mi?"**
**Evet, üç yoldan da:**
1. **Okuyarak:** Atlas, Revi, AME playbook'ları açık kaynak — editli ISO'nun "ne yaptığı" zaten GitHub'da yazıyor (Bölüm D).
2. **Diff alarak:** Editli ISO'yu DISM ile mount edip vanilla imajla karşılaştır (paketler, APPX, kayıt defteri, hosts) — hiçbir hazır araç bunu tam yapmıyor, bizim projenin v0.1 modülü tam bu (Bölüm E.1).
3. **Ölçerek:** Kurulum sonrası Wireshark/tshark + HTTP Toolkit ile "hâlâ ne gidiyor?" → kalanları A bölümü modülleriyle kapat → tekrar ölç (Bölüm E.2-E.3). Editli Windows'ların ortak eksiği: tarayıcı parmak izi, VS telemetrisi, donanım (NVIDIA) telemetrisi, DNS/ISP katmanı ve akıllı cihazlar — bunları hiçbiri kapatmıyor, Cantsee.md kapatıyor.

---

## 2. Bölüm A — Telemetri ve İzleme Envanteri (TAM LİSTE)

Bu bölüm "kim, neyi, nereye gönderiyor ve nasıl kapatılır" envanteridir. Komutlar hem canlı sistem (online) hem offline imaj (Bölüm C'de hive yönlendirmesi) için kullanılabilir.

### A.1 Windows tanılama verisi (DiagTrack çekirdeği)

Microsoft'un resmî politikası: tanılama seviyeleri **Security → Basic → Enhanced → Full**. Kapatma anahtarı:

```bat
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection" /v AllowTelemetry /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection" /v AllowDeviceNameInTelemetry /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection" /v DisableOneSettingsDownloads /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection" /v DoNotShowFeedbackNotifications /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\DataCollection" /v AllowTelemetry /t REG_DWORD /d 0 /f
```

> **Gerçekçi not (resmî doküman):** `AllowTelemetry=0` (Security) seviyesi yalnız **Enterprise/Education**'da tam uygulanır; **Pro/Home**'da sistem fiilen Basic seviyesine düşer ([MS Learn](https://learn.microsoft.com/en-us/windows/privacy/configure-windows-diagnostic-data-in-your-organization)). Kalanı kesmek için servis + görev + hosts katmanı şart — o yüzden bu doküman var.

### A.2 Servisler (kapatılacaklar + risk sütunu)

Offline imajda: `HKLM\SYSTEM\ControlSet001\Services\<ad>` → `Start=4` (Disabled). Canlıda: `sc config <ad> start= disabled`.

| Servis | Ne yapar | Kapat | Risk |
|---|---|---|---|
| **DiagTrack** (Connected User Experiences and Telemetry) | Telemetrinin kalbi — tüm olayları Microsoft'a yollar | Kesin | Yok |
| **dmwappushservice** | WAP push / cihaz yönetimi kanalı | Kesin | Yok (MDM kullanmıyorsan) |
| **WerSvc** (Windows Error Reporting) | Kilitlenme raporlarını gönderir | Kesin | Gider: "sorun bildir" |
| **MapsBroker** | Çevrimdışı haritalar güncelleme | Kesin | Haritalar güncellenmez (zaten kaldırılıyor) |
| **lfsvc** (Geolocation) | Konum servisi | Kesin | Konum kullanan uygulama çalışmaz |
| **XblGameSave / XblAuthManager / XboxNetApiSvc / XboxGipSvc** | Xbox bulut kayıt/giriş | Kesin | Xbox Game Pass kayıtları bozulur |
| **RemoteRegistry** | Uzaktan kayıt defteri erişimi | Kesin (güvenlik de kazanır) | Yönetim araçları kullanmıyorsan yok |
| **RetailDemo** | Mağaza demo modu | Kesin | Yok |
| **Fax / WMPNetworkSvc** | Faks, medya paylaşımı | Kesin | Yok |
| **CDPUserSvc** (Connected Devices Platform) | "Cihazlar arası" telemetri + Phone Link/Continue on PC altyapısı | Kapat | **Phone Link çalışmaz** — kullanıyorsan dokunma |
| **OneSyncSvc** | Mail/Takvim/Kişiler senkron | Kapat | Mail uygulaması senkron etmez |
| **SSDPSRV + upnphost** | Ağ keşfi (DLNA/casting) | Kapat | TV'ye cast edemezsin; Wireshark gürültüsü biter |
| **WSearch** | Arama indeksleme | PERFORMANS tercihi | Dosya araması yavaşlar |
| **SysMain** (Superfetch) | Ön-yükleme | PERFORMANS tercihi (SSD'de) | İlk açılış biraz değişir |
| **DPS** (Diagnostic Policy Service) | Sorun gidericiler | Kapatılabilir | Sorun gidericiler çalışmaz |
| **Spooler** | Yazdırma | Yazıcın yoksa kapat | Yazdırma gider |

### A.3 Zamanlanmış görevler (telemetri toplayıcıları)

Canlı sistemde kapatma: `schtasks /Change /TN "<yol>" /Disable`. Offline imajda: `Windows\System32\Tasks\<yol>` altındaki XML dosyaları silinir (Bölüm C.8).

```text
\Microsoft\Windows\Application Experience\Microsoft Compatibility Appraiser   (CompatTelRunner — en büyük veri toplayıcı)
\Microsoft\Windows\Application Experience\ProgramDataUpdater
\Microsoft\Windows\Application Experience\StartupAppTask
\Microsoft\Windows\Application Experience\PcaPatchDbTask
\Microsoft\Windows\Application Experience\MareBackup
\Microsoft\Windows\Autochk\Proxy
\Microsoft\Windows\Customer Experience Improvement Program\Consolidator
\Microsoft\Windows\Customer Experience Improvement Program\UsbCeip
\Microsoft\Windows\DiskDiagnostic\Microsoft-Windows-DiskDiagnosticDataCollector
\Microsoft\Windows\Feedback\Siuf\DmClient
\Microsoft\Windows\Feedback\Siuf\DmClientOnScenarioDownload
\Microsoft\Windows\Windows Error Reporting\QueueReporting
\Microsoft\Windows\Maps\MapsToastTask
\Microsoft\Windows\Maps\MapsUpdateTask
\Microsoft\Windows\Device Information\Device
\Microsoft\Windows\Device Information\Device User
\Microsoft\Windows\PushToInstall\LoginCheck
\Microsoft\Windows\Shell\FamilySafetyMonitor
\Microsoft\Windows\Shell\FamilySafetyRefreshTask
\Microsoft\Windows\Clip\License Validation
\Microsoft\Windows\NetTrace\GatherNetworkInfo
\Microsoft\Windows\WindowsUpdate\Automatic App Update
\Microsoft\Windows\PerfTrack\BackgroundConfigSurveyor
\Microsoft\Windows\Power Efficiency Diagnostics\AnalyzeSystem
\Microsoft\Windows\Maintenance\WinSAT
\Microsoft\Windows\WindowsUpdate\Scheduled Start (güncellemeleri elle yöneteceksen)
\Microsoft\Office\Office ClickToRun Logs (Office kuruluysa)
```

### A.4 Kayıt defteri — kalan tüm gizlilik anahtarları (reg dosyası blokları)

```bat
:: ==== REKLAM KİMLİĞİ, ÖNERİLER, KİŞİSELLEŞTİRME (HKCU → offline: Users\Default\NTUSER.DAT) ====
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\AdvertisingInfo" /v Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Privacy" /v TailoredExperiencesWithDiagnosticDataEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SilentInstalledAppsEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SystemPaneSuggestionsEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SoftLandingEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SubscribedContent-338388Enabled /t REG_DWORD /d 0 /f
:: (SubscribedContent-*Enabled ile başlayan TÜM değerler 0 yapılmalı: 338387, 338388, 338389, 310093, 353694, 353696, 353698...)

:: ==== YAZI/KONUŞMA ÖĞRENME, GERİ BİLDİRİM ====
reg add "HKCU\Software\Microsoft\InputPersonalization" /v RestrictImplicitTextCollection /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Microsoft\InputPersonalization" /v RestrictImplicitInkCollection /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Microsoft\Personalization\Settings" /v AcceptedPrivacyPolicy /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Speech_OneCore\Settings\OnlineSpeechPrivacy" /v HasAccepted /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Siuf\Rules" /v NumberOfSIUFInPeriod /t REG_DWORD /d 0 /f

:: ==== CORTANA / BING / WEB ARAMASI ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Search" /v AllowCortana /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Search" /v AllowCloudSearch /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Search" /v ConnectedSearchUseWeb /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Search" /v BingSearchEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Search" /v CortanaConsent /t REG_DWORD /d 0 /f

:: ==== BULUT İÇERİĞİ / TİPS / "WINDOWS'TAN DAHA FAZLA YARARLANIN" ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\CloudContent" /v DisableWindowsConsumerFeatures /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\CloudContent" /v DisableSoftLanding /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\CloudContent" /v DisableCloudOptimizedContent /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\CloudContent" /v DisableTailoredExperiencesWithDiagnosticData /t REG_DWORD /d 1 /f

:: ==== AKTİVİTE GEÇMİŞİ (Timeline) ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\System" /v EnableActivityFeed /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\System" /v PublishUserActivities /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\System" /v UploadUserActivities /t REG_DWORD /d 0 /f

:: ==== HATA RAPORLAMA + UYUMLULUK TELEMETRİSİ ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Error Reporting" /v Disabled /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppCompat" /v AITEnable /t REG_DWORD /d 0 /f

:: ==== DELIVERY OPTIMIZATION (P2P güncelleme dağıtımı — başkasına senin bandından gönderir) ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DeliveryOptimization" /v DODownloadMode /t REG_DWORD /d 1 /f

:: ==== KONUM + CİHAZIMI BUL ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\LocationAndSensors" /v DisableLocation /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\FindMyDevice" /v AllowFindMyDevice /t REG_DWORD /d 0 /f

:: ==== COPILOT + RECALL (yapay zekâ katmanı) ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsCopilot" /v TurnOffWindowsCopilot /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsAI" /v DisableAIDataAnalysis /t REG_DWORD /d 1 /f

:: ==== ARKA PLAN UYGULAMALARI ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsRunInBackground /t REG_DWORD /d 2 /f

:: ==== AĞ SONDASI + LLMNR (Wireshark gürültüsünün kaynağı) ====
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\NetworkConnectivityStatusIndicator" /v NoActiveProbe /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows NT\DNSClient" /v EnableMulticast /t REG_DWORD /d 0 /f
```

> Recall anahtarı `DisableAIDataAnalysis` ve Copilot policy'si resmî dokümantasyona göre doğrulandı: [Recall yönetimi](https://learn.microsoft.com/en-us/windows/client-management/manage-recall), [Policy CSP - WindowsAI](https://learn.microsoft.com/en-us/windows/client-management/mdm/policy-csp-windowsai). Copilot 24H2+'da ayrıca kaldırılabilen bir mağaza uygulamasıdır (A.5).

### A.5 Kaldırılacak UWP/APPX uygulamaları

Offline imajdan: `dism /Image:C:\MNT /Remove-ProvisionedAppxPackage /PackageName:<paket>` — liste almak için: `dism /Image:C:\MNT /Get-ProvisionedAppxPackages`. ReviOS'un resmî kaldırma listesi (revi.cc/docs/features) bizim tabanımız olsun — kanıtlanmış bir liste:

```text
Microsoft.549981C3F5F10                      (Cortana)
Microsoft.MicrosoftWindows.Client.WebExperience   (Widgets — haber hava durucu)
Microsoft.WidgetsPlatformRuntime
Microsoft.StartExperiencesApp
Microsoft.BingNews  Microsoft.BingSearch  Microsoft.BingWeather
Microsoft.WindowsFeedbackHub  (Feedback Hub)
Microsoft.GetHelp  Microsoft.Getstarted     (Get Help, Tips)
microsoft.windowscommunicationsapps         (Mail & Calendar)
Microsoft.Microsoft3DViewer  Microsoft.MSPaint   (3D Viewer, Paint 3D)
Microsoft.MicrosoftOfficeHub                (Office Hub / Copilot bileşenleri)
Microsoft.Advertising.Xaml                  (Microsoft Advertising SDK!)
Clipchamp.Clipchamp
MicrosoftCorporationII.MicrosoftFamily  MicrosoftCorporationII.QuickAssist
Microsoft.MicrosoftSolitaireCollection  Microsoft.MicrosoftStickyNotes  Microsoft.Todos
Microsoft.Whiteboard  Microsoft.MixedReality.Portal
Microsoft.People  Microsoft.PeopleExperienceHost
Microsoft.PowerAutomateDesktop  Microsoft.MicrosoftPowerBIForWindows
MSTeams  Microsoft.MicrosoftTeamsApp  Microsoft.SkypeApp  SpotifyAB.SpotifyMusic
Microsoft.OutlookForWindows                 (yeni Outlook)
Microsoft.ZuneMusic  Microsoft.ZuneVideo   (Media Player, Filmler)
Microsoft.WindowsCamera  Microsoft.WindowsMaps  Microsoft.WindowsAlarms  Microsoft.WindowsSoundRecorder
Microsoft.Windows.SecureAssessmentBrowser  (Take a Test)
Microsoft.MicrosoftEdge.Stable              (Edge — OPSİYONEL, bkz. A.8)
Microsoft.OneDrive                         (OneDrive — OPSİYONEL)
```

> Canlı sistemde: `Get-AppxPackage <ad> | Remove-AppxPackage` (tüm kullanıcılar için `-AllUsers`).

### A.6 Ağ uç noktaları — Wireshark'ta göreceğin alan adları ve blok güvenliği

Kaynak: [WindowsSpyBlocker](https://github.com/crazy-max/WindowsSpyBlocker) `data/hosts/spy.txt` (347 alan adı, 7 Aralık 2026'da indirildi) + resmî dokümanlar. Wireshark'ta yakaladığın alan adını bu tabloda ara:

| Alan adı (küme) | Kim, ne için | Blokla mı? |
|---|---|---|
| `vortex.data.microsoft.com`, `v10/v20.vortex-win.data.microsoft.com` | DiagTrack'ın telemetri toplama uçları (A.1'in gideceği yer) | **Evet** |
| `settings-win.data.microsoft.com`, `settings.data.microsoft.com` | Ayar/deneyim parametreleri indirir | Evet (not: bazı Ayarlar sayfaları yavaşlayabilir) |
| `*.events.data.microsoft.com` (`self.` Edge, `mobile.`, `umwatson.`, `kmwatson.`) | Olay toplayıcı (Watson/Edge telemetri) | **Evet** |
| `telemetry.appex.bing.net`, `sqm.df.telemetry.microsoft.com`, `df.telemetry.microsoft.com` | SQM (Software Quality Metrics) — eski CEIP kanalı | **Evet** |
| `watson.telemetry.microsoft.com`, `watson.microsoft.com`, `oca.telemetry.microsoft.com` | Kilitlenme analizi (Watson/WER) | **Evet** |
| `browser.pipe.aria.microsoft.com`, `mobile.pipe.aria.microsoft.com`, `onecollector.cloudapp.aria.akadns.net` | **Edge + Office + Visual Studio'un Aria telemetri toplayıcısı** — VS'de gördüğün giden paketlerin çoğu buraya | **Evet** |
| `nexus.officeapps.live.com`, `nexusrules.officeapps.live.com` | Office telemetri kural/koleksiyon ucu | **Evet** |
| `activity.windows.com` | Aktivite geçmişi (Timeline) yükleme | **Evet** |
| `telecommand.telemetry.microsoft.com`, `diagnostics.support.microsoft.com`, `reports.wes.df.telemetry.microsoft.com` | Telemetri kontrol/diagnostik kanalları | **Evet** |
| `a.ads1.msn.com`, `a.ads2.msn.com`, `a.rad.msn.com` | Başlat menüsü kutucuk reklamları | **Evet** |
| `www.msftconnecttest.com`, `dns.msftncsi.com` | NCSI ağ sondası ("internet var mı" kontrolü) | NoActiveProbe=1 yeter (A.4) |
| `login.live.com`, `login.microsoftonline.com` | **Microsoft hesabı girişi** | **HAYIR — bloklarsan MS hesabı/mağaza girişi kırılır** |
| `activation-v2.sls.microsoft.com`, `licensing.mp.microsoft.com` | **Windows aktivasyonu/lisans doğrulama** | **HAYIR — bloklarsan aktivasyon sorunları başlar** |
| `*.windowsupdate.com`, `fe3.delivery.mp.microsoft.com` | Güncellemeler | Bilinçli karar: güncellemeleri elle yöneteceksen kapat, yoksa açık tut |
| `time.windows.com` | Saat senkronu (NTP) | Açık tut (saat kayması her şeyi bozar) |
| `ocsp.digicert.com` gibi CRL/OCSP uçları | Sertifika geçerlilik kontrolü | Açık tut (bloklarsan HTTPS uyarıları alırsın) |

Tüm `spy` listesini tek ham dosya olarak al: `https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/spy.txt` (hosts biçimi; firewall/dnscrypt/simplewall biçimleri repo'da).

### A.7 Wireshark'taki "tanımsız" trafik: protokol gürültüsü

Telemetri olmayan ama Wireshark logunu dolduran yayın trafiği:

| Ne görürsün? | Ne? | Kapatma |
|---|---|---|
| UDP 137/138 (NBNS/NetBIOS) | Eski isim çözümleme | Her NIC'te "NetBIOS over TCP/IP" kapat (PowerShell/WMI: `NetbiosOptions=2`) |
| UDP 5355 (LLMNR) | Yerel isim çoklu yayını | `EnableMulticast=0` (A.4) |
| UDP 5353 (mDNS) | Bonjour tarzı keşif | Kullanan uygulama yoksa sessiz; sürücü kapat |
| UDP 1900 (SSDP) + TCP 2869 | UPnP cihaz keşfi | `SSDPSRV` + `upnphost` servisleri (A.2) |
| WPAD istekleri | Otomatik proxy keşfi (güvenlik açığı da!) | "Automatically detect settings" kapat |
| `msftconnecttest.com` HTTP GET | NCSI sondası | `NoActiveProbe=1` (A.4) |
| SMB (TCP 445) yayınları | Dosya paylaşımı keşfi | Kullanmıyorsan LanmanServer kapat |

### A.8 Microsoft Edge

**Önce resmî gerçek** ([MS dokümanı](https://learn.microsoft.com/en-us/deployedge/microsoft-edge-enterprise-privacy-settings)): Edge, Windows'un tanılama seviyesini **miras alır** — yani A.1'deki `AllowTelemetry=0` Edge'i de kısar. Edge'e özel kapanacaklar:

```bat
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v DiagnosticData /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v PersonalizationReportingEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v SearchSuggestEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v EdgeShoppingAssistantEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v ShowRecommendationsEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v HubsSidebarEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v BackgroundModeEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v StartupBoostEnabled /t REG_DWORD /d 0 /f
```

(Tam policy sözlüğü: [Edge policy listesi](https://learn.microsoft.com/en-us/deployedge/microsoft-edge-policies).) Edge'i tamamen sökmek istersen Cantsee.md Bölüm 9'daki araçlar — **WebView2'ye dokunmadan** (zeronx798/edge-dma-uninstall-policy en güvenli yol). Aria uçları (`browser.pipe.aria.microsoft.com`) A.6'da.

### A.9 Visual Studio / VS Code / .NET (senin özel hedefin)

| Ne? | Nasıl kapatılır? |
|---|---|
| **VSCEIP** (VS Experience Improvement Program — VS'den Microsoft'a giden ana kanal) | Visual Studio içinde: `Help > Privacy > Privacy Settings` → opt-out ([resmî doküman](https://learn.microsoft.com/en-us/visualstudio/ide/visual-studio-experience-improvement-program?view=visualstudio)) |
| VS + VS Code + .NET CLI + NuGet telemetrisi tek seferde | [EXLOUD/Visual-Studio-Telemetry-Disable-Tool](https://github.com/EXLOUD/Visual-Studio-Telemetry-Disable-Tool) (35 ★, VS 2015-2026 kapsıyor) |
| .NET CLI sayaçları | Ortam değişkeni: `DOTNET_CLI_TELEMETRY_OPTOUT=1` |
| VS Code telemetri/crash reporter | `settings.json`: `"telemetry.telemetryLevel": "off"`; `argv.json`: `"disable-crash-reporter": true` |
| Kökten çözüm | **[VSCodium](https://github.com/VSCodium/vscodium)** (34.421 ★) — MS markalı/telemetrili parçalar olmadan VS Code (içinde yine `telemetry.telemetryLevel: off` önerilir, [issue #390](https://github.com/VSCodium/vscodium/issues/390)) |
| VS'nin aria trafiği | `browser.pipe.aria.microsoft.com` hosts'ta (A.6) — Wireshark'ta VS'nin ne gönderdiğini [HTTP Toolkit](https://github.com/HTTPToolkit/httptoolkit) ile birebir görebilirsin |

### A.10 Google / Chrome

```bat
reg add "HKLM\SOFTWARE\Policies\Google\Chrome" /v MetricsReportingEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Google\Chrome" /v UrlKeyedAnonymizedDataCollectionEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Google\Chrome" /v SearchSuggestEnabled /t REG_DWORD /d 0 /f
```

> SafeBrowsing'i kapatma — güvenlik. Kökten çözüm tarayıcı değişikliği: [ungoogled-chromium](https://github.com/ungoogled-software/ungoogled-chromium) (28.440 ★) veya Firefox + [arkenfox user.js](https://github.com/arkenfox/user.js) (Cantsee.md Bölüm 7). Google alan adlarının tamamı için: [no-google listesi](https://github.com/nickspaargaren/no-google).

### A.11 Defender / Windows Update / Aktivasyon — bilinçli trade-off'lar

| Bileşen | Ayar | Trade-off |
|---|---|---|
| Defender MAPS/örnek gönderimi | `HKLM\SOFTWARE\Policies\Microsoft\Windows Defender\Spynet` → `SpynetReporting=0`, `SubmitSamplesConsent=0` | **Bulut koruması zayıflar** — makul bir denge: yalnız `SubmitSamplesConsent=0` (dosya gönderme) yapıp bulut koruması açık kalsın |
| Windows Update otomatik yeniden başlatma | `HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate\AU` → `NoAutoRebootWithLoggedOnUsers=1` | Risk yok, konfor |
| WU tamamen kapatmak | [pause-windows-updates](https://github.com/Aetherinox/pause-windows-updates) (936 ★) ya da sürüm kilidi (`TargetReleaseVersion`) | **Güvenlik güncellemelerini de erteler** — elle yönetim disiplini şart |
| Aktivasyon sunucuları | **Asla bloklama** (A.6) | Lisans sorunları |

### A.12 Wireshark doğrulaması için ölçüm komutları

```bash
# 1) Tüm DNS sorgularını dök (hangi alan adları isteniyor?)
tshark -i 1 -Y "dns.flags.response==0" -T fields -e dns.qry.name | sort -u

# 2) Hangi süreç değil ama hangi IP'ye gidiyor (443 özet)
tshark -i 1 -f "tcp port 443" -T fields -e ip.dst | sort | uniq -c | sort -rn | head -30

# 3) Süreç haritası için (Wireshark göremez, bunlar görür):
#    - Portmaster / Sniffnet: gerçek zamanlı süreç↔bağlantı eşlemesi
#    - Sysmon + sysmon-config: Event ID 3 = her yeni bağlantı, süreç adıyla loglanır
```

Kalan her alan adını A.6 tablosuyla karşılaştır → listedeyse ve "Evet" ise hosts'a ekle → tekrar ölç. Döngü Bölüm E.3'te.

---

## 3. Bölüm B — Performans Katilleri Envanteri

Her satır: kazanç / risk / nasıl. Editli Windows'ların (Bölüm D) yaptıklarının çoğu bu tablodan gelir — ama **güvenlik trade-off'ları bilinçli seçilmeli**:

| Öğe | Nasıl kapatılır | Kazanç | Risk / güvenlik etkisi |
|---|---|---|---|
| **VBS + HVCI (Çekirdek yalıtımı)** | `HKLM\SYSTEM\CurrentControlSet\Control\DeviceGuard` → `EnableVirtualizationBasedSecurity=0`; HVCI senaryo anahtarı `...\Scenarios\HypervisorEnforcedCodeIntegrity\Enabled=0` | Oyunlarda %3-10 (CPU'ya göre) | **Sanallaştırma tabanlı güvenlik kalkanı kalkar** — Atlas bunu varsayılan kapatıyor ama anti-cheat (Riot/FACEIT) sorun çıkarabilir ([Atlas dokümanı](https://atlasos.net/docs/atlas-configuration/security)) |
| Spectre/Meltdown mitigasyonları | Atlas'ın `Mitigations` klasöründeki hazır scriptler (`Disable All Mitigations.cmd`) | IPC artışı (bazı CPU'larda belirgin) | **Saldırı yüzeyi büyür** — AMD Zen 4 gibi yeni işlemcilerde kazanç az, risk sabit (Atlas'ın uyarısıyla) |
| Fault Tolerant Heap | Atlas: `7. Security > Mitigations > Disable FTH.cmd` | Çöken uygulamalar için yapılan yavaşlatıcı takip kapanır | Yok denecek kadar az |
| **GameDVR / Xbox Game Bar kaydı** | `HKCU\System\GameConfigStore` → `GameDVR_Enabled=0` + `HKLM\SOFTWARE\Policies\Microsoft\Windows\GameDVR` → `AllowGameDVR=0` | Oyun FPS artışı | Game Bar kaydı gider |
| Widgets (Win11) | WebExperience APPX kaldır (A.5) + `HKCU\...\Explorer\Advanced` → `TaskbarDa=0` | RAM + arka plan ağ trafiği | Widget paneli gider |
| Şeffaflık/animasyonlar | `HKCU\...\Themes\Personalize` → `EnableTransparency=0`; Sysdm → En iyi performans (yazı yumuşatma kalsın) | UI akıcılığı | Görsellik |
| SysMain / WSearch | A.2 tablosu | SSD'de küçük kazanç; arama servisi CPU/IO | Arama yavaşlar |
| Arka plan UWP uygulamaları | `LetAppsRunInBackground=2` (A.4) | RAM/CPU/batarya | UWP push bildirimleri gecikir |
| OneDrive | APPX + kurulum kaldırma (`%SystemRoot%\SysWOW64\OneDriveSetup.exe /uninstall`) | Başlangıç + CPU + senkron trafiği | Dosya senkronu gider (kullanmıyorsan sorun yok) |
| Ayrılmış depolama (Reserved Storage) | Online: `dism /Online /Set-ReservedStorageState /State:Disabled`; Offline: `HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\ReserveManager` → `ShippedWithReserves=0` | ~7 GB disk | Güncellemeler geçici olarak daha çok yer ister |
| Hazırda bekleme | `powercfg /h off` | disk + RAM (hiberfil) | Hızlı başlatma gider |
| Güç planı | `powercfg -duplicatescheme e9a42b02-d5df-448d-aa00-03f14749eb61` (Ultimate Performance) | CPU park etmez | Laptoplarda pil |
| Defender tarama CPU sınırı | `Set-MpPreference -ScanAvgCPULoadRate 20` | Tarama sırasında takılma azalır | Tarama uzar |
| Zamanlayıcı çözünürlüğü / HPET / dynamic tick | İleri seviye — [FR33THY'nin eleştirisini](https://github.com/FR33THYFR33THY/Debunking-Custom-ISOS-And-Windows-Optimizations) okumadan dokunma | Belirsiz/küçük | **Sisteri kararsızlaştırabilir**; "ince ayar" efsanelerinin çoğu ölçülememiş |

> Prensip: **her tweak ölçülebilir olmalı.** FPS/CPU/latency testi yapıp kaydetmeden uygulanan performans ayarı dediktedir — editli Windows'lara güvenmemenin ana sebebi bu (FR33THY'nin argümanı).

---

## 4. Bölüm C — ISO'ya Offline Uygulama İş Akışı (komut komut)

Senin ISO'n üzerinde tam kontrol için elle DISM hattı (yönetici CMD/PowerShell, imajı yazacağın diskte en az 30 GB yer olsun):

```bat
:: C.1) ISO'nun içeriğini bir klasöre çıkar (7-Zip ya da: mount et + kopyala)
mkdir C:\WORK\ISO  &  mkdir C:\MNT
:: (ISO'yu mount edip içindekileri C:\WORK\ISO'ya kopyala)

:: C.2) install.wim'i bağla (DENETİM için /ReadOnly ekle; UYGULAMA için koyma)
dism /Mount-Wim /WimFile:C:\WORK\ISO\sources\install.wim /Index:1 /MountDir:C:\MNT

:: C.3) Kayıt defteri hive'larını yükle (offline düzenleme kapısı)
reg load HKLM\OFF_SW  C:\MNT\Windows\System32\config\SOFTWARE
reg load HKLM\OFF_SYS C:\MNT\Windows\System32\config\SYSTEM
reg load HKLM\OFF_DEF C:\MNT\Windows\System32\config\DEFAULT
reg load HKU\OFF_USR  C:\MNT\Users\Default\NTUSER.DAT
::  → A.4'teki tüm HKLM anahtarlarını HKLM\OFF_SW altına,
::     HKCU anahtarlarını HKU\OFF_USR altına YÖNLENDİREREK uygula
::     (ör: reg add "HKLM\OFF_SW\...\Policies\Microsoft\Windows\DataCollection" ...)

:: C.4) Servisleri kapat (A.2 listesi)
reg add "HKLM\OFF_SYS\ControlSet001\Services\DiagTrack" /v Start /t REG_DWORD /d 4 /f
reg add "HKLM\OFF_SYS\ControlSet001\Services\dmwappushservice" /v Start /t REG_DWORD /d 4 /f
::  (A.2 tablosundaki her servis için tekrarla)

:: C.5) APPX sağlanan paketleri kaldır (A.5 listesi)
dism /Image:C:\MNT /Get-ProvisionedAppxPackages > appx_listesi.txt
dism /Image:C:\MNT /Remove-ProvisionedAppxPackage /PackageName:Microsoft.549981C3F5F10_...

:: C.6) hosts dosyasına WSB spy listesini ekle
type C:\indirilen\spy.txt >> C:\MNT\Windows\System32\drivers\etc\hosts

:: C.7) Edge policy'leri offline (A.8 — HKLM\OFF_SW\Policies\Microsoft\Edge)

:: C.8) Zamanlanmış görevler: İki yol
::   a) Offline: C:\MNT\Windows\System32\Tasks\Microsoft\Windows\Customer Experience Improvement Program\*.xml sil
::      (tüm görev yolları A.3'te)
::   b) DAHA GÜVENLİ: offline dokunma; autounattend FirstLogonCommands ile
::      "schtasks /Change /TN ... /Disable" scriptini kurulumdan sonra çalıştır

:: C.9) autounattend.xml üret (yerel hesap + bölge + FirstLogonCommands)
::   → https://unattended.schneegans.de  (Arastirma.md Bölüm 9)
::   → ISO köküne at

:: C.10) Hive'ları boşalt, değişiklikleri işle, ISO'yu paketle
reg unload HKLM\OFF_SW   &  reg unload HKLM\OFF_SYS
reg unload HKLM\OFF_DEF  &  reg unload HKU\OFF_USR
dism /Unmount-Wim /MountDir:C:\MNT /Commit
:: Bootable ISO: ADK'nın oscdimg'si (Arastirma.md Bölüm 13) ya da NTLite/Winhance otomatik paketler
```

**Bu hattın hangi adımını hangi araç otomatikleştiriyor?**

| Adım | NTLite | Winhance (WIMUtil) | MSMG | tiny11builder | Elle (yukarıdaki) |
|---|---|---|---|---|---|
| Mount/unmount + commit | Otomatik | Otomatik | Otomatik | Otomatik | C.2/C.10 |
| Bileşen silme (WinSxS) | **En derin** | Kısmen | Derin | Sabit liste | C.5 + dism /Remove-Package |
| APPX sağlanan paketler | Var | Var | Var | Var | C.5 |
| Registry tweak | Var (preset) | Var | Var | Sınırlı | C.3-C.4 |
| hosts dosyası | Manuel | Manuel | Manuel | Hayır | C.6 |
| Edge/VS/Office özelleştirme | Preset ile | Kısmen | Kısmen | Hayır | C.7 |
| Zamanlanmış görevler | Var | Kısmen | Var | Hayır | C.8 |
| autounattend üretimi | Entegre | **Entegre** | Manuel | — | Schneegans |

> **SONUÇ:** Hiçbir araç "hosts + Edge policy + VS telemetri + görevler + APPX" paketinin tamamını tek seferde ISO'ya uygulamıyor. Bu boşluk, Bölüm F'deki projenin varlık sebebidir.

---

## 5. Bölüm D — Editli Windows'lar Ne Yapıyor? (Atlas / Revi / Tiny11 / AME / Ghost)

Senin sorularından biri: "Editli Windowslar neleri kapatıyor? Cortana ve gereksiz her şeyi kapatan var mı?" — Hepsi kaynaklarına bakılarak cevaplandı:

### D.1 Atlas OS — "oyuncu" playook'u ([atlasos.net](https://atlasos.net), [Atlas-OS/Atlas](https://github.com/Atlas-OS/Atlas), 22.478 ★)

Resmî dokümantasyondan ([installation FAQ](https://atlasos.net/docs/faq/installation), [security sayfası](https://atlasos.net/docs/atlas-configuration/security)) ve NTLite topluluğu listesinden:

- **Kaldırıyor:** gömülü uygulamalar, OneDrive, Windows telemetri bileşenleri; NTLite forum listesine göre ayrıca TPM, Storage Spaces, eMMC, RAID disk yapılandırmaları.
- **Kapalı getiriyor:** Smart App Control, Enhanced Phishing Protection, Find My Device, **VBS (varsayılan olarak — kurulumda kutu işaretli)**, Fault Tolerant Heap.
- **Seçimlik:** Defender (kurulumda soruyor; kalması öneriliyor), işlemci mitigasyonları (kapatınca AMD Zen 4 gibi yeni CPU'larda performans bile düşebiliyor — kendi uyarıları).
- **AÇIK tutuyor:** UAC ve Windows Firewall (güvenlik bilinçli tercih).
- **Kullanışlı detay:** Tüm değişiklikler `%windir%\AtlasDesktop` altındaki numaralı klasörlerde `.cmd` toggle'ları olarak durur — yani Atlas'ın yaptığı her şeyi **geri alabilirsin**. Bu, Bölüm E.1'deki denetim işini kolaylaştırır.
- Anticheat uyarısı: mitigasyon/VBS kapalıyken Riot Vanguard/FACEIT gibi sistemler reddedebilir (resmî dokümanda yazıyor).

### D.2 ReviOS — "temiz işçilik" ([revi.cc](https://revi.cc), [meetrevision/playbook](https://github.com/meetrevision/playbook), 2.154 ★)

- Resmî [özellik sayfası](https://revi.cc/docs/features): A.5'teki tam APPX tablosunu buradan aldık (Cortana dahil hepsi) — Edge ve OneDrive kullanıcı seçimine bırakılmış.
- Teknik iddialarının en önemlisi ([comparison sayfası](https://revi.cc/docs/comparison)): **"Unified-Telemetry-Client'ı ve SQMApi'yi WinSxS bileşen deposundan doğrudan söker, boot hatasına yol açmadan"** — yani sadece "kapatmıyor", dosya düzeyinde kaldırıyor. Bu, tweak scriptlerinin yapamayacağı bir derinlik.
- Kişiselleştirme: [revision-tool](https://github.com/meetrevision/revision-tool) (482 ★, 7 Ara 2026'da güncel) ile kurulum sonrası ayar.

### D.3 Tiny11 (ntdevlabs) — "hızlı budama"

[tiny11builder](https://github.com/ntdevlabs/tiny11builder) (22.843 ★): script/GUI ile resmî ISO'dan APPX bloat + hedefli sistem paketlerini söküp küçük ISO üretir. Cortana dahil APPX listesi A.5 ile örtüşür; derin WinSxS işi (Revi tarzı) sınırlıdır. Güncel ve bakımlı.

### D.4 AME (Ameliorated) — "gizlilik odaklı" ([Ameliorated-LLC](https://github.com/orgs/Ameliorated-LLC/repositories))

- [privacy_plus](https://github.com/Ameliorated-LLC/privacy_plus) (93 ★): **Windows 11 gizlilik playbook'u** — tam kaynak kodu açık, AME Wizard ile uygulanıyor. "Editli Windows ne yapıyor?" sorusunun en şeffaf cevabı: dosyayı aç, oku.
- [AME-10](https://github.com/Ameliorated-LLC/AME-10) (43 ★): Win10 sürümü.
- [trusted-uninstaller-cli](https://github.com/Ameliorated-LLC/trusted-uninstaller-cli) (373 ★): AME Wizard'ın "güvenilir kaldırıcı" çekirdeği; [ame-assassin](https://github.com/Ameliorated-LLC/ame-assassin) (10 ★): DISM'i atlayıp APPX söken özel araç. Kendi projende bu yaklaşım ilginç referans.

### D.5 Diğerleri

- **FSOS-X** ([fsosx.com](https://fsosx.com)): oyun odaklı playbook, Arastirma.md Bölüm 6'da detaylı; anticheat uyarısı kendileri yapıyor.
- **SynergyOS** ([Synergy-Tweaks/SynergyOS](https://github.com/Synergy-Tweaks/SynergyOS), 51 ★, bugün güncel) ve **ZyraOS** (3 ★): genç topluluk dağıtımları.
- **Ghost Spectre (SuperLite):** GitHub'da **resmî repo yok**, dağıtım üçüncü parti sitelerden. Kapalı kaynak olduğu için denetlenemez; topluluk uyarıları sürekli (Reddit/LTT/XDA/Gizchina taramalarında doğrulandı: backdoor/miner endişeleri, sürücü sorunları, lisans gri alanı). **Öneri: kullanma.** Aynı sonucu kendi ISO'n + bu dokümanla alabilirsin — üstelik denetlenebilir şekilde.

### D.6 Editli Windows'ların ORTAK EKSİKLERİ (senin fırsat alanın)

Hiçbiri — Atlas dahil — şunlara dokunmuyor:

1. **Tarayıcı katmanı** (Google ölçümleri, parmak izi) — Cantsee.md Bölüm 7
2. **Visual Studio / Office / .NET telemetrisi** — Bölüm A.9 (EXLOUD + VSCEIP)
3. **Donanım telemetrisi** (NVIDIA login/OTA/analiz) — Cantsee.md Bölüm 8
4. **DNS/ISP katmanı** (sorgular operatöre açık, DoH kaçakları) — Cantsee.md Bölüm 3-4
5. **Aynı ağdaki cihazlar** (LG TV, Xiaomi...) — Cantsee.md Bölüm 10
6. **Kalan zorunlu trafik** (NCSI, saat, CRL/OCSP, aktivasyon) — bilinçli bırakılmalı (A.6)
7. **Kanıt yok:** hiçbiri Wireshark raporu yayımlamıyor — "kestik" iddiası ölçüsüz.

---

## 6. Bölüm E — Denetim (Audit): Editli ISO'yu Görme, Değiştirme ve Kalanı Kapatma

Senin ana sorunuz: "Editli Windowsları Arastirma.md'deki repolar görebilir ve değiştirebilir mi? Editlinin yapamadıklarını algılayıp kapatabilir mi?" — **Evet; iş üç aşamalı iş akışı:**

### E.1 Aşama 1 — Editli ISO'da ne değişmiş? (offline forensik)

**Yol a — Kaynak oku (en hızlı):** Atlas, Revi, AME playbook'ları açık kaynak. Editli ISO'n kiminse, o projenin repo'sunda ne yaptığı yazıyor. 5 dakikada biter.

**Yol b — İmajı diff'le (herhangi bir ISO için, kaynak kapalı olsa bile):**

```powershell
# 1) Editli ISO'nun install.wim'ini ReadOnly mount et (Bölüm C.2, /ReadOnly)
dism /Mount-Wim /WimFile:editli\sources\install.wim /Index:1 /MountDir:C:\MNT_EDIT /ReadOnly

# 2) Paket envanteri → vanilla ile karşılaştır
dism /Image:C:\MNT_EDIT /Get-Packages > editli_paketler.txt
dism /Image:C:\MNT_VANILLA /Get-Packages > vanilla_paketler.txt
Compare-Object (gc editli_paketler.txt) (gc vanilla_paketler.txt)   # ya da WinMerge

# 3) Özellik envanteri
dism /Image:C:\MNT_EDIT /Get-Features > editli_ozellikler.txt

# 4) APPX envanteri (hangi uygulamalar sökülmüş?)
Get-AppxProvisionedPackage -Path C:\MNT_EDIT | Select PackageName > editli_appx.txt

# 5) Kayıt defteri diff (asıl define burada)
reg load HKLM\OFF_EDIT C:\MNT_EDIT\Windows\System32\config\SOFTWARE
reg export HKLM\OFF_EDIT editli_SOFTWARE.reg /y
reg unload HKLM\OFF_EDIT
# → vanilla dökümle karşılaştır:
#   a) WinMerge (reg dosyaları metindir, satır satır diff)
#   b) AndrewRathbun/VanillaWindowsRegistryHives — vanilla Windows'un HAZIR root dökümü (baseline beklemez)
#   c) gersonkurz/regdiff — iki .reg dosyasını karşılaştıran taşınabilir CLI

# 6) Servis durumları: HKLM\OFF_SYS\ControlSet001\Services\*\Start değerlerini dök, karşılaştır
# 7) Zamanlanmış görevler: C:\MNT_EDIT\Windows\System32\Tasks ağacını vanilla ile klasör diff'i
# 8) hosts dosyası: C:\MNT_EDIT\Windows\System32\drivers\etc\hosts — editli ISO'lara bakmaya değer
# 9) WIM'i mount etmeden içinde gezmek istersen: CodingWonders/WIM-Explorer (50 ★)
```

**Yol c — Hazır araçlarla görsel denetim:** NTLite / MSMG / Dism++ / DISMTools herhangi bir (editli dahil) ISO'yu açıp bileşen listesini gösterir — "hangi paketler yok" sorusuna GUI cevabı. (NTLite "kendi yaptığı" değişiklikleri etiketler; yabancı değişiklikler için yol b'deki diff gerekir.)

**Canlı sistemde değişim yakalama:** [bitranox/sysdelta](https://github.com/bitranox/sysdelta) (72 ★) — kurulumdan sonra ne değişti diye CSV izler; [Regshot](https://github.com/Seabreg/Regshot) (560 ★) — klasik anlık görüntü diff'i.

### E.2 Aşama 2 — Ne kalmış? (canlı ölçüm, senin Wireshark yöntemin)

1. **Wireshark/tshark** ile alan adı dökümü (A.12 komutları) — kurulumdan hemen sonra, hiçbir şey açmadan 10 dakika dinleme.
2. **Sniffnet** (43.667 ★) — aynı işi gerçek zamanlı görsel; "hangi süreç, hangi hedef, ne kadar bayt".
3. **HTTP Toolkit** — Edge ve VS'nin HTTPS içinde ne gönderdiğini okunur hâlde gösterir.
4. **WindowsSpyBlocker dev modu** — pcap dosyanı verip telemetri bağlantılarını etiketler.
5. **Sysmon + [sysmon-config](https://github.com/SwiftOnSecurity/sysmon-config)** — kalıcı süreç↔ağ günlüğü (Event ID 3); hangi EXE nereye bağlandı, sonsuza kadar logda.
6. **O&O ShutUp10++** — 100+ gizlilik anahtarını tara; kırmızı görünen = editli ISO'nun kaçırdığı.

### E.3 Aşama 3 — Kalanı kapatma döngüsü (ölç → kapat → doğrula)

```text
1. tshark ile kalan alan adı listesini çıkar
2. Her alan adını A.6 tablosuyla sınıflandır:
   - "Evet blokla" kümesinde → hosts'a ekle (WSB spy/extra listelerinden)
   - Beyaz liste (login/activation/time/CRL) → dokunma
   - Bilinmeyen → HTTP Toolkit ile içeriğine bak, karar ver
3. Süreç bazlı kalanlar için: Portmaster/simplewall'da o uygulamaya giden kural ekle
4. Tekrar 10 dk dinleme → delta raporu → kalan sıfırlanana dek tekrar
5. sysdelta ile 1 hafta izle: Windows geri açmış mı? (özellikle büyük güncellemelerden sonra tekrar et)
```

> Bu döngünün otomatik hâli Bölüm F'deki projenin `verify.psm1` modülüdür — GitHub'da bunu bütün olarak yapan bir repo **yok** (taramadaki 3.063 repo içinde de yok).

---

## 7. Bölüm F — Tek Proje Mimarisi: "Hepsini Birleştirelim mi?"

### F.1 Karar

| Seçenek | Hüküm | Neden |
|---|---|---|
| 20+ reponun **kodunu** tek projeye gömmek | YANLIŞ | Diller karışık (PS/C#/Go/Rust/Python); GPL-3.0 bulaşıcı; her Windows güncellemesinde 20 projeyi takip etmek imkânsız; tweak'ler birbirini ezer (biri kapatır, biri açar) |
| **Orkestratör** proje + her iş için en iyi reponun **algoritmasını/presetini** modül olarak almak | DOĞRU | Bakım tek yerde; lisans temiz; her modül idempotent ve geri alınabilir olur; Cantsee/DEV envanteri zaten veri modelini veriyor |

### F.2 Önerilen mimari — "Gorunmez" (çalışma adı; PowerhShell 5.1/7, tek repo, 6 modül)

```text
gorunmez/
├─ 0.core/          → ortak yardımcılar (log, yedek/geri alma, hive mount, WIM mount)
├─ 1.image-audit/   → EDİTLİ ISO DENEtİMİ (E.1'in otomasyonu)
│     mount → paket/feature/appx/reg/tasks/hosts dökümü → VanillaWindowsRegistryHives
│     ve vanilla imajla diff → Markdown+HTML rapor ("bu ISO'da X eksik, Y değişmiş, Z açık kalmış")
├─ 2.telemetry-kill/→ A.1-A.12'nin modül modül uygulanması (offline hive + canlı)
│     her anahtar için: uygula + durum kaydet + geri al fonksiyonu (Sophia'nın yapısı referans)
├─ 3.perf-toggle/   → Bölüm B tablosu; her tweak risk etiketli (güvenli/uyarı/ileri)
│     Atlas'ın toggle .cmd konsepti + FR33THY'nin ölçüm disiplini
├─ 4.net-shield/    → WSB spy/extra/update listelerinden üretim:
│     hosts dosyası + New-NetFirewallRule kuralları + simplewall XML + AdGuard Home aboneliği
├─ 5.verify/        → E.3 döngüsü: tshark dök → beyaz liste karşılaştır → kalanları sınıfla → rapor
└─ 6.report/        → hepsini birleştiren tek rapor: "ISO öncesi/sonrası, kalan trafik, kanıt pcap'leri"
```

### F.3 Hangi repodan hangi algoritma? (gap analiziyle)

| Modül | Referans repo | Ne alınır? | Lisans etkisi |
|---|---|---|---|
| image-audit | VanillaWindowsRegistryHives (53 ★) + DISM cmdlet'leri + WinMerge | Baseline veri + diff algoritması | MIT/Genel — temiz |
| image-audit | CodingWonders/WIM-Explorer + DISMTools (1.593 ★) | WIM gezinme/döküm mantığı | GPL-3.0 — türev GPL olur |
| telemetry-kill | farag2/Sophia-Script (10.013 ★) | Fonksiyon başına bir tweak + geri alma deseni | MIT — temiz |
| telemetry-kill | Ameliorated-LLC/privacy_plus (93 ★) | Playbook biçimi (insan-okur JSON/PS) | — |
| telemetry-kill | EXLOUD VS/Office araçları (35+31 ★) | VS/Office telemetri anahtar setleri | MIT — temiz |
| perf-toggle | Atlas-OS/Atlas (22.478 ★) | Toggle konsepti + FTH/VBS/mitigasyon scriptleri | **GPL-3.0** — modül GPL |
| perf-toggle | FR33THY/Debunking-Custom-ISOS | "Ölçmeden tweak yok" disiplini | — |
| net-shield | crazy-max/WindowsSpyBlocker (5.243 ★) | Liste formatları (hosts/fw/simplewall/dnscrypt) | MIT — temiz |
| net-shield | hagezi/dns-blocklists (29.512 ★) | DNS listesi aboneliği | GPL — veri, atıfla kullanılır |
| verify | Wireshark/tshark + WSB dev parser | Alan adı çıkarımı + telemetri sınıflandırma | tshark çıktısı serbest |
| verify | sysdelta (72 ★) | Regresyon (geri açılma) tespiti | MIT — temiz |
| Edge katmanı | rcmaehl/MSEdgeRedirect (5.959 ★) + Edge policy seti | Edge davranış kalıpları | LGPL — bağımsız çalışır |

**GitHub'da olmayan, projeye sıfırdan yazılacak parçalar (katma değer):** (1) ISO diff motorunun bütünleşik hâli, (2) tshark çıktısını beyaz listeyle eşleyip kalan telemetriyi sınıflandıran verify katmanı, (3) A.1-A.12 + hosts + Edge/VS'yi TEK offline ISO'ya uygulayan birleşik applier. Taramada (3.063 repo) bu üçü bir arada yok — bizim proje tam bu üçüne yaslanıyor.

### F.4 MVP yol haritası

| Sürüm | Kapsam | Zorluk |
|---|---|---|
| v0.1 | `image-audit`: herhangi bir ISO'yu (editli dahil) mount edip Markdown denetim raporu üret | Düşük — E.1 komutlarının paketlenmesi; **ilk değer budur** |
| v0.2 | `telemetry-kill` (canlı mod) + durum yedeği/geri alma | Orta |
| v0.3 | `telemetry-kill` offline (hive yönlendirme, Bölüm C) + autounattend enjekte etme | Orta-yüksek |
| v0.4 | `net-shield` (liste üretimi) | Düşük |
| v0.5 | `verify` (tshark döngüsü) + `report` birleşimi; sonra dilerse AME Wizard playbook paketi ya da WinUI GUI | Orta |

### F.5 Çalıştırma ortamı notu

Bu sandbox'ta ISO build yapılamaz (4 GB RAM / 10 dk süre limiti — ilk konuşmamızda ölçtük). Ama: **v0.1 audit scripti hafiftir** (mount + metin dökümü), sandbox'ta bile test edilebilir; ISO build gerektiğinde GitHub Actions builder'ları (Arastirma.md Bölüm 17'deki kelexine/danielmaude28/marcinmajsc hatları) bulutta çalıştırır. Asıl hedef ortam: senin kendi PC'n.

---

## 8. Kaynaklar

**Resmî Microsoft dokümanları:** [Tanılama verisi yapılandırması](https://learn.microsoft.com/en-us/windows/privacy/configure-windows-diagnostic-data-in-your-organization) · [Edge kurumsal gizlilik](https://learn.microsoft.com/en-us/deployedge/microsoft-edge-enterprise-privacy-settings) · [Edge policy listesi](https://learn.microsoft.com/en-us/deployedge/microsoft-edge-policies) · [VSCEIP](https://learn.microsoft.com/en-us/visualstudio/ide/visual-studio-experience-improvement-program?view=visualstudio) · [Recall yönetimi](https://learn.microsoft.com/en-us/windows/client-management/manage-recall) · [Policy CSP - WindowsAI](https://learn.microsoft.com/en-us/windows/client-management/mdm/policy-csp-windowsai) · [Sysinternals Autoruns](https://learn.microsoft.com/sysinternals/downloads/autoruns)

**Editli Windows dokümantasyonları:** [Atlas — Installation FAQ](https://atlasos.net/docs/faq/installation) · [Atlas — Security](https://atlasos.net/docs/atlas-configuration/security) · [ReviOS — Features Overview](https://revi.cc/docs/features) · [ReviOS — Comparison](https://revi.cc/docs/comparison) · [NTLite forum — Atlas preset bileşen listesi](https://ntlite.com/community/threads/how-to-keep-windows-defender-atlas-os-preset.2983)

**Kritik repolar:** [Atlas-OS/Atlas](https://github.com/Atlas-OS/Atlas) · [meetrevision/playbook](https://github.com/meetrevision/playbook) · [Ameliorated-LLC/privacy_plus](https://github.com/Ameliorated-LLC/privacy_plus) · [ntdevlabs/tiny11builder](https://github.com/ntdevlabs/tiny11builder) · [farag2/Sophia-Script-for-Windows](https://github.com/farag2/Sophia-Script-for-Windows) · [memstechtips/winhance](https://github.com/memstechtips/winhance) · [crazy-max/WindowsSpyBlocker](https://github.com/crazy-max/WindowsSpyBlocker) · [Raphire/Win11Debloat](https://github.com/Raphire/Win11Debloat) · [EXLOUD/Visual-Studio-Telemetry-Disable-Tool](https://github.com/EXLOUD/Visual-Studio-Telemetry-Disable-Tool) · [AndrewRathbun/VanillaWindowsRegistryHives](https://github.com/AndrewRathbun/VanillaWindowsRegistryHives) · [FR33THYFR33THY/Debunking-Custom-ISOS-And-Windows-Optimizations](https://github.com/FR33THYFR33THY/Debunking-Custom-ISOS-And-Windows-Optimizations)

**Ham engel listeleri (indirildi):** [WSB spy — 347 alan adı](https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/spy.txt) · [WSB extra — 400](https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/extra.txt) · [WSB update — 539](https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/update.txt)

**KapatılMAyacaklar (beyaz liste) gerekçesi:** login/aktivasyon/saat/sertifika uçları — A.6 tablosu.

---

*7 Aralık 2026'da derlendi. Kayıt defteri anahtarları Sophia Script, WindowsSpyBlocker, Atlas/Revi playbook'ları ve resmî Microsoft dokümanlarının kesişiminden alınmıştır; hiçbir anahtar "duyuma" dayanmaz. İlk denemeden önce mutlaka geri alma planı yap (reg export yedeği + sistem geri yükleme noktası).*
