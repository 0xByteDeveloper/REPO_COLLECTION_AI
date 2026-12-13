# -*- coding: utf-8 -*-
"""
firstscan.md kalan havuz hesaplayıcı — HARDCORE_EAT (MOD-14) firstscan koşusu için.
Kural (PROMPT_SABLON): "önceki koşu varsa: X repo yapıldı, kalanları indir — aynı -o dizini".
Kalan = firstscan.md benzersiz havuzu
        − parti zinciri ledger (parti1_done.txt)
        − phase2 ledger (phase2_done.txt)
        − önceki hardcore_vmdetect koşusu (repos.ndjson)
Hiçbir repo iki kez indirilmez. Çıktı: results/hardcore_firstscan/pool_sample.txt
"""
import json
import os
import re
import sys

# gh_hardcore.py ile BİREBİR aynı URL regex'i (aynı çıkarma semantiği)
GH_URL_RE = re.compile(
    r"github\.com/([A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?)/"
    r"([A-Za-z0-9_.\-]+?)(?:\.git)?(?=[/)\s\"'<>\]#,:;|&?}]|$)", re.I)
NON_REPO_SEG = {
    "topics", "features", "settings", "orgs", "about", "pricing", "enterprise",
    "explore", "trending", "collections", "sitemap", "notifications", "login",
    "join", "signup", "session", "watch", "new", "codespaces", "market",
    "customer-stories", "readme", "read", "security", "site-policy",
    "git-guides", "globals", "apps", "events", "sponsors", "footer",
    "contact", "press"}

MD = "/home/z/my-project/repo/REPO_COLLECTION_AI/virtualmachine_detect/firstscan.md"
DATA = "/home/z/my-project/scripts/data"
HC = ("/home/z/my-project/scripts/ai_tools/GithubEater/results/"
      "hardcore_vmdetect/repos.ndjson")
OUT_DIR = ("/home/z/my-project/scripts/ai_tools/GithubEater/results/"
           "hardcore_firstscan")
OUT_POOL = os.path.join(OUT_DIR, "pool_sample.txt")

def main():
    # 1) firstscan.md havuzu
    text = open(MD, encoding="utf-8").read()
    pool = set()
    for m in GH_URL_RE.finditer(text):
        owner, repo = m.group(1), m.group(2)
        if owner.lower() in NON_REPO_SEG or not repo:
            continue
        pool.add((owner + "/" + repo).lower())
    print("firstscan.md benzersiz havuz : %d" % len(pool))

    # 2) parti zinciri ledger
    parti = set(l.strip().lower() for l in
                open(os.path.join(DATA, "parti1_done.txt")) if l.strip())
    print("parti zinciri işlenen        : %d" % len(parti))

    # 3) phase2 ledger
    ph2 = set(l.strip().lower() for l in
              open(os.path.join(DATA, "phase2_done.txt")) if l.strip())
    print("phase2 işlenen               : %d" % len(ph2))

    # 4) önceki hardcore_vmdetect koşusu
    hc = set()
    if os.path.exists(HC):
        for ln in open(HC, encoding="utf-8"):
            try:
                hc.add(json.loads(ln)["fn"].lower())
            except Exception:
                pass
    print("hardcore_vmdetect işlenen    : %d" % len(hc))

    done = parti | ph2 | hc
    print("---")
    print("toplam işlenen (birleşim)    : %d" % len(done))
    in_pool_done = len(pool & done)
    print("firstscan havuzunda işlenen  : %d" % in_pool_done)

    # 5) kalan
    remaining = sorted(pool - done)
    print("KALAN (indirilecek)          : %d" % len(remaining))

    # çakışma raporu (kanıt)
    print("  parti∩pool: %d | ph2∩pool: %d | hc∩pool: %d | hc∩parti: %d"
          % (len(parti & pool), len(ph2 & pool), len(hc & pool),
             len(hc & parti)))

    os.makedirs(OUT_DIR, exist_ok=True)
    with open(OUT_POOL, "w") as f:
        f.write("\n".join(remaining) + "\n")
    print("yazıldı → %s (%d satır)" % (OUT_POOL, len(remaining)))

if __name__ == "__main__":
    sys.exit(main())
