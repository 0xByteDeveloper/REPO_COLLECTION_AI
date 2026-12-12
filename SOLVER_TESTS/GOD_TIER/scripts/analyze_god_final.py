#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""analyze_god_final.py — held-out (seed 2027) confusion analizi.
Kaynak: results_god_final.json (final_pred alanı; mbr_topk3, dev-fit ağırlıklar)."""
import json
from collections import Counter

R = "/home/z/my-project/captcha_test/results"
data = json.load(open(R + "/results_god_final.json"))
rows = [r for r in data["rows"] if r.get("final_pred") is not None]

wrong = [r for r in rows if r["final_pred"] != r["label"]]
pairs = Counter()
len_err = Counter()
by_style = Counter(r["style"] for r in wrong)

for r in wrong:
    lab, pred = r["label"], r["final_pred"]
    if len(lab) == len(pred):
        for a, b in zip(lab, pred):
            if a != b:
                pairs[(a, b)] += 1
    else:
        len_err[(len(lab), len(pred))] += 1

out = {
    "set": "held-out seed 2027", "config": "mbr_topk3 (dev-fit weights)",
    "n": len(rows), "n_wrong": len(wrong),
    "exact_pct": round(100.0 * (len(rows) - len(wrong)) / len(rows), 2),
    "top_confusions": [{"true": a, "pred": b, "n": n} for (a, b), n in pairs.most_common(15)],
    "length_mismatch": [{"label_len": a, "pred_len": b, "n": n} for (a, b), n in len_err.most_common(8)],
    "wrong_by_style": dict(by_style),
}
with open(R + "/confusion_god_final.json", "w") as f:
    json.dump(out, f, indent=1)
print("yanlış: %d / %d  (exact %.2f%%)" % (len(wrong), len(rows), out["exact_pct"]))
print("karıştırmalar:", [f"{a}->{b}:{n}" for (a, b), n in pairs.most_common(8)])
print("uzunluk:", dict(len_err))
print("stil:", dict(by_style))
