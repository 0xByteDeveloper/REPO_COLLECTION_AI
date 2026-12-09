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
| repos streamed so far | **16,381** (1.6%) |
| — scanned fully (unique content) | 15,702 |
| — collapsed as identical forks (dedup) | 649 |
| evidence rows collected | 319,103 |
| repos carrying ≥1 signal | 11,845 |
| distinct signals observed | 89980 |
| elapsed | 28.2 h |
| current rate | 581 repos/hour |
| projected completion | ~1707 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 7233 |
| redis_cache | 3770 |
| har_replay | 3671 |
| trajectory | 3652 |
| char_rnn | 3125 |
| headless_detect | 2366 |
| freq_domain | 2356 |
| ws_transport | 2189 |
| bpe_tokenize | 2139 |
| lsb_extract | 2076 |
| attention | 2011 |
| mouse_biometrics | 2006 |
| cdp_protocol | 1811 |
| bezier | 1747 |
| aes_payload | 1694 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1666 | slider, jigsaw, 滑块 |
| click_captcha | 1047 | 点选, 文字点选, click-captcha |
| recaptcha | 1017 | google.com/recaptcha, g-recaptcha, grecaptcha |
| geetest_v4 | 635 | geetest-v4, gt4 |
| imperva | 625 | imperva, dxsecurity, r3f |
| cloudflare_turnstile | 589 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 569 | hcaptcha.com, h-captcha, hcaptcha |
| akamai_bmp | 416 | _abck, bmak, akamai |
| geetest | 302 | geetest, gee-test, gt.js |
| datadome | 212 | datadome, __ddg, ddg9 |
| arkose | 172 | arkose, funcaptcha, arkoselabs |
| incapsula | 171 | incapsula, visid_incap, incap_ses |
| cloudflare_challenge | 142 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 138 | perimeterx, _pxhd, human-security |
| recaptcha_v3 | 118 | grecaptcha.execute, recaptcha/enterprise |
| altcha | 117 | altcha |
| audio_captcha | 106 | audio-captcha, 语音验证码 |
| awswaf | 97 | awswaf, aws-waf, challenge.js |
| ddddocr | 92 | ddddocr, DdddOcr |
| captcha_generator | 74 | captcha-generator, captcha/gen |
| kasada | 73 | kasada, kpsdk, x-kpsdk-ct |
| yidun | 69 | yidun, 易盾 |
| mined_crypto_helpers | 69 | aes_encrypt, aes_decrypt, EncryptCookies |
| yundun | 62 | yundun, 云盾 |
| friendly_captcha | 58 | friendlycaptcha, friendly-challenge, frc-captcha |
| chinese_ocr | 56 | 中文验证码, 汉字验证码 |
| mined_solver_class | 52 | class Solver, CaptchaSolver, def solve( |
| rapidocr | 47 | rapidocr |
| math_captcha | 46 | math-captcha, 计算验证码 |
| mined_captcha_service | 45 | CaptchaService, get_captcha, new_captcha |
| rotate_captcha | 43 | rotate-captcha, 旋转验证码, rotcaptcha |
| dingxiang | 33 | dingxiang, 顶象 |
| svg_captcha | 32 | svg-captcha, svgCaptcha |
| mined_predictor_class | 30 | class Predictor, def predict(, inference |
| mtcaptcha | 28 | mtcaptcha, mtcv1 |
| keycaptcha | 22 | keycaptcha |
| tongdun | 22 | tongdun, 同盾 |
| captcha_trainer | 22 | captcha-trainer |
| vaptcha | 19 | vaptcha |
| tr_ocr | 16 | trocr, TrOCR |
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
| Imbuedhush/Incapsula-Bypass | 2678 |
| DevinoSolutions/stealth-chrome-devtools-mcp | 2390 |
| AI1379/nahida-bot | 2136 |
| lss5270/vue-form-making-h5 | 2092 |
| hw-native-sys/PTOAS | 1938 |
| morteerror404/BibliaDoPentestBR | 1756 |
| kyxiaxiang/redcode | 1740 |
| Gowaru/gowaru-nuvio-providers | 1682 |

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

_regenerated: 2026-12-09 03:00:45 (UTC)_