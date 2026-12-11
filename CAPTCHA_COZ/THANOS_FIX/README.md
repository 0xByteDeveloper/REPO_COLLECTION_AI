# THANOS_FIX 🫱⚡

**Universal CAPTCHA Detector + Solver — GOD MOD SSS TIER, the Gauntlet of the 1,008,272-repo universe.**

> **v1.1.0** — expanded after a second analysis pass over **1,750 downloaded repos**
> (1,650 tarballs + 100 clones, 8-category / 120-signature line-by-line scan).
> 37 gap techniques integrated: fingerprint spoof suite, bezier human input,
> proxy rotation, DoH, WS challenge channels, SSIM/ORB/Hough slider refinements,
> icon histogram matching, custom CRNN/CTC models, vosk/whisper audio, RSA/RC4/
> protobuf/JWT crypto kit, 4 new providers, cookie-marker wall detection.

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


## v1.1 additions (from the 1,750-repo deep scan)

| Area | New capability | Corpus evidence |
|---|---|---|
| `browser/stealth.py` | canvas-noise, AudioContext, font-measure, screen spoofs; bezier `human_move`/`human_drag`, WPM-typed `human_type`, shadow-DOM piercing (`find_in_shadow_roots`) | fingerprint_spoof 210 repos, mouse_bezier 77, iframe_shadow_dom 77 |
| `transport/http_stealth.py` | `ProxyPool` (rotation+cooldown), Retry-After-aware ladder, `resolve_doh`, `ws_challenge_channel` | proxy_rotation 197, rate_limit_dodge 345, websocket 96 |
| `solve/slider.py` | `refine_with_ssim` (dual-mode max/min), `gap_from_orb` (feature matching), `gap_from_hough` (line detection) | ssim 6, orb 1, hough 2 repos |
| `solve/click.py` | `match_icons_by_histogram` + `solve_icon_click` (HSV histogram icon ranking) | color_histogram 18 repos |
| `solve/ocr_engine.py` | `CustomOnnxOcr` — CRNN/CTC ONNX hook with charset metadata (captcha_trainer exports) | char_embedding 355, crnn_ctc 17 |
| `solve/audio.py` | `transcribe_vosk`, `transcribe_whisper`, `transcribe_any`, ffmpeg `download_challenge_audio` | audio_download 152 repos |
| `solve/crypto_kit.py` | RSA PKCS1 (arkose BDA), RC4, unverified JWT decode, msgpack, hand-rolled protobuf | rsa 37, rc4 30, jwt 19, msgpack 12, pb 21 |
| `providers/services.py` | CapSolver, EzCaptcha, NopeCHA, DeathByCaptcha | 85/13/18/36 repos |
| `detect/detector.py` | `detect_cookies` — cookie-marker wall detection (datadome/px/incapsula/cf/kasada/awswaf) | cookie_marker 128 repos |


## v2.0.0 — GOD MOD SSS TIER (continuous 1M deep sweep)

The deep sweep streams **every repo in the 1,008,272-repo universe**:
tarball -> in-memory line scan (no disk writes) -> signal evidence ->
live knowledge base. Identical forks collapse via content fingerprints;
the sweep state persists and resumes exactly where it stopped.

**What it adds:**

| Piece | What it does |
|---|---|
| `thanos_fix/kb/` | The distilled knowledge base: `kb_markers.json` (per-family detection markers **with corpus evidence counts**), `kb_techniques.json` (signal -> implementation mapping), `kb_endpoints.json` (provider endpoints), `kb_stats.json` (live sweep stats) |
| `detect.detect_html_kb` | KB-boosted detection: static rule battery first, then evidence-ranked KB markers; high-evidence families override weak static guesses, zero-evidence entries are held back |
| `python -m thanos_fix kb` | Inspect the KB: `--top N` (families by evidence), `--family X`, `--technique Y` |
| `FULL_DEEP_SWEEP.md` | Live proof document regenerated from real sweep data — repos streamed, dedup ratio, evidence rows, top signals, per-family evidence |

Every KB entry carries `evidence_repos` (how many universe repos actually
contain the signal) and `example_repos` (live witnesses). The sweep is
continuous — the KB keeps growing as more of the universe is streamed.

```python
from thanos_fix.detect import detect_html_kb
r = detect_html_kb(html)          # evidence-ranked family detection

from thanos_fix import kb
kb.family_evidence("slider_captcha")   # -> repo count from the sweep
kb.techniques_for("solve.slider")      # -> all slider techniques known
```

## Testing

```bash
python -m pytest tests/ -v
```

66 synthetic challenges + KB/dedup/priority unit tests (generated with the same visual construction real
sites use): OCR text, math expressions, 4 slider strategies + SSIM/ORB/Hough
refinements, 5 rotation angles, AWS WAF PoW, ALTCHA hashcash, click-order +
icon-histogram matching, audio digit mapping + backend ladder, 15 detector
signatures (HTML/response/cookies), crypto roundtrips (RC4/JWT/protobuf/RSA),
proxy rotation, bezier paths, gauntlet end-to-end, CLI.

## Legal & ethics

THANOS_FIX is a research framework. Captchas exist to protect systems from
abuse; solving them may violate the ToS of target sites and, in some
jurisdictions, computer-misuse law. Use it on systems you own or have
written authorization to test.

## 100K-analysis merge (2026-12-11)

`analysis_100k/` carries the measured evidence of the HARDCORE_EAT
100,000-repo census (99,642 live · 2.04 G lines · 87.9 GB code · 0 API
points): architecture distribution (preprocess 44% → segmentation 29% →
OCR chain), OCR engine ranking (onnx 2,193 > tesseract 896 > dddd 190),
top-repo leaderboard, a 712-line algorithm catalog and 131 attributed
solver snippets (119 Python + 12 JS). Deep dive: `analysis_100k/MERGE_100K.md`.
The remaining 869K-repo sweep is running; results land in `analysis_869k/`.

## License

MIT
