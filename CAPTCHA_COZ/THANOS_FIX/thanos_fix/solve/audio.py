"""reCAPTCHA audio solver (ecthros/uncaptcha2 + sarperavci technique).

Google's audio challenge speaks digits; SpeechRecognition + Google's free
speech API transcribes them at ~85-91% accuracy historically. The corpus
shows three transcription backends: Google Web Speech (free), IBM Watson
(keyed), offline PocketSphinx. We try them in order.
"""
from __future__ import annotations

import io
import json
import os
import re
from typing import Optional

from ..common.logging import get_logger
from ..common.types import CaptchaError

log = get_logger("audio")


def transcribe(audio_bytes: bytes, language: str = "en-US") -> str:
    """Transcribe audio challenge bytes -> digits string."""
    try:
        import speech_recognition as sr  # type: ignore
    except ImportError as exc:
        raise CaptchaError("speech_recognition required: pip install SpeechRecognition") from exc

    r = sr.Recognizer()
    with sr.AudioFile(io.BytesIO(audio_bytes)) as source:
        audio = r.record(source)

    # backend 1: Google Web Speech (uncaptcha2 queryAPI.google)
    try:
        text = r.recognize_google(audio, language=language)
        return _digits(text)
    except Exception as exc:
        log.debug("google stt failed: %s", exc)
    # backend 2: offline sphinx
    try:
        text = r.recognize_sphinx(audio)
        return _digits(text)
    except Exception as exc:
        raise CaptchaError(f"all STT backends failed: {exc}") from exc


def _digits(text: str) -> str:
    """Map spoken words to digits: 'seven two nine' -> '729'."""
    words = {"zero": "0", "one": "1", "two": "2", "three": "3", "four": "4",
             "five": "5", "six": "6", "seven": "7", "eight": "8", "nine": "9",
             "oh": "0", "niner": "9"}
    out = []
    for tok in re.split(r"[\s,.\-]+", (text or "").lower()):
        if tok in words:
            out.append(words[tok])
        elif tok.isdigit():
            out.append(tok)
    return "".join(out)


# ===========================================================================
# v1.1 — audio additions from the gap analysis (audio_download: 152 repos,
# vosk/whisper offline backends appear across the CN ecosystem)
# ===========================================================================
def download_challenge_audio(url: str, session=None, referer: str = "") -> bytes:
    """Fetch the audio challenge file with hardened headers (the corpus
    flow: grab #audio-source src -> download -> STT)."""
    import requests
    s = session or requests.Session()
    headers = {
        "Accept": "audio/webm,audio/ogg,audio/wav,audio/*;q=0.9,*/*;q=0.5",
        "Accept-Language": "en-US,en;q=0.9",
        "Referer": referer or "https://www.google.com/",
    }
    r = s.get(url, headers=headers, timeout=30)
    r.raise_for_status()
    return r.content


def _ensure_wav(audio_bytes: bytes) -> bytes:
    """Convert any browser audio (webm/ogg/mp4) to 16k mono WAV for STT
    backends, using ffmpeg when present. Passthrough if already wav."""
    if audio_bytes[:4] == b"RIFF":
        return audio_bytes
    import shutil
    import subprocess
    import tempfile
    if not shutil.which("ffmpeg"):
        raise CaptchaError("audio is not WAV and ffmpeg is missing")
    with tempfile.NamedTemporaryFile(suffix=".in", delete=False) as fin:
        fin.write(audio_bytes)
        in_path = fin.name
    out_path = in_path + ".wav"
    try:
        subprocess.run(["ffmpeg", "-y", "-i", in_path, "-ar", "16000",
                        "-ac", "1", out_path],
                       capture_output=True, timeout=30, check=True)
        with open(out_path, "rb") as f:
            return f.read()
    finally:
        for p in (in_path, out_path):
            try:
                os.unlink(p)
            except OSError:
                pass


def transcribe_vosk(audio_bytes: bytes, model_path: str) -> str:
    """Offline transcription via vosk (small models ~40MB)."""
    try:
        from vosk import KaldiRecognizer, Model  # type: ignore
        import wave
    except ImportError as exc:
        raise CaptchaError("pip install vosk") from exc
    wav = _ensure_wav(audio_bytes)
    import tempfile
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        f.write(wav)
        path = f.name
    try:
        wf = wave.open(path, "rb")
        rec = KaldiRecognizer(Model(model_path), wf.getframerate())
        while True:
            data = wf.readframes(4000)
            if not data:
                break
            rec.AcceptWaveform(data)
        text = json.loads(rec.FinalResult()).get("text", "")
        return _digits(text)
    finally:
        os.unlink(path)


def transcribe_whisper(audio_bytes: bytes, model_name: str = "base") -> str:
    """Offline transcription via openai-whisper."""
    try:
        import whisper  # type: ignore
    except ImportError as exc:
        raise CaptchaError("pip install openai-whisper") from exc
    wav = _ensure_wav(audio_bytes)
    import tempfile
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        f.write(wav)
        path = f.name
    try:
        model = whisper.load_model(model_name)
        result = model.transcribe(path, fp16=False)
        return _digits(result.get("text", ""))
    finally:
        os.unlink(path)


def transcribe_any(audio_bytes: bytes, vosk_model: str = "",
                   whisper_model: str = "base", language: str = "en-US") -> str:
    """Try every backend in order: online Google -> vosk -> whisper."""
    errors = []
    try:
        return transcribe(audio_bytes, language=language)
    except Exception as exc:
        errors.append(f"google: {exc}")
    if vosk_model:
        try:
            return transcribe_vosk(audio_bytes, vosk_model)
        except Exception as exc:
            errors.append(f"vosk: {exc}")
    try:
        return transcribe_whisper(audio_bytes, whisper_model)
    except Exception as exc:
        errors.append(f"whisper: {exc}")
    raise CaptchaError("all STT backends failed: " + "; ".join(errors))
