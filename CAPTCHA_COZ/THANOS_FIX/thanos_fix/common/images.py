"""Image decoding / preprocessing utilities.

Consolidates the preprocessing tricks seen across the corpus:
ddddocr (alpha-crop of slider pieces), AntiCAP (base64 -> cv2),
amazoncaptcha (white-cut + letter boxes), SliderCaptchaOcr
(alpha fringe trimming). All functions accept bytes / path /
PIL.Image and return PIL.Image or numpy arrays.
"""
from __future__ import annotations

import base64
import io
import os
from typing import Optional, Tuple

from ..common.types import CaptchaError

try:
    import numpy as np
except ImportError:  # pragma: no cover
    np = None

try:
    from PIL import Image
except ImportError:  # pragma: no cover
    Image = None


def ensure_pil(image, name: str = "image") -> "Image.Image":
    """Accept bytes | base64 str | path | PIL.Image -> PIL.Image."""
    if Image is None:
        raise CaptchaError("Pillow is required: pip install pillow")
    if isinstance(image, Image.Image):
        return image
    if isinstance(image, (bytes, bytearray)):
        return Image.open(io.BytesIO(bytes(image))).convert("RGBA")
    if isinstance(image, str):
        s = image.strip()
        if os.path.exists(s):
            return Image.open(s).convert("RGBA")
        # assume base64 (strip data URL prefix)
        if "," in s and s[:64].startswith("data:"):
            s = s.split(",", 1)[1]
        try:
            raw = base64.b64decode(s, validate=False)
            return Image.open(io.BytesIO(raw)).convert("RGBA")
        except Exception as exc:
            raise CaptchaError(f"cannot decode {name}: {exc}") from exc
    raise CaptchaError(f"unsupported {name} type: {type(image)!r}")


def to_numpy(image) -> "np.ndarray":
    """PIL-anything -> HxWx3 uint8 RGB numpy array (requires numpy+PIL)."""
    if np is None:
        raise CaptchaError("numpy is required")
    pil = ensure_pil(image)
    return np.asarray(pil.convert("RGB"))


def alpha_bbox(image) -> Optional[Tuple[int, int, int, int]]:
    """Bounding box of non-transparent content via the alpha channel.

    Used by slider solvers whose puzzle piece ships with transparent
    margins (ddddocr / AntiCAP technique).
    """
    pil = ensure_pil(image)
    if pil.mode != "RGBA":
        return None
    alpha = pil.getchannel("A")
    bbox = alpha.getbbox()  # (left, upper, right, lower)
    if not bbox:
        return None
    return bbox


def crop_alpha(image):
    """Crop to the alpha bbox (returns a copy)."""
    pil = ensure_pil(image)
    bbox = alpha_bbox(pil)
    return pil.crop(bbox) if bbox else pil.copy()


def cut_white(image, threshold: int = 245):
    """Trim pure-white margins (amazoncaptcha technique)."""
    pil = ensure_pil(image).convert("L")
    w, h = pil.size
    px = pil.load()
    left = right = top = bottom = None
    for y in range(h):
        if any(px[x, y] < threshold for x in range(w)):
            bottom = y + 1
            if top is None:
                top = y
    for x in range(w):
        if any(px[x, y] < threshold for y in range(h)):
            right = x + 1
            if left is None:
                left = x
    if None in (left, top, right, bottom):
        return pil.convert("RGBA")
    return pil.crop((left, top, right, bottom)).convert("RGBA")


def scale_to_height(image, target_h: int):
    """Resize keeping aspect ratio so that height == target_h."""
    pil = ensure_pil(image)
    w, h = pil.size
    if h == target_h:
        return pil
    target_w = max(1, round(w * target_h / h))
    return pil.resize((target_w, target_h))
