#!/usr/bin/env python3
"""Artımlı analiz: catalog.json mevcut kayıtları korur, sadece YENI ham kartları işler.

- Ham dosya formatları desteklenir:
  1) sarmal: {"q": ..., "game": ..., "items": [...]}          (eski crawler'lar)
  2) düz kart: {"full_name": "owner/repo", "stars": ...}       (K6/K7 yeni format)
- Yeni depolar analyze.py'nin aynı filtre/skor fonksiyonlarından geçer.
- catalog.json'daki mevcut kayıtlar aynen korunur (kayıt-union).
- Kullanım: python3 scripts/analyze_stream.py [--offset N] (N = işlenen blok sayısı)
"""
import json
import sys
from pathlib import Path

ROOT = Path("/home/z/my-project")
sys.path.insert(0, str(ROOT / "scripts"))
import analyze as AZ  # aynı filtre/skor motoru

DATA = ROOT / "research" / "data"
RAW = DATA / "github_raw" / "search_repos.jsonl"
CAT = DATA / "catalog.json"
OFFSET_FILE = DATA / "github_raw" / ".stream_offset"


def iter_new_cards():
    """offset'ten itibaren yeni ham satırları oku; hem sarmal hem düz kart ver."""
    offset = 0
    if OFFSET_FILE.exists():
        try:
            offset = int(OFFSET_FILE.read_text().strip() or 0)
        except ValueError:
            offset = 0
    n = 0
    new_items = []
    with open(RAW, "r", encoding="utf-8", errors="replace") as f:
        for i, line in enumerate(f):
            if i < offset:
                continue
            n += 1
            line = line.strip()
            if not line:
                continue
            try:
                rec = json.loads(line)
            except json.JSONDecodeError:
                continue
            if "items" in rec and isinstance(rec.get("items"), list):
                for raw_it in rec["items"]:
                    if raw_it.get("full_name"):
                        new_items.append(raw_it)
            elif rec.get("full_name"):
                # K6/K7 düz kart; found_via sorgu bağlamı
                rec["_query"] = rec.get("found_via") or ""
                new_items.append(rec)
    return new_items, n, offset


def main():
    db = json.loads((DATA / "games_db.json").read_text())
    catalog_doc = json.loads(CAT.read_text())
    prev_repos = {r["repo"] for r in catalog_doc["repos"]}

    new_items, n_lines, offset = iter_new_cards()
    print(f"ham dosya: {n_lines} yeni satır (offset {offset}) → {len(new_items)} kart", flush=True)

    # yeni kartları normalize + zengin kayıt tercihi (analyze.py ile aynı mantık)
    repos = {}
    for raw_it in new_items:
        it = AZ.normalize_item(raw_it)
        fn = it.get("full_name")
        if not fn:
            continue
        if fn in repos:
            cur = repos[fn]
            if ((it.get("desc") or "").strip() and not (cur.get("desc") or "").strip()) \
               or ((it.get("stars") or 0) > (cur.get("stars") or 0)) \
               or (it.get("topics") and not cur.get("topics")):
                repos[fn] = it
        else:
            repos[fn] = it

    # eski katalogda olanlar atlanır (sadece yeni kalanlar işlenir)
    fresh = {fn: it for fn, it in repos.items() if fn not in prev_repos}
    print(f"bunlardan {len(repos) - len(fresh)} tanesi katalogda zaten var, {len(fresh)} yeni", flush=True)

    code_evidence_fns = set()
    added = noise = 0
    for fn, r in fresh.items():
        text = AZ.text_of(r)
        if AZ.HARD_NOISE.search(text):
            noise += 1
            continue
        games = set(r.get("_games", set()))
        matched = AZ.game_matches(db, text)
        if matched:
            games |= set(matched)
        if not games:
            rel, hits = AZ.relevance_score(text, r.get("topics") or [])
            if rel < 18 or not AZ.MMORPG_EVIDENCE.search(text):
                noise += 1
                continue
            games = {"Genel / Çoklu Oyun"}
        rel, hits = AZ.relevance_score(text, r.get("topics") or [])
        # found_via code: ise kod-kanıtı bonusu
        is_code = str(r.get("_query", "")).startswith("code:")
        if is_code:
            code_evidence_fns.add(fn)
        score = AZ.power_score(r, rel)
        if is_code:
            score = min(100, score + 4)
        if r.get("archived"):
            score = max(0, score - 6)
        d = AZ.days_since(r.get("pushed") or r.get("updated"))
        catalog_doc["repos"].append({
            "repo": fn,
            "url": r.get("url") or f"https://github.com/{fn}",
            "desc": (r.get("desc") or "").strip()[:250],
            "game": "; ".join(sorted(games)),
            "stars": r.get("stars") or 0,
            "forks": r.get("forks") or 0,
            "lang": r.get("lang"),
            "size_kb": r.get("size_kb") or 0,
            "is_fork": bool(r.get("is_fork")),
            "fork_parent": r.get("fork_parent"),
            "pushed": (r.get("pushed") or "")[:10],
            "days_old": d,
            "archived": bool(r.get("archived")),
            "topics": (r.get("topics") or [])[:8],
            "keywords": hits[:8],
            "code_evidence": is_code,
            "power": score,
            "tier": AZ.classify(score),
            "source": "github",
        })
        added += 1

    catalog_doc["repos"].sort(key=lambda x: -(x["power"] or 0))
    catalog_doc["generated"] = AZ.now_ts() if hasattr(AZ, "now_ts") else catalog_doc.get("generated")
    catalog_doc["stats"]["github_kept"] = len(catalog_doc["repos"])
    catalog_doc["stats"]["github_unique"] = catalog_doc["stats"].get("github_unique", 0) + len(fresh)
    CAT.write_text(json.dumps(catalog_doc, ensure_ascii=False))
    OFFSET_FILE.write_text(str(offset + n_lines))
    print(f"EKLENDI: +{added} depo (gürültü: {noise}, kod-kanıtlı: {len(code_evidence_fns)})", flush=True)
    print(f"KATALOG: {len(catalog_doc['repos'])}", flush=True)


if __name__ == "__main__":
    main()
