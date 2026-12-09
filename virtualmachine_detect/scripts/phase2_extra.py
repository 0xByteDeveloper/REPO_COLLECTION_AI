#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
phase2_extra.py — Aşama 2 ek tur: kod-arama keşfinden seçilen alan-uyumlu
adayları phase2_extract.process_repo ile işler (bulgulara ekler).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GE = os.path.join(HERE, "ai_tools", "GithubEater")
sys.path.insert(0, GE)
sys.path.insert(0, HERE)
from gh_lib import GH  # noqa: E402
from phase2_extract import process_repo, pool_index  # noqa: E402

DATA = os.path.join(HERE, "data")
FIND_F = os.path.join(DATA, "phase2_findings.jsonl")
DONE_F = os.path.join(DATA, "phase2_done.txt")
TOKEN = open(os.path.join(HERE, ".gh_token")).read().strip()

CANDIDATES = [
    "nodirumurkulov/sandbox-artifact-detector",
    "sbremner/SampleLoader",
    "kernelstub/Chimera",
    "PacktPublishing/Malware-Development-for-Ethical-Hackers",
    "C1ph3rX13/variant",
    "sandboxie/sandboxie",
    "cert-ee/cuckoo3",
    "alichtman/malware-techniques",
    "HyperDbg/HyperDbg",
    "dmarov/chamd",
    "claudiouzelac/rootkit.com",
    "9176324/Daat",
]

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass


def main():
    idx = pool_index()
    done = {l.strip() for l in open(DONE_F) if l.strip()}
    gh = GH(token=TOKEN, log=lambda m: print(m, flush=True))
    for fn in CANDIDATES:
        if fn in done:
            continue
        try:
            res = process_repo(gh, fn, idx.get(fn) or {})
        except Exception as e:
            res = {"repo": fn, "error": str(e)}
        with open(FIND_F, "a", encoding="utf-8") as f:
            f.write(json.dumps(res, ensure_ascii=False) + "\n")
        with open(DONE_F, "a", encoding="utf-8") as f:
            f.write(fn + "\n")
        print(f"[{fn}] {res.get('n_families', 0)} aile · "
              f"{res.get('files_scanned', 0)} dosya · {res.get('bytes', 0) // 1024} KB",
              flush=True)
    print("ek tur tamam", flush=True)


if __name__ == "__main__":
    main()
