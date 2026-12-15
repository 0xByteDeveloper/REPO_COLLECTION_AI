# GOD_MERGE — GOD_TIER × recaptcha-merge

İki projenin tek sunucuda + Chrome eklentisinde birleşimi:

```
http://127.0.0.1:8765/          → kontrol paneli (durum, motorlar, çözüm sayıları)
ws://127.0.0.1:8765/ws/ext      → Chrome eklentisi otomatik bağlanır
```

| Taraf | Motorlar |
|---|---|
| **Görüntü-captcha** (GOD_TIER v3) | `general` — ddddocr + üst-3 varyant + Levenshtein uzlaşması + tipografik 0/o (kör sette **%80,8**, eğitimsiz) · `specialist` — CRNN uzman (aynı üreteçte **%97,8**) |
| **reCAPTCHA v2 ses** (recaptcha-merge) | 4 STT fallback zinciri: `google → faster_whisper → openai_whisper → vosk` |

## Bu birleşimde ne var?

```
god_merge/
├── god_server.py            # 8765: panel + ws/ext + /solve + /solve_image + /solve_page
├── stt_engines.py           # recaptcha-merge'in 4 motorlu ses katmanı
├── scripts/                 # GOD_TIER v3 kaynak kodu (god_solver_v3, decoder, eğitim/eval)
├── captcha_test/
│   ├── results/god_weights_v3.json   # dev-fit ağırlıklar (donmuş)
│   ├── models/crnn_specialist.pt     # uzman CRNN kontrol noktası
│   └── set/                          # test seti (300 örnek, 5 stil) + manifest
├── chrome_extension/        # MV3 eklenti v1.1: ses + görüntü çözme
└── requirements.txt
```

## Kurulum

```bash
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
pip install torch --index-url https://download.pytorch.org/whl/cpu  # specialist için

python3 god_server.py
# → http://127.0.0.1:8765/  (panel)
# → ws://127.0.0.1:8765/ws/ext (eklenti ucu)
```

**Sürüm pini:** `av==14.2.0` (yeni `av` sürümleri faster-whisper'ı kırıyor).

## Chrome eklentisi

`chrome://extensions` → Geliştirici modu → Paketlenmemiş yükle →
`chrome_extension/`. Eklenti `ws://127.0.0.1:8765/ws/ext`'e otomatik
bağlanır (koptuğunda 3 sn'de retry; MV3 alarm ile canlı). Popup'ta iki
butun: **"Bu sekmede çöz (reCAPTCHA ses)"** ve **"Görüntü captcha'yı çöz
(GOD v3)"** — ikincisi sayfadaki ilk `<img>` captcha'yı canvas → PNG b64
yapıp sunucuya yollar, `pred` döner.

## Eklenti protokolü (ws /ws/ext, JSON)

```
eklenti → sunucu
  {"type":"hello","ext":"...","version":"1.1"}
  {"type":"image_b64","png_b64":"...","engine":"general|specialist"}
  {"type":"audio_b64","mp3_b64":"...","language":"en"}

sunucu → eklenti
  {"type":"hello_ack","engines":{"audio":[...],"image":[...]}}
  {"type":"image_solution","pred":"zv9ci","engine":"general","ms":37}
  {"type":"transcript","text":"...","normalized":"...","engine":"google"}
  {"type":"error","detail":"...","stage":"..."}
```

## HTTP API

| Uç | Ne |
|---|---|
| `GET /health` | durum: ses + görüntü motorları, çözüm sayıları |
| `POST /solve` | `{"mp3_b64"}` → ses transkripti (4 motorlu fallback) |
| `POST /solve_image` | `{"png_b64","engine"}` → `{"pred","ms"}` |
| `POST /solve_page` | `{"url","proxy"}` → reCAPTCHA otonom sürüş (Playwright; WARP `socks5://127.0.0.1:1080` önerilir) |

## Ölçülmüş doğrulama (bu birleşimde, canlı)

| Test | Sonuç |
|---|---|
| `/solve_image` general, gerçek set PNG | `zv9ci` — etiketle aynı, 37 ms |
| `/solve_image` specialist | `zv9ci` — aynı, 1104 ms (model ilk yükte) |
| WS `image_b64` → `image_solution` | 29 ms |
| WS/HTTP ses, gerçek Google MP3 | `too many qualities`, google motoru, ~900 ms |
| WS `hello`/`ping` | `hello_ack` (audio+image motor listesi) / `pong` |
| Mini isabet (5 stil × 5 örnek) | GEN %92 (37 ms/örnek ort) · UZM %100 (4 ms) |

GOD_TIER'ın kendi ölçümleri (v3 raporu): genel motor kör sette
%80,83; uzman %97,83; karakter doğruluğu %99,5. Raporlar:
`GOD_SSS_TIER_Raporu.md` (v2) ve `rapor` (v3).

## reCAPTCHA ses tarafının IP gerçekleri

* Headless tarayıcı = anında `doscaptcha` duvarı; görünür mod + Xvfb gerekir.
* Sandbox/veri-merkezi IP'sinde ses challenge açılmaz; **WARP** (Cloudflare,
  `hosting=false` çıkış) ile geçer — `warp_vpn.py serve 1080`.
* MP3'ü Python `requests` ile değil **tarayıcı-içi fetch(credentials)** ile
  al (daoischain tekniği; Python tarafı 0 bayt döndürüyor).
* WARP handshake rate-limit'li: tüneli sık yeniden başlatmayın (~5 dk).

## Sorumluluk

Araştırma/test amaçlı birleşik açık kaynak çözücülerdir. reCAPTCHA
Google'ın, test setleri GOD_TIER projesinin hizmet koşullarına tabidir.
Spam/otomatik kayıt gibi kötüye kullanım için değildir.
