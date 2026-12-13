#!/bin/bash
# watchdog_firstscan.sh — HARDCORE_EAT firstscan koşusu sürücüsü
# (PROMPT_SABLON KOŞU adımı: nohup + watchdog + RESUME_*.MD kalıbı).
#   - gh_hardcore.py --phase run'i gözetler; süreç ölürse ve havuz bitmemişse
#     YENİDEN başlatır (repos.ndjson append-only → 0 repo yeniden indirilir).
#   - Havuz tamamlanınca --phase report çalıştırır ve RESUME dosyasına
#     "BİTTİ" yazar.
# Tek süreç kuralı (SUPERMOD §2/3): asla 2+ paralel gh_hardcore süreci.
set -u
GE=/home/z/my-project/scripts/ai_tools/GithubEater
OUT="$GE/results/hardcore_firstscan"
POOL="$OUT/pool_sample.txt"
NDJSON="$OUT/repos.ndjson"
LOG="$OUT/run.log"
RESUME="$OUT/RESUME_FIRSTSCAN.md"
POOL_N=$(wc -l < "$POOL")

log() { echo "[$(date '+%F %T')] $*" >> "$LOG"; }

log "watchdog başladı — havuz $POOL_N repo"

while true; do
    DONE=$( [ -f "$NDJSON" ] && wc -l < "$NDJSON" || echo 0 )
    RUNNING=$(pgrep -fc "gh_hardcore.py -o results/hardcore_firstscan" || true)

    if [ "$DONE" -ge "$POOL_N" ]; then
        log "havuz tamam: $DONE/$POOL_N → report fazı"
        echo "[$(date '+%F %T')] KOŞU BİTTİ — $DONE/$POOL_N repo; report fazı çalışıyor" > "$RESUME"
        cd "$GE" && python3 gh_hardcore.py -o results/hardcore_firstscan \
            --phase report >> "$LOG" 2>&1
        if [ $? -eq 0 ]; then
            echo "[$(date '+%F %T')] RAPOR BİTTİ — FIRSTSCAN_LAB/ + hardcore_report.json hazır (watchdog çıkıyor)" > "$RESUME"
            log "rapor tamam — watchdog çıkıyor"
        else
            echo "[$(date '+%F %T')] RAPOR HATASI — manuel: cd $GE && python3 gh_hardcore.py -o results/hardcore_firstscan --phase report" > "$RESUME"
            log "rapor hatası"
        fi
        break
    fi

    if [ "$RUNNING" -eq 0 ]; then
        log "süreç yok (done=$DONE/$POOL_N) → run fazı (re)start"
        cd "$GE" && nohup python3 gh_hardcore.py -o results/hardcore_firstscan \
            --phase run --workers 24 >> "$LOG" 2>&1 &
        sleep 5
    fi

    # RESUME durum dosyası (kesilirse sonraki oturum buradan okur)
    cat > "$RESUME" <<EOF
# RESUME — firstscan HARDCORE_EAT koşusu (otomatik yazılır)

- Durum:    KOŞU SÜRÜYOR (watchdog canlı)
- İlerleme: $DONE / $POOL_N repo
- Kalan:    $((POOL_N - DONE)) repo
- Devam:    süreç ölmüşse watchdog yeniden başlatır; watchdog da ölmüşse:
            bash /home/z/my-project/scripts/watchdog_firstscan.sh
- Rapor:    havuz dolunca otomatik --phase report çalışır
- Güncelleme: $(date '+%F %T')
EOF
    sleep 60
done
