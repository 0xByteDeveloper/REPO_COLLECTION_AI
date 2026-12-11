# MERGE_100K — HARDCORE_EAT 100.000 repo sayımı THANOS_FIX'e birleşti

> **Ne oldu:** GithubEater MOD-14 (`gh_hardcore.py`), CAPTCHA_COZ'un 969.053
> repoluk evreninden 100.000'ini seçti, HEPSİNİ indirdi (codeload, 0 API
> puanı) ve kaynak kodlarını satır satır analiz etti. Bu klasör, o sayımın
> ölçülmüş kanıtlarını THANOS_FIX'e taşır. Kalan 869.053 repo'nun koşusu
> başlatıldı (2026-12-11, ETA ~20 saat) — bitince `analysis_869k/` olarak
> eklenecek.

## Kanıt tablosu (100.000 repo, canlı koşu — 2026-12-10)

| Metrik | Ölçüm |
|---|---|
| Süre | ~2 saat (2 çekirdek / 4 GB sandbox) |
| Hız | 14,2 repo/sn · 289.485 satır/sn · 42,8 MB/sn sürekli |
| Analiz | 2.041.315.836 satır · 87,9 GB kod · 9,36M kod dosyası |
| İndirme | 298,8 GB tarball · 0 API puanı (codeload kanalı) |
| Başarı | %99,6 canlı (99.642) · 358 ölü · 0 hata |
| Çıktı | 25.961 snippet · 30 teknik × repo matrisi |

## THANOS_FIX + 100K sayımı = derinlik × genişlik

| | THANOS_FIX v1.1.0 (derin tarama) | analysis_100k (geniş sayım) |
|---|---|---|
| Evren | 1.750 repo (1.650 tarball + 100 clone) | 99.642 canlı repo (100K örneklem) |
| Yöntem | 8 kategori / 120 imza satır-satır okuma | 30 teknik literal taraması (SIMD str.count) |
| Ürün | ÇALIŞAN framework (detect/solve/browser/transport) | ÖLÇÜLMÜŞ dağılım + katalog + 131 hasat kodu |
| Kanıt | kb.sqlite (536.179 kanıt satırı) | hardcore_report.json + technique_matrix.tsv |

İkisi birbirini tamamlar: framework'ün 37 boşluk tekniği derin taramadan
geldi; 100K sayımı ise hangi yöntemin evrende GERÇEKTEN yaygın olduğunu
ölçerek öncelik sırasını verir.

## Entegrasyon noktaları (ölçüm → kararı)

1. **Varsayılan OCR motoru sırası:** onnx 2.193 repo > tesseract 896 >
   dddd 190 → `solve/` zincirinde onnx önceliği ölçüyle desteklendi.
2. **Baskın mimari kanıtlandı:** preprocess %44,1 → seg_chars %29,4 →
   b64_blob %32,4 → ml_train %29,1 (repo yüzdesi) — preprocess→segment→
   OCR zinciri evrenin gerçek sırası, tercihi değil.
3. **Top repo referansları** (`top_repos.tsv`, puan sırasıyla):
   hudalilsabrina/cf-solver-audio 868,6 · valerok/scrapper-tool 574,4 ·
   lisll/drama-dossier 552,4 — `harvest/` içindeki 131 kod bunlardan
   geldi, kaynak atıfı yorum satırında.
4. **Harvest → solve/ köprüsü:** `harvest/top_snippets_captcha.py`
   (119 Python) + `top_snippets_captcha_js.txt` (12 JS) hazır kaldırılabilir
   gerçek çözücü kodları; her biri repo atıflı.

## Dosya haritası

| Dosya | İçerik |
|---|---|
| `ALGORITMA_KATALOGU.md` | 712 satırlık yöntem kataloğu (30 teknik, top repo'lar, en iyi kodlar) |
| `harvest/top_snippets_captcha.py` | 119 atıflı gerçek çözücü kodu (Python) |
| `harvest/top_snippets_captcha_js.txt` | 12 atıflı kod (JS) |
| `technique_matrix.tsv` | 30 teknik × (dosya vuruşu / repo sayısı) matrisi |
| `top_repos.tsv` | 1.000 repo puan sıralaması |
| `hardcore_report.json` | Ham kanıt: satır/kod bayt/dosya/teknik sayaçları |
| `CAPTCHA_COZUCU_skeleton/` | Ölçüme göre üretilmiş çalışır iskelet (preprocess→segment→OCR) |

**Üretim zinciri:** `gh_hardcore.py -o results/hardcore_captcha
--sample 100000 --workers 24` (tek komut) → AI_TOOLS/GithubEater v1.7.0.
Tekrar üretim protokolü: AI_TOOLS/GithubEater/SUPERMOD.md.
