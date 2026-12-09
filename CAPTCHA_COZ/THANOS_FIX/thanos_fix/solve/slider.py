"""Slider (jigsaw) solvers — the single most common interactive type in the
1M-repo corpus (52,694 repos in the 滑块 band alone).

Three strategies, in the exact combination the top repos use:

  slide_match(bg, piece)    — template matching of the piece on the
                              background; grayscale TM_CCOEFF_NORMED,
                              with Canny-edge variant when the piece has
                              an alpha halo (ddddocr `slide_match`).
  slide_comparison(a, b)    — two full backgrounds (with-gap vs filled):
                              cv2.absdiff + morphology + largest contour
                              (ddddocr `slide_comparison`).
  gap_from_gradient(bg)     — no piece available: detect the notch from
                              column-wise Sobel energy (SliderCaptchaOcr).

All return pixel distance from the left edge of the background to the gap.
"""
from __future__ import annotations

from typing import Optional, Tuple

from ..common.logging import get_logger
from ..common.types import CaptchaError

log = get_logger("slider")


def _cv():
    try:
        import cv2  # type: ignore
        import numpy as np
        return cv2, np
    except ImportError as exc:
        raise CaptchaError("opencv-python + numpy required for slider solving") from exc


def _prep(image):
    from ..common.images import ensure_pil, crop_alpha
    pil = ensure_pil(image)
    return pil, crop_alpha(pil)


def slide_match(background, piece, simple_target: bool = False,
                use_edges: bool = True, skip_rest_region: bool = True
                ) -> Tuple[int, float]:
    """Template-match the puzzle piece against the background.

    Returns (distance_px, confidence). Strategy ladder:
    1. simple_target: plain grayscale TM_CCOEFF_NORMED (ddddocr simple).
    2. alpha-cropped piece: try edge matching first (robust to halo/noise
       overlays); if its confidence is weak, fall back to grayscale match.

    skip_rest_region: when the piece image was cut from the background's
    left edge (the common widget layout), the piece matches ITSELF at
    x=0 with a perfect score. We mask that resting strip so the match
    lands on the actual gap (the technique ddddocr users apply for
    pieces cut from the source background).
    """
    cv2, np = _cv()
    bg = np.asarray(ensure_pil(background).convert("RGB"))
    _, piece_cropped = _prep(piece)
    piece = np.asarray(piece_cropped.convert("RGB"))

    ph, pw = piece.shape[:2]
    bh, bw = bg.shape[:2]
    if ph >= bh or pw >= bw:
        raise CaptchaError("piece larger than background — wrong inputs?")

    bg_gray = cv2.cvtColor(bg, cv2.COLOR_RGB2GRAY)
    piece_gray = cv2.cvtColor(piece, cv2.COLOR_RGB2GRAY)

    # mask the resting strip (piece width + margin) at the left edge
    if skip_rest_region:
        margin = int(pw * 1.2)
        if margin < bg_gray.shape[1] - pw:
            bg_gray[:, :margin] = 0

    def _match(tpl, target):
        res = cv2.matchTemplate(target, tpl, cv2.TM_CCOEFF_NORMED)
        _, max_val, _, max_loc = cv2.minMaxLoc(res)
        return max_loc[0], float(max_val)

    if simple_target:
        return _match(piece_gray, bg_gray)

    if use_edges:
        bg2 = cv2.cvtColor(np.asarray(
            ensure_pil(background).convert("RGB")), cv2.COLOR_RGB2GRAY)
        if skip_rest_region:
            bg2[:, :margin] = 0
        bg_edges = cv2.Canny(bg2, 50, 150)
        piece_edges = cv2.Canny(piece_gray, 50, 150)
        # a blank edge map would match anything with a perfect score —
        # only trust edge matching when the piece actually HAS edges
        if (piece_edges > 0).mean() >= 0.01 and (bg_edges > 0).mean() >= 0.001:
            x_e, c_e = _match(piece_edges, bg_edges)
            if c_e >= 0.35:
                return x_e, c_e
    x_g, c_g = _match(piece_gray, bg_gray)
    if c_g >= 0.85:
        # high-confidence texture match: the piece is rendered inside the
        # gap (the common case on geetest-style widgets)
        return x_g, c_g
    # weak/medium confidence: the hole is likely burned into the
    # background with the piece rendered semi-transparent or not at all —
    # locate the hole itself (dark flat run / edge pair)
    try:
        x_h = gap_from_gradient(background)
        return x_h, c_g
    except CaptchaError:
        return x_g, c_g


def slide_comparison(image_with_gap: Optional[object] = None,
                     image_filled=None,
                     bg_a=None, bg_b=None) -> int:
    """Two-frame comparison: locate the differing (gap) region.

    Accepts either (image_with_gap, image_filled) or legacy (bg_a, bg_b)
    ordering — ddddocr's slide_comparison uses (target, background).
    """
    cv2, np = _cv()
    if image_with_gap is None and bg_a is not None:
        image_with_gap, image_filled = bg_a, bg_b
    a = np.asarray(ensure_pil(image_with_gap).convert("RGB")).astype(np.uint8)
    b = np.asarray(ensure_pil(image_filled).convert("RGB")).astype(np.uint8)
    if a.shape != b.shape:
        # align heights, keep width of the wider
        h = min(a.shape[0], b.shape[0])
        a = a[:h]; b = b[:h]
    diff = cv2.absdiff(a, b)
    gray = cv2.cvtColor(diff, cv2.COLOR_RGB2GRAY)
    _, binary = cv2.threshold(gray, 30, 255, cv2.THRESH_BINARY)
    kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (5, 5))
    binary = cv2.morphologyEx(binary, cv2.MORPH_CLOSE, kernel)
    binary = cv2.morphologyEx(binary, cv2.MORPH_OPEN, kernel)
    contours, _ = cv2.findContours(binary, cv2.RETR_EXTERNAL,
                                   cv2.CHAIN_APPROX_SIMPLE)
    if not contours:
        raise CaptchaError("no gap region found between frames")
    largest = max(contours, key=cv2.contourArea)
    x, _, _, _ = cv2.boundingRect(largest)
    return int(x)


def gap_from_gradient(background, scan_ratio: float = 0.9,
                      skip_left: Optional[int] = None) -> int:
    """Piece-less gap detection (tzg-nz/SliderCaptchaOcr lineage).

    Two detectors, best-match wins:
    1. Dark flat run — the carved notch is a wide run of dark,
       low-variance columns inside the middle band (works on photo
       backgrounds where the piece hole is burned into the image).
    2. Sobel column energy — the notch's vertical edge pair produces the
       strongest horizontal-gradient band (works when the hole is only
       outlined, e.g. anti-CSI overlays).
    """
    cv2, np = _cv()
    bg = np.asarray(ensure_pil(background).convert("RGB"))
    gray = cv2.cvtColor(bg, cv2.COLOR_RGB2GRAY)
    h, w = gray.shape
    band_y0, band_y1 = int(h * (1 - scan_ratio) / 2), int(h * (1 + scan_ratio) / 2)
    band = gray[band_y0:band_y1]

    skip = skip_left if skip_left is not None else int(w * 0.05)
    skip = max(0, min(skip, w - 2))

    # --- 1) dark flat run ------------------------------------------------
    col_mean = band.mean(axis=0)
    col_std = band.std(axis=0)
    dark = (col_mean < 60) & (col_std < 25)
    best_len, best_start, cur_len, cur_start = 0, -1, 0, 0
    for x in range(skip, w):
        if dark[x]:
            if cur_len == 0:
                cur_start = x
            cur_len += 1
            if cur_len > best_len:
                best_len, best_start = cur_len, cur_start
        else:
            cur_len = 0
    if best_len >= 10:
        # the rounded corners eat a few columns; the piece's left edge
        # sits at the run start minus a small correction
        return max(0, best_start - 4)

    # --- 2) Sobel energy --------------------------------------------------
    band_f = band.astype(np.float32)
    gx = cv2.Sobel(band_f, cv2.CV_32F, 1, 0, ksize=3)
    energy = np.abs(gx).sum(axis=0)
    kernel = np.ones(5) / 5.0
    energy = np.convolve(energy, kernel, mode="same")
    x = int(np.argmax(energy[skip:]) + skip)
    return x


def human_trajectory(distance: int, duration_ms: int = 900,
                     wobble: float = 1.0) -> list:
    """Generate a human-like drag trajectory (kangleyao/slider-captcha-lab).

    Eased acceleration with per-step jitter and slight overshoot+correction,
    which is what separates accepted drags from bot-flagged linear ones.
    Returns [(dx, dy, dt_ms), ...] relative movements.
    """
    import random

    if distance <= 0:
        return [(0, 0, 0)]
    steps = max(12, int(distance / 12))
    # ease-out curve: fast start, gentle landing
    offsets = []
    t = 0.0
    for i in range(steps + 1):
        t = i / steps
        eased = 1 - (1 - t) ** 3          # cubic ease-out
        offsets.append(eased * distance)
    traj = []
    prev = 0.0
    for i, off in enumerate(offsets):
        dx = off - prev
        prev = off
        dy = random.uniform(-wobble, wobble) * (1 if i % 2 else -1)
        dt = duration_ms / steps + random.uniform(-4, 8)
        traj.append((int(round(dx)), int(round(dy)), max(4, int(dt))))
    # overshoot and come back (very human)
    if distance > 20:
        traj.append((2, 0, random.randint(30, 60)))
        traj.append((-2, 0, random.randint(40, 90)))
    return traj


from ..common.images import ensure_pil  # noqa: E402  (used by helpers above)


# ===========================================================================
# v1.1 — slider refinements from the gap analysis
# (ssim_compare: 6 repos, orb_features: 1, hough_transform: 2)
# ===========================================================================
def refine_with_ssim(background, piece, x_guess: int, window: int = 24,
                     step: int = 1, mode: str = "auto") -> Tuple[int, float]:
    """Refine a slider answer with windowed SSIM scoring (ssim_compare
    technique). Two regimes, auto-selected around the guess:

    max-mode  — the piece is rendered semi-transparent INSIDE the gap:
                the gap x maximizes structural similarity.
    min-mode  — the hole is burned dark with the piece absent: the gap
                x MINIMIZES SSIM (max structural mismatch), which is
                exactly where the piece was torn out.

    `auto` picks the mode whose extremum is farther from the median
    score (i.e. the more decisive signal).
    """
    cv2, np = _cv()
    bg = np.asarray(ensure_pil(background).convert("RGB"))
    _, piece_cropped = _prep(piece)
    piece = np.asarray(piece_cropped.convert("RGB"))
    ph, pw = piece.shape[:2]
    bg_gray = cv2.cvtColor(bg, cv2.COLOR_RGB2GRAY).astype(np.float32)
    p_gray = cv2.cvtColor(piece, cv2.COLOR_RGB2GRAY).astype(np.float32)

    def _ssim(a, b):
        # lightweight SSIM (no skimage dependency): luminance+contrast+structure
        mu_a, mu_b = a.mean(), b.mean()
        va, vb = a.var(), b.var()
        cov = ((a - mu_a) * (b - mu_b)).mean()
        c1, c2 = 6.5025, 58.5225
        return ((2 * mu_a * mu_b + c1) * (2 * cov + c2)) / \
               ((mu_a ** 2 + mu_b ** 2 + c1) * (va + vb + c2))

    # find the row band with the most texture (where the piece track runs)
    band_scores = []
    for y0 in range(0, bg_gray.shape[0] - ph + 1, max(1, ph // 2)):
        band_scores.append((bg_gray[y0:y0 + ph].var(), y0))
    band_scores.sort(reverse=True)
    y_band = band_scores[0][1]

    xs, ss = [], []
    for x in range(max(0, x_guess - window),
                   min(bg_gray.shape[1] - pw, x_guess + window) + 1, step):
        region = bg_gray[y_band:y_band + ph, x:x + pw]
        if region.shape != p_gray.shape:
            continue
        xs.append(x)
        ss.append(_ssim(region, p_gray))
    if not xs:
        return x_guess, 0.0
    if mode == "max":
        i = int(max(range(len(ss)), key=lambda k: ss[k]))
    elif mode == "min":
        i = int(min(range(len(ss)), key=lambda k: ss[k]))
    else:  # auto: choose the more decisive extremum
        med = sorted(ss)[len(ss) // 2]
        i_max = max(range(len(ss)), key=lambda k: ss[k])
        i_min = min(range(len(ss)), key=lambda k: ss[k])
        i = i_max if (ss[i_max] - med) >= (med - ss[i_min]) else i_min
    return xs[i], float(ss[i])


def gap_from_orb(background, piece) -> Optional[int]:
    """Feature-based gap location (orb_features technique): match ORB
    keypoints between piece and background, then take the median x-offset
    of good matches. Robust when the piece is scaled or slightly warped."""
    cv2, np = _cv()
    bg = np.asarray(ensure_pil(background).convert("RGB"))
    _, piece_cropped = _prep(piece)
    piece = np.asarray(piece_cropped.convert("RGB"))
    bg_gray = cv2.cvtColor(bg, cv2.COLOR_RGB2GRAY)
    p_gray = cv2.cvtColor(piece, cv2.COLOR_RGB2GRAY)
    orb = cv2.ORB_create(nfeatures=500)
    kp1, des1 = orb.detectAndCompute(p_gray, None)
    kp2, des2 = orb.detectAndCompute(bg_gray, None)
    if des1 is None or des2 is None or len(kp1) < 4 or len(kp2) < 4:
        return None
    bf = cv2.BFMatcher(cv2.NORM_HAMMING)
    matches = bf.knnMatch(des1, des2, k=2)
    good = []
    for m_n in matches:
        if len(m_n) == 2:
            m, n = m_n
            if m.distance < 0.75 * n.distance:
                good.append(m)
    if len(good) < 4:
        return None
    # the piece was cut at source x=0 (rest position); the gap offset is
    # the target x of each match minus its source x
    offsets = []
    for m in good:
        src_x = int(kp1[m.queryIdx].pt[0])
        dst_x = int(kp2[m.trainIdx].pt[0])
        offsets.append(dst_x - src_x)
    offsets.sort()
    med = offsets[len(offsets) // 2]
    # sanity: within image bounds and not the rest position itself
    if 0 < med < bg_gray.shape[1] - 2:
        return int(med)
    return None


def gap_from_hough(background) -> Optional[int]:
    """Hough-line gap detection (hough_transform technique): the notch's
    left edge is a long vertical line in the middle band. Works when the
    notch outline is drawn but not filled dark."""
    cv2, np = _cv()
    bg = np.asarray(ensure_pil(background).convert("RGB"))
    gray = cv2.cvtColor(bg, cv2.COLOR_RGB2GRAY)
    h, w = gray.shape
    edges = cv2.Canny(gray, 50, 150)
    lines = cv2.HoughLinesP(edges, 1, np.pi / 180, threshold=40,
                            minLineLength=h // 3, maxLineGap=4)
    if lines is None:
        return None
    # vertical lines in the middle half, x > 15% of width
    best_x, best_len = None, 0
    for line in lines:
        x1, y1, x2, y2 = line[0]
        if abs(x1 - x2) <= 2:                     # vertical
            length = abs(y2 - y1)
            mid_band = h * 0.25 <= (y1 + y2) / 2 <= h * 0.75
            if mid_band and x1 > w * 0.15 and length > best_len:
                best_len, best_x = length, min(x1, x2)
    return int(best_x) if best_x is not None else None
