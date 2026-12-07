# Windows ISO Editörleri — Kapsamlı Araştırma

> **Tarih:** 7 Aralık 2026
> **Kapsam:** Windows kurulum ISO'sunu düzenleyen, budayan, özelleştiren ve üreten tüm araçlar — ticari, açık kaynak; çok yıldızlı, yıldızsız; güncel, terk edilmiş; her türlüsü.
> **Yöntem:** GitHub Search API ile 42 farklı sorgu (yıldız sıralı + son güncellemeye göre), 579 benzersiz repo tarandı; 8 yazar/kuruluşun tüm repoları tek tek incelendi; resmî siteler (NTLite, WinReducer, UUP dump, Atlas, Revi, FSOS-X, AME, Schneegans, HeiDoc, AnyBurn, Chuyu) ve topluluk kaynakları (MyDigitalLife, TechnoPat, Reddit, winreducer.net forum) doğrulandı.
> **Yıldızlar ve tarihler:** 7 Aralık 2026 itibarıyla GitHub API'den alınan güncel değerlerdir.

---

## İçindekiler

1. [Yönetici Özeti (TL;DR)](#1-yönetici-özeti-tldr)
2. [Kavramlar: "Windows ISO Editörü" Ne Demek?](#2-kavramlar-windows-iso-editörü-ne-demek)
3. [Ticari / Profesyonel ISO Editörleri (kapalı kaynak)](#3-ticari--profesyonel-iso-editörleri-kapalı-kaynak)
4. [Açık Kaynak ISO Düzenleme Toolkit'leri](#4-açık-kaynak-iso-düzenleme-toolkitleri)
5. ["Tiny/Lite" ISO Builder'ları](#5-tinylite-iso-builderları)
6. [Playbook Sistemleri (AME Wizard Ekosistemi)](#6-playbook-sistemleri-ame-wizard-ekosistemi)
7. [ISO İndirme / Oluşturma Kaynakları (UUP, MCT, ESD)](#7-iso-indirme--oluşturma-kaynakları-uup-mct-esd)
8. [DISM / WIM Tabanlı Araçlar](#8-dism--wim-tabanlı-araçlar)
9. [Katılımsız (Unattended) Kurulum Üreticileri](#9-katılımsız-unattended-kurulum-üreticileri)
10. [Kurulum Sonrası Debloat / Tweak Araçları (canlı sistem)](#10-kurulum-sonrası-debloat--tweak-araçları-canlı-sistem)
11. [WinPE / Kurtarma Ortamı Builder'ları](#11-winpe--kurtarma-ortamı-builderları)
12. [USB / Kurulum Medyası Araçları](#12-usb--kurulum-medyası-araçları)
13. [Genel Amaçlı ISO Araçları (dosya düzeyi)](#13-genel-amaçlı-iso-araçları-dosya-düzeyi)
14. [Türkiye'den Araçlar](#14-türkiyeden-araçlar)
15. [Tarihe Karışmış Klasikler (müze bölümü)](#15-tarihe-karışmış-klasikler-müze-bölümü)
16. [Hazır "Custom Windows" ISO'ları + GÜVENLİK UYARISI](#16-hazır-custom-windows-isoları--güvenlik-uyarısı)
17. [Gizli Mücevherler (düşük yıldız, yüksek potansiyel)](#17-gizli-mücevherler-düşük-yıldız-yüksek-potansiyel)
18. [Büyük Karşılaştırma Tablosu](#18-büyük-karşılaştırma-tablosu)
19. [Senaryo Bazlı Öneriler](#19-senaryo-bazlı-öneriler)
20. [Kaynaklar](#20-kaynaklar)

---

## 1. Yönetici Özeti (TL;DR)

| İhtiyaç | En iyi seçenek | Ücretsiz alternatif |
|---|---|---|
| Profesyonel, garantili ISO düzenleme | **NTLite** (€40–€250) | WinReducer (ücretsiz sürüm) |
| Açık kaynak, GUI'li, ISO + debloat + unattended tek çatı | **Winhance** (WIMUtil) | tiny11builder |
| Hızlı, otomatik "budanmış Win11" | **tiny11builder** | nano11 |
| Canlı sistem debloat (ISO sonrası) | **Win11Debloat**, **winutil** | Sophia Script, Optimizer |
| Microsoft sunucularından güncel ISO | **UUP dump** | Fido, MediaCreationTool.bat |
| ESD → ISO dönüşümü | **abbodi1406 BatUtil** (esd-decrypter-wimlib) | mattieb/windows-esd-to-iso |
| Katılımsız kurulum dosyası (autounattend.xml) | **Schneegans UnattendGenerator** | memstechtips/UnattendedWinstall |
| Oyun/performans odaklı hazır profil | **Atlas / ReviOS / FSOS-X** (AME Playbook) | — |
| Kurumsal imaj servisliği | ADK + DISM + oscdimg, OSDBuilder | WimWizard |

**Araştırmanın en çarpıcı bulguları:**
- Winhance, tek uygulamada debloat + tweak + **özel ISO üretimi (WIMUtil)** + autounattend üreticisini birleştirdi; açık kaynak sahnede NTLite'a en yakın ücretsiz aday ve çok hızlı büyüyor (15.497 ★).
- Efsane MSMG Toolkit'in resmî sitesi kapandı, GitHub kuruluşu boşaldı; sadece ayna depolar kaldı (v13.7, Mayıs 2024 son sürüm).
- NTLite (Kasım 2026) ve WinReducer (Mart 2026) hâlâ tam gaz geliştiriliyor; sahne ölmedi, aksine büyüyor.
- abbodi1406'nın BatUtil deposu (ESD/UUP dönüşüm scriptlerinin evi) 2 Aralık 2026'da bile güncellendi — MDL sahnesinin yaşayan efsanesi.
- Dism++ (20.904 ★) resmî olarak "öldü" deniyordu ama deposu Ekim 2026'da hâlâ güncelleniyor; ayrıca "dism-pro" adında açık kaynak halefi yolda.

---

## 2. Kavramlar: "Windows ISO Editörü" Ne Demek?

Bir Windows kurulum ISO'sunun içinde şu kritik dosyalar vardır:

- **`sources\install.wim`** (veya **`install.esd`**): Windows'un bizzat kendisi. Bileşen silme, güncelleme/sürücü entegrasyonu, dil paketi ekleme bu dosya üzerinde yapılır. ESD, WIM'in sıkıştırılmış biçimidir; düzenlemeden önce WIM'e dönüştürülür.
- **`sources\boot.wim`**: Kurulum ortamı (Windows PE). Kurulum arayüzü ve third-party script'ler buraya enjekte edilir.
- **`autounattend.xml`**: Katılımsız kurulum cevap dosyası (ISO köküne atılır; kullanıcı, bölge, ürün anahtarı, disk bölümleme sorularını otomatik cevaplar).
- **Boot sektörleri / oscdimg**: ISO'yu tekrar boot edilebilir paketleme kısmı.

Sahnedeki üç yaklaşım:

1. **Offline imaj düzenleme (asıl "ISO editörleri")**: install.wim/esd'yi bağlayıp bileşen siler, tweak uygular, güncelleme/sürücü entegre eder, autounattend ekler ve yeni ISO üretir. Örnek: NTLite, MSMG, WinReducer, Winhance WIMUtil.
2. **Kurulum sonrası debloat**: ISO'ya dokunmaz; kurulan Windows'ta uygulama siler, servis kapatır. Örnek: Win11Debloat, winutil, Sophia Script. (Çoğu araç her iki modu da destekler.)
3. **Playbook sistemi**: Kurulum sonrası tek tıkla uygulanan ".apbx" profil dosyaları (AME Wizard). Örnek: Atlas, ReviOS, FSOS-X. Bazıları Win11 ISO'suna da "enjekte" edilebiliyor.

---

## 3. Ticari / Profesyonel ISO Editörleri (kapalı kaynak)

### 3.1 NTLite — sahanın standardı
- **Site:** https://ntlite.com — **Son sürüm:** v2026.11.13137 (21 Kasım 2026)
- **Geliştirici:** Nlitesoft d.o.o. (nLite'ın yaratıcısı "Nuhi" ile aynı ekip, 2014'ten beri)
- **Fiyat:** Ücretsiz sürüm (kişisel kullanım, sınırlı özellik) / Home €40 / Professional €90 / Business €250 (KDV hariç, kalıcı lisans + 1 yıl güncelleme)
- **Özellikler:** Bileşen silme (Copilot, Recall, telemetri dahil), güncelleme + sürücü entegrasyonu, katılımsız kurulum sihirbazı, WIM/ESD/SWM dönüştürme, boot edilebilir ISO üretimi, **kurulu Windows'u canlı düzenleme** (C:\ veya VHD'ye), preset kaydetme/komut satırı (NTLCLI), bağımlılık ağacı görselleştirmesi.
- **Windows desteği:** Hedef imajlar XP'den Win11'e; ana makina Win7 SP1+.
- **Dağıtım:** winget (`ntlite`), Chocolatey. SHA-256 imzaları resmî sayfada yayınlanıyor.
- **Durum:** ÇOK AKTİF (12+ yıl kesintisiz geliştirme).

### 3.2 WinReducer — en eski aktif rakip
- **Site:** https://www.winreducer.net — **Forum:** https://forum.winreducer.net
- **Durum:** Mart 2026 itibarıyla aktif geliştirme (WinReducer Control Center 2026.3.0.0, Dev-Core 2026.3.1.0; "EX-110" sürümüyle **tüm Windows 11 sürüm ve edisyonları** destekleniyor, Insider edisyonları dahil).
- **Model:** Ücretsiz sürüm + ücretli "LICENSE+" edisyonları (kademeli özellik kilidi). Kaynak kodu kapalı.
- **Özellikler:** Bileşen kaldırma, preset sistemi, kayıt defteri tweak'leri, güncelleme/sürücü entegrasyonu, ISO üretimi. Ayrıca masaüstüne kurulan küçük "plugin" araçlarıyla aylık toplu güncellemeleri (ör. Win11 24H2 x64) otomatik indirebiliyor.
- **Not:** Win7/8/10/11'in tüm Nesillerini destekleyen EX serisi sürümleri var (EX-100 = Win11, EX-81 = Win8.1, EX-70 = Win7...).

---

## 4. Açık Kaynak ISO Düzenleme Toolkit'leri

### 4.1 MSMG Toolkit — efsane, ama şu an "kayıp"
- **Son resmî sürüm:** v13.7 (Mayıs 2024). Resmî sitesi şu an erişilemez durumda ve **resmî GitHub kuruluşu (msmg) tamamen boş** — depo kaldırılmış görünüyor.
- **Aynalar:** [mehedi-codes/msmg-toolkit](https://github.com/mehedi-codes/msmg-toolkit) (206 ★, arşivlenmiş yedek), [hunarrzgar/MSMG-Toolkit](https://github.com/hunarrzgar/MSMG-Toolkit) (7 ★, 2022 sürümü).
- **Özellikler:** Menü tabanlı script toolkit'i; bileşen kaldırma, uygulama provision kaldırma, telemetri temizliği, ISO'ya dil paketi/güncelleme/sürücü entegrasyonu. MyDigitalLife (MDL) forumunda doğdu.
- **Windows desteği:** 7/8/8.1/10/11 (topluluk rehberlerinde Win11 25H2'de kullanımı hâlâ anlatılıyor).
- **Durum:** DAĞITIM BELİRSİZ — yeni sürüm yok; dosya sitelerinden (MajorGeeks, FileHippo) v13.7 indirilebiliyor.

### 4.2 Winhance + WIMUtil — açık sahnenin yıldızı
- **Repo:** [memstechtips/Winhance](https://github.com/memstechtips/winhance) — **15.497 ★**, son push 5 Aralık 2026 — **Site:** https://winhance.net
- **Lisans:** PolyForm Shield 1.0.0 (kişisel ve ticari kullanım ücretsiz; çatallayıp rakip olarak dağıtmak yasak).
- **Özellikler:** Modern GUI'de debloat + optimize + özelleştirme; ayrıca:
  - **WIMUtil (Windows Installation Media Utility):** Sürücü ekleyerek **özel Windows ISO'su üretme**.
  - **Unattend Builder:** Seçimlerinden otomatik `autounattend.xml` üretme (Win11 donanım kontrolü bypass'ı, yerel hesap, kurulum sonrası otomatik script koyma dahil).
  - WinGet entegrasyonlu uygulama kurulumu, config dışa/içe aktarma.
- **Windows desteği:** 10 x64 22H2, 11 23H2/24H2/25H2 (test edilmiş).
- **Durum:** ÇOK AKTİF — sahnedeki en hızlı büyüyen açık kaynak proje.

### 4.3 Optimize-Offline — Win10 offline optimizasyon çerçevesi
- **Orijinal:** [DrEmpiricism/Optimize-Offline](https://github.com/DrEmpiricism/Optimize-Offline) (726 ★, geliştirme durdu)
- **Güncel fork:** [gdeliana/Optimize-Offline](https://github.com/gdeliana/Optimize-Offline) (123 ★, son push Temmuz 2023 — o da yavaşladı)
- **Özellikler:** PowerShell modülü; WIM/ESD üzerinde offline debloat, APPX provisioning kaldırma, Defender/telemetri ayarları, .NET 3.5 entegrasyonu.
- **Sınır:** Yalnızca **Windows 10 1803–2009 (20H2), x64**. Win11 için değil — MDL'de "ikisi de güncellenmiyor" diye dert yanılıyor; boşluğu NTLite/Winhance/tiny11builder dolduruyor.

### 4.4 WinUtil (Chris Titus Tech) — MicroWin / Win11 Creator
- **Repo:** [ChrisTitusTech/winutil](https://github.com/ChrisTitusTech/winutil) — **67.256 ★**, 7 Aralık 2026'da bile push — **Site:** https://winutil.christitus.com
- **Özellikler:** Canlı sistem tweak/debloat + program kurulum vitrini; **"MicroWin / Win11 Creator"** moduyla resmî ISO'dan bileşenleri budanmış, AI entegrasyonları temizlenmiş **özel Windows 11 ISO'su üretiyor** (USB'ye direkt yazma dahil).
- **Kullanım:** Tek satır PowerShell: `irm christitus.com/win | iex`
- **Çinçe uyarlaması:** [winutil-cn](https://github.com/yasewang1337-svg/winutil-cn) (1.068 ★, ISO yapımı + MCP arayüzü eklemiş — donanım kısıtlı makineler için ilginç).

### 4.5 CodingWonders/MicroWin — bağımsız MicroWin
- **Repo:** [CodingWonders/MicroWin](https://github.com/CodingWonders/MicroWin) — 374 ★, son push 21 Ekim 2026
- "It's time to 'reset' Windows." — winutil'dakinden bağımsız, DISMTools geliştiricisinin imaj sıfırlama/budama projesi.

### 4.6 Windows-ISO-Debloater
- **Repo:** [itsNileshHere/Windows-ISO-Debloater](https://github.com/itsNileshHere/Windows-ISO-Debloater) — 328 ★, Mayıs 2026
- PowerShell ile ISO debloat otomasyonu (Win10/11; önyüzele otomatik tweak enjeksiyonu).

### 4.7 Win-Debloat-Tools
- **Repo:** [LeDragoX/Win-Debloat-Tools](https://github.com/LeDragoX/Win-Debloat-Tools) — 6.330 ★, **arşivlenmiş** (son push Ekim 2026)
- GUI'li, "minimal OS kurulumu gibi" debloat aracı; ISO'dan bağımsız ama kurulum sonrası sahnenin klasiklerindendi.

### 4.8 Diğer açık kaynak ISO düzenleyicileri (yeni/ufak ama işlevsel)
| Repo | ★ | Son push | Ne yapıyor? |
|---|---|---|---|
| [Suraj-Singh1/TejOS](https://github.com/Suraj-Singh1/TejOS) | 37 | Eyl 2026 | PowerShell+DISM ile debloat edilmiş, TPM bypass'lı Win11 ISO'su üretir |
| [Gorstaks/TrimKit](https://github.com/Gorstaks/TrimKit) | 0 | **Kas 2026** | "Açık kaynak NTLite alternatifi" — Windows imaj özelleştirici/budayıcı |
| [Gorstaks/Debloat](https://github.com/Gorstaks/Debloat) | 0 | Kas 2026 | NTLite + WinReducer **preset** koleksiyonu (hazır ayar dosyaları) |
| [icewer/WinISO-Builder](https://github.com/icewer/WinISO-Builder) | 0 | Kas 2026 | GUI ile ISO setup özelleştirme (bileşen ekle/çıkar) |
| [rmz3t-dev/DeOxide11](https://github.com/rmz3t-dev/DeOxide11) | 0 | **Ara 2026** | Win11 ISO kurulum + tweak; Store/telemetri bypass |
| [Jerophin123/win11-custom-iso](https://github.com/Jerophin123/win11-custom-iso) | 0 | Kas 2026 | Debloat + gizlilik + katılımsız Win11 ISO builder |
| [Carl00-mpeek/carl-windows-builder](https://github.com/Carl00-mpeek/carl-windows-builder) | 0 | **Ara 2026** | Debloat edilmiş Win10/11 ISO builder |
| [danielmaude28/win10-debloat-iso-builder](https://github.com/danielmaude28/win10-debloat-iso-builder) | 0 | Kas 2026 | **GitHub Actions** ile bulutta debloat Win10 ISO build'i |
| [YTxFSGAMERz/WinAurex-OS-Builder](https://github.com/YTxFSGAMERz/WinAurex-OS-Builder) | 4 | Ara 2026 | "Zero-Bloat Win11 Image Engineering Framework" |
| [bilbospocketses/tiny11options](https://github.com/bilbospocketses/tiny11options) | 5 | Kas 2026 | WebView2+WPF sihirbazlı Win11 ISO özelleştirici GUI |
| [R-Rinku/Winutil-Max](https://github.com/R-Rinku/Winutil-Max) | 1 | Ara 2026 | winutil fork'u + özel ISO builder |
| [Eyevou/NTLitePresets](https://github.com/Eyevou/NTLitePresets) | 47 | Kas 2026 | NTLite için hazır preset: "%99 uyumlu, sürücünü kendin getir, update alabilir" |

---

## 5. "Tiny/Lite" ISO Builder'ları

### 5.1 tiny11builder
- **Repo:** [ntdevlabs/tiny11builder](https://github.com/ntdevlabs/tiny11builder) — **22.842 ★**, 30 Ekim 2026 —
- Artık PowerShell script'inden **WinUI masaüstü uygulamasına** dönüştü: resmî Microsoft imajını veya kendi ISO'nu seç, kalacak uygulamaları seç, Tiny11 / Tiny11 Core / **Custom** modlarıyla kurulum medyası üret (Turbo mod + yarım kalan build'i kaldığı yerden sürme dahil). Kaynak medyaya dokunmaz, yeniinstaller üretir.
- **Hazır ISO dağıtımı:** https://tiny11.net (builder ile üretilen Tiny11 imajlarının resmî indirme noktası). Not: ntdevlabs'ın esnek `tiny10builder` ve `tiny11` depoları GitHub'dan kaldırılmış; aktif depo builder + nano11.

### 5.2 tiny11builder türevleri / akrabaları
| Repo | ★ | Not |
|---|---|---|
| [ntdevlabs/nano11](https://github.com/ntdevlabs/nano11) | 1.847 | "Olası en budanmış Windows 11" — script |
| [kelexine/tiny11-automated](https://github.com/kelexine/tiny11-automated) | 222 | **CI/CD ile tam otomatik** tiny11 build hattı (7 Aralık 2026'da bile push!) |
| [woorf-software/Tiny11-GUI](https://github.com/woorf-software/Tiny11-GUI) | 53 | tiny11 için GUI kabuk |
| [electroglyph/ps_tiny11](https://github.com/electroglyph/ps_tiny11) | 112 | Başka bir PowerShell tiny11 (arşiv) |
| [yuzorhan/Tiny10-Builder](https://github.com/yuzorhan/Tiny10-Builder) | 43 | Otomatik, optimize tiny10 build script'i |
| [CodecPie/tiny11-mirror](https://github.com/CodecPie/tiny11-mirror) | 106 | Tiny11 imaj aynası |

---

## 6. Playbook Sistemleri (AME Wizard Ekosistemi)

**AME Wizard** (yeni adıyla "AME", https://amelabs.net — Ameliorated-LLC): sürükle-bırak `.apbx` playbook dosyalarıyla Windows'u dönüştüren açık kaynak motor. Playbook'lar YAML tabanlı; NTLite konfigürasyonunu playbook'a çevirme rehberi bile var. Çekirdek bileşenleri açık kaynak: [trusted-uninstaller-cli](https://github.com/Ameliorated-LLC/trusted-uninstaller-cli) (373 ★, MIT).

| Playbook / Proje | Repo / Site | ★ / Durum | Öne çıkanlar |
|---|---|---|---|
| **Atlas** (AtlasOS) | [Atlas-OS/Atlas](https://github.com/Atlas-OS/Atlas) + https://atlasos.net | **22.477 ★**, GPL-3.0, çok aktif | Oyun/performans odaklı; boot RAM 2,9 GB → ~1,4 GB iddiası; "Atlas Manager" ile temiz kurulum + **Atlas ISO** üretimi; güvenlik ayarlarını kullanıcı seçiyor (Defender, VBS kapatılabilir ama uyarılı) |
| **ReviOS (Revision)** | [meetrevision/playbook](https://github.com/meetrevision/playbook) + https://revi.cc | **2.154 ★**, CC-BY-SA-4.0, sürüm 26.10 (9 Ekim 2026) | Hafif + stabil; Win10 21H2/22H2, Win11 23H2→26H2 + LTSC desteği; **Win11 ISO'ya enjekte edilebilir**; kişiselleştirme için [revision-tool](https://github.com/meetrevision/revision-tool) (482 ★) |
| **FSOS-X** | https://fsosx.com (FrameSync Labs) | R12H1 (2 Aralık 2026), PolyForm Non-Commercial, kaynak-açık | Yüksek seviye oyuncu odaklı; "Dash" yönetim aracı; AME Wizard ile uygulanır |
| **Privacy+** | [Ameliorated-LLC/privacy_plus](https://github.com/Ameliorated-LLC/privacy_plus) | 93 ★, Win11 playbook | AME'nin kendi gizlilik playbook'u |
| **AME 10** | [Ameliorated-LLC/AME-10](https://github.com/Ameliorated-LLC/AME-10) | 43 ★, Win10 playbook | Klasik "AME deneyimi"nin Win10 edisyonu |
| **RapidOS** | [rapid-community/RapidOS](https://github.com/rapid-community/RapidOS) | 121 ★ | Win10/11 güçlendirme modifikasyonu |
| **AtmosphereOS** | [AtmosphereTeam/AtmosphereOS](https://github.com/AtmosphereTeam/AtmosphereOS) | 20 ★ | Yeni nesil topluluk playbook'u |
| **UltraOS** | [UltraOS-Project/playbook](https://github.com/UltraOS-Project/playbook) | 10 ★ | Win11 26H2 optimizasyon playbook'u |
| **jointhearkanoid/playbook** | [jointhearkanoid/playbook](https://github.com/jointhearkanoid/playbook) | 19 ★ | AME Wizard için resmî playbook şablon deposu |
| **AtlasOS-Win10-LTSC-2021** | [festverse/AtlasOS-Win10-LTSC-2021](https://github.com/festverse/AtlasOS-Win10-LTSC-2021) | 7 ★ | Atlas'ın **gayriresmî** Win10 IoT LTSC uyarlaması |
| **SynergyOS** | [arnislive/SynergyOS](https://github.com/arnislive/SynergyOS) | 0 ★, Ara 2026 | Açık kaynak Win11 Pro playbook + "Synergy Manager" |
| **ChamberTech Playbook** | [ChamberTechFPS/Playbook](https://github.com/ChamberTechFPS/Playbook) | 1 ★ | Rekabetçi oyun kurulum playbook'u |

**Kapalı kaynak oyun sahnesi (playbook/ISO hibrit):** **ggOS** (getggos — X/Discord üzerinden dağıtım, gecikme/performans tweak'leri), **XOS**, **RekOS** ([Reknotic/RekOS](https://github.com/Reknotic/RekOS), 41 ★, GitHub'da hazır gaming ISO). Bunlar kaynak paylaşmadığı için güvenlik tarafında temkinli yaklaşılmalı (bkz. bölüm 16).

---

## 7. ISO İndirme / Oluşturma Kaynakları (UUP, MCT, ESD)

ISO editörüne girdi olarak **orijinal ISO** gerekir. Kaynaklar:

### 7.1 UUP dump — Microsoft'un arka kapısı
- **Site:** https://uupdump.net (açık kaynak; kaynak kodu sitede linked)
- Windows Update (UUP) altyapısından **her sürümü** indirir: Win11 21H2→26H2 (Beta/Experimental/Insider dahil), Win10 22H2, Windows Server, x64 + ARM64, dil seçimi. İndirdiği ESD/UUP paketlerini **bootable ISO'ya çevirir**.
- **Akrabalar:**
  | Araç | ★ | Not |
  |---|---|---|
  | [OSTooling/UUPMediaCreator](https://github.com/OSTooling/UUPMediaCreator) | 845 | C# ile UUP → ISO/WIM/VHD (çapraz platform, ARM64 desteği) |
  | [TuringSoftware/CrystalFetch](https://github.com/TuringSoftware/CrystalFetch) | 1.115 | **macOS** üzerinde UUPDump'tan Win11 ISO üretimi |
  | [rgl/uup-dump-get-windows-iso](https://github.com/rgl/uup-dump-get-windows-iso) | 75 | Betik: en güncel Windows'u UUP'tan ISO yapar |
  | [btwiuse/uupdump](https://github.com/btwiuse/uupdump) | — | Docker imajı: Linux/WSL2'de Win11 ISO üretimi |
  | [Lourdle/UUPAssistant](https://github.com/Lourdle/UUPAssistant) | 7 | UUP indirici + ISO/WIM üretici + kurulum/yükseltme yardımcısı (Ara 2026, yeni) |
  | [codeon314/UUPBuilder](https://github.com/codeon314/UUPBuilder) | 1 | UUP Dump için masaüstü GUI |
  | GitHub Actions ile bulutta ISO build: [marcinmajsc/uup-dump-build-and-get-windows-iso](https://github.com/marcinmajsc/uup-dump-build-and-get-windows-iso) (27 ★), [suddenBook/UUP_ISO](https://github.com/suddenBook/UUP_ISO) (2 ★), [wzwtt/uup-on-actions](https://github.com/wzwtt/uup-on-actions) (2 ★), [Loopz976/gerar-iso-windows-uupdump](https://github.com/Loopz976/gerar-iso-windows-uupdump) (1 ★) | | Microsoft sunucularından indirip GitHub'ın sunucusunda ISO'yu derliyorlar |

### 7.2 Media Creation Tool alternatifleri
- **[AveYo/MediaCreationTool.bat](https://github.com/AveYo/MediaCreationTool.bat)** — 10.337 ★. Universal MCT sarmalayıcı: 1507'den 11'e tüm sürümler, Auto Setup, Orijinal Retail ISO modu. (Son push Ağustos 2024 — "bitmiş" eser.)
- **[pbatard/Fido](https://github.com/pbatard/Fido)** — 2.900 ★, GPLv3, Kasım 2026'da aktif. Rufus'un içindeki script: Microsoft'un **perakende ISO** linklerini otomatik çeker (SHA-1 ile doğrulanabilir orijinal imajlar — MCT ISO'larından farklı olarak değişmemiş olur). UEFI Shell ISO'ları da indirir.
- **HeiDoc Windows and Office ISO Download Tool** — https://www.heidoc.net — Win7/8.1/10 + Office ISO'larını Microsoft sunucularından çeken klasik Windows aracı.
- **Resmî:** Microsoft Media Creation Tool, Windows 11 Installation Assistant, VLSC/Visual Studio abonelikleri.

### 7.3 ESD → ISO dönüştürücüler
- **[abbodi1406/BatUtil](https://github.com/abbodi1406/BatUtil)** — 1.529 ★, **2 Aralık 2026'da güncellendi**. İçinde:
  - `esd-decrypter-wimlib`: şifreli/açık ESD'yi bootable ISO/WIM/ESD'ye çeviren efsane script.
  - `uup-converter-wimlib`: UUP paketlerinden ISO üretimi (birçok aracın motoru bu).
  - Ayrıca WHD (Windows Hotfix Downloader yedeği, 688 ★), vcredist AIO (8.336 ★) gibi kurulum-ekosistemi araçları.
- **[mattieb/windows-esd-to-iso](https://github.com/mattieb/windows-esd-to-iso)** (91 ★) + **download-windows-esd**: ESD'yi çok-edisyonlu, resmî ISO'ya yakın ISO'ya çevirir; **Microsoft'un ARM ISO dağıtmaması** sorununa çözüm (VMware Fusion/UTM için ARM ISO üretir).
- **[AndreaCicca/w11arm_esd2iso](https://github.com/AndreaCicca/w11arm_esd2iso)** (10 ★): Win11 **ARM64** ISO üretimi.
- **WoR projesi ESD Image Downloader** (worproject.com/esd): Windows-on-Raspberry sahnesi için ESD indirici.
- **0xNikilite gist** (`windows-esd-to-iso.ps1`): ADK DISM ile minimal PowerShell çözüm.

---

## 8. DISM / WIM Tabanlı Araçlar

ISO düzenlemenin "motor katmanı". Hepsi offline imaj bağlama/servisleme yapabilir:

| Araç | Repo/Site | ★ | Durum | Not |
|---|---|---|---|---|
| **Dism++** | [Chuyu-Team/Dism-Multi-language](https://github.com/Chuyu-Team/Dism-Multi-language) + https://www.chuyu.me | **20.904** | Push Ekim 2026 (geliştirme yavaş ama repo canlı, son stabil sürüm GitHub Releases'te) | Ücretsiz+portable; offline WIM mount, bileşen yönetimi, cleanup, compact OS, sürücü/güncelleme — "ücretsiz NTLite" denilen buydu; NTLite'ın en çok önerilen ücretsiz alternatifi |
| **DISMTools** | [CodingWonders/DISMTools](https://github.com/CodingWonders/DISMTools) | 1.593 | **7 Aralık 2026 push — çok aktif** | Modern, kapsamlı DISM GUI'si; offline imaj işleme, kurtarma, sistem yönetimi "bağlantı noktası" |
| **dism-pro** | [e-choness/dism-pro](https://github.com/e-choness/dism-pro) | 0 | **YENİ (Kas 2026)** | "Dism++'ın temiz oda açık kaynak halefi" — küçük, portable Windows aracı vaadi. İzlemeye değer |
| **DISM GUI** | [mikecel79/DISMGUI](https://github.com/mikecel79/DISMGUI) | 316 | Eski klasik (2011'den beri) | DISM komut satırına basit GUI |
| **wimlib** | https://wimlib.net + [ebiggers/wimlib](https://github.com/ebiggers/wimlib) (mirror, 233 ★) | — | Aktif (wimlib.net) | WIM işlemenin açık kaynak C kütüphanesi + `wimlib-imagex` CLI'sı. UUP dump, ESD decrypter, WinDiskWriter gibi onlarca aracın motoru. Bağlantılar: [ied206/ManagedWimLib](https://github.com/ied206/ManagedWimLib) (C#, 27 ★), [jeffkl/ManagedWimgApi](https://github.com/jeffkl/ManagedWimgApi) (40 ★), [chris1111/Wimlib-Imagex-Package](https://github.com/chris1111/Wimlib-Imagex-Package) (macOS paketi, 49 ★) |
| **WimWizard** | [TacII/WimWizard](https://github.com/TacII/WimWizard) | 70 | Kasım 2026, aktif | SCCM senaryosu: aylık tam yamalı + dil paketli WIM üretimini otomatikleştirir, istenmeyen uygulamaları söker. "WimWitch öldü, yeni Wizard geldi" diye tanıtıldı |
| **WimWitch-tNG** | [EdenNelson/WimWitch-tNG](https://github.com/EdenNelson/WimWitch-tNG) | çok yeni | WimWitch'in "next generation" PowerShell modülü + GUI fork'u. Atası [alaurie/WimWitchFK](https://github.com/alaurie/WimWitchFK) (89 ★) ve [camahoe/WimWitchFK-24H2](https://github.com/camahoe/WimWitchFK-24H2) (7 ★) | WIM Witch (msendpointmgr.com) projesi öldü; topluluk fork'ları sürdürüyor |
| **OSDBuilder** | [OSDeploy/OSDBuilder](https://github.com/OSDeploy/OSDBuilder) | 221 | 2025 | Kurumsal offline WIM servisleme PowerShell modülü (SCCM/MDT ekosistemi) |
| **OSDCloud** | OSDeploy (osdeploy.com) | — | Aktif | WinPE'den buluttan Windows dağıtımı; OSD modülü ailesi |
| **WindowsBuilder** | [buildcenter/WindowsBuilder](https://github.com/buildcenter/WindowsBuilder) | 39 | 2020 | "WIM imajını kolayca derinlemesine özelleştir" |
| **WinB** | [DjArt/WinB](https://github.com/DjArt/WinB) | 26 | 2019 | Windows imaj builder |
| **ADKTools** | [gdiaz384/ADKTools](https://github.com/gdiaz384/ADKTools) | 35 | eski | ADK/WIM yönetim script'leri |
| **convert-windowsimage** | [nerdile/convert-windowsimage](https://github.com/nerdile/convert-windowsimage) | 46 | 2017 | ISO/WIM → VHD dönüştürücü (klasik) |
| **WinDeployStudio** | [intelfans/WinDeployStudio](https://github.com/intelfans/WinDeployStudio) | 38 | Kas 2026 | WTG (Windows To Go), Mirror Center, araç kutusu + AI asistan içeren dağıtım paketi |

**Resmî araç zinciri (Microsoft):**
- **Windows ADK**: DISM (imaj servisleme), **WSIM** (Windows System Image Manager — autounattend.xml'in resmî üreticisi), **oscdimg** (bootable ISO oluşturucu — tüm third-party araçların sırrı bu), MakeWinPEMedia.
- **MDT (Microsoft Deployment Toolkit)**: son sürüm 8450 (Aralık 2017). Windows 11 için resmî güncelleme gelmedi; proje fiilen emekli. Kurumsal taraf artık OSDCloud/SCCM/Autopilot'a kaydı.

---

## 9. Katılımsız (Unattended) Kurulum Üreticileri

| Araç | ★ | Durum | Not |
|---|---|---|---|
| **Schneegans UnattendGenerator** | [cschneegans/unattend-generator](https://github.com/cschneegans/unattend-generator) (2.426 ★) + https://unattended.schneegans.de | Aktif (Kasım 2026) | Web arayüzüyle sürükle-bırak `autounattend.xml` üretimi: kullanıcı hesapları, bölge, ürün anahtarı, Win11 donanım bypass'ı, gizlilik cevapları, **kurulum sonrası PowerShell script'i gömme**. Sahanın standardı |
| **UnattendedWinstall** | [memstechtips/UnattendedWinstall](https://github.com/memstechtips/UnattendedWinstall) | 6.043 ★, aktif | Winhance yazarının **hazır özelleştirilmiş answer file** koleksiyonu (debloat odaklı) — "kopyala, USB'ye at, bitsin" |
| **rbardtke/windows-unattend-generator** | 11 ★ | Kas 2026 | Saf HTML/JS web uygulaması |
| **Esam-Haraz/UnattendBuilder** | 1 ★ | Ara 2026 | İki dilli (EN/AR) answer-file builder |
| **QuickWinstall** | 2 ★ | 2025 | Açık kaynak autounattend üreticisi |
| **j0p3s/autounattended-generator** | 2 ★ | Ara 2026 | Kesintisiz kurulum üreticisi |
| **zack-zzq/unattended-generator-web** | 5 ★ | 2026 | Çince web tabanlı üretici |
| **skyfalconua/autounattend.js** | 0 ★ | 2025 | JS tabanlı config üretici |
| **WSIM (ADK)** | — | resmî | WIM'i açıp tüm bileşenlerin ayarlarını görsel düzenler; XML'i elle yazmak istemeyenin resmî yolu |

Not: **Winhance**'in Unattend modu da seçimlerinden otomatik answer file üretip WIMUtil ile ISO'ya gömüyor (bkz. 4.2). **MDT** task sequence'ları da katılımsız kurulumun kurumsal hâliydi.

---

## 10. Kurulum Sonrası Debloat / Tweak Araçları (canlı sistem)

ISO düzenlemek istemeyenlerin yolu — "vanilla ISO + kurulum sonrası temizlik":

### 10.1 Devler
| Araç | ★ | Durum | Öne çıkanlar |
|---|---|---|---|
| [**Win11Debloat**](https://github.com/Raphire/Win11Debloat) | **64.822** | Çok aktif | Tek satır kurulum (`irm debloat.raphi.re`), GUI/CLI, audit mode desteği, ayar dışa/içe aktarma; Copilot/Recall temizliği |
| [**winutil**](https://github.com/ChrisTitusTech/winutil) | **67.256** | Çok aktif | Tweak + program vitrini + MicroWin/Win11 Creator (ISO üretimi) |
| [**Optimizer**](https://github.com/Hellzerg/Optimizer) (Hellzerg) | 18.521 | Aktif | Portable, 400+ tweak, gizlilik + performans; çok dil |
| [**optimizerDuck**](https://github.com/itsfatduck/optimizerDuck) | **14.024** | **Yeni yıldız** (6 Aralık 2026) | Açık kaynak performans/gizlilik optimizer — 2026'nın sürprizi, inanılmaz hızlı büyüyor |
| [**Sophia Script**](https://github.com/farag2/Sophia-Script-for-Windows) | 10.013 | Aktif | "GitHub'daki en gelişmiş PowerShell ince ayar modülü"; Win10/11 + LTSC; GUI'si: [SophiApp](https://github.com/Sophia-Community/SophiApp) (5.256 ★) |
| [**Bloatynosy**](https://github.com/builtbybel/Bloatynosy) (builtbybel) | 5.951 | Aktif | "The Windows debloater" — AI özellikleri/ads/reklam temizliği; yazarın diğer araçları: [privatezilla](https://github.com/builtbybel/privatezilla) (3.726 ★), [bloatbox](https://github.com/builtbybel/bloatbox) (1.890 ★) |
| [**RyTuneX**](https://github.com/rayenghanmi/RyTuneX) | 5.675 | Aktif | WinUI 3 + .NET ile yazılmış modern tune motoru |
| [**privacy.sexy**](https://github.com/undergroundwires/privacy.sexy) | 6.200 | Aktif | Web arayüzünde tıklayarak **kişisel tweak script'i üret** (Win/mac/Linux) |
| [**winscript**](https://github.com/flick9000/winscript) | 3.098 | Aktif (7 Aralık 2026) | Kendi Windows script'ini bloklarla kur |

### 10.2 Orta boy / klasikleşmiş
- [Sycnex/Windows10Debloater](https://github.com/Sycnex/Windows10Debloater) — 18.792 ★, **arşiv**. 2017-2023'ün efsanesi.
- [W4RH4WK/Debloat-Windows-10](https://github.com/W4RH4WK/Debloat-Windows-10) — 6.129 ★, arşiv. Script koleksiyonunun atası.
- [ChrisTitusTech/win10script](https://github.com/ChrisTitusTech/win10script) — 3.447 ★, arşiv.
- [Teraskull/PyDebloatX](https://github.com/Teraskull/PyDebloatX) — 1.680 ★. Python GUI ile uygulamaları kaldır.
- [thedogecraft/sparkle](https://github.com/thedogecraft/sparkle) — 2.180 ★, aktif (Kasım 2026). "Bilgisayarını hızlandır" debloat uygulaması.
- [Greedeks/GTweak](https://github.com/Greedeks/GTweak) — 1.886 ★, aktif. Portable "ideal kurulum" aracı.
- [99natmar99/Windows-11-Fixer](https://github.com/99natmar99/Windows-11-Fixer) — 1.278 ★ (2023'te durdu).
- [WhatTheBlock/WindowsSimplify](https://github.com/WhatTheBlock/WindowsSimplify) — 1.279 ★, arşiv.
- [nyxiereal/XToolbox](https://github.com/nyxiereal/XToolbox) — 975 ★, arşiv. 150+ tweak koleksiyonu.
- [semazurek/ET-Optimizer](https://github.com/semazurek/ET-Optimizer) — 635 ★, aktif. Performans/debloat/GUI.
- [simeononsecurity/Windows-Optimize-Harden-Debloat](https://github.com/simeononsecurity/Windows-Optimize-Harden-Debloat) — 1.394 ★ + [Windows-Optimize-Debloat](https://github.com/simeononsecurity/Windows-Optimize-Debloat) (299 ★). STIG uyumlu sertleştirme odaklı.
- [gordonbay/Windows-On-Reins](https://github.com/gordonbay/Windows-On-Reins) — 485 ★. Powershell harden/debloat/optimize.
- [he3als/EdgeRemover](https://github.com/he3als/EdgeRemover) — 533 ★. Edge'i "doğru şekilde" kaldır/geri getir.
- [Aetherinox/pause-windows-updates](https://github.com/Aetherinox/pause-windows-updates) — 936 ★. Güncellemeleri duraklat + Recall/Copilot temizliği.
- [teeotsa/windows-11-debloat](https://github.com/teeotsa/windows-11-debloat) — 615 ★ (2023).
- [TheBeardofKnowledge/TBOK-Win11Optimizer](https://github.com/TheBeardofKnowledge/TBOK-Win11Optimizer) — 497 ★, "işletmeler için güvenli" optimize edici.
- [WinTweakers/WindowsToolbox](https://github.com/WinTweakers/WindowsToolbox) — 223 ★, arşiv.
- [alfinauzikri/WinCustom](https://github.com/alfinauzikri/WinCustom) — 305 ★. Win10/11 özelleştirme kaynak derlemesi.
- [rcmaehl/WhyNotWin11](https://github.com/rcmaehl/WhyNotWin11) — 6.375 ★, aktif. ISO'ya dokunmadan önce: "PC'n Win11'e neden uygun değil?" kontrolü.

---

## 11. WinPE / Kurtarma Ortamı Builder'ları

Mini-Windows (WinPE) ISO'ları üreten/özelleştiren araçlar:

- **[PEBakery](https://github.com/PEBakery/PEBakery)** — 374 ★, Kasım 2026'da aktif. Efsanevi **WinBuilder**'ın açık kaynak, modern halefi: script motoruyla WinPE/WinRE özelleştirme. ([dokümantasyon](https://github.com/pebakery/pebakery-docs) ayrı repoda, 27 ★; deneysel [ChirsPE](https://github.com/pebakery/chrispe) 49 ★)
- **[PhoenixPE](https://github.com/PhoenixPE/PhoenixPE)** — 671 ★, **4 Aralık 2026 push — çok aktif**. PEBakery tabanlı; Win10/Win11 kaynaklı kurtarma/rescue ortamı; eski WinBuilder projelerinin hız/özellik açığını kapatıyor.
- **[cmartineztech/WinPEBuilder](https://github.com/cmartineztech/WinPEBuilder)** — 148 ★, Kasım 2026. PowerShell iş akışıyla sürücü/script/güncelleme/opsiyonel paket ekleyip WinPE ISO/USB üretir.
- **[hawkinf/winpe-builder](https://github.com/hawkinf/winpe-builder)** — 0 ★, Ara 2026 (yeni). BIOS+UEFI WinPE ISO üretici + **görsel masaüstü editörü** (Portekizce arayüz).
- **[Pnwcomputers/PNWC-WinPE-Builder](https://github.com/Pnwcomputers/PNWC-WinPE-Builder)** — 0 ★, Kasım 2026. Kaynak-kod-tabanlı x64 WinPE deployment/recovery medyası.
- **Sergei Strelec WinPE** (sergeistrelec.ru) — Rus sahnesinin ünlü, **kapalı kaynak** hazır WinPE dağıtımı (bakım/onarım araç paketiyle gelir). Kaynak paylaşılmaz.
- **[Mexit/MultiOS-USB](https://github.com/Mexit/MultiOS-USB)** — 1.173 ★. ISO/WIM imajlarını USB'den doğrudan boot eden çoklu-OS yükleyici (Ventoy benzeri).

---

## 12. USB / Kurulum Medyası Araçları

- **[Rufus](https://github.com/pbatard/rufus)** — 38.622 ★, aktif. Sadece USB yazıcı değil: Win11 ISO'su seçildiğinde **"Extended Windows 11 Installation"** seçenekleri — TPM 2.0 / Secure Boot / 4 GB RAM gereksinimini kaldırma, Microsoft hesabı zorunluluğunu kaldırma (yerel hesap), OneDrive/telemetri kısıtlama seçenekleri sunar. ISO içeriğini USB üzerinde hafifçe düzenlediği için "yarı ISO editörü" sayılır.
- **[Ventoy](https://github.com/ventoy/Ventoy)** — 81.585 ★. ISO'ları USB'ye kopyala-yapıştır ile çoklu boot; [fcjr/ventoy-mac](https://github.com/fcjr/ventoy-mac) (34 ★) macOS portu.
- **[TechUnRestricted/WinDiskWriter](https://github.com/TechUnRestricted/WinDiskWriter)** — 5.015 ★. **macOS'tan** Windows bootable USB + Win11 TPM/Secure Boot yaması.
- **[Broly1/Windusb](https://github.com/Broly1/Windusb)** — 41 ★. Linux'tan Windows USB'si (bash).
- **[chris1111/Create-Windows-USB](https://github.com/chris1111/Create-Windows-USB)** — 32 ★. macOS'ta wimlib tabanlı USB üretimi.
- **[sraedler/AutoVentoyWin](https://github.com/sraedler/AutoVentoyWin)** — 28 ★. Ventoy + script'lerle katılımsız kurulum otomasyonu.
- **[mattish91/DeploySmart](https://github.com/mattish91/DeploySmart)** — 23 ★. Yeni kurulum/reinstall kolaylaştırıcı.

---

## 13. Genel Amaçlı ISO Araçları (dosya düzeyi)

Windows özgü olmayan ama ISO'yu klasör gibi açıp dosya değiştirmeye (install.wim takası, autounattend.xml atma, boot dosyası ekleme) yarayanlar:

- **AnyBurn** — https://www.anyburn.com — ücretsiz; ISO oluştur/aç/dönüştür/yak.
- **UltraISO / PowerISO** — ücretli klasikler; ISO içeriğini doğrudan düzenleme (NTLite topluluğunda "ISO içindeki wim'i değiştirmek için UltraISO kullan" tavsiyesi yaygın).
- **ImgBurn** — ücretsiz yakma aracı; kurulum paketinde reklam yazılımı uyarıları olduğundan resmî siteden indirmek şart.
- **7-Zip** — ISO'yu açar/oluşturur (boot kaydı üretmez).
- **oscdimg** (Microsoft ADK) — bootable Windows ISO'nun resmî komut satırı üreticisi; MDL'de "bootable ISO için en iyisi hangisi: PowerISO, UltraISO, oscdimg?" tartışması hep oscdimg'de biter.
- **xorriso / mkisofs (genisoimage)** — açık kaynak CLI ISO üreticileri (Linux tarafı).
- **Quick ISO File Creator / Batch ISO Creator** — Microsoft Store'dan ücretsiz modern GUI'ler (klasörü ISO'ya çevirir).
- **WinCDEmu** — ISO mount (ücretsiz, açık kaynak).
- **WinImage** — disk imajı klasiği (FAT/ISO düzeyi).

---

## 14. Türkiye'den Araçlar

Türk geliştiricilerin ürettiği, TechnoPat/HectoPat topluluğunda tanınan araçlar:

| Araç | Repo | ★ | Durum | Not |
|---|---|---|---|---|
| **RhemeSetup** | [rheme18/RhemeSetup](https://github.com/rheme18/RhemeSetup) | 18 | Ekim 2026 | Kurulum sonrası hızlı optimizasyon + yapılandırma; Winget kütüphanesi, gereksiz yazılım kaldırma, telemetri engelleme; Electron tabanlı, açık kaynak; [TechnoPat tanıtımı](https://www.technopat.net/sosyal/konu/rhemesetup-windows-kurulum-sonrasi-hizli-optimizasyon-yapilandirma-araci.4147011) |
| **WinToolify** | [burakarslan0110/WinToolify](https://github.com/burakarslan0110/WinToolify) | 41 | Kasım 2026 | PowerShell araç kutusu: onarım, servis yönetimi, tweak |
| **after-format** | [caglaryalcin/after-format](https://github.com/caglaryalcin/after-format) | 27 | **7 Aralık 2026 — bugün güncel!** | Win11 format sonrası kurulum/ayar script'i |
| **WinLove** | [shadesofdeath/WinLove](https://github.com/shadesofdeath/WinLove) | 8 | Kasım 2026 | **Windows imaj (ISO/WIM) özelleştirme aracı — ücretsiz, açık kaynak; Türkiye'den** |
| **PS-Installers** | [serkanaltin/PS-Installers](https://github.com/serkanaltin/PS-Installers) | 0 | Kasım 2026 | BT ekipleri için WPF "Hızlı Kurulum Merkezi" |
| **Tiny10-Builder** | [yuzorhan/Tiny10-Builder](https://github.com/yuzorhan/Tiny10-Builder) | 43 | Kasım 2026 | Otomatik tiny10 ISO build script'i |
| **Winutil-Max** | [R-Rinku/Winutil-Max](https://github.com/R-Rinku/Winutil-Max) | 1 | Aralık 2026 | winutil fork + özel ISO builder |

Türkçe rehber kaynağı: TechnoPat Sosyal "Windows 10 katılımsız kurulum nasıl yapılır?" konusu ve "[Katılımsız Kurulum Oluşturma](https://www.technopat.net/sosyal/konu/katilimsiz-kurulum-olusturma.474013)" rehberi (7z SFX + NTLite/$OEM$ yöntemleri).

---

## 15. Tarihe Karışmış Klasikler (müze bölümü)

| Araç | Dönem | Hikâye |
|---|---|---|
| **nLite** (nliteos.com) | 2004–2013 | Windows 2000/XP/2003'un efsane editörü (Nuhi). Bileşen silme + service pack entegrasyonu ("slipstream") kavramını yaydı. Son sürüm 1.4.9.x. Yaratıcısı sonra NTLite'a geçti |
| **vLite** | 2007–2008 | Vista için nLite devamı; Nuhi'nin "kapanış" projesi |
| **RT Seven Lite** | 2009–2011 | Win7'nin en popüler editörü; bileşen kaldırma + katılımsız + tema. Terk edildi |
| **7Customizer** | 2009–2013 | Win7 için açık kaynak topluluk editörü (SourceForge) |
| **WinToolkit** (Legolash2o) | 2010–2015 | Win7/8 için All-In-One Disk Creator, ISO Maker, addon sistemi; wincert.net'in yıldızı. GitHub'da [Legolash2o/WinToolkit_v1](https://github.com/Legolash2o/WinToolkit_v1) (36 ★) duruyor |
| **WinBuilder** | 2006–2016 | WinPE ISO üretmenin script platformu; PEBakery'nin atası |
| **MDT** | 2010–2017 | Microsoft'un ücretsiz dağıtım aracı (8450 son). Win11'e resmî destek gelmedi; emekliye ayrıldı |
| **WIM Witch** | 2019–2024 | msendpointmgr.com'un SCCM sever WIM GUI'si; geliştirme durdu → WimWitch-tNG / WimWizard sürdürüyor (bkz. bölüm 8) |

Bu dönemin araçları Win7/XP ISO'ları hâlâ düzenleyebilir; Win7 ISO'suna dokunacaksan günümüzde en pratik yol NTLite'ın **legacy kurulum paketi** (Win7+ 32/64-bit ana makina desteği) veya WinReducer EX-70.

---

## 16. Hazır "Custom Windows" ISO'ları + GÜVENLİK UYARISI

Editör kullanmak yerine başkasının budanmış ISO'sunu indirmek (sahnede "custom Windows" denir): **Tiny11** (tiny11.net), **Ghost Spectre** (SuperLite), **ReviOS** (revi.cc/download), **Atlas** (Atlas ISO), **FSOS-X**, **ggOS**, **XOS**, **RekOS**...

> **⚠️ GÜVENLİK UYARISI**
> 1. **Kaynak kapalıysa güvenme.** Ghost Spectre gibi dağıtımlarda kod denetlenemez; toplulukta backdoor/miner endişeleri düzenli dile geliyor, "ISO'da değil, kurulumdan sonra çalışan zamanlanmış görevde olabilir" gibi ciddi uyarılar var.
> 2. **Microsoft hizmet şartlarına aykırı** — lisans/aktivasyon gri alanında.
> 3. **Güncelleme kırılır:** Budanmış bileşenler sonraki feature update'leri bozabilir.
> 4. **Anti-cheat riski:** Faceit/Valorant gibi sistemler security mitigation'ları kapatılmış sistemleri reddedebilir (FSOS-X bile bunu uyarıyor).
> 5. **Doğru yol:** Resmî ISO indir (UUP dump/Fido/MCT) → SHA-256 doğrula → kendin buday (NTLite/Winhance/tiny11builder) veya stock kur + playbook/debloat uygula.
> 6. Bu konuda topluluğun en saygın eleştirel kaynağı: [FR33THYFR33THY/Debunking-Custom-ISOS-And-Windows-Optimizations](https://github.com/FR33THYFR33THY/Debunking-Custom-ISOS-And-Windows-Optimizations) (62 ★) — "custom ISO'da malware olma riskine neden giresin ki?" argümanını verilerle işliyor.

---

## 17. Gizli Mücevherler (düşük yıldız, yüksek potansiyel)

İstediğin gibi "yıldızı düşük, keşfedilmemiş ama güncel" taranan 579 repo arasından öne çıkanlar — çoğu Kasım-Aralık 2026'da aktif:

| Proje | ★ | Neden değerli? |
|---|---|---|
| [shadesofdeath/WinLove](https://github.com/shadesofdeath/WinLove) | 8 | Türkiye'den, açık kaynak Windows **imaj özelleştirici**; tam da aradığın türden genç proje |
| [Gorstaks/TrimKit](https://github.com/Gorstaks/TrimKit) | 0 | Açık kaynak **NTLite alternatifi** olarak konumlanıyor + hazır NTLite/WinReducer preset deposu (Gorstaks/Debloat) |
| [e-choness/dism-pro](https://github.com/e-choness/dism-pro) | 0 | **Dism++'ın açık kaynak halefi** olma iddiasındaki temiz oda projesi |
| [CodingWonders/DISMTools](https://github.com/CodingWonders/DISMTools) | 1.593 | Az biliniyor ama DISM GUI'lerinin en kapsamlısı ve bugün bile güncel |
| [CodingWonders/MicroWin](https://github.com/CodingWonders/MicroWin) | 374 | DISMTools ekibinin bağımsız MicroWin'i |
| [kelexine/tiny11-automated](https://github.com/kelexine/tiny11-automated) | 222 | tiny11'i **CI/CD ile tam otomatik** üreten hat; bugün push var |
| [TacII/WimWizard](https://github.com/TacII/WimWizard) | 70 | WimWitch'in yaşıyor mirası; kurumsal WIM servisliği için taze çözüm |
| [EdenNelson/WimWitch-tNG](https://github.com/EdenNelson/WimWitch-tNG) | ~0 | WimWitch'in "next-gen" fork'u — PowerShell modülü + GUI |
| [Lourdle/UUPAssistant](https://github.com/Lourdle/UUPAssistant) | 7 | UUP indir + ISO/WIM üret + kurulum/yükseltmeye yardımcı: üç iş tek araç |
| [itsNileshHere/Windows-ISO-Debloater](https://github.com/itsNileshHere/Windows-ISO-Debloater) | 328 | Az bilinen gerçek "ISO debloat" otomasyonu |
| [yuzorhan/Tiny10-Builder](https://github.com/yuzorhan/Tiny10-Builder) | 43 | Bakımlı, otomatik tiny10 builder |
| [Suraj-Singh1/TejOS](https://github.com/Suraj-Singh1/TejOS) | 37 | DISM tabanlı, bypass'lı debloat ISO üretici |
| [rmz3t-dev/DeOxide11](https://github.com/rmz3t-dev/DeOxide11) | 0 | Bugün güncellenen kurulum+tweak ISO aracı |
| [bilbospocketses/tiny11options](https://github.com/bilbospocketses/tiny11options) | 5 | tiny11'e seçmeli GUI getiren genç proje |
| [danielmaude28/win10-debloat-iso-builder](https://github.com/danielmaude28/win10-debloat-iso-builder) | 0 | **GitHub Actions'ta bulutta** debloat ISO build — sıfır donanım maliyeti (senin "4 GB RAM sandbox'ında VM kuramama" sorununa ilginç bir cevap: build'i GitHub'ın makinesi yapıyor!) |
| [marcinmajsc/uup-dump-build-and-get-windows-iso](https://github.com/marcinmajsc/uup-dump-build-and-get-windows-iso) | 27 | Aynı fikir: UUP → ISO'yu Actions'ta derle, artefakt olarak indir |
| [YTxFSGAMERz/WinAurex-OS-Builder](https://github.com/YTxFSGAMERz/WinAurex-OS-Builder) | 4 | "Win11 görüntü mühendislik çerçevesi" havalı bir hedef |
| [Jerophin123/win11-custom-iso](https://github.com/Jerophin123/win11-custom-iso) | 0 | Debloat+privacy+unattended üçlüsünü tek akışta birleştiren genç repo |
| [hawkinf/winpe-builder](https://github.com/hawkinf/winpe-builder) | 0 | Görsel masaüstü editörlü WinPE ISO üretici |
| [festverse/AtlasOS-Win10-LTSC-2021](https://github.com/festverse/AtlasOS-Win10-LTSC-2021) | 7 | LTSC severler için gayriresmî Atlas uyarlaması |
| [Esam-Haraz/UnattendBuilder](https://github.com/Esam-Haraz/UnattendBuilder) | 1 | İki dilli autounattend üreticisi |
| [caglaryalcin/after-format](https://github.com/caglaryalcin/after-format) | 27 | TR; bugün güncel |
| [arnislive/SynergyOS](https://github.com/arnislive/SynergyOS) | 0 | Açık kaynak Win11 playbook + yönetim aracı |
| [flick9000/winscript](https://github.com/flick9000/winscript) | 3.098 | Yıldızlı ama Türkiye'de az bilinen script builder |

---

## 18. Büyük Karşılaştırma Tablosu

*Sadece ISO üretim/düzenleme yeteneği olanlar + ekosistem devleri. ★ = 7 Aralık 2026 GitHub yıldızı.*

| # | Araç | Tür | Açık kaynak? | ★ | Son güncelleme | Windows hedefi | Durum |
|---|---|---|---|---|---|---|---|
| 1 | [NTLite](https://ntlite.com) | GUI offline editör + canlı edit | Hayır (ücretsiz+€40/90/250) | — | Kasım 2026 (v2026.11) | XP→Win11 | ÇOK AKTİF |
| 2 | [WinReducer](https://www.winreducer.net) | GUI offline editör | Hayır (freemium) | — | Mart 2026 | 7→Win11 (tüm edisyonlar) | AKTİF |
| 3 | [Winhance/WIMUtil](https://github.com/memstechtips/winhance) | GUI: debloat+ISO+unattend | Evet (PolyForm) | 15.497 | 5 Ara 2026 | 10 22H2, 11 23H2→25H2 | ÇOK AKTİF |
| 4 | [tiny11builder](https://github.com/ntdevlabs/tiny11builder) | GUI builder (WinUI) | Evet | 22.842 | 30 Eki 2026 | Win11 | ÇOK AKTİF |
| 5 | [MSMG Toolkit](https://github.com/mehedi-codes/msmg-toolkit) | CLI menü toolkit | Evet (ayna) | 206 (ayna) | v13.7 / Mayıs 2024 | 7→11 | DAĞITIM KARIŞIK |
| 6 | [Optimize-Offline](https://github.com/gdeliana/Optimize-Offline) | PowerShell modülü | Evet | 726/123 | 2023 | Win10 1803–20H2 | DURDU |
| 7 | [winutil MicroWin](https://github.com/ChrisTitusTech/winutil) | GUI (PS) + ISO üretici | Evet | 67.256 | 7 Ara 2026 | Win10/11 | ÇOK AKTİF |
| 8 | [CodingWonders/MicroWin](https://github.com/CodingWonders/MicroWin) | İmaj aracı | Evet | 374 | 21 Eki 2026 | Win10/11 | AKTİF |
| 9 | [Dism++](https://github.com/Chuyu-Team/Dism-Multi-language) | GUI DISM/WIM | Kısmen (kaynak var) | 20.904 | 9 Eki 2026 | Vista→Win11 | YAVAŞ AMA CANLI |
| 10 | [DISMTools](https://github.com/CodingWonders/DISMTools) | GUI DISM | Evet | 1.593 | 7 Ara 2026 | Win10/11 | ÇOK AKTİF |
| 11 | [wimlib](https://wimlib.net) | C kütüphanesi + CLI | Evet (LGPL) | — | 2026 | NT6.0+ WIM | AKTİF |
| 12 | [Atlas](https://github.com/Atlas-OS/Atlas) | Playbook + ISO | Evet (GPL-3.0) | 22.477 | 5 Ara 2026 | Win10/11 | ÇOK AKTİF |
| 13 | [ReviOS Playbook](https://github.com/meetrevision/playbook) | Playbook (+ISO enjeksiyon) | Evet (CC-BY-SA) | 2.154 | 23 Kas 2026 | 10 21H2→11 26H2 + LTSC | AKTİF |
| 14 | [FSOS-X](https://fsosx.com) | Playbook (.apbx) | Kaynak-açık (PolyForm NC) | — | 2 Ara 2026 | 10 21H2→11 26H2 | AKTİF |
| 15 | [UUP dump](https://uupdump.net) | Web (ISO üretici) | Evet | — | canlı | 10/11/Server + Insider | AKTİF |
| 16 | [BatUtil (ESD/UUP)](https://github.com/abbodi1406/BatUtil) | Batch script'ler | Evet | 1.529 | 2 Ara 2026 | ESD/UUP→ISO | AKTİF (12 yıldır) |
| 17 | [MediaCreationTool.bat](https://github.com/AveYo/MediaCreationTool.bat) | Batch | Evet | 10.337 | Ağu 2024 | 10 1507→11 | TAMAMLANDI |
| 18 | [Fido](https://github.com/pbatard/Fido) | PowerShell | Evet (GPLv3) | 2.900 | Kas 2026 | retail ISO linkleri | AKTİF |
| 19 | [UnattendGenerator](https://unattended.schneegans.de) | Web + .NET lib | Evet | 2.426 | Kas 2026 | 10/11 | AKTİF |
| 20 | [UnattendedWinstall](https://github.com/memstechtips/UnattendedWinstall) | Hazır answer file | Evet | 6.043 | Eki 2026 | 10/11 | AKTİF |
| 21 | [Win11Debloat](https://github.com/Raphire/Win11Debloat) | Script (canlı) | Evet | 64.822 | 5 Ara 2026 | 10/11 | ÇOK AKTİF |
| 22 | [Sophia Script](https://github.com/farag2/Sophia-Script-for-Windows) | PowerShell modülü | Evet (MIT) | 10.013 | 2 Ara 2026 | 10/11/LTSC | ÇOK AKTİF |
| 23 | [PEBakery](https://github.com/PEBakery/PEBakery) | WinPE script motoru | Evet | 374 | 11 Kas 2026 | WinPE | AKTİF |
| 24 | [PhoenixPE](https://github.com/PhoenixPE/PhoenixPE) | WinPE dağıtım projesi | Evet | 671 | 4 Ara 2026 | Win10/11 PE | ÇOK AKTİF |
| 25 | [Rufus](https://github.com/pbatard/rufus) | USB + Win11 bypass | Evet (GPLv3) | 38.622 | 6 Ara 2026 | 8→11 | ÇOK AKTİF |
| 26 | [Windows-ISO-Debloater](https://github.com/itsNileshHere/Windows-ISO-Debloater) | PS script (ISO) | Evet | 328 | May 2026 | 10/11 | AKTİF |
| 27 | [TejOS](https://github.com/Suraj-Singh1/TejOS) | PS+DISM ISO üretici | Evet | 37 | Eyl 2026 | Win11 | AKTİF |
| 28 | [nano11](https://github.com/ntdevlabs/nano11) | Script | Evet | 1.847 | Eyl 2025 | Win11 | YAVAŞ |
| 29 | [WimWizard](https://github.com/TacII/WimWizard) | PS WIM servisliği | Evet | 70 | Kas 2026 | Win11 (SCCM) | AKTİF |
| 30 | [OSDBuilder](https://github.com/OSDeploy/OSDBuilder) | PS modülü (kurumsal) | Evet | 221 | Nis 2025 | 10/11 | YAVAŞ |
| 31 | [UUPMediaCreator](https://github.com/OSTooling/UUPMediaCreator) | CLI (çapraz platform) | Evet | 845 | Nis 2026 | 10/11/ARM64 | AKTİF |
| 32 | [WinDiskWriter](https://github.com/TechUnRestricted/WinDiskWriter) | USB (macOS) | Evet | 5.015 | Eyl 2026 | Win11 (patch) | AKTİF |
| 33 | [RhemeSetup](https://github.com/rheme18/RhemeSetup) | GUI (canlı, TR) | Evet | 18 | Eki 2026 | 10/11 | AKTİF |
| 34 | [RyTuneX](https://github.com/rayenghanmi/RyTuneX) | GUI (canlı) | Evet | 5.675 | Eki 2026 | 10/11 | AKTİF |
| 35 | [optimizerDuck](https://github.com/itsfatduck/optimizerDuck) | GUI (canlı) | Evet | 14.024 | 6 Ara 2026 | 10/11 | YÜKSELIŞTE |

---

## 19. Senaryo Bazlı Öneriler

**"NTLite gibi ama ücretsiz"** → **Winhance** (WIMUtil + Unattend modu) birinci aday; DISMTools/Dism++ WIM katmanında; TrimKit izlenen genç açık kaynak alternatif.

**"Hızlıca budanmış Win11 ISO'su"** → **tiny11builder** (GUI) veya nano11 (script). CI/CD ile kendi otomasyonunu kurmak istersen kelexine/tiny11-automated veya danielmaude28/win10-debloat-iso-builder.

**"Win7 ISO'su düzenleyeceğim"** → NTLite legacy installer (Win7+ çalışır), WinReducer EX-70; müze araçlarından RT Seven Lite/7Customizer hâlâ bulunduruluyor.

**"En güncel Insider ISO lazım"** → **UUP dump** (veya ARM64 için UUPMediaCreator / mattieb araçları). Retail ISO için **Fido**.

**"ESD elimde, ISO lazım"** → **abbodi1406 esd-decrypter-wimlib** (BatUtil içinde).

**"Katılımsız kurulum dosyası"** → **Schneegans UnattendGenerator** (web) veya UnattendedWinstall (hazır); kurumsal için WSIM/ADK.

**"ISO'ya dokunmayayım, kurulumdan sonra temizleyeyim"** → Win11Debloat + winutil + Sophia Script üçlüsü; TR sahnesinde RhemeSetup.

**"Oyun kurdurası Windows"** → Atlas / ReviOS / FSOS-X playbook'ları (AME Wizard ile) — ama anticheat uyarılarını oku (bölüm 16).

**"Kurumsal imaj hattı"** → ADK (DISM+WSIM+oscdimg) + OSDBuilder/OSDCloud + WimWizard; MDT tarihe karıştı.

**"WinPE kurtarma ISO'su"** → PEBakery/PhoenixPE; hazır dağıtım için Sergei Strelec (kapalı kaynak).

**"4 GB RAM'lik makinede ISO build edemem"** → GitHub Actions tabanlı builder'lar (marcinmajsc, danielmaude28, kelexine): build'i GitHub'ın sunucusunda çalıştırıp ISO'yu artifact olarak indir — donanım engelini tamamen aşar.

---

## 20. Kaynaklar

**Resmî siteler:** [ntlite.com](https://ntlite.com) · [winreducer.net](https://www.winreducer.net) · [uupdump.net](https://uupdump.net) · [atlasos.net](https://atlasos.net) · [revi.cc](https://revi.cc) · [fsosx.com](https://fsosx.com) · [amelabs.net](https://amelabs.net) · [unattended.schneegans.de](https://unattended.schneegans.de) · [winhance.net](https://winhance.net) · [tiny11.net](https://tiny11.net) · [wimlib.net](https://wimlib.net) · [chuyu.me](https://www.chuyu.me) · [heidoc.net](https://www.heidoc.net) · [anyburn.com](https://www.anyburn.com) · [nliteos.com](https://nliteos.com) · [sergeistrelec.ru](https://sergeistrelec.ru) · [worproject.com/esd](https://worproject.com/esd)

**Forum/topluluk:** [MyDigitalLife — Windows 10 Imaging & Customization](https://forums.mydigitallife.net/threads/windows-10-imaging-customization-and-deployment.59187/) · [MyDigitalLife — Windows 11 Imaging](https://forums.mydigitallife.net/threads/windows-11-imaging-customization-and-deployment.83749/) · [winreducer forum — Project Status (Mart 2026)](https://forum.winreducer.net/t3684-project-status-information-05-march-2026-all) · [TechnoPat — katılımsız kurulum](https://www.technopat.net/sosyal/konu/windows-10-katilimsiz-kurulum-nasil-yapilir.4208555) · [TechnoPat — RhemeSetup](https://www.technopat.net/sosyal/konu/rhemesetup-windows-kurulum-sonrasi-hizli-optimizasyon-yapilandirma-araci.4147011) · [alternativeto.net — NTLite alternatifleri](https://alternativeto.net/software/ntlite)

**GitHub konu etiketleri (keşif için):** `windows-debloat` · `unattended` · `winpe` · `ame-wizard` · `windows-iso-downloader` · `microwin`

**Eleştirel okuma:** [FR33THY — Debunking Custom ISOS](https://github.com/FR33THYFR33THY/Debunking-Custom-ISOS-And-Windows-Optimizations) · [Chris Titus — Dism+](https://christitus.com/dism-plus) · [windowsforum — Rufus bypass vs Tiny11](https://windowsforum.com/news/clean-windows-11-install-rufus-bypass-vs-tiny11-slim-image.401220) · [windowsforum — Ghost Spectre rehberi/riskleri](https://windowsforum.com/news/ghost-spectre-windows-11-24h2-pro-a-guide-to-installation-and-performance.359567)

---

*Bu doküman 7 Aralık 2026'da, GitHub API (42 arama sorgusu, 579 repo, 8 kuruluş taraması) + web doğrulamasıyla derlendi. Yıldız sayıları ve "son güncelleme" tarihleri o günkü değerlerdir; GitHub sahnesi hızlı değişir, karar vermeden önce repoların güncel durumunu kontrol et.*
