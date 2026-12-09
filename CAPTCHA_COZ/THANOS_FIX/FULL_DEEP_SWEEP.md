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
| repos streamed so far | **17,987** (1.8%) |
| — scanned fully (unique content) | 17,308 |
| — collapsed as identical forks (dedup) | 649 |
| evidence rows collected | 508,541 |
| repos carrying ≥1 signal | 13,379 |
| distinct signals observed | 116091 |
| elapsed | 42.8 h |
| current rate | 420 repos/hour |
| projected completion | ~2358 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 8206 |
| redis_cache | 4395 |
| har_replay | 4338 |
| trajectory | 4149 |
| char_rnn | 3703 |
| freq_domain | 2871 |
| headless_detect | 2806 |
| bpe_tokenize | 2592 |
| ws_transport | 2581 |
| lsb_extract | 2522 |
| mouse_biometrics | 2414 |
| attention | 2393 |
| cdp_protocol | 2239 |
| bezier | 2082 |
| aes_payload | 2041 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1912 | slider, jigsaw, 滑块 |
| click_captcha | 1189 | 点选, 文字点选, click-captcha |
| recaptcha | 1136 | google.com/recaptcha, g-recaptcha, grecaptcha |
| geetest_v4 | 832 | geetest-v4, gt4 |
| imperva | 806 | imperva, dxsecurity, r3f |
| cloudflare_turnstile | 664 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 649 | hcaptcha.com, h-captcha, hcaptcha |
| akamai_bmp | 500 | _abck, bmak, akamai |
| geetest | 365 | geetest, gee-test, gt.js |
| datadome | 236 | datadome, __ddg, ddg9 |
| incapsula | 200 | incapsula, visid_incap, incap_ses |
| arkose | 198 | arkose, funcaptcha, arkoselabs |
| cloudflare_challenge | 168 | cf-challenge, __cf_chl, challenge-platform |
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
| tongdun | 22 | tongdun, 同盾 |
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

_regenerated: 2026-12-09 17:38:52 (UTC)_