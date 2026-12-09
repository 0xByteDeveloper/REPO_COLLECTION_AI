#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_expand2.py — Vn+2 turu IKINCI SIÇRAMA taramalari (firstscan havuzunu ~2x buyutur).
Kullanim: python3 gh_expand2.py <phase>   phase: readme|langs|topics2|stars|fill2|windows2|phrases2|intl2|all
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

# ---------- README ailesi: in:readme (isim+aciklama+topic disinda TAMAMEN yeni yuzey) ----------
RM_BOTH = [  # hem best-match hem yildiz sirali (tamamlarin tamamlari)
    "vm detection", "virtual machine detection", "anti-vm", "anti-sandbox",
    "sandbox evasion", "anticheat", "anti-cheat", "hwid spoofer",
]
RM_ONE = [
    ("vmware detection", 5), ("detect vmware", 3),
    ("virtualbox detection", 5), ("detect virtualbox", 3),
    ("qemu detection", 4), ("kvm detection", 3),
    ("hypervisor detection", 5), ("hyper-v detection", 2), ("xen detection", 2),
    ("anti sandbox", 3), ("sandbox detection", 5),
    ("anti-debug", 5), ("anti-debugging", 5), ("hwid", 5),
    ("vm escape", 4), ("vmprotect", 5), ("themida", 3),
    ("al-khaser", 2), ("pafish", 2), ("vmaware", 2),
]

# ---------- Dil dilimleri: ayni terimler, ayri diller ----------
LANGS = [
    ("vm detection", "C", 5), ("vm detection", "C++", 5), ("vm detection", "C#", 3),
    ("vm detection", "Python", 3), ("vm detection", "Rust", 2), ("vm detection", "Go", 2),
    ("vm detection", "Assembly", 2), ("vm detection", "PowerShell", 1),
    ("anti-vm", "C", 3), ("anti-vm", "C++", 3), ("anti-vm", "C#", 2),
    ("anti-vm", "Python", 2), ("anti-vm", "Rust", 1),
    ("anti-sandbox", "C", 3), ("anti-sandbox", "C++", 2), ("anti-sandbox", "Python", 2),
    ("sandbox evasion", "C", 3), ("sandbox evasion", "C++", 3),
    ("sandbox evasion", "Python", 2), ("sandbox evasion", "Go", 2),
    ("anti-debug", "C", 3), ("anti-debug", "C++", 3), ("anti-debug", "Assembly", 2),
    ("anticheat", "C++", 5), ("anticheat", "C#", 5), ("anticheat", "Rust", 3),
    ("anticheat", "Go", 2), ("anti-cheat", "C#", 3),
    ("hwid spoofer", "C++", 3), ("hwid spoofer", "C#", 2),
    ("vm escape", "C", 2), ("vm escape", "C++", 2),
]

# ---------- Yeni topic etiketleri ----------
TOPICS2 = [
    ("kvm", 10), ("hyper-v", 5), ("xen", 5), ("vm", 10), ("virtualmachine", 3),
    ("hwid-spoofer", 2), ("spoofer", 3), ("cheat", 5), ("game-hacking", 3),
    ("anti-tamper", 2), ("unpacker", 2), ("unpacking", 2), ("themida", 1),
    ("anticheat-bypass", 1), ("emulator-detection", 1), ("vm-detect", 1),
    ("detect-vm", 1), ("parallels", 2), ("virtualization-security", 1),
    ("rootkit", 3), ("anti-rootkit", 1), ("hypervisor-from-scratch", 1),
    ("vt-x", 1), ("intel-vtx", 1), ("qemu-kvm", 1), ("malware-evasion", 2),
]

# ---------- Yildiz aralik dilimleri: buyik toplularin gorunmeyen kuyrugu ----------
STAR_SLICES = [
    # (bazi_terim, [(aralik, sayfa), ...])
    ("topic:sandbox", [("stars:0", 10), ("stars:1..10", 10), ("stars:11..100", 10),
                        ("stars:101..1000", 8), ("stars:>1000", 3)]),
    ("topic:virtual-machine", [("stars:0", 10), ("stars:1..10", 10), ("stars:11..100", 10),
                                ("stars:101..1000", 5), ("stars:>1000", 3)]),
    ("topic:virtualization", [("stars:0", 10), ("stars:1..10", 10),
                              ("stars:11..100", 8), ("stars:>100", 3)]),
    ("topic:qemu", [("stars:0", 10), ("stars:1..10", 10), ("stars:11..100", 8),
                     ("stars:>100", 3)]),
    ("topic:vm", [("stars:0", 8), ("stars:1..10", 8)]),
    ("topic:hypervisor", [("stars:0", 5), ("stars:1..10", 5)]),
    ("topic:anticheat", [("stars:0", 5), ("stars:1..10", 5)]),
    ("topic:anti-cheat", [("stars:0", 5), ("stars:1..10", 5)]),
    ("topic:evasion", [("stars:0", 3), ("stars:1..10", 3)]),
    ("topic:vmprotect", [("stars:0", 3), ("stars:1..10", 3)]),
    ("过检测", [("stars:0", 10), ("stars:1..10", 10), ("stars:11..100", 5), ("stars:>100", 2)]),
    ("hwid spoofer", [("stars:0", 5), ("stars:1..10", 5)]),
    ("hwid", [("stars:0", 5), ("stars:1..10", 5)]),
    ("anticheat", [("stars:0", 5), ("stars:1..10", 5)]),
    ("anti-cheat", [("stars:0", 5), ("stars:1..10", 5)]),
    ("sandbox evasion", [("stars:0", 5), ("stars:1..10", 5)]),
]

# ---------- Eksik kuyruklari 1000-sonuca tamamla ----------
FILL2 = [
    ("virtual machine detection", 10), ("anti-vm", 10), ("sandbox evasion", 10),
    ("hypervisor detection", 10), ("qemu detection", 3), ("kvm detection", 3),
    ("hyper-v detection", 3), ("xen detection", 5), ("vm escape", 10),
    ("vm bypass", 5), ("bypass vm detection", 3), ("anti-vm bypass", 3),
    ("anticheat bypass", 5), ("anticheat detection", 5),
    ("vm fingerprint", 5), ("vm check", 5), ("vm aware", 5), ("vm checker", 3),
    ("antidetect", 5), ("anti-detect", 5), ("antivm", 2),
    ("hwid", 10), ("hwid spoofer", 10), ("vmprotect", 10), ("themida", 5),
    ("devirtualize", 3), ("hide vmware", 3), ("hide virtualbox", 3),
    ("hardened loader", 3), ("emulator detection", 3), ("wine detection", 2),
    ("is virtual machine", 2), ("running in a vm", 2), ("running inside vm", 1),
    ("vm artifacts", 2),
]

# ---------- Olusturma pencereleri (kalan buyuk terimler) ----------
WINDOWS2 = [
    ("hwid spoofer", "created:<2022", 3), ("hwid spoofer", "created:2022..2024", 3),
    ("hwid spoofer", "created:>=2025", 3),
    ("sandbox evasion", "created:<2020", 3), ("sandbox evasion", "created:2020..2023", 3),
    ("sandbox evasion", "created:>=2024", 3),
    ("anti-vm", "created:<2019", 3), ("anti-vm", "created:2019..2022", 3),
    ("anti-vm", "created:>=2023", 3),
    ("vm escape", "created:<2022", 3), ("vm escape", "created:>=2022", 3),
    ("vmprotect", "created:>=2024", 3), ("vmprotect", "created:<2020", 3),
    ("hwid", "created:>=2024", 3), ("hwid", "created:2020..2023", 3),
    ("antidetect", "created:>=2024", 2), ("antidetect", "created:<2022", 2),
]

# ---------- Yeni ifade aileleri: anticheat vendorlari, spoofer, stealth, teknik terimler ----------
PHRASES2 = [
    ("easy anti cheat", 5), ("easyanticheat", 3), ("battleye", 5),
    ("battleye bypass", 3), ("eac bypass", 3), ("vanguard anticheat", 3),
    ("vanguard bypass", 2), ("faceit anticheat", 2), ("faceit bypass", 2),
    ("kernel anticheat", 3), ("anticheat research", 2), ("anticheat evasion", 3),
    ("kernel cheat", 3), ("cheat driver", 3), ("dma cheat", 2), ("pcileech", 2),
    ("kmbox", 1), ("driver mapper", 2), ("driver bypass", 2),
    ("hwid ban", 3), ("hwid changer", 3), ("serial spoofer", 2),
    ("smbios spoofer", 2), ("disk serial spoofer", 1), ("mac spoofer", 2),
    ("temporary spoofer", 1), ("permanent spoofer", 1), ("gpu spoofer", 1),
    ("stealth hypervisor", 3), ("hidden hypervisor", 2), ("invisible hypervisor", 1),
    ("hide hypervisor", 2), ("cpuid hypervisor", 2), ("rdtsc", 2),
    ("rdtsc detection", 1), ("sidt", 1), ("sgdt", 1), ("vm fingerprinting", 2),
]

# ---------- Uluslararasi: JP / KR / RU / ES / FR / DE / PT / CN ----------
INTL2 = [
    ("仮想マシン 検出", 2), ("仮想環境 検出", 1), ("仮想マシン 検知", 1),
    ("アンチチート", 2), ("チート対策", 1),
    ("가상머신 탐지", 2), ("가상머신 감지", 1), ("가상화 감지", 1), ("안티치트", 1),
    ("обнаружение виртуальной машины", 2), ("античит", 3), ("обход античита", 2),
    ("анти отладка", 1), ("детектор виртуальной машины", 1),
    ("detección máquina virtual", 1), ("détection machine virtuelle", 1),
    ("virtuelle maschine erkennung", 1),
    ("虚拟机 逃逸", 2), ("沙箱逃逸", 2), ("反调试", 2), ("反虚拟机", 2),
]


def done_set():
    if not os.path.exists(DONE):
        return set()
    with open(DONE, "r", encoding="utf-8") as f:
        return set(x.strip() for x in f if x.strip())


def run_query(qid, q, pages, sort=None):
    done = done_set()
    if qid in done:
        print(f"  [atlandi] {qid}", flush=True)
        return
    got = 0
    total = 0
    with open(EXP, "a", encoding="utf-8") as out:
        for page in range(1, pages + 1):
            params = {"q": q, "per_page": 100, "page": page}
            if sort:
                params["sort"] = sort
                params["order"] = "desc"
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
    print(f"  {qid}: q='{q}'{' sort=' + sort if sort else ''} total={total} alinan={got}", flush=True)


def _safe(s):
    return "".join(c if c.isalnum() else "_" for c in s)[:40]


def phase_readme():
    print("== readme (in:readme yuzeyi) ==", flush=True)
    for t in RM_BOTH:
        s = _safe(t)
        run_query(f"r2_rm_{s}_best", f"{t} in:readme", 10)
        run_query(f"r2_rm_{s}_stars", f"{t} in:readme", 10, "stars")
    for t, pg in RM_ONE:
        run_query(f"r2_rm_{_safe(t)}_one", f"{t} in:readme", pg)


def phase_langs():
    print("== langs ==", flush=True)
    for t, lg, pg in LANGS:
        run_query(f"r2_l_{_safe(t)}_{_safe(lg)}", f"{t} language:{lg}", pg)


def phase_topics2():
    print("== topics2 ==", flush=True)
    for t, pg in TOPICS2:
        run_query(f"r2_t2_{_safe(t)}", f"topic:{t}", pg)


def phase_stars():
    print("== stars (kuyruk dilimleri) ==", flush=True)
    for base, slices in STAR_SLICES:
        bs = _safe(base)
        for rng, pg in slices:
            run_query(f"r2_s_{bs}_{_safe(rng)}", f"{base} {rng}", pg)


def phase_fill2():
    print("== fill2 ==", flush=True)
    for t, pg in FILL2:
        run_query(f"r2_f2_{_safe(t)}", t, pg)


def phase_windows2():
    print("== windows2 ==", flush=True)
    for t, w, pg in WINDOWS2:
        run_query(f"r2_w2_{_safe(t)}_{_safe(w)}", f"{t} {w}", pg)


def phase_phrases2():
    print("== phrases2 ==", flush=True)
    for t, pg in PHRASES2:
        run_query(f"r2_p2_{_safe(t)}", t, pg)


def phase_intl2():
    print("== intl2 ==", flush=True)
    for t, pg in INTL2:
        run_query(f"r2_i2_{_safe(t)}", t, pg)


if __name__ == "__main__":
    ph = sys.argv[1] if len(sys.argv) > 1 else "all"
    fns = {"readme": phase_readme, "langs": phase_langs, "topics2": phase_topics2,
           "stars": phase_stars, "fill2": phase_fill2, "windows2": phase_windows2,
           "phrases2": phase_phrases2, "intl2": phase_intl2}
    if ph == "all":
        for fn in fns.values():
            fn()
    elif ph in fns:
        fns[ph]()
    else:
        print("bilinmeyen phase:", ph)
        sys.exit(2)
