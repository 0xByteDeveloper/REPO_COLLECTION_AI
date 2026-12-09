#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_parti2_report.py — parti2_report.md üretir (download/ altına).
Parti 2 (repo 2001-4000) segment istatistikleri + D2 emrinin (guided.md §20)
gerçeklemesi: 12 Windows kanalı → 101 metrik + Windows CI + zincir sürücüler.
Kullanım: python3 build_parti2_report.py [--final]
"""
import argparse
import json
import os
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
FIND = os.path.join(HERE, "data", "parti1_findings.jsonl")
STATUS_F = os.path.join(HERE, "data", "parti1_status.json")
OUT = os.path.join(HERE, "..", "download", "parti2_report.md")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

D2_CHANNELS = """### D2 — 12 Windows kanalının gerçeklemesi (guided.md §20 → DEV kodu)

| # | Kanal | DEV gerçeklemesi | Parti-2 bulgusu kanıtı (repo · dosya:satır) |
| --- | --- | --- | --- |
| 1 | WMI COM (ComputerSystem/BIOS/BaseBoard/DiskDrive/NIC/Video) | `family_d2wmi.cpp` WmiSession (COM) | ZanderChang/anti-sandbox `anti-sandbox.cpp:309` (SELECT Win32_ComputerSystem) |
| 2 | Win32_PnPEntity ACPI HID | `family_d2wmi.cpp` wmi2.pnp.acpi_hid | lauw70/node-vm-detection `src/pafish/main.c:210` (DSDT VBOX__) |
| 3 | GetSystemFirmwareTable RSMB → ham SMBIOS çözümleme | `family_d2firmware.cpp` parse_smbios() tip 0/1/2/3 | splintersfury vektör 6 (parti-1) + Leksa667 `AntiDBG.cpp:991` |
| 4 | RSDT/FIRM ACPI OEM imzaları | `family_d2firmware.cpp` fw2.rsdt/fw2.firm_table | Leksa667 `AntiDBG.cpp:991` (HARDWARE\\ACPI\\DSDT\\VBOX__) |
| 5 | NtQSI SystemKernelDebuggerInformation | `family_d2sysinfo.cpp` sys2.ntqsi.debugger | al-khaser (parti-1 kanıt listesi) |
| 6 | GetAdaptersInfo NIC tanımları | `family_d2sysinfo.cpp` sys2.adapters.info | ZanderChang `anti-sandbox.cpp:267-269` (MAC OUI yorumları) |
| 7 | IOCTL_STORAGE_QUERY_PROPERTY bus/seri | `family_d2sysinfo.cpp` sys2.storage.query/serial | vgk vektör 8 (parti-1) |
| 8 | CreateToolhelp32Snapshot süreçler | `family_d2wmi.cpp` wmi2.process.vm + parti listesi | ZanderChang `anti-sandbox.cpp:359` (Toolhelp32Snapshot) |
| 9 | GetUserNameA bilinen kullanıcılar | `family_d2wmi.cpp` wmi2.username.vm | pafish (parti-1) |
| 10 | NtQueryDirectoryObject Hyper-V nesneleri | `family_d2sysinfo.cpp` sys2.objectdir.hyperv | al-khaser HyperV.cpp (parti-1) |
| 11 | VMXh backdoor 0x5658 SEH + MASM x64 | `family_d2sysinfo.cpp` + `vmd_backdoor_x64.asm` | ZanderChang `anti-sandbox.cpp:712-716` (EAX=0x564D5868, EBX=VMXh) |
| 12 | Win32_Service + thermal/batarya | `family_d2wmi.cpp` wmi2.service.vm/thermal/battery | Leksa667 `AntiDBG.cpp:990` (Services\\VBoxGuest) |

**Ek çapraz kanallar** (aynı oturumda): konteyner/docker, CPU steal time (/proc/stat),
virtio aygıtları, paylaşılan klasörler, hipervizör modülleri, cpuinfo bayrağı çapraz
doğrulaması, guest-agent dosyaları, ölü-VM yük dengesi → **101 metrik / 17 aile**.
"""

LIVE_RUN = """### Canlı koşumlar (iki platformda da doğrulandı — bu oturum)

**Linux geliştirme kutusu:** 8/8 duman testi; karar VIRTUAL_MACHINE, skor 0.780, 9 aile
kanıtı (kutu zaten KVM konteyneri: virtio blok + virtio_net + kataShared/virtiofs +
.dockerenv + cpuinfo bayrağı + thermal/batarya yokluğu + süreç sayısı 13...).

**Windows (GitHub Actions koşucusu — Azure VM):** `vmd-windows-build` iş akışı YEŞİL:
MSVC x64 + MASM derleme, **Windows'ta 8/8 test**, 101 metrik koştu → karar VIRTUAL_MACHINE,
skor 0.560, 6 aile kanıtı. D2 kanallarının gerçek Windows kanıtları:
- `Win32_ComputerSystem.Model = "Virtual Machine"` (WMI COM kanalı)
- `Win32_VideoController.Name = "Microsoft Hyper-V Video"`, `Hyper-V Network Adapter`
- SMBIOS: ürün `"Virtual Machine"`, BIOS `"Hyper-V UEFI Release v4.1"` (RSMB çözümleyici)
- CPUID `"Microsoft Hv"`, TR=0x0040, thermal=0, batarya yok, uptime < 30 dk

Windows derleme doğrulaması (§20-3 madde 3) böylece kapandı: MSVC x64 + `vmd_backdoor_x64.asm`
(MASM: VMXh backdoor + sidt/sgdt/sldt/str) + WMI/iphlpapi kütüphane bağları CI'da kanıtlı.
"""

CHAIN = """### Zincir sürücüler (kullanıcı emri: oturum kapanmaz)

- `parti_loop.sh` — parti bitince otomatik sonraki 2000'lik: parti N bitince
  feed_dev.py + g++ derleme + 8/8 test + GitHub push zinciri koşar.
- `push_loop.sh` — ~10 dakikada bir PROGRESS.md + kod push (uzak ilerlediyse
  fetch+rebase ile uyum).
- Windows derleme doğrulaması: `.github/workflows/vmd-windows.yml`
  (ilammy/msvc-dev-cmd + Ninja; MSVC x64 + MASM backdoor + WMI/iphlpapi bağları).
"""

NEXT = """### D3 kuyruğu

1. Parti 3+4 zinciri `parti_loop.sh` ile otomatik (hedef 60.676/60.676'ya dek).
2. Yanlış-pozitif matrisi (guided.md Aşama 3 madde 2) — gerçek donanım kanıt
   örneklerinden Miss oranları ölçülür, ağırlıklar ayarlanır.
3. Mod 2 derinleştirme (DUVAR): VMP ilhamlı sanallaştırılmış karar gövdesi (xiangu),
   vmd_guard.dll inject provası Windows CI üstünde.
"""


def seg_stats(a, b):
    rows = []
    for line in open(FIND, encoding="utf-8"):
        try:
            rows.append(json.loads(line))
        except Exception:
            pass
    seg = [j for j in rows[a:b]]
    n_err = sum(1 for j in seg if j.get("error"))
    hits = [j for j in seg if not j.get("error") and j.get("n_families", 0) > 0]
    fams = Counter()
    for j in hits:
        for fam in (j.get("families") or {}):
            fams[fam] += 1
    top = sorted([(j.get("n_families", 0), j["repo"]) for j in seg
                  if not j.get("error")], reverse=True)[:10]
    kb = sum(j.get("bytes", 0) for j in seg) // 1024
    return rows, seg, n_err, hits, fams, top, kb


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--final", action="store_true")
    args = ap.parse_args()
    final = args.final

    status = {}
    try:
        status = json.load(open(STATUS_F, encoding="utf-8"))
    except Exception:
        pass

    rows, seg, n_err, hits, fams, top, kb = seg_stats(2000, 4000)
    done = status.get("done_total", len(rows))
    n_analyzed = len(seg) - n_err

    md = []
    md.append("# Parti 2 Raporu — repo 2001-4000 + D2 emri (12 Windows kanalı, ≥100 metrik)")
    md.append("")
    md.append("> REPO_COLLECTION_AI — virtualmachine_detect — Aşama D2. Kullanıcı emri: partiler "
              "aynı oturumda zincirlenir (oturum kapanmaz), ~10 dakikada bir GitHub push. "
              "Bu oturumda D2 kodlama + Parti-2 koşusu aynı anda yürüdü.")
    md.append("")
    md.append(f"- **Parti-2 durumu:** {'TAMAMLANDI' if final else 'devam ediyor (parti_loop sürücüsü ile)'} | "
              f"işlenen: {len(seg)}/2000 (toplam {done}/60.676) | hata: {n_err} | "
              f"bulgulu repo: {len(hits)}")
    md.append(f"- **İndirilen:** ~{kb/1024:.1f} MB (kota-dışı raw CDN) | analiz: {n_analyzed} repo")
    md.append("")
    md.append("### Parti-2 segment istatistikleri")
    md.append("")
    md.append("| Aile | Bulgu repo sayısı |")
    md.append("| --- | --- |")
    for fam, c in fams.most_common(20):
        md.append(f"| {fam} | {c} |")
    md.append("")
    md.append("**En zengin parti-2 repoları:** " +
              ", ".join(f"`{r}` ({n})" for n, r in top))
    md.append("")
    md.append(D2_CHANNELS)
    md.append(LIVE_RUN)
    md.append(CHAIN)
    if final:
        md.append(NEXT)
    md.append("")
    md.append("### Besleme döngüsü (kanıtlanmış, parti başına)")
    md.append("")
    md.append("```")
    md.append("parti_loop.sh: parti1_batch.py (indir+analiz)  →  findings.jsonl")
    md.append("   →  feed_dev.py  →  generated_signatures.h  →  g++ + 8/8 test")
    md.append("   →  sync_push.sh --with-data (GitHub: kod + bulgu verisi)")
    md.append("```")
    md.append("")

    open(OUT, "w", encoding="utf-8").write("\n".join(md))
    print(f"[parti2_report] {OUT} yazıldı ({'FINAL' if final else 'ARA'}); "
          f"segment: {len(seg)} satır, {len(hits)} bulgulu")


if __name__ == "__main__":
    main()
