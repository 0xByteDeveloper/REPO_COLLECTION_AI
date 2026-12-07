# THANOS_FIX 🫱⚡

**Universal CAPTCHA Detector + Solver — the Gauntlet of the 1,008,272-repo universe.**

THANOS_FIX distills the algorithms, techniques and countermeasures found across
**1,008,272 captcha-related GitHub repositories** (the CAPTCHA_COZ census) into
one Python framework. It detects what a challenge is, then solves it — in the
browser or over raw requests.

```
    ┌────────────────────────  THANOS_FIX  ────────────────────────┐
    │                                                              │
    │  detect/   what is this captcha? (html / response / image)   │
    │  solve/    text · math · slider · rotate · click · audio     │
    │            PoW (AWS WAF, ALTCHA) · widgets                   │
    │  browser/  stealth Playwright (patchright/camoufox-ready)    │
    │  transport/  browserless: TLS impersonation + header hygiene │
    │  providers/  2captcha · anticaptcha · capmonster · yescaptcha│
    │  server/   FastAPI microservice      cli.py  one-command tool│
    │                                                              │
    └──────────────────────────────────────────────────────────────┘
```

## Install

```bash
pip install -r requirements.txt        # core: pillow, numpy, opencv, ddddocr
python -m pytest tests/ -q             # 31/31 synthetic challenges pass
```

Optional tiers (each unlocks more of the gauntlet):

```bash
pip install curl_cffi                  # browserless TLS impersonation
pip install playwright && playwright install chromium   # widget solving
pip install patchright                 # hardened playwright (turnstile)
pip install SpeechRecognition          # audio challenges
```

## Quick start — library

```python
from thanos_fix import solve
from thanos_fix.detect import detect_html

# 1) detect a page
r = detect_html('<div class="cf-turnstile" data-sitekey="0x4AAA"></div>')
# -> kind=turnstile, evidence={'sitekey': '0x4AAA'}

# 2) solve an image captcha (auto-detected family)
result = solve(image=open("captcha.png", "rb").read())
result.solution.text        # 'k7Rp2'

# 3) slider: background + piece
result = solve(image=(bg_bytes, piece_bytes))
result.solution.distance    # 143 (px to drag)

# 4) AWS WAF proof-of-work
result = solve(challenge={"challenge_type": "proof_of_work_2.29",
                          "challenge_input": "...", "checksum": "...",
                          "difficulty": "17"})

# 5) turnstile widget via stealth browser
result = solve(sitekey="0x4AAA...", url="https://target.site/page")
result.solution.token       # cf-turnstile-response value
```

## Quick start — CLI

```bash
python -m thanos_fix detect  --html page.html
python -m thanos_fix solve   --image captcha.png --kind math
python -m thanos_fix slider  --bg bg.png --piece piece.png --trajectory
python -m thanos_fix rotate  --image rot.png
python -m thanos_fix pow     --json '{"challenge_input":"...","checksum":"...","difficulty":"17"}'
python -m thanos_fix altcha  --challenge <base64>
python -m thanos_fix turnstile --sitekey 0x4AAA --url https://site/page
python -m thanos_fix serve   --port 8666
```

## Quick start — HTTP service

```bash
python -m thanos_fix serve
curl -X POST localhost:8666/solve -d '{"image_b64":"...","kind":"text"}'
curl -X POST localhost:8666/slider -d '{"bg_b64":"...","piece_b64":"...","trajectory":true}'
```

## Supported families

| Family | Detector | Local solver | Browser | Provider fallback |
|---|---|---|---|---|
| Text (OCR) | ✅ | ✅ ddddocr ONNX → tesseract | — | ✅ |
| Math (arithmetic) | ✅ | ✅ OCR + eval | — | ✅ |
| Slider / jigsaw | ✅ | ✅ template/edge/absdiff/gradient | ✅ human trajectory | — |
| Rotation | ✅ | ✅ CV upright-search + RotNet hook | ✅ | — |
| Click (点选) | ✅ | ✅ det model + OCR + order match | ✅ | — |
| reCAPTCHA v2/v3 | ✅ | audio STT path | partial | ✅ |
| hCaptcha | ✅ | — | partial | ✅ |
| Cloudflare Turnstile | ✅ | — | ✅ wrapper-page harvest | ✅ |
| GeeTest | ✅ | ✅ (slider/rotate/click cores) | — | — |
| FunCaptcha / Arkose | ✅ | — | — | ✅ |
| AWS WAF | ✅ | ✅ sha256 + scrypt PoW | — | — |
| ALTCHA | ✅ | ✅ hashcash exact-match | — | — |
| DataDome / PerimeterX / Kasada / Incapsula | ✅ | — | ✅ stealth + fingerprint | ✅ |
| Generic image endpoints | ✅ | ✅ | — | ✅ |

## Architecture notes (what came from where)

Every module documents its lineage. Highlights:

- **`solve/ocr_engine.py`** — ddddocr (sml2h3/ddddocr, 15.0k★): ONNX char OCR
  + object detection, the single most-depended captcha engine in the corpus.
- **`solve/slider.py`** — ddddocr `slide_match`/`slide_comparison` (template,
  Canny-edge, absdiff+morphology) + tzg-nz/SliderCaptchaOcr (dark-flat-run and
  Sobel column-energy gap detection) + kangleyao/slider-captcha-lab
  (human-like drag trajectories with overshoot).
- **`solve/rotation.py`** — lumina37/rotate-captcha-crack RotNet head
  (ResNet50, angle bins, circular-smoothed argmax) + a pure-CV upright
  detector (brightness asymmetry + FFT stripe energy) distilled from
  ycq0125/rotate_captcha.
- **`solve/click.py`** — MgArcher/Text_select_captcha + 81NewArk/AntiCAP:
  detection boxes → per-target OCR → order matching (Siamese similarity
  ready via ONNX metadata mean/std).
- **`solve/pow_solver.py`** — xKiian/awswaf (sha256 leading-zero-bits nonce,
  scrypt variant, AES-GCM challenge response) + altcha-org/altcha-lib-py
  (hashcash: hash(salt+n) == challenge).
- **`solve/audio.py`** — ecthros/uncaptcha2 + sarperavci/GoogleRecaptchaBypass:
  Google Web Speech → PocketSphinx fallback, word→digit mapping.
- **`browser/stealth.py`** — Theyka/Turnstile-Solver (route-fulfill wrapper
  page + patchright/camoufox), puppeteer-extra-stealth evasion JS
  (webdriver, chrome.runtime, plugins, WebGL vendor).
- **`transport/http_stealth.py`** — curl_cffi TLS impersonation (the #1
  browserless technique in the corpus, 4.6k+ cloudflare-bypass repos) +
  hardened client-hint headers + retry ladder.
- **`providers/services.py`** — unified createTask/getTaskResult client for
  the 20k+-repo paid-API ecosystem (2captcha, anticaptcha, capmonster,
  yescaptcha).

## Testing

```bash
python -m pytest tests/ -v
```

31 synthetic challenges (generated with the same visual construction real
sites use): OCR text, math expressions, 3 slider strategies × accuracies,
5 rotation angles, AWS WAF PoW, ALTCHA hashcash, click-order parsing, audio
digit mapping, 9 detector signatures, gauntlet end-to-end, CLI.

## Legal & ethics

THANOS_FIX is a research framework. Captchas exist to protect systems from
abuse; solving them may violate the ToS of target sites and, in some
jurisdictions, computer-misuse law. Use it on systems you own or have
written authorization to test.

## License

MIT
