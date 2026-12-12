#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""evaluate_solver.py — THANOS_FIX captcha çözücüsünü gerçek test setinde ölçer.

Stratejiler (KB'nin ölçülen dağılımından türetilmiş sıralamayla):
  A tess_raw   : pytesseract ham (baseline — ölçülmüş hat dışı kontrol)
  B tess_chain : ölçülmüş CAPTCHA_COZUCU hattı: preprocess→char_boxes→tesseract
  C dddd_raw   : ddddocr ham görüntü
  D dddd_chain : ölçülmüş hat + ddddocr motoru
  E dddd_char  : ölçülmüş hat: preprocess→char_boxes→ddddocr kutu-kutu
  F ensemble   : C+D+E oylaması (çoğunluk; eşitlikte en kısa tahmin)
                 + tesseract ham dahil değil (ölçülmüş en düşük ağırlık)

Metrikler (kodla hesaplanır, ASLA elle yazılmaz):
  exact  = tahmin == etiket (tam eşleşme oranı)
  cacc   = karakter doğruluğu (Levenshtein normali)
  p95    : ms çözücü başına (P95 latency)
"""
import json
import os
import sys
import time
from collections import Counter, defaultdict

import cv2
import numpy as np
from PIL import Image

sys.path.insert(0, "/home/z/my-project/AI_TOOLS/GithubEater/results/hardcore_captcha/CAPTCHA_COZUCU/src")
from preprocessor import preprocess, char_boxes   # ölçülmüş hat (99.6K repo evreni)

import ddddocr
import pytesseract
from pytesseract import Output

SET = "/home/z/my-project/captcha_test/set"
OUT = "/home/z/my-project/captcha_test/results"
os.makedirs(OUT, exist_ok=True)

_TESS_CFG = "--psm 7 -c tessedit_char_whitelist=0123456789abcdefghijklmnopqrstuvwxyz"

_dddd = ddddocr.DdddOcr(show_ad=False)


def _norm(s):
    return "".join(c for c in str(s or "").strip().lower() if c in "0123456789abcdefghijklmnopqrstuvwxyz")


def s_tess_raw(gray):
    return pytesseract.image_to_string(Image.fromarray(gray), config=_TESS_CFG)


def s_tess_chain(gray):
    bw = preprocess(gray)
    parts = []
    for x, y, w, h in char_boxes(bw):
        crop = bw[y:y + h, x:x + w]
        t = pytesseract.image_to_string(
            Image.fromarray(crop), config="--psm 10 -c tessedit_char_whitelist=0123456789abcdefghijklmnopqrstuvwxyz")
        parts.append(_norm(t))
    return "".join(parts)


def s_dddd_raw(gray):
    return _dddd.classification(gray)


def s_dddd_chain(gray):
    bw = preprocess(gray)
    return _dddd.classification(bw)


def s_dddd_char(gray):
    bw = preprocess(gray)
    parts = []
    for x, y, w, h in char_boxes(bw):
        crop = bw[y:y + h, x:x + w]
        parts.append(_norm(_dddd.classification(crop)))
    return "".join(parts)


def levenshtein(a, b):
    if a == b:
        return 0
    if not a:
        return len(b)
    if not b:
        return len(a)
    prev = list(range(len(b) + 1))
    for i, ca in enumerate(a, 1):
        cur = [i]
        for j, cb in enumerate(b, 1):
            cur.append(min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (ca != cb)))
        prev = cur
    return prev[-1]


def majority_vote(*preds):
    cands = [p for p in preds if p]
    if not cands:
        return ""
    cnt = Counter(cands)
    best, n = cnt.most_common(1)[0]
    if n > len(cands) / 2:
        return best
    # eşitlik: en kısa (captcha etiketleri kısa taraftadır; uzun tahmin=gürültü)
    return min(cands, key=len)


def main():
    manifest = json.load(open(os.path.join(SET, "manifest.json")))
    strategies = {
        "A_tess_raw": s_tess_raw,
        "B_tess_chain": s_tess_chain,
        "C_dddd_raw": s_dddd_raw,
        "D_dddd_chain": s_dddd_chain,
        "E_dddd_char": s_dddd_char,
    }
    results = {k: defaultdict(lambda: {"exact": 0, "cacc_sum": 0.0, "ms": []}) for k in strategies}
    results["F_ensemble"] = defaultdict(lambda: {"exact": 0, "cacc_sum": 0.0, "ms": []})
    rows = []

    for item in manifest:
        gray = np.asarray(Image.open(os.path.join(SET, item["file"])).convert("L"))
        label = item["label"]
        preds = {}
        for name, fn in strategies.items():
            t0 = time.perf_counter()
            try:
                p = _norm(fn(gray))
            except Exception as e:
                p = ""
                print("  ! %s %s → %r" % (name, item["file"], e), file=sys.stderr)
            ms = (time.perf_counter() - t0) * 1000
            preds[name] = p
            r = results[name][item["style"]]
            r["exact"] += (p == label)
            d = levenshtein(p, label)
            r["cacc_sum"] += max(0.0, 1.0 - d / max(len(label), 1))
            r["ms"].append(ms)
        # F: oylama (C+D+E)
        t0 = time.perf_counter()
        fv = majority_vote(preds["C_dddd_raw"], preds["D_dddd_chain"], preds["E_dddd_char"])
        ms = (time.perf_counter() - t0) * 1000
        rf = results["F_ensemble"][item["style"]]
        rf["exact"] += (fv == label)
        d = levenshtein(fv, label)
        rf["cacc_sum"] += max(0.0, 1.0 - d / max(len(label), 1))
        rf["ms"].append(ms)
        rows.append({"file": item["file"], "label": label, "style": item["style"],
                     **{k: v for k, v in preds.items()}, "F_ensemble": fv})

    # özet (KODLA hesaplanır)
    summary = {}
    for name in list(strategies) + ["F_ensemble"]:
        tot_n = sum(r["exact"] for r in results[name].values())
        n = sum(len(r["ms"]) for r in results[name].values())
        all_ms = sorted(m for r in results[name].values() for m in r["ms"])
        summary[name] = {
            "exact": tot_n,
            "n": n,
            "exact_pct": round(100.0 * tot_n / n, 2),
            "cacc_pct": round(100.0 * sum(r["cacc_sum"] for r in results[name].values()) / n, 2),
            "p95_ms": int(all_ms[int(0.95 * len(all_ms))] if all_ms else 0),
            "mean_ms": int(sum(all_ms) / len(all_ms)) if all_ms else 0,
            "by_style": {st: {
                "exact_pct": round(100.0 * r["exact"] / len(r["ms"]), 2),
                "cacc_pct": round(100.0 * r["cacc_sum"] / len(r["ms"]), 2),
            } for st, r in results[name].items()},
        }

    with open(os.path.join(OUT, "results.json"), "w") as f:
        json.dump({"summary": summary, "rows": rows}, f, indent=1)
    print(json.dumps({k: {kk: vv for kk, vv in v.items() if kk != "by_style"}
                      for k, v in summary.items()}, indent=1))
    print("\n=== stil bazlı exact % (en iyi strateji vurgulu):")
    for st in ("s1_basic", "s2_noise", "s3_warp", "s4_lines", "s5_doodle"):
        line = "%-10s" % st
        for name in summary:
            line += " %s=%.1f" % (name.split("_")[0], summary[name]["by_style"][st]["exact_pct"])
        print(line)


if __name__ == "__main__":
    main()
