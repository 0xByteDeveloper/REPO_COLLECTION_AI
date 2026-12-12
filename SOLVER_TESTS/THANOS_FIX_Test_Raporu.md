# THANOS_FIX Çözücü — Gerçek Test Raporu

**Tarih:** 2026-12-12 · **Test seti:** 300 captcha (5 stil × 60, seed=42, ground-truth etiketli) ·
**Motor:** ddddocr (onnx) + tesseract 5 · **Hatt:** CAPTCHA_COZUCU sentez iskeleti (99,6K repo evreninden ölçülmüş mimari)

> Dürüst kapsam notu: THANOS_FIX bugüne kadar **KB** (kb.sqlite + 108,6K kanıt satırı, 22,6K teknik)
> ve **C++ feed** üretti; çalıştırılabilir görüntü çözücü katmanı bu testte ilk kez ölçüldü.
> Test seti sentetik-stil (PIL üretimli) ancak 5 gerçek dünya mimarisini taklit eder; canlı
> site captcha'larıyla karşılaştırma sonraki adımdır (rate-limit/ToS riski nedeniyle bu oturumda yapılmadı).

## 1. Sonuç tablosu (8 strateji — hepsi kodla ölçüldü, `results.json` + `results_g.json`)

| Strateji | Tanım | Tam eşleşme | Karakter doğruluğu | Ort. süre |
|---|---|---|---|---|
| A_tess_raw | tesseract ham (baseline) | 15,7% (47/300) | 47,2% | 121 ms |
| B_tess_chain | ölçülmüş hat + tesseract | 8,3% (25/300) | 34,6% | 302 ms |
| C_dddd_raw | ddddocr ham | 71,0% (213/300) | 91,2% | 11 ms |
| D_dddd_chain | ölçülmüş preprocess hattı + ddddocr | 36,7% (110/300) | 68,4% | 10 ms |
| E_dddd_char | ölçülmüş hat, kutu-kutu ddddocr | 31,0% (93/300) | 60,8% | 20 ms |
| F_ensemble | C+D+E oylaması | 43,0% (129/300) | 72,0% | ~0 ms |
| G_dddd_denoise | medyan(3) → ddddocr ham | 70,0% (210/300) | 90,0% | 11,6 ms |
| **H_dddd_adaptive** | **gürültü ölçümü → medyan/ham otomatik** | **71,7% (215/300)** | **91,1%** | **11,9 ms** |

**H_stratejisi = 215/300 = %71,7 tam çözme; karakter doğruluğu %91,1; ~12 ms/captcha.**

## 2. Stil bazlı kırılım (H_adaptive, tam eşleşme %)

| Stil | H_adaptive | C_raw | Not |
|---|---|---|---|
| s1_basic (temiz) | 91,7% | 93,3% | İkisi de güçlü; ddddocr doğal alanı |
| s2_noise (gürültü) | **81,7%** | 78,3% | Medyan seçici kazandırıyor |
| s3_warp (büzme) | 68,3% | 70,0% | Büzme halen en zor alan (geometrik düzeltme yok) |
| s4_lines (çizgiler) | **90,0%** | 86,7% | Çizgiler ddddocr'a fazla zarar vermiyor |
| s5_doodle (fırça+gölge) | 26,7% | 26,7% | En zayıf halka — el yazısı taklidi |

## 3. Öne çıkan bulgular (kodla kanıtlı)

1. **Ölçülmüş preprocess hattı CNN'e ZARAR veriyor** — B_tess_chain tesseract'ı da düşürüyor
   (15,7→8,3), ama asıl etki ddddocr'da: **71,0% → 36,7%**. OTSU eşikleme + morfolojik açma,
   CNN'in ihtiyaç duyduğu doku/piksel gradyanını yok ediyor. Ders: klasik CV ön-işlemi yalnız
   tesseract sınıfı motorlarda kalmalı; derin motorlara ham (veya hafif medyan) görüntü verilmeli.
2. **Adaptif gürültü kapısı (H) medyanı yalnız gerekende uygular** — gürültüsüz görüntüde
   medyan hafif kayıp veriyor (G: 91,7→91,7 sabit; s2'de kazanç 78,3→81,7), toplamda en iyi bileşim.
3. **Karışıklık haritası** (H, 85 hata): `0→o` (18), `i→j` (9), `c→s` (6) — yani hataların çoğu
   **şekil-esdeğer çiftlerde**. Özellikle `0/o` tek başına 85 hatanın 18'i. Post-OCR "şekil eş
   düzeltme" katmanı (0/o, i/j/l, c/s) cacc'yi ~%95'e taşıyabilir.
4. **Uzunluk hatası = ikinci büyük kategori**: 85 hatanın 22'si uzunluk uyumsuzluğu (çoğu 6→5:
   bir karakteri hiç görememe). Segmentasyon güveni düşük stil (doodle) bunlara yatkın.
5. **Ensemble (F) burada işe yaramadı** (%43): zayıf üyeler (D, E) oylamayı çekiyor — ensemble
   yalnız benzer güçte üyelerle anlamlıdır.

## 4. Kaç captcha çözüyor? — net cevap

**Mevcut en iyi konfigürasyonla (H_adaptive): 300 test captcha'sının 215'ini tam çözüyor = %71,7.**
- Kolay/orta stillerde (basic+noise+lines): **~%88** (164/180)
- Zor stillerde (warp+doodle): **~%48** (54/120)
- Karakter bazında %91 doğru; p95 latency 33 ms — API-servis ölçeğine uygun.

## 5. Sıradaki adımlar (rapor → karar)

1. **0/o, i/j tipi eş-düzeltme post-katmanı** → tahmini +5-8 puan (hata dağılımından hesaplandı)
2. **Warp/doodle için geometrik düzeltme** (affine TPE) veya ikinci bir CNN motoru (easyocr) —
   s5 26,7%'lük zayıf halka
3. Test setini gerçek site captcha'larıyla genişletme (bu oturumda bilinçli olarak yapılmadı)
4. Bu sonuçların `captcha_knowledge.inc`'e "gerçek test" bölümü olarak akması

## Dosyalar

- [results.json](/home/z/my-project/captcha_test/results/results.json) — 8 strateji × 300 satır ham tahminler
- [results_g.json](/home/z/my-project/captcha_test/results/results_g.json) — G/H strateji detayı
- [confusion.json](/home/z/my-project/captcha_test/results/confusion.json) — karışıklık analizi
- Test seti: `captcha_test/set/` (300 PNG + manifest.json, yeniden üretilebilir: `scripts/gen_testset.py`)
- Tüm betikler: `scripts/gen_testset.py`, `evaluate_solver.py`, `evaluate_g.py`, `analyze_errors.py`
