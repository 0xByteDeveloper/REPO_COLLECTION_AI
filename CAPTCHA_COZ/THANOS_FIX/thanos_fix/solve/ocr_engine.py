"""OCR engine manager: ddddocr first, pytesseract second, CV third.

ddddocr (sml2h3/ddddocr, 15k stars, the most-depended captcha OCR in the
corpus) ships two ONNX models: common.onnx (character OCR) and
common_det.onnx (object detection for click captchas). We wrap both and
fall back to tesseract when the package is unavailable.
"""
from __future__ import annotations

import threading
from typing import List, Optional

from ..common.logging import get_logger
from ..common.types import CaptchaError

log = get_logger("ocr")
_lock = threading.Lock()

_DDDD = None       # DdddOcr(ocr=True)
_DDDD_DET = None   # DdddOcr(det=True)
_loaded = False


def _load():
    global _DDDD, _DDDD_DET, _loaded
    if _loaded:
        return
    _loaded = True
    try:
        import ddddocr  # type: ignore
        _DDDD = ddddocr.DdddOcr(show_ad=False)
        try:
            _DDDD_DET = ddddocr.DdddOcr(det=True, show_ad=False)
        except Exception as exc:  # det model optional
            log.debug("ddddocr det model unavailable: %s", exc)
        log.info("ddddocr engine ready (ocr=%s, det=%s)",
                 _DDDD is not None, _DDDD_DET is not None)
    except Exception as exc:
        log.warning("ddddocr not available (%s); will use tesseract/CV", exc)


def available() -> bool:
    _load()
    return _DDDD is not None


def _bytes(image) -> bytes:
    import io
    from ..common.images import ensure_pil
    pil = ensure_pil(image).convert("RGB")
    buf = io.BytesIO()
    pil.save(buf, format="PNG")
    return buf.getvalue()


def read_text(image, allow_pickle_fallback: bool = True) -> str:
    """OCR a character captcha -> text."""
    _load()
    data = _bytes(image)
    if _DDDD is not None:
        with _lock:  # ddddocr sessions are not thread-safe
            return (_DDDD.classification(data) or "").strip()
    # fallback: pytesseract
    try:
        import pytesseract  # type: ignore
        from ..common.images import ensure_pil
        pil = ensure_pil(image)
        cfg = "--psm 7 -c tessedit_char_whitelist=0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
        return (pytesseract.image_to_string(pil, config=cfg) or "").strip()
    except Exception as exc:
        raise CaptchaError(f"no OCR backend available: {exc}") from exc


def read_math(image) -> Optional[str]:
    """Read an arithmetic captcha and EVALUATE it -> result as str.

    Expression forms across the corpus: "3+5=", "12-4=?", "6x8=",
    "2*3+1=?", sometimes with Chinese operators （加减乘除）.
    """
    import re
    raw = read_text(image)
    raw = raw.replace("×", "*").replace("x", "*").replace("X", "*") \
             .replace("÷", "/").replace("？", "?").replace("=", "").replace("=?", "")
    # Chinese math glyphs seen in CN corpus
    for cn, asc in (("加", "+"), ("减", "-"), ("乘", "*"), ("除", "/")):
        raw = raw.replace(cn, asc)
    m = re.search(r"(\d+(?:\.\d+)?)\s*([+\-*/])\s*(\d+(?:\.\d+)?)", raw)
    if not m:
        return None
    a, op, b = float(m.group(1)), m.group(2), float(m.group(3))
    try:
        if op == "+":
            v = a + b
        elif op == "-":
            v = a - b
        elif op == "*":
            v = a * b
        else:
            v = a / b if b else None
    except ZeroDivisionError:
        return None
    if v is None:
        return None
    return str(int(v)) if float(v).is_integer() else f"{v:g}"


def detect_objects(image) -> List[List[int]]:
    """Object detection (click-captcha targets) -> [[x1,y1,x2,y2], ...]."""
    _load()
    if _DDDD_DET is None:
        raise CaptchaError("ddddocr detection model unavailable")
    data = _bytes(image)
    with _lock:
        return _DDDD_DET.detection(data) or []
