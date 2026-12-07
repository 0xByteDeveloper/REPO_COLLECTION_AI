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
| repos streamed so far | **1,424** (0.1%) |
| — scanned fully (unique content) | 1,165 |
| — collapsed as identical forks (dedup) | 259 |
| evidence rows collected | 3,061 |
| repos carrying ≥1 signal | 735 |
| distinct signals observed | 69 |
| elapsed | 0.6 h |
| current rate | 2238 repos/hour |
| projected completion | ~450 h at current rate |

## Top algorithm signals (by distinct repo count)

| signal | repos |
|---|---|
| rsa_blob | 596 |
| trajectory | 314 |
| bezier | 175 |
| pow_sha256 | 114 |
| slider_captcha | 111 |
| tls_impersonate | 98 |
| opencv | 97 |
| proto_encode | 83 |
| iframe_shadow | 79 |
| click_captcha | 75 |
| endpoints | 62 |
| recaptcha | 58 |
| cloudflare_turnstile | 52 |
| sitekey | 46 |
| ssim | 42 |

## Family evidence table (feeds `detect_html_kb`)

| family | evidence repos | top markers |
|---|---|---|
| slider_captcha | 111 | slider, jigsaw, 滑块 |
| click_captcha | 75 | 点选, 文字点选, click-captcha |
| recaptcha | 58 | google.com/recaptcha, g-recaptcha, grecaptcha |
| cloudflare_turnstile | 52 | challenges.cloudflare.com/turnstile, cf-turnstile, turnstile.js |
| hcaptcha | 39 | hcaptcha.com, h-captcha, hcaptcha |
| geetest | 21 | geetest, gee-test, gt.js |
| datadome | 11 | datadome, __ddg, ddg9 |
| incapsula | 11 | incapsula, visid_incap, incap_ses |
| altcha | 9 | altcha |
| perimeterx | 7 | perimeterx, _pxhd, human-security |
| ddddocr | 4 | ddddocr, DdddOcr |
| arkose | 4 | arkose, funcaptcha, arkoselabs |
| kasada | 4 | kasada, kpsdk, x-kpsdk-ct |
| friendly_captcha | 4 | friendlycaptcha, friendly-challenge, frc-captcha |
| audio_captcha | 4 | audio-captcha, 语音验证码 |
| awswaf | 2 | awswaf, aws-waf, challenge.js |
| mtcaptcha | 1 | mtcaptcha, mtcv1 |
| keycaptcha | 1 | keycaptcha |
| math_captcha | 1 | math-captcha, 计算验证码 |
| rotate_captcha | 0 | rotate-captcha, 旋转验证码, rotcaptcha |
| chinese_ocr | 0 | 中文验证码, 汉字验证码 |

## Most signal-dense repos scanned so far

| repo | distinct signals |
|---|---|
| seleniumbase/SeleniumBase | 26 |
| TheSmallHanCat/flow2api | 24 |
| bunkerity/bunkerweb | 24 |
| OneDragon-Anything/ZenlessZoneZero-OneDragon | 22 |
| CYQawa/YunX | 20 |
| chthollyphile/folia-major | 20 |
| lxf746/any-auto-register | 19 |
| Lee-xeo/Claude-Cage | 18 |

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

_regenerated: 2026-12-07 23:27:42 (UTC)_