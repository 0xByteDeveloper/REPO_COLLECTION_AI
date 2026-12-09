"""Click captcha (点选) solver: click characters/icons in given order.

Pipeline distilled from MgArcher/Text_select_captcha (723 stars) and
81NewArk/AntiCAP:

  1. ddddocr detection model finds candidate targets -> boxes
  2. ddddocr OCR crops each box -> per-target character
  3. match the requested order ("请按顺序点击: 猫 树 花") to boxes
  4. if similarity model available, Siamese distance ranks icon matches
     (AntiCAP similarity.py: ImageNet-normalized Siamese-ResNet18, 105x105)

Returns click points (box centers) in the requested order.
"""
from __future__ import annotations

import re
from typing import Dict, List, Optional

from ..common.logging import get_logger
from ..common.types import CaptchaError

log = get_logger("click")


def parse_order(prompt: str) -> List[str]:
    """Extract the characters to click from the instruction text."""
    if not prompt:
        return []
    # take the part after a colon/： if present (the target list)
    tail = prompt
    for sep in (":", "："):
        if sep in prompt:
            tail = prompt.split(sep, 1)[1]
            break
    # split on separators and words, keep CJK chars and alnum tokens
    chars: List[str] = []
    for part in re.split(r"[\s、，,/]+", tail):
        if not part:
            continue
        cjk = [ch for ch in part if '\u4e00' <= ch <= '\u9fff']
        if cjk:                       # CJK run: each char is a target
            chars.extend(cjk)
        elif part.isalnum():          # ascii token: single target
            chars.append(part)
        else:
            chars.extend(ch for ch in part if ch.isalnum())
        if len(chars) >= 8:
            break
    return chars[:8]


def _center(box) -> Dict[str, int]:
    x1, y1, x2, y2 = box
    return {"x": (x1 + x2) // 2, "y": (y1 + y2) // 2}


def find_targets(image) -> List[Dict]:
    """Detect all clickable targets -> [{'box': [x1,y1,x2,y2], 'text': c}]."""
    from ..common.images import ensure_pil
    from . import ocr_engine

    pil = ensure_pil(image)
    boxes = ocr_engine.detect_objects(pil)
    if not boxes:
        raise CaptchaError("no targets detected (need ddddocr det model)")
    targets = []
    for box in boxes:
        x1, y1, x2, y2 = box
        crop = pil.crop((max(0, x1), max(0, y1),
                         min(pil.width, x2), min(pil.height, y2)))
        try:
            ch = ocr_engine.read_text(crop)
        except Exception:
            ch = ""
        targets.append({"box": [int(v) for v in box], "text": ch})
    return targets


def solve_click(image, prompt: str = "", order: Optional[List[str]] = None) -> List[Dict[str, int]]:
    """Return click points in the requested order.

    `order` wins over `prompt` parsing; if a char cannot be matched its
    best-fuzzy position is used so the answer stays complete.
    """
    targets = find_targets(image)
    want = list(order) if order else parse_order(prompt)
    if not want:
        # no order known: click everything left->right (space/无序点选)
        targets.sort(key=lambda t: t["box"][0])
        return [_center(t["box"]) for t in targets]

    from difflib import SequenceMatcher
    used = set()
    points = []
    for ch in want:
        best_i, best_s = None, -1.0
        for i, t in enumerate(targets):
            if i in used:
                continue
            s = SequenceMatcher(None, t["text"], ch).ratio()
            if s > best_s:
                best_s, best_i = s, i
        if best_i is not None:
            used.add(best_i)
            points.append(_center(targets[best_i]["box"]))
    if not points:  # nothing matched: fallback order
        targets.sort(key=lambda t: t["box"][0])
        points = [_center(t["box"]) for t in targets[:len(want)]]
    return points


# ===========================================================================
# v1.1 — icon matching via color histograms (color_histogram: 18 repos)
# ===========================================================================
def match_icons_by_histogram(target_img, candidates, top_k: int = 3):
    """Rank candidate crops against a reference icon by HSV histogram
    correlation (color_histogram technique). Works for icon-click
    captchas whose targets are distinct-colored emoji/shapes; cheaper and
    often more robust than OCR for non-text targets.

    target_img: PIL/numpy/bytes icon; candidates: list of (label, image)
    Returns: [(label, score), ...] sorted best-first.
    """
    try:
        import cv2
        import numpy as np
    except ImportError as exc:
        raise CaptchaError("opencv+numpy required") from exc
    from ..common.images import ensure_pil

    def _hsv_hist(image):
        arr = np.asarray(ensure_pil(image).convert("RGB"))
        hsv = cv2.cvtColor(arr, cv2.COLOR_RGB2HSV)
        # 3 separate 1-D histograms (H, S, V) summed — HISTCMP_CORREL is
        # degenerate on single-bin 2-D histograms (flat icons), while the
        # per-channel form still separates hues robustly
        hist = cv2.calcHist([hsv], [0], None, [16], [0, 180])
        for ch, bins, rng in ((1, 8, [0, 256]), (2, 8, [0, 256])):
            h = cv2.calcHist([hsv], [ch], None, [bins], rng)
            hist = np.vstack([hist, h])
        cv2.normalize(hist, hist)
        return hist

    t_hist = _hsv_hist(target_img)
    scored = []
    for label, cand in candidates:
        c_hist = _hsv_hist(cand)
        # intersection is well-defined even for single-bin histograms
        score = cv2.compareHist(t_hist, c_hist, cv2.HISTCMP_INTERSECT)
        scored.append((label, float(score)))
    scored.sort(key=lambda kv: -kv[1])
    return scored[:top_k]


def solve_icon_click(image, icons: dict, prompt_targets: list = None):
    """Icon-click captcha: find targets and match them to reference icons.

    `icons`: {name: reference_image} — e.g. the emoji sheet from the site.
    `prompt_targets`: ordered names to click; default: all, left-to-right.
    Returns click points in click order.
    """
    targets = find_targets(image)
    # build (center, crop) candidates
    cands = []
    pil = ensure_pil(image)
    for t in targets:
        x1, y1, x2, y2 = t["box"]
        crop = pil.crop((x1, y1, x2, y2))
        cands.append((_center(t["box"]), crop))
    # match each candidate to the closest reference icon
    labeled = []
    for name, ref in icons.items():
        pool = [(None, crop) for _, crop in cands]
        best = match_icons_by_histogram(ref, pool, top_k=1)
        labeled.append((name, best[0][1] if best else -1.0))
    labeled.sort(key=lambda kv: -kv[1])
    order = prompt_targets or [n for n, _ in labeled]
    points = []
    used = set()
    for want in order:
        # find the best unused candidate for this icon
        pool = [(i, crop) for i, (_, crop) in enumerate(cands) if i not in used]
        if not pool:
            break
        best = match_icons_by_histogram(icons.get(want, cands[0][1]),
                                        [(i, c) for i, (_, c) in pool], top_k=1)
        if best:
            idx = best[0][0] if isinstance(best[0][0], int) else pool[0][0]
            used.add(idx)
            points.append(cands[idx][0])
    return points
