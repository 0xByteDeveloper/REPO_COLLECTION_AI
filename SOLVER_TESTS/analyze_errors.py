#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""analyze_errors.py — en iyi strateji (H_adaptive) üzerinde karışıklık analizi.
Kodla hesaplar: (gerçek, tahmin) çifti sıklığı, uzunluk hataları, stil bazlı
yaygın karıştırmalar. Sonuç confusion.json + konsol özeti."""
import json
from collections import Counter

R = "/home/z/my-project/captcha_test/results"
rows = json.load(open(R + "/results_g.json"))["rows"]
h_rows = [r for r in rows if r["strat"] == "H_dddd_adaptive"]
for r in h_rows:
    r["style"] = r["file"].split("/")[0]

wrong = [r for r in h_rows if r["pred"] != r["label"]]
pairs = Counter()
len_err = Counter()
by_style = Counter(r["style"] for r in wrong)

# hizalama: pozisyon bazlı (uzunluk eşitse doğrudan; değilse basit kaydırmasız)
for r in wrong:
    lab, pred = r["label"], r["pred"]
    if len(lab) == len(pred):
        for a, b in zip(lab, pred):
            if a != b:
                pairs[(a, b)] += 1
    else:
        len_err[(len(lab), len(pred))] += 1

out = {
    "n_wrong": len(wrong),
    "n_total": len(h_rows),
    "exact_pct": round(100.0 * (len(h_rows) - len(wrong)) / len(h_rows), 2),
    "top_confusions": [{"true": a, "pred": b, "n": n} for (a, b), n in pairs.most_common(15)],
    "length_mismatch": [{"label_len": a, "pred_len": b, "n": n} for (a, b), n in len_err.most_common(8)],
    "wrong_by_style": dict(by_style),
    "worst_examples": sorted(wrong, key=lambda r: abs(len(r["pred"]) - len(r["label"])),
                             reverse=True)[:10],
}
with open(R + "/confusion.json", "w") as f:
    json.dump(out, f, indent=1)
print("yanlış:", len(wrong), "/", len(h_rows))
print("en yaygın karıştırmalar (gerçek→tahmin):")
for (a, b), n in pairs.most_common(10):
    print("  %s → %s : %d" % (a, b, n))
print("uzunluk uyumsuz:", dict(len_err))
print("stil bazlı yanlış:", dict(by_style))
