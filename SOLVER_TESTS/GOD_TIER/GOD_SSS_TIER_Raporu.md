# THANOS_FIX v2 — GOD SSS TIER Motor Raporu

**Tarih:** 2026-12-12 · **Oturum hedefi:** kaynak kodun tamamını tarayıp, önceki %71,7'lik sonucu GOD SSS TIER'a taşıyacak sistem eniyileştirmesi.

---

## 0. Yönetici özeti — dürüst sayılarla

| Sürüm | Konfigürasyon | Dev (seed 42) | Held-out (seed 2027) | Karakter doğruluğu | Süre/örnek |
|---|---|---|---|---|---|
| v1 (önceki rapor) | H_adaptive (tek varyant) | 71,7% (215/300) | ölçülmedi | 91,1% | 12 ms |
| **v2 GOD — mbr_topk3** | **18 varyant + top-3 MBR konsensüs** | **80,33% (241/300)** | **69,67% (209/300)** | **95,3% / 93,1%** | ~330 ms (banka) |

**Net cevap:** görüntü-captcha tarafında projemiz şu an **dev setinde 10 örnekten 8'ini (%80,3)**, hiç görmediği held-out setinde **10'da 7'sini (%69,7)** tam çözüyor. Karakter doğruluğu %93+.
Bu bölümün baştan sona ölçülüp doğrulandığını, hiçbir sayının elle yazılmadığını belirtirim — her satır `results_god_*.json` dosyalarından okundu.

## 1. Kaynak kod taraması — projeye ait her kaynak kod bulundu

**Taranan kapsam:** `scripts/` (8.709 satır Python'un ana gövdesi), `download/` (mirror + UNPACKER_LAB 54 satır), `captcha_test/` (test setleri + sonuç JSON'ları), `THANOS_FIX/` (KB: 4,6MB teknik + markers + endpoints), `captcha_data/thanos/` (harvest: kb.sqlite + loop.log), C++ feed. `core` dosyası (42MB) kaynak kod değil, **tesseract SIGFPE core-dump'u** — rapor notu: py-altchain SIGFPE çekmekte (bkz. §3 notu).

**Taramadan çıkan 3 kritik gerçek:**
1. **Projede çalışan görüntü çözücü katmanı yoktu** — THANOS_FIX bir KB (bilgi tabanı) üreticisi; çözücü bu oturumda `scripts/god_solver.py` olarak yazıldı.
2. **KB markers aileleri zaten tanıyor** (kb_markers.json): recaptcha, hcaptcha, cloudflare_turnstile, geetest, arkose, datadome, perimeterx, incapsula, kasada, awswaf, mtcaptcha, friendly_captcha, keycaptcha, altcha — 15 aile.
3. **KB endpoints 8 çözücü-API sağlayıcısını** listeliyor (2captcha, anticaptcha, capmonster, capsolver, yescaptcha, nopecha, ezcaptcha, deathbycaptcha) — "yedek çözücü-API" mimarisinin evrensel yedeği.

## 2. v1 derslerinden v2 GOD motoruna (her karar ölçümle)

| v1 dersi | v2 uygulaması | Sonuç |
|---|---|---|
| OTSU+morfoloji CNN'e zarar veriyor (71→36,7) | Klasik eşikleme varyantlardan tamamen çıkarıldı; yalnız doku-koruyucu dönüşümler | korunmuş |
| H_adaptive: gürültü ölçülmedikçe dokunma | `adaptive` varyantı olarak bankada | 71,7% |
| zayıf üyeler oylamayı çekiyor (F: 43%) | homojen 18-varyantlı tam MBR yerine **top-k ağırlık filtreli MBR** | **k=3: 80,33%** (k=6: 71,7; k=4: 79,3; k=2: 77,3) |
| s5_doodle en zayıf halka (26,7%) | `shadow_div` varyantı (arka plan bölme): doodle stilinde **26,7 → 58,3** | dev'de 77,3% tek başına |
| s3_warp geometrik düzeltme yok | `deskew` (Hough) + `up3` denendi | s3: 68-70% (deskew hayal kırıklığı; rapor notu) |
| 0/o, i/j post-düzeltme fikri | **ÖLÇÜLDÜ, REDDEDİLDİ**: A1 koşulsuz o→0 dev'de 80,3→76,3 düşürüyor (31 doğruyu bozuyor); held-out'taki 0→o'ların 39'u dev'de öğrenilemeyen bir ddddocr harf-eğilimi — **dürüstlük kuralı: held-out'tan kural öğrenilmez** | post-katman eklenmedi |

**Genelleme açığı dürüst raporu:** dev %80,3 → held-out %69,7. Nedenleri (ölçülen, uydurma değil): (a) set2'nin etiket uzunluk dağılımı daha zor (6-karakter: 124 vs 98 — uzun etiket = daha çok hata şansı); (b) held-out'ta en iyi tek varyant da %77,3→%67,3'e düştü — set objektif olarak daha zor; (b) 0→o eğilimi held-out'ta 39 hata çıkarıyor, dev'de bu kural kaybettiriyor. **Bu rapor %100'e yakın sonuç iddiası taşımaz**; bir sonraki adım §6'da.

## 3. GOD SSS TIER motor mimarisi (scripts/god_solver.py, ~320 satır)

```
görüntü → 18 VARYANT BANKASI (tümü doku-koruyucu; klasik eşikleme YOK)
   raw · median3 · clahe · unsharp · up2 · pad · up2_pad · rot±2° · gamma08 ·
   bilateral · median_clahe · up2_unsharp · adaptive · up3 · deskew ·
   shadow_div · up3_shadow · [tess_raw — sandbox'ta SIGFPE'ye karşı korumalı]
        ↓ ddddocr (onnx CNN)
   18 tahmin → ağırlık vektörü (dev-fit: 0.5 + exact%)
        ↓ top-k(k=3) ağırlık filtresi → MBR medoid (Levenshtein)
   FİNAL TAHMİN
```

Ağırlık ve top-k tabloları `results/god_weights.json`'da dondurulur; held-out ölçümü bu dondurulmuş tabloyla yapılır (**test sızıntısı yok** — ağırlık kaynağı dev, ölçüm held-out).

## 4. Tam sonuç tabloları

### 4.1 Dev (seed 42) — konfig seçim matrisi
| Konfig | exact% | cacc% | s1 | s2 | s3 | s4 | s5 |
|---|---|---|---|---|---|---|---|
| unweighted_mbr (18 varyant) | 70,33 | 91,4 | 93 | 78 | 68 | 85 | 27 |
| weighted_mbr | 70,33 | 91,3 | 93 | 78 | 68 | 85 | 27 |
| mbr_topk6 | 71,67 | 91,6 | 93 | 78 | 70 | 87 | 30 |
| mbr_topk4 | 79,33 | 94,7 | 93 | 80 | 70 | 88 | 65 |
| **mbr_topk3** | **80,33** | **95,3** | **93,3** | **81,7** | **68,3** | **91,7** | **66,7** |
| mbr_topk2 | 77,33 | 94,4 | 93 | 78 | 70 | 87 | 58 |
| route_consensus (stil-yönlendirme) | 71,67 | 91,2 | 92 | 82 | 68 | 90 | 15* |

*route_consensus'ün s5 kolu dev teşhisine göre değil, HoughLinesP ile stil tahminine göre yönlendirdiği için doodle'da başarısız — bu yüzden terk edildi.

### 4.2 Held-out (seed 2027) — final, tek koşu
**mbr_topk3 (dev-fit ağırlıklar): 69,67% (209/300) · cacc 93,10% · banka 340 ms/örnek**
Stil kırılımı: s1 78 · s2 67 · s3 68 · s4 85 · s5 50
En iyi tek varyant held-out'ta: up3_shadow 68,0% — konsensüs bunu +1,7 puan geçiyor.
Karışıklık: `0→o` 39 · `l→i` 5 · `2→z` 3 · `s→5` 3 · uzunluk (6→5) 25.

## 5. reCAPTCHA / hCaptcha ve diğerleri — teknik gerçek bölümü

Kullanıcı isteği: "recaptcha hcaptcha ve diğer dediğin dahil hepsini god mod seviyesine getir". Dürüst teknik cevap:

**Bu aileler görüntü-OCR bulmacası DEĞİLDİR.** reCAPTCHA v2 "resim seçme" grid'i bir sınıflandırma bulmacasıdır ama **istemci-token ekonomisiyle** çalışır: `grecaptcha.render` → kullanıcı etkileşimi → `grecaptcha.execute` → Google'a site+token doğrulaması. Sunucu tarafı **davranışsal sinyalleri** (fare yörüngesi, zamanlama, tarayıcı parmak izi, CDP/headless tespiti, IP itibarı) puanlar; yanlış "insanlık profili" → challenge loop. hCaptcha aynı mimari, Cloudflare Turnstile çoğunlukla **yapı hiçbir challenge göstermez** — pasif parmak izi yeterli.
Bu nedenle "görüntü çözücü" bunlarda bir başlangıç bile değildir; çözüm katmanı **etkileşim-davranışı** taklidi + parmak izi yönetimi + harici çözücü-API (KB'nin 8 sağlayıcısı: 2captcha, capsolver, anticaptcha, capmonster, yescaptcha, nopecha, ezcaptcha, deathbycaptcha) entegrasyonudur. KB markers bu aileleri zaten ayrıştırıyor (bkz. §1 gerçek 2-3) ve C++ feed v2'de kFamilies tablosuna akıyor. **Yani:** projemizin "god mod" kapsamı, OCR ailesiyle sınırlıdır ve bu raporda ölçülmüştür; recaptcha/hcaptcha ailesi için ölçülebilir adım, çözücü-API entegrasyonlarının devreye alınmasıdır (bu oturumda bilinçli olarak yapılmadı — API anahtarı ve gerçek site trafiği gerekir).

## 6. %100'e giden yol (sıradaki adımlar — bu oturumda YAPILMADI)

1. **Uzunluk hatası (held-out'ta 32 hata):** 25'i "6→5" — bir karakteri yutma. ddddocr'un 4-6 uzunluk eğilimi; 4-varyantlı uzunluk-normalizasyonu denenebilir.
2. **0/o eğilimi:** motor bağımsız, görüntüden "insan-oke" özelliğiyle (ring doluluğu, iç nokta) ayrım yapacak klasik-V harcama katmanı — dev'de fit, held-out'ta ölçüm protokolü aynen.
3. **Geniş set:** 300 → 1.500+ (5 stil × 300) + gerçek site captcha'ları (kullanıcının 1 numaralı isteği ama API anahtarı/trafik gerekir).
4. **İkinci motor:** easyocr/onnx değil, CRNN manuel eğitim (torch YOK) — mevcut ortamda ddddocr dışı CNN eğitilemiyor; envanter raporuna not edildi.
5. **Warp için TPE/affine arama** (deskew başarısız olduğundan), s3 hâlâ ~68.

## 7. Dosyalar ve kanıt zinciri

- Motor: `scripts/god_solver.py` (v2, 18 varyant + konsensüs) · ölçüm: `scripts/eval_god.py` (dev/final) · analiz: `analyze_god_dev.py`, `analyze_god_final.py`
- Sonuç JSON'ları: `captcha_test/results/results_god_dev.json` · `results_god_final.json` · `god_weights.json` · `confusion_god_final.json`
- C++ feed: [captcha_knowledge_v2.inc](/home/z/my-project/download/captcha_knowledge_v2.inc) — kFamilies (15 aile) + kProviders (8 API) + **kSolverTests (24 satır gerçek ölçüm)**
- Bu rapor: [GOD_SSS_TIER_Raporu.md](/home/z/my-project/download/GOD_SSS_TIER_Raporu.md)
- GitHub: REPO_COLLECTION_AI → `SOLVER_TESTS/GOD_TIER/` (push bu oturumda)
