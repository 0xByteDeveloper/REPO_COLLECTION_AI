#!/bin/bash
# ============================================================================
# tier3_daemon.sh — SÜREKLİ SÜRÜCÜ (oturum boyunca kesintisiz)
# Kullanıcı: "sınırsız süre çalışabilirsin zaman limitin yok,
#             indir -> analiz et -> işle mantığı döngüsünü kur bitene kadar"
# + "her 10 dk da bir githubdaki projeyi güncelle pushla"
#
# Her tık ~8-9 dk: 480s tarama dilimi + push → doğal 10 dk push ritmi.
# Kuyruk bitince: merge -> rebuild -> GOD zinciri -> son push -> daemon durur.
# ============================================================================
set -u
MY=/home/z/my-project
SCRIPTS=$MY/scripts
LOG=$SCRIPTS/deep/tier3_loop.log

echo "[$(date '+%F %H:%M:%S')] === TIER3 DAEMON BAŞLADI ===" >> "$LOG"
TICK=0
while : ; do
  TICK=$((TICK+1))
  # kuyruk kalmadıysa ve merge yapıldıysa dur
  LEFT=$(cd $SCRIPTS && python3 iz_tier3.py status 2>/dev/null | grep -oE 'kalan: [0-9]+' | grep -oE '[0-9]+')
  LEFT=${LEFT:-0}
  if [ "$LEFT" -le 0 ]; then
    echo "[$(date '+%F %H:%M:%S')] DAEMON: kuyruk bitmiş — son merge tığı" >> "$LOG"
    bash "$SCRIPTS/tier3_loop.sh"
    echo "[$(date '+%F %H:%M:%S')] === TIER3 DAEMON BİTTİ (kuyruk tamam) — tık sayısı $TICK ===" >> "$LOG"
    break
  fi
  echo "[$(date '+%F %H:%M:%S')] DAEMON tık $TICK · kalan $LEFT" >> "$LOG"
  bash "$SCRIPTS/tier3_loop.sh"
  sleep 20
done
