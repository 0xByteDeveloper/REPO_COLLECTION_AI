"""FastAPI microservice — run THANOS_FIX as an HTTP endpoint.

POST /detect   {image_b64 | html}          -> kind + confidence
POST /solve    {image_b64, kind?, prompt?} -> solution
POST /slider   {bg_b64, piece_b64}         -> distance + trajectory
POST /rotate   {image_b64}                 -> angle
POST /click    {image_b64, prompt}         -> points
POST /pow      {challenge}                 -> nonce/payload
POST /audio    {audio_b64}                 -> digits
"""
from __future__ import annotations

import base64
from typing import Optional

from fastapi import FastAPI
from pydantic import BaseModel

from ..common.types import CaptchaKind
from ..detect import detect_html, detect_image
from ..solve import (ThanosFix, solve_click, solve_rotation, slide_match,
                     human_trajectory, bezier_drag, timing_profile)
from ..solve import pow_solver
from ..common.logging import get_logger

log = get_logger("server")
app = FastAPI(title="THANOS_FIX", version="1.0.0",
              description="Universal captcha detection & solving — "
                          "built from 1,008,272 analyzed repos")
_engine = ThanosFix()


class DetectBody(BaseModel):
    image_b64: Optional[str] = None
    html: Optional[str] = None


class SolveBody(BaseModel):
    image_b64: str
    kind: Optional[str] = None
    prompt: str = ""


class SliderBody(BaseModel):
    bg_b64: str
    piece_b64: str
    trajectory: bool = False


class RotateBody(BaseModel):
    image_b64: str


class ClickBody(BaseModel):
    image_b64: str
    prompt: str = ""


class PowBody(BaseModel):
    challenge: dict


class AudioBody(BaseModel):
    audio_b64: str


def _b64(data: str) -> bytes:
    if "," in data[:64] and data[:64].startswith("data:"):
        data = data.split(",", 1)[1]
    return base64.b64decode(data)


@app.get("/health")
def health():
    return {"status": "snap", "corpus": "1,008,272"}


@app.post("/detect")
def detect_route(body: DetectBody):
    if body.html:
        r = detect_html(body.html)
        return {"kind": r.kind.value, "confidence": r.confidence,
                "evidence": r.evidence}
    if body.image_b64:
        r = detect_image(_b64(body.image_b64))
        return {"kind": r.kind.value, "confidence": r.confidence,
                "evidence": r.evidence}
    return {"kind": "unknown", "confidence": 0}


@app.post("/solve")
def solve_route(body: SolveBody):
    kind = CaptchaKind(body.kind) if body.kind else None
    r = _engine.solve_image(_b64(body.image_b64), kind=kind,
                            prompt=body.prompt)
    return {"ok": r.ok, "kind": r.kind.value, "solver": r.solver,
            "elapsed_s": round(r.elapsed_s, 3), "error": r.error,
            "text": r.solution.text, "distance": r.solution.distance,
            "angle": r.solution.angle, "points": r.solution.points}


@app.post("/slider")
def slider_route(body: SliderBody):
    dist, conf = slide_match(_b64(body.bg_b64), _b64(body.piece_b64))
    out = {"distance": dist, "confidence": round(conf, 4)}
    if body.trajectory:
        # corpus-mined strategies (v2.2): bezier path + human timing
        out["trajectory"] = bezier_drag(dist)
        out["timing"] = timing_profile(
            1000, max(14, int(dist / 9)) if dist > 0 else 0)
    return out


@app.post("/rotate")
def rotate_route(body: RotateBody):
    ang, score = solve_rotation(_b64(body.image_b64))
    return {"angle": round(ang, 1), "score": round(score, 4)}


@app.post("/click")
def click_route(body: ClickBody):
    pts = solve_click(_b64(body.image_b64), prompt=body.prompt)
    return {"points": pts}


@app.post("/pow")
def pow_route(body: PowBody):
    r = _engine.solve_pow(body.challenge)
    return {"ok": r.ok, "solution": r.solution.extra or
            {"nonce": r.solution.nonce}, "error": r.error}


@app.post("/audio")
def audio_route(body: AudioBody):
    r = _engine.solve_audio(_b64(body.audio_b64))
    return {"ok": r.ok, "text": r.solution.text, "error": r.error}


def main():  # python -m thanos_fix.server
    import uvicorn
    uvicorn.run(app, host="0.0.0.0", port=8666)


if __name__ == "__main__":
    main()
