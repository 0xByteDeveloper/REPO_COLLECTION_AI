#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_parti_report.py — GENEL parti rapor üreticisi (parti13_report.md, ...).
Önceden her parti için elle yazılan build_partiN_report.py betiklerinin yerini alır:
    python3 build_parti_report.py <N> [--deep "paralel-derin-iş metni"] [--final]
Dilim: done.txt satır (N-1)*2000+1 .. N*2000. İstatistikler findings.jsonl'den.
Çıktı: download/partiN_report.md
"""
import argparse
import json
import os
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
FIND = os.path.join(HERE, "data", "parti1_findings.jsonl")
DONE = os.path.join(HERE, "data", "parti1_done.txt")
STATUS_F = os.path.join(HERE, "data", "parti1_status.json")
PART_SIZE = 2000
POOL = 60676

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

FAMILY_DESC = {
    "brand_strings": "VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen)",
    "hwid_spoof": "HWID/parmak izi değiştirme (spoof tarafı)",
    "timing": "Zamanlama sezgileri (GetTickCount/QPC/Sleep)",
    "disk_bios": "Sanal disk/BIOS model dizileri",
    "vm_region_strings": "VM/korumalı bölge karakter dizileri",
    "cpuid_hypervisor": "CPUID hypervisor yaprağı (0x40000000-03)",
    "process_window": "Süreç/pencere sayımı",
    "hypercall": "Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall)",
    "descriptor_tables": "Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR)",
    "rdtsc": "RDTSC zamanlama taraması",
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("parti", type=int, help="parti numarası (13, 14, ...)")
    ap.add_argument("--deep", default="", help="paralel derin iş bölümü (markdown)")
    ap.add_argument("--final", action="store_true", help="FINAL durum satırı")
    args = ap.parse_args()

    n = args.parti
    lo, hi = (n - 1) * PART_SIZE + 1, n * PART_SIZE     # 1-tabanlı satır aralığı

    done_lines = [l.strip() for l in open(DONE, encoding="utf-8") if l.strip()]
    total = len(done_lines)
    if total < hi:
        print(f"[!] done={total} < {hi} — parti {n} henüz bitmemiş olabilir", file=sys.stderr)
    seg_repos = set(done_lines[lo - 1:hi])

    fams = defaultdict(set)
    rich = []
    bulgulu = set()
    prev_bulgulu = set()
    prev_hi = (n - 1) * PART_SIZE
    with open(FIND, encoding="utf-8") as f:
        for line in f:
            try:
                d = json.loads(line)
            except Exception:
                continue
            r = d.get("repo", "")
            fl = d.get("families") or []
            if not fl:
                continue
            # kümülatif: parti bitişine kadarki tüm kayıtlar (işleme sırası ≈ done sırası
            # olmadığından dilim üyeliğiyle sınırlarız — önceki partiler için repo seti)
            if r in seg_repos:
                bulgulu.add(r)
                for fam in fl:
                    fams[fam].add(r)
                if len(fl) >= 5:
                    rich.append((r, len(fl)))
            elif r in set(done_lines[:prev_hi]):
                prev_bulgulu.add(r)

    kum = len(prev_bulgulu | bulgulu)
    st = {}
    try:
        st = json.load(open(STATUS_F, encoding="utf-8"))
    except Exception:
        pass
    last_repo = done_lines[min(hi, total) - 1] if total else "?"

    fam_rows = sorted(((len(rs), fam) for fam, rs in fams.items()), reverse=True)
    rich_rows = sorted(rich, key=lambda x: -x[1])[:8]

    out = []
    out.append(f"# Parti {n} Raporu (repo {lo}-{hi}) — Zincir Devam\n")
    durum = "FINAL" if args.final or total >= hi else "ARA"
    out.append(f"> Durum: {durum} — işlenen toplam {total}/{POOL}, "
               f"Parti-{n} dilim bulgulu repo {len(bulgulu)}\n")

    out.append("\n## Segment istatistikleri\n")
    out.append("| Ölçüm | Değer |\n| --- | --- |")
    out.append(f"| İşlenen toplam (havuz) | {total} / {POOL} |")
    out.append(f"| Parti-{n} dilim işlenen | {len(seg_repos)} |")
    out.append(f"| Parti-{n} bulgulu repo | **{len(bulgulu)}** |")
    out.append(f"| Kümülatif bulgulu repo | **{kum}** (net +{kum - len(prev_bulgulu)}) |")
    out.append(f"| Aile kapsamı (bulgulu) | {len(fams)} / 17 |")
    out.append(f"| Zengin repo (≥5 aile) | {len(rich)} |")
    out.append(f"| Son repo (dilim) | {last_repo} |\n")

    out.append("\n### Aile dağılımı (aile → bulgulu repo sayısı)\n")
    out.append("| Aile | Bulgulu repo |\n| --- | --- |")
    for cnt, fam in fam_rows[:10]:
        desc = FAMILY_DESC.get(fam, fam)
        out.append(f"| {desc} | {cnt} |")
    out.append("")

    out.append("\n### En zengin repolar (≥5 aile — ilk sıralar)\n")
    out.append("| Repo | Aile |\n| --- | --- |")
    for r, nf in rich_rows:
        out.append(f"| {r} | {nf} |")
    out.append("")

    if args.deep:
        out.append(f"\n## Paralel derin iş (bu partinin turu)\n\n{args.deep}\n")

    out.append("\n## Zincir durumu\n")
    parts = []
    for p in range(3, n + 1):
        if p == n:
            parts.append(f"**P{n}: {len(bulgulu)}**")
        else:
            parts.append(f"P{p}: ?")
    out.append(f"Kümülatif bulgulu **{kum}**. Parti {n + 1} koşuyor (hedef {(n + 1) * PART_SIZE}).\n")
    out.append("Sürücüler: parti_loop (zincir) + push_loop (~10 dk push) — sandbox geri "
               "dönüşümlerinde done.txt'ten kaldığı yerden yeniden başlatılır.\n")

    outpath = os.path.join(HERE, "..", "download", f"parti{n}_report.md")
    with open(outpath, "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    print(f"yazıldı: {outpath}")
    print(f"  dilim bulgulu={len(bulgulu)}  kümülatif={kum}  aile={len(fams)}  zengin={len(rich)}")


if __name__ == "__main__":
    main()
