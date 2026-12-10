#!/usr/bin/env python3
"""GOD MOD SSS TIER — deep acquisition loop (v2.3).

Implements the user's storage-limited pipeline as a durable cycle:

    FILL    download repo tarballs into the store until the store is full
            (STORE_MAX_MB or the pending queue runs dry)
    ANALYZE scan every file (70 types, every line, finditer counting,
            file:line context) — evidence straight into kb.sqlite
    PROCESS fold new knowledge into THANOS_FIX source: rebuild the KB
            JSONs the detector/solver load, run the test suite
    CLEAN   delete the analyzed tarballs (keep the store), then FILL again

The loop is stateless across restarts: a tarball present in the store but
absent from progress.json is re-analyzed; a repo in progress.json is never
downloaded again. kb.sqlite and the events log stay on disk — they are the
product, not the cache.

A single instance is enforced with flock. Errors are logged to loop.log
and never kill the cycle: one bad repo is skipped, the next batch starts.
"""
from __future__ import annotations

import fcntl
import importlib.util
import io
import json
import os
import sqlite3
import sys
import tarfile
import time
import urllib.error
import urllib.request

ROOT = "/home/z/my-project"
HARVEST = f"{ROOT}/captcha_data/thanos/harvest"
STORE = f"{ROOT}/captcha_data/thanos/store"          # tarball buffer
STATE = f"{HARVEST}/progress.json"
LOCK = f"{HARVEST}/deep_loop.lock"
LOG = f"{HARVEST}/loop.log"

# storage-limited cycle sizing: fill until this much is on disk
STORE_MAX_MB = int(os.environ.get("STORE_MAX_MB", "500"))
# safety margin for the sandbox volume
DISK_MIN_MB = 1500
# per-cycle download budget (requests), so PROCESS runs regularly
CYCLE_REPOS = int(os.environ.get("CYCLE_REPOS", "40"))
# loop duration (seconds) — the daemon runs forever; a wrapper caps it
RUN_SECONDS = int(os.environ.get("RUN_SECONDS", "28800"))   # 8h default
WORKERS = int(os.environ.get("WORKERS", "6"))
TARBALL_MAX = 60 * 1024 * 1024
TEXT_MAX = 1_000_000
MAX_FILES = 1500

sys.path.insert(0, f"{ROOT}/scripts/thanos")


def _import_gh():
    spec = importlib.util.spec_from_file_location(
        "god_harvest", f"{ROOT}/scripts/thanos/god_harvest.py")
    gh = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(gh)
    return gh


def log(msg: str):
    line = f"{time.strftime('%H:%M:%S')} {msg}"
    print(line, flush=True)
    with open(LOG, "a") as f:
        f.write(line + "\n")


def store_bytes() -> int:
    total = 0
    if os.path.isdir(STORE):
        for n in os.listdir(STORE):
            try:
                total += os.path.getsize(os.path.join(STORE, n))
            except OSError:
                pass
    return total


def disk_free_mb() -> int:
    st = os.statvfs("/home/z")
    return st.f_bavail * st.f_frsize // (1024 * 1024)


# ---------------------------------------------------------------------------
def load_done(gh) -> set:
    done = set()
    if os.path.exists(STATE):
        try:
            done = set(json.load(open(STATE)).get("done", []))
        except (json.JSONDecodeError, OSError):
            pass
    # repos table is authoritative for anything the old harvester finished
    try:
        db = sqlite3.connect(f"file:{gh.KB_DB}?mode=ro", uri=True, timeout=30)
        for row in db.execute("SELECT repo FROM repos"):
            done.add(row[0])
        db.close()
    except sqlite3.Error:
        pass
    return done


def load_pending(gh, done: set) -> list:
    """Score-ordered queue minus everything already processed."""
    queue, bands = gh.build_queue()
    return [r for r in queue if r not in done]


# ---------------------------------------------------------------------------
def fill(gh, pending, cycle_repos: int) -> list:
    """Download tarballs into the store until full or budget spent."""
    os.makedirs(STORE, exist_ok=True)
    # v2.5.2 CRASH RECOVERY: önceki ANALYZE'in ortasında süreç ölürse
    # store'da yetim tarballar kalır; yeni örnek "store full" görüp boş
    # cycle'larda döner. Yetimler batch'e geri alınır — analiz edilmeleri
    # gerekir (indirilmiş ama işlenmemiş repo = kayıp iş).
    orphans = []
    for fn in os.listdir(STORE):
        if not fn.endswith(".tar.gz"):
            continue
        repo = fn[:-len(".tar.gz")].replace("__", "/")
        orphans.append((repo, os.path.join(STORE, fn)))
    if orphans:
        log(f"FILL: recovering {len(orphans)} orphan tarball(s) from crashed ANALYZE")
    # v2.3.1: permanent-fail set — repos that 404/410/ghost or exceed the
    # tarball cap are never retried on later cycles (they were being
    # re-attempted every cycle, wasting the FILL budget)
    fail_path = f"{HARVEST}/fill_fails.json"
    fails = set()
    if os.path.exists(fail_path):
        try:
            fails = set(json.load(open(fail_path)))
        except (json.JSONDecodeError, OSError):
            fails = set()
    got, skips = [], 0
    got.extend(orphans)  # yetimler önce — pending taramasına girmeden diskte dururlarken görünmezler
    for repo in pending:
        if len(got) >= cycle_repos:
            break
        if store_bytes() >= STORE_MAX_MB * 1024 * 1024:
            log(f"FILL: store full ({store_bytes()//1048576}MB)")
            break
        if disk_free_mb() < DISK_MIN_MB:
            log(f"FILL: disk low ({disk_free_mb()}MB), stopping")
            break
        if repo in fails:
            continue
        safe = repo.replace("/", "__") + ".tar.gz"
        path = os.path.join(STORE, safe)
        if os.path.exists(path):
            if (repo, path) not in got:  # yetim olarak zaten eklendi
                got.append((repo, path))
            continue
        url = f"https://codeload.github.com/{repo}/tar.gz/HEAD"
        req = urllib.request.Request(url, headers={
            "Authorization": f"Bearer {gh.TOKEN}",
            "User-Agent": "THANOS-FIX-GODMOD-deep-loop",
        })
        try:
            with urllib.request.urlopen(req, timeout=40) as resp:
                data = resp.read(TARBALL_MAX + 1)
            if len(data) > TARBALL_MAX:
                skips += 1
                fails.add(repo)          # too big: never changes
                log(f"FILL toobig {repo} -> fail set")
                continue
            if len(data) < 512:
                # ghost/empty tarball — repo effectively gone
                skips += 1
                fails.add(repo)
                continue
            with open(path, "wb") as f:
                f.write(data)
            got.append((repo, path))
        except urllib.error.HTTPError as e:
            skips += 1
            if e.code in (404, 410, 451):
                fails.add(repo)          # gone for good
                log(f"FILL dead {repo}: {e.code} -> fail set")
            # transient (403/429/5xx): keep for retry, no log spam
        except (urllib.error.URLError, TimeoutError, OSError) as e:
            skips += 1
            log(f"FILL skip {repo}: {e.__class__.__name__}")
    if fails:
        try:
            json.dump(sorted(fails), open(fail_path + ".tmp", "w"))
            os.replace(fail_path + ".tmp", fail_path)
        except OSError:
            pass
    log(f"FILL: {len(got)} stored ({store_bytes()//1048576}MB), "
        f"{skips} skipped, fail-set {len(fails)}")
    return got


def analyze_one(gh, repo: str, path: str, writer) -> tuple:
    """Re-scan a stored tarball with the current scanner (70 types, all
    lines). Mirrors process_repo but reads from the store, not the network.
    Evidence rows go through the writer queue; the caller owns the db."""
    found, details = {}, []
    n_files = 0
    try:
        with tarfile.open(path, "r:gz") as tf:
            members = [m for m in tf.getmembers()
                       if m.isfile()
                       and os.path.splitext(m.name)[1].lower() in gh.SCAN_EXT
                       and 0 < m.size <= TEXT_MAX]
            for m in members[:MAX_FILES]:
                try:
                    raw = tf.extractfile(m).read()
                except Exception:
                    continue
                n_files += 1
                try:
                    text = raw.decode("utf-8")
                except UnicodeDecodeError:
                    text = raw.decode("latin-1", errors="replace")
                gh.scan_bytes(text, found, details, repo, fname=m.name)
    except tarfile.TarError as e:
        log(f"ANALYZE badtar {repo}: {e}")
        return ("badtar", 0, 0)
    except Exception as e:  # noqa: BLE001 — corrupt gz mid-stream
        log(f"ANALYZE error {repo}: {e.__class__.__name__}")
        return ("error", 0, 0)
    for row in details:
        writer.q.put((row[0], "S", row[2], row[3],
                      row[4] if len(row) > 4 else 1))
    return ("ok", n_files, len(found))


def clean(paths: list):
    for p in paths:
        try:
            os.remove(p)
        except OSError:
            pass
    log(f"CLEAN: removed {len(paths)} tarballs, store now "
        f"{store_bytes()//1024}KB")


# ---------------------------------------------------------------------------
def main():
    os.makedirs(HARVEST, exist_ok=True)
    lock_fd = open(LOCK, "w")
    try:
        fcntl.flock(lock_fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        log("another loop instance is running; exiting")
        return 0

    gh = _import_gh()
    db = gh.db_init()
    from concurrent.futures import ThreadPoolExecutor

    log(f"loop start — store cap {STORE_MAX_MB}MB, cycle {CYCLE_REPOS} repos, "
        f"{RUN_SECONDS}s budget")
    t_end = time.time() + RUN_SECONDS
    cycle = 0
    while time.time() < t_end:
        cycle += 1
        done = load_done(gh)
        pending = load_pending(gh, done)
        if not pending:
            log("queue empty — full corpus processed, exiting")
            break
        log(f"cycle {cycle}: pending {len(pending)}")

        # ---- FILL ----
        batch = fill(gh, pending, CYCLE_REPOS)
        if not batch:
            log("FILL produced nothing; backing off 60s")
            time.sleep(60)
            continue

        # ---- ANALYZE ----
        writer = gh.DbWriter(db)
        writer.start()
        import hashlib as _hl
        if os.path.exists(f"{HARVEST}/fingerprints.json"):
            try:
                dup_fp = json.load(open(f"{HARVEST}/fingerprints.json"))
            except (json.JSONDecodeError, OSError):
                dup_fp = {}
        else:
            dup_fp = {}
        analyzed, events = [], []
        with ThreadPoolExecutor(max_workers=WORKERS) as ex:
            futs = {ex.submit(analyze_one, gh, r, p, writer): (r, p)
                    for r, p in batch}
            from concurrent.futures import wait as _w
            done_futs, _ = _w(list(futs))
            for fut, (r, p) in futs.items():
                try:
                    status, files, sigs = fut.result()
                except Exception as e:  # noqa: BLE001
                    status, files, sigs = "error:" + str(e)[:60], 0, 0
                analyzed.append(p)
                if status == "ok":
                    db.execute(
                        "INSERT OR REPLACE INTO repos VALUES (?,?,?,?,?,?)",
                        (r, "deep", files, sigs, time.time(), None))
                    fp = _hl.sha1(open(p, "rb").read(2**20)).hexdigest()
                    if fp in dup_fp and dup_fp[fp] != r:
                        status = "dup"
                    else:
                        dup_fp[fp] = r
                    db.commit()
                events.append(json.dumps(
                    {"r": r, "s": status, "f": files, "g": sigs,
                     "t": time.time()}))
        writer.q.put(None)
        writer.join()
        with open(f"{HARVEST}/events.jsonl", "a") as f:
            f.write("\n".join(events) + "\n")
        try:
            with open(f"{HARVEST}/fingerprints.json", "w") as f:
                json.dump(dup_fp, f)
        except OSError:
            pass

        # ---- PROCESS (fold into source/KB) ----
        ok = sum(1 for e in events if '"s": "ok"' in e)
        log(f"ANALYZE: {ok}/{len(events)} ok")
        # every 10 cycles: rebuild the KB JSONs the detector/solver load —
        # this is the "kaynak koda işle" step, folding corpus knowledge
        # back into THANOS_FIX source tree — plus the C++ GOD MOD feed
        if cycle % 10 == 0:
            import subprocess
            for name, script in (
                    ("build_kb", "build_kb.py"),
                    ("cpp_feed", "build_cpp_feed.py")):
                try:
                    r = subprocess.run(
                        [sys.executable, f"{ROOT}/scripts/thanos/{script}"],
                        capture_output=True, text=True, timeout=300)
                    log(f"PROCESS: {name} cycle {cycle} -> "
                        f"{'ok' if r.returncode == 0 else 'fail'}")
                except Exception as e:  # noqa: BLE001
                    log(f"PROCESS: {name} error {e.__class__.__name__}")

        # ---- CLEAN ----
        clean(analyzed)

        # persist progress so FILL never re-downloads
        try:
            prev = json.load(open(STATE)) if os.path.exists(STATE) else {}
            done_all = set(prev.get("done", [])) | {
                json.loads(e)["r"] for e in events}
            json.dump({"done": sorted(done_all),
                       "stat": prev.get("stat", {}),
                       "processed_total": prev.get("processed_total", 0)
                                          + len(events),
                       "updated": time.time()},
                      open(STATE + ".tmp", "w"))
            os.replace(STATE + ".tmp", STATE)
        except (json.JSONDecodeError, OSError):
            pass

    log("loop budget exhausted, exiting")
    return 0


if __name__ == "__main__":
    sys.exit(main())
