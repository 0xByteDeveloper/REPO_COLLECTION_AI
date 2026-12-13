#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
feed_dev.py — Parti bulgularını DEV C++ projesine besler (D18: FP-hijyen v2).
Girdi: data/parti1_findings.jsonl (parti1_batch.py çıktısı)
Çıktı: DEV/src/metrics/generated_signatures.h
  - gParti1RegistryKeys[]   (HKLM alt anahtarları — HKLM-GÖRELİ, önek YOK)
  - gParti1ArtifactFiles[]  (dosya/sürücü adları)
  - gParti1ProcessNames[]   (süreç adları — Windows .exe + Linux comm)
  - gParti1MacPrefixes[]    (MAC OUI — VETTLİ izin listesi)
  - gParti1DiskModels[]     (disk modeli — VETTLİ izin listesi)
  - gParti1VendorStrings[]  (CPUID imzaları — VETTLİ izin listesi)
  - gParti1WmiClasses[]     (WMI sınıfları — gerçek-sınıf izin listesi)
D18 disiplini (yanlış-pozitif temizliği — kullanıcı emri: "emin olarak sil, işe
yarayanı silme"):
  1. HER-PC anahtarları (HKLM\\SYSTEM, Cryptography, CentralProcessor, DEVICEMAP\\Scsi
     ebeveyni, Disk\\Enum, MultifunctionAdapter...) varlık-sondasu olarak ANLAMSIZ → at.
  2. HOST-TARAFI sinyalleri (vmci/vmnet/vmx86/VBoxDrv/VBoxUSB/VmwareAutostartService,
     SOFTWARE\\VMware, SOFTWARE\\Oracle\\VirtualBox ebeveyni, SOFTWARE\\Microsoft\\Hyper-V,
     vmswitch.sys/vmwp.exe/vmconnect.exe/VBoxManage.exe/vmrun.exe...) gerçek PC'de VM
     YAZILIMI KURULMASINI gösterir — "VM içinde miyim?" sorusunda FP → at.
  3. PROSE/GÜNLÜK artıkları ("... OK", " --", ") that wineboot", ". some tools",
     "isnt done", "auf BIOS-Version") anahtar DEĞİL → at.
  4. KESİK anahtarlar (son segment <4 karakter: "VBo","VMToo","VBoxM","Virt") → at.
  5. DEĞER-ADI anahtar sanan girdiler (SystemBiosVersion bir DEĞERDIR; anahtar değil) → at.
  6. Ölü önek düzeltmesi: "HKLM\\..." önekli girdiler RegOpenKeyExA(HKLM, ...) altında
     asla eşleşmez → üretimde önek SOYULUR (HKLM-göreli) + büyük/küçük-duyarsız tekilleme.
  7. MAC OUI / disk modeli / CPUID imzası / WMI sınıfı: izin listesiyle VETTLENDİ
     (gerçek-vendor OUI'leri — Cisco 00:00:0C, Realtek 00:E0:4C, Supermicro 00:30:48 —
     ve dokümantasyon-prose model dizeleri asla giremez).
  8. Registry ≥2 AYRI repo doğrulaması ister (tek-repo gürültüsü girmez).
"""
import json
import os
import re
import sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
FIND_F = os.path.join(HERE, "data", "parti1_findings.jsonl")
# D18: çıktı doğrudan TÜKETİCİYE (repo DEV) + eski çalışma kopyası (download/DEV)
OUT_H = os.path.join(HERE, "..", "download", "DEV", "src", "metrics", "generated_signatures.h")
OUT_H2 = os.path.join(HERE, "..", "repo", "REPO_COLLECTION_AI", "virtualmachine_detect",
                      "DEV", "src", "metrics", "generated_signatures.h")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

MAX_EACH = 400  # liste başına tavan


def cesc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')


def norm(s):
    return s.strip().rstrip(".,;)")


def reg_normalize(v):
    """D18-6: HKLM/HKEY_LOCAL_MACHINE önekini soy → HKLM-göreli kanonik biçim."""
    v = v.replace("HKEY_LOCAL_MACHINE\\", "")
    while v.startswith("HKLM\\"):
        v = v[len("HKLM\\"):]
    return v.rstrip("\\")


# ------------------------------------------------------------------ D18: FP-hijyen v2
# 1) HER-PC'de bulunan anahtarlar (varlık-sondasu olarak anlamsız) — HKLM-göreli
REGISTRY_FP_EVERY_PC = {
    "SYSTEM", "SYSTEM\\", "SOFTWARE\\Microsoft\\Cryptography",
    "SOFTWARE\\Microsoft\\Cryptography\\MachineGuid",
    "HARDWARE\\DESCRIPTION\\System", "HARDWARE\\DESCRIPTION\\System\\",
    "HARDWARE\\Description\\System \\",
    "HARDWARE\\DESCRIPTION\\System\\BIOS",
    "HARDWARE\\DESCRIPTION\\System\\CentralProcessor",
    "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
    "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\",
    "HARDWARE\\DESCRIPTION\\System\\MultifunctionAdapter",
    "HARDWARE\\DESCRIPTION\\System\\MultifunctionAdapter\\0",
    "HARDWARE\\DESCRIPTION\\System\\MultifunctionAdapter\\0\\DiskController",
    "HARDWARE\\DESCRIPTION\\System\\MultifunctionAdapter\\0\\DiskController\\0",
    "HARDWARE\\ACPI", "HARDWARE\\ACPI\\",
    "HARDWARE\\DEVICEMAP\\Scsi",
    "SYSTEM\\CurrentControlSet\\Services", "SYSTEM\\CurrentControlSet\\Services\\Disk",
    "SYSTEM\\CurrentControlSet\\Services\\Disk\\Enum",
    "SYSTEM\\CurrentControlSet\\Enum\\SCSI", "SYSTEM\\CurrentControlSet\\Enum\\SCSI\\Disk",
    "SYSTEM\\ControlSet001\\Services", "SYSTEM\\Control", "SYSTEM\\ControlSet",
    "SOFTWARE\\Microsoft\\Windows\\CurrentVersion",
    "SYSTEM\\CurrentControlSet\\Control",
}
# 2) HOST-TARAFI: VMware/VBox/Hyper-V YAZILIMI KURAN gerçek PC'de bulunur (misafirde değil)
REGISTRY_FP_HOST_SIDE = {
    "SOFTWARE\\VMware", "SOFTWARE\\Oracle\\VirtualBox", "SOFTWARE\\Microsoft\\Hyper-V",
    "SYSTEM\\CurrentControlSet\\Services\\vmci",
    "SYSTEM\\CurrentControlSet\\Services\\vmware-vmci",
    "SYSTEM\\CurrentControlSet\\Services\\vmnet",
    "SYSTEM\\CurrentControlSet\\Services\\vmx86",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxDrv", "SYSTEM\\CurrentControlSet\\Services\\vboxdrv",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxUSB",
    "SYSTEM\\CurrentControlSet\\Services\\vboxsup",
    "SYSTEM\\CurrentControlSet\\Services\\vmswitch",
    "SYSTEM\\CurrentControlSet\\Services\\VmwareAutostartService",
    "SYSTEM\\ControlSet001\\Services\\vmci", "SYSTEM\\ControlSet001\\Services\\vmnet",
    "SYSTEM\\ControlSet001\\Services\\vmx86", "SYSTEM\\ControlSet001\\Services\\VBoxDrv",
    "SYSTEM\\ControlSet001\\Services\\VBoxUSB", "SYSTEM\\ControlSet001\\Services\\vboxsup",
    "SYSTEM\\ControlSet001\\Services\\vmswitch",
}
# 3) DEĞER-ADI (anahtar değil — kanonik aile değerleri zaten okur)
REGISTRY_VALUE_NAMES = {
    "SystemManufacturer", "SystemProductName", "SystemBiosVersion",
    "VideoBiosVersion", "MachineGuid", "Identifier",
}
# 4) PROSE/GÜNLÜK artığı işaretçileri (anahtar DEĞİL)
REGISTRY_NOISE_MARKERS = (" -Name ", "Get-Item", "Get-ChildItem", " | ", "Get-CimInstance",
                          "Format-List", "Get-WmiObject", "-Match", "-Filter",
                          "...", " --", ") that", ". some", "isnt", " auf ", "strings",
                          "version ", "OK", "(", ")", " = ", "==")
# 5) bilinen KESİK son-segmentler
REGISTRY_TRUNCATED = {"V", "VBo", "Virt", "VMToo", "VBoxM", "Sys", "BI", "Cry",
                      "Microso", "Cryptograph", "VBOX__", "Control", "ControlSet",
                      "VBoxSD", "VMToo ls", "Vmm", "vmm"}


def reg_reject(v):
    """D18: True = bu anahtar beslemeye GİRMEZ (gerekçeli)."""
    n = reg_normalize(v)
    low = n.lower()
    if not n or "\\" not in n:
        return True
    if n in REGISTRY_FP_EVERY_PC or low in {x.lower() for x in REGISTRY_FP_EVERY_PC}:
        return True
    if n in REGISTRY_FP_HOST_SIDE or low in {x.lower() for x in REGISTRY_FP_HOST_SIDE}:
        return True
    for m in REGISTRY_NOISE_MARKERS:
        if m in v:
            return True
    last = n.split("\\")[-1].rstrip("\\")
    if len(last) < 4 or last in REGISTRY_TRUNCATED or last.lower() in {x.lower() for x in REGISTRY_TRUNCATED}:
        return True
    if last in REGISTRY_VALUE_NAMES:      # değer-adı anahtar sanıyor → ölü proba
        return True
    if n.upper().startswith("HARDWARE\\ACPI\\") and "VBOX" not in n.upper() and "VMW" not in n.upper():
        return True                       # ACPI ebeveyn tabloları her PC'de (yalnız VBOX__ OEM anlamlı)
    return False


# ---- dosya: HOST-TARAFI araçları (gerçek PC'de VM yazılımı kurulu → FP) + ölü çöp
FILES_FP_HOST_SIDE = {
    # VirtualBox konak sürücüleri / araçları
    "vboxdrv.sys", "vboxsup.sys", "vboxnetadp.sys", "vboxnetlwf.sys", "vboxnetnat.sys",
    "vboxmanage.exe", "virtualbox.exe",
    # VMware konak sürücüleri / araçları (vmci: konak+misafir ikisinde de —
    # konak-varlığı FP'si için elendi; misafir yine onlarca imzayla yakalanır)
    "vmx86.sys", "vmnet.sys", "vmnetcfg.exe", "vmnetadapter.sys", "vmrun.exe",
    "vmplayer.exe", "vmware.exe", "vmwarebase.dll", "vmware-vix-disklib.exe", "vmci.sys",
    # Hyper-V konak (WSL2/Docker kurulu gerçek PC'lerde System32'de!)
    "vmwp.exe", "vmconnect.exe", "vmswitch.sys", "vmcompute.exe",
    # QEMU konak ikilisi
    "qemu.exe", "qemu-system-x86_64.exe",
}
# asla var olmayan / yazım hatalı / yanlış kategorideki isimler
FILES_JUNK = {
    "vmwaretrat.exe", "vmmouse_bak.sys", "vboxdrv_316.sys", "vbox.exe", "vmserv.exe",
    "vmcli.exe", "vmx.exe", "vmous", "vmouse.sys", "vmusb.sys", "vboxservice.sys",
    "vboxguest.exe", "vmmouse.dll", "prlcc_.exe", "vboxmrxnp", "vmwaretrat",
}
# tespit-ARACI ikilileri (VM artefaktı DEĞİL — bizim gibi dedektörler)
def file_is_detector(f):
    low = f.lower()
    return ("detect" in low) or low.endswith(".inf")  # .inf → C:\Windows\INF'te yaşar, sondalanan 3 dizinde değil

# ---- süreç: konak-tarafı süreçleri (VM ÇALIŞTIRAN gerçek PC) → FP
PROCS_HOST_SIDE = {"vmware-vmx.exe", "vmnat.exe", "vmnetdhcp.exe", "vmware-vmx",
                   "vmnat", "vmnetdhcp", "qemu-system-x86", "qemu-system-x86_64",
                   "vboxheadless", "vboxmanage", "virtualboxvm"}
# vetli Linux KONAK-MİSAFİR daemon comm'ları (proc kanalı Linux /proc'ta koşar)
PROCS_VETTED_LINUX = ["vmtoolsd", "vboxservice", "vboxclient", "qemu-ga", "prl_tools_service"]

# ---- MAC OUI: VETTLİ izin listesi (yalnız sanallaştırıcı vendor'ları — IEEE kayıtlı)
MAC_OUI_VETTED = [
    "52:54:00",  # QEMU/KVM (varsayılan NIC)
    "00:50:56",  # VMware (manuel havuz)
    "00:0C:29",  # VMware (ESXi otomatik)
    "00:05:69",  # VMware (eski)
    "00:15:5D",  # Microsoft Hyper-V
    "08:00:27",  # Innotek/Cadmus — VirtualBox
    "00:16:3E",  # Xen
    "00:25:86",  # XenSource
    "00:1C:42",  # Parallels
]

# ---- disk modeli: VETTLİ izin listesi (gerçek /sys/block + WMI model dizeleri)
DISK_MODELS_VETTED = [
    "QEMU HARDDISK", "QEMU DVD-ROM", "QEMU QEMU HARDDISK",
    "VBOX HARDDISK", "VBOX CD-ROM",
    "VMware Virtual disk", "VMware Virtual Disk",
    "VMware Virtual IDE Hard Drive", "VMware Virtual SATA Hard Drive",
    "VMware Virtual NVMe Disk", "VMware Virtual Platform",
    "virtio disk", "virtio-blk disk", "virtio-scsi disk", "virtio block",
    "Virtual Machine",
]

# ---- CPUID 0x40000000 imzaları: VETTLİ izin listesi (12 baytlık hipervizör imzaları)
VENDOR_SIGS_VETTED = [
    "Microsoft Hv", "KVMKVMKVM", "VMwareVMware", "VBoxVBoxVBox",
    "XenVMMXenVMM", "TCGTCGTCGTCG", "prl hyperv",
]

# ---- WMI: GERÇEK Win32_* sınıfları (kesik/yalancı isimler asla girmez)
WMI_CLASSES_VETTED = {
    "Win32_ComputerSystem", "Win32_Processor", "Win32_BIOS", "Win32_DiskDrive",
    "Win32_BaseBoard", "Win32_ComputerSystemProduct", "Win32_NetworkAdapterConfiguration",
    "Win32_NetworkAdapter", "Win32_OperatingSystem", "Win32_PnPEntity",
    "Win32_VideoController", "Win32_Process", "Win32_NTEventlogFile",
    "Win32_PortConnector", "Win32_LogicalDisk", "Win32_SystemDriver", "Win32_Tpm",
    "Win32_SCSIController", "Win32_PhysicalMedia", "Win32_DesktopMonitor",
    "Win32_DeviceGuard", "Win32_ShadowCopy", "Win32_MotherboardDevice",
    "Win32_PnPSignedDriver", "Win32_StartupCommand", "Win32_PhysicalMemory",
    "Win32_Keyboard", "Win32_DeviceMemoryAddress", "Win32_TerminalServiceSetting",
    "Win32_TSGeneralSetting", "Win32_ProcessStartTrace", "Win32_Service",
    "Win32_Fan", "Win32_VoltageProbe", "Win32_CacheMemory", "Win32_DeviceChangeEvent",
    "Win32_Product",
}


def collect():
    reg, files, procs, wmi = Counter(), Counter(), Counter(), Counter()
    reg_repos = defaultdict(set)   # D18-8: anahtar başına AYRI repo doğrulaması
    n_repos = 0

    rx_reg = re.compile(r"(?:HKLM|HKEY_LOCAL_MACHINE)\\[A-Za-z0-9 _().\\-]{4,80}")
    rx_reg2 = re.compile(r"(?:SYSTEM\\)?(?:CurrentControlSet|ControlSet[0-9]+)\\(?:Services|Enum)\\[A-Za-z0-9 _().\\-]{3,60}")
    rx_reg3 = re.compile(r"(?:HARDWARE\\(?:DESCRIPTION|DEVICEMAP|BIOS)|SOFTWARE\\(?:Oracle|VMware, Inc\.|Microsoft))\\[A-Za-z0-9 _().\\-]{3,60}")
    rx_file = re.compile(r"\b((?:VBox|vbox|vm|VM|qemu|QEMU|xen|Xen|prl|vmci|vmware|VMM|vmm)[A-Za-z0-9_]*\.(?:sys|dll|exe|cat|inf))\b")
    rx_proc = re.compile(r"\b((?:vmtoolsd|vmwaretray|vmwareuser|vboxservice|vboxtray|qemu-ga|xenservice|prl_tools|prl_cc)\.exe)\b")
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
        text = text.replace("\\\\", "\\")
        # ---- registry (D18: tam filtre zinciri + HKLM-göreli normalleştirme)
        for m in rx_reg.findall(text) + rx_reg2.findall(text) + rx_reg3.findall(text):
            if reg_reject(m):
                continue
            v = reg_normalize(norm(m).split(" (")[0].rstrip(" (").strip())
            if 6 <= len(v) <= 90 and "\\" in v and not reg_reject(v):
                reg[v] += 1
                reg_repos[v].add(repo)
        # ---- dosya artefaktları (konak-tarafı + çöp + dedektör aracı filtresi)
        for m in rx_file.findall(text):
            f = norm(m)
            if f.lower() in FILES_FP_HOST_SIDE or f.lower() in FILES_JUNK:
                continue
            if file_is_detector(f):
                continue
            files[f] += 1
        # ---- süreçler (konak-tarafı filtresi; .exe yalnız Windows snapshot kanalında)
        for m in rx_proc.findall(text):
            p = norm(m)
            if p.lower() in PROCS_HOST_SIDE:
                continue
            procs[p] += 1
        # ---- WMI (gerçek-sınıf izin listesi)
        for m in rx_wmi.findall(text):
            if m in WMI_CLASSES_VETTED:
                wmi[m] += 1
    # D18-8: registry ≥2 AYRI repo ister (tek-repo gürültüsü/kesiği eler)
    reg = Counter({k: c for k, c in reg.items() if len(reg_repos[k]) >= 2})
    return (reg, files, procs, wmi), n_repos, {k: len(v) for k, v in reg_repos.items()}


def emit():
    (reg, files, procs, wmi), n_repos, _ = collect()

    def arr_c(name, items, min_count=1, transform=None, note=""):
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
        head = f"static const char* {name}[] = {{\n"
        if note:
            head = "// " + note + "\n" + head
        return head + lines + "\n};\n", len(uniq)

    h = []
    h.append("//generated_signatures.h — feed_dev.py üretimidir (ELLE DEĞİŞTİRME).")
    h.append("//Kaynak: data/parti1_findings.jsonl | repo: " + str(n_repos))
    h.append("//D18 FP-hijyen v2: her-PC/host-tarafı anahtarlar, prose artıkları, kesik")
    h.append("//  anahtarlar ve gerçek-vendor OUI'leri (Cisco/Realtek/Supermicro) FİLTRELENDİ.")
    h.append("//  Registry girdileri HKLM-GÖRELİDİR (RegOpenKeyExA(HKLM,...) ile birebir).")
    h.append("//  MAC/disk/vendor tabloları vettli izin listesidir (kanonik sanallaştırıcı değerleri).")
    h.append("//Üretim: parti besleme protokolü (DEV/README.md) — her parti yenilenir.")
    h.append("#pragma once")
    a, n1 = arr_c("gParti1RegistryKeys", reg, note="HKLM-göreli; her girdi >=2 ayri repoda dogrulandi")
    b, n2 = arr_c("gParti1ArtifactFiles", files, note="misafir-tarafi artefaktlar (konak surucu/araclari elendi)")
    # süreç tablosu = feed'den misafirler ∪ vetli Linux comm'ları (garanti)
    procs_union = Counter(procs)
    for p in PROCS_VETTED_LINUX:
        procs_union[p] += 1
    c, n3 = arr_c("gParti1ProcessNames", procs_union,
                  note="misafir surecleri + vetli Linux comm'lar (vmtoolsd/vboxservice/...)")
    d, n4 = arr_c("gParti1MacPrefixes", Counter({m: 1 for m in MAC_OUI_VETTED}),
                  note="VETTLİ OUI izin listesi: QEMU/VMware x3/Hyper-V/VBox/Xen x2/Parallels")
    e, n5 = arr_c("gParti1DiskModels", Counter({m: 1 for m in DISK_MODELS_VETTED}),
                  note="VETTLİ model listesi: gerçek /sys/block + WMI DiskDrive dizeleri")
    f, n6 = arr_c("gParti1VendorStrings", Counter({v: 1 for v in VENDOR_SIGS_VETTED}),
                  note="VETTLİ CPUID 0x40000000 imzaları (12 bayt)")
    g, n7 = arr_c("gParti1WmiClasses", wmi, note="gerçek Win32_* sınıfları (izal izin listesi)")
    for x in (a, b, c, d, e, f, g):
        h.append(x)
    h.append(f"static constexpr int gParti1Counts[7] = {{{n1},{n2},{n3},{n4},{n5},{n6},{n7}}};")

    body = "\n".join(h) + "\n"
    for path in (OUT_H, OUT_H2):
        try:
            os.makedirs(os.path.dirname(path), exist_ok=True)
            open(path, "w", encoding="utf-8").write(body)
        except Exception as ex:
            print(f"[feed_dev] UYARI: {path} yazılamadı: {ex}")
    print(f"[feed_dev] yazıldı (D18 v2): registry={n1} files={n2} procs={n3} mac={n4} "
          f"disk={n5} vendor={n6} wmi={n7} | bulgulu repo={n_repos}")
    print(f"[feed_dev] hedefler: {OUT_H}")
    print(f"[feed_dev]        + {OUT_H2}")


if __name__ == "__main__":
    emit()
