#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""exp_decode.py — önbellek üzerinde konsensüs yapılarını karşılaştır (CNN çalıştırmaz).

Aday kümeleri:
  greedy   : her görünümün (motor×varyant) maskeli greedy dizisi
  beam     : greedy + her görünümün beam k-best'i
  nb       : greedy + tek-düzenleme komşuları (ikame/silme/ekleme)
Puanlama (mbr_likelihood): Σ_v logP(c | görünüm v) [+ lam·|c|] [/ |c|]

Kullanım:
  python exp_decode.py --set set --models common,old --mode nb --lam 0.5
  python exp_decode.py --set set --recall        # aday kapsamı tanısı
"""
import argparse
import json
import os
import sys
import time
from collections import Counter

import numpy as np

sys.path.insert(0, "/home/z/my-project/scripts")
import god_decoder as gd  # noqa: E402
import god_solver as gs  # noqa: E402

CACHE = "/home/z/my-project/captcha_test/cache"
MODELS = ("common", "beta")  # common = common_old.onnx (varsayılan), beta = common.onnx
VARIANTS = gs.VARIANT_NAMES


def load_set(name):
    meta = json.load(open(os.path.join(CACHE, "%s_labels.json" % name)))
    views = {}
    for m in MODELS:
        for v in VARIANTS:
            fp = os.path.join(CACHE, "%s_%s_%s.npy" % (name, m, v))
            if os.path.exists(fp):
                views[(m, v)] = np.load(fp)
    return meta, views


def levenshtein_mbr(preds):
    """v2'nin konsensüsü: Levenshtein medoidu (ağırlıksız)."""
    cand = [p for p in preds if p]
    if not cand:
        return ""
    return min(cand, key=lambda c: sum(gs.levenshtein(c, o) for o in cand))


def cacc(preds, labels):
    tot = hit = 0
    for p, l in zip(preds, labels):
        tot += len(l)
        hit += sum(1 for a, b in zip(p, l) if a == b)
    return 100.0 * hit / tot


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--set", default="set")
    ap.add_argument("--models", default="common,old")
    ap.add_argument("--mode", default="greedy", choices=["greedy", "beam", "nb", "beam+nb", "lev", "levtop3"])
    ap.add_argument("--norm", type=float, default=0.0)
    ap.add_argument("--lam", type=float, default=0.0)
    ap.add_argument("--beamk", type=int, default=5)
    ap.add_argument("--recall", action="store_true")
    ap.add_argument("--typo", action="store_true", help="tipografik 0/o kuralını son tahmine uygula")
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    meta, views = load_set(args.set)
    labels, styles = meta["labels"], meta["styles"]
    models = args.models.split(",")
    keys = [k for k in views if k[0] in models]
    N = len(labels)
    t0 = time.time()
    preds, n_cand, rec = [], [], Counter()
    for i in range(N):
        cands, vs, greedy_preds = set(), [], {}
        for key in keys:
            lp = gd.to_log(views[key][i])
            g = gd.greedy(lp)
            greedy_preds[key] = g
            cands.add(g)
            vs.append((key, lp))
            if "beam" in args.mode:
                cands.update(t for t, _ in gd.beam(lp, k=args.beamk))
            if "nb" in args.mode:
                cands |= gd.neighbors(lp, g)
        if args.mode == "lev":
            pred = levenshtein_mbr(list(greedy_preds.values()))
        elif args.mode == "levtop3":
            w = json.load(open("/home/z/my-project/captcha_test/results/god_weights.json"))["weights"]
            ks = sorted(greedy_preds, key=lambda k: -w.get(k[1], 0.0))[:3]
            pred = levenshtein_mbr([greedy_preds[k] for k in ks])
        else:
            pred, _ = gd.mbr_likelihood(list(cands), vs, norm=args.norm, lam=args.lam)
        if args.typo and pred:
            from PIL import Image
            gray = np.asarray(Image.open(os.path.join("/home/z/my-project/captcha_test", args.set, meta["files"][i])).convert("L"))
            pred, _ = gd.typographic_zero_o(gray, pred)
        preds.append(pred)
        n_cand.append(len(cands))
        if args.recall:
            rec["gt_in_cands"] += labels[i] in cands
            rec["gt_in_greedy"] += labels[i] in set(greedy_preds.values())
    exact = sum(p == l for p, l in zip(preds, labels))
    by = {}
    for p, l, s in zip(preds, labels, styles):
        d = by.setdefault(s, [0, 0])
        d[0] += p == l
        d[1] += 1
    tag = "%s | %s | %s norm=%g lam=%g%s" % (args.set, "+".join(models), args.mode, args.norm, args.lam, " typo" if args.typo else "")
    print("%-58s exact %5.2f%% (%d/%d)  cacc %5.2f%%  %s  %.0f sn" % (
        tag, 100.0 * exact / N, exact, N, cacc(preds, labels),
        " ".join("%s=%.1f" % (k.split("_")[0], 100.0 * v[0] / v[1]) for k, v in sorted(by.items())), time.time() - t0))
    if args.recall:
        print("   aday kapsamı: doğru dizi greedy çıktılarında %d/%d, tüm adaylarda %d/%d  (ort. aday sayısı %.0f)" % (
            rec["gt_in_greedy"], N, rec["gt_in_cands"], N, np.mean(n_cand)))
    if not args.quiet:
        out = {"set": args.set, "models": models, "mode": args.mode, "norm": args.norm, "lam": args.lam,
               "typo": bool(args.typo),
               "exact": exact, "n": N, "exact_pct": 100.0 * exact / N, "cacc_pct": cacc(preds, labels),
               "by_style": {k: 100.0 * v[0] / v[1] for k, v in sorted(by.items())},
               "preds": preds}
        os.makedirs("/home/z/my-project/captcha_test/results/exp", exist_ok=True)
        fp = "/home/z/my-project/captcha_test/results/exp/%s_%s_%s_n%g_l%g%s.json" % (
            args.set, "-".join(models), args.mode.replace("+", "p"), args.norm, args.lam, "_typo" if args.typo else "")
        json.dump(out, open(fp, "w"))


if __name__ == "__main__":
    main()
