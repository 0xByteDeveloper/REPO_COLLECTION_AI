#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_codesearch_discover.py — Vn+3 turu: GithubEater KOD-ICI arama keşfi.
data/raw_*.json + expand_raw.jsonl'deki repolarin METADATA'sinda gecmeyen,
ama KAYNAK KODUNDA VM tespit imzalari barindiran repolari bulur.
Kesintiye dayanikli: data/codesearch_done.txt + data/codesearch_raw.jsonl.
Token: scripts/.gh_token (hicbir ciktiya yazilmaz).
"""
import json
import os
import sys
import time
from urllib.parse import quote

HERE = os.path.dirname(os.path.abspath(__file__))
GE = os.path.join(HERE, "ai_tools", "GithubEater")
sys.path.insert(0, GE)
from gh_lib import GH  # noqa: E402

DATA = os.path.join(HERE, "data")
OUT = os.path.join(DATA, "codesearch_raw.jsonl")
DONE = os.path.join(DATA, "codesearch_done.txt")
TOKEN = open(os.path.join(HERE, ".gh_token")).read().strip()

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass


# ---------- tek sayfalik yuksek kesiflik sorgular (imza bazli) ----------
QUERIES = [
    # CPUID hypervisor vendor imzalari (en yuksek kesinlik)
    ("vmxh_c",        "VMXh language:c"),
    ("vmxh_cpp",      "VMXh language:c++"),
    ("vmxh_asm",      "VMXh language:assembly"),
    ("cpuid_vmware",  "VMwareVMware"),
    ("cpuid_kvm",     "KVMKVMKVM"),
    ("cpuid_xen",     "XenVMMXenVMM"),
    ("cpuid_vbox",    "VBoxVBoxVBox"),
    ("cpuid_hyperv",  "Microsoft Hv language:c"),
    ("cpuid_prl",     "prl hyperv language:c"),
    # I/O port kapis (backdoor)
    ("port_5658",     "0x5658 language:assembly"),
    ("port_5658c",    "0x5658 language:c"),
    ("port_vmx",      "in VMXh language:assembly"),
    # zamanlama / talimat taramalari
    ("rdtsc_vm",      "rdtsc vmware language:c++"),
    ("sidt_detect",   "sidt detection language:c"),
    ("sgdt_vm",       "sgdt vmware language:c"),
    # surucu / dosya artiklari
    ("art_vboxmouse", "VBoxMouse.sys"),
    ("art_vboxguest", "VBoxGuest language:c"),
    ("art_vmtoolsd",  "vmtoolsd language:c++"),
    ("art_vboxservice","VBoxService detect language:c++"),
    ("art_qemuga",    "qemu-ga language:c"),
    # kayit defteri anahtarlari
    ("reg_vbox",      "VBoxDrv"),
    ("reg_vmware_svc","vmtoolsd CurrentControlSet language:c"),
    ("reg_bios",      "System BIOS vmware language:c++"),
    # MAC adresi onekleri (sanal kart imzalari)
    ("mac_vmware1",   "00:0C:29"),
    ("mac_vmware2",   "00:50:56"),
    ("mac_vbox",      "08:00:27"),
    ("mac_hyper",     "00:15:5d"),
    # SMBIOS / DMI / firmware
    ("fw_table",      "GetSystemFirmwareTable vmware language:c"),
    ("dmi_vbox",      "VirtualBox DMI language:c"),
    # kavram terimleri (kod icinde acikca gecen)
    ("term_antivm_py","anti-vm language:python"),
    ("term_antivm_c","anti-vm language:c++"),
    ("term_vmdet_rs", "vm detection language:rust"),
    ("term_vmdet_cs", "vm detection language:c#"),
    ("term_antivm_js","anti-vm language:javascript"),
    ("term_sandbox_rb","vm detection language:ruby"),
]


def main():
    done = set()
    if os.path.exists(DONE):
        done = {l.strip() for l in open(DONE) if l.strip()}
    gh = GH(token=TOKEN, log=lambda m: print(m, flush=True))

    n_new = 0
    for key, q in QUERIES:
        if key in done:
            continue
        try:
            st, d, _ = gh.get(f"/search/code?q={quote(q)}&per_page=100&page=1",
                               pool="code_search")
        except Exception as e:
            print(f"[{key}] istisna: {e}", flush=True)
            time.sleep(10)
            continue
        if st != 200:
            print(f"[{key}] HTTP {st}: {str(d)[:150]}", flush=True)
            time.sleep(20)
            continue
        items = d.get("items", [])
        total = d.get("total_count", 0)
        recs = []
        for it in items:
            repo = (it.get("repository") or {})
            fn = repo.get("full_name")
            if not fn:
                continue
            recs.append({
                "full_name": fn,
                "html_url": repo.get("html_url"),
                "description": repo.get("description"),
                "stars": repo.get("stargazers_count"),
                "language": repo.get("language"),
                "pushed_at": repo.get("pushed_at"),
                "code_query": q,
                "code_path": it.get("path"),
                "code_fragment": None,
                "origin": "code_search",
            })
        with open(OUT, "a", encoding="utf-8") as f:
            for r in recs:
                f.write(json.dumps(r, ensure_ascii=False) + "\n")
        with open(DONE, "a", encoding="utf-8") as f:
            f.write(key + "\n")
        n_new += len(recs)
        print(f"[{key}] '{q}' total={total} -> +{len(recs)} kayit", flush=True)
    print(f"Bitti: +{n_new} kod-arama kaydi", flush=True)


if __name__ == "__main__":
    main()
