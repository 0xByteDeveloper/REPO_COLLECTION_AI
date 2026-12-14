#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_parti1_report.py — parti1_report.md üretir (download/ altına).
Bölümler: (1) dinamik istatistik (parti1_stats.py çıktısı),
(2) elle kazınmış derin-okuma öğrenimleri (üst repolardan yeni teknikler + DEV'e beslenenler),
(3) parti defteri özeti + sonraki adım.
Kullanım: python3 build_parti1_report.py [--final]
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
STATS = os.path.join(HERE, "parti1_stats.py")
OUT = os.path.join(HERE, "..", "download", "parti1_report.md")
STATUS_F = os.path.join(HERE, "data", "parti1_status.json")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

LEARNINGS = """### Bu oturumda derin okumadan öğrenilen ve DEV'e BESLENEN yeni teknikler

| # | Yeni teknik | Kanıt repo (dosya) | DEV'te yeri |
| --- | --- | --- | --- |
| 1 | CPUID vendor imza tablosu +24 yeni imza (bhyve/ACRN/QNX/NVMM/HAXM/Unisys/LMHS/KGT/TDX/LKVM/Apple VZ...) — 12 bayt padding dahil | NotRequiem/VMAware `src/vmaware.hpp` brand_table | `family_cpuid.cpp` kHypervisorSigs |
| 2 | VMware MAC OUI 00:1C:14 | pafish `pafish__vmware.c` vmware_mac() | `family_mac.cpp` kOuis |
| 3 | Sleep-patch eşiği: Sleep(500)→dt<=450 ms = yamalı (sandbox) | pafish `pafish__utils.c` | `family_timing.cpp` sleep_drift |
| 4 | Taze-açılış eşiği: GetTickCount < 0xAFE74 (720564 ms) | pafish `pafish__utils.c` | `family_sandbox.cpp` uptime |
| 5 | Yol imzaları (SAMPLE/VIRUS/SANDBOX) modül yolunda | pafish `pafish__gensandbox.c` gensandbox_path() | `family_sandbox.cpp` module_path |
| 6 | VMware cihaz tanıtıcıları: \\\\.\\HGFS, \\\\.\\vmci CreateFile ile açılır | pafish `pafish__vmware.c` vmware_devices() | `family_artifacts.cpp` device_handles |
| 7 | SYSTEM\\ControlSet001\\Control\\SystemInformation → SystemManufacturer/Product "VMWARE" | al-khaser `AntiVM/VMWare.cpp` vmware_reg_key_value() | `family_registry.cpp` kBiosProbes |
| 8 | Hyper-V çekirdek nesneleri: \\Driver→VMBusHID/vmbus/vmgid/HyperVideo; \\GLOBAL??→VMBUS#/VDRVROOT/VmGenerationCounter | al-khaser `AntiVM/HyperV.cpp` | `family_kernel.cpp` hyperv_driver_objects (D2) |
| 9 | Registry DefaultTTL=64 Windows'ta Linux izi | SherbekjonDev/vmdetect `vmdetect.py` check_ttl() | `family_registry.cpp` default_ttl |
| 10 | Uyku titreşim varyansı: 20×1ms, var>8 ms² → VM-exit tepecikleri | SherbekjonDev/vmdetect check_sleep_jitter() | `family_timing.cpp` sleep_jitter |
| 11 | CPU döngü kısıtı: 2M toplamı >200 ms → kısıtlı VM | SherbekjonDev/vmdetect check_cpu_loop() | `family_timing.cpp` cpu_loop_throttle |
| 12 | ACPI donanım-ID kanalı: ACPI\\QEMU0002 (GED), ACPI\\VMW0001 | splintersfury/kernel-vm-detection... README vektör 5 | `family_artifacts.cpp` acpi_hardware_ids |
| 13 | SMBIOS tip 0/1/2/3 maske tarifleri (VM_REALPC için hazır değerler) | splintersfury README vektör 6 | Madde-4 maske planına devredildi |

**D2 kodlama kuyruğu (kanıtı olan, kodu D2'de yazılacak kanallar):** WMI (Win32_BIOS SerialNumber
"VMware" — pafish wmi_check_row), Win32_PnPEntity ACPI sorgusu (vgk vektör 5), GetSystemFirmwareTable
RSMB/RSDT (VMP deseni), NtQuerySystemInformation(KernelDebugger), SEH'li VMXh backdoor `in` (al-khaser
vmware_io_port), GetAdaptersInfo MAC, GetTickCount64 uptime, IOCTL_STORAGE_QUERY_PROPERTY disk,
CreateToolhelp32Snapshot süreçler, GetUserNameA.

### vgk.sys 13 vektör dökümü (anti-cheat sınıfından kanıt — DEV'in hedef rakibi)
CPUID bit / PCI vendor+subsystem ID / ACPI OEM ID / ACPI GED (QEMU0002) / SMBIOS tip 0-3 /
OVMF imzası / disk-storage kimlik / WMI sensör sınıfları / QEMU cihaz-adı dizeleri /
kayıt-servis anahtarları / RDTSC vmexit analizi / MAC OUI. (Kaynak: parti1 kanıtı yukarıda.)
Bunlar DEV motorunda aile bazında karşılığını bulur; 5× al-khaser hedefine doğru
D1 sonu itibarıyla 48 çalışan metrik (al-khaser ~40'a karşı) — her parti ~20-60 yeni metrik ekler.
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--final", action="store_true")
    args = ap.parse_args()

    stats = subprocess.run([sys.executable, STATS], capture_output=True, text=True).stdout
    status = {}
    try:
        status = json.load(open(STATUS_F, encoding="utf-8"))
    except Exception:
        pass

    final = args.final
    dur = "devam ediyor (arka planda)" if not final else "tamamlandı"

    md = []
    md.append("# Parti 1 Raporu — İlk ~2000 repo indirme + tek-tek analiz + besleme")
    md.append("")
    md.append("> REPO_COLLECTION_AI — virtualmachine_detect — Aşama D1/Parti 1. "
              "ProjectGuided.md Madde 1.1'in ilk döngüsü: seçim → indirme (kota-dışı raw CDN) → "
              "17-aile imza motoru + derin okuma → DEV C++ projesine besleme.")
    md.append(f"")
    md.append(f"- **Parti durumu:** {dur} | işlenen: {status.get('done_total', '?')}/2000 seçim | "
              f"hata: {status.get('errors', '?')} | bulgulu repo: {status.get('repos_with_findings', '?')}")
    md.append(f"- **Disk kuralı:** kalıcı kaynak bütçesi {status.get('keep_budget', 0)/1e9:.1f} GB "
              f"(boş alanın %80'i); kullanılan: {status.get('kept_bytes', 0)/1e6:.1f} MB")
    md.append("")
    md.append(stats.strip())
    md.append("")
    md.append(LEARNINGS)
    md.append("")
    md.append("### Besleme döngüsü mekaniği (kanıtlanmış)")
    md.append("")
    md.append("```")
    md.append("parti1_batch.py (indir+analiz)  →  data/parti1_findings.jsonl")
    md.append("       →  feed_dev.py  →  DEV/src/metrics/generated_signatures.h")
    md.append("       →  family_generated.cpp (6 veri-eşlikli metrik) + elle kazıma (13 teknik)")
    md.append("       →  g++ derleme + canlı koşum: 48 metrik, motor karar üretir")
    md.append("```")
    md.append("")
    md.append("Aynı döngü Parti 2..N için aynen yinelenir (hedef 60.676/60.676).")
    md.append("")

    open(OUT, "w", encoding="utf-8").write("\n".join(md))
    print(f"[parti1_report] {OUT} yazıldı ({'FINAL' if final else 'ARA'})")


if __name__ == "__main__":
    main()
