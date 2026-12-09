#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_expand.py — Vn turu GENISLETME taramalari (firstscan havuzunu buyutur).
Kullanim: python3 gh_expand.py <phase>   phase: fill|giants|topics|phrases|vendors|all
Sonuclar data/expand_raw.jsonl dosyasina SORGU SORGU eklenir (kesintiye dayanikli:
data/expand_done.txt isaretlenen sorgular tekrar kosmaz).
Token: scripts/.gh_token (hicbir ciktiya yazilmaz).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
EXP = os.path.join(DATA, "expand_raw.jsonl")
DONE = os.path.join(DATA, "expand_done.txt")

sys.path.insert(0, HERE)
from gh_search import api, slim

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

WINDOWS = [
    ("w1", "created:<2016-01-01"),
    ("w2", "created:2016-01-01..2019-12-31"),
    ("w3", "created:2020-01-01..2022-12-31"),
    ("w4", "created:2023-01-01..2024-12-31"),
    ("w5", "created:>=2025-01-01"),
]

# (qid, sorgu, sayfa) — mevcut terimlerin eksik kuyruklari
FILL = [
    ("f01", "vm detection", 10), ("f02", "detect vm", 10), ("f03", "vm-detect", 10),
    ("f04", "anti vm", 10), ("f05", "anti_vm", 10), ("f06", "sandbox detection", 10),
    ("f07", "anti sandbox", 10), ("f08", "evasion techniques", 10),
    ("f09", "anti-debugging", 10), ("f10", "anti-debug", 10), ("f11", "antidebug", 10),
    ("f12", "malware evasion", 10), ("f13", "sandbox escape", 10),
    ("f14", "game anticheat", 10), ("f15", "virtualbox detection", 5),
    ("f16", "vmware detection", 5), ("f17", "xen detection", 3),
]

# dev terimler: (terim, tam-tarama sayfasi, dilim sayfasi)
GIANT_TERMS = [
    ("anticheat", 10, 4), ("anti-cheat", 10, 4),
    ("anti-analysis", 10, 3), ("cheat detection", 10, 3),
]

TOPICS = [
    ("t01", "topic:anti-vm", 10), ("t02", "topic:anti-virtualization", 5),
    ("t03", "topic:vm-detection", 10), ("t04", "topic:virtual-machine-detection", 5),
    ("t05", "topic:sandbox-evasion", 10), ("t06", "topic:sandbox-detection", 5),
    ("t07", "topic:anti-sandbox", 5), ("t08", "topic:anti-cheat", 10),
    ("t09", "topic:anticheat", 10), ("t10", "topic:hypervisor", 10),
    ("t11", "topic:virtualization", 10), ("t12", "topic:virtualbox", 10),
    ("t13", "topic:vmware", 10), ("t14", "topic:qemu", 10),
    ("t15", "topic:virtual-machine", 10), ("t16", "topic:vm-escape", 5),
    ("t17", "topic:anti-debugging", 10), ("t18", "topic:anti-debug", 10),
    ("t19", "topic:anti-analysis", 10), ("t20", "topic:evasion", 10),
    ("t21", "topic:malware-analysis", 5), ("t22", "topic:vmprotect", 10),
    ("t23", "topic:sandbox", 5), ("t24", "topic:cuckoo", 5),
    ("t25", "topic:virtual-machine-introspection", 5), ("t26", "topic:vmi", 5),
    ("t27", "topic:drakvuf", 3), ("t28", "topic:hwid", 3),
]

PHRASES = [
    ("p01", "virtualization detection", 3), ("p02", "anti-virtualization", 3),
    ("p03", "anti virtualization", 2), ("p04", "vm fingerprint", 2),
    ("p05", "vm aware", 2), ("p06", "virtual machine detector", 2),
    ("p07", "detect virtualization", 2), ("p08", "vm checker", 2),
    ("p09", "vm check", 2), ("p10", "sandbox checker", 2),
    ("p11", "antidetect", 3), ("p12", "anti-detect", 3), ("p13", "anti detect", 2),
    ("p14", "vmprotect", 6), ("p15", "vmprotect bypass", 2),
    ("p16", "devirtualize", 2), ("p17", "themida", 3),
    ("p18", "enigma protector", 2), ("p19", "safengine", 1),
    ("p20", "red pill vm", 1), ("p21", "redpill", 1),
    ("p22", "anti-anti-vm", 2), ("p23", "anti anti vm", 1),
    ("p24", "anti-anti-debug", 2), ("p25", "anti anti debug", 1),
    ("p26", "hardened loader", 2), ("p27", "hide vmware", 2),
    ("p28", "hide virtualbox", 2), ("p29", "hwid spoofer", 3),
    ("p30", "hwid changer", 2), ("p31", "hwid spoof", 2), ("p32", "hwid", 5),
    ("p33", "虚拟机检测", 2), ("p34", "虚拟机 检测", 2),
    ("p35", "过检测", 2), ("p36", "防检测", 2),
]

VENDORS = ["vmware", "virtualbox", "qemu", "hypervisor", "kvm", "hyper-v", "xen"]

# w5 (2025+) alt-dilimleri — en yeni repolarin tam kapsamasi
G5_SUB = [
    ("s1", "created:2025-01-01..2025-06-30"),
    ("s2", "created:2025-07-01..2025-12-31"),
    ("s3", "created:2026-01-01..2026-06-30"),
    ("s4", "created:>=2026-07-01"),
]


def phase_g5():
    print("== g5 (2025+ alt-dilimler) ==", flush=True)
    for term, _, _ in GIANT_TERMS:
        safe = term.replace(" ", "_").replace("-", "_")
        for sid, sexpr in G5_SUB:
            run_query(f"g5_{safe}_{sid}", f"{term} {sexpr}", 3)


def done_set():
    if not os.path.exists(DONE):
        return set()
    with open(DONE, "r", encoding="utf-8") as f:
        return set(x.strip() for x in f if x.strip())


def run_query(qid, q, pages):
    done = done_set()
    if qid in done:
        print(f"  [atlandi] {qid}", flush=True)
        return
    got = 0
    total = 0
    with open(EXP, "a", encoding="utf-8") as out:
        for page in range(1, pages + 1):
            params = {"q": q, "per_page": 100, "page": page}
            d = api("/search/repositories", params)
            if not d or not d.get("items"):
                break
            total = d.get("total_count", 0)
            for it in d["items"]:
                rec = slim(it)
                rec["qid"] = qid
                out.write(json.dumps(rec, ensure_ascii=False) + "\n")
            got += len(d["items"])
            if len(d["items"]) < 100:
                break
    with open(DONE, "a", encoding="utf-8") as f:
        f.write(qid + "\n")
    print(f"  {qid}: q='{q}' total={total} alinan={got}", flush=True)


def phase_fill():
    print("== fill ==", flush=True)
    for qid, q, pg in FILL:
        run_query(qid, q, pg)


def phase_giants():
    print("== giants ==", flush=True)
    for term, fillpages, slicepages in GIANT_TERMS:
        safe = term.replace(" ", "_").replace("-", "_")
        run_query(f"g_fill_{safe}", term, fillpages)
        for wid, wexpr in WINDOWS:
            run_query(f"g_{safe}_{wid}", f"{term} {wexpr}", slicepages)


def phase_topics():
    print("== topics ==", flush=True)
    for qid, q, pg in TOPICS:
        run_query(qid, q, pg)


def phase_phrases():
    print("== phrases ==", flush=True)
    for qid, q, pg in PHRASES:
        run_query(qid, q, pg)


def phase_vendors():
    print("== vendors ==", flush=True)
    for v in VENDORS:
        safe = v.replace("-", "_")
        for wid, wexpr in WINDOWS:
            run_query(f"v_{safe}_{wid}", f"{v} {wexpr}", 2)
    run_query("v_extra_parallels", "parallels", 3)


if __name__ == "__main__":
    ph = sys.argv[1] if len(sys.argv) > 1 else "all"
    fns = {"fill": phase_fill, "giants": phase_giants, "topics": phase_topics,
           "phrases": phase_phrases, "vendors": phase_vendors, "g5": phase_g5}
    if ph == "all":
        for fn in fns.values():
            fn()
    elif ph in fns:
        fns[ph]()
    else:
        print("bilinmeyen phase:", ph)
        sys.exit(2)
