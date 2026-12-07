"""Rotation captcha solver.

Two strategies, both seen in the corpus:

1. lumina37/rotate-captcha-crack — RotNet: ResNet50 backbone with a
   classification-over-angles head (bins of 180/360 degrees). When torch
   is available and the user supplies weights, we use it.

2. Pure-CV fallback (ycq0125/rotate_captcha & chencchen/RotateCaptchaBreak
   style): brute-force rotate by small steps and pick the angle maximizing
   a symmetry/straightness score computed from Sobel gradients — upright
   images have strong horizontal structure at the top/bottom edges.
"""
from __future__ import annotations

import math
from typing import Optional, Tuple

from ..common.logging import get_logger
from ..common.types import CaptchaError

log = get_logger("rotate")


def _cv():
    try:
        import cv2  # type: ignore
        import numpy as np
        return cv2, np
    except ImportError as exc:
        raise CaptchaError("opencv-python + numpy required for rotation solving") from exc


def rotate_image(image, angle: float):
    """Rotate an image around its center, keeping the canvas size."""
    from ..common.images import ensure_pil
    pil = ensure_pil(image).convert("RGBA")
    return pil.rotate(angle, resample=3, expand=False)  # 3 = bicubic


def _upright_score(gray) -> float:
    """How 'upright' an image looks. Combines two cues:

    1. brightness asymmetry — photos have bright sky up / dark ground
       down; this resolves the 180-degree ambiguity of texture cues.
    2. horizontal-structure energy — upright scenes have strong
       horizontal bands (horizon), measurable as FFT energy of the
       row-mean profile.
    """
    cv2, np = _cv()
    h, w = gray.shape[:2]
    band = h // 3
    top = float(gray[:band].mean())
    bottom = float(gray[h - band:].mean())
    bright_asym = (top - bottom) / 255.0

    profile = gray.mean(axis=1)
    profile = profile - profile.mean()
    spec = np.abs(np.fft.rfft(profile))
    stripe = float((spec ** 2).sum()) / (h * h * 255.0)

    return bright_asym + 2.0 * min(stripe, 1.0)


def solve_cv(image, step: float = 2.0, max_angle: float = 360.0) -> Tuple[float, float]:
    """Brute-force CV rotation search. Returns (fix_angle, score).

    `fix_angle` is the angle to rotate the image BY to make it upright
    (feed it to the rotate-slider). Accurate on photo-like captchas with
    a clear up direction; use RotNet weights for arbitrary images.
    """
    cv2, np = _cv()
    from ..common.images import ensure_pil
    pil = ensure_pil(image).convert("RGB")
    arr = np.asarray(pil)
    gray = cv2.cvtColor(arr, cv2.COLOR_RGB2GRAY)

    # circular mask: ignore corners (rotation artifacts)
    h, w = gray.shape
    mask = np.zeros((h, w), np.uint8)
    cv2.circle(mask, (w // 2, h // 2), min(h, w) // 2 - 2, 1, -1)

    best = (0.0, -1e18)
    n_steps = int(max_angle // step)
    for i in range(n_steps):
        ang = i * step
        m = cv2.getRotationMatrix2D((w / 2, h / 2), ang, 1.0)
        rotated = cv2.warpAffine(gray, m, (w, h), flags=cv2.INTER_LINEAR,
                                 borderMode=cv2.BORDER_REPLICATE)
        score = _upright_score(rotated * mask)
        if score > best[1]:
            best = (ang, score)
    return best[0], best[1]


class RotNetWrapper:
    """Optional torch RotNet head (lumina37/rotate-captcha-crack weights)."""

    def __init__(self, weights_path: str, bins: int = 180):
        try:
            import torch  # type: ignore
            import torch.nn as nn  # type: ignore
        except ImportError as exc:
            raise CaptchaError("torch required for RotNet: pip install torch") from exc
        self.torch = torch
        self.bins = bins
        self.model = self._build(nn)
        state = torch.load(weights_path, map_location="cpu")
        if isinstance(state, dict) and "state_dict" in state:
            state = state["state_dict"]
        self.model.load_state_dict({k.replace("module.", ""): v
                                    for k, v in state.items()})
        self.model.eval()

    def _build(self, nn):
        import torchvision.models as models  # type: ignore

        class RotNet(nn.Module):
            def __init__(inner, n_cls):
                super().__init__()
                try:
                    inner.backbone = models.resnet50(weights=None)
                except TypeError:
                    inner.backbone = models.resnet50(pretrained=False)
                inner.backbone.fc = nn.Linear(2048, n_cls)

            def forward(inner, x):
                return inner.backbone(x)

        return RotNet(self.bins)

    def predict(self, image) -> float:
        import numpy as np
        from ..common.images import ensure_pil
        cv2, np_ = _cv()
        pil = ensure_pil(image).convert("RGB").resize((224, 224))
        arr = np.asarray(pil).astype(np.float32) / 255.0
        mean = np.array([0.485, 0.456, 0.406]); std = np.array([0.229, 0.224, 0.225])
        arr = (arr - mean) / std
        t = self.torch.from_numpy(arr.transpose(2, 0, 1)).unsqueeze(0)
        with self.torch.no_grad():
            logits = self.model(t)
            # circular-smoothed argmax (rotr technique)
            probs = self.torch.softmax(logits, dim=1)[0]
            k = 2
            smooth = self.torch.nn.functional.avg_pool1d(
                probs.unsqueeze(0).unsqueeze(0), kernel_size=2 * k + 1,
                stride=1, padding=k, count_include_pad=False)[0, 0]
            idx = int(self.torch.argmax(smooth))
        return (idx / self.bins) * 360.0


def solve(image, weights_path: Optional[str] = None) -> Tuple[float, float]:
    """Best-effort rotation solve: RotNet if weights given, else CV."""
    if weights_path:
        net = RotNetWrapper(weights_path)
        return net.predict(image), 1.0
    return solve_cv(image)
