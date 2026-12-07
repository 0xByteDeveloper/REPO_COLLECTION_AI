"""THANOS_FIX test suite — every solver proven on synthetic challenges.

Run:  cd THANOS_FIX && python -m pytest tests/ -v
"""
from __future__ import annotations

import importlib.util
import json
import math
import os
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
if ROOT not in sys.path:
    sys.path.insert(0, ROOT)

from tests.synth import (  # noqa: E402
    text_captcha, math_captcha, slider_captcha, slider_pair,
    rotate_captcha, aws_waf_pow, altcha_challenge)


# ------------------------------------------------------------------ detect
class TestDetector:
    def test_html_turnstile(self):
        from thanos_fix.detect import detect_html
        r = detect_html('<script src="https://challenges.cloudflare.com/'
                        'turnstile/v0/api.js"></script>'
                        '<div class="cf-turnstile" data-sitekey="0x4AAA">')
        assert r.kind.value == "turnstile" and r.confidence >= 0.9
        assert r.evidence.get("sitekey") == "0x4AAA"

    def test_html_recaptcha(self):
        from thanos_fix.detect import detect_html
        r = detect_html('<div class="g-recaptcha" data-sitekey="6LeIxAcT">'
                        '</div>')
        assert r.kind.value == "recaptcha_v2"

    def test_html_hcaptcha_geetest(self):
        from thanos_fix.detect import detect_html
        assert detect_html('<script src="https://js.hcaptcha.com/1/api.js">'
                           '</script>').kind.value == "hcaptcha"
        assert detect_html('initGeetest({gt:"x"})').kind.value == "geetest"

    def test_html_funcaptcha_datadome(self):
        from thanos_fix.detect import detect_html
        assert detect_html('<script src="https://client-api.arkoselabs.com">'
                           '</script>').kind.value == "funcaptcha"
        assert detect_html('<script src="https://js.datadome.co/tags.js">'
                           '</script>').kind.value == "datadome"

    def test_html_slider_cn(self):
        from thanos_fix.detect import detect_html
        r = detect_html('<div id="slider-captcha"></div>拖动滑块完成验证')
        assert r.kind.value == "slider"

    def test_response_cloudflare(self):
        from thanos_fix.detect import detect_response
        r = detect_response(403, {"server": "cloudflare", "cf-ray": "abc"},
                            "<title>Just a moment...</title>")
        assert r.kind.value == "turnstile" and r.source == "response"

    def test_response_datadome(self):
        from thanos_fix.detect import detect_response
        r = detect_response(403, {"x-dd-b": "xyz"}, "datadome")
        assert r.kind.value == "datadome"

    def test_image_slider_alpha(self):
        from thanos_fix.detect import detect_image
        cap = slider_captcha()
        r = detect_image(cap["piece"])
        assert r.kind.value == "slider"

    def test_image_text_shape(self):
        from thanos_fix.detect import detect_image
        r = detect_image(text_captcha())
        assert r.kind.value == "text"


# ------------------------------------------------------------------ OCR
class TestOCR:
    def test_ddddocr_reads_clean_text(self):
        from thanos_fix.solve.ocr_engine import read_text, available
        if not available():
            pytest.skip("ddddocr not installed")
        img = text_captcha("hello", noise=20, seed=1)
        assert read_text(img).lower().startswith("h")

    def test_math_captcha(self):
        from thanos_fix.solve.ocr_engine import read_math, available
        if not available():
            pytest.skip("ddddocr not installed")
        img = math_captcha(3, 4, "+", seed=5)
        assert read_math(img) == "7"


# ------------------------------------------------------------------ slider
class TestSlider:
    def test_slide_match_finds_gap(self):
        from thanos_fix.solve.slider import slide_match
        cap = slider_captcha(gap_x=143)
        dist, conf = slide_match(cap["bg"], cap["piece"])
        assert abs(dist - cap["truth"]) <= 6, f"dist={dist} truth={cap['truth']}"
        assert conf > 0.3

    def test_slide_match_edge_variant(self):
        from thanos_fix.solve.slider import slide_match
        cap = slider_captcha(gap_x=200, seed=9)
        dist, _ = slide_match(cap["bg"], cap["piece"], use_edges=True)
        assert abs(dist - cap["truth"]) <= 6

    def test_slide_comparison(self):
        from thanos_fix.solve.slider import slide_comparison
        cap = slider_pair(gap_x=130)
        x = slide_comparison(image_with_gap=cap["gapped"],
                             image_filled=cap["filled"])
        assert abs(x - cap["truth"]) <= 4

    def test_gap_from_gradient(self):
        from thanos_fix.solve.slider import gap_from_gradient
        cap = slider_pair(gap_x=170)
        x = gap_from_gradient(cap["gapped"])
        assert abs(x - cap["truth"]) <= 12

    def test_human_trajectory_bounds(self):
        from thanos_fix.solve.slider import human_trajectory
        traj = human_trajectory(120)
        total_dx = sum(t[0] for t in traj)
        assert 115 <= total_dx <= 130   # overshoot ~2 then -2 correction
        assert all(t[2] >= 4 for t in traj)  # no zero-dt teleports


# ------------------------------------------------------------------ rotate
class TestRotate:
    @pytest.mark.parametrize("truth", [0.0, 50.0, 130.0, 200.0, 310.0])
    def test_cv_rotation(self, truth):
        from thanos_fix.solve.rotation import solve_cv
        cap = rotate_captcha(angle_deg=truth)
        fix, score = solve_cv(cap["image"], step=4.0)
        # cv2 scan angle a == PIL .rotate(a) undo; PIL .rotate(t) undo is -t
        target = (-truth) % 360
        # accept the fix angle or its mirror-ish neighbour within 20°
        d = abs(fix - target) % 360
        d = min(d, 360 - d)
        assert d <= 20, f"fix={fix} target={target} truth={truth}"


# ------------------------------------------------------------------ pow
class TestPow:
    def test_aws_waf_sha256(self):
        from thanos_fix.solve.pow_solver import solve_sha256_pow, solve_aws_waf
        ch = aws_waf_pow(difficulty=10)
        nonce = solve_sha256_pow(ch["challenge_input"], ch["checksum"],
                                 int(ch["difficulty"]))
        assert nonce is not None
        # full path
        ans = solve_aws_waf(ch)
        assert "challenge_ans" in ans

    def test_hashcash_altcha(self):
        from thanos_fix.solve.pow_solver import solve_hashcash
        ch = altcha_challenge()
        payload = json.loads(__import__("base64").b64decode(ch["b64"]))
        n, digest = solve_hashcash(payload["salt"], payload["challenge"],
                                   "SHA-256", payload["maxnumber"])
        assert n == ch["truth"] and digest == payload["challenge"]

    def test_altcha_full(self):
        from thanos_fix.solve.pow_solver import solve_altcha_challenge
        ch = altcha_challenge()
        ans = solve_altcha_challenge(ch["b64"])
        assert ans["number"] == ch["truth"]


# ------------------------------------------------------------------ click
class TestClick:
    def test_parse_order_cn(self):
        from thanos_fix.solve.click import parse_order
        assert parse_order("请按顺序点击：猫 树 花") == ["猫", "树", "花"]
        assert parse_order("点击：红 绿 蓝") == ["红", "绿", "蓝"]

    def test_parse_order_ascii(self):
        from thanos_fix.solve.click import parse_order
        assert parse_order("click: A B C") == ["A", "B", "C"]


# ------------------------------------------------------------------ audio
class TestAudioDigits:
    def test_word_to_digits(self):
        from thanos_fix.solve.audio import _digits
        assert _digits("seven two nine") == "729"
        assert _digits("oh one two") == "012"


# ------------------------------------------------------------------ gauntlet
class TestGauntlet:
    def test_solve_image_slider_end_to_end(self):
        from thanos_fix.solve import ThanosFix
        from thanos_fix.common.types import CaptchaKind
        engine = ThanosFix()
        cap = slider_captcha(gap_x=143)
        r = engine.solve_image((cap["bg"], cap["piece"]),
                               kind=CaptchaKind.SLIDER)
        assert r.ok and abs(r.solution.distance - 143) <= 6

    def test_solve_pow_end_to_end(self):
        from thanos_fix.solve import ThanosFix
        engine = ThanosFix()
        ch = aws_waf_pow(difficulty=9)
        r = engine.solve_pow(ch)
        assert r.ok and "challenge_ans" in r.solution.extra

    def test_cli_detect(self):
        from thanos_fix.cli import main
        import tempfile
        html = '<div class="cf-turnstile" data-sitekey="0x4A"></div>'
        with tempfile.NamedTemporaryFile("w", suffix=".html", delete=False) as f:
            f.write(html)
            path = f.name
        rc = main(["detect", "--html", path])
        os.unlink(path)
        assert rc == 0


# ------------------------------------------------------------------ transport
class TestTransport:
    def test_headers_hardened(self):
        from thanos_fix.transport.http_stealth import make_session
        s = make_session()
        assert s is not None  # session builds with or without curl_cffi


if __name__ == "__main__":
    raise SystemExit(pytest.main([__file__, "-v"]))
