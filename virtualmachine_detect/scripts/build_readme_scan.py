#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_readme_scan.py — Vn-J6: efsane repolarin README'lerini ceker,
VM tespit yontem aileleri anahtar kelime taramasi yapar -> data/techniques.json
Sonuc guided.md 'Aşama 2 Tohum Tablosu' bolumunde kullanilir.
"""
import json
import os
import sys
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
OUT = os.path.join(DATA, "techniques.json")

sys.path.insert(0, HERE)

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

with open(os.path.join(HERE, ".gh_token"), "r", encoding="utf-8") as f:
    TOKEN = f.read().strip()

REPOS = [
    "ayoubfaouzi/al-khaser",
    "a0rtega/pafish",
    "NotRequiem/VMAware",
    "KiExitDispatcher/GoDefender",
    "IgorKorkin/HypervisorsDetection",
    "hfiref0x/VBoxHardenedLoader",
    "hzqst/VmwareHardenedLoader",
    "zhaodice/qemu-anti-detection",
]

# (teknik ailesi, anahtar kelimeler)
TECH = [
    ("CPUID imza/yapraklari", ["cpuid", "leaf 0x40000000", "hypervisor bit", "kvmkvm", "vmwarevmware", "vboxvbox"]),
    ("Zamanlama / RDTSC", ["rdtsc", "rdtscp", "queryperformancecounter", "timing", "tsc"]),
    ("SIDT/SGDT/SLDT/STR", ["sidt", "sgdt", "sldt", "str instruction", "descriptor table"]),
    ("MAC OUI", ["mac address", "00:0c:29", "00:50:56", "08:00:27", "00:15:5d", "52:54:00", "oui"]),
    ("Kayit defteri", ["registry", "hklm", "regopenkey", "reg query"]),
    ("Dosya/surucu artefaktlari", ["vmtoolsd", "vboxservice", "vboxtray", "vmci.sys", "vboxguestadditions", "qemu-ga", "prl_tools", "vmtools"]),
    ("SMBIOS/BIOS/DMI", ["smbios", "dmi", "bios serial", "firmware tables", "rsdt", "fadt"]),
    ("WMI sorgulari", ["wmi", "win32_computersystem", "win32_bios", "win32_processor"]),
    ("Disk/GPU parmak izi", ["disk serial", "disk model", "nvme", "graphics", "gpu", "adapter"]),
    ("Hyper-V enlightenments", ["enlightenment", "hyper-v", "hyperv", "vid"]),
    ("Paravirtual cihazlar", ["virtio", "vsock", "vmci", "channel"]),
    ("Debugger tespiti", ["isdebuggerpresent", "beingdebugged", "dr7", "ntqueryinformationprocess", "checkremotedebuggerpresent", "debug"]),
    ("Sandbox/uyku hilesi", ["sleep", "sleep skew", "sandbox", "recent docs", "user activity"]),
    ("Introspection (disaridan bakis)", ["introspection", "libvmi", "drakvuf", "vmi"]),
]


def fetch_readme(full):
    url = f"https://api.github.com/repos/{full}/readme"
    req = urllib.request.Request(url, headers={
        "Accept": "application/vnd.github.raw+json",
        "User-Agent": "repo-collection-research/1.0",
        "Authorization": "Bearer " + TOKEN,
    })
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return r.read().decode("utf-8", errors="replace")
    except Exception as e:
        print(f"  {full}: alinamadi ({e})", flush=True)
        return ""


def main():
    result = {}
    for repo in REPOS:
        text = fetch_readme(repo).lower()
        result[repo] = {"readme_len": len(text), "tech": {}}
        for family, keys in TECH:
            hits = sum(1 for k in keys if k in text)
            result[repo]["tech"][family] = hits
        found = sum(1 for v in result[repo]["tech"].values() if v > 0)
        print(f"  {repo}: README {len(text)} karakter, {found}/{len(TECH)} teknik ailesine deginiyor", flush=True)
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(result, f, ensure_ascii=False, indent=1)
    print(f"-> {OUT}", flush=True)


if __name__ == "__main__":
    main()
