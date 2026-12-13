#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""asr_batch.py — bir gürültü seviyesindeki wav'ları ASR'ye verir (429 hız sınırına dayanıklı).

Kullanım: python asr_batch.py clean|noisy4|noisy2 [başlangıç_idx]
Çıktı:   captcha_test/audio/<seviye>/<idx>.json
"""
import os
import subprocess
import sys
import time

AUDIO = "/home/z/my-project/captcha_test/audio"


def main():
    lvl = sys.argv[1]
    start = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    wavs = sorted((f for f in os.listdir(os.path.join(AUDIO, lvl)) if f.endswith(".wav")),
                  key=lambda s: int(s[:-4]))
    n_ok = miss = 0
    for f in wavs:
        idx = int(f[:-4])
        if idx < start:
            continue
        dst = os.path.join(AUDIO, lvl, "%d.json" % idx)
        if os.path.exists(dst):
            n_ok += 1  # yarıda kesilen koşuda üretilmiş sonuçları yeniden isteme
            continue
        for attempt in range(6):
            r = subprocess.run(["z-ai", "asr", "-f", os.path.join(AUDIO, lvl, f), "-o", dst],
                               capture_output=True, text=True, timeout=240)
            if os.path.exists(dst):
                n_ok += 1
                break
            if "429" in (r.stderr or "") + (r.stdout or ""):
                time.sleep(15 * (attempt + 1))
            else:
                print("  hata idx=%d: %s" % (idx, (r.stderr or r.stdout).strip()[-150:]), flush=True)
                break
        else:
            miss += 1
        time.sleep(1.0)  # hız sınırına takılmamak için çağrılar arası minimum bekleme
    print("%s: %d/%d ASR sonucu (eksik %d)" % (lvl, n_ok, len(wavs), miss))
    return 0


if __name__ == "__main__":
    sys.exit(main())
