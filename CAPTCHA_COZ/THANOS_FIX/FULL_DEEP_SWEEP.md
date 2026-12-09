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
| repos streamed so far | **16,984** (1.7%) |
| — scanned fully (unique content) | 16,305 |
| — collapsed as identical forks (dedup) | 649 |
| evidence rows collected | 394,719 |
| repos carrying ≥1 signal | 12,393 |
| distinct signals observed | 97802 |
| elapsed | 39.1 h |
| current rate | 434 repos/hour |
| projected completion | ~2285 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 7572 |
| redis_cache | 3977 |
| har_replay | 3884 |
| trajectory | 3805 |
| char_rnn | 3319 |
| freq_domain | 2517 |
| headless_detect | 2496 |
| ws_transport | 2313 |
| bpe_tokenize | 2284 |
| lsb_extract | 2213 |
| attention | 2126 |
| mouse_biometrics | 2122 |
| cdp_protocol | 1945 |
| bezier | 1849 |
| aes_payload | 1807 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1757 | slider, jigsaw, 滑块 |
| click_captcha | 1096 | 点选, 文字点选, click-captcha |
| recaptcha | 1058 | google.com/recaptcha, g-recaptcha, grecaptcha |
| geetest_v4 | 702 | geetest-v4, gt4 |
| imperva | 668 | imperva, dxsecurity, r3f |
| cloudflare_turnstile | 612 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 594 | hcaptcha.com, h-captcha, hcaptcha |
| akamai_bmp | 444 | _abck, bmak, akamai |
| geetest | 324 | geetest, gee-test, gt.js |
| datadome | 219 | datadome, __ddg, ddg9 |
| arkose | 178 | arkose, funcaptcha, arkoselabs |
| incapsula | 178 | incapsula, visid_incap, incap_ses |
| cloudflare_challenge | 150 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 142 | perimeterx, _pxhd, human-security |
| recaptcha_v3 | 126 | grecaptcha.execute, recaptcha/enterprise |
| altcha | 122 | altcha |
| audio_captcha | 107 | audio-captcha, 语音验证码 |
| ddddocr | 104 | ddddocr, DdddOcr |
| awswaf | 101 | awswaf, aws-waf, challenge.js |
| captcha_generator | 78 | captcha-generator, captcha/gen |
| kasada | 77 | kasada, kpsdk, x-kpsdk-ct |
| yidun | 74 | yidun, 易盾 |
| mined_crypto_helpers | 73 | aes_encrypt, aes_decrypt, EncryptCookies |
| yundun | 68 | yundun, 云盾 |
| friendly_captcha | 60 | friendlycaptcha, friendly-challenge, frc-captcha |
| chinese_ocr | 57 | 中文验证码, 汉字验证码 |
| mined_solver_class | 56 | class Solver, CaptchaSolver, def solve( |
| rapidocr | 52 | rapidocr |
| math_captcha | 50 | math-captcha, 计算验证码 |
| mined_captcha_service | 48 | CaptchaService, get_captcha, new_captcha |
| rotate_captcha | 44 | rotate-captcha, 旋转验证码, rotcaptcha |
| svg_captcha | 36 | svg-captcha, svgCaptcha |
| dingxiang | 35 | dingxiang, 顶象 |
| mined_predictor_class | 33 | class Predictor, def predict(, inference |
| mtcaptcha | 28 | mtcaptcha, mtcv1 |
| keycaptcha | 22 | keycaptcha |
| tongdun | 22 | tongdun, 同盾 |
| captcha_trainer | 22 | captcha-trainer |
| vaptcha | 19 | vaptcha |
| tr_ocr | 18 | trocr, TrOCR |
| gif_captcha | 12 | gif-captcha, gifCaptcha |
| cnocr | 9 | cnocr |
| shape_security | 8 | shapesecurity, shape-security |
| canvas_captcha | 6 | canvas-captcha |
| muggle_ocr | 5 | muggle-ocr |
| mined_tracker_biometrics | 5 | ScrollTracker, track_mouse, gesture_track |
| mined_solver_state | 4 | SolverParameter, SolverState, solver_config |
| mined_challenge_flow | 2 | class Challenge, initChallenge, challenge_token |
| mined_fingerprint_class | 2 | FingerprintEntry, fingerprintjs, device_fingerprint |

## Most signal-dense repos scanned so far

| repo | distinct signals |
|---|---|
| helloall1900/Stars | 16000 |
| stevenli91748/JAVA-Architecture | 3000 |
| Imbuedhush/Incapsula-Bypass | 2678 |
| DevinoSolutions/stealth-chrome-devtools-mcp | 2390 |
| AI1379/nahida-bot | 2136 |
| lss5270/vue-form-making-h5 | 2092 |
| Ludong418/BERT-NER-TENSOR-SERVING | 2072 |
| hw-native-sys/PTOAS | 1938 |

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

_regenerated: 2026-12-09 13:58:09 (UTC)_