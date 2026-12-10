#!/bin/bash
# parti_loop.sh — PARTİ ZİNCİRİ SÜRÜCÜSÜ (kullanıcı emri: oturum kapanmaz,
# partiler bitmeden döngü sürer). Her partide:
#   1) parti1_batch.py --target <sonraki 2000'lik dilim> (done.txt kaldığı yerden sürer)
#   2) feed_dev.py  → generated_signatures.h yenilenir (besleme)
#   3) DEV yeniden derlenir + duman testi (motor canlı kalır)
#   4) sync_push.sh --with-data (bulgu verisi + kod GitHub'a)
# Havuz (60.676) bitene kadar döngü.
set -u
SCR=/home/z/my-project/scripts
DEV=/home/z/my-project/download/DEV
POOL=60676
PART=2000
LOG="$SCR/parti_chain.log"

cd "$SCR"
echo "[parti_loop] başladı: $(date)" >> "$LOG"

while true; do
    DONE=$(wc -l < data/parti1_done.txt 2>/dev/null || echo 0)
    if [ "$DONE" -ge "$POOL" ]; then
        echo "[parti_loop] havuz tamam: $DONE/$POOL — $(date)" >> "$LOG"
        break
    fi
    # sonraki 2000'lik hedef (done 2000 → hedef 4000; done 4000 → 6000; ...)
    TARGET=$(( (DONE / PART + 1) * PART ))
    if [ "$TARGET" -gt "$POOL" ]; then TARGET=$POOL; fi
    echo "[parti_loop] parti koşusu: hedef=$TARGET done=$DONE — $(date)" >> "$LOG"

    python3 parti1_batch.py --target "$TARGET" >> "$LOG" 2>&1

    DONE2=$(wc -l < data/parti1_done.txt 2>/dev/null || echo 0)
    echo "[parti_loop] parti bitti: done=$DONE2 — besleme başlıyor" >> "$LOG"

    # besleme: bulgular → generated_signatures.h
    python3 feed_dev.py >> "$LOG" 2>&1

    # derleme + duman testi (Linux doğrulama kanalı) — mod4 dahil (D5 + D11-a/c)
    ( cd "$DEV" && mkdir -p build && \
      g++ -std=c++17 -O2 -Iinclude -o build/vmd_test tests/test_engine.cpp \
          src/engine/engine.cpp src/engine/report.cpp src/metrics/metrics.cpp \
          src/metrics/family_*.cpp src/wall/wall.cpp src/wall/wall2.cpp src/harden/obfuscate.cpp \
          src/harden/crc.cpp src/mod4/vmrealpc.cpp src/mod4/vmxpatch_text.cpp \
          src/mod4/shellbuild.cpp src/mod4/shellrun.cpp src/mod4/gmeasure.cpp && \
      ./build/vmd_test && ./build/vmd_test 2>/dev/null | tail -1 && \
      g++ -std=c++17 -O2 -Iinclude -o build/vmd_realpc \
          src/dispatch/realpc_main.cpp src/mod4/guestfix.cpp src/mod4/vmrealpc.cpp \
          src/mod4/vmxpatch_text.cpp src/mod4/shellbuild.cpp src/mod4/shellrun.cpp \
          src/mod4/gmeasure.cpp && ./build/vmd_realpc selftest && \
      ./build/vmd_realpc shellprov && ./build/vmd_realpc gmeasure ) >> "$LOG" 2>&1

    # GitHub'a: kod + parti verisi
    "$SCR/sync_push.sh" "virtualmachine_detect otomatik parti: $DONE2/60676 repo — besleme+derleme yenilendi $(date +%F)" --with-data >> "$LOG" 2>&1

    sleep 30
done
echo "[parti_loop] sürücü kapandı: $(date)" >> "$LOG"
