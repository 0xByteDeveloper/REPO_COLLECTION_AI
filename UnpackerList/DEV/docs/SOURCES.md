# THANOS — Kaynaklar ve Atıflar (SOURCES)

THANOS, Kategori 12 "Packer Tespit & Analiz" (95 depo) koleksiyonundan türetildi.
Kod **yeniden implementasyondur** (kaynak kod kopyalanmadı); veri dosyaları ve tablolar
lisanslarıyla birlikte, atıf verilerek kullanılmıştır.

## İmza Veritabanı (`signatures/peid_master.sig`)

6.074 özgün imza — 10 kaynaktan `tools/merge_userdb.py` ile birleştirildi (49.570 kayıt → dedup):

| Öncelik | Kaynak repo | Ayrıştırılan | Özgün katkı | Lisans notu |
|---|---|---|---|---|
| 10 | [packing-box/peid](https://github.com/packing-box/peid) `src/peid/db/userdb.txt` | 5.591 | 5.587 | GPL-3.0 — veri: BobSoft, BobSoft_big, PEiDTab, ExeinfoPe, PEV topluluk DB'leri |
| 9 | [neoz/peid-rs](https://github.com/neoz/peid-rs) `userdb.txt` | 4.457 | 34 | BobSoft 2023 revizyonu |
| 8 | [horsicq/Detect-It-Easy](https://github.com/horsicq/Detect-It-Easy) `peid_rules/PE/*.userdb.txt` | 4.445 | 134 | MIT — kategori etiketli (packer/protector/…) |
| 7 | [wesinator/PEiD-signature-improved](https://github.com/wesinator/PEiD-signature-improved) `userdb.ini` | 4.276 | 0 | temizlenmiş userdb |
| 6 | [AidoWedo/PEid-Updated-Userdb](https://github.com/AidoWedo/PEid-Updated-Userdb) `userdb.txt` | 3.712 | 5 | SANS güncellemesi |
| 5 | [wolfram77web/app-peid](https://github.com/wolfram77web/app-peid) `userdb.txt` | 4.445 | 0 | orijinal PEiD v0.95 (2008) |
| 5 | [ynadji/peid](https://github.com/ynadji/peid) `userdb.txt` | 4.445 | 0 | BobSoft hattı |
| 4 | [libcrack/python-peid](https://github.com/libcrack/python-peid) `data/userdb.txt` | 3.590 | 0 | SANS jclausing |
| 3 | [cylance/PyPackerDetect](https://github.com/cylance/PyPackerDetect) `signatures_short/long.txt` | 6.118 | 1 | AGPL-3.0 — yalnız veri |
| 1 | [K-atc/PEiD](https://github.com/K-atc/PEiD) `rules.zip → Packers/peid.yar` | 7.616 kural → 8.451 imza | 313 | peid2yara (Jaume Martin) — 11 kaynak sentezi |

İmza verileri kökeni itibarıyla 2000'lerden beri topluluk tarafından toplanan PEiD
userdb ailesidir (BobSoft Add Signature v2.00 başlığı korunmuştur). Her imza bloğunda
`; src=` yorum satırıyla kaynak repo etiketi taşınır.

## Rich Header comp.id Tablosu (`src/compid_table.inc`)

- **Kaynak:** [usevel/PE-Informer](https://github.com/usevel/PE-Informer) → `PEInformer/source/PEParser/CompId.h`
- **Lisans:** MIT License, Copyright (c) 2026 usevel — birebir korunmuştur (3.849 giriş).
- Dönüşüm: `tools/` altında otomatik (unordered_map → pair dizisi). Orijinal dosyadaki
  Rich okuma döngüsündeki hata (`while` koşulu ölü kod) THANOS'ta düzeltildi.

## Davranışsal Referanslar (kod kopyası YOK — algoritma yeniden implementasyonu)

| Motor | Kaynak davranış | Repo | Lisans |
|---|---|---|---|
| T — trie eşleştirme, 3 mod | `db/__init__.py` SignaturesTree | packing-box/peid | GPL-3.0 |
| T — first-byte bucket, VMProtect 3.x sezgiseli | `signature.rs`, `section_db.rs` | neoz/peid-rs | MIT |
| H — 5 dedektör, bölüm sözlükleri, beyaz liste | `DetectPacker.py` + dedektörler | cylance/PyPackerDetect | AGPL-3.0 |
| H — 9 anomali kuralı | `scanner.py` | songshiyu777/pe-anomaly | MIT |
| H — overlay, debug muafiyeti, skor/verdict | `analyzer.go` | 1v4mp1r3/binary-packer-analysis-lab | — |
| H — ELF UPX! kuralı, .vmp-digit, bütçe | `sections.zig`, `entropy.zig` | omakasekim/Spinel | MIT |
| A — artımlı kayan pencere, bölgeler | `entropy.zig` WindowIterator | omakasekim/Spinel | MIT |
| A — chi², printable/zero, sınıflama | `scan.py`, `binformats.py` | broskieking/entropy-map | MIT |
| A — bölüm entropisi, .rsrc muafiyeti | `PEParser.cpp` | usevel/PE-Informer | MIT |
| N — Rich çözümü, linker fallback | `PEParser.cpp` | usevel/PE-Informer | MIT |
| S — UPX/NSIS/InstallShield EP+overlay desenleri | `db/PE/*.sg` | horsicq/Detect-It-Easy | MIT |
| S — API kombo + skor ağırlıkları | `analyzer.rs` | AtharvaG109/binscope | MIT |
| S — marker listeleri | binscope + PyPackerDetect sözlükleri | — | — |
| O — ensemble gerekçesi, FP bulguları | değerlendirme JSONL'leri | FFRI/PackerDetectionToolEvaluation (+Consideration) | Apache-2.0 |
| O — ad normalizasyon sözlüğü | `rce_label_convert.json` | FFRI/PackerDetectionToolEvaluation | Apache-2.0 |
| O — verdict eşikleri (70/35) | `analyzer.go` | packlab | — |

## THANOS Rules (`signatures/thanos_rules.conf`)

44 kural — her kuralın `REF` satırında köken depo belirtilir. Hex desenleri DIE
`.sg` dosyalarından birebir alıntıdır (UPX EP ×3, NSIS overlay ×2 + EP, InstallShield).
Kalan kurallar belgelenmiş marker'lar (binscope, de4dot ekosistemi, PyPackerDetect
sözlükleri) ve PackGenome aile kapsamı (BeRo, NeoLite, Yoda — DIE'nin kaçırdıkları)
temelinde yazılmıştır.

## Görsel Tema

WebGUI "Infinity Gauntlet" teması, projenin 6-motor/6-taş mimarisinin görselleştirmesidir
(kullanıcının "Thanos'un eldiveni gibi mega proje" vizyonu).

## Teşekkürler

Koleksiyonun tamamı için: [REPO_COLLECTION_AI/UnpackerList](https://github.com/0xByteDeveloper/REPO_COLLECTION_AI/tree/main/UnpackerList)
· 95-depo analiz detayları: [ANALYSIS_95_REPOS.md](ANALYSIS_95_REPOS.md)

---

## THANOS+ v2.0 EK KAYNAKLARI (denetim sonrası)

| Motor | Kaynak | Kullanım | Lisans |
|---|---|---|---|
| T | [mesaleh/PackiD](https://github.com/mesaleh/PackiD) `userdb.txt` | 4.319 imzalık özgün soy DB birleşimi (BobSoft alt kümesi çıktı — doğrulama) + CHUNK (değer,maske) yarım-bayt joker modeli + MODE_NORMAL/DEEP/HARDCORE semantiği + EP hizalama (roundDown/roundUp) | GPL |
| T | [tavris/Python-PEiD](https://github.com/tavris/Python-PEiD) `data/*.txt` | 2 DB (1.832 + 3.592) — mevcut soyun alt kümesi (doğrulandı) | MIT |
| T | [fatrolls/UpxPackerDetector](https://github.com/fatrolls/UpxPackerDetector) `UPXSignatures.h` | 35 UPX stub EP imzası (ARTeam: UPX 0.50→3.0X + Scrambler/Shit/Freak/Lock türevleri) | — |
| T | horsicq/0netdbg/JNACHO2001/sunzu94 **DIE .sg** `db/PE+db/ELF` | 1.190 yeni EP deseni (compareEP çıkarımı, 4 fork birleşimi) + 95 ELF EP deseni (biçim kapılı) | MIT |
| H | [0netdbg/DIE yara_rules](https://github.com/0netdbg/Detect-It-Easy) `DiE_*Heuristics_by_DosX.yar` | ~25 başlık/bölüm/EP anomali kuralı (ImageBase, hizalama, sağlama, NOP-sled, INT3, PUSHAD-EP, yinelenen adlar, DOS stub, Authenticode, TinyPE...) | GNU-GPLv2 (DosX) |
| H | [AtharvaG109/binscope](https://github.com/AtharvaG109/binscope) | 5 API kombinasyonu (injector/shellcode_loader/process_hollowing/credential_dumping/dynamic_resolution) + 10 ASCII işaret + ExecStack koruma bayrağı modeli | MIT |
| H | [neoz/peid-rs](https://github.com/neoz/peid-rs) `section_db.rs` | VMProtect 3.x sezgiseli (≥2 tuhaf kısa bölüm + ≥100KiB) + 48 girişli bölüm sözlüğü (birleşime dahil) + imphash referansı | MIT |
| A | [broskieking/entropy-map](https://github.com/broskieking/entropy-map) `carve.py` | Gömülü-nesne carve motoru: 18 magic + doğrulayıcılar + boşluk tespiti | MIT |
| A | [sibashreeta/PacketDetector](https://github.com/sibashreeta/PacketDetector) | 5-parça segment profili (ln→log2 düzeltmesiyle) | — |
| A | [radoi-teodor/detect-it-easy-php](https://github.com/radoi-teodor/detect-it-easy-php) | 7.8 "şifreleme" bandı + 64×256B blok entropisi + protector/packer ASCII DB'leri | — |
| N | [usevel/PE-Informer](https://github.com/usevel/PE-Informer) `GetLinkerStringWithoutRich` | Linker sürüm fallback tablosu (2.25→Borland, 2.x→MinGW, 3→Go, 6.0→VS6, ≥8→VS) | MIT |
| S | [CusDec-dev/My-Detect-It-Easy-Signs](https://github.com/CusDec-dev/My-Detect-It-Easy-Signs) | n-of-m marker oylaması (SalatStealer ≥5/7) + PyArmor/Python obfuscator imleri | — |
| O | FFRI/PackerDetectionToolEvaluation `rce_label_convert.json` | 73 anahtarlı aile normalizasyon sözlüğü (tamamı) + installer dersi + Yoda karışıklığı verisi | Apache-2.0 |
| O | [Kevin4562/Detect-It-Easy-MCP](https://github.com/Kevin4562/Detect-It-Easy-MCP) | JSON API alan taksonomisi (protections/detection record alanları) | — |

## v1.0 → v2.0 Hata Düzeltmeleri

15 doğrulanmış hata listesi ve test kanıtları: `docs/AUDIT_V1_FINDINGS.md`.
Öne çıkanlar: `.vmp0-2` bölüm adları hiç eşleşmiyordu (off-by-one); bölüm sözlüğü
büyük/küçük harf duyarlıydı (54 ad kaçırıyordu); yarım-bayt jokerli 55 imza bozuluyordu;
deep tarama no-op'tu; TLS callback alanları yanlıştı; Mach-O entropisi dosya başından
okunuyordu; entropi bütçesi kümülatif değildi; linker fallback stub idi.

---
## v3.0 (HARDCORE) yeni kaynaklar

| Kaynak | Ne alındı | Lisans |
|---|---|---|
| horsicq/Detect-It-Easy `db/PE/__GenericHeuristicAnalysis_By_DosX.7.sg` | 227'li bölüm sözlüğü + 11 kaynak + 16 .NET + 9 sahte-bölüm + SFX + 34 packer-EP + UPX-yaşı yapı + stack-op + IAT-thunk + yapısal kontroller + overlay kuralları + gömülü-PE doğrulayıcı + **şifreli-PE kriptoanalizi** + DRM | GPL-2.0 (alıntı-atıflı port) |
| horsicq/SpecAbstract (NFD) + DIE-engine/Formats | import-hash: getStringCustomCRC32 + 206 çift + 60 Armadillo + 43 konum-hash | MIT |
| DIE `yara_rules/crypto_signature.yar` | 184 kripto sabiti (AES/SHA/MD5/RC/BLAKE/Base64) | GPL-2.0 |
| DIE `yara_rules/packer_compiler_signatures.yar` | derleyici desenleri | GPL-2.0 |
| K-atc/PEiD `rules.zip Antidebug_AntiVM` | 461 anti-analizi dize işaretleyicisi | GPL |
| cylance/PyPackerDetect `deps/peid/signatures_{long,short}.txt` | 4.287+1.832 imza | MIT |
| horsicq/DIE `peid_rules/PE/userdb.txt` (tam) | ep_only=false dahil 532 tam-dosya imzası | MIT |
| **FLARE-FLOSS** (detect-it-easy-software klonu) | Go pclntap tespiti + Rust rustc-hash çözümü + 117 sürüm DB | Apache-2.0 |
| radoi-teodor/detect-it-easy-php | detaylı linker haritası + MSVC build-ID + çalışma-zamanı DLL tablosu | MIT |
| FFRI/PackerDetectorConsideration (Manalyze) | Rich-tutarlılık kontrolü | MIT |
| kotiramprasad (PEiD laboratuvarı) | linker-2.25/UPX ayrımı bilgisi | — |
| abhinavkishor9/Malware-Triage-ELF | ELF bölüm-tablosu-yok kuralı | — |
| binscope | compute_risk_score modeli + IOC dize kazıma + Mach-O __upx | MIT |
| omakasekim/Spinel diff.zig | --diff yapısal-karşılaştırma modu | MIT |
| packing-box/peid | --gen-sig imza üretimi (find_ep_only_signature) | GPL-3 |
