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
// ---- navigator / runtime leaks (v1.0) --------------------------------
Object.defineProperty(navigator, 'webdriver', {get: () => undefined});
window.chrome = window.chrome || {runtime: {}, loadTimes: () => {}, csi: () => {}};
const origQuery = window.navigator.permissions && window.navigator.permissions.query;
if (origQuery) {
  window.navigator.permissions.query = (p) =>
    p && p.name === 'notifications'
      ? Promise.resolve({state: Notification.permission})
      : origQuery(p);
}
Object.defineProperty(navigator, 'plugins', {
  get: () => [1, 2, 3, 4, 5].map((i) => ({name: 'plugin' + i, filename: 'p' + i + '.so'}))
});
Object.defineProperty(navigator, 'languages', {get: () => ['en-US', 'en']});

// ---- WebGL vendor masking (v1.0) --------------------------------------
const getParam = WebGLRenderingContext.prototype.getParameter;
WebGLRenderingContext.prototype.getParameter = function (p) {
  if (p === 37445) return 'Intel Inc.';
  if (p === 37446) return 'Intel Iris OpenGL Engine';
  return getParam.call(this, p);
};

// ---- canvas noise (v1.1: canvas_noise) ---------------------------------
// hooks toDataURL with deterministic per-session noise so the canvas
// fingerprint changes per session but stays stable within it
(() => {
  if (window.__THANOS_CANVAS__) return;
  window.__THANOS_CANVAS__ = true;
  const SEED = (Math.random() * 0xffffffff) >>> 0;
  function mulberry32(a) {
    return function () {
      a |= 0; a = (a + 0x6D2B79F5) | 0;
      let t = Math.imul(a ^ (a >>> 15), 1 | a);
      t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
      return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
    };
  }
  const rand = mulberry32(SEED);
  const origToDataURL = HTMLCanvasElement.prototype.toDataURL;
  HTMLCanvasElement.prototype.toDataURL = function (...args) {
    const ctx = this.getContext('2d');
    if (ctx) {
      const w = Math.min(this.width, 16), h = Math.min(this.height, 16);
      if (w && h) {
        const img = ctx.getImageData(0, 0, w, h);
        for (let i = 0; i < img.data.length; i += 4) {
          img.data[i] = (img.data[i] + ((rand() * 4) | 0)) & 0xff;
        }
        ctx.putImageData(img, 0, 0);
      }
    }
    return origToDataURL.apply(this, args);
  };
})();

// ---- AudioContext fingerprint spoof (v1.1: audio_fp_spoof, 50 repos) --
(() => {
  if (window.__THANOS_AUDIO__) return;
  window.__THANOS_AUDIO__ = true;
  const CTX = window.OfflineAudioContext || window.webkitOfflineAudioContext;
  if (!CTX) return;
  const orig = CTX.prototype.getChannelData;
  // constant per-session offset preserves realistic DSP output shape
  const OFFSET = 1e-7 * (Math.random() * 2 - 1);
  CTX.prototype.getChannelData = function (...args) {
    const data = orig.apply(this, args);
    for (let i = 0; i < data.length; i += 100) {
      data[i] = data[i] + OFFSET;
    }
    return data;
  };
})();

// ---- font enumeration counter (v1.1: font_enumeration, 53 repos) -------
// detection sites measure text width differences across font stacks
(() => {
  if (window.__THANOS_FONT__) return;
  window.__THANOS_FONT__ = true;
  const BASE = 100; // consistent monospace-adjacent width
  const origMeasure = CanvasRenderingContext2D.prototype.measureText;
  CanvasRenderingContext2D.prototype.measureText = function (text) {
    const m = origMeasure.call(this, text);
    try {
      Object.defineProperty(m, 'width', {
        get: () => BASE + (text.length % 3), configurable: true});
    } catch (e) {}
    return m;
  };
})();

// ---- screen spoof (v1.1: screen_spoof) ---------------------------------
(() => {
  if (window.__THANOS_SCREEN__) return;
  window.__THANOS_SCREEN__ = true;
  try {
    Object.defineProperty(screen, 'width',  {get: () => 1920});
    Object.defineProperty(screen, 'height', {get: () => 1080});
    Object.defineProperty(screen, 'availWidth',  {get: () => 1920});
    Object.defineProperty(screen, 'availHeight', {get: () => 1040});
    Object.defineProperty(screen, 'colorDepth', {get: () => 24});
    Object.defineProperty(screen, 'pixelDepth', {get: () => 24});
  } catch (e) {}
})();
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


# ===========================================================================
# v1.1 — human behavior suite (mouse_bezier 77 repos, drag_simulation 7,
# keyboard_events 27, iframe_shadow_dom 77)
# ===========================================================================
def bezier_points(x0, y0, x1, y1, n=25, curvature=0.35):
    """Cubic bezier control points between two points (drag_simulation +
    mouse_bezier corpus technique): random-bulged control arms produce the
    arced paths human wrists make; pure-linear motion is the #1 giveaway."""
    import math
    dx, dy = x1 - x0, y1 - y0
    dist = math.hypot(dx, dy) or 1.0
    # perpendicular offset
    px, py = -dy / dist, dx / dist
    off1 = random.uniform(-curvature, curvature) * dist
    off2 = random.uniform(-curvature, curvature) * dist
    c1 = (x0 + dx * 0.3 + px * off1, y0 + dy * 0.3 + py * off1)
    c2 = (x0 + dx * 0.7 + px * off2, y0 + dy * 0.7 + py * off2)
    pts = []
    for i in range(n + 1):
        t = i / n
        mt = 1 - t
        bx = mt ** 3 * x0 + 3 * mt ** 2 * t * c1[0] + 3 * mt * t ** 2 * c2[0] + t ** 3 * x1
        by = mt ** 3 * y0 + 3 * mt ** 2 * t * c1[1] + 3 * mt * t ** 2 * c2[1] + t ** 3 * y1
        pts.append((bx, by))
    return pts


async def human_move(page, x: int, y: int, steps: int = 25):
    """Bezier-arc move with per-step easing and micro-jitter."""
    cur = getattr(page, "_thanos_pos", (400, 300))
    for (bx, by) in bezier_points(cur[0], cur[1], x, y, n=steps):
        await page.mouse.move(
            bx + random.uniform(-1.5, 1.5),
            by + random.uniform(-1.5, 1.5))
        # ease: slower start and end
        await asyncio.sleep(random.uniform(0.006, 0.026))
    page._thanos_pos = (x, y)


async def human_drag(page, x0: int, y0: int, x1: int, y1: int,
                     hold_ms: int = 120, release_ms: int = 90):
    """Full drag sequence: bezier move to start, press, eased arc drag with
    overshoot-and-settle, hold, release (drag_simulation technique)."""
    await human_move(page, x0, y0)
    await asyncio.sleep(random.uniform(0.1, 0.3))
    await page.mouse.down()
    await asyncio.sleep(hold_ms / 1000.0)
    # eased positions along the bezier
    import math
    pts = bezier_points(x0, y0, x1, y1, n=30)
    for i, (bx, by) in enumerate(pts):
        t = i / max(1, len(pts) - 1)
        eased = 1 - (1 - t) ** 2 if t < 0.85 else t  # ease-out then linear
        await page.mouse.move(bx, by + random.uniform(-1, 1))
        await asyncio.sleep(random.uniform(0.004, 0.02))
    # overshoot + settle (the signature human correction)
    over = random.randint(2, 5)
    await page.mouse.move(x1 + over, y1 + random.uniform(-1, 1))
    await asyncio.sleep(random.uniform(0.04, 0.09))
    await page.mouse.move(x1, y1)
    await asyncio.sleep(release_ms / 1000.0)
    await page.mouse.up()
    page._thanos_pos = (x1, y1)


async def human_type(page, text: str, wpm_range=(55, 110)):
    """Type with per-key intervals sampled from a human WPM distribution,
    plus rare pauses at word boundaries (keyboard_events technique)."""
    wpm = random.uniform(*wpm_range)
    base_ms = 60000.0 / (wpm * 5)          # ms per char
    for ch in text:
        await page.keyboard.type(ch)
        delay = random.gauss(base_ms, base_ms * 0.35)
        if ch in " ":
            delay *= random.uniform(1.2, 2.2)   # word-boundary pause
        await asyncio.sleep(max(0.012, delay / 1000.0))


def shadow_dom_selector(selector: str) -> str:
    """Build a Playwright selector that pierces shadow roots.

    Corpus pattern (77 repos): widgets bury the checkbox inside nested
    shadow DOMs; `css:light=` fails, plain css pierces one level, and
    deep chains need explicit piercing via >>> or the internal pseudo.
    """
    # playwright's css engine already pierces open shadow roots; this
    # helper rewrites descendant steps so each level is explicit
    parts = selector.split(">>")
    return ">>>".join(p.strip() for p in parts if p.strip())


async def find_in_shadow_roots(page, selector: str, roots: int = 6):
    """Manually walk nested shadow roots when selector piercing is not
    enough (some engines/versions differ)."""
    js = """(sel) => {
        function walk(root, depth) {
            if (depth > 8) return null;
            const el = root.querySelector(sel);
            if (el) return el;
            for (const child of root.querySelectorAll('*')) {
                if (child.shadowRoot) {
                    const hit = walk(child.shadowRoot, depth + 1);
                    if (hit) return hit;
                }
            }
            return null;
        }
        return walk(document, 0);
    }"""
    handle = await page.evaluate_handle(js, selector)
    el = handle.as_element()
    return el
