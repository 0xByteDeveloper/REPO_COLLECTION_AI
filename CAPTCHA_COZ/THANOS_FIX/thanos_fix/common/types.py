"""Core types shared across THANOS_FIX."""
from __future__ import annotations

import enum
import time
from dataclasses import dataclass, field
from typing import Any, Dict, List, Optional


class CaptchaKind(str, enum.Enum):
    """Every captcha family found across the 1M-repo corpus."""

    TEXT = "text"                 # character captcha (OCR)
    MATH = "math"                 # arithmetic expression captcha
    SLIDER = "slider"             # jigsaw / slide-to-fit
    ROTATE = "rotate"             # rotate-the-image-to-upright
    CLICK = "click"               # click characters/icons in order (点选)
    INVISIBLE = "invisible"       # recaptcha v2-invisible / v3 score
    RECAPTCHA_V2 = "recaptcha_v2"
    RECAPTCHA_AUDIO = "recaptcha_audio"
    HCAPTCHA = "hcaptcha"
    TURNSTILE = "turnstile"       # Cloudflare managed/invisible challenge
    GEETEST = "geetest"           # slide / icon / space families
    FUNCAPTCHA = "funcaptcha"     # Arkose Labs
    DATADOME = "datadome"
    AWS_WAF = "aws_waf"           # challenge js + PoW
    PERIMETERX = "perimeterx"     # HUMAN Security
    KASADA = "kasada"             # x-kpsdk headers
    INCAPSULA = "incapsula"       # Imperva reese84 / __utmvc
    PROOF_OF_WORK = "pow"         # generic PoW challenge
    ALTCHA = "altcha"             # hashcash-style proof
    UNKNOWN = "unknown"


@dataclass
class DetectResult:
    """Outcome of detection: what the challenge is and where it lives."""
    kind: CaptchaKind
    confidence: float = 0.0
    evidence: Dict[str, Any] = field(default_factory=dict)
    source: str = "image"         # image | html | headers | response | browser
    raw: Any = None

    def __bool__(self) -> bool:   # truthy when we actually detected something
        return self.kind is not CaptchaKind.UNKNOWN and self.confidence > 0


@dataclass
class Solution:
    """The actual answer payload for a challenge."""
    text: Optional[str] = None            # OCR / math / audio answer
    token: Optional[str] = None           # cf-turnstile-response, g-recaptcha-response...
    distance: Optional[int] = None        # slider gap offset in px
    angle: Optional[float] = None         # rotation degrees
    points: Optional[List[Dict[str, int]]] = None  # click coordinates [{x, y}, ...]
    headers: Optional[Dict[str, str]] = None       # synthesized headers (kasada etc.)
    cookies: Optional[Dict[str, str]] = None
    nonce: Optional[str] = None           # PoW nonce
    extra: Dict[str, Any] = field(default_factory=dict)


@dataclass
class SolveResult:
    """Full result envelope: status, solution, timing, provenance."""
    ok: bool
    kind: CaptchaKind = CaptchaKind.UNKNOWN
    solution: Solution = field(default_factory=Solution)
    error: Optional[str] = None
    elapsed_s: float = 0.0
    solver: str = "unknown"
    attempts: int = 1
    meta: Dict[str, Any] = field(default_factory=dict)

    @staticmethod
    def failure(error: str, kind: CaptchaKind = CaptchaKind.UNKNOWN,
                solver: str = "unknown") -> "SolveResult":
        return SolveResult(ok=False, kind=kind, error=error, solver=solver)


class CaptchaError(Exception):
    """Base error for the framework."""


class DetectionError(CaptchaError):
    pass


class SolveError(CaptchaError):
    pass


class TransportError(CaptchaError):
    pass
