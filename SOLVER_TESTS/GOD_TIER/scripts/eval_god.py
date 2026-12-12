#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""eval_god.py — GOD motorunu ölçer.
Faz 1 (dev): her varyantın tek-başına skoru (teşhis) + ağırlık fit + 4 konsensüs
konfigi karşılaştırılır; en iyisi seçilir (SPLIT KURALI: ağırlık dev'den, ölçüm held-out'ta).
Faz 2 (held-out): seçilen konfig TEK koşuda ölçülür; karışıklık analizi ayrı dosyaya.
Kullanım:
  python3 eval_god.py dev     → dev sonuçları + results_god_dev.json + ağırlık tablosu
  python3 eval_god.py final   → held-out sonuçları + results_god_final.json
"""
import json
import os
import sys
import time
from collections import Counter, defaultdict

import numpy as np
from PIL import Image

sys.path.insert(0, "/home/z/my-project/scripts")
from god_solver import (VARIANT_NAMES, levenshtein, mbr, posvote, detect_style,
                         predict_bank, tess_pred, fit_weights, mbr_topk,
                         route_consensus, _norm)

BASE = "/home/z/my-project/captcha_test"
RES = os.path.join(BASE, "results")
os.makedirs(RES, exist_ok=True)

_MOST_COMMON = {  # karışıklık eşleri — analizde kullanılır, motora bilgi sızdırmaz
    "o": "0", "0": "o", "i": "l", "l": "i", "j": "i", "c": "s", "s": "c",
}


def run_phase(set_dir, tag, choose=None):
    manifest = json.load(open(os.path.join(set_dir, "manifest.json")))
    rows = []
    grays = []  # JSON'a girmeyen paralel gri-görüntü listesi (route_consensus için)
    t_all = time.perf_counter()
    for item in manifest:
        gray = np.asarray(Image.open(os.path.join(set_dir, item["file"])).convert("L"))
        t0 = time.perf_counter()
        bank = predict_bank(gray)
        ms = (time.perf_counter() - t0) * 1000
        grays.append(gray)
        rows.append({"file": item["file"], "label": item["label"],
                     "style": item["file"].split("/")[0], "bank": bank, "ms": round(ms, 1)})
    wall = time.perf_counter() - t_all

    # --- varyant teşhisi (dev'de)
    diag = {}
    for name in VARIANT_NAMES + ["tess_raw"]:
        hit = sum(1 for r in rows if r["bank"].get(name, "") == r["label"])
        bys = defaultdict(lambda: [0, 0])
        for r in rows:
            p = r["bank"].get(name, "")
            bys[r["style"]][0] += (p == r["label"])
            bys[r["style"]][1] += 1
        diag[name] = {"exact": hit, "n": len(rows), "exact_pct": round(100.0 * hit / len(rows), 2),
                      "by_style": {k: round(100.0 * a / b, 2) for k, (a, b) in bys.items()}}

    # --- stil-yönlendirme tablosu: dev teşhisinden her stilin en iyi 3 varyantı
    style_top = {}
    for st in ("s1_basic", "s2_noise", "s3_warp", "s4_lines", "s5_doodle"):
        ranked = sorted(VARIANT_NAMES,
                        key=lambda n2: -(diag.get(n2, {}).get("by_style", {}).get(st, 0)))
        style_top[st] = ranked[:3]

    # --- konsensüs konfigleri
    weights = fit_weights(rows) if tag == "dev" else None
    if tag == "final":
        wfile = os.path.join(RES, "god_weights.json")
        if os.path.exists(wfile):
            weights = json.load(open(wfile))["weights"]

    from PIL import Image as _Im  # noqa — route_consensus gri görüntü ister
    # style_top final'da dev'den dondurulmuş kullanılır
    sfile = os.path.join(RES, "god_style_top.json")
    if tag == "final" and os.path.exists(sfile):
        style_top = json.load(open(sfile))["style_top"]

    configs = {
        "unweighted_mbr": lambda b, gg: mbr(b),
        "weighted_mbr": lambda b, gg: mbr(b, weights),
        "mbr_topk6": lambda b, gg: mbr_topk(b, weights, 6),
        "mbr_topk4": lambda b, gg: mbr_topk(b, weights, 4),
        "mbr_topk3": lambda b, gg: mbr_topk(b, weights, 3),
        "mbr_topk2": lambda b, gg: mbr_topk(b, weights, 2),
        "route_consensus": lambda b, gg: route_consensus(gg, b, weights, style_top),
    }
    if tag == "final":
        assert choose, "final fazında konfig adı gerekir (dev'den seçilen)"
        configs = {choose: configs[choose]}

    out_cfg = {}
    for cname, fn in configs.items():
        per = defaultdict(lambda: {"exact": 0, "cacc": 0.0, "n": 0})
        preds = []
        for r, gg in zip(rows, grays):
            p = fn(r["bank"], gg)
            preds.append(p)
            st = r["style"]
            per[st]["exact"] += (p == r["label"])
            d = levenshtein(p, r["label"])
            per[st]["cacc"] += max(0.0, 1.0 - d / max(len(r["label"]), 1))
            per[st]["n"] += 1
        tot = sum(v["exact"] for v in per.values())
        n = sum(v["n"] for v in per.values())
        out_cfg[cname] = {
            "exact": tot, "n": n, "exact_pct": round(100.0 * tot / n, 2),
            "cacc_pct": round(100.0 * sum(v["cacc"] for v in per.values()) / n, 2),
            "by_style": {k: {"exact_pct": round(100.0 * v["exact"] / v["n"], 2),
                             "cacc_pct": round(100.0 * v["cacc"] / v["n"], 2)}
                         for k, v in per.items()},
            "wall_s": round(wall, 1),
            "ms_mean": round(sum(r["ms"] for r in rows) / len(rows), 1),
        }
        for r, p in zip(rows, preds):
            r["final_pred"] = p if cname == (choose or "weighted_mbr") else r.get("final_pred")

    result = {"tag": tag, "set": set_dir, "n": len(rows),
              "variants_diag": diag, "weights": weights,
              "configs": out_cfg}
    fn_out = os.path.join(RES, "results_god_%s.json" % tag)
    with open(fn_out, "w") as f:
        json.dump(result | {"rows": rows}, f, indent=1)

    # --- konsol özeti
    print("[%s] n=%d  wall=%.1fs  bank_ms=%.1f" % (tag, len(rows), wall, out_cfg and list(out_cfg.values())[0]["ms_mean"]))
    print("— varyant tek-başına exact% (top10):")
    for name, d in sorted(diag.items(), key=lambda kv: -kv[1]["exact_pct"])[:10]:
        print("   %-14s %6.2f  %s" % (name, d["exact_pct"],
              " ".join("%s=%.0f" % (s.replace("s", ""), v) for s, v in d["by_style"].items())))
    print("— konsensüs konfigleri:")
    for cname, c in out_cfg.items():
        print("   %-18s exact=%6.2f  cacc=%6.2f  %s" % (
            cname, c["exact_pct"], c["cacc_pct"],
            " ".join("%s=%.0f" % (s.replace("s", ""), v["exact_pct"]) for s, v in c["by_style"].items())))
    if tag == "dev":
        with open(os.path.join(RES, "god_weights.json"), "w") as f:
            json.dump({"weights": weights, "style_top": style_top,
                       "note": "dev(seed42) üzerinde fit — final ölçümü held-out(seed2027)'da dondurulmuş kullanır"}, f, indent=1)
        print("\nAğırlıklar + style_top → god_weights.json kaydedildi")
    return fn_out


def _most_pred(bank, weights):
    return mbr(bank, weights)


def main():
    phase = sys.argv[1] if len(sys.argv) > 1 else "dev"
    if phase == "dev":
        run_phase(os.path.join(BASE, "set"), "dev")
    elif phase == "final":
        choose = sys.argv[2] if len(sys.argv) > 2 else None
        run_phase(os.path.join(BASE, "set2"), "final", choose=choose)
    else:
        raise SystemExit("faz: dev | final [konfig]")


if __name__ == "__main__":
    main()
