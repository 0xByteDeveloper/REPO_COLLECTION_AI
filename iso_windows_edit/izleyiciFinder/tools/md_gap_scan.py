#!/usr/bin/env python3
"""
md_gap_scan.py — MD REPO GAP MADENCİLİĞİ (indir -> analiz et -> işle)
Kaynak: scripts/deep/md_gap.json (md_repo_gap.py çıktısı)
  --research : araştırma MD gap'leri (kan emici kapatma çekirdeği, ~73)
  --dev      : dev log gap'leri (multiclient/anticheat evreni, ~61k)
Her repo: codeload tarball indir -> her satır tara (iz_deep.process_repo)
-> findings/f_XXXX.jsonl (maraton formatı) + done.txt (resume kaydı)
Bütçe: --budget saniye (varsayılan 540) — dolunca temiz çıkış, sonra devam.
"""
import json, os, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed

BASE = os.path.dirname(os.path.abspath(__file__))
DEEP = os.path.join(BASE, "deep")
TOOLS = os.path.join(BASE, "..", "work", "rcai", "iso_windows_edit", "izleyiciFinder", "tools")
sys.path.insert(0, TOOLS)
import iz_deep as D  # noqa: E402

FIND_DIR = os.path.join(DEEP, "findings")
DONE_TXT = os.path.join(DEEP, "done.txt")


def next_f_index():
    mx = 0
    for fn in os.listdir(FIND_DIR):
        if fn.startswith("f_") and fn.endswith(".jsonl"):
            try:
                mx = max(mx, int(fn[2:6]))
            except ValueError:
                pass
    return mx + 1


def load_gap(kind):
    with open(os.path.join(DEEP, "md_gap.json"), encoding="utf-8") as f:
        g = json.load(f)
    return g["gap_research"] if kind == "research" else g["dev_gap"]


def load_done():
    done = set()
    if os.path.exists(DONE_TXT):
        for l in open(DONE_TXT, encoding="utf-8"):
            l = l.strip()
            if l:
                done.add(l)
    return done


def main():
    kind = "research" if "--research" in sys.argv else ("dev" if "--dev" in sys.argv else "research")
    budget = 540
    for a in sys.argv[1:]:
        if a.startswith("--budget="):
            budget = int(a.split("=", 1)[1])
    workers = 8
    for a in sys.argv[1:]:
        if a.startswith("--workers="):
            workers = int(a.split("=", 1)[1])

    todo_all = load_gap(kind)
    done = load_done()
    todo = [r for r in todo_all if r not in done]
    print(f"[md_gap_scan/{kind}] hedef {len(todo_all)} · kaldı {len(todo)} · işçi {workers} · bütçe {budget}s", flush=True)
    if not todo:
        print("KALAN YOK — bu küme tamam")
        return

    t0 = time.time()
    fidx = next_f_index()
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
    CHUNK = max(workers * 8, 64)   # bir pencerede bekleyen future sayısı (RAM + bütçe güvenliği)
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
                        from collections import Counter
                        c = Counter(f["t"] for f in r["finds"])
                        print(f"  [bulgu] {r['repo']}: {len(r['finds'])} ({dict(c)})", flush=True)
                else:
                    n_fail += 1
                    fails.append({"repo": r["repo"], "err": r.get("err", "")})
                if time.time() - t0 > budget:
                    stop = True
                    break
            if len(names) >= 400:
                flush()
    flush()

    if fails:
        with open(os.path.join(DEEP, f"mdgap_fail_{kind}.json"), "w", encoding="utf-8") as f:
            json.dump(fails, f, ensure_ascii=False, indent=1)
    dt = time.time() - t0
    print(f"[{kind}] bu tur: ok={n_ok} fail={n_fail} bulgu-üreten={n_finds} toplam-bulgu={total_f} · {dt:.0f}s"
          + (" · BÜTÇE DOLDU (kalan yarına)" if stop else " · KÜME TAMAM"), flush=True)


if __name__ == "__main__":
    main()
