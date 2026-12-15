#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""check_live_engine.py — canlı v3 motorunu (god_solver_v3.py) önbellek tabanlı ölçüme karşı doğrular.

Önbellek ölçümleri (exp_decode.py) CTC olasılıklarını float16 olarak saklar; canlı motor her
görüntüyü float32 ile baştan hesaplar. Bu betik iki yolun aynı tahmini ürettiğini ve canlı
gecikmeyi (ms; ortalama ve p95) bir örneklem üzerinde raporlar.

Kullanım: python check_live_engine.py [set=set3] [stil başına örnek=12]
"""
import json
import os
import sys
import time

import numpy as np
from PIL import Image

sys.path.insert(0, "/home/z/my-project/scripts")
import god_solver_v3 as g3  # noqa: E402

BASE = "/home/z/my-project/captcha_test"


def main():
    setname = sys.argv[1] if len(sys.argv) > 1 else "set3"
    per_style = int(sys.argv[2]) if len(sys.argv) > 2 else 12
    man = json.load(open(os.path.join(BASE, setname, "manifest.json")))
    exp = json.load(open(os.path.join(BASE, "results", "exp", "%s_common_levtop3_n0_l0_typo.json" % setname)))
    sp = json.load(open(os.path.join(BASE, "results", "results_specialist_v3.json")))[setname]
    by = {}
    idx = []
    for i, e in enumerate(man):
        c = by.setdefault(e["style"], 0)
        if c < per_style:
            idx.append(i)
            by[e["style"]] = c + 1
    ge = g3.GeneralEngine()
    se = g3.SpecialistEngine()
    g_ms, s_ms, g_diff, s_diff, g_ok, s_ok = [], [], [], [], 0, 0
    for i in idx:
        e = man[i]
        gray = np.asarray(Image.open(os.path.join(BASE, setname, e["file"])).convert("L"))
        t0 = time.perf_counter()
        p = ge.solve(gray)
        g_ms.append((time.perf_counter() - t0) * 1000.0)
        t0 = time.perf_counter()
        q = se.solve(gray)
        s_ms.append((time.perf_counter() - t0) * 1000.0)
        g_ok += p == e["label"]
        s_ok += q == e["label"]
        if p != exp["preds"][i]:
            g_diff.append((e["file"], e["label"], p, exp["preds"][i]))
        if q != sp["preds"][i]:
            s_diff.append((e["file"], e["label"], q, sp["preds"][i]))
    n = len(idx)
    print("set=%s  örneklem=%d (%d stil × en fazla %d)" % (setname, n, len(by), per_style))
    print("genel   : önbellekle uyum %d/%d  gecikme ort %.0f ms  p50 %.0f ms  p95 %.0f ms  doğru %d/%d" % (
        n - len(g_diff), n, np.mean(g_ms), np.percentile(g_ms, 50), np.percentile(g_ms, 95), g_ok, n))
    print("uzman   : önbellekle uyum %d/%d  gecikme ort %.1f ms  p50 %.1f ms  p95 %.1f ms  doğru %d/%d  (%s)" % (
        n - len(s_diff), n, np.mean(s_ms), np.percentile(s_ms, 50), np.percentile(s_ms, 95), s_ok, n, se.info["input"]))
    for d in g_diff[:10]:
        print("   genel fark:", d)
    for d in s_diff[:10]:
        print("   uzman fark:", d)
    def stat(v, nd):
        return {"mean": round(float(np.mean(v)), nd), "p50": round(float(np.percentile(v, 50)), nd),
                "p95": round(float(np.percentile(v, 95)), nd)}

    res = {"set": setname, "n": n, "general_agree": n - len(g_diff), "specialist_agree": n - len(s_diff),
           "general_ms": stat(g_ms, 1), "specialist_ms": stat(s_ms, 2),
           "general_correct": g_ok, "specialist_correct": s_ok}
    old = os.path.join(BASE, "results", "live_check_%s.json" % setname)
    if os.path.exists(old):  # önceki ölçüm (eğitim sürerken) kanıt olarak kalır; boş-CPU ölçümü ayrı dosyada
        res["previous_measure_note"] = "eğitimle şişmiş ölçüm live_check_prev.json'da"
        os.rename(old, os.path.join(BASE, "results", "live_check_prev.json"))
    json.dump(res, open(os.path.join(BASE, "results", "live_check_%s.json" % setname), "w"), indent=1)


if __name__ == "__main__":
    main()
