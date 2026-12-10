#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
iz_state_sync.py — state.json'i done.txt + findings'ten yeniden hesaplar.
Recycle sonrası state kaybına karşı: _meta'daki geçmiş değerler taban (floor)
olarak korunur — sayılar asla geri gitmez.
"""
import json, os

BASE = os.path.dirname(os.path.abspath(__file__))
DEEP = os.path.join(BASE, "deep")
ST = os.path.join(DEEP, "state.json")
DONE = os.path.join(DEEP, "done.txt")
FIND = os.path.join(DEEP, "findings")
DBP = os.path.join(BASE, "..", "repo", "iso_windows_edit", "izleyiciFinder",
                   "data", "izleyici_db.json")

ndone = nlines = nfinds = 0
if os.path.exists(DONE):
    with open(DONE, encoding="utf-8") as f:
        ndone = sum(1 for l in f if l.strip())
if os.path.isdir(FIND):
    for fn in os.listdir(FIND):
        if not fn.endswith(".jsonl"):
            continue
        with open(os.path.join(FIND, fn), encoding="utf-8") as f:
            for l in f:
                l = l.strip()
                if not l.startswith("{"):
                    continue
                try:
                    d = json.loads(l)
                except Exception:
                    continue
                nlines += d.get("lines", 0) or 0
                nfinds += len(d.get("f", []) or [])

# geçmiş taban (DB _meta) — sayılar asla küçülmez
fd = fl = ff = 0
if os.path.exists(DBP):
    try:
        m = (json.load(open(DBP, encoding="utf-8")).get("_meta", {})
             .get("deep_analysis", {}) or {})
        fd = int(m.get("repos_scanned", 0) or 0)
        fl = int(m.get("lines_scanned", 0) or 0)
        ff = int(m.get("findings", 0) or 0)
    except Exception:
        pass

st = json.load(open(ST, encoding="utf-8")) if os.path.exists(ST) else {}
st.update({
    "done": max(ndone, fd, int(st.get("done", 0) or 0)),
    "lines": max(nlines, fl, int(st.get("lines", 0) or 0)),
    "finds": max(nfinds, ff, int(st.get("finds", 0) or 0)),
})
os.makedirs(DEEP, exist_ok=True)
with open(ST, "w", encoding="utf-8") as f:
    json.dump(st, f, ensure_ascii=False)
print(f"state_sync: done={st['done']:,} · lines={st['lines']:,} · finds={st['finds']:,}")
