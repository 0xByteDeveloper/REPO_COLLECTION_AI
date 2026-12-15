#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""god_decoder.py — GOD v3: olasılık-tabanlı CTC kod çözme (alfabe maskeli).

v1/v2 motoru ddddocr'un greedy argmax çıktısını kullanıyordu. Bu katman, ddddocr
ONNX oturumunun ham logits'unu alır ve kod çözmeyi biz yapar:

  1) ALFABE MASKESİ   — hedef uzay (0-9a-z) dışındaki ~6.600 sınıf (büyük O, I,
     Kiril, Çin ...) frame olasılıklarından çıkarılır; kalan 37 sınıf (blank+36)
     yeniden normalize edilir. Greedy'de maske dışı bir sınıf "argmax'ı kaparak"
     ikinci en iyi doğru karakteri gizleyebiliyordu.
  2) GREEDY / KİRİŞ   — maskeli greedy ve klasik prefix-beam (log-uzay).
  3) CTC İLERİ OLASILIĞI — P(metin | frame'ler): bir adayın belirli bir görünüm
     (varyant/motor) altında ne kadar olası olduğunu hesaplar.
  4) OLASILIK-MBR      — tüm görünülerin adaylarını toplar, her adayı tüm
     görünümlerin CTC olasılıklarının ağırlıklı toplamıyla puanlar. Levenshtein
     medoid'un ("kim daha çok benziyor") yerine "kim daha olası" kuralı.
"""
from collections import defaultdict

import cv2
import numpy as np

ALPHABET = "0123456789abcdefghijklmnopqrstuvwxyz"
NEG = -1e30


def logaddexp(a, b):
    return np.logaddexp(a, b)


class DDec:
    """ddddocr ONNX oturumu → maskeli log-olasılık matrisi (T, 37).

    ddddocr 1.6.1 model seçimi (model_loader.load_ocr_model): varsayılan ve old=True
    → common_old.onnx (13,6 MB); beta=True → common.onnx (54 MB, farklı ağ)."""

    def __init__(self, beta=False):
        import ddddocr
        from PIL import Image  # noqa: F401  (ön-işlem PIL bekliyor)
        d = ddddocr.DdddOcr(show_ad=False, beta=beta)
        # sarmalayıcıya referans canlı kalmalı: __del__ → cleanup() oturumu kapatıyor
        self.d = d
        self.eng = d.ocr_engine
        cs = self.eng.charset_manager.get_charset()
        self.idx = [0] + [cs.index(c) for c in ALPHABET]
        self.in_name = self.eng.session.get_inputs()[0].name

    def probs(self, gray):
        """gray: uint8 (H,W) gri görüntü → (T, 37) float32 olasılık (satırlar toplamı 1)."""
        from PIL import Image
        x = self.eng._preprocess_image(Image.fromarray(gray), False)
        out = self.eng.session.run(None, {self.in_name: x})[0]
        out = out[:, 0, :] if out.shape[1] == 1 else out[0]
        z = out[:, self.idx]
        z = z - z.max(-1, keepdims=True)
        p = np.exp(z)
        return (p / p.sum(-1, keepdims=True)).astype(np.float32)


def to_log(p):
    return np.log(np.maximum(p.astype(np.float32), 1e-12))


def greedy(lp):
    idx = lp.argmax(-1)
    out, prev = [], 0
    for i in idx:
        i = int(i)
        if i != prev and i != 0:
            out.append(ALPHABET[i - 1])
        prev = i
    return "".join(out)


def beam(lp, k=20, prune=-10.0):
    """CTC prefix-beam (log-uzay). Dönüş: [(metin, logP)] k-best."""
    T, C = lp.shape
    beams = {(): (0.0, NEG)}
    for t in range(T):
        row = lp[t]
        live = np.nonzero(row[1:] > prune)[0] + 1
        new = defaultdict(lambda: (NEG, NEG))
        for pfx, (pb, pnb) in beams.items():
            base = logaddexp(pb, pnb)
            # blank: iki bitiş türü de blank-biten olana gider
            a, b = new[pfx]
            new[pfx] = (logaddexp(a, base + row[0]), b)
            last = pfx[-1] if pfx else -1
            for c in live:
                c = int(c)
                s = row[c]
                p2 = pfx + (c,)
                if c == last:
                    # aynı karakter yine gelirse önek değişmez (blank-olmayan bitişten kalma)
                    a2, b2 = new[pfx]
                    new[pfx] = (a2, logaddexp(b2, pnb + s))
                    # blank'ten sonra gelirse yeni bir tekrar karakteri eklenir
                    a3, b3 = new[p2]
                    new[p2] = (a3, logaddexp(b3, pb + s))
                else:
                    a3, b3 = new[p2]
                    new[p2] = (a3, logaddexp(b3, base + s))
        items = sorted(new.items(), key=lambda kv: -logaddexp(kv[1][0], kv[1][1]))[:k]
        beams = dict(items)
    best = sorted(((logaddexp(pb, pnb), pfx) for pfx, (pb, pnb) in beams.items()), reverse=True)
    return [("".join(ALPHABET[c - 1] for c in pfx), float(s)) for s, pfx in best]


def ctc_loglik(lp, text):
    """P(text | lp): standart CTC ileri algoritması (vektörize, log-uzay)."""
    T = lp.shape[0]
    L = len(text)
    if L == 0:
        return float(lp[:, 0].sum())
    ext = np.zeros(2 * L + 1, dtype=np.int64)
    ext[1::2] = [ALPHABET.index(c) + 1 for c in text]
    a = np.full(2 * L + 1, NEG, dtype=np.float64)
    a[0] = lp[0, 0]
    a[1] = lp[0, ext[1]]
    for t in range(1, T):
        row = lp[t]
        n = a + row[ext]
        n[1:] = np.logaddexp(n[1:], a[:-1] + row[ext[1:]])
        if L > 1:
            # u → u-2'den atlama: hedef bir karakter (tek indeks) ve bir önceki karakterden
            # FARKLI ise serbesttir ("ab" ardışık frame'lerde verilebilir); aynı karakterde
            # ("aa") araya blank zorunludur, atlama yasaktır.
            for u in range(3, 2 * L + 1, 2):
                if ext[u] != ext[u - 2]:
                    n[u] = np.logaddexp(n[u], a[u - 2] + row[ext[u]])
        a = n
    return float(np.logaddexp(a[-1], a[-2]))


def ctc_loglik_batch(lp, texts):
    """Aynı görünümler (lp) altında birden çok adayın logP'si; uzunluğa göre gruplanıp vektörize.
    Skaler ctc_loglik ile aynı sonucu üretir (doğrulama: test_decoder.py)."""
    out = np.empty(len(texts), dtype=np.float64)
    T = lp.shape[0]
    for L in sorted(set(len(t) for t in texts)):
        ids = [i for i, t in enumerate(texts) if len(t) == L]
        if L == 0:
            out[ids] = lp[:, 0].sum()
            continue
        n = len(ids)
        ext = np.zeros((n, 2 * L + 1), dtype=np.int64)
        for r, i in enumerate(ids):
            ext[r, 1::2] = [ALPHABET.index(c) + 1 for c in texts[i]]
        a = np.full((n, 2 * L + 1), NEG)
        a[:, 0] = lp[0, 0]
        a[:, 1] = lp[0, ext[:, 1]]
        jump = ext[:, 3::2] != ext[:, 1:-2:2]  # u=3,5,..: hedef karakter, bir önceki karakterden farklı mı
        for t in range(1, T):
            row = lp[t]
            nw = a + row[ext]
            nw[:, 1:] = np.logaddexp(nw[:, 1:], a[:, :-1] + row[ext[:, 1:]])
            if L > 1:
                dst = nw[:, 3::2]
                nw[:, 3::2] = np.where(jump, np.logaddexp(dst, a[:, 1:-2:2] + row[ext[:, 3::2]]), dst)
            a = nw
        out[ids] = np.logaddexp(a[:, -1], a[:, -2])
    return out


def spans(lp):
    """Maskeli greedy çözelmede her çıktı karakterinin frame aralığı: [(t0, t1, sınıf)]."""
    idx = lp.argmax(-1)
    out, prev = [], 0
    for t, i in enumerate(idx):
        i = int(i)
        if i != prev and i != 0:
            out.append([t, t, i])
        elif out and i == prev and i != 0 and out[-1][2] == i:
            out[-1][1] = t
        prev = i
    return out


def neighbors(lp, text, n_alt=2, n_ins=2):
    """Tek-düzenleme komşuları: ikame (frame'lerdeki diğer yüksek sınıflar),
    silme ve araya ekleme (boş frame'lerdeki en olası sınıflar)."""
    sp = spans(lp)
    res = set()
    if "".join(ALPHABET[s - 1] for _, _, s in sp) != text:
        return res  # greedy ile aralık hizası tutmuyorsa komşu üretme
    L = len(text)
    for k, (t0, t1, c) in enumerate(sp):
        mean = lp[t0:t1 + 1].mean(0)
        alt = np.argsort(-mean)[:n_alt + 1]
        for a in alt:
            a = int(a)
            if a and a != c:
                res.add(text[:k] + ALPHABET[a - 1] + text[k + 1:])
        res.add(text[:k] + text[k + 1:])
    for k in range(L + 1):
        lo = sp[k - 1][1] + 1 if k > 0 else 0
        hi = sp[k][0] if k < L else lp.shape[0]
        if hi <= lo:
            continue
        mx = lp[lo:hi].max(0)
        for a in np.argsort(-mx)[:n_ins + 1]:
            a = int(a)
            if a:
                res.add(text[:k] + ALPHABET[a - 1] + text[k:])
    res.discard(text)
    return res


def ink_mask(gray, dark=100, line_frac=0.5):
    """Mürekkep maskesi: 3×3 medyan (tuz-biberi siler) + eşik; görüntü genişliğinin
    yarısından fazlasını kaplayan satırlar (karartma çizgisi) atılır."""
    ink = cv2.medianBlur(gray, 3) < dark
    if ink.shape[0]:
        ink = ink.copy()
        ink[ink.mean(1) >= line_frac] = False
    return ink


def ink_segments(ink, min_w=3, min_h=6):
    """Sütun izdüşümüyle karakter bölütleri [(x0,x1)]; çok küçük parçalar atılır."""
    col = ink.sum(0)
    segs, x, W = [], 0, len(col)
    while x < W:
        if col[x] > 0:
            x0 = x
            while x < W and col[x] > 0:
                x += 1
            segs.append((x0, x))
        else:
            x += 1
    out = []
    for x0, x1 in segs:
        if x1 - x0 < min_w:
            continue
        rows = np.nonzero(ink[:, x0:x1].sum(1))[0]
        if rows.size and rows[-1] - rows[0] + 1 >= min_h:
            out.append((x0, x1))
    return out


def typographic_zero_o(gray, text, margin=0.12):
    """Tipografik 0/o kuralı (parametresiz eşik 1.0 + çekimserlik marjı).
    Sans-serif fontlarda 'o' enine (h/w < 1), '0' dikine (h/w > 1) olur.
    Bölüt sayısı karakter sayısına eşit değilse dokunmaz (bükme/doodle stilleri
    birleşik glif ürettiği için orada çekimser kalır). Fonta bağımlıdır; kapatılabilir.
    Dönüş: (metin, yapılan değişiklik sayısı)."""
    if "0" not in text and "o" not in text:
        return text, 0
    ink = ink_mask(gray)
    segs = ink_segments(ink)
    if len(segs) != len(text):
        return text, 0
    out, n = list(text), 0
    for k, (x0, x1) in enumerate(segs):
        if text[k] not in "0o":
            continue
        # yükseklik: kalın oval glifin satırlarında ≥4 mürekkep pikseli bulunur; bir çizgi
        # veya gürültü parçası satır başına 1-3 piksel bırakır. En uzun bitişik bant alınır.
        good = ink[:, x0:x1].sum(1) >= 4
        best = cur = gap = 0
        for v in good:
            if v:
                cur, gap = cur + 1, 0
                best = max(best, cur)
            elif cur:
                gap += 1
                if gap > 1:
                    cur, gap = 0, 0
        r = best / float(x1 - x0) if x1 > x0 else 1.0
        if text[k] == "o" and r > 1.0 + margin:
            out[k], n = "0", n + 1
        elif text[k] == "0" and r < 1.0 - margin:
            out[k], n = "o", n + 1
    return "".join(out), n


def mbr_likelihood(cands, views, weights=None, norm=None, lam=0.0):
    """views: [(anahtar, lp)]; cands: benzersiz metin listesi.
    Puan(c) = Σ_v w_v · [logP(c|lp_v) + lam·|c|] / |c|^norm  (norm ∈ {0,1}).
    Dönüş: (en iyi metin, puanlar dict)."""
    weights = weights or {}
    cl = [c for c in cands if c]
    if not cl:
        return "", {}
    tot = np.zeros(len(cl))
    for key, lp in views:
        v = ctc_loglik_batch(lp, cl) + lam * np.array([len(c) for c in cl])
        if norm == 1:
            v = v / np.array([len(c) for c in cl], dtype=np.float64)
        tot += weights.get(key, 1.0) * v
    scores = dict(zip(cl, tot.tolist()))
    return max(scores.items(), key=lambda kv: kv[1])[0], scores
