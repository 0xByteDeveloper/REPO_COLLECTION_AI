# Cantsee — "Bizi İzleyemesinler": Windows + Uygulama + Ağ + Tarayıcı Anti-Takip Araştırması

> **Tarih:** 7 Aralık 2026
> **Amaç:** Windows'un, Microsoft'un, Google'ın, Visual Studio'nun, Edge'in ve arka plandaki her şeyin seni izlemesini kesmek — Wireshark'ta gördüğün o giden TCP/HTTP/DNS trafiğini sıfıra indirmek.
> **Yöntem:** GitHub API ile 59 sorgu × 2 sıralama (yıldız + güncellik), 3.063 benzersiz repo tarandı; 5 kuruluşun (Atlas-OS, meetrevision, Ameliorated-LLC, ungoogled-software, ramensoftware) tüm depoları tek tek incelendi; WindowsSpyBlocker'ın resmî engel listeleri (spy/extra/update) indirildi; resmî siteler ve Microsoft dokümanları doğrulandı.
> **Kardeş dokümanlar:** [Arastirma.md](Arastirma.md) (ISO editörleri kataloğu) · [DEV_Arastirma.md](DEV_Arastirma.md) (tam telemetri kapanış listesi + tek proje mimarisi)

---

## İçindekiler

1. [Kim, Nereden İzliyor? (Katman Modeli)](#1-kim-nereden-izliyor-katman-modeli)
2. [Katman 1 — Sistem Telemetri Kesiciler](#2-katman-1--sistem-telemetri-kesiciler)
3. [Katman 2 — Hosts + DNS Kara Listeleri](#3-katman-2--hosts--dns-kara-listeleri)
4. [Katman 3 — Ağ Geneli DNS Çözümleyiciler](#4-katman-3--ağ-geneli-dns-çözümleyiciler)
5. [Katman 4 — Uygulama Bazlı Güvenlik Duvarı (giden trafik)](#5-katman-4--uygulama-bazlı-güvenlik-duvarı-giden-trafik)
6. [Katman 5 — İzleme ve Kanıtlama (Wireshark katmanı)](#6-katman-5--izleme-ve-kanıtlama-wireshark-katmanı)
7. [Katman 6 — Tarayıcı ve Arama (Google katmanı)](#7-katman-6--tarayıcı-ve-arama-google-katmanı)
8. [Katman 7 — Uygulama Telemetrisi (Visual Studio / Office / NVIDIA)](#8-katman-7--uygulama-telemetrisi-visual-studio--office--nvidia)
9. [Edge'i Etkisizleştirme](#9-edgei-etkisizleştirme)
10. [Evin Diğer Casusları (LG TV, Xiaomi...)](#10-evin-diğer-casusları-lg-tv-xiaomi)
11. [Gizli Mücevherler (düşük yıldız, yüksek değer)](#11-gizli-mücevherler-düşük-yıldız-yüksek-değer)
12. [Senaryo Önerileri — Senin Hedefin İçin Yığın](#12-senaryo-önerileri--senin-hedefin-için-yığın)
13. [Kaynaklar](#13-kaynaklar)

---

## 1. Kim, Nereden İzliyor? (Katman Modeli)

"Wireshark'ta giden veriler" tek bir kaynaktan gelmez. İzleme 6 katmanda olur; hepsini tek araçla kapatamazsın, **her katmana bir kalkan** gerekir:

| Katman | Seni izleyen | Bu dokümandaki bölüm |
|---|---|---|
| 1. İşletim sistemi | Windows tanılama verisi (DiagTrack), CEIP, Watson, Reklam Kimliği | Bölüm 2 (+ DEV doc) |
| 2. Uygulamalar | Edge, Visual Studio, Office, .NET CLI, NVIDIA sürücüsü | Bölüm 8-9 |
| 3. Tarayıcı | Google/Chrome ölçümleri, parmak izi (fingerprint), ziyaret takibi | Bölüm 7 |
| 4. DNS | Operatörün gördüğü her alan adı + cihaz (TV/telefon) telemetrisi | Bölüm 3-4, 10 |
| 5. Ağ (giden) | Arkaplanda bağlanan her sürecin TCP/UDP trafiği | Bölüm 5 |
| 6. Doğrulama | "Gerçekten kesildi mi?" ölçümü — Wireshark, Sniffnet | Bölüm 6 |

**Kritik ilke:** Katman 1-2'yi ISO editörleriyle (Arastirma.md) kurulumdan önce kesersin; Katman 3-5'i kurulumdan sonra kalıcı kalkanlarla kesersin; Katman 6 ile kanıtlarsın. Teknik detayların tamamı (kayıt defteri anahtarları, servisler, alan adları) [DEV_Arastirma.md](DEV_Arastirma.md)'de.

---

## 2. Katman 1 — Sistem Telemetri Kesiciler

### 2.1 Açık kaynak devleri (7 Aralık 2026 yıldızları)

| Araç | ★ | Son push | Lisans | Öne çıkanlar |
|---|---|---|---|---|
| [Raphire/Win11Debloat](https://github.com/Raphire/Win11Debloat) | 64.826 | 5 Ara 2026 | MIT | Tek satır kurulum; Copilot/Recall temizliği; **audit mode**; ayar dışa/içe aktarma |
| [ChrisTitusTech/winutil](https://github.com/ChrisTitusTech/winutil) | 67.256 | 7 Ara 2026 | — | Tweak+program vitrini; MicroWin ile ISO üretimi (Arastirma.md'de) |
| [Hellzerg/Optimizer](https://github.com/Hellzerg/Optimizer) | 18.522 | 29 Kas 2026 | GPL-3.0 | Portable, 400+ tweak, gizlilik+performans, çok dil (Türkçe dahil) |
| [memstechtips/Winhance](https://github.com/memstechtips/winhance) | 15.500 | 5 Ara 2026 | PolyForm | Debloat + tweak + **ISO üretimi (WIMUtil)** + unattended tek çatı |
| [itsfatduck/optimizerDuck](https://github.com/itsfatduck/optimizerDuck) | 14.028 | 6 Ara 2026 | — | 2026'nın sürprizi; performans+gizlilik, inanılmaz hızlı büyüyor |
| [farag2/Sophia-Script-for-Windows](https://github.com/farag2/Sophia-Script-for-Windows) | 10.013 | 2 Ara 2026 | MIT | "GitHub'daki en gelişmiş PowerShell ince ayar modülü"; Win10/11+LTSC; GUI: [SophiApp](https://github.com/Sophia-Community/SophiApp) (5.256 ★) |
| [bmrf/tron](https://github.com/bmrf/tron) | 6.631 | 30 Eki 2026 | — | Toplu onarım+temizlik+debloat senaryosu (senin "her şeyi kapat" hedefine en yakın tek script) |
| [builtbybel/Bloatynosy](https://github.com/builtbybel/Bloatynosy) | 5.951 | 11 Kas 2026 | — | "The Windows debloater"; AI/reklam temizliği |
| [undergroundwires/privacy.sexy](https://github.com/undergroundwires/privacy.sexy) | 6.200 | 13 Şub 2026 | AGPL-3.0 | Web arayüzünde tıklayarak **kişisel kapanış scripti üret** (kaynak kodu okuyabilirsin) |
| [crazy-max/WindowsSpyBlocker](https://github.com/crazy-max/WindowsSpyBlocker) | 5.243 | 25 Kas 2026 | MIT | **Bu dokümanın yıldızı** — aşağıda detay |
| [HotCakeX/Harden-Windows-Security](https://github.com/HotCakeX/Harden-Windows-Security) | 4.878 | 5 Ara 2026 | MIT | Sadece resmî Microsoft metodlarıyla sertleştirme (asla bozulmayan tweak'ler) |
| [builtbybel/privatezilla](https://github.com/builtbybel/privatezilla) | 3.726 | 2023 (eski) | — | Windows 10 gizlilik denetçisi; kod okunabilir, artık Win11Debloat devri |
| [flick9000/winscript](https://github.com/flick9000/winscript) | 3.100 | 7 Ara 2026 | — | Blok-tabanlı kendi scriptini kur (Türkiye'den) |
| [LeDragoX/Win-Debloat-Tools](https://github.com/LeDragoX/Win-Debloat-Tools) | 6.330 | 2023 (arşiv) | — | Efsane, artık arşivde |
| [Sycnex/Windows10Debloater](https://github.com/Sycnex/Windows10Debloater) | 18.792 | 2023 (arşiv) | — | 2017-2023'ün klasiği; yerini Win11Debloat'a devretti |
| [simeononsecurity/Windows-Optimize-Harden-Debloat](https://github.com/simeononsecurity/Windows-Optimize-Harden-Debloat) | 1.394 | 2025 | — | STIG uyumlu sertleştirme odaklı |
| [Greedeks/GTweak](https://github.com/Greedeks/GTweak) | 1.886 | 30 Kas 2026 | — | Portable "ideal kurulum" aracı |
| [semazurek/ET-Optimizer](https://github.com/semazurek/ET-Optimizer) | 635 | 2026 | — | Performans/debloat GUI |
| [gordonbay/Windows-On-Reins](https://github.com/gordonbay/Windows-On-Reins) | 485 | 2026 | — | PS: harden+debloat+optimize+gizlilik |

**Kapalı kaynak ama güncel ve saygın (web doğrulaması 7 Ara 2026):**

| Araç | Sürüm | Durum | Not |
|---|---|---|---|
| [O&O ShutUp10++](https://www.oo-software.com/en/shutup10) | v3.7.1143 | **10-11 Kasım 2026'da güncellendi — tam gaz** | 100+ gizlilik anahtarını tek arayüzde aç/kapat; önerilen seti "Apply only recommended" |
| [Spybot Anti-Beacon](https://www.safer-networking.org/products/spybot-anti-beacon) | v6.11 | **25 Kasım 2026 — aktif** | Telemetri "aşılama" (immunization) + Live Monitor; temel sürüm ücretsiz |
| [W10Privacy](https://www.w10privacy.de/english-home) | v6.3.0.2 | **28 Eylül 2026 — aktif** | Renk kodlu (yeşil/sarı/kırmızı) 300+ ayar; bağışla desteklenir |
| [WPD (Windows Privacy Dashboard)](https://wpd.app) | 1.5.2042 | **2021'den beri güncellenmiyor — terk** | Hâlâ indirilebilir ama yeni Win11 özelliklerini bilmez |
| [Abelssoft Win10PrivacyFix](https://www.abelssoft.de/en/windows/security-privacy/win10privacyfix) | 2026.7.02 | Aktif | Ücretli; iş görür ama ücretsizler yeterli |

**WindowsSpyBlocker neden bu dokümanın yıldızı?** Çünkü senin "Wireshark'ta ne gidiyorsa kapat" iş akışının ta kendisi:
- **3 hazır engel listesi:** `spy` (347 alan adı — telemetri), `extra` (400 — Edge/gereksiz MS servisleri), `update` (539 — Windows Update). Ham liste: `https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/spy.txt`
- **Her platform için biçim:** hosts, Windows Firewall kuralları, **simplewall için hazır XML**, dnscrypt, Proxifier, OpenWrt, ESET, Kaspersky (`data/` klasörü)
- **Dev modunda Wireshark/Proxifier/Sysmon loglarını parse edip** hangi bağlantıların telemetri olduğunu tespit eden araçlar gömülü (Go ile yazılmış, kaynak kodu açık)
- Yani: Wireshark ile yakala → WSB ile analiz et → WSB listesiyle kes. Tam döngü.

### 2.2 ISO'ya kurulum-öncesi uygulama
Bu tablodaki araçlardan **Winhance (WIMUtil), winutil (MicroWin), Sophia Script** offline imaja da uygulanabiliyor — detay ve komutlar [DEV_Arastirma.md](DEV_Arastirma.md) Bölüm C'de.

---

## 3. Katman 2 — Hosts + DNS Kara Listeleri

| Liste | ★ | Son güncelleme | Kapsam |
|---|---|---|---|
| [hagezi/dns-blocklists](https://github.com/hagezi/dns-blocklists) | **29.512** | 7 Ara 2026 | Ağ geneli; reklamlar+izleyiciler+telemetri+oltalama; **BSI (Almanya'nın resmî siber güvenlik kurumu) SiSyPHuS Win10 projesinden türeyen Microsoft Windows/Office telemetri alan adları dahil** ([issue #8071](https://github.com/hagezi/dns-blocklists/issues/8071)) |
| [StevenBlack/hosts](https://github.com/StevenBlack/hosts) | 31.561 | 3 Ara 2026 | Klasik birleşik hosts (reklam+zararlı+sosyal isteğe bağlı) |
| [crazy-max/WindowsSpyBlocker](https://github.com/crazy-max/WindowsSpyBlocker) `data/hosts/` | 5.243 | 25 Kas 2026 | `spy.txt` 347 + `extra.txt` 400 + `update.txt` 539 MS alan adı; IPv6 varyantları da var |
| [jmdugan/blocklists](https://github.com/jmdugan/blocklists) | 4.565 | 2024 | Geniş ama eskimiş topluluk listesi |
| [badmojr/1Hosts](https://github.com/badmojr/1Hosts) | 2.294 | 3 Eyl 2026 | "Gelişmiş" DNS filtresi; Lite/Pro/Pro++ kademesi |
| [mullvad/dns-blocklists](https://github.com/mullvad/dns-blocklists) | 2.007 | 7 Ara 2026 | Mullvad'ın (VPN şirketi) kendi ürettiği listeler |
| [notracking/hosts-blocklists](https://github.com/notracking/hosts-blocklists) | 2.299 | 2023 (arşiv) | Bir zamanların standart listesi |
| [lightswitch05/hosts](https://github.com/lightswitch05/hosts) | 1.524 | 2023 (arşiv) | İzleyici odaklı hosts |

**Uygulamaya özel listeler (senin hedefindeki "Google, Adobe, donanım" için):**

| Liste | ★ | Ne keser? |
|---|---|---|
| [nickspaargaren/no-google](https://github.com/nickspaargaren/no-google) | 1.612 | **Google'ı ve servislerini tamamen** (DAS, analytics, ölçüm uçları) |
| [ignaciocastro/a-dove-is-dumb](https://github.com/ignaciocastro/a-dove-is-dumb) | 1.944 | Adobe telemetri/aktivasyon kontrolleri |
| [Ruddernation-Designs/Adobe-URL-Block-List](https://github.com/Ruddernation-Designs/Adobe-URL-Block-List) | 1.379 | Adobe URL/IP listesi (hosts + Pi-hole) |
| [ravetank/nvidia-telemetry-blocklist](https://github.com/ravetank/nvidia-telemetry-blocklist) | 7 | NVIDIA telemetri/giriş/OTA/analiz alan adları |
| [unknownFalleN/xiaomi-dns-blocklist](https://github.com/unknownFalleN/xiaomi-dns-blocklist) | 181 | Xiaomi/Redmi cihazlarının ÇEVRİMDIŞI çağrıları |
| [furkan-bayrak/lg-tv-blocklist](https://github.com/furkan-bayrak/lg-tv-blocklist) | 524 | **LG webOS TV telemetrisi/reklamları** (Bölüm 10) |
| [dibdot/DoH-IP-blocklists](https://github.com/dibdot/DoH-IP-blocklists) | 405 | Uygulamaların **DNS filtremini atlatmak için kullandığı gizli DoH sunucuları** — ağını kurduktan sonra bunu engellemezsen liste bypass edilir! |

**Liste derleme/dağıtım araçları:** [AdguardTeam/HostlistCompiler](https://github.com/AdguardTeam/HostlistCompiler) (237 ★, kendi listeni derle) · [AdguardTeam/HostlistsRegistry](https://github.com/AdguardTeam/HostlistsRegistry) (425 ★) · [zachlagden/Pi-hole-Optimized-Blocklists](https://github.com/zachlagden/Pi-hole-Optimized-Blocklists) (594 ★) · [sefinek/Sefinek-Blocklist-Collection](https://github.com/sefinek/Sefinek-Blocklist-Collection) (782 ★) · [bongochong/CombinedPrivacyBlockLists](https://github.com/bongochong/CombinedPrivacyBlockLists) (295 ★) · [sjhgvr/oisd](https://github.com/sjhgvr/oisd) (285 ★, ana site: [oisd.nl](https://oisd.nl)) · [nextdns/blocklists](https://github.com/nextdns/blocklists) (154 ★)

---

## 4. Katman 3 — Ağ Geneli DNS Çözümleyiciler

Ev ağına bir DNS filtreleyici kurarsan **telefondan TV'ye her cihaz** izlenme listesinden geçer (Windows onu atlatmaya çalışırsa Bölüm 3'teki DoH-IP-blocklists devreye girer):

| Araç | ★ | Son push | Ne yapar? |
|---|---|---|---|
| [pi-hole/pi-hole](https://github.com/pi-hole/pi-hole) | 62.558 | 3 Ara 2026 | Efsane ağ-geneli DNS engelleme (Linux/Raspberry) |
| [AdguardTeam/AdGuardHome](https://github.com/AdguardTeam/AdGuardHome) | 39.123 | 5 Ara 2026 | Pi-hole benzeri + DoH/DoT/DoQ + per-istemci kurallar + aile koruması; **tek Windows EXE olarak bile çalışır** |
| [searxng/searxNG](https://github.com/searxng/searxng) | 40.273 | 6 Ara 2026 | Google'a gitmeden arama: kendi metasearch sunucun (sonuçlar toplanıp anonimleştirilir) |
| [jedisct1/dnscrypt-proxy](https://github.com/jedisct1/dnscrypt-proxy) | 9 | 29 Eyl 2026 | DNS sorgularını şifreler (operatör göremez) + filtreleme; **dikkat: repo Eylül 2026'da sıfırdan yeniden oluşturulmuş (eski depo silinmiş, yıldızlar sıfırlanmış) — araç hâlâ endüstri standardı** |
| [yokoffing/NextDNS-Config](https://github.com/yokoffing/NextDNS-Config) | 3.317 | 17 Kas 2026 | Kendi sunucunu kurmak istemezsen NextDNS'in en iyi yapılandırma rehberi |

**DNS katmanı neden şart?** Windows'un hosts dosyasını Edge/Chrome/UWP uygulamaları bazı durumlarda atlatır (DoH kullanırlar). Ağ seviyesinde kesilen sorgu hiç dışarı çıkmaz — Wireshark'ta DNS kaybolar.

---

## 5. Katman 4 — Uygulama Bazlı Güvenlik Duvarı (giden trafik)

Hosts + DNS, alan adını keser; **giden TCP'yi süreç bazında kesecek olan güvenlik duvarıdır.** Wireshark'ta gördüğün "tanımsız IP'ye giden bağlantı" sorununu bu katım çözer:

| Araç | ★ | Son push | Lisans | Not |
|---|---|---|---|---|
| [safing/portmaster](https://github.com/safing/portmaster) | 14.246 | 30 Kas 2026 | AGPL-3.0 | Sloganı "Block Mass Surveillance": uygulama bazlı filtre + şifreli DNS entegrasyonu + görsel bağlantı izleme |
| [henrypp/simplewall](https://github.com/henrypp/simplewall) | 9.438 | 6 Ara 2026 | GPL-3.0 | Hafif WFP tabanlı giden filtre; **WSB'nin `data/simplewall/*.xml` hazır telemetri listelerini doğrudan içe aktarabilirsin** |
| [deminimis/minimalfirewall](https://github.com/deminimis/minimalfirewall) | 367 | 3 Ara 2026 | AGPL-3.0 | Windows Firewall'a hafif ön yüz + Lockdown Mode |

**Windows'un kendi duvarıyla da olur:** `New-NetFirewallRule` ile "tüm gidenleri engelle, beyaz liste ver" stratejisi — hazır betikler: [justind-dev/Block-OutboundFW](https://github.com/justind-dev/Block-OutboundFW) (10 ★, bir klasördeki tüm EXE'ler için giden kural üretir) · [emiraleph/block_ms_telemery](https://github.com/emiraleph/block_ms_telemery) (15 ★, MS telemetri IP'leri için kural) · WSB'nin `data/firewall/spy.txt` listesi (IP bazlı, Windows Firewall'a yüklenebilir).

Bu kategorideki **yeni doğan/az bilen** araçlar (bölüm 11'de detay): amwall (Rust simplewall portu), SkidBlock, sailhighsea-fw, Rat-Windows, WireScope.

---

## 6. Katman 5 — İzleme ve Kanıtlama (Wireshark katmanı)

"Kapattım" demek yetmez; **ölçeceksin.** Sen zaten Wireshark kullanıyorsun — işte ekosistem:

| Araç | ★ | Son push | Ne için? |
|---|---|---|---|
| [wireshark/wireshark](https://github.com/wireshark/wireshark) | 10.516 | 7 Ara 2026 | Kral (GitHub yalnız ayna; ana geliştirme GitLab'ta). `tshark` komutlarıyla alan adı dökümü: DEV doc Bölüm E |
| [GyulyVGC/sniffnet](https://github.com/GyulyVGC/sniffnet) | **43.667** | 5 Ara 2026 | Rust ile yazılmış, şık arayüzlü, gerçek zamanlı trafik izleme — "hangi uygulama nereye bağlı" sorusuna görsel cevap |
| [mitmproxy/mitmproxy](https://github.com/mitmproxy/mitmproxy) | 47.374 | 5 Ara 2026 | HTTPS trafiğinin içini gör (sertifika güveniyle araya girer) |
| [dstotijn/hetty](https://github.com/dstotijn/hetty) | 12.561 | 2026 | Güvenlik araştırması için HTTP araç kiti |
| [HTTPToolkit/httptoolkit](https://github.com/HTTPToolkit/httptoolkit) | 3.686 | 4 Şub 2026 | **Tek tıkla Windows/Edge/Node/Android trafiğini yakalar** — "Edge ne gönderiyor?" sorusunun en kolay cevabı |
| [SwiftOnSecurity/sysmon-config](https://github.com/SwiftOnSecurity/sysmon-config) | 5.760 | 2024 | Sysmon'un ünlü yapılandırması: ağ bağlantılarını süreç bazında Event Log'a yazar |
| [nshalabi/SysmonTools](https://github.com/nshalabi/SysmonTools) | 1.677 | 2026 | Sysmon loglarını görüntüleme |

**Otomatik başlayan her şeyi listele (arkaplan trafiğinin kaynağı):**
- **Sysinternals Autoruns** (ücretsiz, kapalı kaynak; [resmî site](https://learn.microsoft.com/sysinternals/downloads/autoruns)) — işin standardı.
- Açık kaynak alternatifleri: [p0w3rsh3ll/AutoRuns](https://github.com/p0w3rsh3ll/AutoRuns) (311 ★, PS modülü) · [henrypp/autoruns2](https://github.com/henrypp/autoruns2) (20 ★, **yeni** — otomatik başlayan ikilileri denetler) · [objective-see/KnockKnock](https://github.com/objective-see/KnockKnock) (851 ★, macOS için aynı konsept)
- **Kayıt defteri + dosya değişim izleme:** [bitranox/sysdelta](https://github.com/bitranox/sysdelta) (72 ★) — "kapatma scriptinden sonra ne geri değişti" sorusunun cevabı.

**WindowsSpyBlocker dev modu** (Bölüm 2.1): Wireshark pcap dosyanı verirsin, telemetri bağlantılarını etiketler.

---

## 7. Katman 6 — Tarayıcı ve Arama (Google katmanı)

Google'a giden veri tarayıcıdan çıkar (Chrome ölçümleri, otomatik doldurma telemetrisi, parmak izi). Kritik not: **Chrome, Manifest V3 geçişiyle uBlock Origin'i etkisizleştirdi** — bu yüzden Firefox tabanı veya Chromium fork'u önerilir:

| Araç | ★ | Son push | Ne? |
|---|---|---|---|
| [gorhill/uBlock](https://github.com/gorhill/uBlock) | 70.018 | 6 Ara 2026 | uBlock Origin — Firefox'ta tam güçte; izleyici/reklam/telemetri filtresi |
| [VSCodium/vscodium](https://github.com/VSCodium/vscodium) | 34.421 | 5 Ara 2026 | Telemetrisiz VS Code build'i (Bölüm 8) |
| [ungoogled-software/ungoogled-chromium](https://github.com/ungoogled-software/ungoogled-chromium) | 28.440 | 2 Ara 2026 | **Google entegrasyonları fiziksel sökülmüş Chromium**; Windows paketi: [ungoogled-chromium-windows](https://github.com/ungoogled-software/ungoogled-chromium-windows) (2.683 ★); eklenti mağazası için: [NeverDecaf/chromium-web-store](https://github.com/NeverDecaf/chromium-web-store) (3.376 ★) |
| [brave/brave-browser](https://github.com/brave/brave-browser) | 24.412 | 7 Ara 2026 | Kutudan çıktığı gibi izleyici engelleyicili |
| [imputnet/helium](https://github.com/imputnet/helium) | 23.435 | 7 Ara 2026 | "Özel, hızlı ve dürüst tarayıcı" ([helium.computer](https://helium.computer)) |
| [arkenfox/user.js](https://github.com/arkenfox/user.js) | 13.024 | 30 Kas 2026 | Firefox'un ~600 ayarını gizlilik için yapılandıran efsanevi user.js |
| [yokoffing/Betterfox](https://github.com/yokoffing/Betterfox) | 11.019 | 9 Eyl 2026 | Daha yumuşak dokunuşlu Firefox user.js (hız+gizlilik) |
| [minbrowser/min](https://github.com/minbrowser/min) | 9.278 | 2026 | Minimal, izleyici engelleyicili tarayıcı |
| [donutbrowser/donutbrowser](https://github.com/donutbrowser/donutbrowser) | 4.854 | 6 Ara 2026 | Anti-detect (parmak izi dirençli) izole tarayıcı |
| [AdguardTeam/AdguardBrowserExtension](https://github.com/AdguardTeam/AdguardBrowserExtension) | 4.605 | 6 Ara 2026 | Tarayıcı seviyesi AdGuard |
| [libredirect/browser_extension](https://github.com/libredirect/browser_extension) | 4.119 | 6 Ara 2026 | YouTube→Invidious, Twitter→Nitter... gizlilik dostu önyüzlere yönlendirir |
| [EFForg/privacybadger](https://github.com/EFForg/privacybadger) | 3.904 | 4 Ara 2026 | EFF'in öğrenen izleyici engelleyicisi |
| [corbindavenport/just-the-browser](https://github.com/corbindavenport/just-the-browser) | 3.126 | 29 Kas 2026 | AI özellikleri, telemetri ve sponsorlu içerik sökülmüş tarayıcı build'i |
| [adryfish/fingerprint-chromium](https://github.com/adryfish/fingerprint-chromium) | 3.357 | 4 Ara 2026 | Ungoogled tabanlı **parmak izi dirençli** Chromium |
| [mullvad/mullvad-browser](https://github.com/mullvad/mullvad-browser) | 2.694 | 2 Ara 2026 | Mullvad + Tor Project ortak yapımı; Tor'suz anonimlik disiplini |
| [searxng/searxng](https://github.com/searxng/searxng) | 40.273 | 6 Ara 2026 | Kendi arama motorun (Bölüm 4) — Google aramalarını anonimleştirir |

Bromite (6.324 ★) arşive çekildi; Android tarafında GrapheneOS'un [Vanadium](https://github.com/GrapheneOS/Vanadium)'ı (2.373 ★) devraldı.

---

## 8. Katman 7 — Uygulama Telemetrisi (Visual Studio / Office / NVIDIA)

Senin hedefindeki "Visual Studio'ya giden veriler" için:

| Araç / Yöntem | ★ | Ne kapatır? |
|---|---|---|
| [EXLOUD/Visual-Studio-Telemetry-Disable-Tool](https://github.com/EXLOUD/Visual-Studio-Telemetry-Disable-Tool) | 35 | **VS 2015-2026 + VS Code + .NET CLI + NuGet** telemetrisini tek scriptle kapatır; VSCEIP, VS Code crash reporter, dotnet sayaçları |
| [EXLOUD/Office-Telemetry-Disabler](https://github.com/EXLOUD/Office-Telemetry-Disabler) | 31 | Office 2010-2024 günlükleri, telemetri ve "connected experiences" |
| [NateShoffner/Disable-Nvidia-Telemetry](https://github.com/NateShoffner/Disable-Nvidia-Telemetry) | 588 | NVIDIA sürücü telemetri servisleri (2023'ten beri güncel değil ama alan adları için alttaki liste gerekli) |
| [ravetank/nvidia-telemetry-blocklist](https://github.com/ravetank/nvidia-telemetry-blocklist) | 7 | NVIDIA telemetri/login/OTA/analiz alan adları (hosts/DNS) |
| [VSCodium](https://github.com/VSCodium/vscodium) | 34.421 | MS markalı/telemetrili parçalar olmadan VS Code (MS Store'a Open VSX ile bağlanır) |

**Elle kapanacaklar (tam komutlar DEV_Arastirma.md Bölüm A.9'da):**
- Visual Studio: `Help > Privacy > Privacy Settings` → VSCEIP opt-out ([resmî MS dokümanı](https://learn.microsoft.com/en-us/visualstudio/ide/visual-studio-experience-improvement-program?view=visualstudio))
- .NET CLI: `DOTNET_CLI_TELEMETRY_OPTOUT=1` (ortam değişkeni)
- VS Code: `"telemetry.telemetryLevel": "off"` + crash reporter kapatma (VSCodium'da bile önerilir — [issue #390](https://github.com/VSCodium/vscodium/issues/390))
- Adobe: `a-dove-is-dumb` listesi (Bölüm 3)

---

## 9. Edge'i Etkisizleştirme

Edge hem telemetri yollar (aria uçları: `browser.pipe.aria.microsoft.com`) hem de kendini geri getiren bir "kene"dir. Strateji ikisi arasından: **(a)** policy'lerle içeride tutup susturmak, **(b)** tamamen sökmek:

| Araç | ★ | Son push | Yöntem |
|---|---|---|---|
| [rcmaehl/MSEdgeRedirect](https://github.com/rcmaehl/MSEdgeRedirect) | 5.959 | 15 Kas 2026 | Edge'i **sökmeden**: haber/hava/widget/Copilot bağlantılarını varsayılan tarayıcına yönlendirir, arka plan davranışlarını budar |
| [ShadowWhisperer/Remove-MS-Edge](https://github.com/ShadowWhisperer/Remove-MS-Edge) | 5.599 | 30 Eki 2026 | Batch ile Edge sökümü |
| [he3als/EdgeRemover](https://github.com/he3als/EdgeRemover) | 534 | 2025 | "Doğru şekilde" kaldır/geri getir |
| [ionuttbara/edge-remover](https://github.com/ionuttbara/edge-remover) | 141 | 11 Kas 2026 | Edge Chromium + UWP + bileşenler (WebView2'ye dokunmaz) |
| [Vikindor/disable-edge-updates](https://github.com/Vikindor/disable-edge-updates) | 31 | 3 Tem 2026 | Edge otomatik güncelleme kapama |
| [zeronx798/edge-dma-uninstall-policy](https://github.com/zeronx798/edge-dma-uninstall-policy) | 4 | 27 Haz 2026 | **WebView2'yi bozmadan** resmî yoldan kaldırma policy'si (en temiz yöntem budur) |

> **Uyarı:** Edge'i sökerken WebView2 çalışma zamanına dokunma — birçok uygulama (Teams, Outlook, bazı oyun yükleyicileri) onunla çalışır. Edge policy'leriyle susturma yolunun tam listesi (DiagnosticData=0, PersonalizationReportingEnabled, SearchSuggestEnabled, HubsSidebarEnabled, BackgroundModeEnabled, StartupBoostEnabled...) DEV_Arastirma.md Bölüm A.8'de reg dosyası halinde hazır.

---

## 10. Evin Diğer Casusları (LG TV, Xiaomi...)

"Bizi izleyemesinler" sadece PC değil — aynı ağdaki cihazlar da Wireshark loglarında seni rahatsız eden o trafiği üretir:

- **[furkan-bayrak/lg-tv-blocklist](https://github.com/furkan-bayrak/lg-tv-blocklist)** (524 ★, 7 Ara 2026 — aktif): LG webOS TV'lerin telemetri/reklam/phone-home trafiği için güvenli + katı iki kademe DNS listesi
- **[unknownFalleN/xiaomi-dns-blocklist](https://github.com/unknownFalleN/xiaomi-dns-blocklist)** (181 ★): Xiaomi/Redmi cihazların bulut çağrıları
- **[jolabs40/TVSlim](https://github.com/jolabs40/TVSlim)** (42 ★, 21 Kas 2026): Android TV / Google TV root'suz debloat (reklam+telemetri+kilit ekran "kaynakları")

Bu cihazlara hosts yükleyemezsin — **çözüm ağ katmanında**: AdGuard Home/Pi-hole (Bölüm 4) + hagezi listeleri.

---

## 11. Gizli Mücevherler (düşük yıldız, yüksek değer)

3.063 repo arasından; düşük yıldızlı ama **senin hedefine birebir hizmet eden**, çoğu son 6 ayda aktif:

| Proje | ★ | Neden pırlanta? |
|---|---|---|
| [wetsand24/Browser_Privacy_Test](https://github.com/wetsand24/Browser_Privacy_Test) | 4 | **8 tarayıcının Windows 11'de tıklamadan önceki ilk 5 dakikada ne gönderdiğini** ölçmüş deneysel repo — senin Wireshark yönteminin bilimselleştirilmiş hali |
| [AndrewRathbun/VanillaWindowsRegistryHives](https://github.com/AndrewRathbun/VanillaWindowsRegistryHives) | 53 | **Bozulmamış (vanilla) Windows'un tüm kayıt defteri dökümü** — editli ISO'nu bununla diff'lersin (denetim iş akışının temel taşı) |
| [EXLOUD/Visual-Studio-Telemetry-Disable-Tool](https://github.com/EXLOUD/Visual-Studio-Telemetry-Disable-Tool) | 35 | VS 2015→2026 + VS Code + .NET + NuGet telemetrisi tek scriptte (Bölüm 8) |
| [bitranox/sysdelta](https://github.com/bitranox/sysdelta) | 72 | Kayıt defteri + dosya değişimlerini CSV'ye yazar — "kapatma sonrası Windows geri değiştirdi mi?" denetimi |
| [amrust/amwall](https://github.com/amrust/amwall) | 22 | simplewall'ın **Rust portu** — hafif güvenlik duvarı arayanlar için taze alternatif |
| [saboorsarem/Rat-Windows](https://github.com/saboorsarem/Rat-Windows) | 4 | **macOS'un Little Snitch'ine Windows portu**: giden bağlantı izleyici + uygulama güvenlik duvarı, C# |
| [kirumipat/SkidBlock](https://github.com/kirumipat/SkidBlock) | 6 | Windows 10+ için uygulama bazlı giden duvar (minimalist) |
| [wesmar/WireScope](https://github.com/wesmar/WireScope) | 4 | C++23 ile ağ analizörü + paket dinleyici + süreç izleyici + çekirdek güvenlik duvarı — tek genç projede |
| [SailHighSea/sailhighsea-fw](https://github.com/SailHighSea/sailhighsea-fw) | 6 | Minik, taşınabilir Windows uygulama duvarı: "tüm gidenleri engelle, sorarsa izin ver" modeli |
| [ClementG91/winsight](https://github.com/ClementG91/winsight) | 12 | macOS Objective-See felsefesinin Windows karşılığı: kalıcılık (persistence) şeffaflığı, mavi takım araçları |
| [ravetank/nvidia-telemetry-blocklist](https://github.com/ravetank/nvidia-telemetry-blocklist) | 7 | Sertleştirilmiş NVIDIA telemetri listesi (login/OTA/analytics) |
| [furkan-bayrak/lg-tv-blocklist](https://github.com/furkan-bayrak/lg-tv-blocklist) | 524 | LG TV telemetrisi (Bölüm 10) — yıldızı düşük olmasa da keşfedilmemiş sayılır |
| [OliverKeefe/vscode-extensions-in-vscodium](https://github.com/OliverKeefe/vscode-extensions-in-vscodium) | 70 | VSCodium'a MS mağazasını ekleyip telemetriyi temizler |
| [henrypp/autoruns2](https://github.com/henrypp/autoruns2) | 20 | henrypp'in (simplewall/memreduct yazarı) YENİ autoruns aracı |
| [gersonkurz/regdiff](https://github.com/gersonkurz/regdiff) | 48 | Taşınabilir registry diff aracı — editli ISO denetimi için |
| [CodingWonders/WIM-Explorer](https://github.com/CodingWonders/WIM-Explorer) | 50 | WIM imajını açıp içinde gezinme (mount etmeden) — "editli ISO'nun içinde ne var?" |
| [SOFTMAXTER/AdminImagenOffline](https://github.com/SOFTMAXTER/AdminImagenOffline) | 14 | İspanyolca ama işlevsel: offline WIM mount/unmount/düzenleme GUI'si |
| [0x696c757a696f/lumtub](https://github.com/0x696c757a696f/lumtub) | 52 | YouTube'u **yerel önerilerle** izleyen istemci — Google'a veri gitmez |

---

## 12. Senaryo Önerileri — Senin Hedefin İçin Yığın

**Hedefin:** "Elimdeki Win ISO'sundan Windows'a, Microsoft'a, Google'a, VS'ye, Edge'e giden her şeyi + performansı düşüren her şeyi kapatmak; Wireshark'ta doğrulamak."

**Önerilen tam yığın (maksimal gizlilik profili):**

| Sıra | Katman | Araç | Neden |
|---|---|---|---|
| 1 | ISO | **Winhance (WIMUtil)** veya NTLite | Offline imaja debloat + gizlilik + unattended (Arastirma.md) |
| 2 | Canlı sistem | **Sophia Script + Win11Debloat** | Kurulum sonrası kalan her ayar (Telemetri: Off) |
| 3 | Sistem denetimi | **O&O ShutUp10++** | 100+ anahtarın durumunu renkli gösterir — denetim + yedekleme |
| 4 | Ağ (alan adı) | **WindowsSpyBlocker** (spy+extra hosts) | 747 MS alan adı kesilir |
| 5 | Ağ (giden süreç) | **Portmaster** veya **simplewall** (+WSB xml) | Beyaz liste dışı hiçbir süreç dışarı çıkamaz |
| 6 | DNS (ağ geneli) | **AdGuard Home + hagezi Pro++** | Tüm cihazlar + DoH kaçaklarının kapatılması |
| 7 | Tarayıcı | **ungoogled-chromium + uBlock Origin** veya **Firefox + arkenfox** | Google katmanı biter |
| 8 | Arama | **SearXNG** (kendi sunucun) veya Startpage | Aramalar anonim |
| 9 | VS | **VSCodium + EXLOUD VS-Telemetry-Tool + DOTNET_CLI_TELEMETRY_OPTOUT=1** | Geliştirme telemetrisi biter |
| 10 | Edge | **MSEdgeRedirect** (tut) veya zeronx798 policy (sök) | Edge meselesi kapanır |
| 11 | Doğrulama | **Wireshark/tshark + Sniffnet + HTTP Toolkit** | "Gerçekten kesildi mi?" kanıtı |

**Minimal profil** (her şeyi kurmak istemezsen): Win11Debloat + WSB hosts + simplewall + ShutUp10++ — bu dörtlü bile Wireshark trafiğinin ~%90'ını keser.

> **Gerçekçi beklenti:** %100 sıfır trafik imkânsız değil ama zordur — Windows Update, saat senkronu (time.windows.com), sertifika iptal listeleri (CRL/OCSP) ve aktivasyon sunucuları **kasıtlı olarak** bırakılmalı, yoksa sistem kararlılığı bozulur. "Ne kalabilir, ne asla bloklanmaz" listesi DEV_Arastirma.md Bölüm A.6'da.

---

## 13. Kaynaklar

**Resmî dokümanlar (telemetri politikaları):** [Windows tanılama verisi yapılandırması (MS Learn)](https://learn.microsoft.com/en-us/windows/privacy/configure-windows-diagnostic-data-in-your-organization) · [Edge kurumsal gizlilik ayarları](https://learn.microsoft.com/en-us/deployedge/microsoft-edge-enterprise-privacy-settings) · [Edge DiagnosticData policy](https://learn.microsoft.com/en-us/deployedge/microsoft-edge-policies/diagnosticdata) · [VSCEIP opt-out](https://learn.microsoft.com/en-us/visualstudio/ide/visual-studio-experience-improvement-program?view=visualstudio) · [Recall yönetimi (DisableAIDataAnalysis)](https://learn.microsoft.com/en-us/windows/client-management/manage-recall) · [Sysinternals Autoruns](https://learn.microsoft.com/sysinternals/downloads/autoruns)

**Resmî siteler:** [oo-software.com (ShutUp10++)](https://www.oo-software.com/en/shutup10) · [safer-networking.org (Anti-Beacon)](https://www.safer-networking.org/products/spybot-anti-beacon) · [w10privacy.de](https://www.w10privacy.de/english-home) · [wpd.app](https://wpd.app) · [dnscrypt.info](https://dnscrypt.info) · [helium.computer](https://helium.computer) · [irbis.sh/zen](https://irbis.sh/zen/) · [oisd.nl](https://oisd.nl)

**GitHub keşif etiketleri:** `windows-privacy` · `debloat` · `telemetry` · `blocklist` · `hosts-file` · `wfp` · `anti-tracking`

**Bu araştırmada indirilen kanıt listeleri (ham):** [WSB spy (347 alan adı)](https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/spy.txt) · [WSB extra (400)](https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/extra.txt) · [WSB update (539)](https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/hosts/update.txt) · [hagezi BSI/MS telemetri tartışması](https://github.com/hagezi/dns-blocklists/issues/8071)

---

*Bu doküman 7 Aralık 2026'da derlendi: 59 GitHub arama sorgusu (yıldız + güncellik sıralı), 3.063 benzersiz repo, 5 kuruluş taraması, WindowsSpyBlocker liste indirmeleri ve resmî site/doküman doğrulamaları. Yıldızlar o günkü değerlerdir. Teknik uygulama detayları (kayıt defteri, servis, görev, alan adı tabloları ve offline ISO iş akışı) [DEV_Arastirma.md](DEV_Arastirma.md)'dedir.*
