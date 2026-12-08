#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""iz_hosts.py — Faz 3 (hızlı): hosts/blocklist depolarından gerçek dosyaları çek.
Strateji: 1) sabit bilinen yollar 2) README içindeki raw bağlantıları
Eşzamanlı: 16 iş parçacığı, kısa timeout. API limiti YEMEZ (raw.githubusercontent)."""
import json
import re
import sys
import time
import urllib.request
import urllib.error
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

OUT = Path("/home/z/my-project/data/izleyici/hosts")
README_DIR = Path("/home/z/my-project/data/izleyici/readme")
STATE = Path("/home/z/my-project/data/izleyici/state.json")

KNOWN = {
    "StevenBlack/hosts": ["hosts"],
    "crazy-max/WindowsSpyBlocker": ["hosts/spy.txt", "hosts/extra.txt", "hosts/update.txt"],
    "badmojr/1Hosts": ["Pro/hosts.txt", "Lite/hosts.txt", "Mini/hosts.txt", "hosts.txt"],
    "ShadowWhisperer/BlockLists": ["hosts.txt", "Microsoft.txt", "Apple.txt", "Adobe.txt"],
    "HystericalSoftware/hosts": ["hosts"],
    "KodoPengin/hosts_file": ["hosts"],
    "anudeepND/blacklist": ["hosts.txt"],
    "NotOats/hosts": ["hosts"],
    "elgeish/hosts": ["hosts"],
    "DandelionSprout/adfilth": ["Alternate versions anti-virus hosts/hosts"],
}
# README içinde raw github bağlantısı deseni
RE_RAW = re.compile(r'https?://raw\.githubusercontent\.com/([A-Za-z0-9_.\-]+)/([A-Za-z0-9_.\-]+)/([A-Za-z0-9_.\-;+/]*)\s', re.I)
RE_MD_LINK = re.compile(r'\[[^\]]*(hosts|block|spy|list)[^\]]*\]\((https?://[^)]+)\)', re.I)
GOOD_EXT = (".txt", ".hosts", ".list", ".csv", ".conf", "")
GOOD_HINT = ("hosts", "spy", "extra", "update", "block", "tracker", "telemetry",
             "adlist", "dnsmasq", "unbound", "adblock", "blacklist", "whitelist",
             "pixel", "facebook", "apple", "microsoft", "smarttv", "win-spy", "win-extra")


def fetch(url, timeout=10):
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "iwx-hosts-fast/1.0"})
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.read()
    except Exception:
        return None


def good_name(name):
    n = name.lower()
    if len(n) > 60 or " " in n:
        return False
    if not (n.endswith(GOOD_EXT) or "hosts" in n or any(h in n for h in GOOD_HINT)):
        return False
    bad = ("png", ".jpg", ".svg", ".gif", ".md", ".json", ".zip", ".tar", ".pdf",
           ".ico", ".css", ".js", "license", "readme", "changelog", "contributing")
    return not any(b in n for b in bad)


def targets_for(repo):
    out = []
    if repo in KNOWN:
        for p in KNOWN[repo]:
            out.append((repo, p))
        return out
    # README'den bağlantı çıkar
    hits = list(README_DIR.glob(f"hosts-dns__{repo.replace('/', '__')}.md"))
    hits += list(README_DIR.glob(f"telemetry__{repo.replace('/', '__')}.md"))
    for h in hits:
        try:
            txt = h.read_text("utf-8", errors="replace")[:40000]
        except Exception:
            continue
        for m in RE_RAW.finditer(txt):
            owner, rname, path = m.group(1), m.group(2), m.group(3).rstrip(");,")
            if rname.lower() not in ("master", "main", "develop", "latest", "v1", "raw"):
                continue  # grup yanlış yakaladı — path'te branch
            if good_name(path.split("/")[-1]):
                out.append((f"{owner}/{rname}", path))
        for m in RE_MD_LINK.finditer(txt):
            url = m.group(2)
            if "raw.githubusercontent.com/" in url.lower():
                tail = url.split("raw.githubusercontent.com/", 1)[1]
                parts = tail.split("/")
                if len(parts) >= 4:
                    owner, rname, br = parts[0], parts[1], parts[2]
                    path = "/".join(parts[3:]).rstrip(");,")
                    if br.lower() in ("master", "main", "develop", "latest") and good_name(path.split("/")[-1]):
                        out.append((f"{owner}/{rname}", path))
    # sabit tahminler (çok yaygın)
    out.append((repo, "hosts"))
    out.append((repo, "hosts.txt"))
    return out


def grab(job):
    repo, path = job
    for br in ("master", "main"):
        url = f"https://raw.githubusercontent.com/{repo}/{br}/{path}"
        data = fetch(url, 8)
        if data and len(data) > 200 and not data.lstrip()[:20].startswith(b"<!DOCTYPE") \
                and not data.lstrip()[:10].startswith(b"404:"):
            return (repo, path, br, data)
    return None


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    st = json.loads(STATE.read_text()) if STATE.exists() else {}
    done = set(st.get("phase3_done", []))
    cands = json.loads(Path("/home/z/my-project/data/izleyici/top_candidates.json").read_text())
    queue = []
    seen = set()
    for cat in ("hosts-dns", "telemetry", "debloat", "privacy"):
        for it in cands.get(cat, [])[:60]:
            r = it["r"]
            if r in seen or r in done:
                continue
            seen.add(r)
            for job in targets_for(r):
                queue.append(job)
    # tekilleştir
    uniq = list(dict.fromkeys(queue))
    print(f"Hedef iş: {len(uniq)} dosya denemesi (repo sayısı ~{len(seen)})")
    ok = 0
    t0 = time.time()
    with ThreadPoolExecutor(max_workers=16) as ex:
        futs = {ex.submit(grab, j): j for j in uniq}
        for fu in as_completed(futs):
            res = fu.result()
            if not res:
                continue
            repo, path, br, data = res
            name = f"{repo.replace('/', '__')}__{path.replace('/', '_')}"
            dest = OUT / name
            if not dest.exists():
                dest.write_bytes(data)
                ok += 1
                done.add(repo)
                if ok % 25 == 0:
                    print(f"  {ok} dosya ({time.time()-t0:.0f}s)")
    st["phase3_done"] = sorted(done)
    STATE.write_text(json.dumps(st))
    total = sum(f.stat().st_size for f in OUT.iterdir())
    print(f"FAZ3-HIZLI: {ok} hosts/domain dosyası ({len(list(OUT.iterdir()))} toplam, "
          f"{total/1024:.0f} KB, {time.time()-t0:.0f}s)")


if __name__ == "__main__":
    sys.exit(main())
