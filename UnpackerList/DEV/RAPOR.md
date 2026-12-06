# THANOS+ v2.0 — Teslimat Raporu

**T.H.A.N.O.S.+** (The Heuristic ANalyzer of Obfuscation Signatures — **PLUS**)
Kategori 12 "Packer Tespit & Analiz" — 95 depo · THANOS v1.0'ın tam kapsamlı denetim + yükseltme sürümü.

---

## Bu sürümde ne var?

v1.0 teslim edildikten sonra kullanıcı talebiyle **40 ilgili deponun tamamı yeniden indirildi
ve 4 paralel derin-okuma ajanıyla motor-motor denetlendi**. Sonuç: v1.0'da **15 doğrulanmış
hata** ve **6 hiç alınmamış kaynak** bulundu — hepsi bu sürümde giderildi. Kanıt dosyası:
`docs/AUDIT_V1_FINDINGS.md`.

### Düzeltilen kritik hatalar (özet)

1. `.vmp0/.vmp1/.vmp2` bölümleri **hiç** tespit edilemiyordu (off-by-one) → VMProtect tespiti
2. Bölüm sözlüğü büyük/küçük harf duyarlıydı → **54 gerçek ad** kaçırıyordu (`themida`, `upx0`, `.mpress1`...)
3. Yarım-bayt jokerli **55 imza bozuluyordu** (Aspack v2.12, Armadillo 4.40, Delphi 6-7...)
4. `--deep` tarama **no-op**'tu (extraBytes=1 → döngü hiç dönmüyordu)
5. Tam-dosya eşleşmeleri "EP imzası" etiketi alıyordu (FP riski)
6. TLS callback sayımı yanlış alanlardan yapılıyordu
7. Mach-O entropisi dosya başından okunuyordu (rawoff=0)
8. Entropi bütçesi kümülatif değildi (kuadratik patlama koruması yoktu)
9. Bölge sonları ilk pencerede takılı kalıyordu
10. Bölüm-başı imzaları ölü koddular · +5 daha (raporda)

### Eklenen kaynaklar (v1.0'da hiç alınmamış)

| Kaynak | Katkı |
|---|---|
| **DIE .sg veritabanı** (4 fork) | **+1.190 EP deseni** (PE) + **95 ELF EP deseni** |
| mesaleh/PackiD | 4.319 imzalık DB (doğrulama) + yarım-bayt joker modeli + 3-mod semantiği + EP hizalama |
| tavris/Python-PEiD | 2 DB (5.424 kayıt — doğrulama) |
| fatrolls (ARTeam) | 35 UPX stub EP imzası (0.50→3.0X + türevler) |
| DIE DosX YARA'ları | ~25 başlık anomalisi (ImageBase/hizalama/sağlama/NOP-sled/INT3/PUSHAD-EP/DOS-stub...) |
| binscope | 5 API kombinasyonu + 10 ASCII işaret + koruma bayrağı modeli |
| neoz section_db | VMProtect 3.x sezgiseli + 48 girişli sözlük |
| entropy-map carve | 18 gömülü-nesne magic'i + doğrulayıcılar (dropper yükü tespiti) |
| PE-Informer | Linker fallback tablosu (v1'de stub idi!) |
| FFRI | 73 anahtarlı normalizasyon + installer dersi + Yoda çözümü |
| radoi-teodor / CusDec | Protector ASCII katmanı + .NET/Python obfuscator + n-of-m oylama |

### Sayısal karşılaştırma

| Metrik | v1.0 | **v2.0 (PLUS)** |
|---|---|---|
| İmza | 6.074 (10 kaynak) | **7.084** (15 kaynak + DIE .sg + ARTeam) |
| Kural | 44 | **76** |
| H motoru bulguları | ~30 | **~60** (DosX + binscope + neoz dahil) |
| A motoru bileşenleri | 6 | **11** (carve + gaps + segment + blok + bantlar) |
| Test | 13/13 | **24/24** |
| Yanlış pozitif | 0/60 | **0/300** |
| Bilinen v1 bugları | 15 | **0** (regresyon testleriyle kanıtlandı) |

### Kullanım

```
./thanos <dosya>                    # hızlı tarama (normal mod)
./thanos --mode deep <dosya>        # EP + bölüm taraması
./thanos --mode hardcore <dosya>    # EP + bölüm + tüm dosya
./thanos --json <dosya>             # tam JSON (imphash, protections, seg_profile...)
./thanos --serve                    # WebGUI (8780+, Infinity Gauntlet teması)
```

Windows: `make thanos.exe` (x86_64-w64-mingw32-g++ ile) veya `bash build.sh`.

### Dürüst kapsam notu (kapsam dışı bırakılanlar)

Dinamik analiz gerektiren bileşenler (FrappierLab RNN izleri, elManto PANDA
write-then-execute, ChanChanMan HPC sayaçları) ve scikit-learn .pkl modelleri
(Minhduc ML) C++ sıfır-bağımlılık mimarisiyle bağdaşmadığı için alınmadı — statik
eşdeğerleri (RWX, API kombinasyonları, özellik tabanlı heuristikler) eklendi.
DIE script motorunun kendisi göçürülmedi; desenleri çıkarıldı (~%99'u).
Detaylı liste: `docs/AUDIT_V1_FINDINGS.md` §4.

### Dosyalar

```
thanos                    Linux binary (g++ -O2, sıfır bağımlılık)
src/                      C++17 kaynak (12 dosya) — motor: T H A N S + O
signatures/peid_master.sig   7.084 imza (15 kaynak, yarım-bayt jokerli)
signatures/thanos_rules.conf 76 kural
docs/AUDIT_V1_FINDINGS.md    DÜRÜST DENETİM RAPORU (15 bug + çözümler + kanıtlar)
docs/ANALYSIS_95_REPOS.md    95-depo analiz haritası
docs/SOURCES.md              kaynak-atıf tablosu (v2 ekleriyle)
tests/run_tests.sh           24 testlik paket (regresyonlar dahil)
web/                         Infinity Gauntlet WebGUI
```
