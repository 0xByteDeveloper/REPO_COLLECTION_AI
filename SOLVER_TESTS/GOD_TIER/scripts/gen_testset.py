#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_testset.py — THANOS_FIX captcha çözücüsü için GERÇEK test seti üreticisi.

Kural: ground-truth etiketli, deterministik (seed=42), 5 gerçek dünya stili.
Stiller (KB'den ölçülen en yaygın görüntü-captcha mimarilerine göre):
  s1_basic    — temiz, hafif gürültü (klasik PHP-captcha / ddddocr eğitim evreni)
  s2_noise    — güçlü gürültü + tuz-biber (preprocess'in işe yaradığı gösterim)
  s3_warp     — karakter başına bağımsız büzme/döndürme (UPX-warp tarzı)
  s4_lines    — karartma çizgileri + kesişen distraktörler (arc/line overlay)
  s5_doodle   — el yazısı taklidi kalın fırça + gölge (hard ensemblenin alanı)

Her stil 60 örnek, toplam 300. Etiketler JSON manifest'te; kod dosyaları
testset/<stil>/NNNN.png. Karakter uzayı: 0-9a-z (ddddocr'un uzayı).
"""
import json
import os
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SEED = int(os.environ.get("GT_SEED", "42"))
N_PER_STYLE = int(os.environ.get("GT_N", "60"))
W, H = 160, 60
ALPHABET = "0123456789abcdefghijklmnopqrstuvwxyz"
FONTS = [
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
]
OUT = os.environ.get("GT_OUT", "/home/z/my-project/captcha_test/set")

rng = random.Random(SEED)
os.makedirs(OUT, exist_ok=True)
manifest = []

def _font(sz):
    from PIL import ImageFont
    for p in FONTS:
        if os.path.exists(p):
            try:
                return ImageFont.truetype(p, sz)
            except OSError:
                continue
    return ImageFont.load_default()

def draw_word(word, style, idx):
    """Bir örneği çiz → np.uint8 (H,W) döndür (gri)."""
    img = Image.new("L", (W, H), 255)
    d = ImageDraw.Draw(img)
    x = 12
    boxes = []
    for ch in word:
        f = _font(rng.randint(26, 34))
        wpx = d.textlength(ch, font=f)
        y = rng.randint(6, 20) if style in ("s2_noise", "s5_doodle") else rng.randint(8, 16)
        if style == "s3_warp":
            y = rng.randint(4, 24)
        d.text((x, y), ch, fill=0, font=f)
        boxes.append((x, y, int(wpx), 34))
        x += wpx + rng.randint(2, 6)
    img = img.filter(ImageFilter.GaussianBlur(0.6 if style == "s1_basic" else 1.1))
    arr = np.asarray(img).copy()

    if style == "s2_noise":
        n = rng.randint(400, 900)
        arr[rng.randint(0, H - 1), rng.randint(0, W - 1)] = 0  # noop tutucu
        ys = np.random.RandomState(SEED + idx).randint(0, H, n)
        xs = np.random.RandomState(SEED + idx + 7).randint(0, W, n)
        arr[ys, xs] = rng.randint(0, 90)
        # tuz-biber beyaz
        ys2 = np.random.RandomState(SEED + idx + 13).randint(0, H, n // 2)
        xs2 = np.random.RandomState(SEED + idx + 17).randint(0, W, n // 2)
        arr[ys2, xs2] = 255
    if style == "s3_warp":
        from PIL import Image as I
        pil = Image.fromarray(arr)
        pil = pil.transform((W, H), I.AFFINE, (1.0, rng.uniform(-0.25, 0.25), rng.uniform(-6, 6),
                                                rng.uniform(-0.18, 0.18), 1.0, rng.uniform(-4, 4)),
                            resample=Image.BICUBIC)
        arr = np.asarray(pil).copy()
    if style == "s4_lines":
        for _ in range(rng.randint(2, 4)):
            y0 = rng.randint(8, H - 8)
            m = rng.uniform(-0.8, 0.8)
            for xx in range(0, W, 2):
                yy = int(y0 + m * xx)
                if 0 <= yy < H:
                    arr[yy, xx] = 0
                    if yy + 1 < H:
                        arr[yy + 1, xx] = 40
    if style == "s5_doodle":
        # kalın fırça hissi: dilation + gölge
        arr = 255 - arr  # morf işlemleri beyaz-zemin konvansiyonu için tersle
        arr = np.asarray(Image.fromarray(arr).filter(ImageFilter.MaxFilter(3)), dtype=np.uint8)
        arr = 255 - arr
        sh = np.roll(arr, (3, 3), axis=(0, 1))
        arr = np.minimum(arr, sh + 60)
        arr = np.asarray(Image.fromarray(arr).filter(ImageFilter.GaussianBlur(1.2)), dtype=np.uint8)

    return arr

def main():
    np_rs = np.random.RandomState(SEED)
    for style in ("s1_basic", "s2_noise", "s3_warp", "s4_lines", "s5_doodle"):
        sd = os.path.join(OUT, style)
        os.makedirs(sd, exist_ok=True)
        for i in range(N_PER_STYLE):
            # karakter sayısı 4-6; '0/o' '1/l' karışıklık çiftleri dahil (gerçekçi)
            k = rng.randint(4, 6)
            word = "".join(rng.choice(ALPHABET) for _ in range(k))
            arr = draw_word(word, style, i)
            Image.fromarray(arr).save(os.path.join(sd, "%s_%03d.png" % (style, i)))
            manifest.append({"file": "%s/%s_%03d.png" % (style, style, i),
                             "label": word, "style": style})
    with open(os.path.join(OUT, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
    print("test seti: %d örnek → %s/manifest.json" % (len(manifest), OUT))

if __name__ == "__main__":
    main()
