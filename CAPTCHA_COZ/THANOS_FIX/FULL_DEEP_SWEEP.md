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
| repos streamed so far | **6,433** (0.6%) |
| — scanned fully (unique content) | 5,818 |
| — collapsed as identical forks (dedup) | 615 |
| evidence rows collected | 55,304 |
| repos carrying ≥1 signal | 3,321 |
| distinct signals observed | 11631 |
| elapsed | 12.3 h |
| current rate | 525 repos/hour |
| projected completion | ~1909 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 2339 |
| trajectory | 1235 |
| bezier | 636 |
| redis_cache | 549 |
| har_replay | 503 |
| pow_sha256 | 484 |
| slider_captcha | 472 |
| char_rnn | 404 |
| opencv | 398 |
| proto_encode | 372 |
| tls_impersonate | 347 |
| ws_transport | 319 |
| click_captcha | 315 |
| freq_domain | 312 |
| headless_detect | 312 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 472 | slider, jigsaw, 滑块 |
| click_captcha | 315 | 点选, 文字点选, click-captcha |
| recaptcha | 264 | google.com/recaptcha, g-recaptcha, grecaptcha |
| cloudflare_turnstile | 171 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 154 | hcaptcha.com, h-captcha, hcaptcha |
| imperva | 89 | imperva, dxsecurity, r3f |
| geetest | 77 | geetest, gee-test, gt.js |
| geetest_v4 | 64 | geetest-v4, gt4 |
| akamai_bmp | 54 | _abck, bmak, akamai |
| datadome | 46 | datadome, __ddg, ddg9 |
| incapsula | 44 | incapsula, visid_incap, incap_ses |
| arkose | 41 | arkose, funcaptcha, arkoselabs |
| altcha | 33 | altcha |
| audio_captcha | 27 | audio-captcha, 语音验证码 |
| perimeterx | 25 | perimeterx, _pxhd, human-security |
| ddddocr | 22 | ddddocr, DdddOcr |
| cloudflare_challenge | 18 | cf-challenge, __cf_chl, challenge-platform |
| awswaf | 17 | awswaf, aws-waf, challenge.js |
| recaptcha_v3 | 17 | grecaptcha.execute, recaptcha/enterprise |
| math_captcha | 12 | math-captcha, 计算验证码 |
| friendly_captcha | 11 | friendlycaptcha, friendly-challenge, frc-captcha |
| kasada | 10 | kasada, kpsdk, x-kpsdk-ct |
| rotate_captcha | 10 | rotate-captcha, 旋转验证码, rotcaptcha |
| chinese_ocr | 9 | 中文验证码, 汉字验证码 |
| captcha_generator | 7 | captcha-generator, captcha/gen |
| rapidocr | 7 | rapidocr |
| yidun | 6 | yidun, 易盾 |
| mtcaptcha | 5 | mtcaptcha, mtcv1 |
| yundun | 5 | yundun, 云盾 |
| vaptcha | 5 | vaptcha |
| dingxiang | 4 | dingxiang, 顶象 |
| gif_captcha | 4 | gif-captcha, gifCaptcha |
| tr_ocr | 4 | trocr, TrOCR |
| captcha_trainer | 4 | captcha-trainer |
| keycaptcha | 3 | keycaptcha |
| tongdun | 3 | tongdun, 同盾 |
| shape_security | 2 | shapesecurity, shape-security |
| svg_captcha | 1 | svg-captcha, svgCaptcha |
| canvas_captcha | 0 | canvas-captcha |
| muggle_ocr | 0 | muggle-ocr |
| cnocr | 0 | cnocr |

## Most signal-dense repos scanned so far

| repo | distinct signals |
|---|---|
| phoenixthrush/AniWorld-Downloader | 620 |
| CassInfra/KubeDoor | 542 |
| hzy1522/tickflow-stock-panel | 538 |
| dengmeiluan/ticket-monitoring | 532 |
| huang303513/SourceCodeResearchAndExploration | 492 |
| Second-Hand-Friends/kleinanzeigen-bot | 430 |
| menglimi/astrbot_plugin_private_companion | 418 |
| cxapython/mybackup-IT | 382 |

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

_regenerated: 2026-12-08 11:04:54 (UTC)_