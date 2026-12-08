"""End-to-end examples for THANOS_FIX.

Run any snippet:  python examples/quickstart.py
"""
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from thanos_fix import solve                                   # noqa: E402
from thanos_fix.detect import detect_html, detect_response     # noqa: E402
from thanos_fix.solve import (                                 # noqa: E402
    slide_match, human_trajectory, solve_rotation, ThanosFix)


def example_detect():
    html = ('<script src="https://challenges.cloudflare.com/turnstile/v0/api.js">'
            '</script><div class="cf-turnstile" data-sitekey="0x4AAAAAAA"></div>')
    r = detect_html(html)
    print(f"[detect] {r.kind.value} (conf {r.confidence}) sitekey={r.evidence.get('sitekey')}")

    r = detect_response(403, {"server": "cloudflare", "cf-ray": "x"},
                        "<title>Just a moment...</title>")
    print(f"[detect] {r.kind.value} via response headers")


def example_text_ocr():
    from tests.synth import text_captcha
    img = text_captcha("k7Rp2", noise=40, seed=1)
    r = solve(image=img)
    print(f"[ocr]   text={r.solution.text!r} solver={r.solver} in {r.elapsed_s:.3f}s")


def example_math():
    from tests.synth import math_captcha
    img = math_captcha(12, 4, "+", seed=3)
    r = solve(image=img, kind="math")
    print(f"[math]  {r.solution.text} solver={r.solver}")


def example_slider():
    from tests.synth import slider_captcha
    cap = slider_captcha(gap_x=143)
    dist, conf = slide_match(cap["bg"], cap["piece"])
    print(f"[slider] distance={dist}px conf={conf:.3f}")
    traj = human_trajectory(dist)
    print(f"[slider] trajectory: {len(traj)} steps, total dx={sum(t[0] for t in traj)}")


def example_rotate():
    from tests.synth import rotate_captcha
    cap = rotate_captcha(angle_deg=50.0)
    ang, score = solve_rotation(cap["image"], )
    print(f"[rotate] fix_angle={ang} score={score:.3f}")


def example_pow():
    from tests.synth import aws_waf_pow, altcha_challenge
    ch = aws_waf_pow(difficulty=10)
    r = solve(challenge=ch)
    print(f"[pow]   ok={r.ok} nonce payload keys={list((r.solution.extra or {}).keys())}")
    al = altcha_challenge()
    r2 = solve(challenge={"challenge": al["b64"], "salt": ""})
    print(f"[pow]   altcha number={r2.solution.nonce} (truth {al['truth']})")


def example_engine():
    engine = ThanosFix()
    from tests.synth import slider_captcha
    cap = slider_captcha(gap_x=200, seed=9)
    r = engine.solve_image((cap["bg"], cap["piece"]))
    print(f"[gauntlet] slider ok={r.ok} distance={r.solution.distance}")


if __name__ == "__main__":
    example_detect()
    example_text_ocr()
    example_math()
    example_slider()
    example_rotate()
    example_pow()
    example_engine()
    print("\nAll examples ran. Snap.")
