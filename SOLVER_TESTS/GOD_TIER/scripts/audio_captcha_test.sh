#!/usr/bin/env bash
# audio_captcha_test.sh — sesli captcha üretecimiz + ASR çözücü uçtan uca testi.
# Aşama 1 (üretim): her etiket için TTS ile ses dosyası (prompt: "karakterleri teker teker söyle")
# Aşama 2 (bozma): reCAPTCHA tarzı: beyaz gürültü + konuşma seviyesinde düşük geçiren gürültü, iki seviye
# Aşama 3 (çözme): z-ai asr ile transkripsiyon → alfabe normalizasyonu → exact/cacc
# Çıktılar: captcha_test/audio/{clean,noisy4,noisy2}/{i}.wav + results_audio.json + transkripsiyon JSON'ları
set -u
cd /home/z/my-project
mkdir -p captcha_test/audio/clean captcha_test/audio/noisy4 captcha_test/audio/noisy2 scripts/logs
python scripts/gen_audio_captcha.py
python scripts/tts_batch.py
python scripts/noise_audio.py
echo "=== ASR aşaması ==="
for lvl in clean noisy4 noisy2; do
  python scripts/asr_batch.py "$lvl"
done
python scripts/eval_audio_captcha.py
