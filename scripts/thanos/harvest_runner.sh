#!/usr/bin/env bash
# Resilient runner: restarts the harvester on crash (OOM etc.), keeps
# state/fingerprints intact, logs each restart, stops at disk pressure.
set -u

LOG=/home/z/my-project/captcha_data/thanos/harvest/runner.log
HARVEST_DIR=/home/z/my-project/captcha_data/thanos/harvest

echo "$(date '+%F %T') runner start" >> "$LOG"

while true; do
    # disk guard: stop everything if under 1.5G free
    FREE=$(df --output=avail -B1G /home/z | tail -1 | tr -d ' ')
    if [ "$FREE" -lt 2 ]; then
        echo "$(date '+%F %T') disk guard: ${FREE}G free — stopping" >> "$LOG"
        break
    fi
    # stale-lock cleanup (lock is advisory; a killed holder leaves it)
    rm -f "$HARVEST_DIR/harvester.lock"
    echo "$(date '+%F %T') launching harvester" >> "$LOG"
    python3 /home/z/my-project/scripts/thanos/god_harvest.py \
        >> "$HARVEST_DIR/god_harvest.log" 2>&1
    RC=$?
    echo "$(date '+%F %T') harvester exited rc=$RC — restarting in 10s" >> "$LOG"
    sleep 10
done
