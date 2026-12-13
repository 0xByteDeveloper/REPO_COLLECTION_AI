#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""mk_vmd_pool.py — virtualmachine_detect.md'den repo havuzu çıkar.
gh_hardcore.py'nin BİREBİR ingest mantığı (GH_URL_RE + NON_REPO_SEG + dedupe)
kullanılır; çıktı --pool-file olarak gh_hardcore.py'ye verilir.
Kaynak önceliği: raw.githubusercontent (canlı) → yerel download/ kopyası."""
import http.client, os, re, sys

# gh_hardcore.py ile birebir aynı desenler (senkron tutulmalı)
GH_URL_RE = re.compile(
    r"github\.com/([A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?)/"
    r"([A-Za-z0-9_.\-]+?)(?:\.git)?(?=[/)\s\"'<>\]#,:;|&?}]|$)", re.I)
NON_REPO_SEG = {
    "topics", "features", "settings", "orgs", "about", "pricing", "enterprise",
    "explore", "trending", "collections", "sitemap", "notifications", "login",
    "join", "signup", "session", "watch", "new", "codespaces", "market",
    "customer-stories", "readme", "read", "security", "site-policy", "git-guides",
    "globals", "apps", "events", "sponsors", "footer", "contact", "press"}

REPO = "0xByteDeveloper/REPO_COLLECTION_AI"
DIR = "virtualmachine_detect"
NAME = "virtualmachine_detect.md"
OUT = "/home/z/my-project/scripts/data/vmd_pool.txt"


def fetch_raw():
    for attempt in range(3):
        try:
            conn = http.client.HTTPSConnection("raw.githubusercontent.com", timeout=60)
            conn.request("GET", "/%s/main/%s/%s" % (REPO, DIR, NAME),
                         headers={"User-Agent": "mk_vmd_pool/1.0"})
            r = conn.getresponse()
            body = r.read()
            conn.close()
            if r.status == 200:
                return body.decode("utf-8", "ignore"), "raw.githubusercontent"
        except OSError:
            pass
    return None, None


def main():
    text, src = fetch_raw()
    if not text:
        path = "/home/z/my-project/download/virtualmachine_detect.md"
        if os.path.exists(path):
            text = open(path, encoding="utf-8", errors="ignore").read()
            src = "yerel download/ kopyası"
        else:
            sys.exit("MD bulunamadı (raw + yerel ikisi de başarısız)")
    seen = set(); dupes = 0
    for mm in GH_URL_RE.finditer(text):
        owner, repo = mm.group(1), mm.group(2)
        if owner.lower() in NON_REPO_SEG or not repo:
            continue
        key = (owner + "/" + repo).lower()
        if key in seen:
            dupes += 1
        else:
            seen.add(key)
    pool = sorted(seen)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("\n".join(pool) + "\n")
    print("kaynak: %s" % src)
    print("MD satır: %d · toplam vuruş-dedupe: %d" % (text.count("\n") + 1, len(pool) + dupes))
    print("benzersiz repo: %d (dupelik: %d)" % (len(pool), dupes))
    print("havuz → %s" % OUT)


if __name__ == "__main__":
    main()
