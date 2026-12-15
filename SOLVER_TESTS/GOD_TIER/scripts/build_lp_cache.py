#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""build_lp_cache.py — her test görüntüsü × varyant × motor için maskeli CTC olasılıklarını önbelleğe al.

Kod çözme deneyleri (greedy / beam / olasılık-MBR) CNN'i tekrar çalıştırmadan,
önbellek üzerinden saniyeler içinde karşılaştırılabilir. Tüm test görüntüleri
aynı boyutta olduğundan her varyantın T'si sabittir → (N, T, 37) yığını.

Kullanım: python build_lp_cache.py --models common,beta [set|set2]
"""
import argparse
import json
import os
import sys
import time

import numpy as np
from PIL import Image

sys.path.insert(0, "/home/z/my-project/scripts")
import god_decoder as gd  # noqa: E402
import god_solver as gs  # noqa: E402  (varyant bankası: VARIANTS)

ROOT = "/home/z/my-project"
OUT = os.path.join(ROOT, "captcha_test", "cache")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--models", default="common,beta")
    ap.add_argument("sets", nargs="*")
    args = ap.parse_args()
    # "common" = ddddocr varsayılanı (common_old.onnx); "beta" = common.onnx
    decoders = {"common": gd.DDec(False), "beta": gd.DDec(True)}
    decoders = {k: v for k, v in decoders.items() if k in args.models.split(",")}
    for setname in args.sets or ["set", "set2"]:
        sd = os.path.join(ROOT, "captcha_test", setname)
        man = json.load(open(os.path.join(sd, "manifest.json")))
        grays = [np.asarray(Image.open(os.path.join(sd, e["file"])).convert("L")) for e in man]
        os.makedirs(OUT, exist_ok=True)
        t0 = time.time()
        for mname, dec in decoders.items():
            for vname, fn in gs.VARIANTS:
                ps = [dec.probs(fn(g)) for g in grays]
                T = ps[0].shape[0]
                assert all(p.shape[0] == T for p in ps), vname
                np.save(os.path.join(OUT, "%s_%s_%s.npy" % (setname, mname, vname)),
                        np.stack(ps).astype(np.float16))
            print("%s/%s bitti %.0f sn" % (setname, mname, time.time() - t0), flush=True)
        with open(os.path.join(OUT, "%s_labels.json" % setname), "w") as f:
            json.dump({"labels": [e["label"] for e in man], "styles": [e["style"] for e in man],
                       "files": [e["file"] for e in man]}, f)
        print("%s: %d görüntü, %d varyant × %d motor → %s" % (setname, len(man), len(gs.VARIANTS), len(decoders), OUT))


if __name__ == "__main__":
    main()
