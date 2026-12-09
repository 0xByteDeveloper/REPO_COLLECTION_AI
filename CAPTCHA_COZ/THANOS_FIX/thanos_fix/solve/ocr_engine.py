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


# ===========================================================================
# v1.1 — custom model hooks (char_embedding: 355 repos, crnn_ctc: 17,
# lstm_rnn: 19 — the captcha_trainer / cnocr lineage)
# ===========================================================================
class CustomOnnxOcr:
    """Run a user-supplied ONNX OCR model (captcha_trainer export format).

    captcha_trainer projects export with input [1,3,64,-1] (or fixed
    width) and output [T, 1, C] logits over a charset stored in the
    model metadata. This wrapper does CTC greedy decoding without torch.
    """

    def __init__(self, model_path: str, charset: str = None,
                 img_h: int = 64, img_w: int = -1):
        import onnxruntime as ort
        self.sess = ort.InferenceSession(model_path,
                                         providers=["CPUExecutionProvider"])
        self.img_h = img_h
        self.img_w = img_w
        if charset is None:
            meta = self.sess.get_modelmeta().custom_metadata_map
            charset = meta.get("charset", "")
        self.charset = charset

    def _ctc_greedy(self, logits) -> str:
        import numpy as np
        # logits: [T, 1, C] or [T, C]
        if logits.ndim == 3:
            logits = logits[:, 0, :]
        best = logits.argmax(axis=1)
        # collapse repeats then drop blanks (blank == 0 in trainer exports)
        out = []
        prev = -1
        for idx in best:
            if idx != prev and idx != 0:
                if idx < len(self.charset):
                    out.append(self.charset[idx])
            prev = idx
        return "".join(out)

    def read(self, image) -> str:
        import numpy as np
        from ..common.images import ensure_pil
        pil = ensure_pil(image).convert("RGB")
        w = self.img_w if self.img_w > 0 else max(64, pil.width * self.img_h // pil.height)
        pil = pil.resize((w, self.img_h))
        arr = np.asarray(pil).astype(np.float32) / 255.0
        # captcha_trainer uses [0,1] range, RGB order
        tensor = arr.transpose(2, 0, 1)[None]
        out = self.sess.run(None, {self.sess.get_inputs()[0].name: tensor})[0]
        return self._ctc_greedy(out)


def read_text_with_charset(image, charset: str, model_path: str,
                           img_h: int = 64) -> str:
    """One-shot: OCR with a custom charset model (Chinese sites often ship
    their own charset with 3-6k hanzi)."""
    engine = CustomOnnxOcr(model_path, charset, img_h=img_h)
    return engine.read(image)
