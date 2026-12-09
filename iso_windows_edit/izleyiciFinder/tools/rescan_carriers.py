#!/usr/bin/env python3
"""
rescan_carriers.py — LİSTE-TAŞIYICI REPO YENİDEN TARAMASI (x9 hijyen düzeltmesi)
Gerekçe: eski DOC_DOMAINS tüm *.microsoft.com/*.google.com/... alt alanlarını
reddediyordu — 480 liste-taşıyıcı repo (hosts/adblock listesi içeren) bulgularında
çekirdek telemetri uçları SİLSİLEŞİP düşmüştü. Bu script onları DÜZELTİLMİŞ
iz_deep ile yeniden tarar (process_repo), bulguları yeni f_XXXX dosyasına yazar.
Resume: scripts/deep/carrier_state.json (taranan küme). done.txt DOKUNULMAZ
(maraton kaydı历史 kalır; yeniden tarama kasıtlı ekleme).
"""
import json, os, sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed

BASE = os.path.dirname(os.path.abspath(__file__))
DEEP = os.path.join(BASE, "deep")
TOOLS = os.path.join(BASE, "..", "work", "rcai", "iso_windows_edit", "izleyiciFinder", "tools")
sys.path.insert(0, TOOLS)
import iz_deep as D  # noqa: E402

FIND_DIR = os.path.join(DEEP, "findings")
STATE = os.path.join(DEEP, "carrier_state.json")
MIN_DOMAINS = 100          # taşıyıcı eşiği


def load_carriers():
    carriers = set()
    for fn in sorted(os.listdir(FIND_DIR)):
        if not fn.endswith(".jsonl"):
            continue
        for line in open(os.path.join(FIND_DIR, fn), encoding="utf-8"):
            line = line.strip()
            if not line.startswith("{"):
                continue
            try:
                d = json.loads(line)
            except Exception:
                continue
            nd = sum(1 for f in d.get("f", []) if f["t"] == "domain")
            if nd >= MIN_DOMAINS:
                carriers.add(d["repo"])
    return sorted(carriers)


def main():
    budget = 540
    for a in sys.argv[1:]:
        if a.startswith("--budget="):
            budget = int(a.split("=", 1)[1])
    carriers = load_carriers()
    done = set()
    if os.path.exists(STATE):
        done = set(json.load(open(STATE, encoding="utf-8")).get("done", []))
    todo = [r for r in carriers if r not in done]
    print(f"[rescan] taşıyıcı {len(carriers)} · kaldı {len(todo)} · bütçe {budget}s", flush=True)
    if not todo:
        print("KALAN YOK — taşıyıcı yeniden taraması tamam")
        return

    t0 = time.time()
    fidx = max(int(fn[2:6]) for fn in os.listdir(FIND_DIR)
               if fn.startswith("f_") and fn.endswith(".jsonl")) + 1
    buf, names = [], []
    n_ok = n_f = tot_f = 0
    stop = False
    CHUNK = 64

    def flush():
        nonlocal fidx, buf, names
        if buf:
            with open(os.path.join(FIND_DIR, f"f_{fidx:04d}.jsonl"), "w", encoding="utf-8") as f:
                f.write("\n".join(buf) + "\n")
            fidx += 1
            buf = []
        if names:
            done.update(names)
            json.dump({"done": sorted(done)}, open(STATE, "w", encoding="utf-8"))
            names = []

    with ProcessPoolExecutor(max_workers=8) as ex:
        pos = 0
        while pos < len(todo) and not stop:
            win = todo[pos:pos + CHUNK]
            pos += len(win)
            futs = {ex.submit(D.process_repo, r): r for r in win}
            for fut in as_completed(futs):
                r = fut.result()
                names.append(r["repo"])
                if r["ok"]:
                    n_ok += 1
                    if r["finds"]:
                        tot_f += len(r["finds"])
                        buf.append(json.dumps({"repo": r["repo"], "files": r["files"],
                                               "lines": r["lines"], "f": r["finds"]},
                                              ensure_ascii=False))
                        nd = sum(1 for f in r["finds"] if f["t"] == "domain")
                        print(f"  [bulgu] {r['repo']}: {len(r['finds'])} ({nd} domain)", flush=True)
                else:
                    n_f += 1
                if time.time() - t0 > budget:
                    stop = True
                    break
            if len(names) >= 200:
                flush()
    flush()
    print(f"[rescan] bu tur: ok={n_ok} fail={n_f} bulgu={tot_f}"
          + (" · BÜTÇE DOLDU (devam: yeniden çalıştır)" if stop else " · TAMAM"), flush=True)


if __name__ == "__main__":
    main()
