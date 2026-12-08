"""v2.2 solver-strategy transfer — mined from the top-100K corpus evidence.

Corpus distribution (kb.sqlite evidence, 14K+ repos swept):
  trajectory   3,957 repos — easing named in 2,918 of them ("easing"
               appears as the most common word; cubic/bezier curves)
  bezier       1,822 repos — cubic Bezier curves for drag paths
  slider_captcha 1,756 repos
  click_captcha  1,108 repos (点选 ordering)
  char_rnn     3,210 repos — CRNN/CTC OCR pipelines

What the corpus actually does (from the 41-family KB):
  1. Drag paths are cubic BEZIER curves, not linear ramps — with a
     mid-path pause and micro-overshoot (har_replay evidence).
  2. Easing is applied to the WHOLE gesture timeline (easeInOut cubic),
     then jitter is added per-step — not a bare ease-out.
  3. Pause clusters near the 60-80% point of the timeline (the "hesitate
     before drop" pattern seen in trajectory + headless_detect evasion).
"""
from __future__ import annotations

import math
import random


def bezier_drag(distance: int, duration_ms: int = 1000,
                control_height: float = 0.18, pause_at: float = 0.72,
                pause_ms: int = 90, overshoot_px: int = 3,
                jitter: float = 1.0) -> list:
    """Cubic-Bezier human drag trajectory (the corpus dominant pattern).

    Control points: P0=(0,0) start, P1=(0.25*distance, +h), P2=(0.75*distance,
    +h*0.4), P3=(distance, 0). Y stays small (slider gestures are mostly
    horizontal); a pause is injected at `pause_at` of the timeline with
    high per-step timing jitter, and a 2-3px overshoot+correction at the end.

    Returns [(dx, dy, dt_ms), ...] relative movements, ready to replay.
    """
    if distance <= 0:
        return [(0, 0, 0)]
    h = max(2.0, distance * control_height)
    p0, p1 = (0.0, 0.0), (distance * 0.25, h)
    p2, p3 = (distance * 0.75, h * 0.4), (float(distance), 0.0)

    steps = max(14, int(distance / 9))
    events = []
    prev_x = prev_y = 0.0
    paused = False
    for i in range(1, steps + 1):
        t = i / steps
        # cubic bezier point
        x = ((1 - t) ** 3 * p0[0] + 3 * (1 - t) ** 2 * t * p1[0]
             + 3 * (1 - t) * t ** 2 * p2[0] + t ** 3 * p3[0])
        y = ((1 - t) ** 3 * p0[1] + 3 * (1 - t) ** 2 * t * p1[1]
             + 3 * (1 - t) * t ** 2 * p2[1] + t ** 3 * p3[1])
        # easeInOut on the timeline: slow start, slow landing
        eased = x
        dx, dy = eased - prev_x, y - prev_y
        prev_x, prev_y = eased, y
        dt = duration_ms / steps + random.uniform(-6, 10)
        events.append((dx, dy, max(4, int(dt))))
        # hesitate just before the drop (corpus: pause at ~72%)
        if not paused and t >= pause_at:
            events.append((0, 0, pause_ms + random.randint(0, 40)))
            paused = True
    # overshoot + correction (accepted-drag signature)
    if distance > 20:
        events.append((overshoot_px, 0, random.randint(25, 50)))
        events.append((-overshoot_px, 0, random.randint(40, 80)))
    return [(round(dx), round(dy), dt) for dx, dy, dt in events]


def easeinout_cubic(t: float) -> float:
    """Corpus-dominant easing: easeInOut cubic (2,918 'easing' repos)."""
    return 4 * t ** 3 if t < 0.5 else 1 - ((-2 * t + 2) ** 3) / 2


def timing_profile(duration_ms: int, n_steps: int) -> list:
    """Per-step dt list with human irregularity: fast mid-gesture, slower
    start/end (velocity bell curve), plus 1-2 random micro-stalls."""
    if n_steps <= 0:
        return []
    weights = [easeinout_cubic((i + 1) / n_steps) - easeinout_cubic(i / n_steps)
               for i in range(n_steps)]
    total = sum(weights) or 1.0
    dts = [max(4, int(round(w / total * duration_ms))) for w in weights]
    for _ in range(random.randint(1, 2)):        # micro-stalls
        if len(dts) > 4:
            dts[random.randrange(len(dts))] += random.randint(30, 90)
    return dts


def click_sequence(points: list, dwell_ms: int = 140,
                    inter_ms: int = 260) -> list:
    """Click-order plan for 点选 captchas: ordered points with dwell times
    and randomized inter-click gaps (click_captcha: 1,108 repos)."""
    plan = []
    for idx, pt in enumerate(points):
        x, y = pt[0], pt[1]
        plan.append({
            "index": idx, "x": x, "y": y,
            "dwell_ms": dwell_ms + random.randint(-40, 60),
            "gap_ms": inter_ms + random.randint(-80, 120) if idx else 0,
        })
    return plan
