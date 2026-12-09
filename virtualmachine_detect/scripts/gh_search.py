#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_search.py — GitHub Search API toplayici (VM tespit / anticheat / evasion arastirmasi)
Kullanim:
    python3 gh_search.py <phase>   phase: core|vendors|sandbox|anticheat|bypass|ai|recent|meta|known|all
Cikti: scripts/data/raw_<phase>.json
Not: token scripts/.gh_token dosyasindan okunur ve hicbir ciktiya yazilmaz.
"""
import json
import os
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

HERE = os.path.dirname(os.path.abspath(__file__))
DATA_DIR = os.path.join(HERE, "data")
TOKEN_PATH = os.path.join(HERE, ".gh_token")
BASE = "https://api.github.com"

with open(TOKEN_PATH, "r", encoding="utf-8") as f:
    TOKEN = f.read().strip()

os.makedirs(DATA_DIR, exist_ok=True)

_STATE = {"use_token": bool(TOKEN), "sleep": 3.0}


def api(path, params=None):
    url = BASE + path
    if params:
        url += "?" + urllib.parse.urlencode(params)
    for attempt in range(3):
        headers = {
            "Accept": "application/vnd.github+json",
            "User-Agent": "repo-collection-research/1.0",
        }
        if _STATE["use_token"]:
            headers["Authorization"] = "Bearer " + TOKEN
        try:
            req = urllib.request.Request(url, headers=headers)
            with urllib.request.urlopen(req, timeout=30) as r:
                body = r.read().decode("utf-8")
                time.sleep(_STATE["sleep"])
                return json.loads(body)
        except urllib.error.HTTPError as e:
            if e.code == 401 and _STATE["use_token"]:
                _STATE["use_token"] = False
                _STATE["sleep"] = 6.5
                print("    401: token gecersiz -> anonim mod (yavascas)", flush=True)
                continue
            if e.code in (403, 429):
                print(f"    HTTP {e.code} (limit?) -> 60s bekle", flush=True)
                time.sleep(60)
                continue
            if e.code in (404, 422, 451):
                return None
            print(f"    HTTP {e.code}: {url}", flush=True)
            return None
        except Exception as e:
            print(f"    ag hatasi: {e} -> 10s bekle", flush=True)
            time.sleep(10)
    return None


def slim(it):
    return {
        "full_name": it.get("full_name"),
        "html_url": it.get("html_url"),
        "description": (it.get("description") or "").strip(),
        "stargazers_count": it.get("stargazers_count", 0),
        "forks_count": it.get("forks_count", 0),
        "pushed_at": it.get("pushed_at"),
        "created_at": it.get("created_at"),
        "language": it.get("language"),
        "topics": it.get("topics") or [],
        "archived": bool(it.get("archived")),
        "fork": bool(it.get("fork")),
        "parent": ((it.get("parent") or {}) or {}).get("full_name"),
    }


def search(q, sort=None, pages=1):
    items = []
    total = 0
    for page in range(1, pages + 1):
        params = {"q": q, "per_page": 100, "page": page}
        if sort:
            params["sort"] = sort
            params["order"] = "desc"
        data = api("/search/repositories", params)
        if not data or not data.get("items"):
            break
        total = data.get("total_count", 0)
        items.extend(slim(x) for x in data["items"])
        if len(data["items"]) < 100:
            break
    print(f"  q='{q}' sort={sort or 'best'} total={total} alinan={len(items)}", flush=True)
    return items


PHASES = {
    "core": [
        ("anti-vm", "stars", 2),
        ("anti-vm", None, 2),
        ("vm detection", "stars", 2),
        ("vm detection", None, 2),
        ("virtual machine detection", None, 2),
        ("virtual machine detection", "stars", 1),
        ("anti vm", None, 1),
        ("anti_vm", None, 1),
        ("vmdetect", None, 1),
        ("vm-detect", None, 1),
        ("vm detector", None, 1),
        ("detect vm", None, 1),
        ("isvm", None, 1),
        ("vmcheck", "stars", 1),
        ("al-khaser", None, 1),
        ("pafish", None, 1),
    ],
    "vendors": [
        ("vmware detection", None, 2),
        ("vmware detect", None, 1),
        ("vmware fingerprint", None, 1),
        ("virtualbox detection", None, 2),
        ("virtualbox detect", None, 1),
        ("qemu detection", None, 1),
        ("qemu fingerprint", None, 1),
        ("kvm detection", None, 1),
        ("hypervisor detection", None, 2),
        ("hypervisor detect", None, 1),
        ("hyper-v detection", None, 1),
        ("xen detection", None, 1),
    ],
    "sandbox": [
        ("anti-sandbox", "stars", 2),
        ("anti-sandbox", None, 1),
        ("anti sandbox", None, 1),
        ("sandbox detection", "stars", 2),
        ("sandbox evasion", "stars", 2),
        ("sandbox-evasion", None, 1),
        ("evasion techniques", "stars", 1),
        ("anti-debugging", "stars", 2),
        ("anti-debug", "stars", 1),
        ("antidebug", None, 1),
        ("anti-analysis", None, 1),
        ("malware evasion", "stars", 1),
        ("anti-dump", None, 1),
        ("anti dump", None, 1),
    ],
    "anticheat": [
        ("anticheat", "stars", 3),
        ("anti-cheat", "stars", 3),
        ("anticheat vm", None, 1),
        ("anticheat bypass", None, 1),
        ("anticheat detection", None, 2),
        ("cheat detection", "stars", 1),
        ("game anticheat", "stars", 1),
        ("anticheat engine", None, 1),
    ],
    "bypass": [
        ("vm bypass", None, 2),
        ("virtual machine bypass", None, 1),
        ("vm escape", "stars", 2),
        ("vm-escape", None, 1),
        ("virtualbox escape", None, 1),
        ("vmware escape", None, 1),
        ("hypervisor bypass", None, 1),
        ("sandbox escape", "stars", 1),
        ("anti-vm bypass", None, 1),
        ("bypass vm detection", None, 1),
    ],
    "ai": [
        ("ai sandbox detection", None, 1),
        ("machine learning anticheat", None, 1),
        ("ml anticheat", None, 1),
        ("ai anticheat", None, 1),
        ("neural malware detection", "stars", 1),
        ("machine learning malware sandbox", None, 1),
    ],
    "recent": [
        ("vm detection pushed:>2024-06-01", "updated", 1),
        ("anti-vm pushed:>2024-06-01", "updated", 1),
        ("vmware detection pushed:>2025-01-01", "updated", 1),
        ("virtualbox detection pushed:>2025-01-01", "updated", 1),
        ("sandbox evasion pushed:>2025-01-01", "updated", 1),
        ("anti-debug pushed:>2025-01-01", "updated", 1),
        ("anticheat pushed:>2025-06-01", "updated", 1),
        ("vm escape pushed:>2024-01-01", "updated", 1),
    ],
    "meta": [
        ("awesome anticheat", "stars", 1),
        ("awesome evasion", None, 1),
        ("awesome malware analysis", "stars", 1),
        ("awesome sandbox", None, 1),
        ("awesome vm", None, 1),
    ],
}

KNOWN = [
    "ayoubfaouzi/al-khaser",
    "LordNoteworthy/al-khaser",
    "a0rtega/pafish",
    "hfiref0x/VMCheck",
]


def run_phase(name):
    queries = PHASES[name]
    out = []
    print(f"== phase: {name} ==", flush=True)
    for (q, sort, pages) in queries:
        out.extend(search(q, sort, pages))
    path = os.path.join(DATA_DIR, f"raw_{name}.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    print(f"-> raw_{name}.json: {len(out)} kayit", flush=True)


def run_known():
    print("== bilinen efsaneler ==", flush=True)
    out = []
    for full in KNOWN:
        d = api("/repos/" + full)
        if d and d.get("full_name"):
            out.append(slim(d))
            print(f"  + {full}  yildiz={d.get('stargazers_count')}  fork={d.get('fork')}", flush=True)
        else:
            print(f"  - {full} bulunamadi", flush=True)
    with open(os.path.join(DATA_DIR, "raw_known.json"), "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    print(f"-> raw_known.json: {len(out)} kayit", flush=True)


if __name__ == "__main__":
    phase = sys.argv[1] if len(sys.argv) > 1 else "all"
    if phase == "known":
        run_known()
    elif phase == "all":
        for p in PHASES:
            run_phase(p)
        run_known()
    elif phase in PHASES:
        run_phase(phase)
    else:
        print("bilinmeyen phase:", phase)
        sys.exit(2)
