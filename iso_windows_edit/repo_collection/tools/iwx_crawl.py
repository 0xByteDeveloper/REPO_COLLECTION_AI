#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
IWX MEGA REPO CRAWLER — 0xByteDeveloper / REPO_COLLECTION_AI
Hedef: ~1M benzersiz repo (Windows / telemetri / kan emici avcisi temalari).

- GitHub Search API (auth: 30 istek/dk) — per_page=100, sorgu basi 1000 sonuc kapisi
- 1000'i asan sorgular: created: yil -> ceyrek -> ay -> yarim-ay -> hafta dilimleme
- Kalici durum: /home/z/my-project/data/repos/state  (kaldigi yerden devam eder)
- Durdurma: touch /home/z/my-project/data/repos/state/STOP
"""
import json, gzip, os, sys, time, random, urllib.request, urllib.parse, urllib.error
from datetime import date, timedelta
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from iwx_queries import PHASE_A, PHASE_B, PHASE_C

ROOT = Path("/home/z/my-project/data/repos")
RAW, STATE = ROOT / "raw", ROOT / "state"
RAW.mkdir(parents=True, exist_ok=True)
STATE.mkdir(parents=True, exist_ok=True)
STOP = STATE / "STOP"

TOKEN = os.environ.get("GH_TOKEN", "").strip()
if not TOKEN:
    tf = Path(os.environ.get("GH_TOKEN_FILE", "/home/z/my-project/scripts/.gh_token"))
    if tf.exists():
        TOKEN = tf.read_text().strip()

MAX_RECORDS_PER_QUERY = 1000
CHUNK_RECS = 100000
START_TS = time.time()

stats = {
    "start": START_TS, "now": START_TS, "phase": "init", "current": "",
    "requests": 0, "ok": 0, "unique": 0, "dupes": 0, "errors": 0,
    "chunk": 0, "in_chunk": 0, "written": 0,
    "cats": {}, "done_bases": 0, "partial_bases": 0,
    "rl_remaining": None, "rl_limit": None, "last_error": "",
}
_lsw = 0.0

def write_stats(force=False):
    global _lsw
    t = time.time()
    if not force and t - _lsw < 10:
        return
    _lsw = t
    stats["now"] = t
    tmp = ROOT / "stats.json.tmp"
    tmp.write_text(json.dumps(stats, ensure_ascii=False))
    tmp.replace(ROOT / "stats.json")

def log(msg):
    with open(ROOT / "crawl.log", "a") as f:
        f.write("[%s] %s\n" % (time.strftime("%H:%M:%S"), msg))
    write_stats()

# ---------------- HTTP ----------------
def gh_search(q, page=1, sort=None):
    """Search API cagrisi; hiz limitine saygi, tekrar deneme ile None doner."""
    for attempt in range(10):
        if STOP.exists():
            raise KeyboardInterrupt
        params = {"q": q, "per_page": 100, "page": page}
        if sort:
            params["sort"] = sort
        url = "https://api.github.com/search/repositories?" + urllib.parse.urlencode(params)
        req = urllib.request.Request(url, headers={
            "Authorization": "Bearer " + TOKEN,
            "Accept": "application/vnd.github+json",
            "User-Agent": "iwx-repo-collection/1.0",
        })
        t0 = time.time()
        try:
            with urllib.request.urlopen(req, timeout=40) as r:
                body = json.load(r)
                lim = r.headers.get("x-ratelimit-limit")
                rem = r.headers.get("x-ratelimit-remaining")
                rst = r.headers.get("x-ratelimit-reset")
                if lim:
                    stats["rl_limit"] = int(lim)
                if rem is not None:
                    stats["rl_remaining"] = int(rem)
                stats["requests"] += 1
                stats["ok"] += 1
                # adaptif hizlandirma: pencere paylasimli oldugu icin remaining'e gore hiz
                rem_i = stats.get("rl_remaining")
                if rem_i is not None and rem_i <= 3 and rst:
                    w = max(int(rst) - time.time() + 1.5, 2)
                    log("pencere doluyor (rem=%d), %.0fs bekle" % (rem_i, w))
                    time.sleep(w)
                    target = 0.0
                else:
                    target = 2.3 if (rem_i is None or rem_i >= 12) else 3.8
                el = time.time() - t0
                if el < target:
                    time.sleep(target - el + random.random() * 0.15)
                write_stats()
                return body
        except urllib.error.HTTPError as e:
            stats["requests"] += 1
            hdrs = dict(e.headers)
            eb = ""
            try:
                eb = e.read().decode("utf-8", "replace")[:300]
            except Exception:
                pass
            rem = hdrs.get("x-ratelimit-remaining")
            rst = hdrs.get("x-ratelimit-reset")
            if rem is not None:
                stats["rl_remaining"] = int(rem)
            if e.code in (403, 429):
                is_rl = (rem is not None and int(rem) <= 0) or ("rate limit" in eb.lower())
                if is_rl:
                    w = max((int(rst) if rst else time.time() + 60) - time.time() + 2, 5)
                    log("403 limit, %.0fs bekle" % w)
                    time.sleep(w)
                    continue
                w = 60 + attempt * 45
                log("%d (abuse?) %ds bekle: %s" % (e.code, w, eb[:120]))
                time.sleep(w)
                continue
            if e.code >= 500:
                time.sleep(8 + attempt * 8)
                continue
            stats["errors"] += 1
            stats["last_error"] = ("%d %s %s" % (e.code, q[:60], eb[:120]))[:250]
            log("HTTP %d: %s | %s" % (e.code, q[:70], eb[:150]))
            if e.code == 422:
                return None
            time.sleep(3)
            continue
        except KeyboardInterrupt:
            raise
        except Exception as ex:
            stats["requests"] += 1
            stats["errors"] += 1
            stats["last_error"] = str(ex)[:250]
            time.sleep(5 + attempt * 5)
            continue
    return None

# ---------------- DEPO ----------------
class Store:
    def __init__(self):
        self.seen = set()
        sf = STATE / "seen.txt"
        if sf.exists():
            with sf.open() as f:
                for line in f:
                    line = line.strip()
                    if line:
                        self.seen.add(int(line))
        self.seen_f = sf.open("a")
        sp = STATE / "state.json"
        if sp.exists():
            st = json.loads(sp.read_text())
        else:
            st = {"chunk": 0, "in_chunk": 0, "written": 0}
        self.chunk, self.in_chunk, self.written = st["chunk"], st["in_chunk"], st["written"]
        self.fh = gzip.open(RAW / ("chunk_%04d.jsonl.gz" % self.chunk), "at", encoding="utf-8")
        self.buf = []

    def add(self, it, cat):
        rid = it["id"]
        if rid in self.seen:
            stats["dupes"] += 1
            return False
        self.seen.add(rid)
        stats["unique"] += 1
        stats["cats"][cat] = stats["cats"].get(cat, 0) + 1
        rec = {
            "id": rid, "r": it["full_name"],
            "d": (it.get("description") or "")[:280],
            "s": it.get("stargazers_count", 0),
            "f": it.get("forks_count", 0),
            "l": it.get("language"),
            "t": (it.get("topics") or [])[:12],
            "p": (it.get("pushed_at") or "")[:10],
            "a": bool(it.get("archived", False)),
        }
        self.buf.append((rid, json.dumps(rec, ensure_ascii=False, separators=(",", ":"))))
        if len(self.buf) >= 1000:
            self.flush()
        return True

    def flush(self):
        if not self.buf:
            return
        ids, lines = [], []
        for rid, line in self.buf:
            ids.append(rid)
            lines.append(line)
        self.fh.write("\n".join(lines) + "\n")
        self.fh.flush()
        self.seen_f.write("\n".join(map(str, ids)) + "\n")
        self.seen_f.flush()
        self.in_chunk += len(lines)
        self.written += len(lines)
        if self.in_chunk >= CHUNK_RECS:
            self.fh.close()
            self.chunk += 1
            self.in_chunk = 0
            self.fh = gzip.open(RAW / ("chunk_%04d.jsonl.gz" % self.chunk), "wt", encoding="utf-8")
        self.buf = []
        (STATE / "state.json").write_text(json.dumps(
            {"chunk": self.chunk, "in_chunk": self.in_chunk, "written": self.written}))

    def close_all(self):
        self.flush()
        try:
            self.fh.close()
        except Exception:
            pass
        try:
            self.seen_f.close()
        except Exception:
            pass

# ---------------- SAYIM MOTORU ----------------
DONE = set()
dp = STATE / "done.txt"
if dp.exists():
    DONE = set(x.strip() for x in dp.read_text().splitlines() if x.strip())

def mark_done(key):
    DONE.add(key)
    with dp.open("a") as f:
        f.write(key + "\n")
    stats["done_bases"] = len(DONE)

def split_window(lo, hi):
    lo_d, hi_d = date.fromisoformat(lo), date.fromisoformat(hi)
    n = (hi_d - lo_d).days
    if n > 130:
        step = 91
    elif n > 40:
        step = 31
    elif n > 14:
        step = 8
    else:
        return []
    out, d = [], lo_d
    while d <= hi_d:
        e = min(d + timedelta(days=step - 1), hi_d)
        out.append((d.isoformat(), e.isoformat()))
        d = e + timedelta(days=1)
    return out

def paginate(cat, q, first, bud):
    total = first.get("total_count", 0)
    items = first.get("items") or []
    for it in items:
        if store.add(it, cat):
            bud["new"] += 1
    page = 2
    while len(items) < total and page <= 10 and bud["left"] > 0 and not STOP.exists():
        d2 = gh_search(q, page)
        bud["left"] -= 1
        bud["req"] += 1
        if not d2 or not d2.get("items"):
            break
        items.extend(d2["items"])
        for it in d2["items"]:
            if store.add(it, cat):
                bud["new"] += 1
        page += 1
    return total

def enum_range(cat, base, lo, hi, bud, depth=1):
    if STOP.exists() or bud["left"] <= 0:
        return
    stats["current"] = ("%s | %s..%s" % (cat, lo, hi))[:110]
    q = "%s created:%s..%s" % (base, lo, hi)
    d = gh_search(q, 1)
    bud["left"] -= 1
    bud["req"] += 1
    if d is None:
        return
    total = d.get("total_count", 0)
    items = d.get("items") or []
    for it in items:
        if store.add(it, cat):
            bud["new"] += 1
    if total <= MAX_RECORDS_PER_QUERY:
        page = 2
        while len(items) < total and page <= 10 and bud["left"] > 0 and not STOP.exists():
            d2 = gh_search(q, page)
            bud["left"] -= 1
            bud["req"] += 1
            if not d2 or not d2.get("items"):
                break
            items.extend(d2["items"])
            for it in d2["items"]:
                if store.add(it, cat):
                    bud["new"] += 1
            page += 1
        return
    subs = split_window(lo, hi)
    if not subs:
        # kurtarma: farkli siralamalarla ilk 1000+1000+1000
        for s in ("stars", "forks", "updated"):
            if bud["left"] <= 0 or STOP.exists():
                break
            d2 = gh_search(q, 1, sort=s)
            bud["left"] -= 1
            bud["req"] += 1
            if d2:
                for it in (d2.get("items") or []):
                    if store.add(it, cat):
                        bud["new"] += 1
        return
    for l2, h2 in subs:
        if STOP.exists() or bud["left"] <= 0:
            break
        enum_range(cat, base, l2, h2, bud, depth + 1)

def run_base(cat, base, budget):
    key = "%s||%s" % (cat, base)
    if key in DONE:
        return
    stats["current"] = key[:110]
    log("BAZ: %s (butce %d)" % (key, budget))
    bud = {"left": budget, "req": 0, "new": 0}
    q = base
    d = gh_search(q, 1)
    bud["left"] -= 1
    bud["req"] += 1
    if d is None:
        mark_done(key)
        return
    total = d.get("total_count", 0)
    items = d.get("items") or []
    for it in items:
        if store.add(it, cat):
            bud["new"] += 1
    if total <= MAX_RECORDS_PER_QUERY:
        page = 2
        while len(items) < total and page <= 10:
            d2 = gh_search(q, page)
            bud["left"] -= 1
            bud["req"] += 1
            if not d2 or not d2.get("items"):
                break
            items.extend(d2["items"])
            for it in d2["items"]:
                if store.add(it, cat):
                    bud["new"] += 1
            page += 1
        mark_done(key)
        log("BAZ TAMAM: %s | total=%d yeni=%d" % (key, total, bud["new"]))
        return
    # yil dilimleme, once yeniler
    for y in range(2026, 2007, -1):
        if STOP.exists():
            break
        if bud["left"] <= 0:
            break
        # verimsizlik kontrolu: son 150 istekte yeni/rek < 8 ise bu bazi bosalt
        if bud["req"] > 150 and bud["new"] / float(bud["req"]) < 8.0:
            log("BAZ ATLANDI (verimsiz): %s | yeni/istek=%.1f" % (key, bud["new"] / float(bud["req"])))
            break
        enum_range(cat, base, "%d-01-01" % y, "%d-12-31" % y, bud)
    if bud["left"] > 0 and not STOP.exists():
        mark_done(key)
        log("BAZ TAMAM: %s | total=%d yeni=%d" % (key, total, bud["new"]))
    else:
        stats["partial_bases"] += 1
        log("BAZ KISMEN tarandi (butce/stop): %s | yeni=%d" % (key, bud["new"]))

# ---------------- ANA ----------------
store = None
def main():
    global store
    store = Store()
    stats["unique"] = len(store.seen)
    (STATE / "crawler.pid").write_text(str(os.getpid()))
    log("crawler basladi | onceki seen=%d" % len(store.seen))
    try:
        stats["phase"] = "A: gorev sorgulari (%d)" % len(PHASE_A)
        for cat, q in PHASE_A:
            if STOP.exists():
                break
            run_base(cat, q + " fork:false", 400)
        stats["phase"] = "B: ekosistem (%d)" % len(PHASE_B)
        for cat, base, budget in PHASE_B:
            if STOP.exists():
                break
            run_base(cat, base + " fork:false", budget)
        stats["phase"] = "C: hacim (%d)" % len(PHASE_C)
        for cat, base, budget in PHASE_C:
            if STOP.exists():
                break
            run_base(cat, base + " fork:false", budget)
        stats["phase"] = "TAMAMLANDI"
        log("TUM FAZLAR TAMAM")
    except KeyboardInterrupt:
        stats["phase"] = "durduruldu (STOP)"
        log("STOP dosyasi — kibarca cikis")
    finally:
        store.close_all()
        write_stats(force=True)
        log("cikti | unique=%d istek=%d" % (len(store.seen), stats["requests"]))

if __name__ == "__main__":
    main()
