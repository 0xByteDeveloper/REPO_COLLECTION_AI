#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""noise_audio.py — temiz TTS wav'larına reCAPTCHA tarzı gürültü ekler (üretim tarafı).

İki seviye:
  noisy4 : SNR ~4 dB (reCAPTCHA'nın hafif~orta gürültüsüne benzer yoğunluk; kesin eşdeğeri değil)
  noisy2 : SNR ~2 dB (ağır)
Gürültü = beyaz gürültü + 0-8 kHz'e enerjisi yayılmış düşük geçiren bileşen; ses seviyesi
konuşmaya göre SNR hedefine ölçeklenir. Kesin eşdeğeri değil, benzer zorlukta bir üretimdir.

Kullanım: python noise_audio.py
"""
import json
import os

import numpy as np
import wave

AUDIO = "/home/z/my-project/captcha_test/audio"
SR = 24000  # TTS üretimi 24 kHz


def read_wav(fp):
    with wave.open(fp, "rb") as w:
        assert w.getframerate() == SR, "örnek hızı %d != %d" % (w.getframerate(), SR)
        assert w.getnchannels() == 1, "kanal sayısı %d" % w.getnchannels()
        assert w.getsampwidth() == 2
        return np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16)


def write_wav(fp, x):
    with wave.open(fp, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(x.astype(np.int16).tobytes())


def snr_noise(x, snr_db, rng):
    sig_p = np.mean(x.astype(np.float64) ** 2)
    n = rng.standard_normal(len(x))
    n = np.convolve(n, np.ones(3) / 3.0, mode="same")  # hafif düşük geçiren bileşen
    n_p = np.mean(n ** 2)
    n *= np.sqrt(sig_p / (10.0 ** (snr_db / 10.0)) / max(n_p, 1e-12))
    return np.clip(x + n, -32768, 32767)


def main():
    rng = np.random.default_rng(9911)
    labels = json.load(open(os.path.join(AUDIO, "labels.json")))["labels"]
    for lvl, snr in (("noisy4", 4.0), ("noisy2", 2.0)):
        os.makedirs(os.path.join(AUDIO, lvl), exist_ok=True)
        made = 0
        for i, lab in enumerate(labels):
            src = os.path.join(AUDIO, "clean", "%d.wav" % i)
            if not os.path.exists(src):  # TTS hız sınırına takılan eksik örnek atlanır
                continue
            x = read_wav(src)
            write_wav(os.path.join(AUDIO, lvl, "%d.wav" % i), snr_noise(x, snr, rng))
            made += 1
        print("%s: %d dosya (SNR ~%.0f dB)" % (lvl, made, snr))


if __name__ == "__main__":
    main()
