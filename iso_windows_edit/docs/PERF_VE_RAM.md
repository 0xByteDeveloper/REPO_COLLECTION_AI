# PERF VE RAM — Editli Windows'ların Yöntemleri + Telemetrinin Tam Kapanışı

> x3 / x3.1 / x3.2 / x3.3 görevlerinin teknik dökümü.
> Kaynaklar: resmî MS dokümanları, Atlas/Revi yapılandırmaları, FR33THY ölçüm
> disiplini, MS Q&A + forum vakaları (linkler KAYNAK_ESLEME.md'de) ve **kullanıcının
> bizzat yaşadığı gözlemler** (kaynak yöneticisinde svchost, Wireshark'ta belirsiz trafik,
> update'in zorla geri açılması). Tümü IWX veri tabanına işlendi: `perf.json`,
> `svchost.json`, `wu_watchdog.json`, `drivers.json`, `vanilla.json`.

---

## 1. Editli Windows'lar RAM'i nasıl düşürüyor? (x3)

Atlas/Revi/Tiny11'in gerçek yöntemleri — hepsi IWX'de `perf.json` olarak modüle edildi:

| # | Yöntem | RAM kazancı | Risk | IWX tier |
|---|---|---|---|---|
| 1 | Servis budama (DiagTrack, Xbox, MapsBroker, SysMain...) | 200-600 MB | işlev kaybı seçime bağlı | safe/aggressive |
| 2 | Bileşen sökümü (appx + DISM paketleri) | 300-1000 MB | geri yüklenemez (ISO'da) | aggressive |
| 3 | Widgets + Copilot + Recall kapatma | 300-700 MB | yok | safe |
| 4 | SysMain/Superfetch + Prefetcher kapatma (SSD) | 100-300 MB | HDD'de ilk açılış yavaşlar | perf |
| 5 | WSearch indeksleme kapatma | 100-500 MB | dosya araması gider | perf |
| 6 | Bellek sıkıştırma kapatma (Disable-MMAgent -mc) | CPU kazancı | 8GB altı RAM'de ters teper | perf |
| 7 | Görsel efekt/transparanlık kapatma (DWM) | 50-150 MB | görsellik | safe |
| 8 | Edge StartupBoost + arka plan kapatma | 100-300 MB | Edge açılışı yavaşlar | safe |
| 9 | OneDrive sökümü | 100-400 MB | bulut eşitleme gider | aggressive |
| 10 | VBS/HVCI kapatma | 200-400 MB + CPU %5-15 | **GÜVENLİK KAYBI** | extreme |
| 11 | CPU mitigasyonları kapatma (Spectre/Meltdown) | CPU %3-10 | **GÜVENLİK KAYBI** | extreme |
| 12 | svchost ayrıştırma eşiği (SvcHostSplitThresholdInKB) | 100-300 MB (≤4GB RAM) | servis izolasyonu azalır | perf |
| 13 | GameDVR/Game Bar kapatma | 100-200 MB | oyun kaydı gider | safe |
| 14 | Update hattı kilidi (DoSvc/TiWorker patlamaları yok) | 100-300 MB | güncelleme alınmaz | update |

**FR33THY kuralı (bizim de prensibimiz):** her tweak ÖLÇÜLMEDEN uygulanmaz.
Önce taban ölç, tweak'ı uygula, sonra tekrar ölç (`iwx verify` + Görev Yöneticisi
bellek grafiği). Kazanç yoksa geri al.

**Gerçekçi hedefler:**
- Windows 11 vanilla boşta: ~4-6 GB (16 GB sistemde)
- aggressive profil + update kilidi: ~2-2,5 GB
- Her şey + extreme (güvenlik feda): ~1,5 GB
- 1 GB altı: Windows 10 LTSC tabanına veya MinWin benzeri deneysel soyutlamaya inmek gerekir

---

## 2. "Windows 7'yi 100 MB'a düşürmek" mümkün mü? (x3)

**Cevap: evet — ama kanıt amaçlı bir kabuk, günlük kullanım değil.**

| Bulgu | Değer | Kaynak |
|---|---|---|
| Tiny7 (XenoPanther PoC) | **69 MB diskte açılıyor**, masaüstü geliyor | windowsforum.com (Kas 2025) |
| Tiny7 (2015 sürümü) | **88,4 MB RAM** ile çalışıyor | reddit r/windows |
| Windows ThinPC (resmî) | Windows Embedded Standard 7 SP1 türevi; düşük donanım için MS'un kendisinin budanmış W7'si | archive.org/betawiki |
| Pratik alt sınır (kullanılabilir) | ~300-500 MB RAM (ThinPC + NTLite) | sevenforums |

**69 MB'a nasıl inildi:**
1. Cerrahi budama: gelen kutusu uygulamaları, opsiyonel servisler, **fontlar**,
   dil paketleri, kullanıcı modu çalışma zamanı kütüphaneleri (MSVCRT), shell
   yardımcıları (shell32, comdlg32, comctl32), ses/GPU/Wi-Fi sürücü yığınları
2. Agresif sıkıştırma: LZX/LZMS (CompactOS tarzı) — dosyalar diskte sıkışık,
   çalıştırılırken açılır
3. Fedalar: WinSxS servis iskeleti yok → güncelleme alamaz; "genuine" değil
   uyarısı; **"neredeyse hiçbir şey çalışmaz"** (yaratıcının kendi ifadesesi);
   çalıştırmak için eksik DLL'leri elle geri koymak gerekir

**Sonuç:** 100 MB RAM *mümkün* (kanıtlandı) ama tek başına IWX bunu hedeflemez —
IWX hedefi **kullanılabilir** sistemin minimum izidir (2-2,5 GB Windows 11).
Tiny7 tarzı soyutlama isteyene yol haritası: NTLite ile ThinPC tabanı + IWX
kapanış matrisi.

---

## 3. Performansı yiyen VE bizi loglayan bileşenler (x3.1)

Çift etiketli liste — hem RAM/CPU hırsızı hem veri toplayıcı olanlar kalın:

| Bileşen | Perf etkisi | Loglama/gizlilik | IWX'de |
|---|---|---|---|
| **DiagTrack (Connected User Experiences and Telemetry)** | RAM ~50-150 MB | **ana telemetri upload motoru** | servis safe tier |
| **WerSvc + OCA (Watson)** | arka plan döküm yazma | **çökme dökümlerini Microsoft'a yükleme** | servis safe + svchost eşleme |
| **Compatibility Appraiser + CompatTelRunner** | disk/CPU taramaları | **kurulu program kullanım telemetrisi** | görev safe + firewall |
| **CEIP görevleri (Consolidator/UsbCeip/Autochk\Proxy)** | küçük | **CEIP veri yükleme** | görev safe |
| **SysMain/Superfetch** | SSD'de gereksiz RAM/CPU | kullanım deseni ön-yükleme (yerel analiz) | servis perf tier |
| **WSearch (SearchIndexer)** | RAM 100-500 MB + disk | **arama/bing sorguları + konum** | servis perf + Bing policy |
| Widgets (Win11) | RAM 100-300 MB | **haber akışı ilgi profili** | policy safe |
| Copilot | RAM 100-200 MB | **bulut AI — veri işleme** | policy safe |
| **Recall (Copilot+ PC)** | RAM + GB'larca disk | **ekran görüntüsü veritabanı!** | policy safe |
| GameDVR/Game Bar | FPS kaybı + RAM | arka plan kayıt zinciri | policy safe |
| **DoSvc (Delivery Optimization)** | bant genişliği + CPU | **update P2P — başkalarına upload** | update tier |
| Defender (MsMpEng + WdFilter) | RAM 200-600 MB + her dosya erişimi taraması | bulut örnek gönderimi (maproxy) | extreme tier — bilinçli |
| Edge (arka plan) | RAM 100-300 MB | ECS deneyi + tanılama + kişiselleştirme | Edge policy seti |
| NVIDIA NvTelemetry/NvContainer | küçük | **sürücü telemetri paketi** | servis safe/choice |
| .NET NGEN görevleri | arka plan CPU tekeli | - | görev aggressive |
| Xbox servisleri (5 adet) | RAM ~100 MB | oyuncu profil verisi | servis aggressive |
| OneDrive | RAM 100-400 MB + filtre sürücüsü | bulut telemetri | aggressive |
| Telefony/CDPUserSvc eşitleme | RAM ~50-150 MB | cihazlar arası telemetri | aggressive |
| ETW Autologger (Diagtrack-Listener, SQMLogger) | açılışta iz yükleme | **kernel tarafı olay toplama** | registry safe (x3.3) |

---

## 4. Telemetrinin hepsi — katman katman kapanış (x3.2)

IWX kapanış matrisi 102 politika + 48 servis + 45 görev + 1312 alan adı; katman sırası:

```
1. KAYIT DEFTERİ   AllowTelemetry=0, Cortana/ReklamID/Etkinlik geçmişi/Recall/Copilot...
2. SERVİSLER       DiagTrack, WerSvc, dmwappush, CEIP taşıyıcıları → Start=4 + ACL
3. GÖREVLER        Appraiser, Consolidator, UsbCeip, FamilySafety, Flighting...
4. ETW/AUTOLOGGER  Diagtrack-Listener + SQMLogger Start=0 (kernel tarafı)
5. APPX            41 bloatware sökümü + 6 korunan
6. HOSTS           347 spy + 399 extra + 28 üçüncü parti alan adı → 0.0.0.0
7. FIREWALL        svchost → MS blokları, CompatTelRunner çalıştırma izni DENY
8. UPDATE HATTI    538 update alan adı + 3 kuşak servis kilidi + watchdog
9. 3. PARTİ        NVIDIA, VS/Office (VSCEIP anahtarları), Edge policy, Chrome görevleri
10. DOĞRULAMA      tshark döngüsü → kalan trafiği sınıfla → kaçak varsa düzelt
```

Kalıntı idaresi: beyaz liste (login, saat, sertifika uçları) bilinçli açık bırakılır —
`verify` çıktısında "beklenen" olarak işaretlenir.

---

## 5. Senin bizzat gördüğün hileler — sistemleştirilmiş hâli (x3.3)

### 5.1 "svchost sürekli Microsoft'a veri gönderiyor" — DOĞRU, çözüm atıf

svchost.exe bir **kılıftır**: onlarca servisi tek süreçte barındırır. Kaynak
yöneticisinde "svchost ağ kullanıyor" görürsen suçlu svchost değil, **içindeki
servistir**. IWX bunu otomatikleştirir (`iwx list svchost`, `iwx monitor net`,
audit raporunun "svchost ağ atfı" bölümü):

| Servis (svchost içinde) | Grup | Nereye bağlanır | Ne gönderir |
|---|---|---|---|
| **DiagTrack** | -k utcsvc | vortex/watson/umwatson.events.data | **tanılama verisi — 1 numaralı kaynak** |
| **WerSvc** | -k WerSvcGroup | oca.telemetry.microsoft.com | çökme dökümü (MS Q&A 2577226'daki vaka) |
| **DoSvc** | -k NetworkService | do.dsp/dl.delivery.mp | update P2P — upload bile yapar |
| **wuauserv** | -k netsvcs | update/fe2.update | update indirmesi |
| **BITS** | -k netsvcs | (genel aktarıcı) | update + telemetri upload altyapısı (tenforums vakası: BITS kapatınca "svchost veri kullanımı" bitti) |
| CDPUserSvc | -k LocalService | cdp, settings-win.data | cihaz eşleme telemetrisi |
| NlaSvc | -k NetworkService | msftconnecttest + dns.msftncsi | NCSI sondası — 30 sn'de bir |
| W32Time | -k LocalService | time.windows.com | saat senkronu (zararsız) |

**Algoritma:** `netstat -ano` → svchost PID'lerini bul → `tasklist /svc` ile
PID→servis eşle → uzak adresi alan adına çevir → servis tier'ına göre kapat +
ucu hosts/firewall'dan kes → watchdog'a ekle.

### 5.2 Zamanlayıcı ile veri toplayıp göndermeler

CEIP/Appraiser ailesi: `\Microsoft\Windows\Application Experience\*`,
`...\Customer Experience Improvement Program\*`, `Autochk\Proxy`,
`Flighting\FeatureUsage`, `Windows Error Reporting\QueueReporting` — hepsi
`iwx gen powershell` çıktısında tek tek `Unregister-ScheduledTask` ile silinir.
Görevler silinse bile **Windows bunları yeniden kaydedebilir** → bu yüzden
watchdog sadece servisleri değil UpdateOrchestrator görev klasörünü de denetler.

### 5.3 "Update'i kapatsam bile zorla açıyor" — WaaSMedicSvc gerçeği

Gözlemin birebir doğru: **WaaSMedicSvc (Windows Update Medic), wuauserv'i
"onarmak" için geri açar** (her açılışta + günde birkaç kez — MS Q&A 3154697,
4119490'da binlerce kullanıcı aynı şikâyet). IWX'in 3 kuşak kilidi:

1. **Servis:** wuauserv, UsoSvc, DoSvc, BITS + WaaSMedicSvc **iki registry
   konumunda** Start=4 (CurrentControlSet + ControlSet001 — tek konum yetmez)
   + ACL DENY (Everyone anahtara erişemez → Windows bile geri yazamaz)
2. **Görev:** `\Microsoft\Windows\WaaSMedic\PerformRemediation` +
   UpdateOrchestrator görev klasörü ACL'si (silinse yeniden kayıt edilemesin)
3. **Ağ:** 538 update alan adı hosts + svchost firewall kuralları — servis
   bir şekilde açılsa bile **uç noktaya bağlanamaz** (sigorta katmanı)

Artı **IWX-Watchdog** (gen watchdog ile üretilir): 5 dakikada bir denetler,
geri açılmışsa kapatır + ACL'yi yeniler + `ProgramData\IWX\watchdog.log`'a yazar.

### 5.4 Wireshark'ta "kaynağı belirsiz" Microsoft/Windows/Google trafiği

| Ne görüyorsun | Aslında ne | Kapatma |
|---|---|---|
| 30 sn'de bir msftconnecttest.com HTTP GET | **NCSI sondası** (bağlantı var mı kontrolü) | EnableActiveProbing=0 |
| DNS sorguları dns.msftncsi.com | NCSI'nin DNS ayağı | aynı anahtar |
| LLMNR/NBNS (5355/137) çoklu yayın | yerel ad çözümlemesi — gürültü + zehirlenme saldırısı | EnableMulticast=0 |
| SSDP/mDNS (1900/5353) | UPnP/DLNA keşfi | SSDPSRV + upnphost servisi |
| SNI'sız 443 paketleri | genelde Sistem süreçleri; **TLS SNI alanına bak** (Wireshark: tls.handshake.extensions_server_name) | pktmon ile atıf |
| time.windows.com NTP | saat senkronu — zararsız | W32Time (isteğe bağlı) |
| crt.verisign/crl.microsoft.com | sertifika iptal listesi — normal | dokunma |
| Google'a düzenli trafik | **Chrome güncelleyici görevleri + Chrome telemetri** | GoogleUpdate görevleri + thirdparty hosts |

**Atıf aracı:** `pktmon` (Windows 10+ yerleşik): `pktmon start --comp nics
--pkt-size 128 -f iwx.etl && pktmon stop && pktmon etl2pcap iwx.etl` →
hangi **bileşen** trafiği üretiyor, Wireshark'ta süreç/sürücü seviyesinde görünür.
Kernel tarafı bile kaçmaz — IWX `drivers.json`'da tarif edildi.

### 5.5 Kernel tarafı — dürüst teknik gerçek

**Windows'ta kernel modda koşan ayrı bir "telemetri sürücüsü" YOKTUR.**
Veri TOPLANMASI kernel'de **ETW (Event Tracing for Windows)** oturumlarıyla
yapılır; YÜKLENMESİ kullanıcı modu servisleriyle (DiagTrack/BITS). Yapılacaklar:

1. **Autologger kapat:** `AutoLogger-Diagtrack-Listener` ve `SQMLogger`
   anahtarlarına `Start=0` (registry.json'da safe tier) → kernel tarafı
   olayı toplayacak dinleyicisiz kalır
2. **Sürekli kernel izi kontrolü:** `logman query sessions` — "Circular Kernel
   Context Logger" hatası alıyorsan bir tanılama oturumu açık kalmıştır
   (WPR/xperf); `logman stop "Circular Kernel Context Logger" -ets`
3. **Filtre sürücülerini denetle:** `fltmc filters` + `driverquery /v` —
   WdFilter (Defender) performansın en büyük tekil etkisi (extreme tier);
   **Sysmon64 görürsen kurumsal izleme var**; imzasız sürücü = kırmızı bayrak
   (`sigverif`, `pnputil /enum-drivers`)
4. **"Kernel telemetri sürücüsünü silin" diyen sayfa görürsen:** yanlış bilgi
   veya kötücül yazılımdır — kernel tarafında silinecek şey değil, kapatılacak
   oturum vardır. 3. parti şüpheli sürücü hariç (ve onda da önce araştır,
   yanlış silme BSOD/önyükleme kaybı demektir)

NVIDIA/GPU sürücüleri (nvlddmkm) kernel'de koşar ama **veri göndermez**;
gönderen kullanıcı modu NvTelemetry/NvContainer servisleridir — servis
listesinde kapanır (sürücü çalışmaya devam eder).

---

## 6. Uygulama sırası (önerilen akış)

```
1. iwx selfcheck                          # veri tabanı sağlam mı
2. iwx gen powershell -o IWX-Apply.ps1    # gözden geçir
3. (yönetici) IWX-Apply.ps1               # uygula — geri alma noktasıyla
4. iwx gen watchdog -o IWX-Watchdog.ps1   # bekçiyi kur (schtasks ...)
5. iwx verify --seconds 120               # tshark ile doğrula
6. iwx verify delta                       # reboot sonrası regresyon kontrolü
7. iwx gui                                # 127.0.0.1:boş-port — panel + raporlar
```

Güvenlik uyarıları (update kilidi, VBS/Defender extreme tier) için:
`docs/GUVENLIK_UYARILARI.md` — her extreme satırı bilinçli imza ister.
