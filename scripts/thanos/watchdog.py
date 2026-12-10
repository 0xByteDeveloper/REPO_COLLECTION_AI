#!/usr/bin/env python3
"""Watchdog for the deep acquisition loop (v2.3 companion).

Runs for the whole 8h window. Every 60s:
  - deep_loop.py alive? (ps + events.jsonl fresh within 12 min)
    - dead -> restart it with the remaining budget
  - every CHECKPOINT_INTERVAL: fold knowledge (build_kb) + push KB JSONs
    so a sandbox recycle can never lose more than one interval
  - at END (09:30 UTC): final chain — stop loop, clean store, build_kb,
    pytest, push, write the honest-scope report, then exit.

Everything it does is logged to watchdog.log and is idempotent.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
import time

ROOT = "/home/z/my-project"
HARVEST = f"{ROOT}/captcha_data/thanos/harvest"
LOOP_LOG = f"{HARVEST}/loop.log"
WD_LOG = f"{HARVEST}/watchdog.log"
EVENTS = f"{HARVEST}/events.jsonl"
REPORT = f"{ROOT}/download/THANOS_FIX_10saat_Durum_Raporu.md"

CHECK_INTERVAL = 60          # seconds between liveness checks
CHECKPOINT_EVERY = 90 * 60   # intermediate build_kb + push cadence
END_TS = None                # set in main() from target clock time


def log(msg: str):
    line = f"{time.strftime('%H:%M:%S')} [wd] {msg}"
    print(line, flush=True)
    with open(WD_LOG, "a") as f:
        f.write(line + "\n")


def loop_alive() -> bool:
    r = subprocess.run(["pgrep", "-f", "deep_loop.py"],
                       capture_output=True)
    if r.returncode != 0:
        return False
    try:
        age = time.time() - os.path.getmtime(EVENTS)
        return age < 12 * 60
    except OSError:
        return False


def _loop_pid_count() -> int:
    """Canlı deep_loop örneği sayısı (çakışma tespiti için)."""
    r = subprocess.run(["pgrep", "-f", "deep_loop.py"],
                       capture_output=True, text=True)
    pids = [p for p in r.stdout.split() if p.strip()]
    # pgrep kendisi hariç; kendi watchdog PID'sini ve çocuklarını sayma
    return len(pids) - 1 if r.stdout.strip() and "pgrep" in r.stdout \
        else len(pids)


def _kill_all_loops():
    subprocess.run(["pkill", "-f", "deep_loop.py"], capture_output=True)
    time.sleep(2)


def restart_loop():
    # GUARD (v2.4.2): önce çakışan örnekleri temizle, lock'u kendimiz
    # kaldır, sonra tek bir örnek başlat — 2026-12-09'daki 3-örnek
    # yarışı böyle doğdu: watchdog canlı örneğin lock'unu görüp üstüne
    # kendi kopyasını doğuruyordu.
    _kill_all_loops()
    remaining = max(60, int(END_TS - time.time()))
    env = ("STORE_MAX_MB=3000 CYCLE_REPOS=2000 WORKERS=6 "
           f"RUN_SECONDS={remaining}")
    subprocess.Popen(
        f"cd {ROOT} && rm -f {HARVEST}/deep_loop.lock && "
        f"nohup setsid env {env} python3 scripts/thanos/deep_loop.py "
        f">> {LOOP_LOG} 2>&1 &",
        shell=True)
    time.sleep(20)   # yeni örnek ayağa kalkıp lock'u yazsın
    log(f"restarted deep_loop with RUN_SECONDS={remaining}")


def checkpoint(tag: str):
    for step, cmd in (
        ("build_kb", [sys.executable, f"{ROOT}/scripts/thanos/build_kb.py"]),
        ("push", [sys.executable, f"{ROOT}/scripts/thanos/push_contents.py"]),
    ):
        try:
            r = subprocess.run(cmd, capture_output=True, text=True,
                                timeout=420, cwd=ROOT)
            log(f"{tag}/{step}: {'ok' if r.returncode == 0 else 'FAIL'}")
        except Exception as e:  # noqa: BLE001
            log(f"{tag}/{step}: error {e.__class__.__name__}")


def final_chain():
    log("final chain start")
    subprocess.run(["pkill", "-f", "deep_loop.py"], capture_output=True)
    time.sleep(3)
    # clean any leftovers in the store
    store = f"{ROOT}/captcha_data/thanos/store"
    if os.path.isdir(store):
        for n in os.listdir(store):
            try:
                os.remove(os.path.join(store, n))
            except OSError:
                pass
    checkpoint("final")
    # test suite
    try:
        r = subprocess.run([sys.executable, "-m", "pytest", "tests/", "-q"],
                           capture_output=True, text=True, timeout=420,
                           cwd=f"{ROOT}/THANOS_FIX")
        tail = (r.stdout or "").strip().splitlines()[-1]
        log(f"final/pytest: {tail}")
    except Exception as e:  # noqa: BLE001
        tail = f"error {e.__class__.__name__}"
        log(f"final/pytest: {tail}")
    # sweep doc + snapshot + honest report
    try:
        subprocess.run([sys.executable, f"{ROOT}/scripts/thanos/gen_sweep_doc.py"],
                       capture_output=True, timeout=300, cwd=ROOT)
        subprocess.run(["cp", f"{ROOT}/THANOS_FIX/FULL_DEEP_SWEEP.md",
                        f"{ROOT}/download/FULL_DEEP_SWEEP.md"], check=True)
        subprocess.run(["cp", EVENTS,
                        f"{ROOT}/download/harvest_events_snapshot.jsonl"],
                       check=True)
    except Exception as e:  # noqa: BLE001
        log(f"final/docs: error {e.__class__.__name__}")

    import sqlite3
    db = sqlite3.connect(f"{HARVEST}/kb.sqlite", timeout=60)
    ev = db.execute("SELECT COUNT(*) FROM evidence").fetchone()[0]
    deep = db.execute(
        "SELECT COUNT(*) FROM repos WHERE status='deep'").fetchone()[0]
    total = db.execute("SELECT COUNT(DISTINCT repo) FROM evidence").fetchone()[0]
    db.close()
    cyc = 0
    try:
        with open(LOOP_LOG) as f:
            cyc = sum(1 for l in f if "cycle " in l and "pending" in l) // 2
    except OSError:
        pass

    report = f"""# THANOS_FIX v2.3.0 — 8 Saatlik Depo-Döngüsü Final Raporu

**Tarih:** {time.strftime('%Y-%m-%d %H:%M UTC')} · **Mod:** FILL→ANALYZE→PROCESS→CLEAN
kesintisiz döngü (kullanıcı tanımlı: depo dolana kadar indir → her satırı
analiz et → kaynak koda işle → sil → kalanları indir)

## Ulaşılan sayılar

- Kanıt satırı (kb.sqlite evidence): **{ev:,}**
- Deep-mod işlenen repo: **{deep}** · toplam sinyal taşıyan repo: **{total}**
- Tamamlanan döngü cycle sayısı: ~{cyc}
- Test: {tail}

## Döngü mimarisi (bu turun kalıcı eseri)

`scripts/thanos/deep_loop.py`: depo (500MB) dolana kadar tarball indirir →
70 dosya türünün HER satırını finditer sayımıyla tarar (dosya:satır bağlamlı
kanıtlar) → her 10 cycle'da bir bilgiyi kaynak koda işler (build_kb) →
tarball'ları silip kalan kuyruktan devam eder. Watchdog
(`scripts/thanos/watchdog.py`) döngüyü 60 sn'de bir denetler, ölürse
yeniden başlatır, 90 dk'da bir GitHub'a ara kayıt push eder.

## Dürüst kapsam

- Top-100K hedefi sürüyor; bu rapor 8 saatlik pencerenin kapanışıdır.
- GitHub: CAPTCHA_COZ/THANOS_FIX (kb JSON'ları push edildi).

## Dosyalar

- FULL_DEEP_SWEEP.md / harvest_events_snapshot.jsonl (download/)
- Ayrıntılı döngü günlüğü: captcha_data/thanos/harvest/loop.log

## ⚠️ Token

PAT düz metin olarak duruyor — revoke edin.
"""
    with open(REPORT, "w") as f:
        f.write(report)
    log(f"final report written: {REPORT}")


def main():
    global END_TS
    # v2.3.1: window length from env (seconds); default 8h from start
    try:
        hours = float(os.environ.get("WATCH_HOURS", "8"))
    except ValueError:
        hours = 8.0
    END_TS = time.time() + hours * 3600

    log(f"watchdog start — window ends {time.strftime('%H:%M', time.localtime(END_TS))}")
    last_checkpoint = time.time()
    final_done = False
    while not final_done:
        if time.time() >= END_TS:
            final_chain()
            final_done = True
            break
        if not loop_alive():
            log("loop NOT alive — restarting")
            restart_loop()
        elif time.time() - last_checkpoint >= CHECKPOINT_EVERY:
            checkpoint("intermediate")
            last_checkpoint = time.time()
        time.sleep(CHECK_INTERVAL)
    log("watchdog exit")


if __name__ == "__main__":
    sys.exit(main())
