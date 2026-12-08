# THANOS_PLUS_HARDCORE_FULL_C++ v5.0 — GOD MOD SSS TIER

**T**he **H**euristic **AN**alyzer of **O**bfuscation **S**ignatures — Packer Tespit & Analiz Mega Motoru

> "Thanos'un eldiveni gibi" — packer-dedektör ekosisteminin tespit gücü,
> tek bir eldivende birleşti. Biri kaçırdığını öbürü yakalar.
>
> **v5.0 (GOD MOD SSS TIER — DEEP FULL SWEEP):** DEEP listesi — **24 kategori /
> 70.866 benzersiz depo** — süpürüldü: her depo indirildi (**289 GB**), **20,3
> milyon metin dosyasının her satırı** tarandı ve packer-tespit sinyalleri
> (YARA kuralları, PEiD/userdb girişleri, hex imzalar, magic dizeleri, bölüm
> adları, entropi eşikleri) hasat edilip imza DB'lerine dönüştürüldü:
> **`harvest_master.sig` 1.395 imza** + **`harvest_names.inc` 534 belirteç**
> (FP kalkanlarıyla: aile kapısı, ≥8 bayt, joker ≤%60, API-adı/sözlük-kelimesi
> reddi — 0/60 yanlış pozitif). Süpürmenin makine-ölçülü kanıtı:
> **`docs/FULL_DEEP_SWEEP.md`**.
> Ayrıca 62 amiral gemisi depo (NoVmp, unlicense, evbunpack, ConfuserEx, de4dot,
> upx, SafeDiscShim, Molebox, SecuROMLoader, jadx, Apktool, dex2jar, BlackDex,
> frida-dexdump, pyinstxtractor, pycdc, bytenode, electron/asar, hermes-dec,
> synchrony, webcrack, Krakatau, myAut2Exe, innoextract, innounp, unshield,
> lessmsi, KillWxapkg, binwalk, Il2CppDumper, UtinyRipper, unrpyc, VTIL-Core…)
> **satır-satır derin madencilikle** tespit algoritmaları çıkarıldı ve **tek bir
> Ω motorunda** (SssEngine) birleştirildi: .NET koruyucular, native packer'lar,
> Android paketleyicileri, kurulum paketleri, Python/AutoIt/Hermes/asar
> biçimleri, firmware magic'leri, oyun motorları, JS obfuscator'ları — **219+
> bilgi noktası + yapısal doğrulayıcılar** (kanıt: `docs/GOD_MOD_SSS_TIER.md`).
> `thanos sss <dosya>` · `thanos sss --selftest` (59/59).
>
> **v4.0 (FULL_C++):** TÜM üretim hattı Python'sız — veri hattı da (95 depo →
> imza DB'leri + .inc tabloları + test varlıkları) saf C++17'ye çevrildi ve
> Python-oracle'e karşı **bayt-özdeş** doğrulandı (kanıt: `docs/FULL_CPP_MIGRATION.md`).
> v3.0'daki 8 Python aracı tek bir C++ ikilisinde: `thanos_pipe`.
>
> **v3.0 (HARDCORE):** 94 deponun TAMAMI yeniden indirilip satır-satır denetlendi
> (15.419.900 satır — biri GitHub'dan silinmiş). v2.0'dan sonra eksik bulunan
> **DosX sezgisel motoru (DIE .sg tam port'u)**, **import-hash kimliği (NFD, 540 kayıt)**,
> **kripto-sabit katmanı (184)**, **şifreli-PE kriptoanalizi (XOR/ADD/SUB anahtar kurtarma)**,
> **Go/Rust derleyici kimliği (FLOSS)** ve **binscope 0-100 risk modeli** eklendi;
> 3 v2 hatası düzeltildi. Dürüst kapsama matrisi: `docs/HARDCORE_95_MATRIX.md`
> — 43/43 test · 0/60 yanlış pozitif.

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
| 🔷 **T** (Power) | Tespit İmzaları | **9.423 özgün imza** (19 kaynak: +cylance long/short 6.043, DIE userdb tam, tüm DIE .sg 5 klon 2.446 desen) · yarım-bayt joker · 3 trie · 3-mod tarama · ELF/Mach-O/MSDOS kapısı · **<6 somut bayt FP-reddi** · **+184 kripto sabiti ayrı katman (AES/SHA/MD5/RC4...)** | packing-box/peid, neoz, horsicq/DIE ×5, K-atc, **cylance**, wesinator, AidoWedo, mesaleh/PackiD, tavris×2, fatrolls/ARTeam, **DIE crypto_signature.yar** |
| 🔷 **T+** (Power+) | Import-Hash Kimliği | **CRC32C-custom (init 0, final ~) hash32/hash64/konum-hash** · 540 kayıt (206 NFD çift + 60 Armadillo + 274 konum) · NFD referansıyla doğrulandı | **SpecAbstract/NFD** (DIE-engine) + **DosX hash sözlüğü** |
| 🔴 **H** (Reality) | Heuristik Yapı | EP bölüm analizi (overlap dahil), packer bölüm sözlüğü (**küçük-harf duyarsız, 110+ girişli**), import azlığı, RWX, sanal bölüm, overlay, ELF UPX/ExecStack · **DosX 45+ başlık anomalisi** · **binscope 5 API kombinasyonu** · **10 ASCII işaret** · **neoz VMP3 sezgiseli** · PUSHAD-EP · **pe-anomaly 5× formül (düzeltildi)** | PyPackerDetect (5 dedektör), pe-anomaly (14 kural), packlab, Spinel, PE-Informer, **DIE DosX YARA'ları**, **binscope**, **neoz section_db** |
| 🔴 **H+** (Reality+) | DosX Derin Sezgisel | **227 girişli bölüm sözlüğü (regex)** · 11 kaynak + 16 .NET nesne + 9 sahte-bölüm · SFX (5 overlay + 19 EP) · 34 packer-EP · UPX-yaşı yapı · EP stack-op (x86/ARM/ARM64) · son-bölüm EP + IAT-thunk istisnası · yapısal bölüm kontrolleri · overlay (Authenticode düşümü) + **gömülü-PE doğrulayıcı** · kaynaklarda gömülü PE · **şifreli-PE kriptoanalizi (XOR/ADD/SUB, 1-20 anahtar uzunluğu, KPA)** · DRM (Denuvo/SteamStub) · ELF bölüm-tablosu-yok · Manalyze Rich-tutarlılık | **DIE __GenericHeuristicAnalysis_By_DosX.7.sg (18.433 satır — TAM PORT)** + FFRI Consideration + Malware-Triage-ELF |
| 🟦 **A** (Space) | Entropi & İstatistik | Shannon + **artımlı kayan pencere** + bölge birleştirme + χ²/printable/zero + protector eşikleri (7.2/7.4/7.5/**7.8 şifre bandı**) · **gömülü-nesne carve motoru (18 magic)** · düşük-entropi boşlukları · 5-parça segment profili · blok entropi | Spinel (7.2, min 256, **kümülatif bütçe**), entropy-map (**carve**), PE-Informer (7.4), DIE, PacketDetector (log2 düzeltmesi), DIE-php |
| 🟠 **N** (Time) | Nitelik & Metadata | Rich header çözümü + **3.849 girişli comp.id tablosu** + **linker sürüm fallback tablosu** + **MSVC build-ID** + version-info/manifest imleri + PDB + ELF DT_NEEDED/PIE/stripped + koruma bayrakları (ASLR/NX/CFG) + **Go pclntap (1.12-1.20 + obfuscate fallback)** + **Rust rustc-hash (117 DB)** + **çalışma-zamanı DLL bağlamı** | PE-Informer (MIT), DIE, binscope, neoz, **radoi-teodor/php**, **FLOSS (FLARE)** |
| 🟡 **S** (Mind) | Sorgu Kuralları | **76 ThanosRule**: DIE EP/overlay desenleri, protector ASCII katmanı (SafeDisc/SecuROM/EXECryptor/Denuvo...), .NET obfuscator **n-of-m oylaması** (26 öznitelik), PyArmor/Python obfuscator, SalatStealer ≥5/7 oylama, MPRESS/VPacker/UPX tam imler | horsicq/DIE .sg, PackGenome (CCS'23), binscope, FFRI, **radoi-teodor 12 JSON DB**, **CusDec**, **DIE DosX** |
| 🟢 **O** (Soul) | Ortak Akıl (Füzyon+Risk) | Ağırlıklı konsensüs + anlaşma bonusu (7 motor) + aile oylaması + **3 çapa ağırlığı** + **installer ayrımı** + **Yoda çözümü** + **linker-2.25/UPX ayrımı** + **imphash** + **binscope 0-100 risk skoru** + **IOC kazıma** + **461 anti-analizi işareti** | FFRI: tek araçlar %80-95 TPR → OR-ensemble **%95.9 TPR**; binscope risk modeli; K-atc Antidebug_AntiVM |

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
make            # thanos + thanos_pipe (Linux) + .exe'ler (MinGW varsa)
make thanos     # yalnız çözümleyici
make thanos_pipe  # yalnız veri hattı (saf C++)
./thanos_pipe embed-web --root .   # web/ değiştiyse varlıkları yeniden göm (Python yok!)
bash tests/run_tests.sh      # doğrulama paketi: derleme→üretime→tespit→FP→süreklilik
```

### Kullanım
```bash
./thanos ornek.exe                    # insan-okur rapor (renkli)
./thanos --json ornek.exe             # makine-okur JSON
./thanos --deep ornek.exe             # Hardcore: tam-dosya imza taraması
./thanos klasor/                      # dizin taraması (özet satırlar)
./thanos --serve                      # WebGUI → http://127.0.0.1:8780/
./thanos --serve --port 9000          # port doluysa otomatik +1...+50 dener
./thanos_pipe make-tests              # test varlıkları (MT19937 — Python random birebir)
./thanos_pipe jsoncheck f.json --has risk_score --len votes 7   # JSON doğrulama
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
├── README.md · RAPOR.md · docs/ (ANALYSIS_95 · HARDCORE_95_MATRIX · SOURCES ·
│   FULL_CPP_MIGRATION · GOD_MOD_SSS_TIER · FULL_DEEP_SWEEP)
├── Makefile                # thanos + thanos_pipe hedefleri (%100 C++)
├── src/                 # C++17 çözümleyici çekirdeği (bağımlılıksız)
│   ├── common.hpp       # ortak tipler
│   ├── parsers.*        # PE/ELF/Mach-O ayrıştırıcılar
│   ├── entropy.*        # Shannon + kayan pencere + bölgeler
│   ├── sigengine.*      # [T] PEiD trie motoru
│   ├── heuristics.*     # [H] yapısal sezgiseller
│   ├── hardcore.*       # [H+] DosX derin sezgisel + [T+] import-hash
│   ├── analyzer.*       # [A] entropi + [N] metadata + Go/Rust kimliği
│   ├── pe_meta.cpp + compid_table.inc   # Rich header tablosu (PE-Informer, MIT)
│   ├── rules.*          # [S] ThanosRules motoru
│   ├── fusion.*         # [O] füzyon + orkestrasyon + binscope risk + SHA-256
│   ├── httpserver.*     # çok kanallı HTTP + port otomatiği
│   └── jsonw.hpp        # JSON yazıcı
├── tools/pipe/          # VERİ HATTI (v4.0 — saf C++, 8 Python aracın yerine)
│   ├── pipe_main.cpp    #   thanos_pipe: die-ep|merge-userdb|extract|gen-inc|
│   │                    #              embed-web|make-tests|all|jsoncheck
│   ├── die_ep.cpp · merge_userdb.cpp · extract.cpp · gen_inc.cpp
│   ├── embed_web.cpp · make_tests.cpp   # MT19937 (CPython random birebir)
│   ├── harvest_build.cpp # v5.0: DEEP 70.866-depo süpürme KB'sini imza DB'sine
│   │                    #   çeviren üretim halkası (FP kalkanlı)
│   ├── pjson.hpp        # sıralı-JSON (json.dumps/loads birebir)
│   ├── ziparc.hpp       # ZIP okuyucu + ham DEFLATE (RFC 1951) açıcı
│   └── pipe_util.hpp    # Python-uyumlu UTF-8/regex/dosya yardımcıları
├── tools/sweep/         # DEEP full-sweep sürücüsü (DENEY aracı — üretimde değil)
│   └── pipeline.py · run_forever.sh · repos.tsv (70.866 depo)
├── tools/gen_sweep_stats.py · gen_full_sweep_doc.py  # canlı-istatistik → kanıt belgesi
├── signatures/          # TÜMÜ saf C++ hattıyla üretilmiş (bayt-özdeş doğrulanmış)
│   ├── peid_master.sig  # 7.084 imza (v2 master · 22 kaynak birleşimi)
│   ├── peid_master_v3.sig # 8.685 PE imzası (v3 · 19 kaynak)
│   ├── die_fmt_sigs.sig # 1.097 çok-biçimli (ELF 96 · Mach-O 9 · MSDOS 909 · LE 55)
│   ├── crypto_constants.sig # 184 kripto sabiti (AES/SHA/MD5/RC4...)
│   ├── harvest_master.sig # v5.0: DEEP süpürmesinden hasat imzaları (HRV katmanı)
│   ├── harvest_names.inc # v5.0: ≥2 depo teyitli hasat belirteçleri (gömülü)
│   ├── importhash_tables.inc # 540 NFD/DosX import-hash kaydı
│   ├── dosx_tables.inc  # 227+11+16+9+34+19+5+461 girişli 8 DosX sözlüğü
│   ├── die_ep_sigs.txt · master_stats.json · hardcore_extract.json
│   └── thanos_rules.conf · rust_versions.inc · harvest_stats.json
├── web/                 # Gauntlet WebGUI (index.html/app.js/style.css)
└── tests/run_tests.sh   # derleme→üretime→tespit→FP→süreklilik kanıt zinciri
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
95-depo analizi: [docs/ANALYSIS_95_REPOS.md](docs/ANALYSIS_95_REPOS.md) ·
70.866-depo süpürme kanıtı: [docs/FULL_DEEP_SWEEP.md](docs/FULL_DEEP_SWEEP.md)*
