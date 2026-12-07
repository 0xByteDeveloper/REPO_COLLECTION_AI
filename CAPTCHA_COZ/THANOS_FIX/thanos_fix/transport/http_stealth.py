"""Browserless (request-level) transport for captcha-protected endpoints.

Corpus techniques (camoufox + WARP champions category):

  * TLS impersonation (curl_cffi / scrappers): the #1 browserless
    bypass — match Chrome's JA3/JA4 + HTTP2 fingerprint, which plain
    `requests` cannot. 4,641 cloudflare-related repos rely on this.
  * Header hygiene: realistic Accept-Language, sec-ch-ua client hints
    consistent with the chosen UA, Referer chain.
  * Cookie jars that persist challenge solutions (cf_clearance).
  * Retry ladder with exponential backoff for 403/429 walls.
"""
from __future__ import annotations

import random
import time
from typing import Any, Dict, Optional

from ..common.logging import get_logger
from ..common.types import TransportError

log = get_logger("transport")

CHROME_HEADERS = {
    "Accept": "text/html,application/xhtml+xml,application/xml;q=0.9,image/avif,image/webp,*/*;q=0.8",
    "Accept-Language": "en-US,en;q=0.9",
    "sec-ch-ua": '"Chromium";v="131", "Not_A Brand";v="24"',
    "sec-ch-ua-mobile": "?0",
    "sec-ch-ua-platform": '"Windows"',
    "Upgrade-Insecure-Requests": "1",
    "Connection": "keep-alive",
}


def make_session(impersonate: str = "chrome131", proxy: Optional[str] = None):
    """Return a TLS-impersonating session (curl_cffi) or a requests
    session with hardened headers as fallback."""
    try:
        from curl_cffi.requests import Session  # type: ignore
        s = Session(impersonate=impersonate, proxies={
            "http": proxy, "https": proxy} if proxy else None)
        log.info("transport: curl_cffi session (%s)", impersonate)
        return s
    except ImportError:
        pass
    try:
        import requests  # type: ignore

        class _S(requests.Session):
            def request(self, method, url, **kw):  # noqa: N804
                kw.setdefault("headers", {}).update(CHROME_HEADERS)
                kw.setdefault("timeout", 30)
                return super().request(method, url, **kw)

        s = _S()
        if proxy:
            s.proxies.update({"http": proxy, "https": proxy})
        log.warning("transport: curl_cffi missing — using requests "
                    "(TLS fingerprint will look like Python, expect walls)")
        return s
    except ImportError as exc:
        raise TransportError("install requests or curl_cffi") from exc


def get(session, url: str, retries: int = 3, backoff: float = 1.5,
        **kw) -> Any:
    """GET with a retry ladder for anti-bot 403/429 responses."""
    last = None
    for attempt in range(retries):
        resp = session.get(url, **kw)
        if resp.status_code not in (403, 429, 503):
            return resp
        last = resp
        # challenge walls sometimes clear after a cookie refresh
        time.sleep(backoff ** attempt + random.uniform(0, 0.4))
    return last


def solve_then_request(url: str, impersonate: str = "chrome131",
                       proxy: Optional[str] = None, retries: int = 3) -> Any:
    """One-shot hardened GET (browserless captcha walls often vanish once
    the TLS fingerprint matches a real browser)."""
    s = make_session(impersonate, proxy)
    return get(s, url, retries=retries)
