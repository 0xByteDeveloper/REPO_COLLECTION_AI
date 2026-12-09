#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
parti1_batch.py — PARTİ 1: ilk ~2000 repo — indir + tek tek analiz + çıkarım kalıcılaştır.
ProjectGuided.md Madde 1.1'in mekanik gerçeklemesi:
  seçim: favorite.md (500) önce → LEGENDS → havuz kw-skoru sırası → 2000'e tamamla
  indirme: GithubEater kota-dışı raw CDN (ağaç için repo başına 2 API çağrısı)
  analiz: 17 aile imza motoru (phase2_extract'ten) + kanıt (dosya:satır + snippet)
  kalıcılık: data/parti1_findings.jsonl (repo başına 1 jsonl satırı)
  depolama kuralı: diske kalınacak kaynak dosyalar için bütçe = başlangıç boş alanının %80'i;
  bulgu deposu (jsonl) daima yazılır. Kesintiye dayanıklı: parti1_done.txt.
Çalıştırma:  nohup python3 parti1_batch.py --target 2000 &    (izleme: parti1_status.json)
"""
import argparse
import json
import os
import re
import shutil
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import phase2_extract as p2  # pool_index, kw_score, pick_files, scan_text, LEGENDS, TOKEN

from gh_lib import GH  # noqa: E402

DATA = os.path.join(HERE, "data")
DONE_F = os.path.join(DATA, "parti1_done.txt")
FIND_F = os.path.join(DATA, "parti1_findings.jsonl")
LOG_F = os.path.join(DATA, "parti1_log.txt")
STATUS_F = os.path.join(DATA, "parti1_status.json")
KEEP_DIR = os.path.join(DATA, "parti1_files")
FAV_MD = os.path.join(HERE, "..", "download", "favorite.md")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

KEEPER_MIN_FAMILIES = 6   # bu kadar aile kanıtı olan repoların kaynağı diske kalır
WRITE_LOCK = threading.Lock()
KEEP_BYTES = [0]
FREE_START = None
KEEP_BUDGET = 0


# ---------------------------------------------------------------- seçim
def favorite_names():
    """favorite.md — en iyi 500'ün repo adları (sıra korunur)."""
    out = []
    try:
        txt = open(FAV_MD, encoding="utf-8").read()
    except Exception:
        return out
    for line in txt.split("\n"):
        if not line.startswith("- **"):
            continue
        m = re.search(r"https://github\.com/([\w.\-]+/[\w.\-]+)", line)
        if m:
            fn = m.group(1)
            if fn not in out:
                out.append(fn)
    return out


def select_parti(idx, target):
    sel = []
    fav = [fn for fn in favorite_names() if fn in idx]
    for fn in fav:
        if fn not in sel:
            sel.append(fn)
    for fn in p2.LEGENDS:
        if fn in idx and fn not in sel:
            sel.append(fn)
    # sonra: havuz kalanı kw-skoruyla (yıldız + anahtar + dil) — kalite önce
    remain = [fn for fn in idx if fn not in sel]
    scored = sorted(remain, key=lambda fn: -p2.kw_score(idx[fn]))
    for fn in scored:
        if len(sel) >= target:
            break
        sel.append(fn)
    return sel[:target]


# ---------------------------------------------------------------- disk bekçisi
def disk_guard_ok():
    """Kalıcı kaynak yazımı için bütçe: başlangıç boş alanının %80'i."""
    return KEEP_BYTES[0] < KEEP_BUDGET and FREE_START is not None


def keep_file(fn, path, data):
    if not disk_guard_ok():
        return
    with WRITE_LOCK:
        try:
            dest = os.path.join(KEEP_DIR, fn.replace("/", "__"), path.replace("/", "__"))
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            with open(dest, "wb") as f:
                f.write(data)
            KEEP_BYTES[0] += len(data)
        except OSError:
            pass


# ---------------------------------------------------------------- repo işleme
def process_repo(gh, fn, rec, keep_if_good):
    """phase2_extract.process_repo'nun parti sürümü: bulgu + (koşullu) kaynak kalıcılığı."""
    owner, repo = fn.split("/", 1)
    st, info, _ = gh.get(f"/repos/{owner}/{repo}", pool="core")
    if st != 200 or not isinstance(info, dict):
        return {"repo": fn, "error": f"repo bilgisi HTTP {st}"}
    ref = info.get("default_branch") or "master"
    st, tr, _ = gh.get(f"/repos/{owner}/{repo}/git/trees/{ref}?recursive=1", pool="core")
    if st != 200 or not isinstance(tr, dict):
        return {"repo": fn, "error": f"ağaç HTTP {st}"}
    tree = [t for t in tr.get("tree", []) if t.get("type") == "blob"]
    paths = p2.pick_files(tree)
    findings = {}
    n_bytes = 0
    lock = threading.Lock()
    cache = {}  # path -> bytes (yalnız keep_if_good adaylarında)
    cache_lock = threading.Lock()

    def work(p):
        nonlocal n_bytes
        try:
            data = p2.fetch_raw(gh, owner, repo, ref, p)
        except Exception:
            data = None
        if not data:
            return
        try:
            text = data.decode("utf-8", "replace")
        except Exception:
            return
        with lock:
            n_bytes += len(data)
        if keep_if_good:
            with cache_lock:
                cache[p] = data
        res = p2.scan_text(text, p)
        if res:
            with lock:
                for fam, ev in res.items():
                    findings.setdefault(fam, []).extend(
                        {"file": p, "line": ln, "snippet": sn} for ln, sn in ev)

    with ThreadPoolExecutor(max_workers=10) as ex:
        list(ex.map(work, paths))

    out = {
        "repo": fn,
        "stars": rec.get("stars"),
        "lang": rec.get("lang"),
        "pushed": rec.get("pushed"),
        "desc": rec.get("desc"),
        "branch": ref,
        "tree_files": len(tree),
        "files_scanned": len(paths),
        "bytes": n_bytes,
        "families": {p2.FAMILIES[k][0]: v[:6] for k, v in findings.items()},
        "n_families": len(findings),
        "parti": 1,
    }
    if keep_if_good and out["n_families"] >= KEEPER_MIN_FAMILIES:
        with cache_lock:
            kept = list(cache.items())
        for p, d in kept:
            keep_file(fn, p, d)
        out["source_kept"] = len(kept)
    return out


def logline(msg):
    with open(LOG_F, "a", encoding="utf-8") as f:
        f.write(msg + "\n")
    print(msg, flush=True)


def write_status(d):
    tmp = STATUS_F + ".tmp"
    json.dump(d, open(tmp, "w", encoding="utf-8"), ensure_ascii=False)
    os.replace(tmp, STATUS_F)


# ---------------------------------------------------------------- ana
def main():
    global FREE_START, KEEP_BUDGET
    ap = argparse.ArgumentParser()
    ap.add_argument("--target", type=int, default=2000)
    ap.add_argument("--limit", type=int, default=0, help="bu koşuda en fazla N repo (0=sınırsız)")
    ap.add_argument("--no-keep", action="store_true", help="kaynak diske kalıcı yazılmasın")
    args = ap.parse_args()

    os.makedirs(DATA, exist_ok=True)
    FREE_START = shutil.disk_usage(HERE).free
    KEEP_BUDGET = int(FREE_START * 0.80)  # kullanıcı kuralı: depolamanın %80'ine kadar
    logline(f"[parti1] başlangıç: boş disk {FREE_START/1e9:.1f} GB, kalıcı kaynak bütçesi "
            f"{KEEP_BUDGET/1e9:.1f} GB, hedef {args.target}")

    idx = p2.pool_index()
    sel = select_parti(idx, args.target)
    logline(f"[parti1] seçim: {len(sel)} repo | favorite önce, sonra kw-skoru")

    done = set()
    if os.path.exists(DONE_F):
        done = {l.strip() for l in open(DONE_F) if l.strip()}
    gh = GH(token=p2.TOKEN, log=lambda m: print(m, flush=True))

    n_new, n_err, n_hit = 0, 0, 0
    for i, fn in enumerate(sel):
        if fn in done:
            continue
        if args.limit and n_new >= args.limit:
            break
        keep = not args.no_keep
        try:
            res = process_repo(gh, fn, idx.get(fn) or {}, keep)
        except Exception as e:
            res = {"repo": fn, "error": str(e)}
        with open(FIND_F, "a", encoding="utf-8") as f:
            f.write(json.dumps(res, ensure_ascii=False) + "\n")
        with open(DONE_F, "a", encoding="utf-8") as f:
            f.write(fn + "\n")
        n_new += 1
        if res.get("error"):
            n_err += 1
        nf = res.get("n_families", 0)
        if nf > 0:
            n_hit += 1
        logline(f"[{i+1}/{len(sel)}] {fn}: {nf} aile | {res.get('files_scanned', 0)} dosya | "
                f"{res.get('bytes', 0)//1024} KB"
                + (f" | KAYNAK SAKLANDI {res['source_kept']}" if res.get("source_kept") else "")
                + (f" | HATA: {res['error']}" if res.get("error") else ""))
        write_status({
            "parti": 1, "selected": len(sel), "processed_new": n_new, "errors": n_err,
            "repos_with_findings": n_hit, "done_total": len(done) + n_new,
            "kept_bytes": KEEP_BYTES[0], "keep_budget": KEEP_BUDGET,
            "last_repo": fn, "ts": time.time(),
        })
    logline(f"[parti1] koşu sonu: {n_new} yeni repo, {n_err} hata, {n_hit} bulgulu repo")


if __name__ == "__main__":
    main()
