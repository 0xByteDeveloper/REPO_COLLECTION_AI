# yöntemler.md — GOD SSS TIER YÖNTEM BİLGİ BANKASI
## Windows'taki TÜM kan emicileri BULMA ve KAPATMA yöntemleri

> **Kaynak**: 306.872 repo koleksiyonu (`repo_collection/data/chunk_0000..0003.jsonl.gz`) +
> elle kürelenmiş çekirdek bilgi bankası (`izleyiciFinder/data/izleyici_db.json`).
> **Uygulayıcı**: `izleyiciFinder` (C++) — CANLI Windows'ta, ISO'suz çalışır.
> **ISO hattı**: `isowx` / `cpp` (IWX) — ISO editleme + canlı Windows'u ISO'ya paketleme (Bölüm 13).
>
> Sürüm 1.0.0 · REPO_COLLECTION_AI/iso_windows_edit

Bu dosya, projedeki TÜM bilginin tek yöntem dosyasında toplanmış halidir. Her bölüm:
**1) nedir → 2) nasıl bulunur (izleyiciFinder komutu) → 3) nasıl kapatılır → 4) nasıl doğrulanır** sırasını izler.

---

## 0. KULLANIM HARI TASİ (30 saniyede GOD SSS TIER)

```bat
:: Yönetici olarak:
izleyici bul                 REM 1) CANLI sistemde tüm kan emicileri bul
izleyici kapat --dry         REM 2) planı gör (rapor_izleyici/plan.cmd)
izleyici kapat --uygula --perm  REM 3) UYGULA + ACL kilidi + bekci kurulumu
izleyici izle --sn 120       REM 4) 2 dk canlı doğrulama: ağ sessizleşmeli
izleyici bul                 REM 5) skor 100/100 olmalı
```

---

## 1. SVCHOST AİLESİ — "içinde 10 servis birden" (x3.3 gözlemi)

### Nedir?
`svchost.exe` birden çok servisi tek süreçte taşır. Görev Yöneticisi'nde "svchost ağ
kullanıyor" görünür ama **hangi servis** olduğu söylenmez — x3.3'te şok yaşanan nokta
tam burası: svchost sürekli Microsoft'a port açıp veri gönderir, kaynak yöneticisinde
sadece "svchost" görünür. Suçlu servis gizlidir.

### Nasıl bulunur?
```bat
:: a) PID → servisler eşlemesi (atama) — izleyiciFinder'ın otomasyonu:
izleyici atama
::    eşdeğeri (elle):
tasklist /svc /fo list | findstr /i "PID"
netstat -ano | findstr ESTABLISHED
:: b) -k grubuna göre:
sc qc DiagTrack        → BINARY_PATH_NAME: svchost.exe -k netsvcs
```
Svchost grupları ve suçluları (bilgi bankası):
| Grup | Taşıdığı suçlular |
|---|---|
| `-k netsvcs` | **DiagTrack, BITS, UsoSvc, DoSvc, WaaSMedicSvc**, TrkWks, PcaSvc, WSearch, SysMain |
| `-k LocalService` | lfsvc (konum), WPCSvc (aile), SSDPSRV, PhoneSvc |
| `-k LocalServiceNetworkRestricted` | MapsBroker, SSDPSRV, WpcMonSvc |
| `-k LocalSystemNetworkRestricted` | **DoSvc**, diagnosticshub.standardcollector |
| `-k NetworkService` | DoSvc, gupdate (Google) |

### Nasıl kapatılır?
Suçluyu **svchost'tan çıkarmak** değil, **servisi kapatmak**tır (svchost'u öldürmek
sistemi bozar):
```bat
sc stop "DiagTrack" & sc config "DiagTrack" start= disabled
```

### Doğrulama
```bat
izleyici izle --sn 60     :: svchost kaynağı belirsiz bağlantı kalmamalı
:: elle: netstat -ano | findstr :443  → PID'leri izleyici atama ile çöz
```

---

## 2. SERVİSLER AİLESİ — 41 kan emici/kapatılabilir servis

Tam liste `izleyici db services` komutunda; kritik olanlar:

| Servis | Aile | Risk notu | Yan etki (kapatınca) |
|---|---|---|---|
| **DiagTrack** | telemetri | ANA toplayıcı — uygulama/donanım kullanımını MS'ye gönderir | yok |
| **dmwappushservice** | telemetri | cihaz yönetim kanalı | MDM kayıtlı cihazda olmaz |
| **WerSvc** | telemetri | hata raporları (crash dökümleri) MS'ye | hata gönderilmez |
| **WaaSMedicSvc** | WU dayanıklılık | WU'yu kapatsan da kendini onarıp GERİ AÇAR (x3.3) | ACL kilidi şart (Bölüm 9) |
| **UsoSvc** | WU dayanıklılık | güncelleme orkestratörü — yeniden başlatır | WU bozulur (kasten) |
| **DoSvc** | WU dayanıklılık | P2P: hem indirir hem İNTERNETE yÜKLER (upload!) | güncelleme dağıtımı ölür |
| **BITS** | WU dayanıklılık | arka plan aktarım (WU + DiagTrack kullanır) | `demand` bırak, `disabled` değil |
| **NvTelemetryContainer** | NVIDIA | NVIDIA kullanım telemetrisi | GeForce Experience raporu ölür |
| **VSCEIP** | Visual Studio | VS kullanım telemetrisi | yok |
| **WpnService** | telemetri | anlık bildirim kanalı | bildirimler bozulur — tercihe bağlı |
| lfsvc / MapsBroker | konum | Wi-Fi konum taraması MS'ye | konum uygulamaları ölür |
| Spooler | güvenlik | yazıcı yoksa saldırı yüzeyi (PrintNightmare) | yazıcı kullanan KAPATMASIN |

### Kapatma
```bat
sc stop "SERVIS" & sc config "SERVIS" start= disabled
```
`izleyici kapat --uygula` bu komutları DB'den üretir; `--perm` ekleyince ACL kilidi
uygular (Bölüm 9).

### Dikkat: geri açılma
Bazı servisler (WaaSMedicSvc, UsoSvc, NvTelemetryContainer, VSCEIP) **kilitlenmeden
kapatılırsa** bir saat içinde kendilerini geri açar → Bölüm 9 (WU dayanıklılığı).

---

## 3. ZAMANLAYICI AİLESİ — 40 kan emici görev

Tam liste `izleyici db tasks`. En kritikler:

| Görev | Ne çalar |
|---|---|
| `\Microsoft\Windows\Application Experience\Microsoft Compatibility Appraiser` | donanım/program envanteri (x3.3 ana suçlu) |
| `...\Application Experience\ProgramDataUpdater` | program kullanım verisi |
| `...\Customer Experience Improvement Program\Consolidator` | CEIP günlük raporu |
| `...\CEIP\UsbCeip` | **USB kullanım telemetrisi** |
| `...\CEIP\KernelCeipTask` | **ÇEKİRDEK olay telemetrisi** (x3.3: kerneldeki kan emiciler) |
| `...\Autochk\Proxy` | bakım penceresinde veri yükleme |
| `...\Power Efficiency Diagnostics\AnalyzeSystem` | güç/donanım kullanım raporu |
| `...\Windows Error Reporting\QueueReporting` | crash verisi |
| `\Microsoft\Office\OfficeTelemetryAgentFallBackTask` | Office kullanım telemetrisi |
| `NvTmMon_1 / NvTmRep_1 / NvTmRepOnLogon_1` | NVIDIA telemetri görevleri |
| `GoogleUpdateTaskMachineCore/UA` | Google güncelleme+metrics |
| `MicrosoftEdgeUpdateTaskMachineCore/UA` | Edge güncelleme |
| `\Microsoft\Windows\WindowsUpdate\Scheduled Start` | kapalı WU'yu sessizce AÇABİLİR |

### Kapatma
```bat
schtasks /change /tn "\Microsoft\Windows\Application Experience\Microsoft Compatibility Appraiser" /disable
```
`izleyici kapat --uygula` hepsini üretir. **Bilinen gerçek**: `schtasks /disable`
kalıcı değildir — Windows bakımı bazı görevleri geri açabilir; izleyiciFinder **bekçisi**
(Bölüm 9.4) düzenli kontrol eder.

### Doğrulama
`izleyici bul` → görev bulguları TEMİZ olmalı; `schtasks /query /fo list | findstr /i "Appraiser"`

---

## 4. REGEDIT KAYITLARI — 71 politika anahtarı

Tam liste `izleyici db registry`. Gruplar:

**Telemetri seviyesi (en kritik 3'lü):**
```
HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection :: AllowTelemetry = 0
HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\DataCollection :: AllowTelemetry = 0
HKLM\SOFTWARE\Policies\Microsoft\Windows\DeliveryOptimization :: DODownloadMode = 100
```
> `DODownloadMode=100` = bypass: P2P upload/down tamamen kapalı. `0` yazarsan LAN'a
> bile yükler; `1` sadece LAN; **100 en katı**.

**Reklam kimliği / kişiselleştirme:** `AdvertisingInfo\Enabled=0` (HKCU),
`TailoredExperiencesWithDiagnosticDataEnabled=0`, `InputPersonalization\RestrictImplicitInkCollection=1`

**Arama:** `BingSearchEnabled=0` (HKCU), `CortanaConsent=0`, `AllowCortana=0` (politika)

**Aktivite/zaman çizelgesi:** `EnableActivityFeed=0, PublishActivities=0, UploadUserActivities=0`

**Arka plan uygulamaları:** `LetAppsRunInBackground=2` (2=zorla engelle)

**NVIDIA:** `HKLM\SOFTWARE\NVIDIA Corporation\Global\FTS :: EnableRID44231/64640/66610 = 0`

**Edge:** `MetricsReportingEnabled=0, PersonalizationReportingEnabled=0, SearchSuggestEnabled=0`

**Office:** `office\16.0\common\clienttelemetry :: SendTelemetry=0`

**ETW autologger (kernel):** `HKLM\SYSTEM\CurrentControlSet\Control\WMI\Autologger\<Oturum> :: Start=0`
(DiagLog, SQMLogger, WdiSessionHub, WBPOtherSession)

### Kapatma
`izleyici kapat --uygula` — DB'deki `good` değerlerini yazar (`reg add ... /f`).
Elle: `reg add "HKLM\..." /v AllowTelemetry /t REG_DWORD /d 0 /f`

### Dikkat
- Home sürümde `AllowTelemetry=0` "gerekli" seviyeye iner (Pro: Temel). Kalanı
  hosts/ETW kapatması telafi eder.
- Bu anahtarlara SACL denetimi ekle (Bölüm 9) — Windows güncellemeleri geri yazabilir.

---

## 5. KERNEL / ETW AİLESİ — dürüst denetim (x3.3: "kerneldeki kan emiciler")

### Dürüst tespit (yanlış bilgi YOK)
Windows'ta **"telemetri sürücüsü" diye bir çekirdek modülü YOKTUR** (`.sys` listesinde
"telemetry.sys" aramak boşunadır — kanıtlanmış, 306k repo taramasında da çıkmadı).
Kernel tarafındaki veri toplama **ETW (Event Tracing for Windows) oturumlarıyla** yapılır:
boot'ta `Autologger` kayıtlarından başlar (x3.3: "driverlerin verilerimizi çalma çağrıları"
→ aslında bunlar).

### Nasıl bulunur?
```bat
logman query                          :: aktif oturumlar
reg query HKLM\SYSTEM\CurrentControlSet\Control\WMI\Autologger /s /v Start
izleyici bul    :: "etw" modülü: DB'deki 7 oturum × canlı durum
```

### Kapatılır (dokunulmazlar hariç)
| Oturum | Karar |
|---|---|
| **DiagLog** | KAPAT (Start=0) — telemetri tanılama |
| **SQMLogger** | KAPAT — CEIP ölçüm |
| **WdiSessionHub** | KAPAT — WDI tanılama |
| **WBPOtherSession** | KAPAT — performans sayaç |
| AutoLogger-Diagtrack-Listener | KAPAT — telemetri kernel dinleyicisi |
| Circular Kernel Context Logger | DİKKATLİ — boot analizi zayıflar |
| **EventLog-\*** | **DOKUNMA** — sistem olay günlüğü; kapatan kırar |

```bat
reg add "HKLM\SYSTEM\CurrentControlSet\Control\WMI\Autologger\DiagLog" /v Start /t REG_DWORD /d 0 /f
logman stop "DiagLog"
```

### Sürüü dürüst listesi
- `nvlddmkm.sys` (NVIDIA): sürücü veri GÖNDERMEZ; NvTelemetryContainer **servisini** kapat.
- `IntelME`: ring -1 — telemetri değil ama en derin katman; BIOS/MEBx'ten kapatılabilir
  (anakart desteğine bağlı). MEBx şifresini değiştir.
- `WdFilter.sys` (Defender): dosya erişimlerini izler; bulut örnek gönderimi
  `Spynet\SubmitSamplesConsent` ile kısılanır.

---

## 6. AĞ AİLESİ — Wireshark gözleminin sınıflandırması (x3.3)

Kaynak yöneticisinde/Wireshark'ta gördüğün "kaynağı belirsiz" trafiğin sınıfları —
**izleyiciFinder `izle`/`bul` otomatik yapar** (`classify_remote`):

| Sınıf | Örnek | Karar |
|---|---|---|
| **TELEMETRİ** | `settings-win.data.microsoft.com`, `vortex.data.microsoft.com`, `*.events.data.microsoft.com` | **ENGELLE** (KAN EMİCİ — DiagTrack buraya gönderir) |
| **NCSI** | `msftconnecttest.com/connecttest.txt`, `dns.msftncsi.com` | BİLGİ — telemetri DEĞİL; ağ ikonu bunu sorar. Kapatılırsa bağlantı görünümü bozulur |
| **LLMNR** | UDP 5355 → 224.0.0.252 | KAPAT — gizlilik sızıntısı + spoofing (CVE'lerin anası) |
| **mDNS** | UDP 5353 → 224.0.0.251 | gerek yoksa KAPAT |
| **CRL/OCSP** | `ctldl.windowsupdate.com`, `crl.microsoft.com` | BİLGİ — sertifika kontrolü, normal |
| **WU/DO** | `*.windowsupdate.com`, `do.dsp.mp.microsoft.com` | tercihe bağlı (güvenlik dengesi) |
| **ÜÇÜNCÜ PARTİ** | `telemetry.nvidia.com`, `update.googleapis.com` | ENGELLE |
| **BİLİNMİYEN** | MS/Google IP'sine giden, süreci belirsiz | ATIF YAP: `pktmon` |

### LLMNR kapatma
```bat
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows NT\DNSClient" /v EnableMulticast /t REG_DWORD /d 0 /f
```

### Bilinmeyen trafiğe atıf (pktmon prosedürü)
```bat
pktmon start --comp nics --pkt-size 128 -f C:\izleyici.etl
:: ... trafiği bekle ...
pktmon stop
pktmon etl2pcapng C:\izleyici.etl -o C:\izleyici.pcapng
:: pcapng'i Wireshark'ta aç; süreç kimliği için:
izleyici atama
```

### Doğrulama
`izleyici izle --sn 120` → TELEMETRİ sınıfı kaybolmalı; NCSI/CRL kalabilir (zararsız).

---

## 7. DOMAİN ENGELLEME — hosts + firewall

### hosts (DNS düzeyi — Wireshark'ta bile susarlar)
`izleyici db domains` tam listeyi basar. Kurallar:
- **`0.0.0.0` kullan** (127.0.0.1 değil): 0.0.0.0 sessizce keser, TIME_WAIT/bağlantı
  hatası üretmez, gecikme yok.
- Engellenecek set: `ms_telemetry` (34 uç) + `thirdparty` (nvidia/google/edge/vs/office).
- WU uçlarını (`update` seti) engellemek **güvenlik tercihidir** — dengeli olmak için
  sadece `settings-win.data...` gibi telemetri uçlarını engelle, `windowsupdate.com`'u
  açık bırak (yamalar) ya da bilinçli seç.

### firewall (WFP) — daha sert
```bat
netsh advfirewall firewall add rule name="izleyici TELEMETRI" dir=out action=block remoteip="SET" profile=any
```
`izleyiciFinder planı`da hosts bloğu üretilir; IWX `gen firewall` tam WFP kural seti üretir.

### Kaynak domain listeleri
WindowsSpyBlocker (spy 347 / extra 400 / update 539 uç) temel alınmıştır; Faz-3
analiziyle hosts-depolardan taze uçlar eklenir (`data/izleyici/hosts/`).

---

## 8. ÜÇÜNCÜ PARTİ TELEMETRİ AİLELERİ

| Aile | Kaynaklar | Kapatma |
|---|---|---|
| **NVIDIA** | NvTelemetryContainer servisi, NvTmMon/NvTmRep görevleri, `Global\FTS` RID reg'leri, `%ProgramData%\NVIDIA Corporation\NvTelemetry` | servis+görev disabled + reg=0 + GeForce Experience'ta 'Usage & Experience' kapat |
| **Visual Studio** | VSCEIP servisi, VS görevleri, `%ProgramData%\Microsoft\VisualStudio\ServicesStandby` | VSCEIP disabled + Help→Send Feedback→Settings kapat |
| **Edge** | MicrosoftEdgeUpdate görevleri (Core/UA), edgeupdate servisleri, Edge politikaları | görev+servis disabled + policy reg'leri; arka plan modu kapat |
| **Google/Chrome** | gupdate/gupdatem servisleri, GoogleUpdate görevleri, `Policies\Google\Chrome` | servis+görev disabled + MetricsEnabled=0 |
| **Office** | OfficeTelemetryAgent görevleri, `clienttelemetry` reg | görevler disabled + SendTelemetry=0 |
| **AMD/Intel** | Intel ME (MEBx), AMD User Experience Program | BIOS/MEBx; program kaldır |

---

## 9. WU DAYANIKLILIĞI — "kapatsan bile geri açar" (x3.3 ana savaşı)

### Problem (x3.3 gözlemi)
"Windows updateyi kapatsan bile zorla açması ile veri alabilmek" — WaaSMedicSvc
kendini **onarır** (heal), wuauserv/UsoSvc'yi geri açar, `Scheduled Start` görevi
sessizce tetikler. Bu yüzden düz `sc config disabled` **bir saat dayanır**.

### Geri açma vektörleri ve kilidi
| Vektör | Kilidi |
|---|---|
| WaaSMedicSvc self-heal | **ACL kilidi**: `Set-ItemProperty ...\Services\<svc> Start=4` + izin reddi (izleyiciFinder `--perm`: ACL_LOCK_PS) |
| UsoSvc orkestrasyon | UsoSvc disabled + ACL |
| Görev geri açma | `WindowsUpdate\Scheduled Start` + `InstallService\*` disable + **bekçi** |
| Registry geri yazımı | SACL denetim + bekçi |

### Bekçi (izleyiciFinder Bekci)
```bat
izleyici bekci kur
```
→ `schtasks` ile 60 sn'de bir çalışan SYSTEM görevi kurulur
(`%ProgramData%\izleyiciFinder\watchdog.log`):
- geri açılan servisi durdurur, `Start=4` yazar, olayı loglar
- izlenen: wuauserv, UsoSvc, WaaSMedicSvc, DoSvc, BITS, DiagTrack, NvTelemetryContainer

### Doğrulama
`izleyici bul` → "Windows Update geri açılma riski" bulgusu 0-2/10 olmalı.
Bekçi logu: `%ProgramData%\izleyiciFinder\watchdog.log`

---

## 10. GOD SSS TIER UYGULAMA SIRASI (önerilen 12 adım)

1. `izleyici bul` — fotoğraf (önceki durum)
2. Yedek: `reg export HKLM\SOFTWARE\Policies ...` + sistem geri dönüşüm noktası
3. `izleyici kapat --dry` — planı incele (yan etkileri oku)
4. Servisler (Bölüm 2)
5. Görevler (Bölüm 3)
6. Registry politikaları (Bölüm 4)
7. ETW autologger (Bölüm 5)
8. LLMNR + ağ (Bölüm 6)
9. hosts domain bloğu (Bölüm 7)
10. Üçüncü parti aileleri (Bölüm 8)
11. `izleyici kapat --uygula --perm` — ACL kilitleri (Bölüm 9)
12. `izleyici bekci kur` + `izleyici izle --sn 120` + `izleyici bul` — **skor 100/100**

(1-10 tek komutta: `izleyici kapat --uygula --perm` — yukarıdaki sırayı otomatik üretir.)

---

## 11. DOĞRULAMA VE ÖLÇÜM

| Araç | Ne ölçer |
|---|---|
| `izleyici bul` | GOD skoru (0-100): 100 = tüm kan emiciler kapalı |
| `izleyici izle` | canlı ağ sınıfları: TELEMETRİ satırları 0 olmalı |
| `izleyici atama` | svchost PID→servis haritası — "hangi svchost ne yapıyor" |
| bekçi logu | geri açılma olayları (x3.3 gerçekleşme kaydı) |
| IWX `verify` | tshark döngüsü ile paket düzeyi doğrulama (IWX cpp) |

---

## 12. BİLGİ BANKASININ KAYNAĞI

- **Koleksiyon**: `repo_collection/` — 306.872 benzersiz repo, 24 içerik kategorisi
  (telemetri 12.645, hosts-dns 12.302, kernel-driver-etw 78.197, network 56.375,
  nvidia 1.311, edge 59, vs 459 ...). `README.md` metodoloji + `STATS.md` canlı sayılar.
- **Faz-1**: kategori adayları (`data/izleyici/top_candidates.json`).
- **Faz-2/3**: aday repolardan README + gerçek hosts/domain dosyaları çekimi
  (`data/izleyici/readme/` — **1.570 README**, `data/izleyici/hosts/` — **14 gerçek
  blocklist dosyası**: StevenBlack hosts, badmojr 1Hosts Lite, hagezi,
  WindowsSpyBlocker spy/extra/update, Mozilla-Blocker, uBlock-combo, LG-TV blocklist,
  privacyfilters...).
- **Faz-4**: IOC çıkarımı — servis/görev/reg/driver/etw/domain imzaları
  (`data/izleyici/ioc.json`).
- **db_enrich v2 (gürültüsüz birleştirme)**: drivers ve registry IOC'leri
  ALINMAZ (iyi-değer IOC'den çıkarsanamaz; dokümantasyon .sys gürültüsü).
  Girenler: **+43 hosts-türetilmiş telemetri ucu** (marka-filtreli: yalnızca
  microsoft/msn/windows/msedge/bing/live/xbox/office/visualstudio/nvidia/google
  ikinci-seviye alanlarının alt alan adları, ≥3 blocklist'te geçenler) — örnek:
  `mobile.pipe.aria.microsoft.com`, `v10c.events.data.microsoft.com`,
  `beacons2-5.gvt2.com`, `bingads.microsoft.com`, `analytics.google.com`,
  `c.bing.com` → `domains.hosts_derived` setine; `izleyici bul` bunları da
  TELEMETRİ sınıfına atar.
- Temel kürelenmiş depolar (referans): WindowsSpyBlocker (domain listeleri —
  spy 347 / extra 400 / update 539), Destroy-Windows-10-Spying, ShutUp10, WPD,
  O&O ShutUp10++, ABL (Atlas playbook), Tiny11 builder, NVCleanstall
  (NVIDIA telemetri çıkarımı), debloat_SCRIPTS ailesi.

## 12B. FAZ-5 — DERİN KOD ANALİZ MOTORU (iz_deep.py, GOD SSS TIER sıçraması)

Faz-1..4 README/hosts düzeyindeydi; **Faz-5 her projenin KAYNAK KODUNU satır satır
tarar**. `scripts/iz_deep.py` (repo içi kopya: `izleyiciFinder/tools/iz_deep.py`):

- **Kuyruk**: 306.872'lik koleksiyondan konu eşleşmesi + star ağırlığıyla skor
  (telemetry/debloat/spy +40-25, svchost +25, copilot +25, registry +15,
  powershell +10 ...; star/20, tavan 200) → **skor ≥30 = S-tier**; puana göre
  sıralı **64.465 repo** kuyruğu (`deep/queue.jsonl`).
- **İndirme**: repo başına TEK istek — `codeload.github.com/<repo>/tar.gz/HEAD`
  (varsayılan dal otomatik; API kotası harcamaz). RAM muhafızları: dosya başına
  1.5 MB, repo başına 20 MB, derinlik ≤6, binary/NUL koruması, 200K satır.
- **Tarama** (`scan_text`, her dosya her satır): 20 desen ailesi —
  `sc config/stop`, `Stop/Set-Service`, registry'den servis kapatma
  (`Services\X ... Start=4`), `schtasks /Change|/Delete` (/Create hariç),
  `Disable-ScheduledTask`, literal görev yolları, `reg add /v /d`
  (tam + /v'li), PS provider yolları, `New-ItemProperty`,
  `Set-Registry` tarzı yardımcılar, pipe-ayraçlı batch tabloları
  (Aetherinox), Autologger/`logman`, sürücü `.sys`, hosts `0.0.0.0` satırları,
  firewall `RemoteAddress`, `taskkill/Stop-Process`, appx bağlamı,
  PS dizisi hasadı (dansymon/Windows10Debloater kalibrasyonu: dizi sonrası
  300 karakterlik bağlamda servis/görev/appx/domain ayrımı).
- **Provenance**: her tespit `t/v/f/e` (tip, değer, dosya, bağlam etiketi) ile
  yazılır → `deep/findings/f_*.jsonl` (200 repoda bir flush).
- **Konsensüs** (`agg`): tip→değer→{kaç ayrı repo, vuruş, trusted} kümelemesi —
  repo bazlı olduğu için **idempotent** (aynı findings tekrar okunursa sayaç
  şişmez). Kanıtlanmış blocklist kaynakları (StevenBlack, hagezi, WindowsSpyBlocker
  ...) tek başına yeterli sayılır (trusted).
- **Birleştirme** (`merge`, konsensüs → `data/izleyici_db.json` v2):
  - servis/görev/registry/etw/appx/süreç: **≥2 bağımsız repo**; aile tahmini
    (telemetri/copilot/onedrive/wu/cbm/üçüncü parti...);
  - güvenlik servisleri (WinDefend, wdnissvc, BFE...) kapatma listesine GİRMEZ;
  - registry: **değer adı + iyi-değer + tip** desenin `/v /d` bloğundan
    (`dword|0`, `helper|1`, `reg_sz|...`); hive öneki yoldan koparılır
    (`HKLM\HKLM\...` tuzağı); `Services\X` doğrudan anahtarı = servis kapatma
    olduğundan REGISTRY olarak GİRMEZ; `$`/`%`/`{}` şablon sızıntıları elenir;
  - görevler: `schtasks /TN` ile yakalanan GERÇEK görev adıdır (birebir);
    literal/ps-dst yakalamaları ağırlıklı klasördür → C++ jokeriyle
    (`\Microsoft\Windows\Device\*` biçimi) TÜM alt görevleri kapsar;
  - alan adları: ≥2 repo VEYA trusted tekil → `domains.hosts_derived`
    (marka filtresi + üst sınırlar: KEEP_TOP).
- **Üretim zinciri** (`part`): 5000 repo tara → agg → merge → `tools/embed_db.py`
  (DB'yi `src/db_data.cpp`'ye gömer) → `make` → `izleyici bul --demo` testi.
  10 saatlik maraton `scripts/maraton.sh` ile part part döngülenir.
- **Dayanıklılık**: `deep/state.json` (qpos asla hazır olmayan indeksi atlamaz;
  done_idx/repos_failed ile ölü repo yeniden denenmez); işçi havuzu koptuğunda
  (OOM/sinyal) buffer findings'e yazılır + durum kaydedilir — en çok 200 repo
  kayıp. FAZ-5 öncesi C++ tarafında bulunan ve düzeltilen iki kritik hata:
  (1) `find_*` ailelerinde range-for geçici vectorüne referans →
  heap-use-after-free (41 serviste şansla çalışıyor, 400'de bad_alloc) —
  `find.cpp` + `netmon.cpp:137`; (2) demo anlık görüntüsünde `enabled=!dirty`
  yüzünden vanilla Windows'ta görevler "devre dışı" sanılıyordu —
  `collect.cpp` (artık vanilla = görevler ETKİN).
- **Sonuç (S-tier 64.465 repo TAMAM)**: 60.284 repo tarandı (+4.323 ölü/aşırı büyük:
  404/git-silinmiş/21MB tarball), **345 milyon satır**, 2.05 milyon tespit →
  DB **928 servis · 1.540 görev · 1.758 değer-adlı registry · 63 ETW oturumu ·
  255 sürücü · 12.049 alan adı · 900 appx · 44 süreç**; `bul --demo`
  **3.493 kan emici** (Faz-4 sonrası 143 idi — 24 kat), `bul --temiz`
  **100/100 — TÜM KAN EMİCİLER KAPALI**. Konsensüs zirvesi: DiagTrack 677 repo ·
  dmwappushservice 503 · wuauserv 498 · DataCollection politikası 792.
  **Maraton faz-2** (skor ≥10 kuyruğu, 153.255 repo) aynı 10 saatlik bütçeyle
  sürüyor; bulgular her part sonunda otomatik birleşir.

## 12C. x4 KATMAN — KİMLİK AVI (GDID) + REKLAM + GİZLİLİK + PORT

**Soru**: "Windowsun reklam için bile kan emme yolları — GDID (Global Device
Identifier) adı verilen gizli takip mekanizmasını ve benzerlerini bul" —
cevap: x4 katmanı. FAZ-5 "ne kapatılıyor"u tarıyordu; x4 "seni izleyen
**kimlikleri**, reklam kanallarını, davranış telemetrisi anahtarlarını ve
**izleyici portlarını**" ayrı bir kategori olarak söker.

### 12C.1 Dört yeni tespit ailesi (iz_deep.py + DB + C++)

| Kategori | DB alanı | Ne yakalar | Örnek |
|---|---|---|---|
| **kimlik** | `registry` (cat=kimlik) + `identifiers` | Reklam/kimlik anahtarları | AdvertisingInfo\Enabled, DisabledByGroupPolicy, TailoredExperiences |
| **reklam** | `registry` (cat=reklam) | İçerik/reklam kanalları | SubscribedContent-338388Enabled, CloudContent 4'lüsü, Spotlight |
| **gizlilik** | `registry` (cat=gizlilik) | Davranış telemetrisi | BingSearch, Cortana, ActivityFeed, Recall (WindowsAI), Copilot, OnlineSpeech, ink/text toplama, Siuf geri bildirim, Start_TrackProgs, WiFi Sense, konum |
| **port** | `ports` (yeni banka) | İzleyici portları | 7680 DoSvc P2P, 3544 Teredo, 5355 LLMNR, 1900 SSDP, 5357 WSD, 137 NetBIOS, 5228 Google FCM |

Curated kanon: 40 iyi-bilgili (well-documented) anahtar + 6 kimlik bilgisi +
11 port bilgisi motorun içine gömülü; derin analiz her partta kaç bağımsız
repo'nun da aynı anahtarı kapattığını sayar (konsensüs kanıtı — `repos`
alanı). SubscribedContent-NNNNN gibi numaralı reklam slotları serbest hasatla
toplanır (338387/338388/338393/353694-98/359633... her numara ayrı slot).

**Re-scan maratonu sonrası konsensüs (10.745 bulgu-üretmiş repo, x4 motoruyla
yeniden tarandı — 578M satır)**: AdvertisingInfo 1.425 repo ·
SystemPaneSuggestions 1.086 · DisableWindowsConsumerFeatures 1.041 ·
SilentInstalledApps 1.020 · TailoredExperiences 971 · BingSearch 881 ·
AllowCortana 867 · EnableActivityFeed 839 · port bankası 38 satır (27'si
topluluk: SMB/RDP/NetBIOT ailesi saldırı yüzü olarak duvarla kapatılıyor).

### 12C.2 GDID sınıfı gizli kimlikler (`db.identifiers`)

| Kimlik | Anahtar | Eylem |
|---|---|---|
| **GDID / Reklam Kimliği (ADID)** | `HKCU\...\AdvertisingInfo\Id` | rotate — Enabled=0 + Id sil |
| MachineGuid | `HKLM\SOFTWARE\Microsoft\Cryptography\MachineGuid` | rapor — silmek sistemi KIRAR |
| SQM ID (CEIP) | `HKLM\SOFTWARE\Microsoft\SQMClient\MachineId` | rotate + CEIPEnable=0 |
| UserAssist | `HKCU\...\Explorer\UserAssist` | clear — ROT13 program kullanım günlüğü |
| Insider uçuş kimliği | `HKLM\SOFTWARE\Microsoft\WindowsSelfHost` | rapor |
| ProductId | `HKLM\...\CurrentVersion\ProductId` | rapor |

C++ tarafında `find_identities` (find.cpp) bu bankayı tarar: canlı modda
reg-query probe, demo'da vanilla=var. `kapat` planı rotate/clear komutlarını
üretir; "rapor" sınıfı (MachineGuid/ProductId) bilinçli olarak **silmez** —
aktivasyonu bozmamak için dürüst tasarım.

### 12C.3 Port katmanı (`db.ports` + netmon)

`izleyici izle` canlı döngüsünde IP:port biçimindeki bağlantılar port
bankasından sınıflanır (443/80 hariç — onlarda alan adı belirleyici):
`13.107.4.50:443` → TELEMETRİ (domain), `x.x.x.x:7680` → P2P-İNDİRME (DoSvc),
`:3544` → TÜNEL (Teredo). `kapat` planı port kapatma komutlarını da ekler
(DODownloadMode=1, teredo disable, SSDP kapat, NetBIOS bağdaştırıcıdan
kapat...). Derin analizden gelen "N repo bu portu duvarla kapatıyor"
konsensüsü de bankaya işlenir (DERİN-BLOK satırları).

### 12C.4 Parser sertleşmesi (x4 sırasında bulunanlar)

- `New-ItemProperty`/`Set-Registry` yol yakalaması açgözlüydü: yolsuz
  parametrelerde `-Name X -Value 0` yola sızmış + satır ötesi kesişme (65
  eski DB satırı) → lazy capture + isim bölmesi düzeltmesi + merge'de onarım
  (isim/iyi-değer kurtarılamayan satır silinir).
- `netsh advfirewall ... remoteport=3544` biçimi de artık yakalanıyor
  (`-RemotePort 3544` PowerShell biçimi yanında).

---

## 12D. x5 KATMAN — BAŞLANGIÇ + WMI GİZLİ ABONELİKLER + ADLİ DEPOLAR

**Soru (kullanıcı):** "görev zamanlayıcı **başlatıcı** services svchost taki
ve microsoftun kan emici izleyici portları (google ve windowsunda) ve diğer
tüm herşey dahil bu kan emicileri tespit edecek yöntemleri bulup ekliyosun
demi? ... GDID ve benzeri takip mekanizmalarını falan hepsini bul."

**Cevap: x5 katmanı.** x4 kimliği ve portu yakalıyordu; x5 kalan ÜÇ gizli
yüzeyi kapatır: oturum açılışında ayağa kalkanlar (başlangıç), Görev
Yöneticisi'nde görünmeyen olay abonelikleri (WMI) ve "kapat" düğmesi olmayan
birikim depoları (adli depolar).

### 12D.1 Başlangıç katmanı (`db.startup` + find_startups + collect)

- **Konumlar** (canlı numaralandırma): `HKCU\...\CurrentVersion\Run`,
  `RunOnce`, `HKLM` (64+Wow6432Node) karşılıkları, kullanıcı + ortak
  **başlangıç klasörleri** (APPDATA/ProgramData), `Winlogon` kancaları.
- **Curated kanon (8 giriş)**: OneDrive, MicrosoftEdgeAutoLaunch_* (Edge
  prelaunch — joker-hash son ekli), MicrosoftEdgeUpdateCore_*,
  com.squirrel.Teams.Teams, TeamsMachineInstaller → **kapat**;
  SecurityHealth → **dokunma** (güvenlik); Winlogon\Shell + \Userinit →
  **hijack denetimi** (beklenen: `explorer.exe` / `userinit.exe` — sonrasına
  eklenen HER şey oturum açma enjeksiyonudur, severity 9).
- **DB dışı girişler**: canlı sistemde bilgi bankasında olmayan her başlangıç
  girişi ŞÜPHELİ raporlanır (Sysinternals Autoruns etkisi) — "bu programın
  otomatik başlamasına gerçekten ihtiyacın var mı?"
- **Derin hasat** (iz_deep.py 18f): `reg delete "...CurrentVersion\Run" /v X`
  ve `Remove-ItemProperty -Path ...Run -Name X` desenleri → repolarda
  SİLİNEN başlangıç değerleri; konsensüs n≥2 ile DB'ye `kapat` girdisi olur.

### 12D.2 WMI kalıcı olay abonelikleri (`db.wmi` + find_wmi)

Gizli kanal: `root\subscription` ad uzayında FİLTRE → BAĞ → TÜKETİCİ
zinciri. Kurcalanmamış Windows'ta yaln `SCM Event Log Filter` (sistem)
bulunur — bu dürüst model demo'ya da aynen yansır (vanilla ≠ hijack'li).

- `__EventFilter` (tetikleyici) · `__FilterToConsumerBinding` (kurulum kanıtı)
- `CommandLineEventConsumer` (WMI olayı **komut çalıştırır** — APT favorisi,
  severity 9) · `ActiveScriptEventConsumer` (JScript/VBScript çalıştırır)
- Canlı toplama: `Get-CimInstance -Namespace root/subscription` sınıf sınıf;
  kapatma: `Remove-CimInstance` (SCM hariç korunur).

### 12D.3 Adli depolar — "kapat" düğmesi olmayanlar (`db.identifiers` + where:file)

| Depo | Neyi saklar | Hüküm |
|---|---|---|
| Amcache.hve | Çalıştırılan her programın SHA1 + ilk çalıştırma zamanı | clear (sil — yeniden doğar) |
| ShimCache (AppCompatCache) | Çalıştırılabilir dosya yolları + kayıt zamanı | clear (değer silinir) |
| ActivitiesCache.db | Zaman Çizelgesi: hangi dosya/uygulama ne zaman | clear (+EnableActivityFeed=0) |
| SRUM (SRUDB.dat) | Uygulama başına ağ/batarya kullanımı 30 gün | rapor (çalışırken silinemez) |
| Prefetch | Program yükleme desenleri | clear (+EnablePrefetcher=0) |

Dosya-düzeyi kimlikler için `where:file` bayrağı: canlı modda `%VAR%`
genişletmesi + `fs::exists` (joker yollar üst dizin taramasıyla çözülür).

### 12D.4 Ağ: MS/Google IP aileleri (netmon x5)

Wireshark'ta "kaynağı belirsiz" görünen ham IP'lere sahiplik ataması:
`13.107.*` (vortex ailesi uçları) · `52.113/114.*` (Teams/Skype medya) ·
`157.55/56.*` (MSOCDN) · `20.190/191.*` (WNS) · Google: `142.250.*`,
`172.217.*`, `216.58.*`, `74.125.*` (FCM) ... Etiket "muhtemel" taşır;
kesin atıf süreçten gelir (`izleyici izle --atama`).

### 12D.5 x5'te yakalanan motor hataları

- `Json::get_bool` JSON `true` tipini okumuyordu (yalnız sayı) →
  `MicrosoftEdgeAutoLaunch_*` prefix eşleşmesi sessizce başarısız, giriş
  "DB dışı" sanılıyordu → get_bool tipi-polimorf düzeltildi (Bool/Num/Str).
- ShimCache kimlik anahtarı değer-adı ayrıştırması için tam yol+değer
  biçimine taşındı (`...\AppCompatCache\AppCompatCache`).

---

## 13. ISO HATTI (IWX) — iso editleme + canlı Windows'u ISO'ya paketleme

### 13.1 Var olan ISO'yu editleme
```bat
iwx iso scan C:\iso\win11.iso         :: ayıkla + özet + editli kestirme tespit
iwx iso wiminfo <wim>                  :: sürüm/editions
iwx iso apply <wim> C:\mnt 1           :: WIM'i dizine uygula
iwx gen hosts/firewall/reg/unattend    :: blok listeleri üret
iwx apply debloat|harden|killswitch    :: imaja uygula
iwx iso rebuild C:\mnt C:\yeni.iso     :: ISO'yu geri üret (oscdmg/xorriso)
```

### 13.2 Mevcut yüklü Windows'u ISO olarak paketleme
```bat
:: 1) Çalışan C:'i yakala (dism — online capture; tutarlılık için WinPE'den önerilir):
dism /Capture-Image /ImageFile:D:\yedek\install.wim /CaptureDir:C:\ /Name:"BenimWin"
   /Compress:recovery /ExcludeDirectory:C:\Windows\Temp ...
:: 2) boot.wim: orijinal ISO'nun boot.wim'i kullanılır (winpe iso'sundan kopyala)
:: 3) ISO üret:
iwx iso rebuild <dizin> <yeni.iso>
```
IWX eşdeğeri: `iwx iso capture <dizin> <wim>` + `iwx iso rebuild`.
**Not**: online capture "kirli" olur (açık dosyalar); mükemmel kopya için
WinPE/Restore medyasından boot edip `dism /Capture-Image` çalıştır.
Sysprep (`/generalize`) istenirse: `C:\Windows\System32\Sysprep\sysprep.exe /generalize /oobe`
— ama lisans/etkinleştirme durumunu değiştirir; yedek amacıyla sysprep'siz capture önerilir.

---

## 12E. x6 ALTYAPI KATMANI — 7 GİZLİ GÖZETİM AİLESİ (DB v2.2.0)

> Kullanıcı sorusu: *"kernel wireshark, telemetri, driver, görev zamanlayıcı, başlatıcı,
> services, svchost ve Microsoft'un/Google'ın kan emici izleyici portları + reklam için
> kan emme yolları + GDID ve benzeri HER ŞEYİ tespit edecek yöntemler?"*
> Cevap: x6'ya kadar 11 aile vardı; x6 ile 18 aileye çıktık — eksik kalan 7 gizli
> gözetim ailesi tek katmanda (`db.infra` + `find_infra` + `infra_scan`).

### 12E.1 Paket yakalama altyapısı (kind: capture — "wireshark sınıfı")
- **npcap/npcap2/npf sürücüleri** (driverquery): Wireshark/nmap çekirdek ayağı — kuruluysa
  HER arayüz dinlenebilir; kendin kurmadıysan İZLENİYORSUN → ŞÜPHELİ 7
- **netsh trace aktif oturumu**: TÜM trafik ETL'ye yazılıyor (kurumsal gözetim klasiği) → KAN EMİCİ 10
- **pktmon oturumu**: Windows'un gömülü paket izleyicisi çalışıyor → KAN EMİCİ 10
- **NDIS-PacketCapture ETW oturumu** (logman -ets): sürücü-düzeyi yakalama → KAN EMİCİ 9
- Dürüst model: kurcalanmamış vanilla'da DÖRDÜ de yok (TEMİZ raporu) — canlı makinede
  belirdiğinde alarm. Wireshark KENDİN kurduysan BİLGİ olarak değerlendir.

### 12E.2 Kernel minifilter katmanı (kind: minifilter — "kernel")
- `fltmc filters` (admin) → tüm çekirdek filtreleri; admin yoksa DB-bilinen adların
  `Services\<ad>\Instances` kayıt kontrolü
- Sistem filtreleri (WdFilter/MsSecFlt/bindflt/luafv/wcifs/storqosflt/wfplwfs/vwififlt/
  mrxsmb/mup/cldflt/rdyboost/FileCrypt) → BİLGİ (her dosya/ağ işlemini görürler ama sistem)
- **DB-DIŞI filtre** → ŞÜPHELİ 6: "bu filtreden geçmeyen hiçbir dosya/ağ işlemi yok;
  ne yaptığını kimse doğrulayamıyor"
- AV/EDR izleme ayakları (klif/edr8w10/SymEFA/mfewfpk) → ŞÜPHELİ 6: izleme yazılımının
  çekirdek ayağı — sen kurmadıysan araştır

### 12E.3 MDM / kurumsal cihaz kaydı (kind: mdm)
- **Enrollments** alt anahtarları: cihaz bir yönetim sunucusuna KAYITLI — Intune/okul:
  uygulama listesi + konum + tarayıcı geçmişi + UZAKTAN SİLME → KAN EMİCİ 8
  (MSA kaynaklı kayıt = Ayarlar eşitleme kanalı — demo vanilla'da dürüstçe VAR)
- **CloudDomainJoin\TenantId** (Azure AD Join) → ŞÜPHELİ 7
- **PolicyManager\current** (MDM ilke otoritesi) → ŞÜPHELİ 6

### 12E.4 DLL enjeksiyon kanalları (kind: lsp)
- **AppInit_DLLs**: doluysa DLL her sürece enjekte (casus yazılım klasiği) → KAN EMİCİ 10
  ("enjekte" durumu); boş ama LoadAppInit_DLLs=1 → kanal açık → ŞÜPHELİ 5 (vanilla böyle gelir)
- **LSA Security Packages**: varsayılan dışı paket = MİMİKATZ sınıfı → KAN EMİCİ 10
- **Network Provider Order** / **Print Monitors** / **Winlogon Notify**: varsayılan dışı
  giriş = izleme/enjeksiyon noktası → ŞÜPHELİ/KAN EMİCİ

### 12E.5 DNS seviyesi izleme (kind: dns)
- **NRPT (DnsPolicyConfig) kuralları**: belirli alan adları FARKLI DNS'e yönleniyor —
  tarayıcıda görünmez, wireshark'ta sadece sunucu farkıyla belli olur → KAN EMİCİ 9
- **DoH** (netsh dns show global): tüm DNS Cloudflare/Google'a → ŞÜPHELİ 6
- **WPAD** (AutoDetect=1): her ağda proxy yayın — URL sızıntı kanalı → ŞÜPHELİ 5

### 12E.6 Olay yönlendirme (kind: olay)
- **WEC abonelikleri** (wecutil es): logların DIŞ sunucuya akışı → KAN EMİCİ 9
- **Sysmon** (Sysmon64 servisi): derin süreç/ağ izleyici — kendin kurmadıysan biri
  seni adli-düzeyde izliyor → ŞÜPHELİ 7

### 12E.7 MITM sertifika altyapısı (kind: sertifika)
- `certutil -store AuthRoot` içinde Zscaler/Fortinet/Palo Alto/Sophos/Forcepoint/
  Blue Coat/SSL Inspection/MITM eşleşmesi → KAN EMİCİ 10: HTTPS trafiğin aradaki
  proxy'de KIRILIYOR (ev PC'sinde asla olmamalı; okul/iş imzası)

### 12E.8 x6 kimlik avı — GDID sınıfı 11 → 17
- **SusClientId/SusClientIdValidation** (WU cihaz kimliği — her rapor paketinde gider) → rotate
- **MediaPlayer PlayerID** (eski ama KALICI medya kimliği) → clear
- **Edge/Chrome Local State** user_experience_metrics.client_id (tarayıcı parmak izi) → rotate
- **Firefox datareporting client_id** → clear (kuruluysa)
- **OneDrive Accounts\Personal\cid** (hesap/portal kimliği) → rotate
- demo_absent bayrağı: Chrome/Firefox gibi "kurulursa olur" kimlikler dürüst vanilla
  modelinde YOK sayılır (sahte kan emici sayısı üretmez)

### 12E.9 x6 port bankası + ağ sınıflandırma
- +FCM 5229/5230 (5228 bloklanınca buna düşer) · +WSD 3702 · +WinRM 5985/5986
  (uzaktan komut kanalı — kapat) · +IPsec NAT-T 4500 · +PPTP 1723 → 43 port
- netmon: **DoH sağlayıcıları** (dns.google/cloudflare-dns.com/1.1.1.1/8.8.8.8) ayrı
  sınıf; **mtalk.google.com/fcm.googleapis** = FCM itme kanalı sınıfı

### 12E.10 x6 başlangıç kanalları + motor düzeltmeleri
- **UserInitMprLogonScript** (HKCU\Environment): Görev Yöneticisi'nde az aracın gördüğü
  GİZLİ logon betiği → KAN EMİCİ (herhangi bir değer = kurcalama işareti)
- **BootExecute** (Session Manager): guard = "autocheck autochk *" — token-sayı
  karşılaştırması: fazla token = hijack (disk-check kılığındaki kalıcılık)
- **Active Setup** StubPath: sistem dizini DIŞINDA olanlar DB-dışı ŞÜPHELİ
- registry_scan: REG_MULTI_SZ/REG_EXPAND_SZ desteği (BootExecute/LSA probe'ları için);
  0x içermeyen REG_SZ değerleri artık var sayılıyor (SusClientId gibi GUID değerleri
  eskiden sessizce "yok" oluyordu)
- demo_absent: DB girişi dürüst modelde yok sayılır (kimlik + başlangıç katmanları)
- MARATON KORUMA YAMASI: iz_deep.py merge'i identifiers/ports/startup tablolarını
  bilgi bankasıyla EZİYORDU (part 3, x6 girişleri 11 kimliğe geri döndü) → merge artık
  bilinmeyen ekstraları KORUR + x6_apply.py idempotent yeniden uygular (çift güvenlik)

### 12E.11 GOD döngüsü (x6)
```
bul --demo : 5.341 kan emici · 0/100   (vanilla: 18 aile açık)
bul --temiz:     0 kan emici · 100/100  (GOD SSS TIER — TÜM KAN EMİCİLER KAPALI)
kapat --dry : 5.349 adım (altyapı maddeleri: [altyapı] Enrollments/AppInit/WPAD/DoH...)
```

---

## 14. SÖZLÜK (kısa)

- **KAN EMİCİ**: veri toplayıp dışarı gönderen bileşen (telemetri ailesi).
- **BİLGİ**: zararsız ama Wireshark'ta "kaynağı belirsiz" görünen sınıf (NCSI, CRL).
- **ACL kilidi**: servisin `Start` değerini değiştirenlere izin reddi (WaaSMedicSvc panzehiri).
- **Autologger**: boot'ta otomatik başlayan ETW oturumu kaydı (kernel toplayıcı).
- **DODownloadMode=100**: Delivery Optimization'ı tamamen bypass eden değer.
- **NRPT**: Ad Çözümleme Politikası Tablosu — belirli alan adlarını farklı DNS sunucusuna
  yönlendiren gizli kural tablosu (DnsPolicyConfig).
- **WEC**: Windows Olay Toplama — olay günlüklerini dış sunucuya aktaran abonelik sistemi.
- **MITM kökü**: güvenilen kök sertifikalarına eklenmiş kurumsal dinleme sertifikası —
  HTTPS trafiği aradaki proxy'de çözer (Zscaler/Fortinet ailesi).
- **MDM kaydı**: cihazın bir yönetim sunucusuna (Intune/okul) kayıtlı olması — uygulama,
  konum, tarayıcı geçmişi görme + uzaktan silme yetkisi kanalı.

---

*Bu dosya `izleyiciFinder` ve IWX'in ortak yöntem kaynağıdır. DB güncellendiğinde
(`tools/db_enrich.py` ile Faz-4 IOC'leri işlendiğinde) bu dosya da güncellenir.*
