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
| repos streamed so far | **15,870** (1.6%) |
| — scanned fully (unique content) | 15,221 |
| — collapsed as identical forks (dedup) | 649 |
| evidence rows collected | 280,455 |
| repos carrying ≥1 signal | 11,491 |
| distinct signals observed | 84479 |
| elapsed | 26.6 h |
| current rate | 598 repos/hour |
| projected completion | ~1660 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 7030 |
| redis_cache | 3640 |
| trajectory | 3563 |
| har_replay | 3539 |
| char_rnn | 2996 |
| headless_detect | 2270 |
| freq_domain | 2256 |
| ws_transport | 2118 |
| bpe_tokenize | 2045 |
| lsb_extract | 1985 |
| mouse_biometrics | 1924 |
| attention | 1918 |
| cdp_protocol | 1731 |
| bezier | 1680 |
| aes_payload | 1620 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1613 | slider, jigsaw, 滑块 |
| click_captcha | 1016 | 点选, 文字点选, click-captcha |
| recaptcha | 980 | google.com/recaptcha, g-recaptcha, grecaptcha |
| geetest_v4 | 593 | geetest-v4, gt4 |
| imperva | 585 | imperva, dxsecurity, r3f |
| cloudflare_turnstile | 571 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 550 | hcaptcha.com, h-captcha, hcaptcha |
| akamai_bmp | 391 | _abck, bmak, akamai |
| geetest | 295 | geetest, gee-test, gt.js |
| datadome | 206 | datadome, __ddg, ddg9 |
| arkose | 167 | arkose, funcaptcha, arkoselabs |
| incapsula | 164 | incapsula, visid_incap, incap_ses |
| cloudflare_challenge | 138 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 129 | perimeterx, _pxhd, human-security |
| recaptcha_v3 | 114 | grecaptcha.execute, recaptcha/enterprise |
| altcha | 111 | altcha |
| audio_captcha | 102 | audio-captcha, 语音验证码 |
| awswaf | 94 | awswaf, aws-waf, challenge.js |
| ddddocr | 88 | ddddocr, DdddOcr |
| kasada | 72 | kasada, kpsdk, x-kpsdk-ct |
| captcha_generator | 69 | captcha-generator, captcha/gen |
| mined_crypto_helpers | 68 | aes_encrypt, aes_decrypt, EncryptCookies |
| yidun | 63 | yidun, 易盾 |
| friendly_captcha | 55 | friendlycaptcha, friendly-challenge, frc-captcha |
| yundun | 55 | yundun, 云盾 |
| chinese_ocr | 51 | 中文验证码, 汉字验证码 |
| mined_solver_class | 49 | class Solver, CaptchaSolver, def solve( |
| rapidocr | 45 | rapidocr |
| math_captcha | 45 | math-captcha, 计算验证码 |
| mined_captcha_service | 45 | CaptchaService, get_captcha, new_captcha |
| rotate_captcha | 43 | rotate-captcha, 旋转验证码, rotcaptcha |
| dingxiang | 32 | dingxiang, 顶象 |
| svg_captcha | 32 | svg-captcha, svgCaptcha |
| mtcaptcha | 28 | mtcaptcha, mtcv1 |
| mined_predictor_class | 28 | class Predictor, def predict(, inference |
| keycaptcha | 22 | keycaptcha |
| tongdun | 22 | tongdun, 同盾 |
| captcha_trainer | 20 | captcha-trainer |
| vaptcha | 19 | vaptcha |
| tr_ocr | 15 | trocr, TrOCR |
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
| hw-native-sys/PTOAS | 1938 |
| morteerror404/BibliaDoPentestBR | 1756 |
| kyxiaxiang/redcode | 1740 |
| bluesky-ryan/snowstorm_car | 1543 |
| 1021256354/zlgopen-awtk | 1452 |
| SuperiorChuo/gopherforge | 1206 |
| Averyy/wafer | 1202 |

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

_regenerated: 2026-12-09 01:22:35 (UTC)_