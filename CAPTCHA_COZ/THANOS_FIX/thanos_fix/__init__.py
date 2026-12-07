"""THANOS_FIX — universal CAPTCHA detection & solving framework.

Born from the analysis of 1,008,272 GitHub repositories (CAPTCHA_COZ corpus).
Python 3.9+, zero hard dependencies for the CV core (numpy/Pillow/OpenCV
optional but auto-used). Architecture:

    detect/     — identify which captcha family a page/image/byte-blob is
    solve/      — per-family solvers (text OCR, slider, rotation, math,
                  click, audio, PoW, API fallback)
    browser/    — stealth browser automation (Playwright w/ anti-detection)
    transport/  — browserless HTTP solving (impersonation, TLS/JA3 hints)
    providers/  — commercial API adapters (2captcha, anticaptcha, ...)
    server/     — FastAPI HTTP microservice
"""

__version__ = "1.0.0"
__codename__ = "THANOS GAUNTLET"
__corpus__ = "1,008,272 repos analyzed (CAPTCHA_COZ census)"

from .common.types import CaptchaKind, DetectResult, SolveResult, Solution
from .common.logging import get_logger
from .solve import solve  # the one-liner API

__all__ = [
    "CaptchaKind", "DetectResult", "SolveResult", "Solution",
    "get_logger", "solve", "__version__", "__corpus__",
]
