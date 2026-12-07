"""reCAPTCHA audio solver (ecthros/uncaptcha2 + sarperavci technique).

Google's audio challenge speaks digits; SpeechRecognition + Google's free
speech API transcribes them at ~85-91% accuracy historically. The corpus
shows three transcription backends: Google Web Speech (free), IBM Watson
(keyed), offline PocketSphinx. We try them in order.
"""
from __future__ import annotations

import io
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
