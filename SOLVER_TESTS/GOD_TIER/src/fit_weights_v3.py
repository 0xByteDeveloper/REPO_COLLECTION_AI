#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""fit_weights_v3.py — varyant ağırlıklarını MASKELENMİŞ kod çözmeyle dev'de yeniden fit et.

v2 ağırlıkları (god_weights.json) maskesiz greedy'den geliyordu. v3'te kod çözmeyi biz
yaptığımız için (alfabe maskesi) her görünümün (motor×varyant) dev başarısı değişti.
Bu betik:
  fit  : dev (set) üzerinde her görünümün maskeli greedy exact oranını ölçer,
         ağırlık = 0.5 + oran (v2 ile aynı formül), k (üst görünüm sayısı) taraması yapar,
         sonuçları god_weights_v3.json'a yazar. Yalnızca dev'e bakar.
  eval : verilen ağırlık dosyası ve k ile bir seti ölçer (held-out / kör / temiz için).

Kullanım:
  python fit_weights_v3.py fit
  python fit_weights_v3.py eval set2 common 3 --typo
"""
import json
import os
import sys
from collections import Counter

import numpy as np
from PIL import Image

sys.path.insert(0, "/home/z/my-project/scripts")
import exp_decode as xd  # noqa: E402  (load_set, levenshtein_mbr)
import god_decoder as gd  # noqa: E402
import god_solver as gs  # noqa: E402

RES = "/home/z/my-project/captcha_test/results"
WFILE = os.path.join(RES, "god_weights_v3.json")
MODEL_SETS = {"common": ("common",), "beta": ("beta",), "common+beta": ("common", "beta")}


def view_preds(meta, views, models):
    """{key: [tahmin_i]} — her görünümün maskeli greedy dizisi."""
    out = {}
    for key, arr in views.items():
        if key[0] not in models:
            continue
        out[key] = [gd.greedy(gd.to_log(arr[i])) for i in range(len(meta["labels"]))]
    return out


def consensus(preds, weights, k):
    keys = [k2 for k2, p in preds.items() if p]
    keys.sort(key=lambda n2: -(weights or {}).get(n2, 1.0))
    return xd.levenshtein_mbr([preds[n2] for n2 in keys[:k]]) if keys else ""


def evaluate(meta, vp, weights, k, typo, setname):
    preds = []
    for i in range(len(meta["labels"])):
        p = consensus({key: v[i] for key, v in vp.items()}, weights, k)
        if typo and p:
            gray = np.asarray(Image.open(os.path.join("/home/z/my-project/captcha_test", setname, meta["files"][i])).convert("L"))
            p, _ = gd.typographic_zero_o(gray, p)
        preds.append(p)
    labels = meta["labels"]
    exact = sum(p == l for p, l in zip(preds, labels))
    by = {}
    for p, l, s in zip(preds, labels, meta["styles"]):
        d = by.setdefault(s, [0, 0])
        d[0] += p == l
        d[1] += 1
    return exact, len(labels), {s2: round(100.0 * v[0] / v[1], 2) for s2, v in sorted(by.items())}, preds


def fit():
    meta, views = xd.load_set("set")
    labels = meta["labels"]
    weights = {}
    vp_all = view_preds(meta, views, ("common", "beta"))
    for key, pr in vp_all.items():
        weights["%s:%s" % key] = round(0.5 + np.mean([p == l for p, l in zip(pr, labels)]), 6)
    print("tek görünüm exact (dev, maskeli greedy) — en iyi 12:")
    for key, pr in sorted(vp_all.items(), key=lambda kv: -np.mean([p == l for p, l in zip(kv[1], labels)]))[:12]:
        print("   %-8s %-14s %.2f" % (key[0], key[1], 100.0 * np.mean([p == l for p, l in zip(pr, labels)])))
    table = {}
    for ms, models in MODEL_SETS.items():
        vp = view_preds(meta, views, models)
        w = {k2: weights["%s:%s" % k2] for k2 in vp}  # anahtar: (motor, varyant) demeti
        for k in (1, 2, 3, 4, 5, 6, 8, 12, 18, 24, 36):
            if k > len(vp):
                continue
            for typo in (False, True):
                e, n, by, _ = evaluate(meta, vp, w, k, typo, "set")
                table["%s|%d|%d" % (ms, k, int(typo))] = round(100.0 * e / n, 2)
        print("%-12s" % ms, "  ".join("k=%d:%.1f/%.1f" % (k, table.get("%s|%d|0" % (ms, k), float("nan")),
                                                        table.get("%s|%d|1" % (ms, k), float("nan")))
                                     for k in (1, 2, 3, 4, 5, 6, 8, 12, 18, 24, 36) if "%s|%d|1" % (ms, k) in table),
              "(düz/tipografik)")
    json.dump({"weights": weights, "dev_table": table,
               "note": "dev (tohum 42) üzerinde maskeli greedy ile fit; formül v2 ile aynı: 0.5 + exact oranı"},
              open(WFILE, "w"), indent=1)
    print("yazıldı:", WFILE)


def main():
    if sys.argv[1] == "fit":
        fit()
        return
    setname, ms, k = sys.argv[2], sys.argv[3], int(sys.argv[4])
    typo = "--typo" in sys.argv
    meta, views = xd.load_set(setname)
    w = {(tuple(k2.split(":", 1))): v for k2, v in json.load(open(WFILE))["weights"].items()}  # "motor:varyant" → demet
    vp = view_preds(meta, views, MODEL_SETS[ms])
    e, n, by, preds = evaluate(meta, vp, w, k, typo, setname)
    print("%-5s %-12s k=%-2d%s exact %.2f%% (%d/%d)  %s" % (
        setname, ms, k, " typo" if typo else "", 100.0 * e / n, e, n,
        " ".join("%s=%.1f" % (s2.split("_")[0], v) for s2, v in by.items())))
    out = RES + "/exp/%s_%s_levtop%d_v3w%s.json" % (setname, ms.replace("+", "-"), k, "_typo" if typo else "")
    json.dump({"set": setname, "models": ms, "mode": "levtop_v3w", "k": k, "typo": typo, "exact": e, "n": n,
               "exact_pct": 100.0 * e / n, "by_style": by, "preds": preds}, open(out, "w"))


if __name__ == "__main__":
    main()
