# THANOS v1.0 → THANOS+ v2.0 — Dürüst Denetim Raporu

> Kullanıcı talebi: *"THANOS YETMEZ THANOS+ OLMALI... tüm 95 reponun her birinin özelliğini
> aktar... dürüst şekilde bak, eksik hiçbir şey olmayacak."*
>
> Bu belge v1.0'ın eksiklerini ve hatalarını olduğu gibi listeler ve her birinin
> v2.0'daki çözümünü belgeler. Denetim yöntemi: 40 deponun tamamı yeniden indirildi,
> 4 paralel derin-okuma ajanı + motor motor kaynak kod incelemesi + sentetik regresyon testleri.

---

## 1. KRİTİK HATALAR (v1.0'da kanıtlanmış buglar — hepsi v2.0'da düzeltildi)

| # | Hata | Etki | v2.0 çözümü | Test |
|---|---|---|---|---|
| 1 | **`.vmp0/.vmp1/.vmp2` bölümleri HİÇ tespit edilemiyordu** — Spinel digit-kuralı yanlış uygulanmıştı: digit kontrolü `name[p+len]` (bölüm adının BİR ÖTESİ) yapılıyordu; ".vmp0" adının kendi uzunluğunda `after >= size` → `continue`. Yalnızca ".vmp01" gibi uydurma adlar eşleşiyordu | VMProtect tespiti bölüm adlarından yürümiyordu | Spinel'in gerçek kuralı: `".vmp"` öneki + `name[4]` rakam → `.vmp0`–`.vmp9` | `pe_vmp.exe → PACKED VMProtect %99` ✓ |
| 2 | **Bölüm adı eşleştirmesi BÜYÜK/küçük harf duyarlıydı** — hesh-coder listesinin ~34 adı, pe-anomaly'nin tamamı küçük harf; deneysel doğrulama: **54 gerçek ad kaçırıyordu** (`upx0`, `.mpress1`, `themida`, `fsg!`, `winlicen`, `pepack!!`...) | Gerçek packer'lar kaçırıldı | Tüm karşılaştırma küçük harfe indirgeniyor | `pe_themida_case.exe → Themida`, `pe_mpress_case.exe → MPRESS` ✓ |
| 3 | **Yarım-bayt jokerli imzalar sessizce bozuluyordu** — C++ `hexToken()` yalnız `??` anlıyor; `?8`, `0?`, `?F` gibi tokenleri ATLIYORDU → sonraki baytlar sola kayıyordu = imza kalbi kaymış halde yanlış eşleşme/kaçırma. Etkilenen: **55 imza** (Aspack v2.12, Armadillo 4.40, Borland Delphi 6-7, MEW 10, Petite 2.2, UPX...) | Aspack v2.12 vb. tespit edilemiyordu | PackiD'nin (değer,maske) modeli: token = değer+maske, eşleşme `(b\|maske) == (değer\|maske)`. Merge aracı da artık bozuk tokenli kaydı tümüyle atıyor (bayt kaydırma YOK) | `pe_aspack_nibble.exe → ASPack %99` ✓ |
| 4 | **Deep tarama no-op'tu** — `matchEP(bin, deepScan ? 1 : 0)` → `extraBytes=1` → `lim=min(rawsize,1)` → döngü tek kez bile dönmüyordu. `--deep` bayrağı hiçbir şey yapmıyordu | Deep/Hardcore modları çalışmıyordu | Gerçek 3-mod sistemi: NORMAL (EP) / DEEP (EP+bölüm, neoz Mode::Deep) / HARDCORE (EP+bölüm+tüm dosya) | `--mode deep/hardcore` testleri ✓ |
| 5 | **matchFull tüm imzaları 'EP imzası' etiketiyle raporluyordu** — tam-dosya taramasındaki eşleşmeler EP ağırlığı alıyordu (FP riski) + EP-only imzalar rastgele ofsette aranabiliyordu | FP riski + yanlış ağırlık | Üç ayrı trie (ep_only / tam-dosya / bölüm-başı) + 3 farklı etiket, füzyonda 3 farklı ağırlık (EP 0.55+, bölüm 0.40, tam-dosya 0.25) | — |
| 6 | **TLS callback sayımı yanlış alanlardan** — x86'da `AddressOfIndex`'i başlangıç, x64'te `EndAddressOfRawData`'yı bitiş sanıyordu; callback DİZİSİ hiç okunmuyordu | TLS callback sayısı anlamsızdı | Gerçek `AddressOfCallbacks` alanından dizi okunur (x86 @+12, x64 @+24), NULL'a kadar sayılır | — |
| 7 | **Mach-O bölüm entropisi dosya BAŞINDAN hesaplanıyordu** — `rawoff` hiç atanmıyordu (0) → entropi [0, vsize) aralığından | Mach-O analiz yanlıştı | `rawoff` = bölüm başlığındaki offset alanı (x64 @+48, x86 @+40) | — |
| 8 | **Entropi bütçesi kümülatif değildi** — her bölüm TAM bütçeyle karşılaştırılıyordu, hiç düşülmüyordu → Spinel'in kuadratik-patlama koruması yoktu | Hostil dosyalarde yavaşlık | Bütçe her bölüm ölçümünde düşülür (Spinel `budget -= size`) | — |
| 9 | **Bölge 'end' değeri ilk pencerede takılı kalıyordu** — `findHighEntropyRegions` çok-pencereli bölgeleri tek pencere uzunluğuna kırpıyordu | Bölge raporu yanlıştı | Her birleşen pencereyle `cur_end` güncellenir (Spinel `cur_end` semantiği) | — |
| 10 | **`matchSectionStarts` ölü koddu** — bölüm-başı imzaları yükleniyor ama HİÇ taranmıyordu | section_start_only imzalar boşa | Artık her modda taranıyor | — |
| 11 | **Import parse IAT kullanıyordu** — `OriginalFirstThunk` (INT, desc+0) yerine `FirstThunk` (IAT, desc+16); bağlı ikililerde yanlış sonuç | Import listesi yanlış olabilirdi | INT öncelikli, yoksa IAT fallback | — |
| 12 | **EP ofseti hizalama düzeltmesizdi** — PackiD'nin `roundDown(PointerToRawData, FileAlignment)` / `roundUp(SizeOfRawData)` / 0x200 fallback'i yoktu | Hizalı yerleşimde EP imzası yanlış konumda aranabilirdi | PackiD hizalama modeli uygulandı | — |
| 13 | **`findAny` tamamen-joker deseni her ofsette eşleşiyordu** — guard yoktu | Kural gürültüsü | Tam-joker desenler ≥8 bayt ister | — |
| 14 | **ELF UPX! taraması `data.size() >= 4096` şartlıydı** — Spinel `min(len,4096)` kullanır; küçük dosyalar atlanıyordu | Küçük UPX ELF'ler kaçardı | `min(len, 4096)` üst sınırı | — |
| 15 | **Bozuk tokenli imza satırları sessizce kısaltılıyordu** (merge aracı) — `good=False` dalında yalnız kötü token atılıp kalan devam ediyordu | Imza kayması | Satır tümüyle reddedilir (neoz lossy-parse semantiği) | — |

## 2. HİÇ ALINMAMIŞ KAYNAKLAR (v1.0 analiz raporunda hiç değinilmemiş)

| Depo | İçerik | v1.0 | v2.0 |
|---|---|---|---|
| **mesaleh/PackiD** | C++ PEiD aracı + kendi 4.319 imzalık userdb'si (özgün soy — EncryptPE, Private exe Protector, NsPacK Private...) + CHUNK maske modeli + MODE_NORMAL/DEEP/HARDCORE semantiği + EP hizalama | hiç alınmadı | DB birleştirildi (+1 özgün — soy BobSoft'un alt kümesi çıktı, bu doğrulama değeri taşır) + maske modeli + mod sistemi + hizalama alındı |
| **tavris/Python-PEiD** | pefile sarmalayıcı + 2 DB (UserDB.TXT 1.832 Neil/BobSoft + userdb.txt 3.592 SANS) | hiç alınmadı | DB'ler birleştirildi (mevcut soyun alt kümesi — doğrulandı) |
| **fatrolls/UpxPackerDetector** | ARTeam'in 35 UPX stub EP imzası (UPX 0.50→3.0X + UPX-Scrambler/Shit/Freak/Lock/crypter/$HiT türevleri) | hiç alınmadı | 35 imza master DB'ye çevrildi |
| **DIE .sg veritabanı** | horsicq + 0netdbg + JNACHO2001 + sunzu94 fork'larındaki **1.457 özgün `PE.compareEP` deseni** (v1.0 yalnızca 6 deseni elle taşımıştı!) | %99'u alınmadı | 1.190 yeni EP imzası çıkarıldı + ELF.compareEP 95 deseni (biçim kapılı) |
| **0netdbg/DIE yara_rules** | DiE_BasicHeuristics + EnhancedHeuristics + InterestingThings (DosX) — 60+ anomali kuralı | hiç alınmadı | ~25 yeni sezgisel kural taşındı (aşağıda liste) |
| **bennyhat/peid-finder** | EP-dizgi parmak izi tekniği | — | fikir düzeyinde not edildi (rapor alanı olarak kapsanıyor) |

## 3. EKSİK ALGORİTMALAR (v1.0'da yoktu — v2.0'da eklendi)

### H motoru
- **DosX/DIE EnhancedHeuristics (25+ yeni kural):** ZeroSizedOptionalHeader, SuspiciousImageBase
  (0x400000/0x10000000/0x10000/0x1000000/0x140000000 + 64K hizalama), EP ≥ SizeOfImage,
  SectionAlignment < FileAlignment, TinyFileAlignment (<0x200), ChecksumMismatch (hesaplanan
  sağlama ile), ZeroSizeOfImage, >40 bölüm, geçersiz Subsystem (0 veya >14),
  FORCE_INTEGRITY (sürücü değil), AuthenticodeCorrupt (<8B), SecurityDir dosya dışında,
  TinyPE (<1KB), DOSStubMissing/Custom (standart stub mesajı yok), yinelenen bölüm adları,
  boş bölüm adı, RAW_OOB, veri bölümü çalıştırılabilir (.data/.rdata/.bss exec),
  vsize>10×raw (.bss muaf — pe-anomaly/DosX), NOP-sled EP (90 90 90 90), INT3 EP (CC),
  **PUSHAD/PUSHFD EP** (60/9C/61/9D — DIE Packed__EntryPoint), DebugDirectoryStripped,
  CLR-in-native (.NET + >5 import DLL), tek import DLL, >%50 overlay
- **binscope API kombinasyonları (5 set, birebir):** injector (VirtualAlloc+WriteProcessMemory+
  CreateRemoteThread → CRITICAL), shellcode_loader (VirtualAlloc+VirtualProtect+CreateThread →
  HIGH), process_hollowing (NtUnmapViewOfSection+WriteProcessMemory+SetThreadContext+
  ResumeThread → CRITICAL), credential_dumping (OpenProcess+MiniDumpWriteDump → HIGH),
  dynamic_resolution (LoadLibraryA+GetProcAddress → MEDIUM)
- **binscope tam-dosya ASCII işaretleri (10):** UPX!, UPX0, UPX1, MPRESS1, MPRESS2, Themida,
  Petite, ASPack, kkrunchy, PEC2
- **neoz VMProtect 3.x sezgiseli:** ≥2 'tuhaf' kısa noktalı bölüm (standart listede yok, ad ≤5
  karakter) + biri ≥100KiB → "VMProtect 3.x (heuristic)" (neoz STANDARD_SECTIONS 27 girişle)
- **Eksik bölüm adları:** `.spack` (Simple Pack), RCryptor/.RPCrypt, `.boot`, `.tsu`, `.stub`,
  `.sforce` öneki, `yC` (Yoda Crypter), `.WWP32`, `.tsuarez`, `.confuser`, `.netshrink`, `lzma`,
  `.xvlk` (XVolkolak), `.bxpck` (BoxedApp), `.securom`, `.obfh`, `SoftComp`, `.XPack0`
  (DIE InterestingThings + neoz 48 kural tablosunun tamamı)
- **pe-anomaly yükselmiş bant:** exec olmayan bölüm 6.8–7.5 aralığı (v1'de bu aralık boştu)
- **packlab parse-fail bulgusu** + ELF SHT_NOBITS atlama (v1 .bss baytlarını okuyordu)
- **pe-anomaly RWX şiddet yükseltmesi** + TLS MEDIUM (v1 LOW'tu)
- **ELF ExecStack** (PT_GNU_STACK X — binscope)

### A motoru
- **Carve motoru (entropy-map):** 18 gömülü-nesne magic'i (MZ/ELF/ZIP/7z/RAR4/RAR5/gzip/bzip2/
  xz/PNG/JPEG/GIF/PDF/OLE/SQLite/dex/tar) + doğrulayıcılar (PE: e_lfanew'de PE\0\0; ELF:
  class/data; gzip flag; tar @257; dex sürüm rakamları; SQLite sayfa boyutu) → gömülü PE/arşiv
  tespiti (dropper yükleri)
- **Düşük-entropi boşlukları** (entropy-map gaps: ≤0.5, ≥4 pencere — sıkıştırma padding'i)
- **7.8 'aşırı — şifreleme' bandı** (DIE-php: sıkıştırma ≠ şifreleme ayrımı)
- **5-parça segment profili** (PacketDetector — ln→log2 düzeltmesiyle) + kısmi-paketleme deseni
- **Blok entropi min/max** (DIE-php: ilk 64×256B blok)
- **.rsrc >7.4 yüksek entropi** (DosX ResourceHighEntropy — v1 .rsrc'u tamamen muaf tutuyordu!)

### N motoru
- **Linker sürüm fallback tablosu (PE-Informer GetLinkerStringWithoutRich):** 2.25→Borland,
  2.25+→MinGW/GCC, 3→Go, 6.0→VS6, ≥8→VS sürümü (v1'de `linkerFromFallback` STUB idi —
  Major/MinorLinkerVersion hiç okunmuyordu!)
- **ELF DT_NEEDED** kütüphaneleri (v1'de `neededLibs` hiç doldurulmuyordu)
- **ELF PIE/stripped bayrakları** (binscope)
- **Koruma bayrakları raporu:** ASLR/NX/CFG/NO_SEH (binscope)
- **Zaman damgası <1990** (DosX AncientTimestamp)
- **Rich+debug-stripped** kombinasyonu (DosX)

### T motoru
- **Yarım-bayt joker** (PackiD (değer,maske) modeli — yukarıda)
- **Üç ayrı trie** (flaxa 3-ağaç modeli)
- **Biçim kapısı:** ELF imzaları yalnız ELF'de (95 DIE ELF EP deseni)
- **3-mod tarama** (PackiD/neoz semantiği)
- **FFRI 73 anahtarlı normalizasyon sözlüğü** (rce_label_convert.json — v1'de ~60 girintilik kısmi
  set vardı; şimdi BeRoEXEPacker→BeRo, UPXMutanter→UPX, AntiCrack→ACProtect, JDProtect→JDPack,
  PE Pack→PE-PACK, Hmimys Packer→Hmimys PE-Pack dahil tamamı)

### S motoru (44 → 76 kural)
- MPRESS native magic + .NET magic; VPacker EP; UPX $Info/$Id dizgileri; UPX PE DOS-alanı magic'i
- Protector ASCII katmanı (radoi-teodor 19 protector DB'sinden): ASProtect, EXECryptor, Code
  Virtualizer, Armadillo/Silicon Realms, SafeDisc (BoG_ *90.0 + stxt774), SecuROM, Denuvo, WinLicense
- Packer ASCII: BeRo, exe32pack, JDPack, Packman, MoleBox, Thinstall, Enigma Virtual Box, BoxedApp
- ELF: Shiva, Burneye magic (ELF+BURN başlık)
- **.NET obfuscator n-of-m oylaması** (DIE Basic 26 öznitelik, ≥2/26 — Xenocode/CryptoObfuscator/
  Agile/Babel/Dotfuscator/Goliath/Skater/Yano/ZYXDNGuarder...)
- AntiILDASM (SuppressIldasmAttribute)
- PyArmor + zlib/marshal katmanlı Python obfuscator (CusDec)
- **SalatStealer ≥5/7 marker oylaması** (CusDec salatstealer.sg semantiği)
- py2exe, Electron (bilgi amaçlı)

### O motoru (füzyon)
- **3 çapa ağırlığı** (EP/bölüm/tam-dosya)
- **Kurulum paketi ayrımı** (FFRI mislabeled_samples dersi: NSIS/Inno/InstallShield "not-packed"
  zehrini durdurur — installer ailesi skor keser + farklı özet metni)
- **Yoda Crypter/Protector karışıklığı çözümü** (FFRI: DIE 130/130 karıştırır — iki oy da varsa
  "Yoda (Crypter/Protector)")
- **imphash** (Mandiant algoritması, neoz referansı — MD5 dahil)

## 4. KAPSAM DIŞI BIRAKILANLAR (dürüst liste)

Şunlar v2.0'da da YOK — nedenleriyle:

1. **DIE-engine'in .sg yorumlayıcısının kendisi** (DIE script dili Turing-tam): biz desenlerini
   çıkarıp alıyoruz, script motorunu göçürmüyoruz. ~1.457 compareEP deseni alındı; scriptlerin
   davranışsal koşulları (PE.getNumberOfImportThunks vb.) alınamadı — bunun yerine PyPackerDetect/
   pe-anomaly heuristikleri aynı sinyalleri yakalar.
2. **PackGenome derlenmiş .yarc kuralları** — derlemek için Docker+angr gerekir; kurallar
   makaledeki 25 aile kapsamına göre elle yazıldı (v1.0'dan beri).
3. **FrappierLab RNN iz-sınıflandırıcı** — dinamik iz (930MB) gerektirir; statik eşdeğeri yok.
   Sınıf taksonomisi (24 aile) FAMILY_DICT'te kapsanıyor.
4. **elManto PANDA write-then-execute** — QEMU replay gerektirir (dinamik). Statik yaklaşımla
   en yakın benzeri: RWX bölüm + API kombinasyonları (eklendi).
5. **ChanChanMan HPC olay sayaçları** — donanım sayacı gerektirir (dinamik).
6. **Minhduc ML modellerinin ağırlıkları** — model .pkl'leri repo'da var ama çalıştırma
   scikit-learn gerektirir (C++ sıfır bağımlılık hedefiyle çelişir). Özellik listesi (14 PE
   başlık özelliği) motorlarda kapsanıyor: Imports/suspicious_imports/num_sections/
   SizeOfInitializedData ilk-4 özellik H motorunda mevcut; entropy A motorunda.
7. **K-atc rules.zip'in malware odaklı klasörleri** (CVE/ExploitKit/Maldoc/Mobile) — packer
   dedektörü kapsamı dışı; yalnız Packers/peid.yar alındı.
8. **0netdbg packer.yar (1.664 kural)** — içerik emotet/banker/bot gibi malware imzaları;
   packer odaklı olanlar (Borland vb.) PEiD DB'sinde zaten kapsanıyor.
9. **DIE crypto_signature.yar** (75KB kripto sabitleri) — packer tespiti için marjinal; v3 adayı.
10. **bennyhat/peid-finder EP-dizgi özet tekniği** — tanımlama (fingerprint) amaçlı, packer
    tespiti değil; JSON raporundaki sha256+imphash aynı görevi görür.

## 5. DOĞRULAMA SONUÇLARI

- Test paketi: **24/24 geçti** (v1: 13/13)
- Yanlış pozitif: **0/300** sistem binary'si (v1: 0/60)
- v1-bug regresyonları: 10 ayrı test, hepsi geçti
- Sentetik packer PE'leri: VMProtect (.vmp0), Themida (küçük harf), MPRESS (küçük harf),
  ASPack (yarım-bayt jokerli), UPX, VMP3-sezgisel — **6/6 PACKED %99 güvenle tespit**
- UPX'li gerçek ELF: PACKED %99, 0.6 ms
- İmza havuzu: 6.074 → **7.084** (+1.010 net; 52.572 kayıttan dedup)
- Kural sayısı: 44 → **76**

## 6. DEPO-DEPO KAPSAM TABLOSU (95 deponun tamamı)

| Sınıf | Adet | v1.0 | v2.0 (THANOS+) |
|---|---|---|---|
| Gerçek dedektör/motor | 25 | kısmen | **tamamı** (DIE desenleri + PackiD modları + neoz VMP3 + DosX anomalileri + binscope komboları dahil) |
| İmza DB'si | 12→15 | 10 kaynak | **15 kaynak** (+PackiD, tavris×2) + ARTeam 35 + DIE 1.190 |
| YARA kural seti | 2 | 1 | 2 (peid.yar çevrimi + DIE YARA heuristikleri kural olarak) |
| Değerlendirme/araştırma | 7 | 3 | **5** (FFRI sözlüğü 73 anahtarla + ensemble + installer dersi + Yoda çözümü; ML/HPC/PANDA kapsam-dışı listede) |
| Sarmalayıcı/dağıtım | 13 | 2 | 3 (+Kevin4562 MCP alan taksonomisi JSON API'ye yansıdı) |
| Alakasız (yanlış eşleşme) | 36 | 0 | 0 (kargo şirketi/yapboz/ayak taburesi — hiçbir şey alınmaz) |

## 7. KALAN BİLİNEN SINIRLAR

- **.NET stream-level analiz yok** (metadata akışlarında ConfuserExAnti-tamper vb. için
  dnlib-benzeri parser gerekir) — .NET tespiti imza/öznitelik/heuristik düzeyinde
- **Belirsiz packer'larda aile tahmini** hâlâ oy-bazlı (örn. vmp3 sentetik testi "Yoda
  (aday: VMProtect)" dedi — tespit DOĞRU, aile adayı açıkça listeleniyor)
- **Installer tespiti** aile sözlüğüne dayanır (sözlükte olmayan installer'lar PACKED raporlanabilir)
