# THANOS

**T**he **H**euristic **AN**alyzer of **O**bfuscation **S**ignatures — Packer Tespit & Analiz Mega Motoru

> "Thanos'un eldiveni gibi" — **95 GitHub packer-dedektör deposunun** tespit gücü,
> tek bir eldivende, 6 taşta (motor) birleşti. Biri kaçırdığını öbürü yakalar.

```
        T  ·  H  ·  A  ·  N  ·  O  ·  S
   ┌────┴────┴────┴────┴────┴────┴────┐
   │  POWER  REALITY SPACE TIME SOUL  │
   │   T       H      A     N    O    │  ← 5 tespit motoru
   │              MIND                │
   │                S                 │  ← kural motoru
   │         ve ELİVENGİN KENDİSİ     │
   │        O — FÜZYON (SOUL)         │  ← tek karar, konsensüs
   └──────────────────────────────────┘
```

---

## Nedir?

THANOS, çalıştırılabilir dosyalardaki (PE / ELF / Mach-O) **packer, protector,
cryptor, installer ve obfuscator** bırakışlarını tespit eden çok motorlu bir
analiz sistemidir. Kategori 12 **"Packer Tespit & Analiz"** listesindeki 95
deponun tamamı satır satır analiz edildi (bkz. `docs/ANALYSIS_95_REPOS.md`) ve
tespit kabiliyetleri 6 motorda birleştirildi:

| Taş | Motor | Ne yapar | Kimden güç aldı |
|---|---|---|---|
| 🔷 **T** (Power) | Tespit İmzaları | **6.074 özgün PEiD imzası** (10 kaynak birleşimi) trie motoruyla EP/tam-dosya/bölüm-başı taraması | packing-box/peid, neoz/peid-rs, horsicq/DIE, K-atc peid.yar (7.616 kural→userdb), PyPackerDetect DB'leri, wesinator, AidoWedo… |
| 🔴 **H** (Reality) | Heuristik Yapı | EP bölüm analizi (overlap dahil), packer bölüm sözlüğü (80+), 74'lü beyaz liste, import azlığı, RWX, sanal bölüm, overlay, ELF UPX | PyPackerDetect (5 dedektör), pe-anomaly (9 kural), packlab, Spinel, PE-Informer |
| 🟦 **A** (Space) | Entropi & İstatistik | Shannon + **artımlı kayan pencere** + yüksek-entropi bölge birleştirme + χ²/printable/zero + DIE protector eşikleri (7.2/7.4/7.5/7.6) | Spinel (7.2, min 256), entropy-map, PE-Informer (7.4), DIE kuralları |
| 🟠 **N** (Time) | Nitelik & Metadata | Rich header çözümü + **3.849 girişli MSVC comp.id tablosu**, linker kimliği, version-info/manifest packer imleri, PDB | PE-Informer (MIT — tablo birebir), DIE |
| 🟡 **S** (Mind) | Sorgu Kuralları | 44 ThanosRule: DIE'den gerçek EP/overlay desenleri (UPX/NSIS/InstallShield), protector marker'ları, .NET obfuscator imleri, PackGenome kapsamı (DIE'nin kaçırdığı aileler) | horsicq/DIE .sg, PackGenome (CCS'23), binscope, FFRI bulguları |
| 🟢 **O** (Soul) | Ortak Akıl (Füzyon) | Ağırlıklı konsensüs + motor anlaşma bonusu + aile oylaması → tek karar | FFRI kanıtı: tek araçlar %80-95 TPR → OR-ensemble **%95.9 TPR** |

## Neden "biri kaçırdığını öbürü yakalar"?

FFRI/PackerDetectorConsideration'ın ölçümü: her sezgisel araç tek başına %80.9-95.0
TPR'de kalır; **OR-birleşimi %95.87'ye çıkar**. THANOS füzyonu bunu ağırlıklı oylamayla
uygular: EP imzası +55 puan, kural eşleşmesi güvenle orantılı, HIGH bulgu +20…
Anlaşan motor sayısı bonus verir, Rich header/PDB VARLIĞI (paketlenmemişlik kanıtı)
skoru düşürür. Her motorun oyu WebGUI'de **Uzlaşma Matrisi**'nde görünür.

```
hello_upx.exe → PACKED: UPX (güven %99, skor 100, 3 motor hemfikir)  [1.4 ms]
  T: "x64 - UPX exe - NRV2E/7 compression" (EP imzası)
  H: UPX0/UPX1/UPX2 bölümleri + RWX + EP packer bölümünde
  A: UPX1 entropisi 7.73 (packed_or_encrypted)
  S: UPX_EP_x64 (DIE deseni) + UPX_MAGIC
  N: Rich yok + PDB yok (paketlenmişlik sinyalleri)
```

## Hızlı Başlangıç

### Derleme (Linux)
```bash
make            # thanos (Linux) + thanos.exe (Windows çapraz, MinGW varsa)
make thanos     # yalnız Linux
python3 tools/embed_web.py   # web/ değiştiyse varlıkları yeniden göm
bash tests/run_tests.sh      # 13 testlik doğrulama paketi
```

### Kullanım
```bash
./thanos ornek.exe                    # insan-okur rapor (renkli)
./thanos --json ornek.exe             # makine-okur JSON
./thanos --deep ornek.exe             # Hardcore: tam-dosya imza taraması
./thanos klasor/                      # dizin taraması (özet satırlar)
./thanos --serve                      # WebGUI → http://127.0.0.1:8780/
./thanos --serve --port 9000          # port doluysa otomatik +1...+50 dener
python3 python/thanos_ref.py ornek.exe   # derlemesiz Python referansı
```

### Windows
`thanos.exe` yanındaki `signatures/` klasörüyle birlikte çalışır (exe dizini
otomatik çözümlenir). Çapraz derleme:
```bash
x86_64-w64-mingw32-g++ -std=c++17 -O2 src/*.cpp -o thanos.exe -lws2_32 -static
```

## WebGUI (Gauntlet)

```
http://127.0.0.1:8780/
```
- 📥 Dosya sürükle-bırak (128 MB'a kadar) **veya** sunucu tarafı yol taraması
- ⚡ 6 taş kartı: her motorun kararı, skoru, süresi canlı
- 📊 Entropi profili grafiği (kayan pencere + 7.2 eşiği + sıcak bölgeler)
- 🧩 Bölüm tablosu (entropi barları, RWX bayrakları)
- 🔬 Dosya kimliği (SHA-256, Rich/linker, PDB, overlay, import profili)
- 🧾 Motor uzlaşma matrisi + ham JSON görünümü

### REST API
```
GET  /api/info                  → motor/DB bilgisi
POST /api/scan                  → gövde = dosya baytları → JSON sonuç
POST /api/scan/path             → {"path": "/.../ornek.exe"} → JSON sonuç
```

## Mimari

```
dosya → parseBinary() ─┬─ PE (PE32/PE32+, import, Rich, TLS, debug, overlay, .NET)
                       ├─ ELF (32/64, bölüm/segment, .comment, PT_LOAD fallback)
                       └─ Mach-O (32/64/fat)
    │
    ├─ [A] EntropyEngine     (bölüm entropileri burada doldurulur)
    ├─ [H] HeuristicsEngine
    ├─ [N] MetadataEngine    (compid_table.inc: 3.849 giriş)
    ├─ [S] RuleEngine        (thanos_rules.conf)
    ├─ [T] SigEngine         (peid_master.sig → trie)
    └─ [O] FusionEngine      → verdict + family + confidence + motor matrisi
```

## Dosya Yapısı

```
DEV/
├── README.md · docs/ANALYSIS_95_REPOS.md · docs/SOURCES.md
├── Makefile
├── src/                 # C++17 çekirdek (~4.000 satır, bağımlılıksız)
│   ├── common.hpp       # ortak tipler
│   ├── parsers.*        # PE/ELF/Mach-O ayrıştırıcılar
│   ├── entropy.*        # Shannon + kayan pencere + bölgeler
│   ├── sigengine.*      # [T] PEiD trie motoru
│   ├── heuristics.*     # [H] yapısal sezgiseller
│   ├── analyzer.*       # [A] entropi + [N] metadata motorları
│   ├── pe_meta.cpp + compid_table.inc   # Rich header tablosu (PE-Informer, MIT)
│   ├── rules.*          # [S] ThanosRules motoru
│   ├── fusion.*         # [O] füzyon + orkestrasyon + SHA-256
│   ├── httpserver.*     # çok kanallı HTTP + port otomatiği
│   └── jsonw.hpp        # JSON yazıcı
├── signatures/
│   ├── peid_master.sig  # 6.074 imza (userdb formatı, kaynak etiketli)
│   ├── thanos_rules.conf# 44 kural (REF satırlı)
│   └── master_stats.json# birleştirme istatistikleri
├── web/                 # Gauntlet WebGUI (index.html/app.js/style.css)
├── tools/               # merge_userdb.py (imza birleştirici) + embed_web.py
├── python/thanos_ref.py # bağımlılıksız Python referans tarayıcı
└── tests/run_tests.sh   # 13 test: üretim→paketleme→tespit→kenar durumlar
```

## Sınırlar / Bilinen Durumlar

- T motoru (PEiD EP imzaları) yalnızca PE'de çalışır; ELF/Mach-O H/A/S kurallarıyla taranır
- `--deep` (tam-dosya imza) modu FFRI bulgusu gereği FP'ye açık — raporda düşük ağırlıklı
- PEiD imza DB'si 2000-2023 arası packer'ları kapsar; modern protector'lar S kuralları + entropi ile yakalanır
- Rich header tablosu MSVC araç zincirini kapsar (Delphi/MinGW zaten Rich taşımaz)

## Atıf ve Lisans

- Kod: bu projenin kendi implementasyonu. Kaynak davranışlar ve veri tabloları
  `docs/SOURCES.md`'de atıf listesiyle belgelenmiştir (PE-Informer comp.id tablosu MIT).
- İmza DB'leri kökeninde topluluk PEiD userdb ailesidir; her blokta `; src=` etiketi taşınır.
- Araştırma bulguları: FFRI_datasets (Apache-2.0), PackGenome (CCS'23) — dokümanda alıntılanmıştır.

---
*Koleksiyon: [REPO_COLLECTION_AI/UnpackerList/DEV](https://github.com/0xByteDeveloper/REPO_COLLECTION_AI/tree/main/UnpackerList/DEV) ·
95-depo analizi: [docs/ANALYSIS_95_REPOS.md](docs/ANALYSIS_95_REPOS.md)*
