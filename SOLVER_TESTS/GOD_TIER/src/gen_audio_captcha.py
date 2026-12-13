#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_audio_captcha.py — sesli captcha test seti üretir (etiketler + TTS prompt dosyası).

Etiketler görüntü benchmark'uyla aynı alfabe ve uzunluk dağılımında üretilir (0-9a-z, 4-6).
TTS girdisi: harfleri virgülle ve boşlukla ayırarak okutma ("k 4 w ...") — sesli captcha'lar
karakteri tek tek okur; kelime olarak okutursanız ASR kelime yazdırır ve ölçüm andırma bozulur.

Çıktı: captcha_test/audio/labels.json  (etiket listesi)
        captcha_test/audio/tts_lines.txt (her satır: <idx>\t<prompt>)
"""
import json
import os
import random

OUT = "/home/z/my-project/captcha_test/audio"
N = 30
SEED = 9911  # görüntü setlerinden farklı herhangi bir tohum; hiçbir görüntü ölçümünde kullanılmadı
ALPHABET = "0123456789abcdefghijklmnopqrstuvwxyz"
VOICE = "kazi"  # '清晰标准' — net, standart telaffuz


def main():
    os.makedirs(OUT, exist_ok=True)
    rng = random.Random(SEED)
    labels = []
    lines = []
    for i in range(N):
        k = rng.randint(4, 6)
        w = "".join(rng.choice(ALPHABET) for _ in range(k))
        labels.append(w)
        prompt = ", ".join(w)  # "k, 4, w" — tek tek okuma
        lines.append("%d\t%s\t%s" % (i, prompt, VOICE))
    json.dump({"seed": SEED, "n": N, "voice": VOICE, "labels": labels},
              open(os.path.join(OUT, "labels.json"), "w"), ensure_ascii=False, indent=1)
    open(os.path.join(OUT, "tts_lines.txt"), "w").write("\n".join(lines) + "\n")
    print("etiketler:", N, "→", os.path.join(OUT, "labels.json"))


if __name__ == "__main__":
    main()
