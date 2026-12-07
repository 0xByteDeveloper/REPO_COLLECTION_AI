# Editli Windows'lar Analizi — Ne Yapmışlar, 100 MB Mümkün mü, Eksikleri Ne?

> Sorular: "Editli Windows bul incele, mesela Windows 7'yi 100 MB'ye kadar düşüreni görmüştüm —
> mümkün mü?" · "Ne yaparak performansı yükseltmişler?" · "Cortana, arka plan, Wireshark'ta
> gördüklerim... hepsini kapatsak?"

---

## 1. "Windows 7'yi 100 MB'a indirdiler" — GERÇEK Mİ?

İddianın üç farklı versiyonu var ve hepsi gerçek ama çok farklı şeyler:

| İddia | Gerçek | Kaynak |
|---|---|---|
| **Tiny7** (eXPerience, 2009) | ISO **699 MB**, kurulmuş hali **2,46 GB**, RAM'de ~88-145 MB | archive.org/details/windows-tiny-7_202204 |
| **"Windows 7'i 69 MB'da boot etme"** (XenoPanther) | **Doğru ama kullanılamaz**: kernel+minimal kabuk proof-of-concept. comdlg32, shell32, MSVCRT, WinSxS sökülmüş → "neredeyse hiçbir uygulama çalışmıyor". VMware disk imaji olarak dağıtılır (7z ile 40,4 MB) | windowsforum.com (Tiny7: Booting Windows 7 in 69 MB) |
| **Tiny7 RAM kullanımı 88,4 MB** | Doğru — boş masaüstünde ölçülmüş | reddit/r/windows |

**Hüküm:** KULLANILABİLİR bir Windows 7'nin tabanı ~699 MB ISO / ~2,4 GB disk (Tiny7).
"100 MB'lık Windows 7" ya RAM kullanımı ölçümü ya da hiçbir uygulamanın çalışmadığı
kernel PoC'sidir. 2026'daki karşılıkları:

| Dağıtım | Boyut | Not |
|---|---|---|
| tiny11 (NTDEV, 25H2) | ~8 GB disk (stok 20 GB) | Mağaza + hesap gerektirmez; serviceable |
| tiny11 core | ISO'su stoktan **2 kat küçük** | Serviceability FEDAKÂRLIĞI — VM/test için |
| Windows 11 26H2 128 MB RAM demo | NTDEV | Explorer+Başlat çalışır halde kanıt |
| Atlas / Revi | boyut değil performans odaklı | Aşağıda |

**Peki hangi tekniklerle küçültüyorlar?** AppX sökümü, WinSxS bileşen temizliği (Revi telemetri
DLL'lerini WinSxS'ten söker), dil paketi/işaretleme temizliği, LZX/esd sıkıştırma, sayfa-
dosyası ve hazır katılım özelliklerinin atılması. Aşağı satır: **%90'ı appx+bileşen+sıkıştırma;
kernel seviyesinde bir "100 MB sihri" yok.**

---

## 2. Önemli editli Windows'lar — ne yapıyorlar?

| Dağıtım | Açık kaynak? | Ne kapatıyor | Ne KAPATMIYOR |
|---|---|---|---|
| **AtlasOS** (14k★, GPL-3.0, NTLite playbook) | Evet | Telemetri politikaları, reklam, çoğu arka plan servisi, opsiyonel Defender/VBS, Xbox; zamanlayıcı 0.5ms; güç tasarrufu kapalı (masaüstü) | **hosts/DNS katmanı, tarayıcı izi, VS/Office telemetrisi, NVIDIA, update (varsayılan AÇIK) + güncellemeyle geri gelen telemetri** |
| **ReviOS** (meetrevision playbook) | Evet | Telemetri bileşenlerini WinSxS'ten fiziksel söker, servis kırpma, Cortana yok, Xbox minimal | Aynı eksikler + kapalı kaynak NTLite boru hattına güvenmek zorunda |
| **tiny11** (NTDEV) | Evet (builder) | Appx sökümü, Edge/Cortana/OneDrive yok, gereksinim bypass | Serviceability sorunları; ağ katmanı yok; telemetri servisleri kismen duruyor |
| **AME (Ameliorated)** | Evet | Windows'u "10 benzeri" kabuğa çevirir, ağ telemetrisi kesilir | Kullanılabilirlik fedakârlığı ağır |
| **Ghost Spectre** | **HAYIR** | Söylenen: extreme kırpma + performans | **Doğrulanamaz — kullanma.** Kapalı kaynak ISO = güven zinciri yok |
| **FSOS / WinLove / diğerleri** | Kısmen | Benzer debloat setleri | Aynı |

**Ortak tablo (doğrulanabilir çıkarım):** Hiçbiri (a) 3. parti telemetrisini, (b) DNS/hosts
katmanını, (c) tarayıcı parmak izini, (d) update kanalından geri gelen telemetriyi kapatmaz.
**IWX'in varlık sebebi tam bu boşluk + hepsini denetleyip kanıtlamak.**

**Güven notu:** Her zaman resmî ISO'yu indir (hash doğrula), değişikliği KENDİ makinen ve
AÇIK KAYNAK playbook'larla yap. Kapalı kaynak "hızlı Windows ISO" indirmek = tanımadığın
birine disk imajı vermek. (Reddit r/PrivacyGuides tartışması ve Atlas'ın kendi dokümantasyonu
aynı tavsiyede.)

---

## 3. Performansı neyle artırmışlar? (kanıtlanmış teknikler)

Atlas'ın resmî sayfasından ölçümler: arka plan CPU %2-10 → **%0**, boot RAM 2,9 GB → **~1,4 GB**,
Valorant FPS 217 → **366** (Ryzen 5800X3D + RTX 2070S). Bunların maliyet/yarar dökümü
[docs/BLOCKLIST.md > Performans](BLOCKLIST.md#10-performans) tablosunda.

Sıralama (etki/güven): 1) arka plan uygulamaları + hizmet diyeti, 2) GameDVR kapalı,
3) SysMain/WSearch kapalı, 4) güç planı + USB askı, 5) Edge boost/arka plan, 6) VBS/HVCI
(güvenlik kaybıyla), 7) Spectre/Meltdown kapatma (önerilmez).

### 3a. RAM'i tam olarak NEREDEN kesiyorlar? (x3 — v0.2 eki)

Atlas işbirlikçisinin açıklaması: "bileşen + servis soyuyoruz, registry değiştiriyoruz —
kullanımı ciddi miktarda düşürüyor." Dökümü (tam tablo `docs/PERF_VE_RAM.md` bölüm 1,
uygulanabilir hali `data/perf.json` — 21 tweak):

| RAM kalemi | Vanilla boşta | Editli | Nasıl kesiliyor |
|---|---|---|---|
| Telemetri servisleri (DiagTrack/WerSvc/CEIP taşıyıcıları) | 150-300 MB | ~0 | Start=4 + görev silme |
| Widgets + Copilot + Recall | 300-700 MB | ~0 | policy kapatma |
| SysMain ön-yükleme | 100-300 MB | ~0 | servis + EnableSuperfetch=0 |
| WSearch indeksleyici | 100-500 MB | ~0 | servis |
| appx bloatware arka planları | 300-1000 MB | ~0 | Remove-AppxPackage -AllUsers |
| Edge arka plan (kullanılmasa bile) | 100-300 MB | ~0 | StartupBoost/BackgroundMode policy |
| OneDrive eşitleyici | 100-400 MB | ~0 | kaldırma |
| DWM animasyon/transparanlık | 50-150 MB | ~30 | VisualFX/Transparency |
| VBS/HVCI sanallaştırma katmanı | 200-400 MB + CPU | 0 | extreme tier (güvenlik kaybı!) |
| svchost süreç fazlası (≤4 GB RAM) | 100-300 MB | azaltılmış | SvcHostSplitThresholdInKB |

Toplam fark: **~4-6 GB → ~1,4-2,5 GB** (Atlas boot ölçümüyle uyumlu).

### 3b. Windows ThinPC — Microsoft'un kendisi yapmıştı (x3 eki)

Windows 7'yi resmî olarak küçültmenin yolu: **Windows ThinPC** (Windows Embedded
Standard 7 SP1 türevi, 2011) — yazım filtreleri (EWF/FBWF), iletişim kutusu bastırma,
klavye filtresi içeren Microsoft'un kendi "budanmış W7"si. Ders: küçük Windows için
"magic tool" değil, katmanlı budama + gömülü özellik seti gerekir — IWX'in perf.json +
DISM offline hattı tam bu katmanları verir.

---

## 4. Editli ISO'yu nasıl DENETLERİZ (IWX akışı)

```
ISO → iwx iso scan (7z/xorriso) → wimlib/DISM uygula → iwx audit
        │
        ├─ parmak izleri: Atlas/Revi/AME/Ghost/WinLove + araç izleri (NTLite/MSMG)
        ├─ 102 politika karşılaştırma: ne kapatılmış, ne açıkmış
        ├─ servis/görev/appx envanteri (48 servis + 45 görev)
        ├─ kernel/ETW: autologger + filtre sürücü durumu (x3.3)
        ├─ svchost ağ atfı: hangi servis hangi uca bağlanıyor (x3.3)
        └─ çıktı: skor + AÇIK listesi + her satır için çözüm komutu
```

Örnek çıktı (v0.2 motoru, `iwx demo`): vanilla Win11 **1/100**, Atlas-benzeri
editli imaj **93/100** — kalan açıklar tam olarak satıcı telemetrisi + ağ katmanı +
choice tier + update kanalı. Web panelinde canlı izlenebilir: `iwx gui`.

---

## 5. Sonuç cümleleri

1. **100 MB Windows 7 = şehir efsanesinin PoC'yle karışması**; kullanılabilir taban ~700 MB ISO.
   2026'da hedef "küçük" değil "sessiz + hızlı": tiny11 (~8 GB) / Atlas (performans).
2. Editliler performansı servis diyeti + VBS + GameDVR + arka plan kapamayla alır —
   bunların hepsi IWX `aggressive`/`maximum` profillerinde var, extreme'ler uyarı etiketli.
3. Editlilerin dokunmadığı 4 katman (3. parti, DNS, tarayıcı, update-geri-gelen-telemetri)
   IWX'in kapatma listesinde VE doğrulama akışında.
4. Kapalı kaynak ISO (Ghost Spectre) → kullanma; açık playbook'ları IWX ile denetle.
