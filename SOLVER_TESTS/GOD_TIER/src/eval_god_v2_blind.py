#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""eval_god_v2_blind.py — v2 motorunu (mbr_topk3, dev'de dondurulmuş ağırlıklarla)
kör sette ya da temiz sette çalıştırır; v2 ↔ v3'ün aynı set üzerinde adil karşılaştırması için.

Kullanım: python eval_god_v2_blind.py [etiket=blind] [set=set3]
Çıktı:   captcha_test/results/results_god_<etiket>.json
"""
import json
import os
import sys

sys.path.insert(0, "/home/z/my-project/scripts")
import eval_god  # noqa: E402
import god_solver  # noqa: E402

TAG = sys.argv[1] if len(sys.argv) > 1 else "blind"
SETNAME = sys.argv[2] if len(sys.argv) > 2 else "set3"

# run_phase ağırlıkları yalnızca tag == "final" iken dosyadan okur; diğer etiketlerde
# konsensüs fonksiyonuna dev'de dondurulmuş ağırlıkların geçmesini garanti et.
W = json.load(open(os.path.join(eval_god.RES, "god_weights.json")))["weights"]
eval_god.mbr_topk = lambda bank, _w, k: god_solver.mbr_topk(bank, W, k)

if __name__ == "__main__":
    eval_god.run_phase(os.path.join(eval_god.BASE, SETNAME), TAG, choose="mbr_topk3")
