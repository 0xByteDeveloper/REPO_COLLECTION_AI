# ARAŞTIRMA: svchost → Microsoft bağlantıları — "IP'ler sürekli değişiyor", kapatınca internet gidiyor mu?

> v1.2.0 (x11 MS-IP AKILLI) araştırma raporu.
> Soru (kullanıcı, canlı izleme modu için):
> 1. *"Canlı izlemede herhangi bir browser veya uygulama veya servis veya otomatik zamanlayıcı
>    veya Windows Update güncelleme yapıyor mu?"*
> 2. *"svchost benden izinsiz Microsoft'a port veya bağlantı kuruyor mu? (Microsoft IP'lerine —
>    bu IP'ler sürekli değişiyor)"*
> 3. *"Bunu kapatabiliyor muyuz? Kapatınca sanki interneti kullanamıyoruz gibi. Ona da bak, araştır."*

---

## Kısa cevap

| Soru | Cevap |
|---|---|
| svchost izinsiz Microsoft'a bağlanıyor mu? | **EVET** — ama svchost tek bir şey değil, bir **kaptır**: içinde onlarca ayrı Windows servisi çalışır. Bağlantıyı kuran svchost'un İÇİNDEKİ servistir. izleyiciFinder bunu `atama` komutu ve canlı izlemede satır satır gösterir (DiagTrack = telemetri, wuauserv = Windows Update, WpnService = bildirim/WNS, Dnscache = DNS…). |
| Microsoft IP'leri gerçekten sürekli değişiyor mu? | **EVET — RESMÎ POLİTİKA.** Microsoft, tüm Azure/MS IP aralıklarını içeren **"Azure IP Ranges and Service Tags"** JSON dosyasını **haftalık** yeniler. Kullandığımız anlık görüntü: `ServiceTags_Public_20261207.json` (changeNumber 430). Microsoft'un WNS (bildirim) sayfası IP listesini **bilinçli olarak yayınlamaz**: *"IP address ranges will change periodically; because of this, they are not included on this page."* |
| Kanıtı ne? | Eski sabit listemizdeki **13.107.x (vortex telemetri ailesi)** ve **20.190.x / 20.191.x (WNS)** blokları **2026-12-07 resmî dosyasında YOK**. Sabit IP listesi ~1 haftada bayatlıyor. |
| Kapatabiliyor muyuz? | **EVET** — ama DOĞRU yöntemle: (1) **ALAN ADI (hosts 0.0.0.0) bloğu** — Microsoft IP rotasyonundan etkilenmez; (2) **servise özel güvenlik duvarı kuralı** (`svchost.exe -p TCP -svc DiagTrack` tarzı — yalnız o servisin svchost'u); (3) telemetri servisini kapatmak (DiagTrack…). |
| Kapatınca internet neden gidiyor? | Çünkü svchost'un **TAMAMINI** kapatırsan **DNS İstemcisi (Dnscache)**, **DHCP (Dhcp)** ve **Ağ Konum Farkındalığı (NlaSvc)** da ölür → bilgisayar adları (google.com vb.) IP'ye çözümlenemez → **internet "yok" gibi görünür** (bağlantı aslında çalışır, ad çözümleme ölür). Ayrıca NCSI bloklanırsa görev çubuğu "internet yok" ikonu basar — gerçek internet çalışsa da. **ÇÖZÜM: izleyiciFinder AKILLI KORUMA** — hayati servis taşıyan svchost'u asla kesmez, yalnız telemetri servislerini hedefler. |

---

## 1. svchost neden Microsoft'a bağlanıyor? (hangi servis, hangi amaç)

svchost.exe (Service Host) birden çok Windows servisinin aynı süreçte toplandığı bir **kaptır**.
Wireshark'ta "svchost.exe → Microsoft IP" görünümünün arkasındaki gerçek servisi bulmak için:

```
izleyiciFinder atama          # PID → svchost servis haritası (hangi svchost MS'ye bağlanıyor)
izleyiciFinder msip dene 13.104.144.16   # IP hangi resmî MS aralığında?
```

Canlı izlemede (3·MOD) her bağlantı satırında süreç adının yanında **parantez içinde svchost'un
içindeki servisler** yazılır — örn. `svchost.exe (DiagTrack)`.

### svchost içinde Microsoft'a bağlanan tipik hizmetler

| Servis (svchost içinde) | Ne yapıyor | Hüküm |
|---|---|---|
| **DiagTrack** (Bağlı Kullanıcı Deneyimleri ve Telemetri) | Kullanım/diagnostik verisi toplar → vortex uçlarına gönderir | **KAN EMİCİ** — kapatılır |
| **dmwappushservice** (WAP Push) | Telemetri/push mesajlaşma kanalı (klavye-dokunuş telemetri taşıyıcısı olarak da bilinir) | **KAN EMİCİ** — kapatılır |
| **WerSvc** (Windows Error Reporting) | Çökme raporlarını Watson uçlarına gönderir | **KAN EMİCİ** — kapatılır |
| **wuauserv / UsoSvc / DoSvc / BITS** (Windows Update ailesi) | Sana sorulmadan güncelleme arar/indirir; DoSvc eşler arası (diğer PC'lerden) dağıtır | **KAN EMİCİ** — kapatılır (2·KAPATAN) |
| **WpnService** (Windows Push Notification — WNS) | Mağaza/uygulama bildirimleri: `*.notify.windows.com:443` | Bilgi — kapatılırsa bildirimler ölür |
| **NlaSvc + netprofm** (Ağ Konumu/Listesi) | NCSI denetimi: `www.msftconnecttest.com` — "internet var mı" yoklama; profil belirleme | Bilgi — MASUM |
| **Dnscache** (DNS İstemcisi) | TÜM ad çözümlemesi (senin tarayıcın dâhil) | **HAYATİ** — ASLA kesilmez |
| **Dhcp** (DHCP İstemcisi) | Modemden IP adresi alımı | **HAYATİ** — ASLA kesilmez |
| **WinHttpAutoProxySvc** (WPAD) | Otomatik proxy bulma | HAYATİ (bazı ağlarda) |

## 2. Microsoft IP'lerinin haftalık rotasyonu (resmî kaynaklar)

- **Microsoft Download Center — Azure IP Ranges and Service Tags** (id=56519):
  Microsoft'un resmî açıklaması: *"Please download the new json file every week and perform the
  necessary changes at your site to correctly identify services running in Azure. New ranges
  appearing in the file will not be used in Azure for at least one week."*
  Yani: dosya **haftalık**, yeni aralıklar kullanımdan ≥1 hafta önce listeleniyor.
  <https://www.microsoft.com/en-us/download/details.aspx?id=56519>
- Bu haftanın dosyası: **ServiceTags_Public_20261207.json** (changeNumber 430) —
  3.398 servis etiketi, `AzureCloud` 3.853 ön ekli aralık, `AzureUpdateDelivery` (Windows
  Update teslim ağı) 184 aralık.
- **WNS (Windows Push Notification Service)**: Microsoft'un resmî geliştirici sayfası
  ("Adding WNS traffic to the firewall allowlist") IP aralıklarını sayfada **yayınlar ama
  bilinçli olarak periyodik değiştiğini** söyler ve indirilebilir dosyaya yönlendirir:
  *"IP address ranges will change periodically; because of this, they are not included on this
  page."* Sabit kalan şey **FQDN**'lerdir: `*.notify.windows.com`, `*.wns.windows.com` (port 443).
  <https://learn.microsoft.com/en-us/windows/apps/develop/notifications/push-notifications/firewall-allowlist-config>

### Rotasyonun kanıtı (bu projenin kendi verisiyle)

| Eski sabit liste (v1.1 öncesi sezgisel) | 2026-12-07 resmî dosyada |
|---|---|
| `13.107.x` — "vortex telemetri ailesi" | **YOK** (yerine 13.104.x bloğu geçmiş) |
| `20.190.x`, `20.191.x` — "WNS bildirim" | **YOK** (20.192.0.0/13 kalmış) |
| `13.104.x`, `52.114.x`, `157.55.x`, `157.56.x`, `65.55.x`, `64.4.x`, `40.90.x`, `23.103.x` | **VAR** (dokümante uç aileleri) |

**Sonuç:** IP listesiyle mücadele kaybedilen bir yarıştır. Bu yüzden izleyiciFinder'ın sırası:
1. **hosts 0.0.0.0 alan adı bloğu** (IP rotasyonundan bağışık — DNS düzeyinde uçlar ölür)
2. **servise özel giden güvenlik duvarı kuralı** (svchost'un adını değil, İÇİNDEKİ servisi hedefler)
3. **resmî MS IP aralıkları** yalnızca *sınıflandırma/tanıma* için (bloklama için değil):
   `msip` motoru 316 resmî CIDR ile (184'ü AzureUpdateDelivery = WU/DO) canlı akıştaki ham
   IP'lere "bu Microsoft'a mı gidiyor?" cevabini verir ve `msip guncelle` ile haftalık tazelenir.

## 3. "Kapatınca interneti kullanamıyoruz gibi oluyor" — neden ve doğru yöntem

### Yanlış yöntem (interneti bozan)
- svchost.exe'yi güvenlik duvarında **toplu** engellemek veya `taskkill` ile **hepsini** kesmek.
  **Sonuç:** DNS İstemcisi (Dnscache) ölür → hiçbir program ad çözümleyemez → "internet yok".
  Kullanıcı deneyimleri (forum kanıtları): Comodo forum — *"Disabling Windows' internet access via
  svchost.exe"* başlığında DNS istemcisi kapatılınca bağlantı kaybı anlatımı;
  Malwarebytes/ESET kullanıcıları — *"svchost'u blokladım, ağ erişimim koptu"*.
  <https://forums.comodo.com/t/disabling-windows-internet-access-via-svchost-exe/265951>
  <https://forums.malwarebytes.com/topic/156322-svchostexe-blocking-internet-access>
- NCSI'u (`msftconnecttest.com`) bloklamak: internet **çalışır** ama görev çubuğu "bağlantı yok"
  ikonu gösterir — "internet gitti" hissini ayrıca besler.

### Doğru yöntem (izleyiciFinder'ın uyguladığı — AKILLI KORUMA)
1. **Hayati servis taşıyan svchost ASLA kesilmez.** DB'de 7 hayati servis listesi:
   Dnscache, Dhcp, NlaSvc, nsi, WinHttpAutoProxySvc, Wcmsvc, netprofm.
   Otomatik engelleme açıkken bile bu svchost'lar kesilmez; olayda "AKILLI KORUMA: süreç
   KESİLMEDİ — DNS/ağ servisi taşıyor" yazar.
2. **Telemetri servisi tek tek kapatılır** (2·KAPATAN): DiagTrack, dmwappushservice, WerSvc…
   svchost'un kendisine dokunulmaz — servis içinde öldürülünce svchost o yükü bırakır.
3. **Uçlar hosts'ta 0.0.0.0** yapılır: Wireshark'ta bile telemetri uçlarına bağlantı kurulamaz;
   0.0.0.0 gecikme yaratmaz. Microsoft IP rotasyonundan etkilenmez (alan adı seviyesinde blok).
   - Yan etki notu: Defender bazen hosts bloğunu
     `SettingsModifier:Win32/PossibleHostsFileHijack` diye işaretleyebilir — Microsoft'un
     telemetri uçlarının 0.0.0.0 olduğunu görünce verdiği tepki; izleyiciFinder çıktısında
     kalem izi (marker) olarak görünür, silinmez. Kaynak: MS Q&A "SettingsModifier" konuları.
4. **Windows Update tamamen durdurulacaksa** WU üçlüsü + DoSvc + BITS `kapat --uygula --perm`
   ile kilitlenir (WaaSMedicSvc geri açma vektörüne karşı ACL + bekci).
5. **İstersen güncellemeyi yalnız "haber ver" moduna al:** akıllı kullanıcı wuauserv'u
   "elle" moduna alır; izleyiciFinder'ın 3·MOD GÜNCELLEME RADARI o an kimin güncelleme
   denediğini satır satır gösterir (tarayıcı/uygulama/servis/zamanlayıcı/WU).

## 4. Araca eklenen somut özellikler (v1.2.0)

| Özellik | Nerede |
|---|---|
| **MS-IP AKILLI motoru** — 316 resmî Microsoft CIDR'i (184 WU/DO + uç aileleri), gerçek CIDR eşleştirme (a.b.c.d/bits), gömülü anlık görüntü + `msip guncelle` ile haftalık resmî JSON | `src/msip.cpp` (yeni) · DB `ms_ip_ranges` · CLI `msip`, `msip guncelle`, `msip dene IP` |
| **AKILLI KORUMA** — 7 hayati servis listesi; hayati svchost asla taskkill edilmez (otomatik engelle açıkken de) | canlı izleme motoru + olay açıklamaları |
| **SVCHOST→MS olay tipi** — svchost Microsoft'a bağlanınca ayrı tür + içindeki servise göre hüküm (DiagTrack=KAN EMİCİ, Dnscache=BİLGİ/hayati) | canlı izleme akışı |
| **GÜNCELLEME RADARI** — "şu an kim güncelliyor?" panosu: WU üçlüsü+BITS/Do, Edge/Brave/Google güncelleyici servisleri, Firefox/NVIDIA bakım servisleri, zamanlayıcı güncelleme görevleri, çalışan güncelleme süreçleri — hepsi canlı anlık görüntüden | 3·MOD panel + `/api/canli/guncelleme` |
| **GÜNCELLEME DENEMESİ sayacı** — izinsiz güncelleme denemelerinin ayrı istatistiği | canlı izleme istatistik kutuları |
| **Panel bilgi kutusu** — svchost→Microsoft araştırmasının kısa özeti (IP rotasyonu kanıtı + internet gitme sebebi + AKILLI KORUMA) | 3·MOD üst bilgi kutusu |

## 5. v1.4.0 — "SÜREKLİ Microsoft'a bağlı svchost kim?" + NCSI PASİF MOD çözümü

> Kullanıcı gözlemi: *"svchostların biri mi sihost mu bi servis mi ne svchostla çalışıyo ama sürekli
> microsofta bağlı onu kapatınca internete bağlanamıyosun çok garip — bunu algılayabiliyor musun?"*
> Cevap: **EVET, artık adıyla anılıyor.** Sürekli Microsoft'a bağlı görünen 3 ayrı aktör vardır ve
> üçü de birbirinden FARKLIDIR:

| Aktör (svchost içinde) | Bağlantı şekli | Ne yapar | Kapatınca ne olur | Hüküm |
|---|---|---|---|---|
| **WpnService** (Windows Push Notification) | `*.notify.windows.com:443` — **SÜREKLİ AÇIK** (kalıcı bağlantı) | Mağaza/uygulama bildirimlerini taşır | **İnternet ASLA etkilenmez** — yalnız bildirimler ölür. İşte senin "sürekli bağlı" gözleminin ASIL SAHİBİ budur | Bilgi — istersen 4·OPTIMIZER "WpnService" ile kesilir (CIS Windows 11 kıyaslama seti de "Disabled" önerir) |
| **NCSI** (NlaSvc/NcsiSvc) | `www.msftconnecttest.com` + `dns.msftncsi.com` — **periyodik yoklama** (30 dk - 6 saat) | "İnternet var mı?" ölçer — internet taşıyıcı DEĞİLDİR | Windows "internet yok" ikonu basar, UWP/Store uygulamaları bağlanmayı REDDER (gerçekte bağlantı çalışır) — "internet gitti" HİSSİ budur | Hayati — ASLA kapatılmaz (8 hayati servis listesinde); MS trafiği NCSI PASİF MOD ile sıfırlanır |
| **Dnscache** (DNS İstemcisi) | SENİN tarayıcın adına DNS sorgusu (Microsoft'a değil) | google.com → IP çevirisi | Tüm programlar ad çözümleyemez → **internet gerçekten ölür** (tarayıcılar açılmaz) | HAYATİ — AKILLI KORUMA asla kesmez |
| **Dhcp** | Modemle (67/68) konuşur | IP adresi alımı | Ağ yenilenince bağlantı düşer | HAYATİ — AKILLI KORUMA asla kesmez |

### NCSI PASİF MOD — "kapatmadan sıfırlama" (v1.4.0 çözümü, MS resmî)
Senin istediğin tam olarak bu: **servisi kapatmadan Microsoft'a giden tek paketi kesmek.**

```cmd
:: 4·GENİŞ OPTİMIZER → SIFIR GÜVEN → "NCSI pasif mod" (tek tık) — arka planda bu çalışır:
reg add "HKLM\SYSTEM\CurrentControlSet\Services\NlaSvc\Parameters\Internet" /v EnableActiveProbing /t REG_DWORD /d 0 /f
```
- **Nasıl çalışır:** `EnableActiveProbing=0` → Windows aktif yoklamayı bırakır, **PASİF yoklamaya** geçer:
  MS resmî dokümanı: "The system relies on passive probing... uses network statistics such as
  recently sent/received packets, TTL values" — yani bağlantı durumunu SENİN gerçek trafiğinin
  akışından çıkarır. Microsoft'a TEK PAKET gitmez.
- **Neden güvenli:** NCSI servisi çalışmaya devam eder → "internet yok" ikonu felaketi yaşanmaz,
  UWP/Store reddetmez. (Aktif yoklama kapatıldığında ikonun ilk tespiti ~15-30 sn gecikebilir —
  PassivePollPeriod=15s varsayılan; ilk gerçek trafikle ikon düzelir.)
- **Çift kilit (opsiyonel):** 4·OPTIMIZER "NCSI uçlarını hosts'a yaz" — msftconnecttest.com +
  dns.msftncsi.com ailesini hosts'ta 0.0.0.0'a çiviler; pasif mod bir güncellemeyle yenilense bile
  yoklama DNS düzeyinde boğulur.
- Kaynak: <https://learn.microsoft.com/en-us/troubleshoot/windows-server/networking/troubleshoot-ncsi-guidance>

### DoH kilidi — hosts'u atlayan şifreli DNS (v1.4.0)
Windows 11'in ve tarayıcıların DoH'u hosts dosyasını atlayabilir. SIFIR GÜVEN kategorisi iki
kilit birden vurur: (1) `netsh dnsclient set global doh=no` (resmî: istemcide DoH yasaklar),
(2) bilinen DoH IP'lerine (1.1.1.1/8.8.8.8/9.9.9.9...) 443(TCP+QUIC) + 853(TCP=DoT) giden engeli —
düz DNS (53) serbest kalır, internet bozulmaz.
Kaynak: <https://learn.microsoft.com/en-us/windows-server/administration/windows-commands/netsh-dnsclient>

### DEFAULT-DENY giden duvar — "Microsoft'a %0.1 şans" (v1.4.0)
Tüm bu maddelerin ÜSTÜNE fiziksel çözüm: izin listesi dışında her giden bağlantı engellenir
(`blockoutbound`). Yarın Microsoft yeni bir telemetri ucu eklerse — **zaten kapalıdır**, çünkü
beyaz listede değil. İzinler: yerel ağ DNS/DHCP/NTP + tarayıcılar. Detay ve 9-madde puan dökümü:
`docs/PUANLAMA_basari_analizi.md` bölüm 6-7.

### v1.4.0'da araca eklenen somut özellikler (bu soru için)

| Özellik | Nerede |
|---|---|
| **WPN/WNS tanıma** — svchost (WpnService) → notify.windows.com bağlantısı "BİLGİ — SÜREKLİ BAĞLI KANAL" olarak adlandırılır, otomatik kesilmez | canlı izleme olay akışı |
| **NCSI olay açıklaması** — NCSI bağlantısında "servis ASLA kapatılmaz; MS trafiği için NCSI pasif mod" yönlendirmesi | canlı izleme olay akışı |
| **SIFIR GÜVEN kategorisi** — NCSI pasif mod · NCSI hosts çift kilidi · DoH kapat · DoH IP engeli · WpnService kapat · DEFAULT-DENY giden duvar (geri al komutlarıyla) | 4·GENİŞ OPTİMIZER (winutil Optimizer tarzı geniş menü) |
| **8 hayati servis** — NcsiSvc hayati listeye eklendi (kapatınca Windows 'internet yok' der) | AKILLI KORUMA (msip motoru) |
| **9-madde puan dökümü + %100 merdiveni** — 91 → 96 → 99,9 → fizik | `docs/PUANLAMA_basari_analizi.md` bölüm 6-7 |

## 6. Kaynaklar

1. Microsoft Download Center — Azure IP Ranges and Service Tags (haftalık):
   https://www.microsoft.com/en-us/download/details.aspx?id=56519
   — *"Please download the new json file every week… New ranges appearing in the file will not
   be used in Azure for at least one week."*
2. Microsoft Learn — Adding WNS traffic to the firewall allowlist (WNS FQDN + VIP/JSON):
   https://learn.microsoft.com/en-us/windows/apps/develop/notifications/push-notifications/firewall-allowlist-config
   — *"IP address ranges will change periodically; because of this, they are not included on
   this page."*
3. Microsoft Q&A — "How can I turn off Telemetry?" (DiagTrack + AllowTelemetry=0 kapatma):
   https://learn.microsoft.com/en-us/answers/questions/459823/how-can-i-turn-off-telemetry
4. Microsoft Learn — Configure Windows diagnostic data (AllowTelemetry politikaları):
   https://learn.microsoft.com/en-us/windows/privacy/configure-windows-diagnostic-data-in-your-organization
5. Comodo forumu — svchost'u toptan kapatma denemesi → DNS/erişim kaybı (yanlış yöntem kanıtı):
   https://forums.comodo.com/t/disabling-windows-internet-access-via-svchost-exe/265951
6. Malwarebytes forumu — svchost bloklanınca ağ erişimi kaybı (yanlış yöntem kanıtı):
   https://forums.malwarebytes.com/topic/156322-svchostexe-blocking-internet-access
7. Microsoft Q&A — hosts dosyasında telemetri bloğu SettingsModifier:Win32/
   PossibleHostsFileHijack olarak işaretleniyor (yan etki):
   https://learn.microsoft.com/en-us/answers/questions/3816415/settingsmodifier-win32-possiblehostsfilehijack
8. Reddit r/AskNetsec — "SvcHost persistently connecting to Azure IP?" → VirusTotal: IP'nin
   Windows Push Notification Service'e (WNS) ait olduğu:
   https://www.reddit.com/r/AskNetsec/comments/e0015b/svchost_persistently_connecting_to_azure_ip
9. Bu projenin resmî anlık görüntüsü: `ServiceTags_Public_20261207.json` (changeNumber 430) —
   DB `ms_ip_ranges.kaynak` alanına gömülü.
10. MS Learn — NCSI troubleshooting guidance (EnableActiveProbing, pasif yoklama, probe uçları):
    https://learn.microsoft.com/en-us/troubleshoot/windows-server/networking/troubleshoot-ncsi-guidance
    — *"The system relies on passive probing to determine network connectivity… uses network
    statistics such as recently sent/received packets, TTL values."* (v1.4.0 NCSI pasif modun dayanağı)
11. MS Learn — netsh dnsclient (`set global doh=no`: "Forbids the use of DoH by the DNS client"):
    https://learn.microsoft.com/en-us/windows-server/administration/windows-commands/netsh-dnsclient
12. MS Learn — netsh advfirewall (firewallpolicy = varsayılan giden davranışı yapılandırır):
    https://learn.microsoft.com/en-us/windows-server/administration/windows-commands/netsh-advfirewall
13. Tenable CIS Windows 11 kıyaslama seti — WpnService 'StartupType Disabled' önerisi:
    https://www.tenable.com/audits/items/CIS_Microsoft_Windows_11_Stand-alone_v5.0.0_L2.audit:587f6013de8c3a8688a66ec233e378d1
14. MS Learn — Windows Push Notification Services (WNS) overview (bildirim kanalı):
    https://learn.microsoft.com/en-us/windows/apps/develop/notifications/push-notifications/wns-overview
