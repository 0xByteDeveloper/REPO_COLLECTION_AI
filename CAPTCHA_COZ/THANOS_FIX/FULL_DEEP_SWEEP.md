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
| repos streamed so far | **17,712** (1.8%) |
| — scanned fully (unique content) | 17,033 |
| — collapsed as identical forks (dedup) | 649 |
| evidence rows collected | 452,607 |
| repos carrying ≥1 signal | 13,045 |
| distinct signals observed | 104856 |
| elapsed | 41.0 h |
| current rate | 432 repos/hour |
| projected completion | ~2293 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 7957 |
| redis_cache | 4231 |
| har_replay | 4135 |
| trajectory | 4004 |
| char_rnn | 3544 |
| freq_domain | 2716 |
| headless_detect | 2683 |
| ws_transport | 2461 |
| bpe_tokenize | 2451 |
| lsb_extract | 2383 |
| mouse_biometrics | 2292 |
| attention | 2272 |
| cdp_protocol | 2096 |
| bezier | 1982 |
| aes_payload | 1937 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1861 | slider, jigsaw, 滑块 |
| click_captcha | 1157 | 点选, 文字点选, click-captcha |
| recaptcha | 1105 | google.com/recaptcha, g-recaptcha, grecaptcha |
| geetest_v4 | 777 | geetest-v4, gt4 |
| imperva | 739 | imperva, dxsecurity, r3f |
| cloudflare_turnstile | 648 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 630 | hcaptcha.com, h-captcha, hcaptcha |
| akamai_bmp | 472 | _abck, bmak, akamai |
| geetest | 354 | geetest, gee-test, gt.js |
| datadome | 230 | datadome, __ddg, ddg9 |
| incapsula | 192 | incapsula, visid_incap, incap_ses |
| arkose | 187 | arkose, funcaptcha, arkoselabs |
| cloudflare_challenge | 160 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 149 | perimeterx, _pxhd, human-security |
| recaptcha_v3 | 132 | grecaptcha.execute, recaptcha/enterprise |
| altcha | 129 | altcha |
| audio_captcha | 119 | audio-captcha, 语音验证码 |
| ddddocr | 113 | ddddocr, DdddOcr |
| awswaf | 105 | awswaf, aws-waf, challenge.js |
| captcha_generator | 82 | captcha-generator, captcha/gen |
| yidun | 80 | yidun, 易盾 |
| mined_crypto_helpers | 80 | aes_encrypt, aes_decrypt, EncryptCookies |
| kasada | 79 | kasada, kpsdk, x-kpsdk-ct |
| yundun | 72 | yundun, 云盾 |
| friendly_captcha | 62 | friendlycaptcha, friendly-challenge, frc-captcha |
| mined_solver_class | 62 | class Solver, CaptchaSolver, def solve( |
| chinese_ocr | 59 | 中文验证码, 汉字验证码 |
| rapidocr | 53 | rapidocr |
| math_captcha | 52 | math-captcha, 计算验证码 |
| mined_captcha_service | 51 | CaptchaService, get_captcha, new_captcha |
| rotate_captcha | 45 | rotate-captcha, 旋转验证码, rotcaptcha |
| dingxiang | 38 | dingxiang, 顶象 |
| svg_captcha | 38 | svg-captcha, svgCaptcha |
| mined_predictor_class | 35 | class Predictor, def predict(, inference |
| mtcaptcha | 29 | mtcaptcha, mtcv1 |
| keycaptcha | 24 | keycaptcha |
| tongdun | 22 | tongdun, 同盾 |
| captcha_trainer | 22 | captcha-trainer |
| vaptcha | 19 | vaptcha |
| tr_ocr | 19 | trocr, TrOCR |
| gif_captcha | 13 | gif-captcha, gifCaptcha |
| cnocr | 10 | cnocr |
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
| stevenli91748/JAVA-Architecture | 3000 |
| Imbuedhush/Incapsula-Bypass | 2678 |
| aarock1234/unicap | 2675 |
| DevinoSolutions/stealth-chrome-devtools-mcp | 2390 |
| AI1379/nahida-bot | 2136 |
| lss5270/vue-form-making-h5 | 2092 |
| Ludong418/BERT-NER-TENSOR-SERVING | 2072 |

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

_regenerated: 2026-12-09 15:49:39 (UTC)_