#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""god_solver_v3.py — GOD SSS TIER v3 görüntü-captcha motoru (canlı, tek giriş noktası).

İki motor, tek arayüz:
  general    — hedef dağılıma ait hiçbir veriyle eğitilmemiş genel çözücü (varsayılan yapı
               "levtop3"): tek ddddocr ağı (common_old.onnx) × dev'de seçilmiş 3 doku-koruyucu
               varyant → alfabe maskeli CTC kod çözme → Levenshtein uzlaşması (medoid) →
               tipografik 0/o kuralı (çekimser: bölüt sayısı uyuşmazsa dokunmaz).
               Seçenekli yapı "likelihood": 2 bağımsız ağ × 18 varyant → olasılık-MBR
               (tüm görünümlerin CTC ileri olasılıklarının toplamı) + uzunluk önceliği.
               Ölçüldü: bu daha ağır yapı tek başına daha iyi DEĞİL (rapor v3 §4).
  specialist — dağılım-içi uzman CRNN (train_crnn_specialist.py ile eğitildi). Yalnızca
               eğitildiği üretecin dağılımında geçerlidir; gerçek dünya başarısı DEĞİLDİR.

Kullanım:
  python god_solver_v3.py --engine general --image captcha_test/set/s1_basic/s1_basic_000.png
  python god_solver_v3.py --engine general --mode likelihood --image ...
  python god_solver_v3.py --engine specialist --image ...
"""
import argparse
import json
import os
import sys
import time

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import god_decoder as gd  # noqa: E402
import god_solver as gs  # noqa: E402  (VARIANTS: varyant bankası, levenshtein)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WEIGHTS_V3 = os.path.join(ROOT, "captcha_test", "results", "god_weights_v3.json")

GENERAL_DEFAULTS = {"mode": "levtop3", "k": 3, "weights": WEIGHTS_V3,
                    "typo": True, "typo_margin": 0.12,
                    "lam": 1.0, "neighbors": True, "models": ("common", "beta"), "variants": None}


def levenshtein_medoid(cands):
    """v2'nin konsensüsü: kalanlar toplam Levenshtein uzaklığı en küçük aday (ağırlıksız)."""
    cand = [p for p in cands if p]
    if not cand:
        return ""
    return min(cand, key=lambda c: sum(gs.levenshtein(c, o) for o in cand))


class GeneralEngine(object):
    """Genel çözücü (eğitimsiz): varyant bankası → maskeli kod çözme → uzlaşma → tipografik kural."""

    def __init__(self, **kw):
        self.cfg = dict(GENERAL_DEFAULTS)
        self.cfg.update(kw)
        self.variants = dict(gs.VARIANTS)
        if self.cfg["mode"] == "levtop3":
            # dev'de fit edilmiş ağırlıklar sabit olduğundan üst-k görünüm kümesi de sabittir;
            # yalnızca onlar hesaplanır (18 varyant yerine 3 ağ çalıştırması).
            w = json.load(open(self.cfg["weights"]))["weights"]
            ranked = sorted(((v, key.split(":", 1)[1]) for key, v in w.items() if key.startswith("common:")),
                            key=lambda t: -t[0])
            self.top = [name for _, name in ranked[: self.cfg["k"]]]
            self.dec = gd.DDec(beta=False)
        else:
            self.decoders = {m: gd.DDec(beta=(m == "beta")) for m in self.cfg["models"]}
            self.varlist = self.cfg["variants"] or gs.VARIANTS

    def solve(self, gray, return_views=False):
        if self.cfg["mode"] == "levtop3":
            preds = [gd.greedy(gd.to_log(self.dec.probs(self.variants[name](gray)))) for name in self.top]
            pred = levenshtein_medoid(preds)
            views = list(zip(self.top, preds))
            n_cands = len(set(preds))
        else:
            cands, views, lps = set(), [], []
            for m, dec in self.decoders.items():
                for vname, fn in self.varlist:
                    lp = gd.to_log(dec.probs(fn(gray)))
                    g = gd.greedy(lp)
                    cands.add(g)
                    views.append(("%s:%s" % (m, vname), g))
                    lps.append(lp)
                    if self.cfg["neighbors"]:
                        cands |= gd.neighbors(lp, g)
            pred, _ = gd.mbr_likelihood(list(cands), [(key, lp) for key, lp in zip([k for k, _ in views], lps)], lam=self.cfg["lam"])
            n_cands = len(cands)
        flipped = 0
        if self.cfg["typo"] and pred:
            pred, flipped = gd.typographic_zero_o(gray, pred, self.cfg["typo_margin"])
        if return_views:
            return pred, {"mode": self.cfg["mode"], "views": views, "n_cands": n_cands, "flips": flipped}
        return pred


class SpecialistEngine(object):
    """Dağılım-içi uzman CRNN (CTC, greedy kod çözme)."""

    def __init__(self, model_path=None):
        import torch
        import train_crnn_specialist as tr
        torch.set_num_threads(1)
        self.torch = torch
        self.tr = tr
        path = model_path or os.path.join(ROOT, "captcha_test", "models", "crnn_specialist.pt")
        ck = torch.load(path, map_location="cpu", weights_only=False)
        self.in_h, self.in_w = ck.get("h", 48), ck.get("w", 128)  # kontrol noktasının girdi boyutu
        self.model = tr.CRNN(hin=self.in_h, win=self.in_w)
        self.model.load_state_dict(ck["state_dict"])
        self.model.eval()
        self.info = {"train_seed": ck["train_seed"], "steps": ck["steps"], "bs": ck["bs"],
                     "input": "%dx%d" % (self.in_w, self.in_h)}

    def solve(self, gray):
        with self.torch.no_grad():
            x = self.torch.from_numpy(self.tr.prep(gray, h=self.in_h, w=self.in_w)).unsqueeze(0).unsqueeze(0)
            return self.tr.greedy(self.model(x)[0])


def make_engine(name, **kw):
    return GeneralEngine(**kw) if name == "general" else SpecialistEngine(**kw)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--engine", default="general", choices=["general", "specialist"])
    ap.add_argument("--mode", default="levtop3", choices=["levtop3", "likelihood"])
    ap.add_argument("--image", required=True)
    ap.add_argument("--lam", type=float, default=GENERAL_DEFAULTS["lam"])
    ap.add_argument("--no-typo", action="store_true")
    ap.add_argument("--no-neighbors", action="store_true")
    ap.add_argument("--models", default="common,beta")
    ap.add_argument("--model", default=None, help="uzman kontrol noktası yolu")
    args = ap.parse_args()
    from PIL import Image
    gray = np.asarray(Image.open(args.image).convert("L"))
    kw = {"lam": args.lam, "typo": not args.no_typo}
    if args.engine == "general":
        kw.update(mode=args.mode, neighbors=not args.no_neighbors, models=tuple(args.models.split(",")))
    else:
        kw = {}  # uzman: lam/typo genel motora özgü; geçersiz anahtar geçirilmez
        if args.model:
            kw.update(model_path=args.model)
    eng = make_engine(args.engine, **kw)
    t0 = time.perf_counter()
    if args.engine == "general":
        pred, info = eng.solve(gray, return_views=True)
        print(json.dumps({"pred": pred, "ms": round((time.perf_counter() - t0) * 1000.0, 1), "info": info},
                         ensure_ascii=False))
    else:
        pred = eng.solve(gray)
        print(json.dumps({"pred": pred, "ms": round((time.perf_counter() - t0) * 1000.0, 1), "info": eng.info},
                         ensure_ascii=False))


if __name__ == "__main__":
    main()
