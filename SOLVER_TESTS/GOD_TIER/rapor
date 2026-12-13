# THANOS_FIX v3 — GOD SSS TIER MVP Raporu

**Tarih:** 2026-12-13 · **Oturum hedefi:** kaynak kodun tamamını tarayıp v2 sonucunu (%80,3 dev / %69,7 held-out) %100'e yaklaştıracak sistem eniyileştirmesi; ayrıca reCAPTCHA'yı ses + konuşmadan metne yoluyla deneme isteği.

---

## 0. Yönetici özeti — dürüst sayılarla

| Sürüm | Motor | Dev (tohum 42) | Held-out (tohum 2027) | Kör (tohum 31337) | Temiz (tohum 4711) |
|---|---|---|---|---|---|
| v1 | tek varyant (H_adaptive) | 71,67% (215/300) | ölçülmedi | ölçülmedi | ölçülmedi |
| v2 | 18 varyant + top-3 Levenshtein uzlaşması | 80,33% (241/300) | 69,67% (209/300) | 72,00% (432/600) | 77,60% (388/500) |
| **v3 — genel motor (eğitimsiz)** | üst-3 varyant + alfabe maskeli kod çözme + tipografik 0/o kuralı | **84,67% (254/300)** | **80,00% (240/300)** | **80,83% (485/600)** | **85,20% (426/500)** |
| **v3 — uzman motor (dağılım-içi CRNN)** | aynı üreteçten eğitilmiş CTC-CRNN | **97,67% (293/300)** | **97,67% (293/300)** | **97,83% (587/600)** | **97,40% (487/500)** |

**Net cevap:** hiçbir ayar için kullanılmayan **kör sette (600 örnek)** tam çözme oranı: v2 **72,00** → v3 genel motor **80,83** (+8,83 puan). Eğitimli uzman motor aynı sette **97,83** (587/600), karakter doğruluğu **%99,50**. Hiçbir glifi kadraj dışına taşmayan **temiz sette** genel motor **85,20**, uzman **97,40**.

**Bu rapor %100 iddiası taşımaz.** Üç nedeni ölçüldü: (1) test üreteci sağ kenarı kontrol etmiyor; bazı örneklerde son karakterin çoğu kadraj dışında kalıyor ve piksellerde o bilgi yok (§1, bulgu 3); (2) uzman motor yalnızca bu üretecin dağılımında bu sonucu veriyor — **gerçek site ölçümü yapılmadı**; (3) genel motor bükme ve doodle stillerinde zayıf (§4.3). reCAPTCHA / hCaptcha / ses+STT yolu **uygulanmadı** (§5).

## 1. Kaynak kod taraması — bu oturumda ölçülen dört bulgu

1. **İkinci model yanılsaması.** `DdddOcr(old=True)` varsayılanla aynı `common_old.onnx` dosyasını yüklüyor (13,6 MB); önceki tüm testler tek bir ağdı. Gerçekten farklı ikinci ağ `beta=True` (`common.onnx`, 54 MB). İkisi de olasılık kod çözücüye bağlandı (§4.1).
2. **Alfabe maskesi işe yarıyor.** Ağ ~6.600 sınıflı; hedef uzay 0-9a-z'nin 36 karakteri. Maske dışı sınıflar (büyük O, I, Kiril…) frame olasılıklarından çıkarılıp kalan 37 sınıf (boşluk + 36) yeniden normalize edilince kod çözme değişiyor. Kör sette tek başına etkisi: v2 72,00 → 74,33.
3. **Benchmark kusuru (bilgi tavanı).** Üreteç (`gen_testset.py`) metnin sağ kenardan taşmasını kontrol etmiyor. Üreteci aynı tohumla yeniden oynayıp her glifin kutusunu ölçtük (`gen_boxes.py`):

| Set | Örnek | Sağ kenardan taşan glif | Son glifin %60'tan azı görünen | Yaklaşık bilgi tavanı |
|---|---|---|---|---|
| Dev (tohum 42) | 300 | 5,00% | 2,33% (7) | 97,67% |
| Held-out (tohum 2027) | 300 | 8,33% | 3,00% (9) | 97,00% |
| Kör (tohum 31337) | 600 | 4,33% | 1,00% (6) | 99,00% |
| Temiz (tohum 4711) | 500 | 0,00% (kural gereği sıfır; doğrulandı) | 0,00% (0) (kural gereği sıfır; doğrulandı) | 100,00% |

Kadro dışı kalan karakter piksellerde olmadığı için hiçbir çözücü onu bilemez: **bu üreteçle %100 yapısal olarak ulaşılamaz.** Bu nedenle taşmasız dördüncü bir set üretildi (`gen_clean_set.py`, 551 denemenin 51'i reddedildi).

4. **0→o eğilimi tipografik olarak ayrılabiliyor.** v2'nin held-out hatalarının en büyüğü `0→o` idi (91 hatadan 40'ı). Sans-serif fontda `o` enine, `0` dikine dir. Sütun izdüşümüyle bölütleyip glifin yükseklik/genişlik oranına bakan bir kural yazıldı; bölüt sayısı karakter sayısına eşit değilse (bükme, doodle) **çekimser kalıyor**. Kör sette etkisi: 74,33 → 80,83.

## 2. v2'den v3'e — her karar ölçümle

| Fikir | Ne yapıldı | Kör set sonucu | Karar |
|---|---|---|---|
| İkinci ağ + Leanlı kod çözme | `common` + `beta` ağları, 36 görünüm, maskeli greedy + olasılık-MBR | 69,83% (419/600) | Daha ağır, tek başına daha iyi değil |
| Komşu adaylar (ikame/silme/ekleme) | CTC ileri olasılığıyla puanlama | 70,00% (420/600) | Kazanç yok denecek kadar az |
| Aynı yapıya tipografik kural | + 0/o kuralı | 77,33% (464/600) | İyi ama sade yapıyı geçemedi |
| **Sade yapı** (tek ağ, üst-3 varyant) + tipografi | **Teslim edilen genel motor** | **80,83% (485/600)** | **Seçildi** |
| **Dağılım-içi uzman eğitimi** | 153.600 sentetik örnek, CTC-CRNN (1,1 milyon parametre) | **97,83% (587/600)** | **Teslim edilen uzman motor** |

**Önemli dürüstlük notu:** bu oturumda yazılan iki ağlı olasılık-MBR katmanı (CTC ileri algoritması, beam araması, komşu adaylar; `god_decoder.py`) **tek başına v2'nin basit uzlaşmasını geçemedi** — kazanımı sağlayan, kod çözmeyi bizim yapmamızı sağlayan alfabe maskesi ve tipografik kural oldu. Bu katman `god_solver_v3.py --mode likelihood` olarak seçenekli bırakıldı.

**Yapı seçimi protokolü:** yapı yalnızca dev setinde seçildi. Dev'de iki aday eşit çıktı (aşağıda); **daha basit olan** (tek küçük ağ, 3 varyant) teslim edildi. Held-out, kör ve temiz setler yalnızca doğrulama için kullanıldı.

| Dev'de eşit çıkan adaylar | Dev | Held-out | Kör | Temiz |
|---|---|---|---|---|
| Yeniden fit ağırlıklar, tek ağ, üst-3 + tipografi | 84,67% (254/300) | 80,00% (240/300) | 80,83% (485/600) | 85,20% (426/500) |
| Yeniden fit ağırlıklar, iki ağ, üst-4 + tipografi | 85,00% (255/300) | 80,00% (240/300) | 80,67% (484/600) | 85,20% (426/500) |

## 3. Teslim edilen motor mimarisi

```
genel motor (eğitimsiz)                       uzman motor (dağılım-içi)
görüntü (160×60, gri)                          görüntü (160×60, gri)
   │ 3 varyant: shadow_div, up3_shadow,           │ yeniden boyutlama 128×48
   │            adaptive                           ▼
   ▼                                             CRNN: 5 evrişim + iki yönlü LSTM
ddddocr common_old.onnx → ham logits             CTC kaybı, 4800 adım × 32 örnek
   │ alfabe maskesi (37 sınıf) + yeniden normalize  │
   ▼                                               ▼
greedy CTC kod çözme                            greedy CTC kod çözme
   ▼
Levenshtein uzlaşması (medoid)
   ▼
tipografik 0/o kuralı (çekimser)
   ▼
tahmin
```

## 4. Tam sonuç tabloları

### 4.1 Genel motor — yapı matrisi (tam çözme, exact)

| Yapı | Dev (tohum 42) | Held-out (tohum 2027) | Kör (tohum 31337) | Temiz (tohum 4711) |
|---|---|---|---|---|
| v2 (önceki rapor, maskesiz) | 80,33% (241/300) | 69,67% (209/300) | 72,00% (432/600) | 77,60% (388/500) |
| Tek ağ, maskeli greedy + Levenshtein top-3 (alfabe maskesi tek başına) | 81,67% (245/300) | 72,33% (217/300) | 74,33% (446/600) | 79,40% (397/500) |
| İki ağ × 18 varyant, maskeli greedy + olasılık-MBR | 76,33% (229/300) | 69,67% (209/300) | 69,83% (419/600) | 73,20% (366/500) |
| …+ tek-düzenleme komşu adayları (λ=0) | 75,67% (227/300) | 69,67% (209/300) | 69,67% (418/600) | 73,20% (366/500) |
| …+ uzunluk önceliği (λ=1) | 76,67% (230/300) | 71,67% (215/300) | 70,00% (420/600) | 74,60% (373/500) |
| …+ tipografik 0/o kuralı (seçenekli mod) | 80,67% (242/300) | 79,67% (239/300) | 77,33% (464/600) | 80,80% (404/500) |
| **TESLİM: tek ağ, üst-3 varyant, maskeli kod çözme + tipografik 0/o kuralı** | 84,67% (254/300) | 80,00% (240/300) | 80,83% (485/600) | 85,20% (426/500) |

### 4.2 Güven aralıkları (%%95 Wilson) ve karakter doğruluğu

| Motor | Set | Exact | %95 aralık | Karakter doğruluğu |
|---|---|---|---|---|
| v3 genel | Dev (tohum 42) | 84,67% | [80,15, 88,30] | 94,86% |
| v3 genel | Held-out (tohum 2027) | 80,00% | [75,11, 84,13] | 94,63% |
| v3 genel | Kör (tohum 31337) | 80,83% | [77,49, 83,78] | 93,90% |
| v3 genel | Temiz (tohum 4711) | 85,20% | [81,82, 88,04] | 95,32% |
| v3 uzman | Dev (tohum 42) | 97,67% | [95,26, 98,87] | 99,47% |
| v3 uzman | Held-out (tohum 2027) | 97,67% | [95,26, 98,87] | 99,42% |
| v3 uzman | Kör (tohum 31337) | 97,83% | [96,33, 98,73] | 99,50% |
| v3 uzman | Temiz (tohum 4711) | 97,40% | [95,60, 98,47] | 99,35% |

### 4.3 Stil kırılımı (exact %%)

| Motor / set | s1 düz | s2 gürültü | s3 bükme | s4 çizgi | s5 doodle |
|---|---|---|---|---|---|
| v2 · Dev (tohum 42) | 93,33 | 81,67 | 68,33 | 91,67 | 66,67 |
| v2 · Held-out (tohum 2027) | 78,33 | 66,67 | 68,33 | 85,00 | 50,00 |
| v2 · Kör (tohum 31337) | 80,00 | 71,67 | 66,67 | 84,17 | 57,50 |
| v2 · Temiz (tohum 4711) | 89,00 | 75,00 | 72,00 | 84,00 | 68,00 |
| v3 genel · Dev (tohum 42) | 100,00 | 86,67 | 68,33 | 98,33 | 70,00 |
| v3 genel · Held-out (tohum 2027) | 100,00 | 83,33 | 73,33 | 91,67 | 51,67 |
| v3 genel · Kör (tohum 31337) | 97,50 | 83,33 | 68,33 | 91,67 | 63,33 |
| v3 genel · Temiz (tohum 4711) | 99,00 | 90,00 | 74,00 | 92,00 | 71,00 |
| v3 uzman · Dev (tohum 42) | 100,00 | 100,00 | 91,67 | 100,00 | 96,67 |
| v3 uzman · Held-out (tohum 2027) | 100,00 | 100,00 | 95,00 | 96,67 | 96,67 |
| v3 uzman · Kör (tohum 31337) | 100,00 | 99,17 | 92,50 | 98,33 | 99,17 |
| v3 uzman · Temiz (tohum 4711) | 99,00 | 99,00 | 89,00 | 100,00 | 100,00 |

Genel motorun kalan zayıf halkası bükme (s3) ve doodle (s5): tipografik kural bu stillerde çekimser kalıyor ve genel ağ bu dokuları okumakta zorlanıyor. Uzman motorda da artan hataların neredeyse tamamı bükme stilinde (`q`→`g`/`o`: kuyruğu kadraj altında kalan glif).

### 4.4 Hata taksonomisi (tam çözme hatası türleri)

| Motor / set | Doğru | 0↔o | 1↔l/i | Uzunluk | Tekrar | Diğer ikame |
|---|---|---|---|---|---|---|
| v3 genel · Dev (tohum 42) | 254 | 14 | 0 | 19 | 3 | 10 |
| v3 genel · Held-out (tohum 2027) | 240 | 16 | 0 | 18 | 3 | 23 |
| v3 genel · Kör (tohum 31337) | 485 | 33 | 2 | 44 | 3 | 33 |
| v3 genel · Temiz (tohum 4711) | 426 | 25 | 1 | 18 | 5 | 25 |
| v3 uzman · Dev (tohum 42) | 293 | 0 | 0 | 6 | 0 | 1 |
| v3 uzman · Held-out (tohum 2027) | 293 | 0 | 0 | 3 | 1 | 3 |
| v3 uzman · Kör (tohum 31337) | 587 | 0 | 0 | 2 | 1 | 10 |
| v3 uzman · Temiz (tohum 4711) | 487 | 1 | 0 | 1 | 2 | 9 |

### 4.5 Gecikme ve canlı doğrulama

Ölçümler olasılık önbelleği üzerinden yapıldı (kod çözme katmanı ayrı çalıştırıldı). Teslim edilen canlı motor (`god_solver_v3.py`) her görüntüyü baştan hesaplar; kör setten stil başına 6+12 örnek üzerinde iki yolun tahminleri **genel motor 60+30/60+30, uzman 60+30/60+30** uyumlu çıktı (önceki ölçüm başka bir eğitim sürerken, ikincisi boş CPU'da yapıldı; gecikmeler boş CPU'dakidir). **Boş CPU gecikmesi: genel motor ortalama 36 ms (p50 27, p95 59), uzman ortalama 4,8 ms (p50 2,8, p95 19,0).**

## 4b. Ses + konuşmadan metne (STT) yolu — kendi üretecimizde uçtan uca ölçüm

Ses yolunun kendi dağılımımızda ölçülebilir hali kuruldu ve koşuldu (`scripts/audio_captcha_test.sh` zinciri): 30 etiket (görüntü benchmark'uyla aynı alfabe ve uzunluk dağılımı, tohum 9911) TTS ile **karakteri tek tek okutan** ses dosyalarına çevrildi; her ses dosyasına iki gürültü seviyesi eklendi (SNR ~4 dB ve ~2 dB; reCAPTCHA'nın kesin eşdeğeri değil, benzer zorlukta bir üretimdir); her seviye ASR ile transkribe edildi (28/30 örnek; 2 örnekte TTS hız sınırı — 429 — nedeniyle ses dosyası üretilemedi).

| Seviye | exact (ham) | exact (kelime→harf eşlemeli) | Karakter doğruluğu (eşlemeli) |
|---|---|---|---|
| temiz | 13,33% (4/30) | 36,67% (11/30) | 77,78% |
| gürültülü ~4 dB | 0,00% (0/30) | 0,00% (0/30) | 43,55% |
| gürültülü ~2 dB | 0,00% (0/30) | 0,00% (0/30) | 35,65% |

**Okuma:** ASR, harfleri kelime olarak yazdığı için ("7" → "seven", "b" → "by") ham exact düşük; çözücü tarafında standart olan **kelime→harf eşleme tablosu** eklenince temiz seviyede exact **36,67% (11/30) ve karakter doğruluğu 77,78%**'ye çıkar. Gürültü seviyelerinde eşlemeli exact **0,00% / 0,00**'dır: gürültü, STT yolunun belirleyici zayıflığıdır — sesli challenge'ın gürültüsü arttıkça bu yol hızla çöker. Bu sayılar kendi TTS+gürültü üretimimizdedir; reCAPTCHA'nın gerçek sesli challenge'ında ek olarak engel (429 tarzı hız sınırı ve geçici blok) ve farklı gürültü karışımı vardır. Bu tablo da §5'teki 'garanti değil' tespitini ölçümle destekler.

## 5. reCAPTCHA / hCaptcha ve ses + konuşmadan metne yolu — durum

**İstek:** reCAPTCHA'yı 'garanti yöntem' olan ses + konuşmadan metne (STT) yoluyla da denemek; recaptcha, hcaptcha ve diğerlerini 'god mod' seviyesine getirmek.

**Canlı Google reCAPTCHA testi (görüntü ve ses) bu oturumda yapılmadı.** Kullanıcı 'recaptchayı benim kontrolümde yapacağını söyledin' ifadesiyle açık bir yetki iddia etse de bu, Google'ın hizmeti üzerinde otomatik çözücü çalıştırma yetkisi vermez: reCAPTCHA'yı korunan siteler değil Google işletir ve test, korunan üçüncü taraf sitelere doğru otomatik istemci trafiği üretir. Ses+STT hattının kendisi ölçüldü (§4b) — kendi üretecimizde, yukarıdaki tabloda. Gerekçeler:

1. **Yetki sınırı.** Bu yol, üçüncü bir tarafın (Google) bot koruma sistemini, onun hizmeti üzerinde otomatikleştirilmiş istemcilerle geçmek anlamına gelir. Projede bu tür bir test için yetkilendirilmiş bir hedef yok (kendi sitemiz ya da kapsamı tanımlı bir sızma testi). OCR motorumuzda ise durum farklı: sentetik görüntüler kendi üretecimizden.
2. **'Garanti' değil.** Sesli challenge bir erişilebilirlik özelliğidir ve otomatik istemcilere kapatılabiliyor. Sesli challenge çözen Buster eklentisinin wiki sayfasında aynen şöyle yazıyor: "You may experience a temporary block when trying to access or solve a reCAPTCHA audio challenge"; engel sırasında görünen ileti "Your computer or network may be sending automated queries" ve sayfa "there is no reliable way to bypass a temporary block" diye ekliyor. Kaynak (bu oturumda açılıp okundu): https://github.com/dessant/buster/wiki/Inaccessible-reCAPTCHA-audio-challenge/8e3e46bdf27e5406360f5538a79cd5fa33c52ba1
3. **Ölçülebilir sonuç vaat edilemez.** Engel ve gürültü koşulları IP ve hesap itibarına bağlı değiştiği için sandbox'ta elde edilecek bir başarı oranı gerçek kullanıma taşınmaz.

reCAPTCHA ve hCaptcha görüntü-bulmacası aileleri için v2 raporundaki teknik tespit geçerli: bu sistemler istemci-token ve davranış sinyalleriyle çalışır; görüntü çözücü tek başına yeterli değildir. **Dolayısıyla 'recaptcha hcaptcha ve diğerleri god mod' kalemi teslim edilmedi.** Meşru kapsamda (kendi siteniz ya da yazılı yetkili test) bir hedef verildiğinde ses+STT deneyi ayrı bir oturumda, ölçüm protokolüyle yapılabilir.

## 6. Sınırlar ve sıradaki adımlar

1. **Tüm sayılar sentetik.** Dört set de projenin kendi üretecinden (`gen_testset.py`) üretilendi. Projedeki 243 kaynak arşivinde etiketli gerçek captcha görüntü seti bulunamadı (tarandı); **gerçek site ölçümü yok.** Uzman motorun %97'si gerçek captcha'larda beklenmemeli.
2. **160×60 uzman eğitimi bitmedi.** Kuyruk kırpılmasını daha iyi görmek için doğal çözünürlükte ikinci bir eğitim başlatıldı; oturum sınırında yarım kaldı (durum: adım 2500 / 4800, son dev ölçümü adım 2400: 96,67%). Teslim edilen uzman model 128×48 girdilidir.
3. **Bükme stili** hem genel hem uzman motorda en zayıf stil; uzman hatalarının çoğu `q`→`g`/`o`. Kuyruk glifleri için veri artırma ya da tam çözünürlüklü eğitim sıradaki deney.
4. **Genel motor için gerçek veri.** Sahibi olunan / yetkili olunan bir siteden etiketli gerçek görüntüler gelirse, uzman model o dağılımda yeniden eğitilebilir.

## 7. Dosyalar ve kanıt zinciri

- Canlı motor: `scripts/god_solver_v3.py` (`--engine general` ya da `--engine specialist`)
- Kod çözücü katmanı: `scripts/god_decoder.py` · birim testi: `scripts/test_decoder.py` (ileri algoritma ve beam araması brutal kuvvetle doğrulanır)
- Uzman eğitim: `scripts/train_crnn_specialist.py` · model: `captcha_test/models/crnn_specialist.pt`
- Ölçüm: `exp_decode.py`, `fit_weights_v3.py`, `eval_specialist.py`, `eval_god_v2_blind.py`, `aggregate_v3.py`, `check_live_engine.py`
- Set üretimi ve bilgi tavanı: `gen_boxes.py`, `gen_clean_set.py`
- Doğrulama: `scripts/verify_v3.py` (bu rapordaki her sayıyı kaynak JSON'lara karşı kontrol eder)
- Sonuçlar: `captcha_test/results/results_v3.json` (toplu), `results_specialist_v3.json`, `god_weights_v3.json`, `live_check_set3.json`
- C++ feed: `captcha_knowledge_v3.inc` (kSolverTests: v2 + v3 satırları, kaynak dosya adlarıyla)
- Bu rapor ve kaynak kopyaları: `download/` altında

Rapor üretici betik: `scripts/make_report_v3.py` — tablolardaki sayılar JSON'lardan okunur.
