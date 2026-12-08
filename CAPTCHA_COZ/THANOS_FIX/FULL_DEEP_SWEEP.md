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
| repos streamed so far | **11,348** (1.1%) |
| — scanned fully (unique content) | 10,710 |
| — collapsed as identical forks (dedup) | 638 |
| evidence rows collected | 145,808 |
| repos carrying ≥1 signal | 7,636 |
| distinct signals observed | 51041 |
| elapsed | 20.6 h |
| current rate | 550 repos/hour |
| projected completion | ~1813 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 4832 |
| trajectory | 2501 |
| redis_cache | 2254 |
| har_replay | 2133 |
| char_rnn | 1733 |
| headless_detect | 1348 |
| freq_domain | 1330 |
| ws_transport | 1313 |
| bezier | 1196 |
| bpe_tokenize | 1194 |
| attention | 1178 |
| mouse_biometrics | 1172 |
| lsb_extract | 1152 |
| slider_captcha | 1088 |
| cdp_protocol | 997 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 1088 | slider, jigsaw, 滑块 |
| click_captcha | 715 | 点选, 文字点选, click-captcha |
| recaptcha | 624 | google.com/recaptcha, g-recaptcha, grecaptcha |
| cloudflare_turnstile | 376 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 372 | hcaptcha.com, h-captcha, hcaptcha |
| imperva | 329 | imperva, dxsecurity, r3f |
| geetest_v4 | 317 | geetest-v4, gt4 |
| akamai_bmp | 221 | _abck, bmak, akamai |
| geetest | 195 | geetest, gee-test, gt.js |
| datadome | 131 | datadome, __ddg, ddg9 |
| arkose | 112 | arkose, funcaptcha, arkoselabs |
| incapsula | 104 | incapsula, visid_incap, incap_ses |
| cloudflare_challenge | 85 | cf-challenge, __cf_chl, challenge-platform |
| perimeterx | 76 | perimeterx, _pxhd, human-security |
| altcha | 70 | altcha |
| audio_captcha | 68 | audio-captcha, 语音验证码 |
| recaptcha_v3 | 66 | grecaptcha.execute, recaptcha/enterprise |
| awswaf | 51 | awswaf, aws-waf, challenge.js |
| ddddocr | 48 | ddddocr, DdddOcr |
| kasada | 38 | kasada, kpsdk, x-kpsdk-ct |
| yundun | 37 | yundun, 云盾 |
| captcha_generator | 37 | captcha-generator, captcha/gen |
| rapidocr | 35 | rapidocr |
| friendly_captcha | 33 | friendlycaptcha, friendly-challenge, frc-captcha |
| yidun | 32 | yidun, 易盾 |
| math_captcha | 32 | math-captcha, 计算验证码 |
| chinese_ocr | 31 | 中文验证码, 汉字验证码 |
| rotate_captcha | 30 | rotate-captcha, 旋转验证码, rotcaptcha |
| dingxiang | 21 | dingxiang, 顶象 |
| svg_captcha | 18 | svg-captcha, svgCaptcha |
| mtcaptcha | 16 | mtcaptcha, mtcv1 |
| keycaptcha | 13 | keycaptcha |
| tongdun | 12 | tongdun, 同盾 |
| vaptcha | 11 | vaptcha |
| tr_ocr | 10 | trocr, TrOCR |
| captcha_trainer | 10 | captcha-trainer |
| gif_captcha | 9 | gif-captcha, gifCaptcha |
| shape_security | 4 | shapesecurity, shape-security |
| canvas_captcha | 4 | canvas-captcha |
| cnocr | 4 | cnocr |
| muggle_ocr | 3 | muggle-ocr |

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

_regenerated: 2026-12-08 19:27:51 (UTC)_