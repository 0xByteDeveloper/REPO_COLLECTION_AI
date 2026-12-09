#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
iz_queue_build.py — TIER-3 KUYRUK İNŞASI (recycle-uyumlu, idempotent)
Kullanıcı talimatı: "indir -> analiz et -> işle döngüsünü kur bitene kadar devam et"
Kaynaklar (öncelik sırasıyla):
  1) MD-GAP: scripts/deep/md_gap.json — araştırma MD'leri
     (Arastirma / DEV_Arastirma / Cantsee / yöntemler / guided = 'BİZİM MD')
     yoksa md_repo_gap.py otomatik koşar (done.txt boşsa tüm referanslar gap olur)
  2) free-lunch kataloğu: scripts/deep/freelunch_new.txt
     yoksa auctors/free-lunch README'si çekilip çıkarılır (~750 ref —
     'herkesin kullandığı çeşitli programlar' evreni)
  3) Proje doküman grafiği: izleyiciFinder README + docs/*.md github ref'leri
     ('yöntemleri bul' parçası — KAYNAK_ESLEME/BLOCKLIST/MİMARI kaynakları)
  4) Kullanıcının adlı gösterdiği 4 repo (kuyruk tepesi, w=999):
     Hellzerg/Optimizer · auctors/free-lunch · memstechtips/Winhance · ChrisTitusTech/winutil
Çıktı: scripts/deep/queue_tier3.jsonl — iz_tier3.py scan'in okuduğu format.
"""
import json, os, re, subprocess, sys
from collections import Counter
from urllib.request import urlopen, Request

BASE = os.path.dirname(os.path.abspath(__file__))
DEEP = os.path.join(BASE, "deep")
GAPJ = os.path.join(DEEP, "md_gap.json")
FL = os.path.join(DEEP, "freelunch_new.txt")
QUEUE = os.path.join(DEEP, "queue_tier3.jsonl")
DONE_TXT = os.path.join(DEEP, "done.txt")
ST = os.path.join(DEEP, "state.json")
DOCS = [os.path.join(BASE, "..", "repo", "iso_windows_edit", p) for p in [
    "izleyiciFinder/README.md",
    "docs/BLOCKLIST.md", "docs/KAYNAK_ESLEME.md", "docs/MIMARI.md",
    "docs/EKSIK_ANALIZ.md", "docs/YOL_HARITASI.md",
    "docs/GUVENLIK_UYARILARI.md", "docs/EDITLI_WINDOWS_ANALIZ.md",
]]

URL_RE = re.compile(r'github\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)', re.I)
STOP = {"settings", "profile", "orgs", "topics", "features", "about", "pricing",
        "login", "join", "explore", "sponsors", "marketplace", "organizations",
        "dashboard", "new", "notifications", "pulls", "issues", "search",
        "collections", "trending", "enterprise", "security", "team",
        "customer-stories", "site", "watch", "star"}
BAD_SUFFIX = (".png", ".jpg", ".svg", ".gif", ".io", ".md", ".com", ".org", ".net",
              ".dev", ".app", ".me", ".tv", ".so", ".sh", ".py", ".exe", ".zip",
              ".tar", ".gz", ".git")

# Kullanıcının adlı gösterdiği çekirdek — kanıt taraması için kuyruk tepesi
USER_NAMED = ["Hellzerg/Optimizer", "auctors/free-lunch",
              "memstechtips/Winhance", "ChrisTitusTech/winutil"]


def extract_refs(text):
    refs = set()
    for m in URL_RE.finditer(text):
        o, r = m.group(1), m.group(2).rstrip(".").rstrip("/")
        rl = r.lower()
        if rl in STOP or o.lower() in ("git", "www", "pages", "gist", "github"):
            continue
        if rl.endswith(BAD_SUFFIX):
            continue
        if len(o) < 2 or len(rl) < 2:
            continue
        refs.add(f"{o}/{r}")
    return refs


def load_done():
    done = set()
    if os.path.exists(DONE_TXT):
        for l in open(DONE_TXT, encoding="utf-8"):
            l = l.strip().lower()
            if l:
                done.add(l)
    if os.path.exists(ST):
        try:
            s = json.load(open(ST, encoding="utf-8"))
            done |= {r.lower() for r in s.get("repos_done", [])}
            done |= {r.lower() for r in s.get("repos_failed", [])}
        except Exception:
            pass
    return done


def fetch_freelunch():
    """free-lunch README -> ref kataloğu (kalıcı dosyaya yaz, /tmp'ye asla)."""
    refs = set()
    for br in ("HEAD", "master", "main"):
        try:
            u = f"https://raw.githubusercontent.com/auctors/free-lunch/{br}/README.md"
            r = urlopen(Request(u, headers={"User-Agent": "izleyiciFinder/2.1"}),
                        timeout=40)
            t = r.read().decode("utf-8", errors="replace")
            refs = extract_refs(t)
            if refs:
                break
        except Exception:
            continue
    with open(FL, "w", encoding="utf-8") as f:
        f.write("\n".join(sorted(refs)) + "\n")
    return refs


def main():
    done = load_done()
    freq, src = Counter(), {}

    # --- 1) MD-GAP (araştırma MD'leri) ---
    if not os.path.exists(GAPJ):
        subprocess.run([sys.executable, os.path.join(BASE, "md_repo_gap.py")],
                       check=False)
    if os.path.exists(GAPJ):
        gap = json.load(open(GAPJ, encoding="utf-8"))
        for r in gap.get("gap_research", []):
            freq[r] += 100
            src[r] = "md-gap"
        print(f"md-gap: {len(gap.get('gap_research', []))} repo")

    # --- 2) free-lunch kataloğu ---
    if os.path.exists(FL):
        fl = {l.strip() for l in open(FL, encoding="utf-8") if l.strip()}
    else:
        print("free-lunch kataloğu çekiliyor...")
        fl = fetch_freelunch()
    n_fl = 0
    for r in fl:
        freq[r] += 100
        src.setdefault(r, "free-lunch")
        n_fl += 1
    print(f"free-lunch: {n_fl} ref")

    # --- 3) doküman grafiği ---
    n_doc = 0
    for p in DOCS:
        if not os.path.exists(p):
            continue
        t = open(p, encoding="utf-8", errors="replace").read()
        for r in extract_refs(t):
            freq[r] += 40
            src.setdefault(r, f"doc:{os.path.basename(p)[:24]}")
            n_doc += 1
    print(f"doküman grafiği: {n_doc} vuruş")

    # --- 4) kullanıcının adlı gösterdiği 4 repo — kuyruk tepesi ---
    for r in USER_NAMED:
        freq[r] += 999
        src[r] = "kullanici-adli"

    # harf-duyarsız dedup: en yüksek ağırlıklı yazım kazanır (Winhance/winhance dersi)
    seen_lo, todo = set(), []
    for r, w in freq.most_common():
        lo = r.lower()
        if lo in seen_lo or lo in done:
            continue
        seen_lo.add(lo)
        todo.append((r, w))
    with open(QUEUE, "w", encoding="utf-8") as f:
        for r, w in todo:
            f.write(json.dumps({"repo": r, "w": w,
                                "src": src.get(r, "?")}, ensure_ascii=False) + "\n")
    print(f"KUYRUK: {len(todo)} repo (done hariç: {len(done)}) -> {QUEUE}")
    print("tepe 8:", [r for r, _ in todo[:8]])


if __name__ == "__main__":
    main()
