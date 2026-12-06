# THANOS_PLUS_HARDCORE v3.0 — Teslimat Raporu

**T.H.A.N.O.S. PLUS HARDCORE** (The Heuristic ANalyzer of Obfuscation Signatures)
Kategori 12 "Packer Tespit & Analiz" — 95 depo · v1.0 → v2.0 (PLUS) → **v3.0 (HARDCORE)**

---

## Bu sürüm ne?

Kullanıcı v2.0'ı denedikten sonra şunu söyledi: *"thanos+ yetersiz, THANOS_PLUS_HARDCORE'ye
erişmeliyiz… bu 95 reponun hepsini indirip HER SATIRI bak… her algoritmayı, her kodu, her
kelimeyi, her işlevi karşılaştır, eksikleri tamamla."*

Bunun için: **94 depo yeniden indirildi** (15.419.900 satır envanterlendi — biri GitHub'dan
silinmiş), **55 depo ilk kez satır-satır denetlendi**, 40 bilinen depo eksik için yeniden
okundu. Sonuç: v2.0'da eksik olan **bir DosX sezgisel motoru, bir import-hash modali­tesi,
bir kripto-sabit katmanı, şifreli-PE kriptoanalizi, Go/Rust derleyici kimliği ve 3 düzeltilen
hata** bulundu — hepsi bu sürümde. Kanıt: `docs/HARDCORE_95_MATRIX.md` (95 depo tek tek).

## Sayısal karşılaştırma

| Metrik | v1.0 | v2.0 PLUS | **v3.0 HARDCORE** |
|---|---|---|---|
| İmza | 6.074 | 7.084 | **9.423** (+184 kripto sabiti) |
| İmza kaynağı | 10 | 15 | **19** |
| Motor | 5 | 5 | **7** (T T+ H H+ A N S) |
| Import-hash kaydı | 0 | 0 | **540** |
| DosX sezgisel varlığı | ~6 desen | ~25 kural | **227+11+16+9+34+19+5 girişli 7 sözlük + 10 algoritma** |
| Kural | 44 | 76 | 76 + kripto katmanı |
| Derleyici kimliği | Rich | +linker | +**Go pclntap · Rust rustc · MSVC build-ID** |
| Kriptoanaliz | — | — | **XOR/ADD/SUB şifreli-PE anahtar kurtarma** |
| Risk modeli | — | — | **binscope 0-100 + IOC + 461 anti-analizi işareti** |
| Araç | tarayıcı | +3 mod | +`--diff` +`--gen-sig` |
| Test | 13/13 | 13/13 | **40/40** |

## Yeni motorlar

### T+ — Import-Hash Kimliği (NFD/DosX · SpecAbstract port'u)
- `getStringCustomCRC32`: CRC32C (Castagnoli), init 0, final ~ — XBinary'den birebir
- 3 model: `hash32` (tüm import birleşimi) · `hash64` (kayıt başına toplam) · konum-hash
  (DLL sırası + fonksiyon birleşimi)
- 540 kayıt: 206 NFD çift (FSG/DragonArmor/WinUpack…) + 60 Armadillo sürümü + 274 konum
- **Doğrulama**: NFD referans verisi `d4fdcab1 = LoadLibraryA+GetProcAddress` birebir üretildi
  (test: `pe_imphash_upx.exe → UPX v0.59-0.93 konum-hash eşleşmesi`)

### H+ — DosX Derin Sezgisel (DIE __GenericHeuristicAnalysis_By_DosX.7.sg tam port'u)
- 227 girişli bölüm-adı sözlüğü (RegexLite mini-motoruyla JS regex alt kümesi)
- 11 kaynak-adı + 16 .NET nesne-adı (ConfuserEx/CodeVeil/.NETZ…) + 9 sahte-bölüm dedektörü
- .NET kripto/sıkıştırma sınıfları + RunPE/process-hollowing desenleri
- SFX: overlay magic 5 + WinZip/WinRAR/Cabinet EP desenleri 19
- 34 packer-EP deseni (ASPack E8000000005D81ED, kkrunchy BD..C745, mpress WVSQ RAP…)
- UPX-yaşı yapı kuralı (3 bölüm + RWX deseni + kernel32 IAT deseni)
- EP stack-op (PUSHAL/PUSHF x86 · POP/STMDB ARM · LDP ARM64)
- son-bölüm EP + IAT-thunk istisnası (FF 25 JMP [IAT] ayrımı)
- yapısal kontroller: '0'/'1' ad çakışması, yinelenen/kesişen ham ofsetler, exec-sıfır bölüm
- overlay: Authenticode sertifika düşümü + garip-overlay + **doğrulanmış gömülü PE**
  (findEmbeddedPeInRange — tam başlık/yerleşim doğrulaması, 32 aday bütçesi)
- kaynaklarda gömülü PE (0x800000 bütçeli kaynak yürüyüşü)
- **scanBufferForEncryptedPe**: XOR/ADD/SUB ile şifrelenmiş gömülü PE'yi DOS-header
  sıfır-dolgu periyodundan anahtar uzunluğu çıkararak bulur (1-20), KPA ile 'PE\0\0' +
  magic + bölüm sayısı + EXECUTABLE_IMAGE doğrular → "XOR-XNOR/ADD-SUB/SUB-REV"
- DRM: Denuvo (Activation DLL / .ecode+.etext) + SteamStub (E800000000 + .bind)
- ELF bölüm-tablosu-yok kuralı (UPX-ELF klasik görünümü) · Mach-O __upx/__packed
- Manalyze Rich-tutarlılık kontrolü (FFRI Consideration)

### O+ — Risk & İstihbarat
- binscope `compute_risk_score` ağırlık modeli (entropi×10 max30, W+X +15, kombo
  25/18/12/5, packer×15 max30, koruma eksikleri +8, ExecStack +6, tavan 100)
- IOC dize kazıma (ASCII+UTF16: URL/registry/dosya-yolu/DLL)
- K-atc Antidebug_AntiVM 461 dize işaretleyicisi (info düzeyi)

### N+ — Derleyici Kimliği (FLOSS'tan)
- Go: pclntap magic ×4 (1.12/1.16/1.18/1.20) + pc_quantum/pointer_size doğrulama +
  obfuscate-Go fallback (runtime.* adları)
- Rust: `rustc/<40-hex>` çözümü (117 kayıtlı sürüm DB'si) + sürüm dizesi
- radoi-teodor detaylı linker haritası + MSVC build-ID + çalışma-zamanı DLL tablosu

## Düzeltilen hatalar (bu denetimde bulunan)
1. pe-anomaly size-mismatch formülü 10× değil **5×** (scanner.py:236)
2. `; format = elf` etiketi boşluk yüzünden hiç çalışmıyordu → ELF 95 + Mach-O 9 kapı açıldı
3. Junk imzalar FP üretiyordu: 1-bayt `60` (yodas v1033) ve 2-somut-bayt `E9????FF` (tElock)
   temiz Go/Delphi dosyalarında PACKED diyordu → **<6 somut bayt imza reddi**
4. DIE derleyici imzaları FFRI tuzağına takılmıyordu (aile adı çözümlenmiyordu) → caddy gibi
   Go ikilileri artık TEMİZ

## Yeni araç modları
- `thanos --diff <A> <B>` — Spinel diff.zig: histogram toplam-varyasyon uzaklığı,
  differingBytes, 4KiB blok FNV-hash benzerlik raporu, bölüm farkı
- `thanos --gen-sig <dosya...>` — packing-box find_ep_only_signature: EP baytlarından
  en uzun ortak imza (64→16, ?? çakışma çözümü, ≥%50 somut bayt)

## Test sonuçları (40/40)
- v1 regresyonları 11 ✓ (VMP/themida-case/aspack-nibble/deep-hardcore/…)
- v3 DB/kripto yükleme ✓ · T+ NFD-doğrulama ✓ · H+ UPX-yaşı ✓ · 5× formül ✓
- şifreli-PE kriptoanalizi ✓ · Go 1.18 ✓ · Rust 1.75.0 ✓ · AES sabiti ✓
- DosX sözlüğü ✓ · risk skoru ✓ · --diff ✓ · --gen-sig ✓ · JSON 7-motor ✓
- 60 sistem ikilisi **0 yanlış pozitif** ✓ · 4 kenar-durumu crash-yok ✓

## Bilinçli kapsam dışı (dokümante)
Dinamik analiz (PANDA/QEMU), ML modelleri (RNN/sklearn/PMU), Windows sertifika
 deposu, `file` komutu, derlenmiş .yarc — ayrıntı ve gerekçe: HARDCORE_95_MATRIX.md §6.
