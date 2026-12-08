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
    # --- v2.1 deep-pass families (harvested from top-100K sweep) ---------
    ARKOSE = "arkose"              # alias of funcaptcha (marker family name)
    AWSWAF = "awswaf"              # alias of aws_waf (marker family name)
    SLIDER_CAPTCHA = "slider_captcha"
    CLICK_CAPTCHA = "click_captcha"
    ROTATE_CAPTCHA = "rotate_captcha"
    AUDIO_CAPTCHA = "audio_captcha"
    MATH_CAPTCHA = "math_captcha"
    CHINESE_OCR = "chinese_ocr"
    RECAPTCHA = "recaptcha"
    RECAPTCHA_V3 = "recaptcha_v3"
    MTCAPTCHA = "mtcaptcha"
    FRIENDLY_CAPTCHA = "friendly_captcha"
    KEYCAPTCHA = "keycaptcha"
    IMPERVA = "imperva"
    AKAMAI_BMP = "akamai_bmp"
    SHAPE_SECURITY = "shape_security"
    YUNDUN = "yundun"
    YIDUN = "yidun"
    VAPTCHA = "vaptcha"
    DINGXIANG = "dingxiang"
    TONGDUN = "tongdun"
    GEETEST_V4 = "geetest_v4"
    CLOUDFLARE_TURNSTILE = "cloudflare_turnstile"
    CLOUDFLARE_CHALLENGE = "cloudflare_challenge"
    SVG_CAPTCHA = "svg_captcha"
    GIF_CAPTCHA = "gif_captcha"
    CANVAS_CAPTCHA = "canvas_captcha"
    CAPTCHA_GENERATOR = "captcha_generator"
    RAPIDOCR = "rapidocr"
    TR_OCR = "tr_ocr"
    DDDDOCR = "ddddocr"
    CAPTCHA_TRAINER = "captcha_trainer"
    CNOCR = "cnocr"
    MUGGLE_OCR = "muggle_ocr"
    # --- mined func-name classes (Vn+1) ----------------------------------
    SOLVER_CLASS = "mined_solver_class"
    CAPTCHA_SERVICE = "mined_captcha_service"
    CHALLENGE_FLOW = "mined_challenge_flow"
    CRYPTO_HELPERS = "mined_crypto_helpers"
    TRACKER_BIOMETRICS = "mined_tracker_biometrics"
    SOLVER_STATE = "mined_solver_state"
    FINGERPRINT_CLASS = "mined_fingerprint_class"
    PREDICTOR_CLASS = "mined_predictor_class"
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
