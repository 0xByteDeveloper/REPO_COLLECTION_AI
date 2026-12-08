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
| repos streamed so far | **8,906** (0.9%) |
| — scanned fully (unique content) | 8,280 |
| — collapsed as identical forks (dedup) | 626 |
| evidence rows collected | 101,194 |
| repos carrying ≥1 signal | 5,480 |
| distinct signals observed | 31254 |
| elapsed | 17.3 h |
| current rate | 516 repos/hour |
| projected completion | ~1937 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 3604 |
| trajectory | 1882 |
| redis_cache | 1405 |
| har_replay | 1338 |
| char_rnn | 1061 |
| bezier | 920 |
| headless_detect | 836 |
| ws_transport | 814 |
| freq_domain | 806 |
| slider_captcha | 777 |
| attention | 752 |
| bpe_tokenize | 731 |
| mouse_biometrics | 726 |
| pow_sha256 | 723 |
| lsb_extract | 681 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 777 | slider, jigsaw, 滑块 |
| click_captcha | 519 | 点选, 文字点选, click-captcha |
| recaptcha | 431 | google.com/recaptcha, g-recaptcha, grecaptcha |
| cloudflare_turnstile | 267 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 266 | hcaptcha.com, h-captcha, hcaptcha |
| geetest_v4 | 203 | geetest-v4, gt4 |
| imperva | 202 | imperva, dxsecurity, r3f |
| geetest | 138 | geetest, gee-test, gt.js |
| akamai_bmp | 138 | _abck, bmak, akamai |
| datadome | 82 | datadome, __ddg, ddg9 |
| incapsula | 72 | incapsula, visid_incap, incap_ses |
| arkose | 70 | arkose, funcaptcha, arkoselabs |
| perimeterx | 52 | perimeterx, _pxhd, human-security |
| cloudflare_challenge | 51 | cf-challenge, __cf_chl, challenge-platform |
| altcha | 48 | altcha |
| recaptcha_v3 | 45 | grecaptcha.execute, recaptcha/enterprise |
| audio_captcha | 43 | audio-captcha, 语音验证码 |
| ddddocr | 33 | ddddocr, DdddOcr |
| awswaf | 32 | awswaf, aws-waf, challenge.js |
| kasada | 25 | kasada, kpsdk, x-kpsdk-ct |
| captcha_generator | 25 | captcha-generator, captcha/gen |
| yidun | 23 | yidun, 易盾 |
| rapidocr | 23 | rapidocr |
| yundun | 22 | yundun, 云盾 |
| math_captcha | 21 | math-captcha, 计算验证码 |
| friendly_captcha | 20 | friendlycaptcha, friendly-challenge, frc-captcha |
| rotate_captcha | 20 | rotate-captcha, 旋转验证码, rotcaptcha |
| chinese_ocr | 19 | 中文验证码, 汉字验证码 |
| svg_captcha | 13 | svg-captcha, svgCaptcha |
| dingxiang | 11 | dingxiang, 顶象 |
| tongdun | 9 | tongdun, 同盾 |
| mtcaptcha | 8 | mtcaptcha, mtcv1 |
| gif_captcha | 8 | gif-captcha, gifCaptcha |
| captcha_trainer | 8 | captcha-trainer |
| keycaptcha | 7 | keycaptcha |
| vaptcha | 7 | vaptcha |
| tr_ocr | 7 | trocr, TrOCR |
| shape_security | 3 | shapesecurity, shape-security |
| cnocr | 3 | cnocr |
| muggle_ocr | 2 | muggle-ocr |
| canvas_captcha | 1 | canvas-captcha |

## Most signal-dense repos scanned so far

| repo | distinct signals |
|---|---|
| guojijun/ComfyUI_GJJ_Nodes | 1200 |
| phoenixthrush/AniWorld-Downloader | 620 |
| CassInfra/KubeDoor | 542 |
| hzy1522/tickflow-stock-panel | 538 |
| dengmeiluan/ticket-monitoring | 532 |
| huang303513/SourceCodeResearchAndExploration | 492 |
| Second-Hand-Friends/kleinanzeigen-bot | 430 |
| menglimi/astrbot_plugin_private_companion | 418 |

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

_regenerated: 2026-12-08 16:05:23 (UTC)_