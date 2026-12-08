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
| repos streamed so far | **14,827** (1.5%) |
| — scanned fully (unique content) | 14,180 |
| — collapsed as identical forks (dedup) | 647 |
| evidence rows collected | 208,494 |
| repos carrying ≥1 signal | 10,592 |
| distinct signals observed | 72627 |
| elapsed | 25.1 h |
| current rate | 590 repos/hour |
| projected completion | ~1684 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 6507 |
| redis_cache | 3303 |
| trajectory | 3289 |
| har_replay | 3200 |
| char_rnn | 2669 |
| headless_detect | 2033 |
| freq_domain | 1997 |
| ws_transport | 1905 |
| bpe_tokenize | 1804 |
| lsb_extract | 1748 |
| mouse_biometrics | 1745 |
| attention | 1731 |
| bezier | 1544 |
| cdp_protocol | 1532 |
| slider_captcha | 1481 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1480 | slider, jigsaw, 滑块 |
| click_captcha | 940 | 点选, 文字点选, click-captcha |
| recaptcha | 910 | google.com/recaptcha, g-recaptcha, grecaptcha |
| cloudflare_turnstile | 530 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| imperva | 509 | imperva, dxsecurity, r3f |
| hcaptcha | 505 | hcaptcha.com, h-captcha, hcaptcha |
| geetest_v4 | 505 | geetest-v4, gt4 |
| akamai_bmp | 344 | _abck, bmak, akamai |
| geetest | 272 | geetest, gee-test, gt.js |
| datadome | 193 | datadome, __ddg, ddg9 |
| arkose | 156 | arkose, funcaptcha, arkoselabs |
| incapsula | 146 | incapsula, visid_incap, incap_ses |
| cloudflare_challenge | 126 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 115 | perimeterx, _pxhd, human-security |
| recaptcha_v3 | 106 | grecaptcha.execute, recaptcha/enterprise |
| altcha | 102 | altcha |
| audio_captcha | 95 | audio-captcha, 语音验证码 |
| awswaf | 83 | awswaf, aws-waf, challenge.js |
| ddddocr | 78 | ddddocr, DdddOcr |
| kasada | 63 | kasada, kpsdk, x-kpsdk-ct |
| mined_crypto_helpers | 63 | aes_encrypt, aes_decrypt, EncryptCookies |
| captcha_generator | 61 | captcha-generator, captcha/gen |
| yidun | 58 | yidun, 易盾 |
| friendly_captcha | 50 | friendlycaptcha, friendly-challenge, frc-captcha |
| yundun | 50 | yundun, 云盾 |
| chinese_ocr | 46 | 中文验证码, 汉字验证码 |
| mined_solver_class | 45 | class Solver, CaptchaSolver, def solve( |
| rapidocr | 44 | rapidocr |
| mined_captcha_service | 42 | CaptchaService, get_captcha, new_captcha |
| rotate_captcha | 41 | rotate-captcha, 旋转验证码, rotcaptcha |
| math_captcha | 40 | math-captcha, 计算验证码 |
| dingxiang | 30 | dingxiang, 顶象 |
| svg_captcha | 29 | svg-captcha, svgCaptcha |
| mtcaptcha | 25 | mtcaptcha, mtcv1 |
| mined_predictor_class | 24 | class Predictor, def predict(, inference |
| keycaptcha | 21 | keycaptcha |
| tongdun | 21 | tongdun, 同盾 |
| vaptcha | 18 | vaptcha |
| captcha_trainer | 17 | captcha-trainer |
| tr_ocr | 14 | trocr, TrOCR |
| gif_captcha | 12 | gif-captcha, gifCaptcha |
| shape_security | 8 | shapesecurity, shape-security |
| cnocr | 8 | cnocr |
| canvas_captcha | 6 | canvas-captcha |
| muggle_ocr | 5 | muggle-ocr |
| mined_tracker_biometrics | 5 | ScrollTracker, track_mouse, gesture_track |
| mined_solver_state | 3 | SolverParameter, SolverState, solver_config |
| mined_challenge_flow | 2 | class Challenge, initChallenge, challenge_token |
| mined_fingerprint_class | 2 | FingerprintEntry, fingerprintjs, device_fingerprint |

## Most signal-dense repos scanned so far

| repo | distinct signals |
|---|---|
| guojijun/ComfyUI_GJJ_Nodes | 1200 |
| Lumonote/lumo-trade | 1066 |
| stupid-boy-me/teach_all | 678 |
| phoenixthrush/AniWorld-Downloader | 620 |
| CassInfra/KubeDoor | 542 |
| hzy1522/tickflow-stock-panel | 538 |
| dengmeiluan/ticket-monitoring | 532 |
| baiye-banned/advanced-rag-qa | 522 |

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

_regenerated: 2026-12-08 23:57:27 (UTC)_