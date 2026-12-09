#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_meta_fill.py — kod-arama keşfinde bulunan yeni repolar için EKSİK metadata
(yildiz, dil, tarih) ceker: data/codesearch_meta.json. Kesintiye dayanikli:
data/codesearch_meta.json satir satir buyur, data/meta_fill_done.txt.
Token: scripts/.gh_token.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GE = os.path.join(HERE, "ai_tools", "GithubEater")
sys.path.insert(0, GE)
from gh_lib import GH  # noqa: E402

DATA = os.path.join(HERE, "data")
OUT = os.path.join(DATA, "codesearch_meta.json")
DONE_F = os.path.join(DATA, "meta_fill_done.txt")
TOKEN = open(os.path.join(HERE, ".gh_token")).read().strip()

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass


def pool_names():
    """Mevcut (v1+v2+v3) havuzda olmayan kod-arama repoları."""
    import glob
    have = set()
    for f in glob.glob(os.path.join(DATA, "raw_*.json")):
        try:
            j = json.load(open(f, encoding="utf-8"))
        except Exception:
            continue
        if isinstance(j, dict):
            items = j.get("items", [])
        elif isinstance(j, list):
            items = j
        else:
            items = []
        for it in items:
            if isinstance(it, dict) and it.get("full_name"):
                have.add(it["full_name"])
    for line in open(os.path.join(DATA, "expand_raw.jsonl"), encoding="utf-8"):
        try:
            j = json.loads(line)
        except Exception:
            continue
        if isinstance(j, dict) and j.get("full_name"):
            have.add(j["full_name"])
    cs = []
    seen = set()
    for line in open(os.path.join(DATA, "codesearch_raw.jsonl"), encoding="utf-8"):
        try:
            j = json.loads(line)
        except Exception:
            continue
        fn = j.get("full_name")
        if fn and fn not in seen:
            seen.add(fn)
            if fn not in have:
                cs.append(fn)
    return cs


def main():
    targets = pool_names()
    done = set()
    if os.path.exists(DONE_F):
        done = {l.strip() for l in open(DONE_F) if l.strip()}
    todo = [fn for fn in targets if fn not in done]
    print(f"hedef: {len(targets)} yeni repo | kalan: {len(todo)}", flush=True)

    gh = GH(token=TOKEN, log=lambda m: print(m, flush=True))
    n = 0
    for fn in todo:
        owner, repo = fn.split("/", 1)
        try:
            st, d, _ = gh.get(f"/repos/{owner}/{repo}", pool="core")
        except Exception as e:
            print(f"[{fn}] istisna {e}", flush=True)
            continue
        if st == 200 and isinstance(d, dict) and d.get("id"):
            rec = {
                "full_name": fn,
                "html_url": d.get("html_url"),
                "description": d.get("description"),
                "stargazers_count": d.get("stargazers_count", 0),
                "language": d.get("language"),
                "pushed_at": d.get("pushed_at"),
                "size": d.get("size"),
                "archived": d.get("archived"),
                "fork": d.get("fork"),
                "origin": "code_search_meta",
            }
            with open(OUT, "a", encoding="utf-8") as f:
                f.write(json.dumps(rec, ensure_ascii=False) + "\n")
            n += 1
        else:
            # silinmis/erisilemez repo: kayit düsmesin diye 0-bilgi isaretle
            with open(OUT, "a", encoding="utf-8") as f:
                f.write(json.dumps({"full_name": fn, "html_url": "https://github.com/" + fn,
                                    "description": None, "stargazers_count": 0,
                                    "language": None, "pushed_at": None,
                                    "origin": "code_search_meta", "gone": True},
                                   ensure_ascii=False) + "\n")
        with open(DONE_F, "a", encoding="utf-8") as f:
            f.write(fn + "\n")
        if n and n % 100 == 0:
            print(f"  ... {n} metadata çekildi", flush=True)
    print(f"bitti: {n} metadata", flush=True)


if __name__ == "__main__":
    main()
