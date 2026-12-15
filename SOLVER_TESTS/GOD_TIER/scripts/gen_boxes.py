#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_boxes.py — test üretecini aynı tohumla yeniden oynatıp her glifin kutusunu kaydet.

Amaç: benchmark'un bilgi tavanını ölçmek. Üreteç, metnin sağ kenardan taşmasını
kontrol etmez; 6 karakterli veya bükülmüş (affine) örneklerde son glif kısmen ya da
tamamen kadraj dışında kalabilir → o karakter piksellerde yoktur, hiçbir çözücü
onu bilemez. Bu betik "kadraj dışı glif" içeren örnekleri işaretler.

Yeniden oynatma tamdır: gen_testset.main() ile aynı RNG sırası, aynı çağrılar;
yalnızca ImageDraw.text ve Image.transform çağrıları kaydedilir (çıktı değişmez).

Kullanım: python gen_boxes.py set 42 60
"""
import importlib.util
import json
import os
import sys

import numpy as np
import PIL.Image
from PIL import ImageDraw

ROOT = "/home/z/my-project"
W, H = 160, 60


def replay(setname, seed, n_per_style):
    os.environ["GT_SEED"] = str(seed)
    os.environ["GT_OUT"] = os.path.join(ROOT, "captcha_test", "_train_tmp")
    spec = importlib.util.spec_from_file_location("gen_replay", os.path.join(ROOT, "scripts", "gen_testset.py"))
    gen = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(gen)

    calls = []
    real_draw = ImageDraw.Draw

    class RecDraw(object):
        def __init__(self, im):
            self.d = real_draw(im)

        def text(self, xy, txt, fill=None, font=None):
            calls.append({"ch": txt, "x": xy[0], "y": xy[1], "w": self.d.textlength(txt, font=font)})
            return self.d.text(xy, txt, fill=fill, font=font)

        def textlength(self, txt, font=None):
            return self.d.textlength(txt, font=font)

        def __getattr__(self, name):
            return getattr(self.d, name)

    gen.ImageDraw.Draw = RecDraw  # type: ignore[attr-defined]
    real_tf = PIL.Image.Image.transform

    def rec_tf(self, size, method, data, resample=1, fillcolor=None):
        if method == PIL.Image.AFFINE:
            calls.append({"affine": list(data)})
        return real_tf(self, size, method, data, resample=resample, fillcolor=fillcolor)

    PIL.Image.Image.transform = rec_tf  # type: ignore[assignment]
    try:
        boxes = []
        for style in ("s1_basic", "s2_noise", "s3_warp", "s4_lines", "s5_doodle"):
            for i in range(n_per_style):
                k = gen.rng.randint(4, 6)
                word = "".join(gen.rng.choice(gen.ALPHABET) for _ in range(k))
                calls = []
                arr = gen.draw_word(word, style, i)
                glyphs = [c for c in calls if "ch" in c]
                aff = [c["affine"] for c in calls if "affine" in c]
                assert len(glyphs) == k and "".join(g["ch"] for g in glyphs) == word
                # görünür yatay aralık: bükmede çıkış u = x - a·v - tx (v: satır)
                vis = []
                for g in glyphs:
                    x0, x1, y = float(g["x"]), float(g["x"]) + float(g["w"]), float(g["y"])
                    if aff:
                        a, tx = aff[0][1], aff[0][2]
                        u0 = x0 - a * (y + 34) - tx  # en solda olduğu satır (a>0 için alt)
                        u1 = x1 - a * y - tx        # en sağda olduğu satır
                        lo, hi = min(u0, x0 - a * y - tx, x1 - a * (y + 34) - tx), max(u1, x1 - a * (y + 34) - tx, x0 - a * y - tx)
                    else:
                        lo, hi = x0, x1
                    vis.append([lo, hi])
                clipped = [j for j, (lo, hi) in enumerate(vis) if hi > W]
                lost = [j for j, (lo, hi) in enumerate(vis) if lo >= W]
                part = [j for j, (lo, hi) in enumerate(vis) if hi > W and (W - lo) / max(hi - lo, 1e-6) < 0.6]
                boxes.append({"file": "%s/%s_%03d.png" % (style, style, i), "label": word, "style": style,
                              "glyphs": [[g["ch"], round(float(g["x"]), 1), round(float(g["w"]), 1)] for g in glyphs],
                              "visible": [[round(lo, 1), round(hi, 1)] for lo, hi in vis],
                              "clipped_idx": clipped, "lost_idx": lost, "mostly_lost_idx": part})
    finally:
        PIL.Image.Image.transform = real_tf
    man = json.load(open(os.path.join(ROOT, "captcha_test", setname, "manifest.json")))
    assert [m["file"] for m in man] == [b["file"] for b in boxes], "yeniden oynatma manifest ile uyuşmuyor"
    assert [m["label"] for m in man] == [b["label"] for b in boxes], "etiketler uyuşmuyor"
    json.dump(boxes, open(os.path.join(ROOT, "captcha_test", setname, "boxes.json"), "w"))
    return boxes


def main():
    setname = sys.argv[1] if len(sys.argv) > 1 else "set"
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 42
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 60
    b = replay(setname, seed, n)
    cl = sum(1 for x in b if x["clipped_idx"])
    lost = sum(1 for x in b if x["lost_idx"] or x["mostly_lost_idx"])
    print("%s: %d örnek; sağ kenardan taşan glif: %d örnek (%%%.1f); %%60'tan azı görünen: %d örnek (%%%.1f)" % (
        setname, len(b), cl, 100.0 * cl / len(b), lost, 100.0 * lost / len(b)))
    from collections import Counter
    print("  taşma sayısı (stil, etiket uzunluğu):", dict(Counter((x["style"][:2], len(x["label"])) for x in b if x["clipped_idx"])))
    for x in b:
        if x["lost_idx"] or x["mostly_lost_idx"]:
            print("   kayıp:", x["style"][:2], x["label"], "görünür:", x["visible"], "kayıp idx", x["lost_idx"], "çoğu kayıp", x["mostly_lost_idx"])


if __name__ == "__main__":
    main()
