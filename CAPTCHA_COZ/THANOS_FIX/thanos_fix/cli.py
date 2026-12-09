#!/usr/bin/env python3
"""THANOS_FIX command line — the gauntlet in your shell.

  thanos detect  --html file.html | --image captcha.png
  thanos solve    --image captcha.png [--kind text|math|slider|rotate|click] [--prompt "点击：猫 树"]
  thanos slider   --bg bg.png --piece piece.png [--trajectory]
  thanos rotate   --image captcha.png
  thanos pow      --json '{"challenge_input":"...","checksum":"...","difficulty":"17"}'
  thanos altcha   --challenge <base64>
  thanos audio    --file challenge.wav
  thanos serve    [--port 8666]
"""
from __future__ import annotations

import argparse
import asyncio
import json
import sys
from typing import Optional


def _read(path: str) -> bytes:
    with open(path, "rb") as f:
        return f.read()


def cmd_detect(args) -> int:
    from thanos_fix.detect import detect_html, detect_image
    from thanos_fix.common.types import DetectResult
    r: Optional[DetectResult] = None
    if args.html:
        r = detect_html(_read(args.html).decode("utf-8", "replace"))
    elif args.image:
        r = detect_image(_read(args.image))
    if r is None or not r:
        print(json.dumps({"kind": "unknown", "confidence": 0}))
        return 1
    print(json.dumps({"kind": r.kind.value, "confidence": r.confidence,
                      "evidence": r.evidence}, ensure_ascii=False, indent=2))
    return 0


def cmd_solve(args) -> int:
    from thanos_fix import solve as gauntlet_solve
    from thanos_fix.common.types import CaptchaKind
    kind = CaptchaKind(args.kind) if args.kind else None
    r = gauntlet_solve(image=_read(args.image), kind=kind, prompt=args.prompt)
    out = {"ok": r.ok, "kind": r.kind.value, "solver": r.solver,
           "elapsed_s": round(r.elapsed_s, 3)}
    if r.ok:
        s = r.solution
        out.update({"text": s.text, "distance": s.distance,
                    "angle": s.angle, "points": s.points})
    else:
        out["error"] = r.error
    print(json.dumps(out, ensure_ascii=False, indent=2))
    return 0 if r.ok else 2


def cmd_slider(args) -> int:
    from thanos_fix.solve import slide_match, bezier_drag, timing_profile
    dist, conf = slide_match(_read(args.bg), _read(args.piece))
    out = {"distance": dist, "confidence": round(conf, 4)}
    if args.trajectory:
        # corpus-mined strategies (v2.2)
        out["trajectory"] = bezier_drag(dist)
        out["timing"] = timing_profile(1000, max(14, int(dist / 9)) if dist > 0 else 0)
    print(json.dumps(out))
    return 0


def cmd_rotate(args) -> int:
    from thanos_fix.solve import solve_rotation
    ang, score = solve_rotation(_read(args.image))
    print(json.dumps({"angle": round(ang, 1), "score": round(score, 4)}))
    return 0


def cmd_pow(args) -> int:
    from thanos_fix import solve as gauntlet_solve
    challenge = json.loads(args.json if args.json else _read(args.file).decode())
    r = gauntlet_solve(challenge=challenge)
    out = {"ok": r.ok, "kind": r.kind.value}
    if r.ok:
        out["solution"] = r.solution.extra or {"nonce": r.solution.nonce}
    else:
        out["error"] = r.error
    print(json.dumps(out, indent=2))
    return 0 if r.ok else 2


def cmd_altcha(args) -> int:
    from thanos_fix.solve.pow_solver import solve_altcha_challenge
    ch = args.challenge or _read(args.file).decode().strip()
    print(json.dumps(solve_altcha_challenge(ch), indent=2))
    return 0


def cmd_audio(args) -> int:
    from thanos_fix import solve as gauntlet_solve
    r = gauntlet_solve(audio=_read(args.file))
    out = {"ok": r.ok, "text": r.solution.text}
    if not r.ok:
        out["error"] = r.error
    print(json.dumps(out))
    return 0 if r.ok else 2


def cmd_serve(args) -> int:
    import uvicorn
    from thanos_fix.server import app
    uvicorn.run(app.app, host=args.host, port=args.port)
    return 0


def cmd_turnstile(args) -> int:
    from thanos_fix.solve import ThanosFix
    from thanos_fix.common.types import CaptchaKind
    engine = ThanosFix(headless=not args.show)
    r = engine.solve_widget(CaptchaKind.TURNSTILE, args.sitekey, args.url)
    out = {"ok": r.ok, "solver": r.solver}
    if r.ok:
        out["token"] = r.solution.token
    else:
        out["error"] = r.error
    print(json.dumps(out, indent=2))
    return 0 if r.ok else 2


def cmd_kb(args) -> int:
    """GOD MOD SSS knowledge base inspector."""
    from thanos_fix import kb as kbmod
    if args.family:
        rec = kbmod._MARKERS.get(args.family)
        if not rec:
            print(f"unknown family: {args.family}")
            return 1
        print(json.dumps({"family": args.family, **rec},
                         ensure_ascii=False, indent=2))
        return 0
    if args.technique:
        rec = kbmod.technique_info(args.technique)
        if not rec:
            print(f"unknown technique: {args.technique}")
            return 1
        print(json.dumps({"signal": args.technique, **rec},
                         ensure_ascii=False, indent=2))
        return 0
    print(kbmod.summary())
    print("\ntop families by corpus evidence:")
    for fam, marks, ev in kbmod.evidence_ranked_markers()[:args.top]:
        if ev > 0:
            print(f"  {fam:<22} {ev:>5} repos   markers: {', '.join(marks[:3])}")
    sw = kbmod.sweep_progress()
    if sw:
        print(f"\nsweep: {sw.get('events_total', 0)} repos streamed, "
              f"{sw.get('stat', {}).get('signals', 0)} signals")
    return 0


def main(argv=None) -> int:
    p = argparse.ArgumentParser(
        prog="thanos", description="THANOS_FIX — universal captcha solver "
        "(distilled from 1,008,272 repos)")
    sub = p.add_subparsers(dest="cmd", required=True)

    d = sub.add_parser("detect", help="detect captcha family")
    d.add_argument("--html")
    d.add_argument("--image")
    d.set_defaults(fn=cmd_detect)

    s = sub.add_parser("solve", help="solve an image captcha")
    s.add_argument("--image", required=True)
    s.add_argument("--kind", choices=[k.value for k in __import__(
        "thanos_fix.common.types", fromlist=["CaptchaKind"]).CaptchaKind])
    s.add_argument("--prompt", default="")
    s.set_defaults(fn=cmd_solve)

    sl = sub.add_parser("slider", help="slider/jigsaw gap")
    sl.add_argument("--bg", required=True)
    sl.add_argument("--piece", required=True)
    sl.add_argument("--trajectory", action="store_true")
    sl.set_defaults(fn=cmd_slider)

    ro = sub.add_parser("rotate", help="rotation captcha")
    ro.add_argument("--image", required=True)
    ro.set_defaults(fn=cmd_rotate)

    pw = sub.add_parser("pow", help="AWS WAF / generic PoW")
    pw.add_argument("--json")
    pw.add_argument("--file")
    pw.set_defaults(fn=cmd_pow)

    al = sub.add_parser("altcha", help="ALTCHA hashcash challenge")
    al.add_argument("--challenge")
    al.add_argument("--file")
    al.set_defaults(fn=cmd_altcha)

    au = sub.add_parser("audio", help="audio captcha -> digits")
    au.add_argument("--file", required=True)
    au.set_defaults(fn=cmd_audio)

    t = sub.add_parser("turnstile", help="Cloudflare turnstile via stealth browser")
    t.add_argument("--sitekey", required=True)
    t.add_argument("--url", default="https://example.com/")
    t.add_argument("--show", action="store_true", help="headed mode")
    t.set_defaults(fn=cmd_turnstile)

    sv = sub.add_parser("serve", help="run HTTP API server")
    sv.add_argument("--host", default="0.0.0.0")
    sv.add_argument("--port", type=int, default=8666)
    sv.set_defaults(fn=cmd_serve)

    kb = sub.add_parser("kb", help="GOD MOD knowledge base: stats, families, techniques")
    kb.add_argument("--family", help="show markers + evidence for one family")
    kb.add_argument("--technique", help="show KB record for one technique signal")
    kb.add_argument("--top", type=int, default=10, help="top families by evidence")
    kb.set_defaults(fn=cmd_kb)

    args = p.parse_args(argv)
    return args.fn(args)


if __name__ == "__main__":
    sys.exit(main())
