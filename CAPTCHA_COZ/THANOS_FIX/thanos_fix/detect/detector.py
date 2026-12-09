"""Universal captcha detector — the "gauntlet scans the universe" layer.

Three input surfaces, mirroring where captchas actually appear across the
1M-repo corpus:

  1. HTML/JS markers  — site keys, widget URLs, script srcs (20 families)
  2. HTTP response    — status codes + headers + body of anti-bot walls
  3. Raw image        — heuristics to classify image-only challenges

Every signature below was harvested from the CAPTCHA_COZ census families
(recaptcha, hcaptcha, turnstile, geetest, funcaptcha/arkose, datadome,
awswaf, perimeterx, kasada, incapsula, altcha, ...).
"""
from __future__ import annotations

import re
from typing import Any, Dict, List, Optional

from ..common.types import CaptchaKind, DetectResult

# --------------------------------------------------------------------------
# 1) HTML / JS signatures
# --------------------------------------------------------------------------
HTML_RULES: List[tuple] = [
    # (kind, regex, confidence)
    (CaptchaKind.TURNSTILE, re.compile(
        r"challenges\.cloudflare\.com/turnstile|cf-turnstile|turnstileEnabled", re.I), 0.99),
    (CaptchaKind.RECAPTCHA_V2, re.compile(
        r"google\.com/recaptcha/(?:api|enterprise)|g-recaptcha|grecaptcha\.render", re.I), 0.97),
    (CaptchaKind.RECAPTCHA_AUDIO, re.compile(
        r"recaptcha.*audio|audio-source|#recaptcha-audio-button", re.I), 0.80),
    (CaptchaKind.INVISIBLE, re.compile(
        r"data-size=['\"]invisible['\"]|recaptcha/enterprise\.js\?render=", re.I), 0.75),
    (CaptchaKind.HCAPTCHA, re.compile(
        r"hcaptcha\.com/(?:1|api)|h-captcha|data-sitekey.*hcaptcha", re.I), 0.97),
    (CaptchaKind.GEETEST, re.compile(
        r"geetest\.com|gt\.js|initGeetest|geetest_\w+", re.I), 0.95),
    (CaptchaKind.FUNCAPTCHA, re.compile(
        r"funcaptcha\.com|arkoselabs|arkose\.com|funcaptcha-wrapper", re.I), 0.95),
    (CaptchaKind.DATADOME, re.compile(
        r"datadome\.co\.js|datadome\.co/|dd_key|DataDome", re.I), 0.95),
    (CaptchaKind.AWS_WAF, re.compile(
        r"awswaf\.com|AWS_WAF_Captcha|challenge\.js.*awswaf|captcha\.awswaf", re.I), 0.95),
    (CaptchaKind.PERIMETERX, re.compile(
        r"perimeterx\.net|px-captcha|_pxhd|window\._pxAppId", re.I), 0.95),
    (CaptchaKind.KASADA, re.compile(
        r"x-kpsdk|x-kpsdk-ct|kpsdk\.com", re.I), 0.95),
    (CaptchaKind.INCAPSULA, re.compile(
        r"incapsula|reese84|__utmvc|imperva", re.I), 0.90),
    (CaptchaKind.ALTCHA, re.compile(
        r"altcha\.org|altcha-challenge|challengealgorithm", re.I), 0.95),
    (CaptchaKind.SLIDER, re.compile(
        r"slider[-_]?captcha|slide[-_]?captcha|拼图|滑块|drag[-_]?verify|jigsaw", re.I), 0.85),
    (CaptchaKind.ROTATE, re.compile(
        r"rotate[-_]?captcha|rotation[-_]?captcha|旋转验证", re.I), 0.85),
    (CaptchaKind.CLICK, re.compile(
        r"点击|点选|click[-_]?captcha|字体识别|space-captcha", re.I), 0.80),
    (CaptchaKind.MATH, re.compile(
        r"\d+\s*[+\-x×*/]\s*\d+\s*=|calc[-_]?captcha|math[-_]?captcha|算式", re.I), 0.70),
]

SITEKEY_RE = re.compile(
    r"data-sitekey=['\"]([0-9a-zA-Z_-]{4,})['\"]"
    r"|sitekey['\"]?\s*[:=]\s*['\"]([0-9a-zA-Z_-]{6,})['\"]", re.I)

# generic image-captcha endpoints (the 156K-repo CN ecosystem pattern)
IMG_CAPTCHA_RE = re.compile(
    r"(?:src|url|action|href)=['\"][^'\"]*"
    r"(captcha|verifycode|validate[-_]?code|checkcode|vcode|yanzhengma|randcode|code\.action)"
    r"[^'\"]*['\"]", re.I)


# --------------------------------------------------------------------------
# 2) HTTP response signatures (anti-bot interstitials)
# --------------------------------------------------------------------------
RESPONSE_RULES: List[tuple] = [
    (CaptchaKind.TURNSTILE, re.compile(
        r"cloudflare|cf-ray|just a moment", re.I),
     {"server": re.compile(r"cloudflare", re.I)}, 403),
    (CaptchaKind.DATADOME, re.compile(
        r"datadome", re.I),
     {"x-dd-b": re.compile(r".")}, 403),
    (CaptchaKind.PERIMETERX, re.compile(
        r"perimeterx|px-captcha", re.I),
     {"x-px": re.compile(r".")}, 403),
    (CaptchaKind.KASADA, re.compile(
        r"kasada", re.I),
     {"x-kpsdk": re.compile(r".")}, 403),
    (CaptchaKind.INCAPSULA, re.compile(
        r"incapsula|visid_incap", re.I),
     {"x-iinfo": re.compile(r".")}, 403),
    (CaptchaKind.AWS_WAF, re.compile(
        r"awswaf|token is invalid|captcha challenge", re.I),
     {"x-amzn-waf-action": re.compile(r".")}, 405),
]


def detect_html(html: str) -> DetectResult:
    """Classify the captcha embedded in an HTML document."""
    if not html:
        return DetectResult(kind=CaptchaKind.UNKNOWN, source="html")
    best: Optional[DetectResult] = None
    for kind, rx, conf in HTML_RULES:
        m = rx.search(html)
        if m:
            ev = {"match": m.group(0)[:120], "pattern": rx.pattern[:60]}
            sk = SITEKEY_RE.search(html)
            if sk:
                ev["sitekey"] = next(g for g in sk.groups() if g)
            cand = DetectResult(kind=kind, confidence=conf, evidence=ev, source="html")
            if best is None or cand.confidence > best.confidence:
                best = cand
    if best is None and IMG_CAPTCHA_RE.search(html):
        best = DetectResult(
            kind=CaptchaKind.TEXT, confidence=0.55,
            evidence={"match": IMG_CAPTCHA_RE.search(html).group(0)[:120]},
            source="html")
    return best or DetectResult(kind=CaptchaKind.UNKNOWN, source="html")


def detect_response(status: int, headers: Dict[str, str], body: str = "") -> DetectResult:
    """Classify an anti-bot wall from an HTTP response."""
    hdr = {k.lower(): v for k, v in (headers or {}).items()}
    for kind, body_rx, header_spec, status_code in RESPONSE_RULES:
        body_hit = body and body_rx.search(body)
        header_hit = any(
            name.lower() in hdr and rx.search(hdr[name.lower()])
            for name, rx in header_spec.items()
        )
        if (status in (status_code, 429) and header_hit) or (body_hit and header_hit):
            return DetectResult(
                kind=kind, confidence=0.9,
                evidence={"status": status,
                          "headers": {k: hdr[k][:60] for k in hdr if any(
                              k.startswith(p) for p in
                              ("cf-", "x-dd", "x-px", "x-kpsdk", "x-iinfo", "x-amzn"))}},
                source="response")
    if body:
        r = detect_html(body)
        if r:
            r.source = "response"
            return r
    return DetectResult(kind=CaptchaKind.UNKNOWN, source="response")


# --------------------------------------------------------------------------
# 3) Image heuristics (no DOM available — pure pixels)
# --------------------------------------------------------------------------
def detect_image(image) -> DetectResult:
    """Heuristic image classification using cheap CV statistics.

    Techniques distilled from the corpus: aspect ratio and edge density
    (text captchas are short with dense glyph edges), puzzle-piece alpha
    channel (slider), round shape (rotate), multi-frame (click sheets).
    """
    from ..common.images import ensure_pil, alpha_bbox

    pil = ensure_pil(image)
    w, h = pil.size
    ev: Dict[str, Any] = {"width": w, "height": h, "mode": pil.mode}

    # slider puzzle piece: transparent margins around a solid blob
    if pil.mode == "RGBA":
        bbox = alpha_bbox(pil)
        if bbox:
            l, t, r, b = bbox
            bw, bh = r - l, b - t
            content_ratio = (bw * bh) / float(w * h)
            # a slider piece is a SMALL square blob inside transparency
            if 0.35 <= bw / bh <= 1.8 and bw > 8 and bh > 8 \
                    and content_ratio < 0.55:
                ev["alpha_bbox"] = bbox
                return DetectResult(kind=CaptchaKind.SLIDER, confidence=0.7,
                                    evidence=ev, source="image", raw=pil)

    # rotate: images are round-ish and roughly square
    if 0.75 <= w / h <= 1.35 and w >= 64:
        ev["shape"] = "square"
        # rotate captchas typically ship as one image or a pair (outer ring + disc)
        return DetectResult(kind=CaptchaKind.ROTATE, confidence=0.35,
                            evidence=ev, source="image", raw=pil)

    # text/math: small height, wide aspect
    if h <= 90 and w / h >= 1.6:
        return DetectResult(kind=CaptchaKind.TEXT, confidence=0.6,
                            evidence=ev, source="image", raw=pil)

    return DetectResult(kind=CaptchaKind.TEXT, confidence=0.3,
                        evidence=ev, source="image", raw=pil)


def detect(image=None, html: str = "", response=None) -> DetectResult:
    """Convenience dispatcher: try every available surface."""
    if response is not None:
        status = getattr(response, "status_code", None)
        headers = getattr(response, "headers", {}) or {}
        body = getattr(response, "text", "") or ""
        r = detect_response(int(status or 0), dict(headers), body)
        if r:
            return r
    if html:
        r = detect_html(html)
        if r:
            return r
    if image is not None:
        return detect_image(image)
    return DetectResult(kind=CaptchaKind.UNKNOWN)


# ===========================================================================
# v1.1 — cookie-marker wall detection (cookie_marker: 128 repos)
# ===========================================================================
COOKIE_RULES: List[tuple] = [
    # (kind, cookie-name regex, confidence)
    (CaptchaKind.DATADOME, re.compile(r"^(datadome|__ddg1|__ddg2|__ddg9)$", re.I), 0.95),
    (CaptchaKind.PERIMETERX, re.compile(r"^_px(\d|hd|hs|vid|c|$)", re.I), 0.95),
    (CaptchaKind.INCAPSULA, re.compile(r"^(visid_incap_|incap_ses_|nlbi_)", re.I), 0.95),
    (CaptchaKind.TURNSTILE, re.compile(r"^cf_(clearance|chl_|bm|use_ob)", re.I), 0.90),
    (CaptchaKind.KASADA, re.compile(r"^kpsdk_(ct|id|st)", re.I), 0.90),
    (CaptchaKind.AWS_WAF, re.compile(r"^aws-waf-token$", re.I), 0.95),
    (CaptchaKind.RECAPTCHA_V2, re.compile(r"^_GRECAPTCHA$"), 0.85),
    (CaptchaKind.HCAPTCHA, re.compile(r"^hc_accessibility$", re.I), 0.85),
]


def detect_cookies(cookies: Dict[str, str]) -> DetectResult:
    """Classify an anti-bot wall purely from the cookie jar (the browserless
    flow: inspect set-cookies after a request to see who is gating you)."""
    best: Optional[DetectResult] = None
    for kind, rx, conf in COOKIE_RULES:
        for name in (cookies or {}):
            if rx.search(name.strip()):
                cand = DetectResult(kind=kind, confidence=conf,
                                    evidence={"cookie": name},
                                    source="cookies")
                if best is None or cand.confidence > best.confidence:
                    best = cand
                break
    return best or DetectResult(kind=CaptchaKind.UNKNOWN, source="cookies")


# ===========================================================================
# v2.0 GOD MOD — KB-boosted detection
# ===========================================================================
def detect_html_kb(html: str) -> DetectResult:
    """KB-boosted classify: run the static rule battery first, then the
    harvest knowledge base's evidence-ranked family markers. A KB hit
    only overrides when the static rules are unknown or weaker AND the
    family carries real corpus evidence (evidence_repos > 0)."""
    base = detect_html(html)
    if not html:
        return base
    try:
        from ..kb import evidence_ranked_markers, family_confidence
    except ImportError:
        return base
    low = html.lower()
    best_kb: Optional[DetectResult] = None
    for fam, markers, evidence in evidence_ranked_markers():
        if not markers or evidence <= 0:
            continue
        for mark in markers:
            m = mark.lower()
            if m and m in low:
                try:
                    kind = CaptchaKind(fam)
                except ValueError:
                    continue
                # v2.2: corpus-calibrated confidence (log-scaled family
                # prior + marker specificity) instead of the flat 0.55+
                cand = DetectResult(
                    kind=kind,
                    confidence=family_confidence(fam, mark),
                    evidence={"kb_marker": mark, "kb_evidence_repos": evidence},
                    source="kb")
                if best_kb is None or cand.confidence > best_kb.confidence:
                    best_kb = cand
                break
    if best_kb is None:
        return base
    # KB overrides when static is unknown, or static confidence is weak
    # (a generic img-captcha fallback at 0.55 says nothing about family)
    if base.kind == CaptchaKind.UNKNOWN or base.confidence < 0.7:
        if best_kb.confidence > base.confidence:
            return best_kb
    return base
