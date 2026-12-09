#!/usr/bin/env python3
"""Select the TOP-100K repos from the 1M universe for the GOD MOD deep pass.

Score (higher = scanned first, must be in the top-100K):
  10*log10(stars+1)  — popularity, log-scaled so 10k stars >> 100 >> 1
  +5  family-tagged in the census (captcha family already identified)
  +3  description/topics hit the captcha/anti-bot hint regex
  +2  pushed recently (active project)
  +1  main language is one of the solver-relevant ones
Archived repos and 0-star hint-less repos drop to the tail (outside 100K).
"""
import json
import math
import re
import sys

SRC = "/home/z/my-project/captcha_data/repos_universe.jsonl"
OUT = "/home/z/my-project/captcha_data/repos_top100k.jsonl"
N_TOP = 100_000

HINT = re.compile(
    r"captcha|验证码|checkcode|verify.?code|ocr|滑块|点选|旋转验证|arkose|geetest|"
    r"turnstile|hcaptcha|recaptcha|datadome|perimeterx|incapsula|kasada|"
    r"awswaf|anti.?bot|bot.?detection|scrape|爬虫|stealth|fingerprint|"
    r"browser.?automation|playwright|selenium|puppeteer", re.I)
GOOD_LANG = {"Python", "JavaScript", "TypeScript", "Go", "Java", "C#",
             "C++", "C", "PHP", "Ruby", "Rust", "Vue", "Kotlin", "Swift"}

rows = []
with open(SRC) as f:
    for line in f:
        try:
            r = json.loads(line)
        except json.JSONDecodeError:
            continue
        n, s = r.get("n"), r.get("s") or 0
        if not n or r.get("a"):
            continue
        score = 10 * math.log10(s + 1)
        if r.get("fam"):
            score += 5
        hint = bool(HINT.search(n) or HINT.search(r.get("d") or "")
                    or any(HINT.search(t) for t in (r.get("t") or [])[:10]))
        if hint:
            score += 3
        if r.get("l") in GOOD_LANG:
            score += 1
        # recency: pushed in 2025/2026
        if (r.get("p") or "") >= "2025":
            score += 2
        rows.append((score, s, n))

# highest score first; stars as tiebreak
rows.sort(key=lambda x: (-x[0], -x[1]))
top = rows[:N_TOP]

with open(OUT, "w") as f:
    for score, s, n in top:
        f.write(json.dumps({"n": n, "score": round(score, 2)}) + "\n")

print(f"selected {len(top)} of {len(rows)} scored repos -> {OUT}")
stars = [s for _, s, _ in top]
print(f"stars: min={stars[-1]}, median={stars[len(stars)//2]}, max={stars[0]}")
print("top 10:", [n for _, _, n in top[:10]])
