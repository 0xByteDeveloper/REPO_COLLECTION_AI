"""Stealth browser layer — Playwright with anti-detection hardening.

Techniques aggregated from the corpus champions:
  * patchright (Theyka/Turnstile-Solver, 993★): patched Playwright that
    removes the classic automation leaks (cdc_, navigator.webdriver,
    runtime.enable fingerprint) — used when installed.
  * camoufox (Theyka + grok-register-panel, 950★): anti-fingerprint
    Firefox build with per-session fingerprint injection.
  * route-fulfill wrapper page (Theyka HTML_TEMPLATE trick): load the
    real widget inside a locally-served page so the token can be
    harvested and reused elsewhere.
  * evasion JS (puppeteer-extra-stealth / puppeteer-real-browser):
    WebGL vendor masking, chrome.runtime stub, permissions, plugins.
"""
from __future__ import annotations

import asyncio
import random
from typing import Any, Dict, Optional

from ..common.logging import get_logger
from ..common.types import CaptchaError

log = get_logger("browser")

# --- real-world UA pool (rotated per session) --------------------------
USER_AGENTS = [
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
    "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36",
    "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:132.0) Gecko/20100101 Firefox/132.0",
    "Mozilla/5.0 (Macintosh; Intel Mac OS X 10.15; rv:131.0) Gecko/20100101 Firefox/131.0",
]

EVASION_JS = """
// navigator.webdriver off
Object.defineProperty(navigator, 'webdriver', {get: () => undefined});
// chrome.runtime stub (headless giveaway)
window.chrome = window.chrome || {runtime: {}, loadTimes: () => {}, csi: () => {}};
// permissions query normalization
const origQuery = window.navigator.permissions && window.navigator.permissions.query;
if (origQuery) {
  window.navigator.permissions.query = (p) =>
    p && p.name === 'notifications'
      ? Promise.resolve({state: Notification.permission})
      : origQuery(p);
}
// plugins length (headless has 0/1)
Object.defineProperty(navigator, 'plugins', {
  get: () => [1, 2, 3, 4, 5].map((i) => ({name: 'plugin' + i, filename: 'p' + i + '.so'}))
});
// languages
Object.defineProperty(navigator, 'languages', {get: () => ['en-US', 'en']});
// WebGL vendor masking (real card, not SwiftShader)
const getParam = WebGLRenderingContext.prototype.getParameter;
WebGLRenderingContext.prototype.getParameter = function (p) {
  if (p === 37445) return 'Intel Inc.';
  if (p === 37446) return 'Intel Iris OpenGL Engine';
  return getParam.call(this, p);
};
"""

TURNSTILE_WRAPPER = """<!DOCTYPE html>
<html><head><meta charset="utf-8">
<script src="https://challenges.cloudflare.com/turnstile/v0/api.js" async></script>
</head><body><!-- cf turnstile --></body></html>"""


def _import_playwright():
    try:
        from playwright.async_api import async_playwright  # type: ignore
        return async_playwright, "playwright"
    except ImportError:
        pass
    try:
        from patchright.async_api import async_playwright  # type: ignore
        return async_playwright, "patchright"
    except ImportError as exc:
        raise CaptchaError(
            "no browser engine: pip install playwright && playwright install chromium "
            "(or use patchright/camoufox)") from exc


class StealthBrowser:
    """Async context manager around a hardened browser session."""

    def __init__(self, headless: bool = True, engine: str = "auto",
                 user_agent: Optional[str] = None, proxy: Optional[str] = None):
        self.headless = headless
        self.engine = engine
        self.user_agent = user_agent or random.choice(USER_AGENTS)
        self.proxy = proxy
        self._pw = None
        self._browser = None
        self._context = None

    async def __aenter__(self) -> "StealthBrowser":
        api, backend = _import_playwright()
        if self.engine == "patchright":
            try:
                from patchright.async_api import async_playwright  # type: ignore
                api, backend = async_playwright, "patchright"
            except ImportError:
                pass
        self._backend = backend
        self._pw = await api().start()
        launch = dict(headless=self.headless, args=[
            "--disable-blink-features=AutomationControlled",
            "--no-sandbox",
            "--disable-dev-shm-usage",
            "--window-size=1366,900",
        ])
        if self.proxy:
            launch["proxy"] = {"server": self.proxy}
        if backend == "playwright" or backend == "patchright":
            self._browser = await self._pw.chromium.launch(**launch)
            self._context = await self._browser.new_context(
                user_agent=self.user_agent,
                viewport={"width": 1366, "height": 900},
                locale="en-US",
            )
            await self._context.add_init_script(EVASION_JS)
        log.info("stealth browser up (%s backend, headless=%s)",
                 backend, self.headless)
        return self

    async def __aexit__(self, *exc):
        try:
            if self._context:
                await self._context.close()
            if self._browser:
                await self._browser.close()
            if self._pw:
                await self._pw.stop()
        except Exception:
            pass

    @property
    def context(self):
        if self._context is None:
            raise CaptchaError("browser not started")
        return self._context

    async def new_page(self, url: Optional[str] = None):
        page = await self.context.new_page()
        if url:
            await page.goto(url, wait_until="domcontentloaded")
        return page


class TurnstileWidgetSolver:
    """Solve a Turnstile sitekey by hosting the widget on a local route
    (Theyka technique) and harvesting cf-turnstile-response."""

    WRAPPER = TURNSTILE_WRAPPER

    def __init__(self, browser: StealthBrowser):
        self.browser = browser

    async def solve(self, sitekey: str, url: str = "https://example.com/",
                    timeout_s: float = 45.0, max_attempts: int = 10) -> str:
        page = await self.browser.context.new_page()
        html = self.WRAPPER.replace(
            "<!-- cf turnstile -->",
            f'<div class="cf-turnstile" data-sitekey="{sitekey}" '
            f'data-callback="cb"></div>'
            f"<script>function cb(t){{window.__t=t;}}</script>")
        await page.route(url, lambda route: route.fulfill(
            body=html, status=200, content_type="text/html"))
        try:
            await page.goto(url)
            for _ in range(max_attempts):
                token = await page.evaluate(
                    "() => (document.querySelector('[name=cf-turnstile-response]')"
                    "||{value:''}).value || window.__t || ''")
                if token:
                    return token
                try:
                    await page.click("div.cf-turnstile", timeout=2500)
                except Exception:
                    pass
                await asyncio.sleep(0.6)
            raise CaptchaError("turnstile: no token after retries")
        finally:
            await page.close()


async def human_mouse_path(page, x: int, y: int, steps: int = 18):
    """Move the mouse along a bezier-ish path (bot-detection counter)."""
    for i in range(1, steps + 1):
        t = i / steps
        jx = x + random.uniform(-3, 3) * (1 - t)
        jy = y + random.uniform(-3, 3) * (1 - t)
        await page.mouse.move(jx, jy)
        await asyncio.sleep(random.uniform(0.008, 0.03))
