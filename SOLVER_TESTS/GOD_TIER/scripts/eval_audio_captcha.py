#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""eval_audio_captcha.py — ASR transkripsiyonlarını etiketlerle karşılaştırır.

ASR çıktısı konuşma yazımıdır ("k, 4, w" → "K 4 W" gibi). Normalizasyon:
küçük harf → noktalama/boşluk at → yalnız 0-9a-z tut → birleştir.
exact = normalize(transkripsiyon) == etiket.

Kullanım: python eval_audio_captcha.py
Çıktı:  captcha_test/audio/results_audio.json (rapor üretimi bu dosyayı okur)
"""
import json
import os
import re
import sys

AUDIO = "/home/z/my-project/captcha_test/audio"
ALPHA = "0123456789abcdefghijklmnopqrstuvwxyz"

# STT harf adlarını kelime olarak yazar ("zero", "by", "you"); çözücü tarafında standart
# olan kelime→harf eşleme tablosu. Ham metrik (eşlemesiz) ayrıca raporlanır.
WORD2CHAR = {
    "zero": "0", "one": "1", "two": "2", "three": "3", "four": "4", "five": "5",
    "six": "6", "seven": "7", "eight": "8", "nine": "9",
    "a": "a", "bee": "b", "be": "b", "by": "b", "sea": "c", "see": "c", "dee": "d",
    "ee": "e", "eye": "i", "eff": "f", "gee": "g", "jay": "j", "kay": "k", "el": "l",
    "ell": "l", "em": "m", "en": "n", "oh": "o", "pee": "p", "cue": "q", "que": "q",
    "are": "r", "es": "s", "ess": "s", "tee": "t", "tea": "t", "you": "u", "vee": "v",
    "ex": "x", "why": "y", "zee": "z", "zed": "z",
}
FILLERS = {"and", "comma", "dot", "period", "uh", "um"}  # araya giren dolgu kelimeleri


def norm(t):
    return "".join(c for c in (t or "").lower() if c in ALPHA)


def norm_mapped(t):
    """kelime→harf eşlemesiyle normalizasyon; eşlenmeyen kelimelerdeki harfler olduğu gibi kalır."""
    words = re.split(r"[^a-z0-9]+", (t or "").lower())
    out = []
    for w in words:
        if not w or w in FILLERS:
            continue
        if w in WORD2CHAR:
            out.append(WORD2CHAR[w])
        else:
            out.append(norm(w))
    return "".join(out)


def main():
    labels = json.load(open(os.path.join(AUDIO, "labels.json")))["labels"]
    out = {}
    for lvl in ("clean", "noisy4", "noisy2"):
        preds, mapped, raws, missing = [], [], [], 0
        for i in range(len(labels)):
            fp = os.path.join(AUDIO, lvl, "%d.json" % i)
            if not os.path.exists(fp):
                missing += 1
                preds.append("")
                mapped.append("")
                raws.append(None)
                continue
            t = json.load(open(fp)).get("text", "")
            raws.append(t)
            preds.append(norm(t))
            mapped.append(norm_mapped(t))
        exact = sum(p == l for p, l in zip(preds, labels))
        exact_m = sum(p == l for p, l in zip(mapped, labels))
        hit = tot = 0
        hitm = 0
        for p, pm, l in zip(preds, mapped, labels):
            for a, b in zip(p, l):
                tot += 1
                hit += a == b
            for a, b in zip(pm, l):
                hitm += a == b
        out[lvl] = {"n": len(labels), "exact": exact, "exact_pct": round(100.0 * exact / len(labels), 2),
                    "exact_mapped": exact_m, "exact_mapped_pct": round(100.0 * exact_m / len(labels), 2),
                    "cacc_pct": round(100.0 * hit / max(tot, 1), 2),
                    "cacc_mapped_pct": round(100.0 * hitm / max(tot, 1), 2), "missing": missing,
                    "preds": preds, "mapped": mapped, "raw": raws}
        print("%-7s exact %5.2f%% (%d/%d)  eşlemeli exact %5.2f%% (%d/%d)  cacc %5.2f%%/eşlemeli %5.2f%%  eksik-json %d" % (
            lvl, out[lvl]["exact_pct"], exact, len(labels), out[lvl]["exact_mapped_pct"], exact_m, len(labels),
            out[lvl]["cacc_pct"], out[lvl]["cacc_mapped_pct"], missing))
        for i, (p, l) in enumerate(zip(preds, labels)):
            if p != l:
                print("   hata: %s → %r (ham: %r)" % (l, p, raws[i]))
    json.dump(out, open(os.path.join(AUDIO, "results_audio.json"), "w"), ensure_ascii=False, indent=1)
    print("yazıldı:", os.path.join(AUDIO, "results_audio.json"))


if __name__ == "__main__":
    main()
