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
| repos streamed so far | **14,384** (1.4%) |
| — scanned fully (unique content) | 13,737 |
| — collapsed as identical forks (dedup) | 647 |
| evidence rows collected | 195,263 |
| repos carrying ≥1 signal | 10,312 |
| distinct signals observed | 70203 |
| elapsed | 24.8 h |
| current rate | 581 repos/hour |
| projected completion | ~1711 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 6349 |
| redis_cache | 3213 |
| trajectory | 3209 |
| har_replay | 3098 |
| char_rnn | 2571 |
| headless_detect | 1958 |
| freq_domain | 1915 |
| ws_transport | 1844 |
| bpe_tokenize | 1735 |
| lsb_extract | 1686 |
| mouse_biometrics | 1681 |
| attention | 1671 |
| bezier | 1503 |
| cdp_protocol | 1474 |
| slider_captcha | 1439 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1439 | slider, jigsaw, 滑块 |
| click_captcha | 922 | 点选, 文字点选, click-captcha |
| recaptcha | 882 | google.com/recaptcha, g-recaptcha, grecaptcha |
| cloudflare_turnstile | 515 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 488 | hcaptcha.com, h-captcha, hcaptcha |
| imperva | 484 | imperva, dxsecurity, r3f |
| geetest_v4 | 476 | geetest-v4, gt4 |
| akamai_bmp | 333 | _abck, bmak, akamai |
| geetest | 262 | geetest, gee-test, gt.js |
| datadome | 189 | datadome, __ddg, ddg9 |
| arkose | 151 | arkose, funcaptcha, arkoselabs |
| incapsula | 141 | incapsula, visid_incap, incap_ses |
| cloudflare_challenge | 125 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 112 | perimeterx, _pxhd, human-security |
| recaptcha_v3 | 104 | grecaptcha.execute, recaptcha/enterprise |
| altcha | 98 | altcha |
| audio_captcha | 93 | audio-captcha, 语音验证码 |
| awswaf | 82 | awswaf, aws-waf, challenge.js |
| ddddocr | 76 | ddddocr, DdddOcr |
| kasada | 62 | kasada, kpsdk, x-kpsdk-ct |
| mined_crypto_helpers | 61 | aes_encrypt, aes_decrypt, EncryptCookies |
| captcha_generator | 57 | captcha-generator, captcha/gen |
| yidun | 56 | yidun, 易盾 |
| friendly_captcha | 50 | friendlycaptcha, friendly-challenge, frc-captcha |
| yundun | 46 | yundun, 云盾 |
| chinese_ocr | 44 | 中文验证码, 汉字验证码 |
| rapidocr | 43 | rapidocr |
| rotate_captcha | 41 | rotate-captcha, 旋转验证码, rotcaptcha |
| mined_solver_class | 41 | class Solver, CaptchaSolver, def solve( |
| mined_captcha_service | 41 | CaptchaService, get_captcha, new_captcha |
| math_captcha | 40 | math-captcha, 计算验证码 |
| dingxiang | 30 | dingxiang, 顶象 |
| svg_captcha | 27 | svg-captcha, svgCaptcha |
| mtcaptcha | 25 | mtcaptcha, mtcv1 |
| mined_predictor_class | 23 | class Predictor, def predict(, inference |
| tongdun | 21 | tongdun, 同盾 |
| keycaptcha | 19 | keycaptcha |
| vaptcha | 18 | vaptcha |
| captcha_trainer | 16 | captcha-trainer |
| tr_ocr | 14 | trocr, TrOCR |
| gif_captcha | 10 | gif-captcha, gifCaptcha |
| shape_security | 8 | shapesecurity, shape-security |
| cnocr | 8 | cnocr |
| canvas_captcha | 6 | canvas-captcha |
| muggle_ocr | 5 | muggle-ocr |
| mined_tracker_biometrics | 5 | ScrollTracker, track_mouse, gesture_track |
| mined_challenge_flow | 2 | class Challenge, initChallenge, challenge_token |
| mined_solver_state | 2 | SolverParameter, SolverState, solver_config |
| mined_fingerprint_class | 2 | FingerprintEntry, fingerprintjs, device_fingerprint |

## Most signal-dense repos scanned so far

| repo | distinct signals |
|---|---|
| guojijun/ComfyUI_GJJ_Nodes | 1200 |
| phoenixthrush/AniWorld-Downloader | 620 |
| CassInfra/KubeDoor | 542 |
| hzy1522/tickflow-stock-panel | 538 |
| dengmeiluan/ticket-monitoring | 532 |
| baiye-banned/advanced-rag-qa | 522 |
| huang303513/SourceCodeResearchAndExploration | 492 |
| Second-Hand-Friends/kleinanzeigen-bot | 430 |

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

_regenerated: 2026-12-08 23:35:10 (UTC)_