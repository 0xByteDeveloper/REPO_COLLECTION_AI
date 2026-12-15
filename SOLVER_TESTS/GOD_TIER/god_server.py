#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GOD_MERGE — birleşik çözücü sunucusu (8765).

İki projeyi tek çatıda birleştirir:

  GOD_TIER (0xByteDeveloper/REPO_COLLECTION_AI/SOLVER_TESTS/GOD_TIER)
    → görüntü-captcha motoru: GeneralEngine (ddddocr varyant bankası +
      Levenshtein uzlaşması, v3 raporuna göre kör sette %80,8) ve
      SpecialistEngine (CRNN, aynı üreteçte %97+)
  recaptcha-merge (7 açık kaynak çözücünün birleşimi)
    → reCAPTCHA v2 SES çözücü: 4 STT motorlu fallback zinciri
      (google → faster_whisper → openai_whisper → vosk)

Arayüz (recaptcha-merge'in tasarımı korunarak genişletildi):
    http://127.0.0.1:8765/          → kontrol paneli (durum/motorlar/loqlar)
    ws://127.0.0.1:8765/ws/ext      → Chrome eklentisi otomatik bağlanır

Eklenti protokolü (JSON; ses + görüntü):
    eklenti → sunucu
      {"type":"hello",...}
      {"type":"audio_b64","mp3_b64":"...","language":"en"}     # ses
      {"type":"image_b64","png_b64":"...","engine":"general"}  # görüntü
    sunucu → eklenti
      {"type":"hello_ack","engines":{...},"version":"1.1"}
      {"type":"transcript","text":...}                          # ses sonucu
      {"type":"image_solution","pred":"zv9ci","engine":"general",
       "ms":37}                                                 # görüntü sonucu
      {"type":"error","detail":...,"stage":...}

HTTP API:
    GET  /health       → durum
    POST /solve        → {"mp3_b64"}          ses transkripti
    POST /solve_image  → {"png_b64","engine"} görüntü tahmini
    POST /solve_page   → {"url","proxy"}      reCAPTCHA otonom sürüş (ses)
"""

from __future__ import annotations

import base64
import io
import json
import logging
import os
import sys
import threading
import time
from datetime import datetime

from flask import Flask, jsonify, request

try:
    from flask_sock import Sock
    HAVE_FLASK_SOCK = True
except ImportError:
    HAVE_FLASK_SOCK = False

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

# GOD_TIER motorları: ROOT = god_merge → captcha_test/{results,models}
GT_ROOT = HERE
os.environ.setdefault("GOD_WEIGHTS", os.path.join(
    GT_ROOT, "captcha_test", "results", "god_weights_v3.json"))
sys.path.insert(0, os.path.join(HERE, "scripts"))

import numpy as np  # noqa: E402
from PIL import Image  # noqa: E402

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s %(levelname)s [%(name)s] %(message)s")
log = logging.getLogger("god_server")

app = Flask(__name__, static_folder=None)

STATE = {
    "started": datetime.now().isoformat(timespec="seconds"),
    "ext_connected": False,
    "audio_solves": 0,
    "image_solves": 0,
    "last_transcript": None,
    "last_pred": None,
    "last_engine": None,
}
STATE_LOCK = threading.Lock()

STT_INFO = [
    ("google", "recognize_google — sarperavci motoru"),
    ("faster_whisper", "faster-whisper tiny — saifyxpro motoru"),
    ("openai_whisper", "openai-whisper tiny — yfe404 motoru"),
    ("vosk", "vosk small-en-us — RektCaptcha motoru"),
]
IMG_INFO = [
    ("general", "GOD v3 genel motor — ddddocr + 3 varyant + uzlaşma "
                "(kör sette %80,8; hiçbir hedef verisiyle eğitilmemiş)"),
    ("specialist", "GOD v3 uzman CRNN — dağılım-içi (kör sette %97,8; "
                   "yalnızca eğitim üretecinde geçerli)"),
]

_god_engines = {}


def get_engine(name: str):
    """GOD motorlarını tek kez yükler (ddddocr onnx ~1 sn, CRNN ~4 sn)."""
    if name not in _god_engines:
        import god_solver_v3 as g3
        _god_engines[name] = g3.make_engine(name)
    return _god_engines[name]


# ------------------------------------------------------------------ ses

def _solve_audio(mp3_b64: str, engine: str | None, language: str) -> dict:
    import stt_engines
    t0 = time.time()
    data = base64.b64decode(mp3_b64)
    if not data or not (data[:3] == b"ID3" or data[0] == 0xFF):
        raise ValueError("MP3 imzası yok (ID3/frame sync bulunamadı)")
    import tempfile
    fd, path = tempfile.mkstemp(suffix=".mp3", prefix="gm_")
    with os.fdopen(fd, "wb") as f:
        f.write(data)
    try:
        r = stt_engines.transcribe(path, engine=engine, language=language)
        with STATE_LOCK:
            STATE["audio_solves"] += 1
            STATE["last_transcript"] = r["normalized"]
        return {"type": "transcript", "text": r["text"],
                "normalized": r["normalized"], "engine": r["engine"],
                "attempts": r["attempts"],
                "elapsed_ms": int((time.time() - t0) * 1000)}
    finally:
        try:
            os.remove(path)
        except OSError:
            pass


# ------------------------------------------------------------------ görüntü

def _solve_image(png_b64: str, engine: str = "general") -> dict:
    t0 = time.time()
    data = base64.b64decode(png_b64)
    if not data:
        raise ValueError("boş png")
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("PNG imzası yok — görüntüyü canvas/b64 ile yolla")
    img = Image.open(io.BytesIO(data)).convert("L")
    gray = np.asarray(img)
    eng = get_engine(engine)
    pred = eng.solve(gray)
    ms = int((time.time() - t0) * 1000)
    with STATE_LOCK:
        STATE["image_solves"] += 1
        STATE["last_pred"] = pred
        STATE["last_engine"] = engine
    return {"type": "image_solution", "pred": pred, "engine": engine,
            "ms": ms, "size": list(img.size)}


# ------------------------------------------------------------------ HTTP

@app.get("/health")
def health():
    return jsonify({
        "ok": True,
        "url": "http://127.0.0.1:8765/",
        "ws_ext": "ws://127.0.0.1:8765/ws/ext",
        "ext_connected": STATE["ext_connected"],
        "audio_engines": [n for n, _ in STT_INFO],
        "image_engines": [n for n, _ in IMG_INFO],
        "audio_solves": STATE["audio_solves"],
        "image_solves": STATE["image_solves"],
    })


@app.post("/solve")
def solve_http():
    body = request.get_json(silent=True) or {}
    if not body.get("mp3_b64"):
        return jsonify({"type": "error", "detail": "mp3_b64 gerekli"}), 400
    try:
        return jsonify(_solve_audio(body["mp3_b64"], body.get("engine"),
                                    body.get("language", "en")))
    except Exception as e:
        log.exception("solve hatası")
        return jsonify({"type": "error", "detail": f"{type(e).__name__}: {e}",
                        "stage": "transcribe"}), 500


@app.post("/solve_image")
def solve_image_http():
    body = request.get_json(silent=True) or {}
    if not body.get("png_b64"):
        return jsonify({"type": "error", "detail": "png_b64 gerekli"}), 400
    try:
        return jsonify(_solve_image(body["png_b64"],
                                    body.get("engine", "general")))
    except Exception as e:
        log.exception("solve_image hatası")
        return jsonify({"type": "error", "detail": f"{type(e).__name__}: {e}",
                        "stage": "solve_image"}), 500


@app.post("/solve_page")
def solve_page():
    """reCAPTCHA otonom sürüş (recaptcha-merge'in local_solver'ı)."""
    body = request.get_json(silent=True) or {}
    url = body.get("url")
    if not url:
        return jsonify({"type": "error", "detail": "url gerekli"}), 400
    try:
        from local_solver import LocalSolver  # god_merge içinden (HERE sys.path'te)
        result = LocalSolver().solve(
            url, engine=body.get("engine"),
            language=body.get("language", "en"),
            proxy=body.get("proxy"))
        return jsonify(result)
    except Exception as e:
        log.exception("solve_page hatası")
        return jsonify({"type": "error", "detail": f"{type(e).__name__}: {e}",
                        "stage": "solve_page"}), 500


# ------------------------------------------------------------------ WS

if HAVE_FLASK_SOCK:
    sock = Sock(app)

    @sock.route("/ws/ext")
    def ws_ext(ws):
        with STATE_LOCK:
            STATE["ext_connected"] = True
        log.info("eklenti bağlandı (/ws/ext)")
        try:
            while True:
                raw = ws.receive()
                if raw is None:
                    break
                try:
                    msg = json.loads(raw)
                except (TypeError, ValueError):
                    ws.send(json.dumps({"type": "error",
                                        "detail": "JSON değil",
                                        "stage": "parse"}))
                    continue
                mtype = msg.get("type")
                if mtype == "hello":
                    ws.send(json.dumps({
                        "type": "hello_ack", "version": "1.1",
                        "engines": {
                            "audio": [n for n, _ in STT_INFO],
                            "image": [n for n, _ in IMG_INFO],
                        }}))
                elif mtype == "audio_b64":
                    try:
                        ws.send(json.dumps(_solve_audio(
                            msg.get("mp3_b64", ""), msg.get("engine"),
                            msg.get("language", "en"))))
                    except Exception as e:
                        ws.send(json.dumps({
                            "type": "error",
                            "detail": f"{type(e).__name__}: {e}",
                            "stage": "transcribe"}))
                elif mtype == "image_b64":
                    try:
                        ws.send(json.dumps(_solve_image(
                            msg.get("png_b64", ""),
                            msg.get("engine", "general"))))
                    except Exception as e:
                        ws.send(json.dumps({
                            "type": "error",
                            "detail": f"{type(e).__name__}: {e}",
                            "stage": "solve_image"}))
                elif mtype == "ping":
                    ws.send(json.dumps({"type": "pong", "t": msg.get("t")}))
                else:
                    ws.send(json.dumps({
                        "type": "error",
                        "detail": f"bilinmeyen tip: {mtype}",
                        "stage": "protocol"}))
        finally:
            with STATE_LOCK:
                STATE["ext_connected"] = False
            log.info("eklenti ayrıldı")
else:
    log.warning("flask-sock yok — ws endpoint pasif")


# ------------------------------------------------------------------ panel

@app.get("/")
def panel():
    stt_rows = "\n".join(
        f"<tr><td><code>{n}</code></td><td>{d}</td></tr>"
        for n, d in STT_INFO)
    img_rows = "\n".join(
        f"<tr><td><code>{n}</code></td><td>{d}</td></tr>"
        for n, d in IMG_INFO)
    return f"""<!doctype html>
<html lang="tr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>GOD_MERGE panel</title><style>
body{{font-family:system-ui,sans-serif;max-width:760px;margin:2rem auto;padding:0 1rem;color:#222}}
table{{border-collapse:collapse;width:100%;margin:1rem 0}}
td,th{{border:1px solid #ddd;padding:.5rem .75rem;text-align:left;font-size:.95rem}}
code{{background:#f4f4f4;padding:.1rem .3rem;border-radius:4px}}
.badge{{display:inline-block;padding:.15rem .6rem;border-radius:99px;background:#e8f5e9;color:#1b5e20}}
.off{{background:#fbe9e7;color:#b71c1c}}
h2{{margin-top:2rem}}
</style></head><body>
<h1>GOD_MERGE <small style="font-weight:400;font-size:.6em">— GOD_TIER × recaptcha-merge</small></h1>
<p>Görüntü-captcha motoru (GOD v3) + reCAPTCHA v2 ses çözücü (4 STT) tek
sunucuda. Eklenti: <code>ws://127.0.0.1:8765/ws/ext</code></p>
<h2>Durum</h2>
<ul>
<li>Eklenti: <span class="badge {'off' if not STATE['ext_connected'] else ''}">{'bağlı' if STATE['ext_connected'] else 'bekliyor'}</span></li>
<li>Ses çözümü: {STATE['audio_solves']} · Görüntü çözümü: {STATE['image_solves']}</li>
<li>Son transkript: {STATE['last_transcript'] or '—'}</li>
<li>Son görüntü tahmini: <b>{STATE['last_pred'] or '—'}</b> ({STATE['last_engine'] or '—'})</li>
</ul>
<h2>Görüntü motorları</h2>
<table><tr><th>Motor</th><th>Not</th></tr>{img_rows}</table>
<h2>Ses motorları (fallback sırasıyla)</h2>
<table><tr><th>Motor</th><th>Kaynak</th></tr>{stt_rows}</table>
<p><a href="/health">/health</a> · <code>POST /solve</code> ·
<code>POST /solve_image</code> · <code>POST /solve_page</code></p>
</body></html>"""


def main():
    port = int(os.environ.get("PORT", "8765"))
    log.info("panel: http://127.0.0.1:%d/  |  eklenti ws: ws://127.0.0.1:%d/ws/ext",
             port, port)
    try:
        import stt_engines
        stt_engines.install_vosk_model()
    except Exception as e:
        log.warning("vosk model önyüklenemedi: %s", e)
    # GOD motorlarını önden ısıt (ilk isteğe 1-4 sn yük bindirmesin)
    try:
        t0 = time.time()
        get_engine("general")
        log.info("GOD general motor hazır (%.1f sn)", time.time() - t0)
    except Exception as e:
        log.warning("GOD general motor önyüklemesi başarısız: %s", e)
    app.run(host="127.0.0.1", port=port, threaded=True)


if __name__ == "__main__":
    main()
