"""The Gauntlet — THANOS_FIX's unified solve() entrypoint.

One call, any captcha: detect the family, route to the right local
solver, fall back to the stealth browser, then to commercial APIs.
Priority order mirrors what actually works across the corpus:

    local CV/ML (free, instant)
      -> stealth browser (free, seconds)
         -> provider API (paid, universal)
"""
from __future__ import annotations

import asyncio
import time
from typing import Any, Dict, Optional

from ..common.logging import get_logger
from ..common.types import (CaptchaKind, DetectResult, Solution, SolveResult,
                            CaptchaError)
from ..detect import detect
from . import slider as slider_mod
from . import rotation as rotation_mod
from . import click as click_mod
from . import audio as audio_mod
from . import pow_solver
from .ocr_engine import read_text, read_math

log = get_logger("gauntlet")


class ThanosFix:
    """Facade every consumer (CLI / server / lib) talks to."""

    def __init__(self, providers: Optional[Dict[str, str]] = None,
                 headless: bool = True, proxy: Optional[str] = None):
        """providers: {'2captcha': 'KEY', 'yescaptcha': 'KEY', ...}"""
        self.providers_cfg = providers or {}
        self.headless = headless
        self.proxy = proxy
        self._providers = {}

    # ------------------------------------------------------------------
    def solve_image(self, image, kind: Optional[CaptchaKind] = None,
                    prompt: str = "", order=None) -> SolveResult:
        """Solve an image-based challenge (text/math/slider/rotate/click).

        For sliders pass a (background, piece) tuple as `image`, or a lone
        background to use piece-less gradient detection.
        """
        t0 = time.time()
        is_pair = isinstance(image, (tuple, list)) and len(image) == 2
        if kind is not None:
            det = DetectResult(kind=kind, confidence=1.0)
        elif is_pair:
            # a (background, piece) pair is by construction a slider
            det = DetectResult(kind=CaptchaKind.SLIDER, confidence=1.0)
        else:
            det = detect(image=image)
        k = det.kind
        try:
            if k == CaptchaKind.MATH:
                ans = read_math(image[0] if is_pair else image)
                if ans is None:
                    raise CaptchaError("could not parse math expression")
                return SolveResult(ok=True, kind=k, elapsed_s=time.time() - t0,
                                   solver="ocr+math",
                                   solution=Solution(text=ans))
            if k == CaptchaKind.SLIDER:
                if is_pair:
                    dist, conf = slider_mod.slide_match(image[0], image[1])
                else:
                    dist = slider_mod.gap_from_gradient(image)
                    conf = 0.5
                return SolveResult(ok=True, kind=k, elapsed_s=time.time() - t0,
                                   solver="cv-template",
                                   solution=Solution(distance=dist),
                                   meta={"confidence": conf})
            if k == CaptchaKind.ROTATE:
                ang, score = rotation_mod.solve(image[0] if is_pair else image)
                return SolveResult(ok=True, kind=k, elapsed_s=time.time() - t0,
                                   solver="cv-rotate",
                                   solution=Solution(angle=ang),
                                   meta={"score": score})
            if k == CaptchaKind.CLICK:
                pts = click_mod.solve_click(image[0] if is_pair else image,
                                            prompt=prompt, order=order)
                return SolveResult(ok=True, kind=k, elapsed_s=time.time() - t0,
                                   solver="det+ocr+match",
                                   solution=Solution(points=pts))
            # default: plain text OCR
            text = read_text(image[0] if is_pair else image)
            return SolveResult(ok=True, kind=CaptchaKind.TEXT,
                               elapsed_s=time.time() - t0, solver="ddddocr",
                               solution=Solution(text=text))
        except CaptchaError as exc:
            # last resort: provider image OCR
            r = self._provider_image_text(image[0] if is_pair else image)
            if r:
                return r
            return SolveResult.failure(str(exc), kind=k, solver="gauntlet")

    # ------------------------------------------------------------------
    def solve_pow(self, challenge: dict) -> SolveResult:
        """AWS WAF / ALTCHA / generic hashcash challenges."""
        t0 = time.time()
        try:
            if "challenge" in challenge and "salt" in challenge:  # altcha
                ans = pow_solver.solve_altcha_challenge(challenge["challenge"]
                                                        if isinstance(challenge["challenge"], str)
                                                        else challenge["challenge"])
                return SolveResult(ok=True, kind=CaptchaKind.ALTCHA,
                                   elapsed_s=time.time() - t0, solver="hashcash",
                                   solution=Solution(nonce=str(ans.get("number")),
                                                     extra=ans))
            ans = pow_solver.solve_aws_waf(challenge)
            return SolveResult(ok=True, kind=CaptchaKind.AWS_WAF,
                               elapsed_s=time.time() - t0, solver="sha256/scrypt-pow",
                               solution=Solution(extra=ans))
        except CaptchaError as exc:
            return SolveResult.failure(str(exc), kind=CaptchaKind.PROOF_OF_WORK,
                                       solver="pow")

    # ------------------------------------------------------------------
    def solve_audio(self, audio_bytes: bytes) -> SolveResult:
        t0 = time.time()
        try:
            digits = audio_mod.transcribe(audio_bytes)
            return SolveResult(ok=True, kind=CaptchaKind.RECAPTCHA_AUDIO,
                               elapsed_s=time.time() - t0, solver="stt",
                               solution=Solution(text=digits))
        except CaptchaError as exc:
            return SolveResult.failure(str(exc), kind=CaptchaKind.RECAPTCHA_AUDIO,
                                       solver="stt")

    # ------------------------------------------------------------------
    def solve_widget(self, kind: CaptchaKind, sitekey: str, url: str,
                     use_browser: bool = True) -> SolveResult:
        """Widget captchas (turnstile/recaptcha/hcaptcha/funcaptcha)."""
        t0 = time.time()
        # 1) local stealth browser (turnstile works great via wrapper page)
        if use_browser and kind == CaptchaKind.TURNSTILE:
            try:
                token = asyncio.get_event_loop().run_until_complete(
                    self._solve_turnstile_browser(sitekey, url))
                return SolveResult(ok=True, kind=kind,
                                   elapsed_s=time.time() - t0,
                                   solver="stealth-browser",
                                   solution=Solution(token=token))
            except Exception as exc:
                log.warning("browser turnstile failed: %s", exc)
        # 2) provider fallback
        task = self._widget_task(kind, sitekey, url)
        for pname, pkey in self.providers_cfg.items():
            try:
                from .providers.services import get_provider, _POLL_INTERVAL  # noqa
                p = get_provider(pname, pkey)
                token = p.solve(task)
                return SolveResult(ok=True, kind=kind,
                                   elapsed_s=time.time() - t0,
                                   solver=f"provider:{pname}",
                                   solution=Solution(token=token))
            except Exception as exc:
                log.warning("provider %s failed: %s", pname, exc)
        return SolveResult.failure(
            "no local widget solver and no provider succeeded", kind=kind,
            solver="gauntlet")

    # ------------------------------------------------------------------
    def _solve_turnstile_browser(self, sitekey: str, url: str) -> str:
        from ..browser.stealth import StealthBrowser, TurnstileWidgetSolver

        async def _run():
            async with StealthBrowser(headless=self.headless,
                                      proxy=self.proxy) as b:
                solver = TurnstileWidgetSolver(b)
                return await solver.solve(sitekey, url)

        return asyncio.run(_run())

    def _widget_task(self, kind: CaptchaKind, sitekey: str, url: str) -> dict:
        from .providers import services as S
        if kind == CaptchaKind.RECAPTCHA_V2:
            return S.task_recaptcha_v2(sitekey, url)
        if kind == CaptchaKind.INVISIBLE:
            return S.task_recaptcha_v3(sitekey, url)
        if kind == CaptchaKind.HCAPTCHA:
            return S.task_hcaptcha(sitekey, url)
        if kind == CaptchaKind.TURNSTILE:
            return S.task_turnstile(sitekey, url)
        if kind == CaptchaKind.FUNCAPTCHA:
            return S.task_funcaptcha(sitekey, url)
        raise CaptchaError(f"no widget task for {kind}")

    def _provider_image_text(self, image) -> Optional[SolveResult]:
        if not self.providers_cfg:
            return None
        import base64, io
        from ..common.images import ensure_pil
        pil = ensure_pil(image)
        buf = io.BytesIO()
        pil.save(buf, format="PNG")
        body = base64.b64encode(buf.getvalue()).decode()
        from .providers.services import get_provider, task_image_text
        for pname, pkey in self.providers_cfg.items():
            try:
                p = get_provider(pname, pkey)
                text = p.solve(task_image_text(body))
                return SolveResult(ok=True, kind=CaptchaKind.TEXT,
                                   solver=f"provider:{pname}",
                                   solution=Solution(text=text))
            except Exception as exc:
                log.warning("provider %s image OCR failed: %s", pname, exc)
        return None


# module-level singleton for the simple API
_default = None


def get_default() -> ThanosFix:
    global _default
    if _default is None:
        _default = ThanosFix()
    return _default


def solve(image=None, kind: Optional[CaptchaKind] = None,
          prompt: str = "", audio: Optional[bytes] = None,
          challenge: Optional[dict] = None,
          sitekey: str = "", url: str = "",
          providers: Optional[Dict[str, str]] = None) -> SolveResult:
    """One-liner API: thanos_fix.solve(...)."""
    engine = ThanosFix(providers=providers) if providers else get_default()
    if audio is not None:
        return engine.solve_audio(audio)
    if challenge is not None:
        return engine.solve_pow(challenge)
    if sitekey and url:
        k = kind or CaptchaKind.TURNSTILE
        return engine.solve_widget(k, sitekey, url)
    return engine.solve_image(image, kind=kind, prompt=prompt)
