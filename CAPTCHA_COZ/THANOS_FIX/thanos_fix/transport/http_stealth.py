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
        # honor Retry-After when the wall sends one (rate_limit_dodge, 345 repos)
        ra = resp.headers.get("Retry-After") if hasattr(resp, "headers") else None
        if ra and ra.isdigit():
            time.sleep(min(int(ra), 30) + random.uniform(0, 1))
            continue
        # challenge walls sometimes clear after a cookie refresh
        time.sleep(backoff ** attempt + random.uniform(0, 0.4))
    return last


def solve_then_request(url: str, impersonate: str = "chrome131",
                       proxy: Optional[str] = None, retries: int = 3) -> Any:
    """One-shot hardened GET (browserless captcha walls often vanish once
    the TLS fingerprint matches a real browser)."""
    s = make_session(impersonate, proxy)
    return get(s, url, retries=retries)


# ===========================================================================
# v1.1 — transport additions from the gap analysis
# ===========================================================================
class ProxyPool:
    """Rotating proxy pool with health tracking (proxy_rotation, 197 repos).

    Feeds `make_session(proxy=...)` per request; dead proxies get benched
    for a cooldown window instead of being burned permanently.
    """

    def __init__(self, proxies=None, cooldown_s: int = 300):
        self._all = list(proxies or [])
        self._alive = list(self._all)
        self._bench = {}          # proxy -> bench-until timestamp
        self._cooldown = cooldown_s
        self._i = 0

    def add(self, proxy: str):
        if proxy not in self._all:
            self._all.append(proxy)
            self._alive.append(proxy)

    def next(self) -> Optional[str]:
        if not self._all:
            return None
        now = time.time()
        # revive benched proxies whose cooldown expired
        for p, until in list(self._bench.items()):
            if now >= until:
                self._bench.pop(p)
                if p not in self._alive:
                    self._alive.append(p)
        if not self._alive:
            return None
        p = self._alive[self._i % len(self._alive)]
        self._i += 1
        return p

    def report_failure(self, proxy: str):
        """Bench a proxy that returned a connection error."""
        self._bench[proxy] = time.time() + self._cooldown
        if proxy in self._alive:
            self._alive.remove(proxy)

    @property
    def stats(self):
        return {"total": len(self._all), "alive": len(self._alive),
                "benched": len(self._bench)}


def session_with_rotation(pool: ProxyPool, impersonate: str = "chrome131"):
    """Build a fresh impersonated session bound to the next proxy."""
    proxy = pool.next()
    return make_session(impersonate, proxy), proxy


def resolve_doh(hostname: str, provider: str = "cloudflare",
                timeout: float = 10.0) -> Optional[list]:
    """DNS-over-HTTPS resolution (dns_over_https, 20 repos).

    Some anti-bot walls serve different content per resolver view; DoH
    pins the answer to a public resolver and bypasses poisoned local
    DNS. Returns the list of A-record strings, or None on failure.
    """
    import json as _json
    import urllib.request as _rq
    urls = {
        "cloudflare": "https://cloudflare-dns.com/dns-query",
        "google": "https://dns.google/resolve",
    }
    url = urls.get(provider, urls["cloudflare"])
    if provider == "google":
        url = f"{url}?name={hostname}&type=A"
    req = _rq.Request(url, headers={"Accept": "application/dns-json"})
    try:
        with _rq.urlopen(req, timeout=timeout) as resp:
            data = _json.loads(resp.read().decode())
        return [a.get("data") for a in data.get("Answer", [])
                if a.get("type") == 1]
    except Exception:
        return None


async def ws_challenge_channel(url: str, on_message, headers: Optional[Dict[str, str]] = None,
                                timeout_s: float = 60.0):
    """WebSocket challenge channel client (websocket, 96 repos).

    Several modern walls (kasada, px) push challenges over a WS instead
    of the initial HTTP response; this helper connects, pumps messages to
    `on_message(payload_dict)`, and returns the collected responses.
    Requires `websockets` (pure-python fallback: raw socket not worth it).
    """
    import asyncio
    try:
        import websockets  # type: ignore
    except ImportError as exc:
        raise TransportError("pip install websockets for ws channels") from exc

    collected = []
    try:
        async with websockets.connect(url, extra_headers=headers or {},
                                      open_timeout=timeout_s) as ws:
            async for raw in ws:
                import json as _json
                try:
                    msg = _json.loads(raw)
                except Exception:
                    msg = {"raw": raw if isinstance(raw, str) else raw.decode(errors="replace")}
                collected.append(msg)
                out = on_message(msg)
                if out is not None:
                    await ws.send(_json.dumps(out))
                if len(collected) > 100:  # safety cap
                    break
    except asyncio.TimeoutError:
        pass
    return collected
