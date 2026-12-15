#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""recaptcha-merge — STT motorları katmanı.

7 repodan birleşik proje. Her repo kendi STT motorunu kullanıyordu;
burada 4 motor tek arayüzde toplanır ve fallback zinciri koşar:

  1. recognize_google   (sarperavci/sexfrance/thicccat'ın motoru — ücretsiz
                         Google Web Speech, anahtar gerektirmez)
  2. faster-whisper     (daoischain/saifyxpro'un motoru — yerel, CPU)
  3. openai-whisper     (yfe404'ün motoru — yerel, CPU)
  4. vosk small-en-us   (JacobLinCool/mihneamanolache'ın motoru — yerel,
                         en hafif)

Ölçülmüş davranış (test turları): motorların isabet oranı sesin
uzunluğuna/parçalı olmasına göre değişiyor; bu yüzden ilk tanıma
boş/kısa dönerse sıradaki motora düş (fallback) en verimli yol.
"""

from __future__ import annotations

import os
import re
import subprocess
import tempfile
import logging

log = logging.getLogger("stt")

MODELS_DIR = os.environ.get("RCSTT_MODELS_DIR", "/tmp/rcstt_models")
VOSK_MODEL_DIR = os.environ.get(
    "RCSTT_VOSK_MODEL", os.path.join(MODELS_DIR, "vosk-model-small-en-us-0.15"))


def normalize(text: str) -> str:
    """reCAPTCHA 2026 cümle formatı: noktalama sil, tek boşluk, lowercase.

    (daoischain'in normalize adımı — thicccat turunda doğrulandı: ham
    tanıma girildiğinde reddediliyor, normalize edilince kabul artıyor.)
    """
    text = (text or "").lower().strip()
    text = re.sub(r"[^a-z0-9\s]", "", text)
    text = re.sub(r"\s+", " ", text)
    return text.strip()


def mp3_to_wav(mp3_path: str, sample_rate: int = 16000) -> str:
    """MP3 → mono 16k WAV (ffmpeg ile — pydub'un da altında ffmpeg var,
    ama doğrudan çağrı sürüm/tip tuzaklarını bypass eder)."""
    wav_path = mp3_path.rsplit(".", 1)[0] + ".wav"
    subprocess.run(
        ["ffmpeg", "-loglevel", "error", "-y", "-i", mp3_path,
         "-acodec", "pcm_s16le", "-ar", str(sample_rate), "-ac", "1", wav_path],
        check=True, timeout=60)
    return wav_path


# ---------------------------------------------------------------- motorlar

def _stt_google(wav_path: str, language: str = "en-US") -> str:
    """sarperavci/GoogleRecaptchaBypass'ın motoru (9.7 sn'lik şampiyon hız)."""
    import speech_recognition as sr
    r = sr.Recognizer()
    with sr.AudioFile(wav_path) as source:
        audio = r.record(source)
    return r.recognize_google(audio, language=language)


def _stt_faster_whisper(wav_path: str, language: str = "en") -> str:
    """daoischain/saifyxpro'un motoru (faster-whisper tiny, int8 CPU)."""
    from faster_whisper import WhisperModel
    model = WhisperModel("tiny", device="cpu", compute_type="int8",
                         download_root=MODELS_DIR)
    segments, _ = model.transcribe(
        wav_path, beam_size=5, language=language,
        condition_on_previous_text=False)
    return " ".join(s.text.strip() for s in segments).strip()


def _stt_openai_whisper(wav_path: str, language: str = "en") -> str:
    """yfe404'ün motoru (openai-whisper tiny)."""
    import whisper
    model = whisper.load_model("tiny", download_root=MODELS_DIR)
    result = model.transcribe(
        wav_path, language=language, fp16=False,
        condition_on_previous_text=False)
    return (result.get("text") or "").strip()


def _stt_vosk(wav_path: str, language: str = "en") -> str:
    """JacobLinCool/mihneamanolache'ın motoru (vosk small en-us)."""
    import json
    import wave
    from vosk import Model, KaldiRecognizer
    if not os.path.exists(VOSK_MODEL_DIR):
        raise RuntimeError(
            f"vosk model yok: {VOSK_MODEL_DIR} "
            "(bkz. install_vosk_model() veya README)")
    wf = wave.open(wav_path, "rb")
    rec = KaldiRecognizer(Model(VOSK_MODEL_DIR), wf.getframerate())
    rec.SetWords(False)
    parts = []
    while True:
        data = wf.readframes(4000)
        if len(data) == 0:
            break
        if rec.AcceptWaveform(data):
            parts.append(json.loads(rec.Result()).get("text", ""))
    parts.append(json.loads(rec.FinalResult()).get("text", ""))
    wf.close()
    return " ".join(p for p in parts if p).strip()


ENGINES = [
    # (ad, çağrı, minimum anlamlı uzunluk — kelime sayısı alt sınırı)
    ("google", lambda w: _stt_google(w), 2),
    ("faster_whisper", lambda w: _stt_faster_whisper(w), 2),
    ("openai_whisper", lambda w: _stt_openai_whisper(w), 2),
    ("vosk", lambda w: _stt_vosk(w), 1),
]


def install_vosk_model(models_dir: str = MODELS_DIR) -> str:
    """vosk small en-us modelini indirip açar (mihneamanolache turunda
    node fetch DNS limitine takılmıştı; elle indirip yerleştirmek garanti)."""
    import io
    import zipfile
    import urllib.request
    os.makedirs(models_dir, exist_ok=True)
    dest = os.path.join(models_dir, "vosk-model-small-en-us-0.15")
    if os.path.exists(dest):
        return dest
    url = ("https://alphacephei.com/vosk/models/"
           "vosk-model-small-en-us-0.15.zip")
    log.info("vosk model indiriliyor: %s", url)
    data = urllib.request.urlopen(url, timeout=180).read()
    z = zipfile.ZipFile(io.BytesIO(data))
    z.extractall(models_dir)
    return dest


def transcribe(mp3_path: str, engine: str | None = None,
                language: str = "en") -> dict:
    """MP3'ü WAV'e çevirip motor zincirini koşturur.

    engine verilirse yalnız o motor koşar (tek-motor testi için).
    Dönüş: {"text", "engine", "attempts": [{engine, raw, error}]}
    İlk "yeterli uzunlukta" tanıma kabul edilir; kısa/boş tanımalar
    bir sonraki motora düşer.
    """
    wav_path = mp3_to_wav(mp3_path)
    try:
        if engine:
            chain = [(e, fn, minw) for e, fn, minw in ENGINES if e == engine]
            if not chain:
                raise ValueError(f"bilinmeyen motor: {engine}")
        else:
            chain = ENGINES

        attempts = []
        for name, fn, min_words in chain:
            raw, err = None, None
            try:
                raw = fn(wav_path)
            except Exception as e:  # motor kendi hatasını fırlatabilir
                err = f"{type(e).__name__}: {e}"
                log.warning("motor %s hata: %s", name, err)
            attempts.append({"engine": name, "raw": raw, "error": err})
            words = len((raw or "").split())
            if raw and words >= min_words:
                return {"text": raw, "normalized": normalize(raw),
                        "engine": name, "attempts": attempts}
            log.info("motor %s zayıf sonuç (%s kelime), sıradakine geç",
                     name, words)
        # zincirin tamamı zayıf döndü: en uzun ham tanımayı kullan
        best = max((a for a in attempts if a["raw"] or ""),
                   key=lambda a: len((a["raw"] or "").split()),
                   default=None)
        if best and best["raw"]:
            return {"text": best["raw"], "normalized": normalize(best["raw"]),
                    "engine": best["engine"], "attempts": attempts}
        raise RuntimeError(
            "hiçbir motor tanıma üretmedi: "
            + "; ".join(f"{a['engine']}={a['error'] or a['raw']!r}"
                        for a in attempts))
    finally:
        try:
            os.remove(wav_path)
        except OSError:
            pass


def transcribe_from_b64(mp3_b64: str, engine: str | None = None,
                        language: str = "en") -> dict:
    """Eklenti/yerel-sürücü yolundaki base64 MP3'ü diske yazıp transcribe
    çağırır — eklentide indirme tarayıcı-içi fetch olduğundan burada
    yalnızca çözme yapılır (server.py'deki _transcribe_and_answer'ın
    transcribe kısmı)."""
    import base64
    data = base64.b64decode(mp3_b64)
    if not data or not (data[:3] == b"ID3" or data[0] == 0xFF):
        raise ValueError("MP3 imzası yok (ID3/frame sync bulunamadı)")
    fd, path = tempfile.mkstemp(suffix=".mp3", prefix="rcmerge_")
    with os.fdopen(fd, "wb") as f:
        f.write(data)
    try:
        return transcribe(path, engine=engine, language=language)
    finally:
        try:
            os.remove(path)
        except OSError:
            pass


if __name__ == "__main__":
    # quick self-test: python3 stt_engines.py dosya.mp3 [motor]
    import sys
    logging.basicConfig(level=logging.INFO,
                         format="%(levelname)s %(message)s")
    if len(sys.argv) < 2:
        print("kullanım: stt_engines.py <mp3> [motor]")
        raise SystemExit(2)
    print(transcribe(sys.argv[1],
                     engine=sys.argv[2] if len(sys.argv) > 2 else None))
