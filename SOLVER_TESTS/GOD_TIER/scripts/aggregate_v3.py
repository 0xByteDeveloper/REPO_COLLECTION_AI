#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""aggregate_v3.py — v3'ün tüm ölçüm dosyalarını tek sonuç dosyasında toplar.

Kaynaklar (hepsi ayrı betiklerin çıktısı; bu betik yalnızca okur ve özetler):
  results/exp/<set>_<motorlar>_<mod>_n<l>_l<lam>[_typo].json   genel motor yapı matrisi
  results/results_god_{dev,final,blind,clean}.json             v2 motoru (mbr_topk3)
  results/results_specialist*.json                             uzman CRNN
  <set>/boxes.json                                             glif kutuları (bilgi tavanı)

Kullanım: python aggregate_v3.py   → captcha_test/results/results_v3.json
"""
import json
import math
import os
import sys
from collections import Counter

sys.path.insert(0, "/home/z/my-project/scripts")
from analyze_v3_errors import classify  # noqa: E402

BASE = "/home/z/my-project/captcha_test"
RES = os.path.join(BASE, "results")
EXP = os.path.join(RES, "exp")

SETS = [("set", "dev (tohum 42, ayar için kullanıldı)"), ("set2", "held-out (tohum 2027)"),
        ("set3", "kör (tohum 31337; hiçbir ayar için kullanılmadı)"), ("setc", "temiz (tohum 4711; taşmasız)")]
CONFIGS = [
    ("tek_ag_levtop3_maskeli", "common", "levtop3", 0, False),
    ("iki_ag_greedy", "common-beta", "greedy", 0, False),
    ("iki_ag_komsu_lam0", "common-beta", "nb", 0, False),
    ("iki_ag_komsu_lam1", "common-beta", "nb", 1, False),
    ("iki_ag_olasilik_tipografi", "common-beta", "nb", 1, True),
    ("TESLIM_genel", "common", "levtop3", 0, True),
]
# dev'de eşit çıkan iki ağırlık yapısı (fit_weights_v3.py): kanıt olarak toplanır
WEIGHT_EVALS = [("v3agirlik_tek_ag_k3", "common", 3), ("v3agirlik_iki_ag_k4", "common-beta", 4)]
V2_FILES = {"set": "results_god_dev.json", "set2": "results_god_final.json",
            "set3": "results_god_blind.json", "setc": "results_god_clean.json"}
SPECIALISTS = [("uzman_128x48", "results_specialist_v3.json"), ("uzman_160x60", "results_specialist_hr.json")]


def wilson(k, n, z=1.959964):
    """Oran için %95 Wilson aralığı (yüzde puan)."""
    p = k / float(n)
    d = 1.0 + z * z / n
    c = (p + z * z / (2.0 * n)) / d
    h = z * math.sqrt(p * (1.0 - p) / n + z * z / (4.0 * n * n)) / d
    return [round(100.0 * (c - h), 2), round(100.0 * (c + h), 2)]


def pct_style(by):
    """v2 dosyalarında {stil: {exact_pct, cacc_pct}}, v3 dosyalarında {stil: pct}."""
    return {k: round(v["exact_pct"], 2) if isinstance(v, dict) else round(v, 2) for k, v in sorted(by.items())}


def load_labels(setname):
    return json.load(open(os.path.join(BASE, setname, "manifest.json")))


def taxonomy(labels, preds):
    c = Counter()
    pairs = Counter()
    for lab, pr in zip(labels, preds):
        k, ops = classify(lab, pr)
        c[k] += 1
        if k in ("ZERO_O", "ONE_L"):
            for t, x, y in ops:
                if t == "sub" and {x, y} & {"0", "o", "1", "l", "i"}:
                    pairs[x + "→" + y] += 1
    return dict(c), dict(pairs.most_common(6))


def identifiability(setname):
    bx = json.load(open(os.path.join(BASE, setname, "boxes.json")))
    n = len(bx)
    clip = [b for b in bx if b.get("clipped_idx")]
    lost = [b for b in bx if b.get("lost_idx") or b.get("mostly_lost_idx")]
    out = {"n": n, "sagdan_tasan": len(clip), "sagdan_tasan_pct": round(100.0 * len(clip) / n, 2),
           "cogu_kayip": len(lost), "cogu_kayip_pct": round(100.0 * len(lost) / n, 2),
           "tavan_pct": round(100.0 * (n - len(lost)) / n, 2)}
    if setname == "setc":  # temiz sette kural gereği hiçbir glif taşamaz
        bad = [b for b in bx if any(lo < 0 or hi > 159.5 for lo, hi in b["visible"])]
        out["kural_disi"] = len(bad)
        assert not bad, "temiz sette taşan glif var"
        assert not clip and not lost
    return out


def main():
    out = {"not": "Tüm sayılar aynı üretecin (gen_testset.py draw_word) sentetik görüntülerindedir; gerçek site ölçümü değildir.",
           "general": {}, "v2": {}, "specialist": {}, "identifiability": {}, "taxonomy": {}}
    for setname, desc in SETS:
        man = load_labels(setname)
        labels = [m["label"] for m in man]
        out["general"][setname] = {"aciklama": desc, "n": len(man)}
        for cname, models, mode, lam, typo in CONFIGS:
            fp = os.path.join(EXP, "%s_%s_%s_n0_l%g%s.json" % (setname, models, mode, lam, "_typo" if typo else ""))
            if not os.path.exists(fp):
                out["general"][setname][cname] = None
                continue
            d = json.load(open(fp))
            assert d["exact"] == sum(p == l for p, l in zip(d["preds"], labels)), "exact sayımı uyuşmuyor: " + fp
            out["general"][setname][cname] = {
                "exact": d["exact"], "n": d["n"], "exact_pct": round(d["exact_pct"], 2),
                "wilson95": wilson(d["exact"], d["n"]), "cacc_pct": round(d["cacc_pct"], 2),
                "by_style": pct_style(d["by_style"])}
            if cname == "TESLIM_genel":
                out["taxonomy"]["genel_" + setname] = taxonomy(labels, d["preds"])
        for wname, ms, kk in WEIGHT_EVALS:
            fp = os.path.join(EXP, "%s_%s_levtop%d_v3w_typo.json" % (setname, ms, kk))
            if os.path.exists(fp):
                d = json.load(open(fp))
                assert d["exact"] == sum(p == l for p, l in zip(d["preds"], labels)), "ağırlık değerlemesi uyuşmuyor: " + fp
                out["general"][setname][wname] = {"exact": d["exact"], "n": d["n"], "exact_pct": round(d["exact_pct"], 2),
                                                   "wilson95": wilson(d["exact"], d["n"]), "by_style": pct_style(d["by_style"])}
        fp = os.path.join(RES, V2_FILES[setname])
        if os.path.exists(fp):
            c = json.load(open(fp))["configs"]["mbr_topk3"]
            out["v2"][setname] = {"exact": c["exact"], "n": c["n"], "exact_pct": c["exact_pct"],
                                  "wilson95": wilson(c["exact"], c["n"]), "cacc_pct": c["cacc_pct"],
                                  "by_style": pct_style(c["by_style"]), "bank_ms_mean": c["ms_mean"]}
        else:
            out["v2"][setname] = None
        out["identifiability"][setname] = identifiability(setname)
    for sname, fn in SPECIALISTS:
        fp = os.path.join(RES, fn)
        if not os.path.exists(fp):
            out["specialist"][sname] = None
            continue
        d = json.load(open(fp))
        out["specialist"][sname] = {}
        for setname, _ in SETS:
            if setname not in d:
                continue
            r = d[setname]
            labels = [m["label"] for m in load_labels(setname)]
            assert r["exact"] == sum(p == l for p, l in zip(r["preds"], labels)), "uzman sayımı uyuşmuyor"
            out["specialist"][sname][setname] = {
                "model": r["model"], "exact": r["exact"], "n": r["n"], "exact_pct": round(r["exact_pct"], 2),
                "wilson95": wilson(r["exact"], r["n"]), "cacc_pct": round(r["cacc_pct"], 2),
                "by_style": pct_style(r["by_style"]), "latency_ms": r["latency_ms"]}
            out["taxonomy"]["uzman_" + sname + "_" + setname] = taxonomy(labels, r["preds"])
    fp = os.path.join(RES, "god_weights_v3.json")
    if os.path.exists(fp):  # dev'de üst-k taraması (yapı seçiminin kanıtı)
        out["dev_k_taramasi"] = json.load(open(fp))["dev_table"]
    fp = os.path.join(RES, "results_v3.json")
    json.dump(out, open(fp, "w"), ensure_ascii=False, indent=1)
    print("yazıldı:", fp)
    for setname, _ in SETS:
        g = out["general"][setname]
        v2 = out["v2"][setname]
        sp = [k for k in out["specialist"] if out["specialist"][k] and setname in out["specialist"][k]]
        print("%-5s n=%d  v2=%s  v3=%s  uzman=%s  tavan=%s" % (
            setname, g["n"],
            v2["exact_pct"] if v2 else "-",
            g["TESLIM_genel"]["exact_pct"] if g["TESLIM_genel"] else "-",
            ", ".join("%s=%.2f" % (k, out["specialist"][k][setname]["exact_pct"]) for k in sp) or "-",
            out["identifiability"][setname]["tavan_pct"]))


if __name__ == "__main__":
    main()
