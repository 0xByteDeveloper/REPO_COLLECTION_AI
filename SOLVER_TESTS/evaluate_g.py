#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""evaluate_g.py — G stratejisi: hafif denoise (medyan 3) → ddddocr ham.
D tablo bulgusunun ardından: OTSU/morfoloji CNN'e zarar veriyor; gürültüye
karşı yalnız hafif medyan süzgeci denenecek. Sonuçlar results_g.json'a."""
import json
import os
import sys
import time

import cv2
import numpy as np
from PIL import Image

sys.path.insert(0, "/home/z/my-project/scripts")
from evaluate_solver import levenshtein, _norm, SET, _dddd


def s_g(gray):
    den = cv2.medianBlur(gray, 3)
    return _norm(_dddd.classification(den))


def s_h(gray):
    """H: adaptif — arka plan gürültü oranı yüksekse medyan, değilse ham."""
    bg = np.median(gray)
    mad = float(np.mean(np.abs(gray.astype(np.int16) - bg)))
    img = cv2.medianBlur(gray, 3) if mad > 18 else gray
    return _norm(_dddd.classification(img))


def main():
    manifest = json.load(open(os.path.join(SET, "manifest.json")))
    out = {}
    rows = []
    for name, fn in (("G_dddd_denoise", s_g), ("H_dddd_adaptive", s_h)):
        st = {}
        for item in manifest:
            gray = np.asarray(Image.open(os.path.join(SET, item["file"])).convert("L"))
            t0 = time.perf_counter()
            p = fn(gray)
            ms = (time.perf_counter() - t0) * 1000
            d = levenshtein(p, item["label"])
            r = st.setdefault(item["style"], {"exact": 0, "cacc": 0.0, "ms": [], "n": 0})
            r["exact"] += (p == item["label"])
            r["cacc"] += max(0.0, 1.0 - d / max(len(item["label"]), 1))
            r["ms"].append(ms)
            r["n"] += 1
            rows.append({"strat": name, "file": item["file"], "label": item["label"],
                         "pred": p, "ms": round(ms, 1)})
        tot = sum(r["exact"] for r in st.values())
        n = sum(r["n"] for r in st.values())
        out[name] = {
            "exact": tot, "n": n, "exact_pct": round(100.0 * tot / n, 2),
            "cacc_pct": round(100.0 * sum(r["cacc"] for r in st.values()) / n, 2),
            "mean_ms": round(sum(m for r in st.values() for m in r["ms"]) / n, 1),
            "by_style": {k: {"exact_pct": round(100.0 * v["exact"] / v["n"], 2)}
                         for k, v in st.items()},
        }
    with open("/home/z/my-project/captcha_test/results/results_g.json", "w") as f:
        json.dump({"summary": out, "rows": rows}, f, indent=1)
    print(json.dumps(out, indent=1))


if __name__ == "__main__":
    main()
