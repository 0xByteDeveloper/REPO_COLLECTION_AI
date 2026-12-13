#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
feed_dev.py — Parti bulgularını DEV C++ projesine besler.
Girdi: data/parti1_findings.jsonl (parti1_batch.py çıktısı)
Çıktı: download/DEV/src/metrics/generated_signatures.h
  - gParti1RegistryKeys[]   (HKLM alt anahtarları)
  - gParti1ArtifactFiles[]  (dosya/sürücü adları)
  - gParti1ProcessNames[]   (süreç adları)
  - gParti1MacPrefixes[]    (MAC OUI önekleri)
  - gParti1DiskModels[]    (disk modeli dizeleri)
  - gParti1VendorStrings[]  (CPUID/sanallaştırıcı marka dizeleri)
  - gParti1WmiClasses[]    (WMI sorgu sınıfları)
Filtre disiplini: yalnız sayısal/öncül kalıplara uyan imzalar; duyarsızlaştırılmış;
  toplamda üst sınırlı; kaynak repo sayısı raporlanır. Yanlış-pozitif riski olan
  serbest dizeler (ör. "vm") listelere ALINMAZ — yalnız betimsel sabitler.
"""
import json
import os
import re
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
FIND_F = os.path.join(HERE, "data", "parti1_findings.jsonl")
OUT_H = os.path.join(HERE, "..", "download", "DEV", "src", "metrics", "generated_signatures.h")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

MAX_EACH = 400  # liste başına tavan (kolay okunur başlık üretimi için)


def cesc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')


def norm(s):
    return s.strip().rstrip(".,;)")


# ------------------------------------------------------------------ D15: FP-hijyen
# Jenerik anahtarlar: her gerçek Windows PC'de mevcut — varlık-sondası olarak
# anlamsız (değer okumaları D2 kanallarında zaten yapılır). Komut-artıkları
# (PowerShell kalıntıları) repo kazıma gürültüsüdür. Havuz tazelendiğinde
# (her parti) bunlar beslemeye girmez → rapor gürültüsü azalır, imza yoğunluğu artar.
REGISTRY_FP_BLOCK = {
    # her PC'de var (değer değil varlık sinyali)
    "HARDWARE\\DESCRIPTION\\System",
    "HKLM\\HARDWARE\\DESCRIPTION\\System",
    "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
    "HKLM\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
    "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\",
    "HKLM\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\",
    "HARDWARE\\DESCRIPTION\\System\\SystemBiosVersion",
    "HKLM\\HARDWARE\\Description\\System\\SystemBiosVersion",
    "HKLM\\HARDWARE\\Description\\System \\",
    "HARDWARE\\DEVICEMAP\\Scsi",
    "HKLM\\SYSTEM\\CurrentControlSet\\Services",
    "SYSTEM\\CurrentControlSet\\Services",
    "HKLM\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion",
    "HKLM\\SYSTEM\\CurrentControlSet\\Control",
}
# komut-artığı / PowersShell kalıntısı desenleri (anahtar DEĞİL)
REGISTRY_NOISE_MARKERS = (" -Name ", "Get-Item", "Get-ChildItem", " | ", "Get-CimInstance",
                          "Format-List", "Get-WmiObject", "-Match", "-Filter")


def reg_fp_noise(v):
    """D15: jenerik anahtar (her PC'de var) ya da komut-artığı → havuza GİRMEZ."""
    norm = v.replace("HKEY_LOCAL_MACHINE", "HKLM")
    if norm in REGISTRY_FP_BLOCK or v in REGISTRY_FP_BLOCK:
        return True
    for m in REGISTRY_NOISE_MARKERS:
        if m in v:
            return True
    return False


def collect():
    reg, files, procs, macs, disks, vendors, wmi = Counter(), Counter(), Counter(), Counter(), Counter(), Counter(), Counter()
    n_repos = 0
    repos_by_table = {"registry": set(), "files": set(), "procs": set(), "macs": set(),
                      "disks": set(), "vendors": set(), "wmi": set()}

    rx_reg = re.compile(r"(?:HKLM|HKEY_LOCAL_MACHINE)\\[A-Za-z0-9 _().\\-]{4,80}")
    rx_reg2 = re.compile(r"(?:SYSTEM\\)?(?:CurrentControlSet|ControlSet[0-9]+)\\(?:Services|Enum)\\[A-Za-z0-9 _().\\-]{3,60}")
    rx_reg3 = re.compile(r"(?:HARDWARE\\(?:DESCRIPTION|DEVICEMAP|BIOS)|SOFTWARE\\(?:Oracle|VMware, Inc\\.VMware Tools))\\[A-Za-z0-9 _().\\-]{3,60}")
    rx_file = re.compile(r"\b((?:VBox|vbox|vm|VM|qemu|QEMU|xen|Xen|prl|vmci|vmware|VMM|vmm)[A-Za-z0-9_]*\.(?:sys|dll|exe|cat|inf))\b")
    rx_proc = re.compile(r"\b((?:vmtoolsd|vmwaretray|vmwareuser|vboxservice|vboxtray|qemu-ga|xenservice|prl_tools|prl_cc|vmnat|vmnetdhcp|vmware-vmx)\.exe)\b")
    rx_mac = re.compile(r"\b((?:[0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2})\b")
    rx_oui = re.compile(r"\b((?:[0-9A-Fa-f]{2}:){2}[0-9A-Fa-f]{2})\b")
    rx_disk = re.compile(r"\b((?:VBOX|VMware|VMWARE|QEMU|Virt|XEN|virtio)[A-Za-z0-9 _()\-]*(?:HARDDISK|Virtual|disk|DISK|CD|DVD)[A-Za-z0-9 _()\-]*)\b")
    rx_vendor = re.compile(r"\b((?:VMwareVMware|KVMKVMKVM|XenVMMXenVMM|VBoxVBoxVBox|Microsoft Hv|prl hyperv|VrVrVrVr|TCGTCGTCG|lrpepyh vr)[A-Za-z ]{0,12})\b")
    rx_wmi = re.compile(r"\b(Win32_[A-Za-z]+)\b")

    for line in open(FIND_F, encoding="utf-8"):
        try:
            j = json.loads(line)
        except Exception:
            continue
        if j.get("error"):
            continue
        fam = j.get("families") or j.get("techniques") or {}
        if not fam:
            continue
        n_repos += 1
        repo = j.get("repo", "?")
        blob = []
        for f, evs in fam.items():
            for ev in evs:
                blob.append(ev.get("snippet", ""))
        text = "\n".join(blob)
        text = text.replace("\\\\", "\\")  # C kaçışlı çift-\ → tek-\ normalleştirme
        for m in rx_reg.findall(text) + rx_reg2.findall(text) + rx_reg3.findall(text):
            if reg_fp_noise(m):
                continue  # D15: jenerik/komut-artığı — havuza girmez
            v = norm(m).split(" (")[0].rstrip(" (").strip()
            if 8 <= len(v) <= 90 and "\\" in v:
                reg[v] += 1; repos_by_table["registry"].add(repo)
        for m in rx_file.findall(text):
            files[norm(m)] += 1; repos_by_table["files"].add(repo)
        for m in rx_proc.findall(text):
            procs[norm(m)] += 1; repos_by_table["procs"].add(repo)
        for m in rx_mac.findall(text):
            v = norm(m)
            if len(v) == 17:
                macs[v] += 1; repos_by_table["macs"].add(repo)
        for m in rx_disk.findall(text):
            v = norm(m).split("(")[0].strip()
            if 4 <= len(v) <= 32 and any(k in v for k in ("VBOX", "VMware", "VMWARE", "QEMU", "Virt", "virt", "XEN")):
                disks[v] += 1; repos_by_table["disks"].add(repo)
        for m in rx_vendor.findall(text):
            v = norm(m).strip()
            if 3 <= len(v) <= 20:
                vendors[v] += 1; repos_by_table["vendors"].add(repo)
        for m in rx_wmi.findall(text):
            wmi[norm(m)] += 1; repos_by_table["wmi"].add(repo)
    return (reg, files, procs, macs, disks, vendors, wmi), n_repos, repos_by_table


def emit():
    (reg, files, procs, macs, disks, vendors, wmi), n_repos, rt = collect()

    def arr_c(name, items, min_count=1, transform=None):
        top = [(transform(s) if transform else s, c) for s, c in items.most_common(MAX_EACH * 3)
               if c >= min_count]
        seen, uniq = set(), []
        for s, c in top:
            k = s.lower()
            if k not in seen:
                seen.add(k); uniq.append((s, c))
            if len(uniq) >= MAX_EACH:
                break
        lines = ",\n".join(f'    "{cesc(s)}"' for s, c in uniq)
        out = f"static const char* {name}[] = {{\n{lines}\n}};\n"
        return out, len(uniq)

    oui = lambda s: s[:8].upper()

    h = []
    h.append("//generated_signatures.h — feed_dev.py üretimidir (ELLE DEĞİŞTİRME).")
    h.append("//Kaynak: data/parti1_findings.jsonl | repo: " + str(n_repos))
    h.append("//Üretim: parti besleme protokolü (DEV/README.md) — her parti yenilenir.")
    h.append("#pragma once")
    a, n1 = arr_c("gParti1RegistryKeys", reg)
    b, n2 = arr_c("gParti1ArtifactFiles", files)
    c, n3 = arr_c("gParti1ProcessNames", procs)
    d, n4 = arr_c("gParti1MacPrefixes", macs, transform=oui)
    e, n5 = arr_c("gParti1DiskModels", disks)
    f, n6 = arr_c("gParti1VendorStrings", vendors)
    g, n7 = arr_c("gParti1WmiClasses", wmi)
    for x in (a, b, c, d, e, f, g):
        h.append(x)
    h.append(f"static constexpr int gParti1Counts[7] = {{{n1},{n2},{n3},{n4},{n5},{n6},{n7}}};")

    os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
    open(OUT_H, "w", encoding="utf-8").write("\n".join(h) + "\n")
    print(f"[feed_dev] {OUT_H} yazıldı: registry={n1} files={n2} procs={n3} mac={n4} "
          f"disk={n5} vendor={n6} wmi={n7} | bulgulu repo={n_repos}")
    print(f"[feed_dev] kaynak repo sayma: " +
          ", ".join(f"{k}={len(v)}" for k, v in rt.items()))


if __name__ == "__main__":
    emit()
