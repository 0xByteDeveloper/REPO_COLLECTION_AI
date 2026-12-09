#!/usr/bin/env python3
"""
iz_tier3.py — TIER-3: İKİNCİ DERECE BAĞLANTI GRAFİĞİ (indir -> analiz et -> işle)
Kullanıcının 3 Aralık turu: "md mizdeki bütün repoları indirip analiz ettin mi?"
Araştırma MD gap'i x9 ile SIFIR — ama katalog README'leri ikinci derece graf açıyor:
  Kaynak 1: auctors/free-lunch README (702 hiç taranmamış repo — popüler Windows yazılımları)
  Kaynak 2: data/izleyici/readme/*.md (1.570 README) github ref'leri -> done.txt diff
Sıralama: çok-README'de geçen repo önce (notablalık) — kan emici olasılığı yüksek
uygulamalar önce girer. findings/f_XXXX.jsonl + done.txt (maraton formatı, resume uyumlu).

Kullanım:
  python3 iz_tier3.py build            # kuyruk kur (queue_tier3.jsonl)
  python3 iz_tier3.py scan --budget=1800 --workers=8
  python3 iz_tier3.py status
"""
import json, os, re, sys, time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor, as_completed

BASE = os.path.dirname(os.path.abspath(__file__))
DEEP = os.path.join(BASE, "deep")
TOOLS = os.path.join(BASE, "..", "work", "rcai", "iso_windows_edit", "izleyiciFinder", "tools")
README_DIR = os.path.join(BASE, "..", "data", "izleyici", "readme")
FREELUNCH = "/tmp/freelunch_new.txt"
QUEUE = os.path.join(DEEP, "queue_tier3.jsonl")
FIND_DIR = os.path.join(DEEP, "findings")
DONE_TXT = os.path.join(DEEP, "done.txt")

sys.path.insert(0, TOOLS)
import iz_deep as D  # noqa: E402

URL_RE = re.compile(r'github\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)', re.I)
STOP = {
    "settings", "profile", "orgs", "topics", "features", "about", "pricing", "login",
    "join", "explore", "sponsors", "marketplace", "organizations", "dashboard", "new",
    "notifications", "pulls", "issues", "search", "collections", "trending",
    "enterprise", "security", "team", "customer-stories", "site", "watch", "star",
}
BAD_SUFFIX = (".png", ".jpg", ".svg", ".gif", ".io", ".md", ".com", ".org", ".net",
              ".dev", ".app", ".me", ".tv", ".so", ".sh", ".py", ".exe", ".zip", ".tar", ".gz")


def load_done():
    done = set()
    if os.path.exists(DONE_TXT):
        for l in open(DONE_TXT, encoding="utf-8"):
            l = l.strip().lower()
            if l:
                done.add(l)
    # state.json'daki tamamlanmışlar da sayılır
    st = os.path.join(DEEP, "state.json")
    if os.path.exists(st):
        try:
            s = json.load(open(st, encoding="utf-8"))
            done |= {r.lower() for r in s.get("repos_done", [])}
            done |= {r.lower() for r in s.get("repos_failed", [])}
        except Exception:
            pass
    return done


def extract_refs(text):
    refs = set()
    for m in URL_RE.finditer(text):
        o, r = m.group(1), m.group(2).rstrip(".").rstrip("/")
        rl = r.lower()
        if rl in STOP or o.lower() in ("git", "www", "pages", "gist", "github"):
            continue
        if rl.endswith(BAD_SUFFIX):
            continue
        if len(o) < 2 or len(rl) < 2:
            continue
        refs.add(f"{o}/{r}")
    return refs


def build():
    done = load_done()
    freq = Counter()
    src = {}  # repo -> kaynak etiketi

    # Kaynak 1: free-lunch kataloğu (kullanıcının adlı gösterdiği)
    if os.path.exists(FREELUNCH):
        for l in open(FREELUNCH, encoding="utf-8"):
            r = l.strip()
            if r and r.lower() not in done:
                freq[r] += 100  # katalog önceliği
                src[r] = "free-lunch"
    # Kaynak 2: readme grafiği (çok geçen = notable)
    nfiles = 0
    if os.path.isdir(README_DIR):
        for fn in os.listdir(README_DIR):
            if not fn.endswith(".md"):
                continue
            nfiles += 1
            try:
                t = open(os.path.join(README_DIR, fn), encoding="utf-8", errors="replace").read()
            except Exception:
                continue
            for r in extract_refs(t):
                if r.lower() not in done:
                    freq[r] += 1
                    src.setdefault(r, f"readme:{fn[:40]}")
    todo = [r for r, c in freq.most_common()]  # frekans sırası
    with open(QUEUE, "w", encoding="utf-8") as f:
        for r in todo:
            f.write(json.dumps({"repo": r, "w": freq[r], "src": src.get(r, "?")},
                               ensure_ascii=False) + "\n")
    print(f"[tier3/build] free-lunch + {nfiles} README tarandı → {len(todo)} YENİ repo "
          f"(done: {len(done)}) → queue_tier3.jsonl")
    n_fl = sum(1 for r in todo if src.get(r) == "free-lunch")
    print(f"  free-lunch kaynaklı: {n_fl} · readme-graf: {len(todo) - n_fl}")
    return todo


def scan(budget=1800, workers=8):
    if not os.path.exists(QUEUE):
        print("kuyruk yok — önce: python3 iz_tier3.py build")
        return
    done = load_done()
    q = [json.loads(l)["repo"] for l in open(QUEUE, encoding="utf-8") if l.strip()]
    todo = [r for r in q if r.lower() not in done]
    print(f"[tier3/scan] hedef {len(q)} · kaldı {len(todo)} · işçi {workers} · bütçe {budget}s", flush=True)
    if not todo:
        print("KUYRUK TAMAMLANDI — tier3 kümesi bitti")
        return

    t0 = time.time()
    fidx = 1 + max((int(fn[2:6]) for fn in os.listdir(FIND_DIR)
                    if fn.startswith("f_") and fn.endswith(".jsonl")), default=0)
    buf, names = [], []
    n_ok = n_fail = n_finds = total_f = 0
    fails = []

    def flush():
        nonlocal fidx, buf, names
        if buf:
            with open(os.path.join(FIND_DIR, f"f_{fidx:04d}.jsonl"), "w", encoding="utf-8") as f:
                f.write("\n".join(buf) + "\n")
            fidx += 1
            buf = []
        if names:
            with open(DONE_TXT, "a", encoding="utf-8") as f:
                f.write("\n".join(names) + "\n")
            names = []

    stop = False
    CHUNK = max(workers * 8, 64)
    pos = 0
    with ProcessPoolExecutor(max_workers=workers) as ex:
        while pos < len(todo) and not stop:
            window = todo[pos:pos + CHUNK]
            pos += len(window)
            futs = {ex.submit(D.process_repo, r): r for r in window}
            for fut in as_completed(futs):
                r = fut.result()
                names.append(r["repo"])
                if r["ok"]:
                    n_ok += 1
                    if r["finds"]:
                        n_finds += 1
                        total_f += len(r["finds"])
                        buf.append(json.dumps({"repo": r["repo"], "files": r["files"],
                                               "lines": r["lines"], "f": r["finds"]},
                                              ensure_ascii=False))
                        c = Counter(f["t"] for f in r["finds"])
                        print(f"  [bulgu] {r['repo']}: {len(r['finds'])} ({dict(c)})", flush=True)
                else:
                    n_fail += 1
                    fails.append({"repo": r["repo"], "err": r.get("err", "")[:100]})
                if time.time() - t0 > budget:
                    stop = True
                    break
            if len(names) >= 400:
                flush()
    flush()

    if fails:
        with open(os.path.join(DEEP, "tier3_fails.json"), "w", encoding="utf-8") as f:
            json.dump(fails, f, ensure_ascii=False, indent=1)
    dt = time.time() - t0
    print(f"[tier3/scan] bitti {dt:.0f}s · ok={n_ok} fail={n_fail} · bulgu üreten={n_finds} "
          f"toplam madde={total_f} · kaldı={max(0, len(todo) - n_ok - n_fail)}", flush=True)


def status():
    done = load_done()
    if os.path.exists(QUEUE):
        q = [json.loads(l)["repo"] for l in open(QUEUE, encoding="utf-8") if l.strip()]
        left = [r for r in q if r.lower() not in done]
        print(f"tier3 kuyruk: {len(q)} · kalan: {len(left)} · done toplam: {len(done)}")
    else:
        print(f"kuyruk yok · done toplam: {len(done)}")


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else "status"
    if cmd == "build":
        build()
    elif cmd == "scan":
        budget, workers = 1800, 8
        for a in sys.argv[2:]:
            if a.startswith("--budget="):
                budget = int(a.split("=", 1)[1])
            if a.startswith("--workers="):
                workers = int(a.split("=", 1)[1])
        scan(budget, workers)
    else:
        status()
