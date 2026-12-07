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
