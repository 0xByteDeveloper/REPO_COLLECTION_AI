#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""eval_specialist.py — dağılım-içi uzman CRNN'nin bir test seti üzerinde ölçümü.

Kullanım: python eval_specialist.py [set|set2|set3] [--out dosya.json]
Not: uzman model, test üreteciyle AYNI draw_word kodundan (farklı tohumla) eğitildi;
sonuç "bu üretecin dağılımında öğrenilmiş model" başarısıdır, gerçek dünya başarısı değildir.
"""
import importlib.util
import json
import os
import sys
import time

import numpy as np
import torch
from PIL import Image

ROOT = "/home/z/my-project"
sys.path.insert(0, os.path.join(ROOT, "scripts"))
import train_crnn_specialist as tr  # noqa: E402  (CRNN, prep, greedy)


def main():
    sets = [a for a in sys.argv[1:] if not a.startswith("--")] or ["set"]
    out_arg = [a for a in sys.argv[1:] if a.startswith("--out=")]
    model_arg = [a for a in sys.argv[1:] if a.startswith("--model=")]
    model_path = model_arg[0].split("=", 1)[1] if model_arg else os.path.join(ROOT, "captcha_test", "models", "crnn_specialist.pt")
    torch.set_num_threads(1)
    ck = torch.load(model_path, map_location="cpu", weights_only=False)
    IN_H, IN_W = ck.get("h", 48), ck.get("w", 128)  # kontrol noktasının girdi boyutu (eski model: 48x128)
    model = tr.CRNN(hin=IN_H, win=IN_W)
    model.load_state_dict(ck["state_dict"])
    model.eval()
    allres = {}
    for setname in sets:
        sd = os.path.join(ROOT, "captcha_test", setname)
        man = json.load(open(os.path.join(sd, "manifest.json")))
        ok, tot_chars, hit_chars, ms = 0, 0, 0, []
        by, errs = {}, []
        preds = []
        for e in man:
            arr = np.asarray(Image.open(os.path.join(sd, e["file"])).convert("L"))
            x = torch.from_numpy(tr.prep(arr, h=IN_H, w=IN_W)).unsqueeze(0).unsqueeze(0)
            t0 = time.perf_counter()
            with torch.no_grad():
                pred = tr.greedy(model(x)[0])
            ms.append((time.perf_counter() - t0) * 1000.0)
            preds.append(pred)
            hit = pred == e["label"]
            ok += hit
            tot_chars += len(e["label"])
            hit_chars += sum(1 for a, b in zip(pred, e["label"]) if a == b)
            d = by.setdefault(e["style"], [0, 0])
            d[0] += hit
            d[1] += 1
            if not hit:
                errs.append({"file": e["file"], "style": e["style"], "label": e["label"], "pred": pred})
        res = {"set": setname, "model": "crnn_specialist %dx%d (train_seed %s, %d adım × batch %d)" % (
            IN_W, IN_H, ck["train_seed"], ck["steps"], ck["bs"]), "n": len(man), "exact": ok,
            "exact_pct": round(100.0 * ok / len(man), 2), "cacc_pct": round(100.0 * hit_chars / tot_chars, 2),
            "by_style": {k: round(100.0 * v[0] / v[1], 2) for k, v in sorted(by.items())},
            "latency_ms": {"mean": round(float(np.mean(ms)), 2), "p50": round(float(np.percentile(ms, 50)), 2),
                           "p95": round(float(np.percentile(ms, 95)), 2)},
            "errors": errs, "preds": preds}
        allres[setname] = res
        print("%-5s exact %.2f%% (%d/%d)  cacc %.2f%%  %s  gecikme ort %.1f ms p95 %.1f ms" % (
            setname, res["exact_pct"], ok, len(man), res["cacc_pct"],
            " ".join("%s=%.1f" % (k.split("_")[0], v) for k, v in res["by_style"].items()),
            res["latency_ms"]["mean"], res["latency_ms"]["p95"]))
        for er in errs:
            print("   HATA %-9s %s → %s" % (er["style"], er["label"], er["pred"]))
    if out_arg:
        fp = out_arg[0].split("=", 1)[1]
        json.dump(allres, open(fp, "w"), ensure_ascii=False, indent=1)
        print("yazıldı:", fp)


if __name__ == "__main__":
    main()
