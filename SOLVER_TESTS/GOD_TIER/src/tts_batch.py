#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""tts_batch.py — tts_lines.txt'deki prompt'ları TTS ile wav'a çevirir.

Satır biçimi: <idx>\t<prompt>\t<ses>
Çıktı: captcha_test/audio/clean/<idx>.wav

Kullanım: python tts_batch.py
"""
import os
import subprocess
import sys
import time

AUDIO = "/home/z/my-project/captcha_test/audio"


def main():
    lines = [l.rstrip("\n").split("\t") for l in open(os.path.join(AUDIO, "tts_lines.txt")) if l.strip()]
    n_ok = 0
    for i, (idx, prompt, voice) in enumerate(lines):
        dst = os.path.join(AUDIO, "clean", "%s.wav" % idx)
        if os.path.exists(dst) and os.path.getsize(dst) > 1000:
            n_ok += 1  # yarıda kesilen koşuda üretilmiş dosyaları yeniden üretme
            continue
        for attempt in range(4):  # 429: hız sınırı — bekle ve tekrar dene
            r = subprocess.run(["z-ai", "tts", "-i", prompt, "-o", dst, "--voice", voice],
                               capture_output=True, text=True, timeout=180)
            ok = os.path.exists(dst) and os.path.getsize(dst) > 1000
            if ok:
                break
            if "429" in (r.stderr or "") + (r.stdout or ""):
                time.sleep(20 * (attempt + 1))
            else:
                print("  hata idx=%s: %s" % (idx, (r.stderr or r.stdout).strip()[-200:]), flush=True)
                break
        n_ok += ok
    print("TTS: %d/%d dosya" % (n_ok, len(lines)))
    return 0 if n_ok == len(lines) else 1


if __name__ == "__main__":
    sys.exit(main())
