#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""analyze_god_dev.py — dev seti üzerinde (held-out'a BAKMADAN):
1) mbr_topk3 tahminlerini bank+weights'ten yeniden kur (deterministik),
2) confusion analizi,
3) o/0 düzeltme kurallarını ölç: A0 bırak / A1 koşulsuz o→0 /
   A2 yalnız pred içinde başka digit varsa / A3 yalnız pred tamamen
   alfabetikse (o hariç digit yok) → o'ları 0 yap.
Kural seçimi DEV verisiyle; held-out sadece onaylamak için kullanılır."""
import json
import sys
from collections import Counter

sys.path.insert(0, "/home/z/my-project/scripts")
from god_solver import mbr_topk, levenshtein

R = "/home/z/my-project/captcha_test/results"
dev = json.load(open(R + "/results_god_dev.json"))
w = json.load(open(R + "/god_weights.json"))["weights"]

def topk3(bank):
    return mbr_topk(bank, w, 3)

def apply_rule(pred, rule):
    if rule == "A0":
        return pred
    has_digit = any(c.isdigit() for c in pred)
    if rule == "A1":
        return pred.replace("o", "0")
    if rule == "A2":
        return pred.replace("o", "0") if has_digit else pred
    if rule == "A3":
        return pred.replace("o", "0") if not has_digit else pred
    return pred

rows = dev["rows"]
print("n =", len(rows))
base = [topk3(r["bank"]) for r in rows]
print("mbr_topk3 (yeniden kurulmuş) exact: %.2f" % (
    100.0 * sum(p == r["label"] for p, r in zip(base, rows)) / len(rows)))

# confusion (baz)
pairs = Counter()
for p, r in zip(base, rows):
    if p != r["label"]:
        if len(p) == len(r["label"]):
            for a, b in zip(r["label"], p):
                if a != b:
                    pairs[(a, b)] += 1
print("baz karıştırmalar:", [f"{a}->{b}:{n}" for (a, b), n in pairs.most_common(10)])

# kurallar
print("\n— o/0 kuralları (dev):")
for rule in ("A0", "A1", "A2", "A3"):
    fixed = broken = 0
    for p, r in zip(base, rows):
        p2 = apply_rule(p, rule)
        if p2 == r["label"] and p != r["label"]:
            fixed += 1
        if p == r["label"] and p2 != r["label"]:
            broken += 1
    ex = sum(apply_rule(p, rule) == r["label"] for p, r in zip(base, rows))
    print("  %s: exact=%.2f  (düzeltir=%d, bozar=%d)" % (
        rule, 100.0 * ex / len(rows), fixed, broken))
