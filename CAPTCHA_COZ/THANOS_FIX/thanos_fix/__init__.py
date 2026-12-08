"""THANOS_FIX — universal CAPTCHA detection & solving framework.
GOD MOD SSS TIER.

Born from the analysis of 1,008,272 GitHub repositories (CAPTCHA_COZ corpus)
with a continuous deep sweep (top-100K priority pass): every repo tarball streamed line-by-line, all
signals distilled into a live knowledge base (kb/) that feeds the detector.
Python 3.9+, zero hard dependencies for the CV core (numpy/Pillow/OpenCV
optional but auto-used). Architecture:

    detect/     — identify which captcha family a page/image/byte-blob is
    solve/      — per-family solvers (text OCR, slider, rotation, math,
                  click, audio, PoW, API fallback)
    browser/    — stealth browser automation (Playwright w/ anti-detection)
    transport/  — browserless HTTP solving (impersonation, TLS/JA3 hints)
    providers/  — commercial API adapters (2captcha, anticaptcha, ...)
    kb/         — GOD MOD knowledge base distilled from the live 1M sweep
    server/     — FastAPI HTTP microservice
"""

__version__ = "2.1.0"
__codename__ = "GOD MOD SSS TIER"
__corpus__ = "1,008,272 repos — continuous deep sweep, live KB"

from .common.types import CaptchaKind, DetectResult, SolveResult, Solution
from .common.logging import get_logger
from .solve import solve  # the one-liner API
from . import kb  # GOD MOD knowledge base

__all__ = [
    "CaptchaKind", "DetectResult", "SolveResult", "Solution",
    "get_logger", "solve", "kb", "__version__", "__corpus__",
]
