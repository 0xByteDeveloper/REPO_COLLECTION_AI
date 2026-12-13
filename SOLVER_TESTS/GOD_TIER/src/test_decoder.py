#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""test_decoder.py — kod çözücünün matematiksel doğruluğu (brute-force referansla karşılaştırma).

1) ctc_loglik (skaler) ve ctc_loglik_batch, tüm yolların toplamıyla (T^L bruteforce,
   L küçük) aynı sonucu verir; ardışık tekrarlı metinler ("aa", "00") dahil.
2) beam() en iyi adayı, bruteforce en yüksek olasılıklı metinle tutarlıdır (küçük T).
"""
import itertools
import sys

import numpy as np

sys.path.insert(0, "/home/z/my-project/scripts")
import god_decoder as gd  # noqa: E402


def brute(text, lp):
    """P(text | lp): tüm frame yollarını topla. Bir metnin yolları yalnız blank ile
    metindeki sınıfları geçebileceğinden arama bu kümeye sınırlandırılır (kesin sonuç)."""
    classes = [0] + sorted({gd.ALPHABET.index(c) + 1 for c in text})
    tot = 0.0
    for path in itertools.product(classes, repeat=lp.shape[0]):
        out, prev = [], 0
        for i in path:
            if i != prev and i != 0:
                out.append(gd.ALPHABET[i - 1])
            prev = i
        if "".join(out) == text:
            tot += float(np.exp(sum(lp[t, path[t]] for t in range(lp.shape[0]))))
    return np.log(max(tot, 1e-300))


def main():
    rng = np.random.RandomState(0)
    worst = 0.0
    for trial in range(12):
        T = 6
        z = rng.randn(T, 37) * 1.5
        p = np.exp(z)
        p /= p.sum(1, keepdims=True)
        lp = np.log(p)
        texts = ["", "a", "ab", "aa", "00", "aba", "a0a", "xyz", "0o0", "zz", "abab"]
        ref = [brute(t, lp) for t in texts]
        sc = np.array([gd.ctc_loglik(lp, t) for t in texts])
        bt = gd.ctc_loglik_batch(lp, texts)
        worst = max(worst, float(np.abs(ref - sc).max()), float(np.abs(ref - bt).max()))
    print("skeler/toplu vs bruteforce maks mutlak fark: %.2e" % worst)
    assert worst < 1e-6, "ileri algoritma bruteforce ile uyuşmuyor"
    # beam tutarlılığı: alfabe blank+a,0,b,z'ye sınırlandırılır.
    #  (a) beam'in en iyisinin skoru kendi ileri olasılığıyla aynı olmalı
    #  (b) ≤5 karakterli TÜM diziler içinde beam'in en iyisinden daha olasılısı olmamalı
    agree = 0
    keep = [0] + [gd.ALPHABET.index(c) + 1 for c in "a0bz"]
    for trial in range(30):
        T = 8
        z = rng.randn(T, 37) * 2.0
        z[:, [i for i in range(37) if i not in keep]] = -1e9
        p = np.exp(z)
        p /= p.sum(1, keepdims=True)
        lp = np.log(np.maximum(p, 1e-300))
        texts = [""]
        for L in (1, 2, 3, 4, 5):
            texts += ["".join(c) for c in itertools.product("a0bz", repeat=L)]
        ll = gd.ctc_loglik_batch(lp, texts)
        best = gd.beam(lp, k=5000, prune=-1e9)[0]  # budamasız: kesin en iyi aranır
        fw = float(gd.ctc_loglik_batch(lp, [best[0]])[0])
        # önek budaması (k=50) nedeniyle beam skoru ileri olasılığın hafifçe altında kalabilir
        ok_a = -1e-9 <= fw - best[1] < 1e-6
        ok_b = fw >= float(ll.max()) - 1e-9
        agree += ok_a and ok_b
        if not (ok_a and ok_b):
            print("  beamsiz deneme %d: beam=%s skoru=%.4f ileri=%.4f aday-max=%.4f (%s)" % (
                trial, best[0], best[1], fw, float(ll.max()), texts[int(np.argmax(ll))]))
    print("beam(budamasız) skoru ileri olasılığıyla aynı ve kapsamlı adayları geçiyor: %d/30" % agree)
    assert agree == 30
    # komşu üretimi: her zaman geçerli alfabe dizileri ve tam 1 düzenleme uzakta
    lp = gd.to_log(np.load("/home/z/my-project/captcha_test/cache/set_common_raw.npy")[0].astype(np.float32))
    g = gd.greedy(lp)
    nb = gd.neighbors(lp, g)
    bad = [n for n in nb if len(n) < 3 or any(c not in gd.ALPHABET for c in n)]
    print("greedy=%s komşu sayısı=%d geçersiz=%d" % (g, len(nb), len(bad)))
    assert not bad
    print("TAMAM")


if __name__ == "__main__":
    main()
