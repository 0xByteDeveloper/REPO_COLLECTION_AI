# IWX BLOCKLIST — Tam Detaylı Engelleme Listesi

> **Amaç (kullanıcının cümlesi):** "Windows'tan, Microsoft'tan, Google'dan, Visual Studio'dan,
> Edge'den — Wireshark'ta gördüğüm TCP/HTTP/TLS dahil her şeyden — giden veriyi kes;
> arka planı, mikrofonu, performansı yiyen her şeyi kapat; bir daha açılmayacak şekilde kilitle."
>
> Bu doküman o listenin TAMAMIdır. Makine-okur hali: `isowx/data/*.json`.
> Alan adlarının tam dökümü: [BLOCKLIST_ALANADLARI.md](BLOCKLIST_ALANADLARI.md) (1.284 + 28 girdi).

---

## İçindekiler

1. [Katman haritası — Wireshark'ta ne görüyorsan burada](#1-katman-haritası)
2. [Katman 1 — Servisler (38)](#2-katman-1--servisler)
3. [Katman 2 — Zamanlanmış görevler (27)](#3-katman-2--zamanlanmış-görevler)
4. [Katman 3 — Kayıt defteri politika matrisi (92)](#4-katman-3--kayıt-defteri-politika-matrisi)
5. [Katman 4 — Alan adları: hosts + DNS (1.284 + 28)](#5-katman-4--alan-adları)
6. [Katman 5 — Güvenlik duvarı (giden trafik)](#6-katman-5--güvenlik-duvarı)
7. [Katman 6 — Windows Update tam kilidi](#7-katman-6--windows-update-tam-kilidi)
8. [Katman 7 — 3. parti: NVIDIA / VS / Office / Edge / Chrome](#8-katman-7--3-parti)
9. [Kalıcı kilit (kill switch): bir daha açılmasın](#9-kalıcı-kilit-kill-switch)
10. [Performans: editli Windows'ların sırları, dürüst tablo](#10-performans)
11. [AppX söküm listesi (41 + 6 korunan)](#11-appx-söküm-listesi)
12. [Doğrulama: Wireshark ile kanıtlama](#12-doğrulama)
13. [Geri alma](#13-geri-alma)

---

## 1. Katman haritası

Wireshark'ta gördüğün **her paket** şu 7 katmandan birinden çıkar. Tek katman kapatmak yetmez;
hepsi kapalıysa ancak o zaman "bağlantı yok" görürsün:

```
[Windows]      DiagTrack, CEIP, Watson, Reklam Kimliği, Recall   → katman 1-2-3
[Microsoft]    Edge, Office, VS, .NET, Xbox, Store               → katman 3-7-8
[Update]       wuauserv/UsoSvc/WaaSMedic + 538 uç nokta          → katman 6
[Google]       Chrome ölçümleri, Analytics, güncelleme           → katman 5-8
[Donanım]      NVIDIA telemetri servisi/görevleri                → katman 1-2-7
[Ağ]           DNS sorguları (operatör görür), sabit IP tünelleri → katman 5-6
[Bulut/ISP]    Yönlendiricide çözülen her DNS (hosts'a takılmaz) → yönlendirici katmanı*
```
\* Yönlendirici katmanı Windows dışıdır: Pi-hole / AdGuard Home kur (Cantsee.md Bölüm 3-4).

---

## 2. Katman 1 — Servisler

Komut (canlı): `sc config "<ad>" start= disabled` · Offline: `HKLM\SYSTEM\ControlSet001\Services\<ad>\Start=4`
Kalıcı kilit için: [Bölüm 9](#9-kalıcı-kilit-kill-switch).

| Servis | Ne yapar | Tier | Kapatınca |
|---|---|---|---|
| DiagTrack | Telemetrinin kalbi; tüm olayları Microsoft'a yollar | safe | Hiçbir şey |
| dmwappushservice | Cihaz yönetimi (MDM) push kanalı | safe | MDM kullanmıyorsan hiçbir şey |
| WerSvc | Kilitlenme raporlarını gönderir | safe | "Sorun bildir" gider |
| MapsBroker | Harita güncellemeleri | safe | Haritalar güncellenmez |
| RemoteRegistry | Uzaktan kayıt defteri erişimi | safe | Güvenlik KAZANIRSIN |
| RetailDemo | Mağaza demo modu | safe | Hiçbir şey |
| Fax | Faks | safe | Faks gider |
| WMPNetworkSvc | Medya paylaşımı (eski) | safe | Ev paylaşımı gider |
| SEMgrSvc | NFC ödeme | safe | NFC ödeme gider |
| WalletService | Cüzdan | safe | Hiçbir şey |
| WpcMonSvc | Aile güvenliği izleme | safe | Aile ayarları gider |
| SharedAccess | İnternet paylaşımı (ICS) | safe | ICS gider |
| lfsvc | Konum servisi | aggressive | Konum uygulamaları çalışmaz |
| PhoneSvc | Telefon altyapısı | aggressive | Phone Link kapanır |
| CDPUserSvc_* | Cihazlar arası telemetri (şablonlu) | aggressive | Nearby Share/Phone Link |
| OneSyncSvc_* | Posta/kişi eşitleme (şablonlu) | aggressive | UWP postası eşitlemez |
| UserDataSvc_* | Veri erişim aracısı (şablonlu) | aggressive | Bazı UWP etkilenir |
| UnistoreSvc_* | Veri deposu (şablonlu) | aggressive | Bazı UWP etkilenir |
| PimIndexMaintenanceSvc_* | Kişi indeksleme (şablonlu) | aggressive | Kişi arama yavaşlar |
| DPS | Tanılama politikası | aggressive | Sorun gidericiler çalışmaz |
| WdiServiceHost / WdiSystemHost | Tanılama yürütücüleri | aggressive | Sorun gidericiler çalışmaz |
| XblAuthManager / XboxGipSvc / XboxNetApiSvc / XblGameSave | Xbox bulut/kimlik | aggressive | Game Pass bulut kaydı bozulur |
| GamingServices | Mağaza oyun altyapısı | aggressive | Mağaza oyunları bozulur |
| SysMain | Ön yükleme (SSD'de anlamsız) | perf | İlk açılış yavaşlar |
| WSearch | Arama indeksleme | perf | Dosya araması gider |
| WbioSrvc | Parmak izi/yüz | choice | Windows Hello gider |
| Spooler | Yazdırma (güvenlik riski de taşır) | choice | YAZDIRMA GİDER |
| SCardSvr | Akıllı kart | choice | e-İmza kullanılmaz |
| TrkWks | Kısayol takibi | choice | Pratik etki yok |
| NvTelemetry | NVIDIA telemetri konteyneri | safe | Sürücü çalışır, telemetri gider |
| wuauserv / UsoSvc / WaaSMedicSvc / DoSvc | Update zinciri | update | [Bölüm 6](#7-katman-6--windows-update-tam-kilidi) |

Tam liste + risk notları: `python3 -m isowx list services`

---

## 3. Katman 2 — Zamanlanmış görevler

Komut: `Unregister-ScheduledTask -TaskName "<ad>" -TaskPath "<yol>" -Confirm:$false`
(tam satırlar `IWX-Apply.ps1` içinde hazır gelir)

| Görev | Amaç | Tier |
|---|---|---|
| \Microsoft\Windows\Application Experience\Microsoft Compatibility Appraaiser | Program kullanım telemetrisi | safe |
| \Microsoft\Windows\Application Experience\ProgramDataUpdater | Uyumluluk verisi yükleme | safe |
| \Microsoft\Windows\Application Experience\StartupAppTask | Başlangıç telemetrisi | safe |
| \Microsoft\Windows\Application Experience\PcaPatchDbTask | Uyumluluk DB güncelleme | safe |
| \Microsoft\Windows\Autochk\Proxy | CEIP proxy | safe |
| \Microsoft\Windows\Customer Experience Improvement Program\Consolidator | CEIP yükleme | safe |
| \Microsoft\Windows\Customer Experience Improvement Program\UsbCeip | USB kullanım telemetrisi | safe |
| \Microsoft\Windows\DiskDiagnostic\...DataCollector | Disk telemetrisi | safe |
| \Microsoft\Windows\Feedback\Siuf\DmClient / DmClientOnScenario | Geri bildirim istemcisi | safe |
| \Microsoft\Windows\Windows Error Reporting\QueueReporting | Hata raporu kuyruğu | safe |
| \Microsoft\Windows\NetTrace\GatherNetworkInfo | Ağ bilgi toplama | safe |
| \Microsoft\Windows\Device Information\Device / Device User | Cihaz telemetrisi | safe |
| \Microsoft\Windows\PushToInstall\LoginCheck / Registration | Telefondan uzaktan kurulum | safe |
| \Microsoft\Windows\Maps\MapsUpdateTask / MapsToastTask | Harita güncelleme/bildirim | safe |
| \Microsoft\Windows\WindowsUpdate\Automatic App Update | Mağaza otomatik güncelleme | safe |
| \Microsoft\Windows\Maintenance\WinSAT | Sistem değerlendirme | aggressive |
| \Microsoft\Windows\FileHistory\... | Dosya geçmişi bakımı | choice |
| \Microsoft\Office\Office ClickToRun Service Monitor | Office güncelleme izleyici | aggressive |
| MicrosoftEdgeUpdateTaskMachineCore / Default | Edge arka plan güncelleyici | aggressive |
| \NvTmMon_* / \NvTmRep_* / \NvTmRepOnLogon_* | NVIDIA telemetri görevleri | safe |

Tam liste: `python3 -m isowx list tasks`

---

## 4. Katman 3 — Kayıt defteri politika matrisi

92 politikanın tamamı: `python3 -m isowx list registry` · .reg dosyası: `isowx gen powershell` çıktısındaki
`IWX-Harden.reg` ya da `isowx apply/harden.py > reg_file`.

Gruplar halinde özet (hepsi DWORD):

**Tanılama çekirdeği (6):** `DataCollection\AllowTelemetry=0` (+ ayna yolu), `AllowDeviceNameInTelemetry=0`,
`DisableOneSettingsDownloads=1`, `DoNotShowFeedbackNotifications=1`, `TailoredExperiencesWithDiagnosticDataEnabled=0` (+politika dayatması)
> Not: `AllowTelemetry=0` (Security) Pro/Home'da fiilen Basic'e düşer — kalancısını servis+hosts keser.

**Reklam kimliği + öneriler (18):** `AdvertisingInfo\Enabled=0`, CloudContent 5 anahtarı,
ContentDeliveryManager 12 anahtarı (SilentInstalledApps, PreInstalledApps, OEM, SoftLanding,
SystemPaneSuggestions, SubscribedContent-310093/338387/338388/338389/338393/353694/353696...)

**Arama/Cortana/Bing (7):** `BingSearchEnabled=0`, `CortanaConsent=0`, `AllowCortana=0`,
`DisableWebSearch=1`, `AllowCloudSearch=0`, `ConnectedSearchUseWeb=0`, `AllowSearchToUseLocation=0`

**Etkinlik geçmişi (3):** `EnableActivityFeed=0`, `PublishUserActivities=0`, `UploadUserActivities=0`

**Uygulama izinleri — GLOBAL RED (8):** AppPrivacy altında `LetAppsAccessLocation/Microphone/Camera/
AccountInfo/Contacts/Calendar/TrustedDevices/RunInBackground = 2` — **mikrofon RED kullanıcının özel isteği**

**Girdi/el yazısı/konuşma (8):** InputPersonalization 4 anahtarı, `OnlineSpeechPrivacy\HasAccepted=0`, el yazısı 2

**CEIP/WER/DO (3):** `CEIPEnable=0`, WER `Disabled=1`, `DODownloadMode=0` (P2P upload yok)

**Geri bildirim (1) + Defender Spynet (2, tercihe bağlı):** `NumberOfSIUFInPeriod=0`,
`SpynetReporting=0`, `SubmitSamplesConsent=0` *(güvenlik etkisi: docs/GUVENLIK_UYARILARI.md)*

**Windows 11 (5):** `DisableAIDataAnalysis=1` (Recall), Copilot 3 anahtarı, `AllowNewsAndInterests=0` (Widget)

**Performans (5):** GameDVR 3 anahtarı, `GlobalUserDisabled=1` (arka plan), `HiberbootEnabled=0` (tercih)

**EXTREME — bilinçli güvenlik kaybı (2):** `EnableVirtualizationBasedSecurity=0`, HVCI `Enabled=0`
*(Atlas'ın FPS kazancı buradan gelir; riski de buradadır)*

**Update kilidi (3):** `NoAutoUpdate=1`, `DoNotConnectToWindowsUpdateInternetLocations=1`, `ExcludeWUDriversInQualityUpdate=1`

---

## 5. Katman 4 — Alan adları

| Liste | Adet | Ne için | Uygula |
|---|---|---|---|
| spy | **347** | Microsoft telemetri/izleme uçları | hosts'ta `0.0.0.0` |
| extra | **399** | Ek Microsoft uçları (Office/OneDrive/bulut) | hosts'ta `0.0.0.0` |
| update | **538** | Windows Update uçları | **yalnız maximum** profili |
| thirdparty | **28** | NVIDIA/VS/Office/Edge/Google (risk etiketli) | hosts + `--include-caution` ile riskliler |

```bash
python3 -m isowx gen hosts --scope spy,extra,thirdparty -o hosts
python3 -m isowx gen hosts --scope spy,extra,thirdparty,update -o hosts-max   # update kilidi de
```

**Wireshark'ta gördüğün tipik adlar ve hangi listedeler:** `vortex.data.microsoft.com`,
`settings-win.data.microsoft.com`, `watson.telemetry.microsoft.com`, `self-events.data.microsoft.com`
(spy) · `browser.pipe.aria.microsoft.com` (spy; Edge+Office Aria) · `ocsp.digicert.com`hayır—
sertifika kontrolü normaldir, engelleme. Tam döküm: [BLOCKLIST_ALANADLARI.md](BLOCKLIST_ALANADLARI.md).

> **hosts tek başına yetmez mi?** Hayır: (a) sabit IP'ye giden trafik hosts'u atlar → güvenlik
> duvarı kuralları gerekir (Bölüm 6); (b) DNS sorgusu hâlâ yönlendiriciye gider → Pi-hole/AdGuard Home
> (Cantsee.md); (c) DoH (DNS-over-HTTPS) kullanan tarayıcı hosts'u es geçebilir → tarayıcıda
> "Güvenli DNS" ayarını kapat.

---

## 6. Katman 5 — Güvenlik duvarı

`isowx gen firewall -o firewall.ps1` iki tür kural üretir:

1. **Telemetri ikililerine giden YASAK** (en kesin yöntem):
   `CompatTelRunner.exe`, `DeviceCensus.exe`, `wsqmcons.exe`, `NvTelemetry*.exe`
   (Edge ikilisi varsayılan yasaklanmaz — tarayıcı lazım; `--include-edge` ile tam kilit)
2. **WindowsSpyBlocker yaklaşımı:** alan adlarını `Resolve-DnsName` ile IP'ye çevirip
   giden IP kuralları kurar (IP'ler değişebilir → ayda bir yeniden çalıştır)

Ayrıca (elle, önerilen): svchost'un **139 (NetBIOS) ve 5353/5355 (mDNS/LLMNR)** çıkışlarını
kurumsal olmayan ağda kapat — Wireshark'taki "sayısız broadcast" trafiğinin kaynağı budur.

---

## 7. Katman 6 — Windows Update tam kilidi

**Kullanıcının gerekçesi:** update paketleri yeni telemetri bileşenleri taşır ("yer hazırlar"),
istemediğin özellikleri zorla kurar. **Karşı risk:** gerçek güvenlik açıkları da yamanmaz.
İki mod sunuyoruz — karar senin:

**Mod A — Tam kilitleme (`maximum` profili):**
1. Servisler: `wuauserv`, `UsoSvc`, `DoSvc` → disabled + `WaaSMedicSvc` → **ACL kalıcı kilit**
   (Medic servisi update'i "onarmak" için geri açar; ACL ile geri açamaz)
2. Görevler: `\Microsoft\Windows\WindowsUpdate\`, `\UpdateOrchestrator\`, `\WaaSMedic\` → devre dışı
3. Politikalar: `NoAutoUpdate=1`, `DoNotConnectToWindowsUpdateInternetLocations=1`, `ExcludeWUDriversInQualityUpdate=1`
4. Ağ: 538 update alan adı hosts + güvenlik duvarı
5. Sürücü zorlaması: cihaz yüklemesinde "Windows Update'ten sürücü getirme" kapatılır

**Mod B — Güvenlik-öncelikli (önerilen denge):** yalnız `safe`+`aggressive` profilleri +
`ExcludeWUDriversInQualityUpdate=1` + `DODownloadMode=0`. Güvenlik yaması gelir, telemetri katmanları
kapalı kalır, sürücü zorlaması olmaz. Bunu seçmek için update bloklarını atla, kalanı uygula.

---

## 8. Katman 7 — 3. parti

**NVIDIA (editli Windows'ların hiçbiri kapatmaz):**
- Servis: NvTelemetry → kapat · Görevler: NvTmMon/NvTmRep/NvTmRepOnLogon → sil
- hosts: `telemetry.gfe.nvidia.com`, `gfwsl.geforce.com`, `assets.nvidiagrid.net` (safe)
- En temiz yol: kurulumda **yalnız sürücü + PhysX** kur, GeForce Experience'ı hiç kurma

**Visual Studio / .NET:** `SQM Client\OptIn=0` (politika) + VSCommon 16.0/17.0 SQM +
hosts: `vortex.data.microsoft.com`, `watson.telemetry.microsoft.com` (safe);
`dc.services.visualstudio.com`, `mobile.events.data.microsoft.com`, `in.appcenter.ms` (caution —
kendi App Insights debug'ın bozulur)

**Office:** `clienttelemetry\DisableTelemetry=1`, `SendTelemetry=3`, `osm\EnableLogging=0` +
hosts: `self-events.data.microsoft.com`, `browser.pipe.aria.microsoft.com` (safe),
`officeclient.microsoft.com` (caution — açılış zaman aşımı bekleyebilir)

**Edge:** 9 politika (DiagnosticData=0, Personalization, ShoppingAssistant, BackgroundMode,
StartupBoost, Sidebar...) + hosts: `browser.events.data.msn.com` (safe).
**ASLA engelleme:** login.live.com, aadcdn.com — hesap açışı bozulur.

**Chrome/Google:** 6 politika + hosts: Analytics/DoubleClick (safe);
`clients4.google.com`, `update.googleapis.com` (caution — Chrome'un güvenlik güncellemesi;
elle indirmeyi alışkanlık yap), `safebrowsing.googleapis.com` (caution — phishing koruması)

---

## 9. Kalıcı kilit (kill switch)

İstek: "bir daha açılmayacak şekilde". Yöntem (IWX-Apply.ps1 `--permanent`):

```powershell
# 1) normal kapatma
sc.exe config "DiagTrack" start= disabled
# 2) ACL DENY: anahtar Everyone'e kapalı → Windows bile geri açamaz
$acl = Get-Acl "HKLM:\SYSTEM\CurrentControlSet\Services\DiagTrack"
$rule = New-Object System.Security.AccessControl.RegistryAccessRule(
    "Everyone","FullControl","Deny")
$acl.ResetAccessRule($rule); Set-Acl "HKLM:\...Services\DiagTrack" $acl
```

Neden gerekli: Windows Update ve WaaSMedicSvc kapatılan servisleri sessizce **geri açabilir**.
ACL DENY bunu imkânsızlaştırır. **Geri alma** (bilerek): deny kuralını kaldır → `sc config ... start= auto`.

WaaSMedicSvc **korumalı** servistir; `sc config` "access denied" verebilir → ACL yöntemi ve
`IWX-KillService "WaaSMedicSvc" $true` bu duruma karşı tasarlandı.

---

## 10. Performans

Editli Windows'ların (Atlas/Revi/FSOS) performans "sırları" — dürüst tablo:

| Teknik | Kazanç | Risk |
|---|---|---|
| Arka plan uygulamaları kapatma (`LetAppsRunInBackground=2`) | RAM + CPU boşa kalmaz | UWP bildirimleri gecikir |
| VBS/HVCI kapatma (extreme) | oyunlarda %5-15 FPS | **Sanallaştırma güvenliği gider** |
| GameDVR/AppCapture kapatma | oyunlarda takılma azalır | oyun kaydı yapamazsın |
| SysMain/WSearch kapatma | SSD'de anlamlı disk/CPU rahatlaması | arama gider |
| Edge StartupBoost/BackgroundMode kapatma | RAM ~200-400 MB | Edge açılışı yavaşlar |
| Güç planı: Ultimate/High Performance + USB seçici askı kapalı | gecikme azalır | dizüstü pil |
| Zamanlayıcı çözünürlüğü 0.5 ms (Atlas) | girdi gecikmesi | pil |
| Nagle kapalı (TcpAckFrequency=1, arayüz başına) | oyun/uzaktan gecikme | küçük paket verimliliği |
| Spectre/Meltdown yamalarını kapatma | %5-25 (iş yüküne göre) | **GERÇEK saldırı yüzeyi — önerilmez** |

Ek olarak: başlangıç uygulaması temizliği (Görev Yöneticisi), görsel efektleri "en iyi performans"a
çekme, Hızlı Başlatma kapatma (boot bütünlüğü), 24H2'de "Standart kullanıcı için Recall" zaten kapalı.

---

## 11. AppX söküm listesi

41 uygulama `isowx list appx` ile; kısa özet: Cortana, Copilot, Bing üçlüsü (Hava/Haber/Arama),
GetHelp/Getstarted, 3DViewer, OfficeHub, Solitaire, MixedReality, OneConnect, People, Print3D,
Skype, Todos, Wallet, FeedbackHub, Maps, Teams, PowerAutomate, WebExperience (Widget), Clipchamp,
MicrosoftFamily, Advertising.Xaml + tercihe bağlılar (StickyNotes, Alarmlar, Xbox paketi...).

**KORUNANLAR (asla silinmez):** WindowsStore, WindowsTerminal, WindowsNotepad, Paint,
WindowsCalculator, ScreenSketch.

---

## 12. Doğrulama

Uygulamadan sonra (kanıt — Wireshark katmanı):

```powershell
# 1) tshark ile 10 dakikalık boşta trafiği kaydet (yönetici)
tshark -i 1 -a duration:600 -Y "dns or tls.handshake.type==1" -w after-iwx.pcapng
# 2) DNS sorgularını listele
tshark -r after-iwx.pcapng -Y "dns.qry.name" -T fields -e dns.qry.name | sort -u
# 3) TLS SNI'lerini listele (giden bağlantıların kimliği)
tshark -r after-iwx.pcapng -Y "tls.handshake.extensions_server_name" \
  -T fields -e tls.handshake.extensions_server_name | sort -u
```

Kural: çıktıdaki her ad (a) BLOCKLIST_ALANADLARI.md'de → kalkan çalışıyor demektir, sorun yok;
(b) listede YOK → bize alan adını bildir, listeye eklenir (`isowx/data/domains_thirdparty.json`).
Beklenen sessizlik: yalnız zaman sunucusu (time.windows.com — istersen onu da kapat,
saat el ile ayarlanır) ve yönlendirici/ARP/DHCP yerel trafiği.

Ek kanıt araçları: Sniffnet (GUI), Portmaster (uygulama bazlı görece daha esnek güvenlik duvarı).

---

## 13. Geri alma

| Ne | Nasıl |
|---|---|
| hosts bloğu | `hosts.iwx-backup` dosyasını hosts'a kopyala + `ipconfig /flushdns` |
| Politika matrisi | `reg delete` yerine: `IWX-Apply.ps1` çalıştırmadan önce `reg export HKLM\SOFTWARE\Policies C:\pol-yedek.reg` al |
| Servisler | `sc config "<ad>" start= auto` (ACL varsa önce deny kuralını kaldır) |
| AppX | `Get-AppxPackage -AllUsers | Foreach {Add-AppxPackage -DisableDevelopmentMode -Register "$($_.InstallLocation)\AppXManifest.xml"}` |
| Tam sistem | Sistem geri yükleme noktası — IWX-Apply.ps1 otomatik alır (Checkpoint-Computer) |

---

*Kaynaklar: WindowsSpyBlocker (MIT), Sophia Script (MIT), O&O ShutUp10++, Win11Debloat,
Atlas OS (GPL-3.0, belge), Winhance, EXLOUD, resmî Microsoft/Edge/Chrome dokümanları.
Ayrıntılı harita: [KAYNAK_ESLEME.md](KAYNAK_ESLEME.md).*
