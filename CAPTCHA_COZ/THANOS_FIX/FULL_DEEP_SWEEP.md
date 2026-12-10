# GOD MOD SSS TIER — FULL DEEP SWEEP (live document)

> **This file is regenerated from live sweep data.** The deep sweep
> streams **every** repo in the 1,008,272-repo universe:
> tarball -> in-memory line scan -> signal evidence -> knowledge base.
> The sweep is continuous: state, fingerprints and the KB persist, so it
> resumes exactly where it stopped. Numbers below are real, not claims.

## Sweep status

| metric | value |
|---|---|
| universe | **1,008,272 repos** |
| repos streamed so far | **0** (0.0%) |
| — scanned fully (unique content) | 0 |
| — collapsed as identical forks (dedup) | 0 |
| evidence rows collected | 510,096 |
| repos carrying ≥1 signal | 13,392 |
| distinct signals observed | 116387 |
| elapsed | 0.0 h |
| current rate | 0 repos/hour |
| projected completion | ~0 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 8218 |
| redis_cache | 4401 |
| har_replay | 4345 |
| trajectory | 4156 |
| char_rnn | 3712 |
| freq_domain | 2878 |
| headless_detect | 2812 |
| bpe_tokenize | 2597 |
| ws_transport | 2586 |
| lsb_extract | 2528 |
| mouse_biometrics | 2418 |
| attention | 2397 |
| cdp_protocol | 2247 |
| bezier | 2088 |
| aes_payload | 2046 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1914 | slider, jigsaw, 滑块 |
| click_captcha | 1190 | 点选, 文字点选, click-captcha |
| recaptcha | 1136 | google.com/recaptcha, g-recaptcha, grecaptcha |
| geetest_v4 | 836 | geetest-v4, gt4 |
| imperva | 808 | imperva, dxsecurity, r3f |
| cloudflare_turnstile | 665 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 650 | hcaptcha.com, h-captcha, hcaptcha |
| akamai_bmp | 500 | _abck, bmak, akamai |
| geetest | 366 | geetest, gee-test, gt.js |
| datadome | 236 | datadome, __ddg, ddg9 |
| incapsula | 200 | incapsula, visid_incap, incap_ses |
| arkose | 198 | arkose, funcaptcha, arkoselabs |
| cloudflare_challenge | 169 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 153 | perimeterx, _pxhd, human-security |
| recaptcha_v3 | 134 | grecaptcha.execute, recaptcha/enterprise |
| altcha | 133 | altcha |
| audio_captcha | 123 | audio-captcha, 语音验证码 |
| ddddocr | 119 | ddddocr, DdddOcr |
| awswaf | 107 | awswaf, aws-waf, challenge.js |
| yidun | 84 | yidun, 易盾 |
| kasada | 82 | kasada, kpsdk, x-kpsdk-ct |
| captcha_generator | 82 | captcha-generator, captcha/gen |
| mined_crypto_helpers | 81 | aes_encrypt, aes_decrypt, EncryptCookies |
| yundun | 76 | yundun, 云盾 |
| mined_solver_class | 64 | class Solver, CaptchaSolver, def solve( |
| friendly_captcha | 63 | friendlycaptcha, friendly-challenge, frc-captcha |
| chinese_ocr | 61 | 中文验证码, 汉字验证码 |
| rapidocr | 57 | rapidocr |
| mined_captcha_service | 54 | CaptchaService, get_captcha, new_captcha |
| math_captcha | 53 | math-captcha, 计算验证码 |
| rotate_captcha | 46 | rotate-captcha, 旋转验证码, rotcaptcha |
| dingxiang | 39 | dingxiang, 顶象 |
| svg_captcha | 38 | svg-captcha, svgCaptcha |
| mined_predictor_class | 36 | class Predictor, def predict(, inference |
| mtcaptcha | 29 | mtcaptcha, mtcv1 |
| keycaptcha | 24 | keycaptcha |
| tongdun | 23 | tongdun, 同盾 |
| captcha_trainer | 22 | captcha-trainer |
| tr_ocr | 21 | trocr, TrOCR |
| vaptcha | 19 | vaptcha |
| gif_captcha | 13 | gif-captcha, gifCaptcha |
| cnocr | 12 | cnocr |
| shape_security | 8 | shapesecurity, shape-security |
| canvas_captcha | 8 | canvas-captcha |
| mined_tracker_biometrics | 6 | ScrollTracker, track_mouse, gesture_track |
| muggle_ocr | 5 | muggle-ocr |
| mined_solver_state | 4 | SolverParameter, SolverState, solver_config |
| mined_challenge_flow | 2 | class Challenge, initChallenge, challenge_token |
| mined_fingerprint_class | 2 | FingerprintEntry, fingerprintjs, device_fingerprint |

## Most signal-dense repos scanned so far

| repo | distinct signals |
|---|---|
| helloall1900/Stars | 16000 |
| suoten/PyGBSentry | 3976 |
| stevenli91748/JAVA-Architecture | 3000 |
| Imbuedhush/Incapsula-Bypass | 2678 |
| aarock1234/unicap | 2675 |
| DevinoSolutions/stealth-chrome-devtools-mcp | 2390 |
| AI1379/nahida-bot | 2136 |
| 2951461586/GPT-Register-Tool | 2128 |

## What the KB powers

```python
from thanos_fix.detect import detect_html_kb   # evidence-ranked detection
from thanos_fix import kb                       # KB introspection
from thanos_fix.cli import main                 # python -m thanos_fix kb
```

Every KB entry carries `evidence_repos` — the number of universe repos
where the signal was actually observed — and `example_repos`, the live
witnesses. The detector prefers high-evidence markers; zero-evidence
entries are held back until the sweep proves them.

_regenerated: 2026-12-10 01:40:44 (UTC)_