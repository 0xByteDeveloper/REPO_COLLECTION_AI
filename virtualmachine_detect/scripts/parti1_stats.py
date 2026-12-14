#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
parti1_stats.py — parti bulgularını özetler (rapor ve defter için).
Girdi: data/parti1_findings.jsonl  Çıktı: stdout özeti (markdown parçaları).
Kullanım: python3 parti1_stats.py [--jsonl data/parti1_findings.jsonl]
"""
import argparse
import json
import os
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jsonl", default=os.path.join(HERE, "data", "parti1_findings.jsonl"))
    args = ap.parse_args()

    n_total = n_err = n_hit = 0
    fam_hist = Counter()
    fam_repos = Counter()
    top_repos = []
    bytes_sum = files_sum = 0
    novel = Counter()      # aile → repo (yeni sinyal taşıyan repolar)
    kept = 0

    for line in open(args.jsonl, encoding="utf-8"):
        try:
            j = json.loads(line)
        except Exception:
            continue
        if j.get("error"):
            n_err += 1
            continue
        n_total += 1
        fam = j.get("families") or {}
        files_sum += j.get("files_scanned", 0) or 0
        bytes_sum += j.get("bytes", 0) or 0
        kept += j.get("source_kept", 0) or 0
        nf = j.get("n_families", 0)
        if nf > 0:
            n_hit += 1
            top_repos.append((nf, j.get("repo"), j.get("stars"), fam))
        for f, evs in fam.items():
            fam_hist[f] += 1
            fam_repos[f] += 1
            for ev in evs:
                novel[(f, ev.get("snippet", "")[:60])] += 1

    top_repos.sort(reverse=True)
    print(f"## Parti özeti (veri: {os.path.basename(args.jsonl)})\n")
    print(f"- İşlenen repo: **{n_total}** (hata: {n_err}, bulgulu: {n_hit} "
          f"(%{100*n_hit//max(1,n_total)}))")
    print(f"- Taranan dosya: {files_sum:,} | İndirilen: {bytes_sum/1e6:.1f} MB | "
          f"Kaynağı korunan dosya: {kept}")
    print(f"- Aile kapsamı: {len(fam_hist)}/17")
    print("\n### Aile dağılımı (kaç repoda o aileden kanıt var)\n")
    for f, c in fam_hist.most_common():
        print(f"- {f}: {c}")
    print("\n### En zengin repolar (aile sayısına göre)\n")
    for nf, repo, stars, fam in top_repos[:12]:
        print(f"- **{repo}** ({stars}★): {nf} aile")
    print("\n### Aile başına örnek kanıt (ilk 2)\n")
    seen_fam = set()
    for line in open(args.jsonl, encoding="utf-8"):
        try:
            j = json.loads(line)
        except Exception:
            continue
        for f, evs in (j.get("families") or {}).items():
            if f in seen_fam or not evs:
                continue
            seen_fam.add(f)
            print(f"- **{f}** — {j.get('repo')}:")
            for ev in evs[:2]:
                sn = (ev.get("snippet") or "").strip().replace("|", "\\|")[:90]
                print(f"  - `{ev.get('file')}:{ev.get('line')}` — {sn}")


if __name__ == "__main__":
    main()
