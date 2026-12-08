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
| repos streamed so far | **3,544** (0.4%) |
| — scanned fully (unique content) | 2,964 |
| — collapsed as identical forks (dedup) | 580 |
| evidence rows collected | 7,420 |
| repos carrying ≥1 signal | 2,002 |
| distinct signals observed | 71 |
| elapsed | 1.4 h |
| current rate | 2489 repos/hour |
| projected completion | ~404 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 1538 |
| trajectory | 827 |
| bezier | 466 |
| pow_sha256 | 325 |
| slider_captcha | 286 |
| opencv | 247 |
| tls_impersonate | 240 |
| proto_encode | 236 |
| click_captcha | 203 |
| iframe_shadow | 180 |
| recaptcha | 160 |
| endpoints | 145 |
| sitekey | 143 |
| cloudflare_turnstile | 124 |
| route_fulfill | 122 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 286 | slider, jigsaw, 滑块 |
| click_captcha | 203 | 点选, 文字点选, click-captcha |
| recaptcha | 160 | google.com/recaptcha, g-recaptcha, grecaptcha |
| cloudflare_turnstile | 124 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 98 | hcaptcha.com, h-captcha, hcaptcha |
| geetest | 50 | geetest, gee-test, gt.js |
| datadome | 28 | datadome, __ddg, ddg9 |
| incapsula | 26 | incapsula, visid_incap, incap_ses |
| altcha | 24 | altcha |
| arkose | 21 | arkose, funcaptcha, arkoselabs |
| perimeterx | 18 | perimeterx, _pxhd, human-security |
| audio_captcha | 13 | audio-captcha, 语音验证码 |
| ddddocr | 12 | ddddocr, DdddOcr |
| awswaf | 9 | awswaf, aws-waf, challenge.js |
| friendly_captcha | 7 | friendlycaptcha, friendly-challenge, frc-captcha |
| kasada | 5 | kasada, kpsdk, x-kpsdk-ct |
| rotate_captcha | 5 | rotate-captcha, 旋转验证码, rotcaptcha |
| math_captcha | 5 | math-captcha, 计算验证码 |
| mtcaptcha | 4 | mtcaptcha, mtcv1 |
| chinese_ocr | 4 | 中文验证码, 汉字验证码 |
| keycaptcha | 3 | keycaptcha |

## Most signal-dense repos scanned so far

| repo | distinct signals |
|---|---|
| botswin/BotBrowser | 32 |
| seleniumbase/SeleniumBase | 26 |
| TheSmallHanCat/flow2api | 24 |
| bunkerity/bunkerweb | 24 |
| germondai/trawl | 23 |
| tiantianGPU/reg-factory | 23 |
| OneDragon-Anything/ZenlessZoneZero-OneDragon | 22 |
| DanOps-1/Gpt-Agreement-Payment | 21 |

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

_regenerated: 2026-12-08 00:14:56 (UTC)_