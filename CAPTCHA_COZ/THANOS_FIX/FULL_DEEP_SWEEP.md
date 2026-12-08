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
| repos streamed so far | **14,138** (1.4%) |
| — scanned fully (unique content) | 13,493 |
| — collapsed as identical forks (dedup) | 645 |
| evidence rows collected | 191,681 |
| repos carrying ≥1 signal | 10,136 |
| distinct signals observed | 68995 |
| elapsed | 22.3 h |
| current rate | 633 repos/hour |
| projected completion | ~1571 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 6257 |
| trajectory | 3163 |
| redis_cache | 3154 |
| har_replay | 3036 |
| char_rnn | 2519 |
| headless_detect | 1921 |
| freq_domain | 1885 |
| ws_transport | 1815 |
| bpe_tokenize | 1702 |
| mouse_biometrics | 1666 |
| lsb_extract | 1655 |
| attention | 1640 |
| bezier | 1492 |
| cdp_protocol | 1452 |
| slider_captcha | 1425 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1424 | slider, jigsaw, 滑块 |
| click_captcha | 912 | 点选, 文字点选, click-captcha |
| recaptcha | 871 | google.com/recaptcha, g-recaptcha, grecaptcha |
| cloudflare_turnstile | 512 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 481 | hcaptcha.com, h-captcha, hcaptcha |
| imperva | 476 | imperva, dxsecurity, r3f |
| geetest_v4 | 466 | geetest-v4, gt4 |
| akamai_bmp | 329 | _abck, bmak, akamai |
| geetest | 260 | geetest, gee-test, gt.js |
| datadome | 188 | datadome, __ddg, ddg9 |
| arkose | 151 | arkose, funcaptcha, arkoselabs |
| incapsula | 139 | incapsula, visid_incap, incap_ses |
| cloudflare_challenge | 123 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 112 | perimeterx, _pxhd, human-security |
| recaptcha_v3 | 104 | grecaptcha.execute, recaptcha/enterprise |
| altcha | 95 | altcha |
| audio_captcha | 91 | audio-captcha, 语音验证码 |
| awswaf | 79 | awswaf, aws-waf, challenge.js |
| ddddocr | 75 | ddddocr, DdddOcr |
| kasada | 62 | kasada, kpsdk, x-kpsdk-ct |
| yidun | 55 | yidun, 易盾 |
| captcha_generator | 54 | captcha-generator, captcha/gen |
| friendly_captcha | 50 | friendlycaptcha, friendly-challenge, frc-captcha |
| yundun | 46 | yundun, 云盾 |
| rapidocr | 43 | rapidocr |
| chinese_ocr | 43 | 中文验证码, 汉字验证码 |
| rotate_captcha | 40 | rotate-captcha, 旋转验证码, rotcaptcha |
| math_captcha | 39 | math-captcha, 计算验证码 |
| dingxiang | 30 | dingxiang, 顶象 |
| svg_captcha | 27 | svg-captcha, svgCaptcha |
| mtcaptcha | 25 | mtcaptcha, mtcv1 |
| tongdun | 21 | tongdun, 同盾 |
| keycaptcha | 19 | keycaptcha |
| vaptcha | 18 | vaptcha |
| captcha_trainer | 16 | captcha-trainer |
| tr_ocr | 14 | trocr, TrOCR |
| gif_captcha | 10 | gif-captcha, gifCaptcha |
| shape_security | 8 | shapesecurity, shape-security |
| cnocr | 7 | cnocr |
| canvas_captcha | 6 | canvas-captcha |
| muggle_ocr | 5 | muggle-ocr |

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

_regenerated: 2026-12-08 21:09:51 (UTC)_