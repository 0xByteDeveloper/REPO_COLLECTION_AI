#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""train_crnn_specialist.py — dağılım-içi UZMAN model (CTC-CRNN, torch CPU).

Amaç: benchmark'un öğrenilebilir tavanını ölçmek. Eğitim verisi, test üretecinin
AYNI draw_word kodundan farklı tohumla üretilir (train tohumu ≠ 42 ≠ 2027).
Bu nedenle sonuç "gerçek dünya başarısı" DEĞİLDİR; "bu üretecin dağılımında
öğrenilmiş bir model nereye varır" sorusunun cevabıdır. Raporda böyle etiketlenir.

Protokol: hiperparametreler yalnız dev (seed 42) izlenerek seçilir; held-out
(seed 2027) bu betikte DEĞERLENDİRİLMEZ (ayrı betik, tek seferlik).

Kullanım:
  python train_crnn_specialist.py --bench            # throughput ölçümü
  python train_crnn_specialist.py --steps 2400       # eğitim (batch 32)
"""
import argparse
import importlib.util
import json
import os
import random
import sys
import time

import cv2
import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F

ROOT = "/home/z/my-project"
ALPHABET = "0123456789abcdefghijklmnopqrstuvwxyz"
STYLES = ("s1_basic", "s2_noise", "s3_warp", "s4_lines", "s5_doodle")
H, W = 48, 128
NCLS = len(ALPHABET) + 1  # 0 = blank
TRAIN_SEED = 90001


def load_generator(seed):
    """gen_testset.py'yi modül olarak, verilen tohumla yükle (main() çağrılmaz)."""
    os.environ["GT_SEED"] = str(seed)
    os.environ["GT_OUT"] = os.path.join(ROOT, "captcha_test", "_train_tmp")
    spec = importlib.util.spec_from_file_location("gen_train", os.path.join(ROOT, "scripts", "gen_testset.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class CRNN(nn.Module):
    def __init__(self, hidden=128, hin=48, win=128):
        super().__init__()
        self.conv = nn.Sequential(
            nn.Conv2d(1, 16, 3, 1, 1), nn.BatchNorm2d(16), nn.ReLU(),
            nn.Conv2d(16, 32, 3, 2, 1), nn.BatchNorm2d(32), nn.ReLU(),    # /2
            nn.Conv2d(32, 64, 3, 2, 1), nn.BatchNorm2d(64), nn.ReLU(),    # /4
            nn.Conv2d(64, 96, 3, 2, 1), nn.BatchNorm2d(96), nn.ReLU(),    # /8
            nn.Conv2d(96, 128, 3, 1, 1), nn.BatchNorm2d(128), nn.ReLU(),
        )
        with torch.no_grad():  # LSTM girişi girdi boyutuna bağlıdır (60 px → 8, 48 px → 6)
            hh = self.conv(torch.zeros(1, 1, hin, win)).shape[2]
        self.rnn = nn.LSTM(128 * hh, hidden, 1, bidirectional=True, batch_first=True)
        self.fc = nn.Linear(2 * hidden, NCLS)

    def forward(self, x):
        f = self.conv(x)
        b, c, h, w = f.shape
        f = f.permute(0, 3, 1, 2).reshape(b, w, c * h)
        r, _ = self.rnn(f)
        return self.fc(r)


def prep(arr, h=None, w=None):
    """üreteç çıktısı (60x160 uint8, beyaz zemin) → (1,h,w) float, metin=1.
    Varsayılan 48x128 (ilk model); h=60, w=160 doğal çözünürlük (küçültme yok)."""
    h = H if h is None else h
    w = W if w is None else w
    r = cv2.resize(arr, (w, h), interpolation=cv2.INTER_AREA).astype(np.float32)
    return (255.0 - r) / 255.0


def make_batch(gen, bs, rng):
    xs, ys, lens = [], [], []
    for _ in range(bs):
        k = rng.randint(4, 6)
        word = "".join(rng.choice(ALPHABET) for _ in range(k))
        arr = gen.draw_word(word, STYLES[rng.randrange(5)], rng.randrange(10 ** 6))
        xs.append(prep(arr))
        ys.extend(ALPHABET.index(c) + 1 for c in word)
        lens.append(k)
    x = torch.from_numpy(np.stack(xs)).unsqueeze(1)
    return x, torch.tensor(ys, dtype=torch.long), torch.tensor(lens, dtype=torch.long)


def greedy(logits):
    idx = logits.argmax(-1)
    out, prev = [], 0
    for i in idx:
        if i != prev and i != 0:
            out.append(ALPHABET[i - 1])
        prev = int(i)
    return "".join(out)


@torch.no_grad()
def eval_manifest(model, path):
    man = json.load(open(os.path.join(path, "manifest.json")))
    model.eval()
    ok = 0
    by = {}
    errs = []
    for e in man:
        arr = np.asarray(__import__("PIL.Image", fromlist=["Image"]).open(os.path.join(path, e["file"])).convert("L"))
        pred = greedy(model(torch.from_numpy(prep(arr)).unsqueeze(0).unsqueeze(0))[0])
        hit = pred == e["label"]
        ok += hit
        d = by.setdefault(e["style"], [0, 0])
        d[0] += hit
        d[1] += 1
        if not hit:
            errs.append((e["style"], e["label"], pred))
    return 100.0 * ok / len(man), {k: 100.0 * v[0] / v[1] for k, v in by.items()}, errs


def main():
    global H, W
    ap = argparse.ArgumentParser()
    ap.add_argument("--bench", action="store_true")
    ap.add_argument("--steps", type=int, default=2400)
    ap.add_argument("--bs", type=int, default=32)
    ap.add_argument("--lr", type=float, default=1e-3)
    ap.add_argument("--eval-every", type=int, default=400)
    ap.add_argument("--out", default=os.path.join(ROOT, "captcha_test", "models", "crnn_specialist.pt"))
    ap.add_argument("--in-w", type=int, default=W, help="ağ girişi genişliği (128 = ilk model, 160 = doğal)")
    ap.add_argument("--in-h", type=int, default=H, help="ağ girişi yüksekliği (48 = ilk model, 60 = doğal)")
    args = ap.parse_args()

    H, W = args.in_h, args.in_w  # prep() bu boyutta çalışır
    torch.set_num_threads(2)
    torch.manual_seed(7)
    gen = load_generator(TRAIN_SEED)
    rng = random.Random(TRAIN_SEED + 1)
    model = CRNN(hin=H, win=W)
    nparam = sum(p.numel() for p in model.parameters())
    opt = torch.optim.AdamW(model.parameters(), lr=args.lr, weight_decay=1e-4)
    sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=args.lr, total_steps=args.steps, pct_start=0.1)
    ctc = nn.CTCLoss(blank=0, zero_infinity=True)
    print("params: %s" % nparam, flush=True)

    if args.bench:
        t0, n = time.time(), 0
        for _ in range(20):
            x, y, l = make_batch(gen, args.bs, rng)
            logits = model(x)
            loss = ctc(F.log_softmax(logits, -1).permute(1, 0, 2), y, torch.full((args.bs,), logits.shape[1]), l)
            opt.zero_grad()
            loss.backward()
            opt.step()
            n += args.bs
        print("bench: %.1f örnek/sn, %.2f sn/adım (batch %d)" % (n / (time.time() - t0), (time.time() - t0) / 20, args.bs))
        return

    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    t0 = time.time()
    run = 0.0
    for step in range(1, args.steps + 1):
        x, y, l = make_batch(gen, args.bs, rng)
        logits = model(x)
        loss = ctc(F.log_softmax(logits, -1).permute(1, 0, 2), y, torch.full((args.bs,), logits.shape[1]), l)
        opt.zero_grad()
        loss.backward()
        gn = torch.nn.utils.clip_grad_norm_(model.parameters(), 5.0)
        opt.step()
        sched.step()
        run = 0.98 * run + 0.02 * loss.item() if step > 1 else loss.item()
        if step % 50 == 0:
            print("adım %4d  loss %.4f  lr %.2e  grad %.1f  %.0f sn" % (step, run, sched.get_last_lr()[0], gn, time.time() - t0), flush=True)
        if step % args.eval_every == 0 or step == args.steps:
            acc, by, _ = eval_manifest(model, os.path.join(ROOT, "captcha_test", "set"))
            print("  DEV adım %d: exact %.2f%%  %s" % (step, acc, json.dumps({k: round(v, 1) for k, v in by.items()})), flush=True)
            model.train()
            # her değerlemede ara kontrol noktası: uzun koşu yarıda kesilse de son model kullanılabilir
            torch.save({"state_dict": model.state_dict(), "alphabet": ALPHABET, "h": H, "w": W, "train_seed": TRAIN_SEED,
                        "steps": step, "bs": args.bs, "lr": args.lr, "dev_exact_pct": round(acc, 2)}, args.out)
    print("kaydedildi: %s (%.1f MB, %.0f sn)" % (args.out, os.path.getsize(args.out) / 1e6, time.time() - t0))


if __name__ == "__main__":
    main()
