#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_clean_set.py — kadraj taşması OLMAYAN temiz benchmark (red örneklemesi).

Bulgı (gen_boxes.py): üretecin v1 çıktısında örneklerin ~%5'inde bir glif sağ kenardan
taşıyor, ~%2,3'ünde son glifin %60'tan azı görünüyor; o karakter piksellerde yoktur ve
hiçbir çözücü onu bilemez. Bu betik üretecği aynı şekilde çalıştırır, yalnızca TÜM
glifleri kadraj içinde kalan örnekleri tutar (koşullu dağılım: "taşma yok").
Eğitilmiş modellerin dağılımı değiştirilmez; yalnızca ölçüm seti temizlenir.

Kullanım: python gen_clean_set.py [setc] [tohum] [stil başına örnek]
"""
import importlib.util
import json
import os
import sys

import PIL.Image
from PIL import Image, ImageDraw

ROOT = "/home/z/my-project"
W, H = 160, 60
STYLES = ("s1_basic", "s2_noise", "s3_warp", "s4_lines", "s5_doodle")


def build(outname, seed, n_per_style):
    out = os.path.join(ROOT, "captcha_test", outname)
    os.makedirs(out, exist_ok=True)
    os.environ["GT_SEED"] = str(seed)
    os.environ["GT_OUT"] = os.path.join(ROOT, "captcha_test", "_train_tmp")
    spec = importlib.util.spec_from_file_location("gen_clean", os.path.join(ROOT, "scripts", "gen_testset.py"))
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
    manifest, boxes, tried = [], [], 0
    try:
        for style in STYLES:
            sd = os.path.join(out, style)
            os.makedirs(sd, exist_ok=True)
            kept = i = 0
            while kept < n_per_style:
                k = gen.rng.randint(4, 6)
                word = "".join(gen.rng.choice(gen.ALPHABET) for _ in range(k))
                calls = []
                arr = gen.draw_word(word, style, i)
                i += 1
                tried += 1
                glyphs = [c for c in calls if "ch" in c]
                aff = [c["affine"] for c in calls if "affine" in c]
                vis = []
                for g in glyphs:
                    x0, x1, y = float(g["x"]), float(g["x"]) + float(g["w"]), float(g["y"])
                    if aff:
                        a, tx = aff[0][1], aff[0][2]
                        lo = min(x0 - a * y - tx, x0 - a * (y + 34) - tx, x1 - a * y - tx, x1 - a * (y + 34) - tx)
                        hi = max(x0 - a * y - tx, x0 - a * (y + 34) - tx, x1 - a * y - tx, x1 - a * (y + 34) - tx)
                    else:
                        lo, hi = x0, x1
                    vis.append([lo, hi])
                if any(lo < 0 or hi > W - 0.5 for lo, hi in vis):
                    continue  # taşıma var → örneği reddet
                fn = "%s/%s_%03d.png" % (style, style, kept)
                Image.fromarray(arr).save(os.path.join(out, fn))
                manifest.append({"file": fn, "label": word, "style": style})
                boxes.append({"file": fn, "label": word, "style": style,
                              "glyphs": [[g["ch"], round(float(g["x"]), 1), round(float(g["w"]), 1)] for g in glyphs],
                              "visible": [[round(lo, 1), round(hi, 1)] for lo, hi in vis]})
                kept += 1
    finally:
        PIL.Image.Image.transform = real_tf
    with open(os.path.join(out, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
    with open(os.path.join(out, "boxes.json"), "w") as f:
        json.dump(boxes, f)
    print("%s: %d örnek (denenen %d, reddedilen %d = %.1f%%) → %s" % (
        outname, len(manifest), tried, tried - len(manifest), 100.0 * (tried - len(manifest)) / tried, out))


def main():
    outname = sys.argv[1] if len(sys.argv) > 1 else "setc"
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 4711
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 100
    build(outname, seed, n)


if __name__ == "__main__":
    main()
