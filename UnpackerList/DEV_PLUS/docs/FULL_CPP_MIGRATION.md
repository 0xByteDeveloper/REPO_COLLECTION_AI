# FULL_C++ Göç Kanıtı — Python'sız Mimaride "Her Satır" Denetimi

**THANOS_PLUS_HARDCORE v3.0 → v4.0 (FULL_C++)**
Tarih: 2026-12-07 · Yöntem: Python-oracle çift-koşusu + bayt-düzeyi karşılaştırma

---

## 1. Göçün kapsamı

v3.0 "dağınık mimarisi"nde veri hattı Python'daydı (8 araç, 3 dizine dağılmış):

| # | Python aracı (v3.0) | Konumu | v4.0 karşılığı (thanos_pipe alt-komutu) |
|---|---|---|---|
| 1 | `extract_die_ep.py` (165 satır) | `scripts/` (PROJE DIŞINDA!) | `die-ep` (`tools/pipe/die_ep.cpp`) |
| 2 | `merge_userdb.py` v2 (323 satır) | `tools/` | `merge-userdb` (`tools/pipe/merge_userdb.cpp`) |
| 3 | `hardcore_extract.py` (416 satır) | `tools/` | `extract` (`tools/pipe/extract.cpp`) |
| 4 | `hardcore_gen_inc.py` (326 satır) | `tools/` | `gen-inc` (`tools/pipe/gen_inc.cpp`) |
| 5 | `embed_web.py` (37 satır) | `tools/` | `embed-web` (`tools/pipe/embed_web.cpp`) |
| 6 | `make_test_pes.py` (148 satır) | `scripts/` (PROJE DIŞINDA!) | `make-tests --v2` (`tools/pipe/make_tests.cpp`) |
| 7 | `make_hardcore_tests.py` (223 satır) | `tools/` | `make-tests --hardcore` (aynı dosya) |
| 8 | `thanos_ref.py` (206 satır) | `python/` | KALDIRILDI — işlevleri zaten C++ çekirdekte (bkz. §4) |

Ayrıca `run_tests.sh` içindeki 4 adet `python3 -c` çağrısı → `thanos_pipe jsoncheck`.

**v4.0'da projede tek bir Python dosyası bile yoktur** (`python/` dizini silindi;
`tools/*.py` silindi; Makefile/build.sh/test paketi `python3` içermez).

## 2. Algoritma sadakati — bulunan ve düzeltilen 6 ayrıntı

Port sırasında Python davranışının **birebir** yakalanması için çözülen incelikler:

1. **Evrensel satır-sonu çevirisi** — Python `open()` metin modu `\r\n`→`\n` yapar;
   C++ ham bayt okur. DosX `.sg` dosyaları CRLF'lidir; çeviri eklenmeden
   `const entries = [...]` bloğu hiç yakalanmıyordu (34 packer-EP deseni kaybı).
2. **errors='replace' "maximal subpart" kuralı** — CPython geçersiz UTF-8'de
   kısmi-önek başına TEK U+FFFD üretir (`CD E2 B9 D2 BF` → `FFFD FFFD ӿ`).
   Naif bayt-başına-FFFD yaklaşımı GBK kodlu PEiD isimlerini bozuyordu
   (kanıt: `LY_WGKX * …` imza adı). 12 vaka batarıyla CPython'a doğrulandı.
3. **errors='ignore'** aynı subpart sınırlarıyla bayt düşürür (merge-userdb ve
   die-ep okumaları) — `小惠压缩` GBK adındaki fark buradan çıktı.
4. **dict ekleme sırası** — Python 3.7+ dict'leri ekleme sıralıdır; `std::map`
   (anahtar-sıralı) BU SIRAYI BOZAR. (Win)Upack desenlerinde 152 kayıt sırası
   kayıyordu → vektör + indeks-haritası ile ekleme sırası korundu, ayrıca
   `sorted()` kararılılığı için `std::stable_sort` kullanıldı.
5. **re.S OLMAYAN desenler** — NFD tablo regex'i (`\{\{(.*?)\}\s*,`) Python'da
   `re.S`'sizdir: `.` yeni satıra denk GELEMEZ. Port sırasında yanlışlıkla
   `[\s\S]*?` yapmak 1 kayıtta yanlış kayıt eşlemesine yol açtı (PECOMPACT vs
   THEMIDAWINLICENSE) → `(.*?)` olarak düzeltildi.
6. **bytearray dilim-ataması** — `buf[a:a+n] = b""` Python'da dosyadan bayt
   SİLER (pe_upx.exe 6656→6643 bayt!). `pySplice()` ile birebir üretildi.
   Ayrıca `random.seed(42)+randrange(256)` → **MT19937 birebir portu**
   (init_by_array + getrandbits) — pe_clean.exe bayt-özdeş üretilir.

## 3. Doğrulama matrisi — Python oracle vs C++ hattı

Yöntem: aynı 95-depo girdi kümesi üzerinde hem Python araçları hem `thanos_pipe`
koşutlandırıldı; çıktılar `cmp` ile karşılaştırıldı.

| Çıktı | Üreten adım | Sonuç |
|---|---|---|
| `die_ep_sigs.txt` | die-ep | **BİREBİR ÖZDEŞ** (bayt) |
| `peid_master.sig` (v2 master, 7.084 imza) | merge-userdb | **GÖVDE ÖZDEŞ** (yalnız üretim-satırı: "tools/pipe/merge_userdb.cpp" yazar) |
| `master_stats.json` | merge-userdb | **BİREBİR ÖZDEŞ** |
| `hardcore_extract.json` | extract | **İÇERİK ÖZDEŞ** (`all_cmp` sırası: C++ deterministik-sıralı, Python dosya-sistemi sıralı) |
| `peid_master_v3.sig` (8.685 PE) | extract+gen-inc | **BİREBİR ÖZDEŞ** |
| `crypto_constants.sig` (185) | extract | **BİREBİR ÖZDEŞ** |
| `die_fmt_sigs.sig` (1.097 çok-biçimli) | gen-inc | **İÇERİK ÖZDEŞ** (sabit-ofset cmp sırası deterministik) |
| `importhash_tables.inc` | gen-inc | **BİREBİR ÖZDEŞ** |
| `dosx_tables.inc` | gen-inc | **BİREBİR ÖZDEŞ** |
| `web_assets.cpp` | embed-web | **GÖVDE ÖZDEŞ** (yalnız üretim-satırı) |
| 15 test varlığı (v2+HARDCORE, MT19937 dahil) | make-tests | **15/15 BİREBİR ÖZDEŞ** |

İki **kasıtlı** fark vardır ve her ikisi de üretim-satırı atfıdır (`.py` → `.cpp`
yazar; içerik değişmez). İki **belgelenmiş iyileştirme** vardır (deterministik
sıralama; `all_cmp`/`die_fmt_sigs` sabit-ofset kayıtları artık (fmt, imza, ofset)
anahtarıyla sıralı — yeniden üretim makineden bağımsız tekrarlanabilir).

Süreklilik kanıtı test paketine gömüldü: `run_tests.sh [7/7]`, `THANOS_DEV`
tanımlıysa yerleşik DB'leri C++ hattıyla yeniden üretip `cmp` ile doğrular
(3/3 bayt-özdeş — bu çalıştırmada geçirildi).

## 4. `python/thanos_ref.py` işlev eşlemesi (çekirdekte zaten mevcuttu)

| Python işlevi | C++ çekirdek karşılığı |
|---|---|
| `PACKER_SECTIONS` sözlüğü | `src/heuristics.cpp` kSectionFamilies (110+ giriş, harf-duyarsız) |
| `WHITELIST` bölüm seti | `src/heuristics.cpp` kWhitelistSections |
| `_family_for_section` / `section_family` | `src/heuristics.cpp` sectionFamily() (+ Spinel `.vmp+digit` kuralı) |
| `entropy()` | `src/entropy.cpp` shannonEntropy() (artımlı pencere + χ² ekleriyle) |
| `parse_pe()` | `src/parsers.cpp` parsePE() (T+ EP-ofseti, Rich, overlay, IAT çözümü dahil) |
| `scan()` bulgu/sev mantığı | `src/analyzer.cpp` + `src/fusion.cpp` (7 motor + ağırlıklı konsensüs) |
| `--json` çıktısı | `src/jsonw.hpp` scanResultJson() (referans tarayıcınınkinden çok daha zengin) |

Referans tarayıcı, C++ çekirdeğinin katı bir alt-kümesiydi; göçle birlikte
çapraz-doğrulama görevi `thanos_pipe jsoncheck` + test paketine devredildi.

## 5. Yeni mimari

```
                    ┌────────────────────────────────────────────┐
  95 GitHub deposu  │  thanos_pipe (TEK C++ veri hattı ikilisi)  │
  ─────────────────►│  die-ep → merge-userdb → extract → gen-inc │
  DIE/SpecAbstract  │           → embed-web → make-tests         │
                    └───────────────┬────────────────────────────┘
                                    │ imza DB'leri + .inc tabloları
                                    ▼ (bayt-özdeş doğrulanmış)
                    ┌────────────────────────────────────────────┐
                    │  thanos (ÇÖZÜMLEYİCİ — 7 motor + füzyon)    │
                    │  T T+ H H+ A N S → O · CLI/WebGUI/--json    │
                    └────────────────────────────────────────────┘
  Bağımlılık: yalnızca C++17 standart kütüphanesi (zip/inflate/JSON/regex/MT19937
  hepsi proje içinde — sıfır harici kütüphane, sıfır Python).
```

Yeni sıfır-bağımlılık bileşenler (`tools/pipe/`):
- `ziparc.hpp` — ZIP merkez-dizin okuyucu + **ham DEFLATE (RFC 1951) açıcı**
  (K-atc `rules.zip` içinden YARA kurallarını okumak için — Python `zipfile` karşılığı)
- `pjson.hpp` — sıralı-JSON yazıcı/ayrıştırıcı (`json.dumps(ensure_ascii=False,
  indent=N)` ve `json.loads` birebir; Python 3.7+ dict sıra korumasıyla)
- `pipe_util.hpp` — dosya/yol/dizin tarama, Python-uyumlu UTF-8 (replace/ignore)
  ve evrensel satır-sonu, `std::regex` sarmalayıcıları (re.search/match/
  fullmatch/findall/sub), **MT19937** (CPython random birebir)

## 6. Sıfırdan tam üretim (yeni makinede)

```bash
make thanos_pipe
THANOS_DEV=<95 depo kökü> THANOS_DIE=<taze DIE klonu> THANOS_SPEC=<SpecAbstract> \
  ./thanos_pipe all --root .     # 5 aşama: die-ep → merge → extract → gen-inc → embed-web
make                             # thanos + (çapraz-derleyici varsa) .exe'ler
bash tests/run_tests.sh          # 43/43 — süreklilik kanıtı dahil
```

Depo, saf C++ hattıyla üretilmiş imzalarla birlikte gelir; `THANOS_DEV` olmadan
da tüm tarama/analiz işlevleri çalışır.
