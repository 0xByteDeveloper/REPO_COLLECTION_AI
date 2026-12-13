#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""god_solver.py — GOD SSS TIER görüntü-captcha motoru (THANOS_FIX ölçüm dersleri üzerine).

Ders 1 (önceki rapordan): OTSU/morfoloji klasik hattı CNN'e (%71→%36,7) ZARAR verir.
  → Bu motorda klasik eşikleme YOK; yalnız doku-koruyucu dönüşümler var.
Ders 2: gürültü sadece ölçülünce düzeltilmeli (H_adaptive).
  → Varyant bankası bu ikisini genelleştirir: her görüntü 12 bağımsız "görünüme"
    girer, ddddocr her görünümden bir tahmin üretir, konsensüs karar verir.

Katmanlar:
  1) VARYANT BANKASI  — 12 doku-koruyucu ön-işlem (ham, medyan, CLAHE, unsharp,
     upscale2x, pad, upscale+pad, rot±2°, gamma, bilateral, medyan+CLAHE, invert-uyum)
  2) KONSENSÜS        — (a) MBR medoid: tüm tahminler arası Levenshtein toplamını
     minimize eden tahmin; (b) pozisyon oylaması: i. karakterde ağırlıklı çoğunluk.
  3) AĞIRLIK ALTYAPISI — varyant ağırlıkları dev setinden ölçülür (fit_weights),
     held-out'da dondurulmuş kullanılır. (Test sızıntısı yok: ağırlık kaynağı ≠ ölçüm seti.)
"""
import cv2
import numpy as np

try:
    import ddddocr
    _D = ddddocr.DdddOcr(show_ad=False)
except Exception:
    _D = None

try:
    import pytesseract
    from PIL import Image as _PIL
    _HAVE_TESS = True
except Exception:
    _HAVE_TESS = False

_TESS_CFG = "--psm 7 -c tessedit_char_whitelist=0123456789abcdefghijklmnopqrstuvwxyz"
_ALNUM = set("0123456789abcdefghijklmnopqrstuvwxyz")


# ---------------------------------------------------------------- yardımcılar
def _norm(s):
    return "".join(c for c in str(s or "").strip().lower() if c in _ALNUM)


def levenshtein(a, b):
    if a == b:
        return 0
    if not a:
        return len(b)
    if not b:
        return len(a)
    prev = list(range(len(b) + 1))
    for i, ca in enumerate(a, 1):
        cur = [i]
        for j, cb in enumerate(b, 1):
            cur.append(min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (ca != cb)))
        prev = cur
    return prev[-1]


# ------------------------------------------------------------ varyant bankası
def V_raw(g):
    return g

def V_median3(g):
    return cv2.medianBlur(g, 3)

def V_clahe(g):
    return cv2.createCLAHE(2.0, (8, 8)).apply(g)

def V_unsharp(g):
    blur = cv2.GaussianBlur(g, (0, 0), 3)
    return cv2.addWeighted(g, 1.6, blur, -0.6, 0)

def V_up2(g):
    return cv2.resize(g, None, fx=2.0, fy=2.0, interpolation=cv2.INTER_CUBIC)

def V_pad(g):
    return cv2.copyMakeBorder(g, 10, 10, 10, 10, cv2.BORDER_CONSTANT, value=255)

def V_up2_pad(g):
    return V_pad(V_up2(g))

def V_rot_m2(g):
    h, w = g.shape
    M = cv2.getRotationMatrix2D((w / 2, h / 2), -2.0, 1.0)
    return cv2.warpAffine(g, M, (w, h), flags=cv2.INTER_CUBIC, borderValue=255)

def V_rot_p2(g):
    h, w = g.shape
    M = cv2.getRotationMatrix2D((w / 2, h / 2), 2.0, 1.0)
    return cv2.warpAffine(g, M, (w, h), flags=cv2.INTER_CUBIC, borderValue=255)

def V_gamma08(g):
    lut = np.array([((i / 255.0) ** 0.8) * 255 for i in range(256)], np.uint8)
    return cv2.LUT(g, lut)

def V_bilateral(g):
    return cv2.bilateralFilter(g, 9, 75, 75)

def V_median_clahe(g):
    return V_clahe(V_median3(g))

def V_up2_unsharp(g):
    return V_unsharp(V_up2(g))

# ---- GOD katman 2: stil-spesifik varyantlar (dev teşhisinden: homojen banka
# ---- konsensüsü kazandıramıyor; kazanç varyant çeşitliliğinden gelir)

def V_adaptive(g):
    """H_adaptive dersi: gürültü ölçülmedikçe medyan dokunmasın."""
    bg = np.median(g)
    mad = float(np.mean(np.abs(g.astype(np.int16) - bg)))
    return cv2.medianBlur(g, 3) if mad > 18 else g

def V_up3(g):
    return cv2.resize(g, None, fx=3.0, fy=3.0, interpolation=cv2.INTER_CUBIC)

def V_deskew(g):
    """Hough-tabanlı satır eğimi düzeltme (s3_warp için)."""
    edges = cv2.Canny(g, 50, 150)
    lines = cv2.HoughLinesP(edges, 1, np.pi / 180, 40, minLineLength=25, maxLineGap=6)
    if lines is None:
        return g
    angs = []
    for ln in lines[:, 0]:
        x1, y1, x2, y2 = ln
        if abs(x2 - x1) < 5:
            continue
        angs.append(np.degrees(np.arctan2(y2 - y1, x2 - x1)))
    if not angs:
        return g
    angs = [a for a in angs if abs(a) < 30]
    if not angs:
        return g
    ang = float(np.median(angs))
    if abs(ang) < 0.5:
        return g
    h, w = g.shape
    M = cv2.getRotationMatrix2D((w / 2, h / 2), -ang, 1.0)
    return cv2.warpAffine(g, M, (w, h), flags=cv2.INTER_CUBIC, borderValue=255)

def V_shadow_div(g):
    """Arka plan bölme ile gölge/gradyan kaldırma (s5_doodle için):
    bg = büyük yarıçaplı medyan; out = g/bg*255."""
    bg = cv2.medianBlur(g, 31)
    bg = np.maximum(bg, 1).astype(np.float32)
    out = np.clip(g.astype(np.float32) / bg * 255.0, 0, 255).astype(np.uint8)
    return out

def V_up3_shadow(g):
    return V_shadow_div(V_up3(g))

VARIANTS = [
    ("raw", V_raw),
    ("median3", V_median3),
    ("clahe", V_clahe),
    ("unsharp", V_unsharp),
    ("up2", V_up2),
    ("pad", V_pad),
    ("up2_pad", V_up2_pad),
    ("rot_m2", V_rot_m2),
    ("rot_p2", V_rot_p2),
    ("gamma08", V_gamma08),
    ("bilateral", V_bilateral),
    ("median_clahe", V_median_clahe),
    ("up2_unsharp", V_up2_unsharp),
    ("adaptive", V_adaptive),
    ("up3", V_up3),
    ("deskew", V_deskew),
    ("shadow_div", V_shadow_div),
    ("up3_shadow", V_up3_shadow),
]

VARIANT_NAMES = [n for n, _ in VARIANTS]


# --------------------------------------------------------------- ddddocr katmanı
def dddd_pred(img):
    if _D is None:
        raise RuntimeError("ddddocr yok")
    return _norm(_D.classification(img))


def tess_pred(gray):
    """tesseract 5 bu sandbox'ta bazı görüntülerde SIGFPE çekiyor (core-dump 'core'
    dosyasının kaynağı). Hata → boş tahmin; motor bu varyantı 'kaynak' sayar."""
    if not _HAVE_TESS:
        return ""
    try:
        return _norm(pytesseract.image_to_string(_PIL.fromarray(gray), config=_TESS_CFG))
    except Exception:
        try:  # bir kez, küçük ölçekle tekrar
            small = cv2.resize(gray, None, fx=0.8, fy=0.8, interpolation=cv2.INTER_AREA)
            return _norm(pytesseract.image_to_string(_PIL.fromarray(small), config=_TESS_CFG))
        except Exception:
            return ""


def predict_bank(gray):
    """12+1 varyant tahmini → dict{isim: tahmin}."""
    out = {}
    for name, fn in VARIANTS:
        out[name] = dddd_pred(fn(gray))
    out["tess_raw"] = tess_pred(gray)
    return out


# ------------------------------------------------------------------ konsensüs
def mbr(preds, weights=None):
    """Medoid MBR: Levenshtein toplamı minimal tahmin (ağırlıklı)."""
    cand = [p for p in preds.values() if p]
    if not cand:
        return ""
    if weights is None:
        best, bd = cand[0], None
        for c in cand:
            d = sum(levenshtein(c, o) for o in cand)
            if bd is None or d < bd:
                best, bd = c, d
        return best
    wc = [(c, weights.get(k, 1.0)) for k, c in preds.items() if c]
    best, bd = wc[0][0], None
    for c, w in wc:
        d = sum(w * levenshtein(c, o) for o, _ in wc)
        if bd is None or d < bd:
            best, bd = c, d
    return best


def posvote(preds, weights=None):
    """Pozisyon oylaması: i. karakterde ağırlıklı çoğunluk; eşlikte en sık."""
    from collections import Counter
    cands = [(p, (weights or {}).get(k, 1.0)) for k, p in preds.items() if p]
    if not cands:
        return ""
    L = max(len(p) for p, _ in cands)
    out = []
    for i in range(L):
        votes = Counter()
        for p, w in cands:
            if i < len(p):
                votes[p[i]] += w
        if not votes:
            break
        ch, n = votes.most_common(1)[0]
        # zayıf çoğunluk (toplam ağırlığın yarı altı) → en sık karakter kalır,
        # ama boş pozisyon üretme: en az 1 oy şartı zaten sağlandı
        out.append(ch)
    return "".join(out)


def fit_weights(rows):
    """rows: [{bank: {varyant: tahmin}, label}] → her varyant için dev-set exact oranı.
    Ağırlık = 0.5 + exact_oranı (hiçbir varyant 0 ağırlığı alamaz — oylama çeşitliliği)."""
    w = {}
    for name in VARIANT_NAMES + ["tess_raw"]:
        hit = tot = 0
        for r in rows:
            p = r["bank"].get(name, "")
            tot += 1
            hit += (p == r["label"])
        w[name] = 0.5 + (hit / tot if tot else 0.0)
    return w


# ------------------------------------------------- GOD katman 3: seçimli konsensüs
def mbr_topk(preds, weights, k):
    """Dev dersi: homojen zayıf banka konsensüsü çekiyor. Önce ağırlığa göre
    top-k varyanta filtrele, sonra aralarında MBR."""
    keys = [k2 for k2, p in preds.items() if p]
    keys.sort(key=lambda n2: -(weights or {}).get(n2, 1.0))
    keys = keys[:k]
    return mbr({n2: preds[n2] for n2 in keys})


def detect_style(g):
    """Basit stil-yönlendirici (görüntüden, etiketten DEĞİL — sızıntı yok).
    Dönüş: 's5_doodle' | 's2_noise' | 's4_lines' | 's3_warp' | 's1_basic'"""
    bg = np.median(g)
    mad = float(np.mean(np.abs(g.astype(np.int16) - bg)))
    if mad > 18:
        return "s2_noise"
    # gölge/gradyan: satır medyanlarının yayılımı
    rowmed = np.median(g, axis=1).astype(np.int16)
    if float(np.ptp(rowmed)) > 60 or float(np.std(rowmed)) > 18:
        return "s5_doodle"
    # uzun çizgiler
    edges = cv2.Canny(g, 50, 150)
    lines = cv2.HoughLinesP(edges, 1, np.pi / 180, 40, minLineLength=30, maxLineGap=4)
    if lines is not None and len(lines) >= 3:
        segs = [l.reshape(4) for l in np.asarray(lines)]  # (x1,y1,x2,y2) — şekil bağımsız
        angs = [np.degrees(np.arctan2(int(s[3]) - int(s[1]), int(s[2]) - int(s[0])))
                for s in segs if abs(int(s[2]) - int(s[0])) > 5]
        if sum(1 for a in angs if abs(a) < 8) >= 2:
            return "s4_lines"
        if angs and float(np.median([abs(a) for a in angs if abs(a) < 30])) > 3:
            return "s3_warp"
    return "s1_basic"


def route_consensus(g, bank, weights, style_top):
    """Stil-yönlendirme: tespit edilen stilin dev'de en iyi 3 varyantıyla MBR."""
    st = detect_style(g)
    names = style_top.get(st, ["raw"])[:3]
    sub = {n: bank[n] for n in names if bank.get(n)}
    if not sub:
        return ""
    return mbr(sub)
