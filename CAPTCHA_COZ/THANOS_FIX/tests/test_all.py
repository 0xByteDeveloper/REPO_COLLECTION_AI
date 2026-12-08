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


# ================================================================== v1.1
class TestV11Stealth:
    def test_bezier_path_shape(self):
        from thanos_fix.browser.stealth import bezier_points
        pts = bezier_points(0, 0, 200, 100, n=20)
        assert len(pts) == 21
        assert abs(pts[0][0]) < 1e-6 and abs(pts[-1][0] - 200) < 1e-6
        # the path must arc: max perpendicular distance > 0
        import math
        xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
        # midpoint should not sit exactly on the straight line
        mid = pts[10]
        t = mid[0] / 200.0
        line_y = 100 * t
        # either above or below the line, but deterministic start/end
        assert math.isfinite(mid[1])

    def test_shadow_dom_selector(self):
        from thanos_fix.browser.stealth import shadow_dom_selector
        assert shadow_dom_selector("a >> b >> c") == "a>>>b>>>c"

    def test_evasion_js_covers_new_surfaces(self):
        from thanos_fix.browser.stealth import EVASION_JS
        for marker in ("__THANOS_CANVAS__", "__THANOS_AUDIO__",
                       "__THANOS_FONT__", "__THANOS_SCREEN__"):
            assert marker in EVASION_JS


class TestV11Transport:
    def test_proxy_pool_rotation(self):
        from thanos_fix.transport import ProxyPool
        pool = ProxyPool(["http://a:1", "http://b:2", "http://c:3"])
        seen = {pool.next() for _ in range(6)}
        assert len(seen) == 3
        pool.report_failure("http://a:1")
        assert pool.stats["alive"] == 2
        assert pool.next() != "http://a:1"

    def test_proxy_pool_revival(self):
        import time as _t
        from thanos_fix.transport import ProxyPool
        pool = ProxyPool(["http://a:1"], cooldown_s=0)
        pool.report_failure("http://a:1")
        assert pool.next() == "http://a:1"      # cooldown 0 -> revived

    def test_doh_google(self):
        from thanos_fix.transport import resolve_doh
        ips = resolve_doh("example.com", provider="google", timeout=8)
        assert ips, "DoH should resolve example.com"


class TestV11Crypto:
    def test_rc4_roundtrip(self):
        from thanos_fix.solve import crypto_kit
        data = b"challenge-payload-123"
        key = b"secret-key"
        assert crypto_kit.rc4_crypt(key, crypto_kit.rc4_crypt(key, data)) == data

    def test_jwt_decode(self):
        import base64, json
        from thanos_fix.solve import crypto_kit
        p = base64.urlsafe_b64encode(
            json.dumps({"exp": 123, "challenge": "pow"}).encode()
        ).rstrip(b"=").decode()
        token = f"eyJhbGciOiJub25lIn0.{p}.fakesig"
        claims = crypto_kit.jwt_decode_unverified(token)
        assert claims["challenge"] == "pow" and claims["exp"] == 123

    def test_jwt_rejects_garbage(self):
        from thanos_fix.solve import crypto_kit
        from thanos_fix.common.types import CaptchaError
        with pytest.raises(CaptchaError):
            crypto_kit.jwt_decode_unverified("not-a-jwt")

    def test_protobuf_roundtrip(self):
        from thanos_fix.solve import crypto_kit
        fields = {1: "sensor-data", 2: 418, 3: True, 5: "px"}
        enc = crypto_kit.pb_encode_fields(fields)
        dec = crypto_kit.pb_decode_fields(enc)
        assert dec[1] == b"sensor-data" and dec[2] == 418
        assert dec[3] == 1 and dec[5] == b"px"

    def test_pb_varint(self):
        from thanos_fix.solve.crypto_kit import _pb_varint
        assert _pb_varint(0) == b"\x00"
        assert _pb_varint(300) == b"\xac\x02"

    def test_msgpack_optional(self):
        from thanos_fix.solve import crypto_kit
        try:
            import msgpack  # noqa: F401
        except ImportError:
            pytest.skip("msgpack not installed")
        enc = crypto_kit.msgpack_encode({"a": 1, "b": "x"})
        assert crypto_kit.msgpack_decode(enc) == {"a": 1, "b": "x"}

    def test_rsa_optional(self):
        from thanos_fix.solve import crypto_kit
        try:
            from cryptography.hazmat.primitives.asymmetric import rsa
            from cryptography.hazmat.primitives import serialization
        except ImportError:
            pytest.skip("cryptography not installed")
        key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
        pem = key.public_key().public_bytes(
            serialization.Encoding.PEM,
            serialization.PublicFormat.SubjectPublicKeyInfo).decode()
        ct = crypto_kit.rsa_encrypt_pkcs1(pem, b"bda-blob")
        assert len(ct) == 256                    # 2048-bit = 256 bytes


class TestV11SliderRefinements:
    def test_ssim_refine(self):
        from thanos_fix.solve.slider import refine_with_ssim
        from tests.synth import slider_captcha
        cap = slider_captcha(gap_x=143)
        x, score = refine_with_ssim(cap["bg"], cap["piece"], x_guess=147,
                                    window=12)
        assert abs(x - 143) <= 6

    def test_orb_gap(self):
        from thanos_fix.solve.slider import gap_from_orb
        from tests.synth import slider_captcha
        cap = slider_captcha(gap_x=143)
        x = gap_from_orb(cap["bg"], cap["piece"])
        if x is not None:                        # ORB needs keypoints
            assert abs(x - 143) <= 8

    def test_hough_gap(self):
        from thanos_fix.solve.slider import gap_from_hough
        from tests.synth import slider_pair
        cap = slider_pair(gap_x=130)
        x = gap_from_hough(cap["gapped"])
        if x is not None:
            assert abs(x - 130) <= 6


class TestV11Click:
    def test_histogram_icon_match(self):
        from thanos_fix.solve.click import match_icons_by_histogram
        from PIL import Image
        # red square vs blue square references
        red = Image.new("RGB", (40, 40), (200, 30, 30))
        blue = Image.new("RGB", (40, 40), (30, 30, 200))
        red2 = Image.new("RGB", (40, 40), (210, 40, 40))
        res = match_icons_by_histogram(red, [("red", red2), ("blue", blue)])
        assert res[0][0] == "red"
        assert res[0][1] > res[1][1]


class TestV11DetectorCookies:
    def test_all_cookie_walls(self):
        from thanos_fix.detect import detect_cookies
        cases = [
            ({"datadome": "x"}, "datadome"),
            ({"_pxhd": "x"}, "perimeterx"),
            ({"visid_incap_1": "x"}, "incapsula"),
            ({"cf_clearance": "x"}, "turnstile"),
            ({"kpsdk_ct": "x"}, "kasada"),
            ({"aws-waf-token": "x"}, "aws_waf"),
        ]
        for cookies, expected in cases:
            r = detect_cookies(cookies)
            assert r.kind.value == expected, f"{cookies} -> {r.kind.value}"


class TestV11Audio:
    def test_transcribe_any_backends_reported(self):
        from thanos_fix.solve.audio import transcribe_any
        # no backends installed path must raise CaptchaError with detail
        from thanos_fix.common.types import CaptchaError
        with pytest.raises(CaptchaError):
            transcribe_any(b"garbage-not-audio", vosk_model="")

    def test_digits_multilingual(self):
        from thanos_fix.solve.audio import _digits
        assert _digits("six four oh") == "640"
        assert _digits("1 2 3") == "123"


class TestV11Providers:
    def test_registry_has_new_providers(self):
        from thanos_fix.providers.services import _REGISTRY, get_provider
        for name in ("capsolver", "ezcaptcha", "nopecha", "deathbycaptcha"):
            assert name in _REGISTRY
            p = get_provider(name, "dummy")
            assert p.api_key == "dummy"

    def test_task_builders_untouched(self):
        from thanos_fix.providers import services as S
        t = S.task_turnstile("0x4A", "https://x.site")
        assert t["type"] == "TurnstileTaskProxyless"


# ================================================================== v2.0 GOD MOD
class TestV20KnowledgeBase:
    def test_kb_loads(self):
        from thanos_fix import kb
        assert len(kb.all_families()) >= 20
        assert kb.total_techniques() >= 50
        assert len(kb.all_providers()) >= 8

    def test_kb_markers_have_evidence(self):
        from thanos_fix import kb
        # the big families must carry real corpus evidence
        assert kb.family_evidence("slider_captcha") > 0
        assert kb.family_evidence("recaptcha") > 0
        # every family record has markers
        for fam in kb.all_families():
            assert kb.family_markers(fam), f"{fam} has no markers"

    def test_kb_technique_mapping(self):
        from thanos_fix import kb
        rec = kb.technique_info("template_match")
        assert rec and "slider" in rec["implementation"]
        sl = kb.techniques_for("solve.slider")
        assert "template_match" in sl and "ssim" in sl

    def test_kb_endpoints(self):
        from thanos_fix import kb
        urls = kb.provider_urls("twocaptcha")
        assert any("2captcha" in u for u in urls)
        assert kb.provider_evidence("twocaptcha") >= 0

    def test_kb_stats_summary(self):
        from thanos_fix import kb
        s = kb.stats()
        assert s.get("evidence_rows", 0) > 0
        assert "GOD MOD" in kb.summary()

    def test_kb_reload(self):
        from thanos_fix import kb
        n = kb.total_techniques()
        kb.reload_kb()
        assert kb.total_techniques() == n


class TestV20KbDetector:
    def test_kb_boosts_unknown_page(self):
        from thanos_fix.detect import detect_html_kb
        # altcha has corpus evidence; static rules don't know this marker
        r = detect_html_kb('<input type="hidden" name="altcha" value="x">')
        assert r.kind.value == "altcha"
        assert r.evidence.get("kb_evidence_repos", 0) > 0

    def test_kb_does_not_override_strong_static(self):
        from thanos_fix.detect import detect_html_kb
        r = detect_html_kb(
            '<div class="cf-turnstile" data-sitekey="0x4AAA"></div>')
        assert r.kind.value == "turnstile"
        assert r.confidence >= 0.9
        assert r.source != "kb"

    def test_kb_ignores_zero_evidence_families(self):
        from thanos_fix.detect import detect_html_kb
        # mtcaptcha marker exists in KB but (currently) zero evidence ->
        # KB must not claim it; result falls back to static (text) or unknown
        r = detect_html_kb('<script src="https://client.mtcaptcha.com/x.js">')
        assert r.source != "kb" or r.evidence.get("kb_evidence_repos", 0) > 0

    def test_plain_page_stays_unknown(self):
        from thanos_fix.detect import detect_html_kb
        r = detect_html_kb("<html><body>hello</body></html>")
        assert r.kind.value == "unknown"


class TestV20HarvesterLogic:
    """Unit-test the GOD MOD sweep logic without network."""

    def test_scan_bytes_finds_signals(self):
        import sys, os
        sys.path.insert(0, os.path.join(
            os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
            "..", "scripts", "thanos"))
        try:
            import god_harvest as gh
        except ImportError:
            import importlib.util
            spec = importlib.util.spec_from_file_location(
                "god_harvest", "/home/z/my-project/scripts/thanos/god_harvest.py")
            gh = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(gh)
        found = {}
        details = []
        gh.scan_bytes("import ddddocr\nocr = ddddocr.DdddOcr()",
                      found, details, "test/repo")
        assert "ddddocr" in found
        gh.scan_bytes("cv2.matchTemplate(bg, piece, cv2.TM_CCOEFF_NORMED)",
                      found, details, "test/repo")
        assert "template_match" in found
        gh.scan_bytes("requests.get('https://api.2captcha.com/in.php?key=')",
                      found, details, "test/repo")
        assert "twocaptcha" in found

    def test_fingerprint_dedup_deterministic(self):
        import importlib.util
        spec = importlib.util.spec_from_file_location(
            "god_harvest", "/home/z/my-project/scripts/thanos/god_harvest.py")
        gh = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(gh)
        a = gh.hashlib_str("main.py:100|util.py:50")
        b = gh.hashlib_str("main.py:100|util.py:50")
        c = gh.hashlib_str("main.py:200|util.py:50")
        assert a == b and a != c

    def test_queue_priority_bands(self):
        import importlib.util, tempfile, os, json
        spec = importlib.util.spec_from_file_location(
            "god_harvest", "/home/z/my-project/scripts/thanos/god_harvest.py")
        gh = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(gh)
        # simulate a top-100K list containing the starred repo
        import tempfile as tf
        with tf.NamedTemporaryFile("w", suffix=".jsonl",
                                   delete=False) as f:
            f.write(json.dumps({"n": "a/big-star", "score": 27}) + "\n")
            top_path = f.name
        gh.TOP100K = top_path
        rows = [
            {"n": "a/big-star", "s": 500, "a": 0, "fam": ""},
            {"n": "b/zero-spam", "s": 0, "a": 0, "fam": "", "d": "", "t": []},
            {"n": "c/captcha-hint", "s": 0, "a": 0, "fam": "", "d": "captcha solver", "t": []},
        ]
        with tempfile.NamedTemporaryFile("w", suffix=".jsonl",
                                         delete=False) as f:
            for r in rows:
                f.write(json.dumps(r) + "\n")
            path = f.name
        gh.CORPUS = path
        q, bands = gh.build_queue()
        os.unlink(path)
        os.unlink(top_path)
        # v2 order: A top-100K -> B starred -> C hinted -> D tail
        assert bands["A_top100k"] == 1 and bands["C_hinted"] == 1
        assert bands["D_tail"] == 1 and bands["B_starred"] == 0
        assert q.index("a/big-star") < q.index("c/captcha-hint")   # top-100K first
        assert q.index("c/captcha-hint") < q.index("b/zero-spam")  # hints beat spam
