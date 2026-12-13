#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""patch_hardcore_theme.py — gh_hardcore.py'yi VM_DETEKT temasına uyarlar (PROMPT_SABLON UYARLAMA adımı).
Atomik: önce git checkout ile dosya upstream'e sıfırlanır (yarı-yamalı duruma dayanıklı),
sonra span-anchor ile bloklar değiştirilir, py_compile + marker doğrulaması yapılır."""
import py_compile
import subprocess
import sys

P = "/home/z/my-project/scripts/ai_tools/GithubEater/gh_hardcore.py"
subprocess.run(["git", "-C", "/home/z/my-project/scripts/ai_tools",
                "checkout", "--", "GithubEater/gh_hardcore.py"], check=True)
src = open(P, encoding="utf-8").read()
assert "UNPACKER uyarlaması" in src, "sıfırlama başarısız: upstream metin yok"
fails = []


def span_replace(name, start_anchor, end_anchor, new, include_start=True):
    """start_anchor'ı içeren satırdan end_anchor'ı içeren satıra kadar değiştirir."""
    global src
    try:
        i = src.index(start_anchor)
    except ValueError:
        fails.append("%s: start bulunamadı: %r" % (name, start_anchor[:40]))
        return
    try:
        j = src.index(end_anchor, i)
    except ValueError:
        fails.append("%s: end bulunamadı: %r" % (name, end_anchor[:40]))
        return
    # end_anchor satır sonuna kadar dahil et
    j2 = src.index("\n", j) + 1 if "\n" in src[j:] else len(src)
    a = i if include_start else i
    src = src[:a] + new + src[j2:]
    print("OK  %s" % name)


def lit_replace(name, old, new, cnt=1):
    global src
    if old not in src:
        fails.append("%s: eski metin yok: %r" % (name, old[:60]))
        return
    src = src.replace(old, new, cnt)
    print("OK  %s" % name)


# ── 1) Başlık doküman dizisi ─────────────────────────────────────────────
span_replace("docstring-tema",
             'gh_hardcore.py — GithubEater MOD-14 "HARDCORE_EAT" — UNPACKER uyarlaması',
             "opcode tabloları, IAT rebuild. Havuz: CAPTCHA_COZ MD'leri (REPO_COLLECTION_AI).",
'''gh_hardcore.py — GithubEater MOD-14 "HARDCORE_EAT" — VM_DETEKT uyarlaması
=========================================================================
100 binlerce repoyu İNDİR + kaynak kodunu SATIR SATIR ANALİZ et + yöntemleri
kendi projemize (VM_DETECT_LAB → REPO_COLLECTION_AI/virtualmachine_detect/DEV)
ekle. Tek proje yapabilecek güçte uçtan uca mod.

TEMA (PROMPT_SABLON; HEDEF=DEV): VM tespit/engelleme/bypass — CPUID vendor,
RDTSC, SIDT, WMI/SMBIOS, MAC OUI, artefaktlar, anti-debug, hook/bypass, .vmx.
Havuz: virtualmachine_detect.md (REPO_COLLECTION_AI/virtualmachine_detect).''')

lit_replace("docstring-ingest",
            "  ingest  — REPO_COLLECTION_AI MD'lerinden (~26 adet, ~130 MB) repo havuzu çıkar:",
            "  ingest  — kaynak MD'lerden (raw kanal) repo havuzu çıkar:")

lit_replace("docstring-report",
            "            + UNPACKER_LAB/ projesi (ölçülmüş verilere göre üretilir)",
            "            + VM_DETECT_LAB/ projesi (ölçülmüş verilere göre üretilir)")

lit_replace("docstring-kullanim",
            """Kullanım:
  python3 gh_hardcore.py -o results/hardcore_unpacker --sample 30000 --workers 24
  python3 gh_hardcore.py -o results/hardcore_unpacker --phase run --smoke 100  # hız testi
  python3 gh_hardcore.py -o results/hardcore_unpacker --phase report           # sadece rapor
  python3 gh_hardcore.py -o results/hardcore_unpacker --phase run             # kaldığı yerden""",
            """Kullanım:
  python3 gh_hardcore.py -o results/hardcore_vmdetect --pool-file havuz.txt --workers 24
  python3 gh_hardcore.py -o results/hardcore_vmdetect --phase run --smoke 100  # hız testi
  python3 gh_hardcore.py -o results/hardcore_vmdetect --phase report           # sadece rapor
  python3 gh_hardcore.py -o results/hardcore_vmdetect --phase run              # kaldığı yerden""")

# ── 2) TECH_LITERALS (F1-F17 + yardımcılar) ──────────────────────────────
span_replace("TECH_LITERALS",
             "# TEMA: unpacker — UPX, mprotect/VirtualProtect hook, opcode tabloları, IAT rebuild",
             '"gui_tool":       ("PyQt", "tkinter", "Dear", "imgui", "ImGui", "QtWidgets"),',
'''# TEMA: VM tespit/engelleme/bypass — virtualmachine_detect.md bölüm-30 F1-F17 aileleri
# + bypass/hasat yardımcı aileleri. DÜZ literal: str.count SIMD (mega-regex YASAK, §2/1).
# (alt-string kapsama: "vmx" → vmxnet/vmware-vmx'i de sayar)
TECH_LITERALS = {
    "cpuid_vendor":   ("cpuid", "CPUID", "Cpuid", "__get_cpuid", "0x40000000", "KVMKVMKVM", "VMwareVMware", "VBoxVBoxVBox", "XenVMMXenVMM", "Microsoft Hv", "prl hyperv", "TCGTCGTCG", "BHYVEBHYVE"),
    "hyperv_leaf":    ("0x40000001", "0x40000002", "0x40000003", "hv#1", "hv#2"),
    "io_backdoor":    ("VMXh", "0x5658", "0x564D5868", "0x564d5868", "backdoor", "Backdoor", "in eax, dx"),
    "rdtsc_probe":    ("rdtsc", "RDTSC", "Rdtsc"),
    "sidt_sgdt":      ("SIDT", "sidt", "SGDT", "sgdt", "SLDT", "sldt", "SMSW", "smsw", "IDTR", "GDT", "LGDT", "redpill", "red pill"),
    "registry_probe": ("RegOpenKeyEx", "RegQueryValueEx", "RegCreateKeyEx", "RegEnumKeyEx", "NtOpenKey", "NtQueryValueKey", "SystemBiosVersion", "VideoBiosVersion", "SystemBiosDate", "CurrentVersion", "VBoxGuestAdditions"),
    "mac_oui":        ("GetAdaptersInfo", "GetAdaptersAddresses", "MACAddress", "mac_address", "PhysicalAddress", "00:0C:29", "00:0c:29", "00:05:69", "00:1C:14", "00:1c:14", "00:50:56", "08:00:27", "0A:00:27", "00:15:5D", "00:15:5d", "00:1C:42", "00:1c:42", "52:54:00", "00:16:3E", "00:16:3e"),
    "smbios_wmi":     ("SMBIOS", "smbios", "RSMB", "GetSystemFirmwareTable", "EnumSystemFirmwareTables", "dmidecode", "Win32_ComputerSystem", "Win32_BIOS", "Win32_BaseBoard", "Win32_DiskDrive", "Win32_Processor", "CIMV2", "cimv2", "winmgmts", "WMI", "wmi", "wmic", "WMIC", "WQL", "wql", "ManagementObjectSearcher", "/sys/class/dmi"),
    "file_artifact":  ("vmtoolsd", "VMTools", "vmtools", "VBoxService", "VBoxTray", "qemu-ga", "xenservice", "prl_tools", "vmmouse", "vboxvideo", "vmci", "vsock", "vmxnet", "vboxsf", "VBoxGuest", "vboxguest", "VBoxMouse", "VBoxVideo", "VBoxSF", "vmware.log", "vmdk", "VMUserAgent", "vmacthlp", "xenstore"),
    "proc_window":    ("CreateToolhelp32Snapshot", "Process32First", "Process32Next", "EnumProcesses", "EnumWindows", "FindWindow", "OpenSCManager", "QueryServiceStatus", "EnumServicesStatus", "vmware.exe", "vbox.exe", "vmware-vmx", "qemu-system"),
    "disk_bios":      ("IOCTL_STORAGE", "DeviceIoControl", "virtio", "VIRTIO", "Virtio", "nvme", "NVMe", "SCSI", "scsi", "GetVolumeInformation", "VolumeSerialNumber", "Virtual disk", "VBOX HARDDISK", "QEMU HARDDISK", "VMware Virtual", "disk_serial"),
    "timing_att":     ("QueryPerformanceCounter", "GetTickCount", "GetTickCount64", "timeGetTime", "NtDelayExecution", "clock_gettime"),
    "anti_debug":     ("IsDebuggerPresent", "CheckRemoteDebuggerPresent", "BeingDebugged", "NtGlobalFlag", "OutputDebugString", "KdDebuggerEnabled", "ProcessDebugPort", "ProcessDebugObjectHandle", "ThreadHideFromDebugger", "NtSetInformationThread", "NtQueryInformationProcess", "NtQuerySystemInformation", "NtQueryObject", "SystemKernelDebuggerInformation", "NtClose"),
    "vm_strings":     ("VMware", "vmware", "VMWARE", "VirtualBox", "virtualbox", "VIRTUALBOX", "VBox", "vbox", "VBOX", "QEMU", "qemu", "Qemu", "KVM", "kvm", "Xen", "xen", "XEN", "Hyper-V", "hyperv", "Parallels", "parallels", "bhyve", "Bhyve"),
    "hwid_fp":        ("hwid", "HWID", "Hwid", "fingerprint", "Fingerprint", "FINGERPRINT", "MachineGuid", "machine_id", "MachineID", "ProductID", "HardwareID", "hardware_id"),
    "vmcall_port":    ("vmcall", "vm_call", "VMMCALL", "vmmcall", "hypercall", "hyper_call", "vmport", "vm_port", "vmexit", "vm_exit", "vmcs", "VMCS", "vmread", "vmwrite"),
    "brand_strings":  ("VMware, Inc.", "innotek", "Bochs", "bochs", "OVMF", "ovmf", "SeaBIOS", "seabios", "i440fx"),
    "hook_bypass":    ("Detour", "detour", "trampoline", "Trampoline", "minhook", "MinHook", "funchook", "Detours", "polyhook", "safetyhook", "easyhook", "LD_PRELOAD", "bypass", "Bypass", "spoof", "Spoof"),
    "vmx_patch":      ("vmx", "vmrun", "SMBIOS.reflectHost", "isolation.tools", "monitor_control", "hypervisor.cpuid.v0", "virtualHW", "vhv.enable"),
    "binary_ops":     ("struct.pack", "struct.unpack", "ctypes.windll", "ctypes.WinDLL", ">H", ">I", "bytes.fromhex"),
    "gui_tool":       ("PyQt", "tkinter", "Dear", "imgui", "ImGui", "QtWidgets"),
''')

# ── 3) TECH_W ────────────────────────────────────────────────────────────
span_replace("TECH_W", "TECH_W = {", '"gui_tool": 0.5,', '''TECH_W = {
    "cpuid_vendor": 3.0, "hyperv_leaf": 2.5, "io_backdoor": 3.0,
    "rdtsc_probe": 2.5, "sidt_sgdt": 2.5, "registry_probe": 3.0,
    "mac_oui": 2.5, "smbios_wmi": 3.0, "file_artifact": 2.5,
    "proc_window": 2.0, "disk_bios": 2.0, "timing_att": 2.0,
    "anti_debug": 2.5, "vm_strings": 2.0, "hwid_fp": 2.0,
    "vmcall_port": 2.5, "brand_strings": 1.5, "hook_bypass": 2.5,
    "vmx_patch": 2.0, "binary_ops": 1.0, "gui_tool": 0.5,
''')

# ── 4) CORE_SET (OCR_SET muadili) ────────────────────────────────────────
span_replace("CORE_SET",
             '# unpacker temasında "çekirdek" sayılan teknik aileler (OCR_SET muadili)',
             'OCR_SET = {"packer_upx", "unp_generic", "iat_rebuild", "opcode_table", "hook_inline", "disasm"}',
'''# VM tespit temasında "çekirdek" sayılan aileler (unpacker OCR_SET muadili) — MD F1/F6/F7/F8/F9/F14
CORE_SET = {"cpuid_vendor", "registry_probe", "mac_oui", "smbios_wmi", "file_artifact", "vm_strings"}
''')

# ── 5) HOT_FUNC ──────────────────────────────────────────────────────────
span_replace("HOT_FUNC", "HOT_FUNC = re.compile(",
             'r"reloc|import|section|memmap|walk|secur", re.I)',
'''HOT_FUNC = re.compile(
    r"detect|check|is_vm|virtual|vm_|vmdetect|hyperv|cpuid|rdtsc|sidt|sgdt|wmi|"
    r"registr|bios|smbios|mac_|adapter|artifact|process|window|debug|anti|bypass|"
    r"hook|patch|backdoor|disk|serial|pnp|pci|probe|fingerp|snapshot|qemu|kvm|xen|"
    r"vbox|vmware|hyper|scan|spoof|hide|fake|emul|guest|firmware|oui|query|escape|hwid|vmx", re.I)
''')

# ── 6) Puanlama: OCR_SET → CORE_SET; +2 tuple'u temaya ───────────────────
lit_replace("puan-core", "    if any(t in hits for t in OCR_SET):",
            "    if any(t in hits for t in CORE_SET):")
lit_replace("puan-bonus",
            '''    if any(t in hits for t in ("iat_rebuild", "opcode_table", "section_dumper", "disasm")):''',
            '''    if any(t in hits for t in ("io_backdoor", "sidt_sgdt", "vmcall_port", "vmx_patch")):''')

# ── 7) phase_report log satırı ───────────────────────────────────────────
lit_replace("rapor-log",
            '"katalog+proje → %s/UNPACKER_LAB/" % (U, fmt_n(len(ok)), fmt_n(lines), outdir, outdir))',
            '"katalog+proje → %s/VM_DETECT_LAB/" % (U, fmt_n(len(ok)), fmt_n(lines), outdir, outdir))')

# ── 8) _write_catalog: proje adı + katalog başlığı ───────────────────────
lit_replace("katalog-proj", '    proj = os.path.join(outdir, "UNPACKER_LAB")',
            '    proj = os.path.join(outdir, "VM_DETECT_LAB")')
span_replace("katalog-baslik", "A(\"# ALGOR\u0130TMA KATALO\u011eU",
             'unpacker (UPX, hook, IAT, opcode)\\n")',
'''A("# ALGOR\u0130TMA KATALO\u011eU (VM_DETECT_LAB) — %s repo, %s sat\u0131r canl\u0131 analizden \u00fcretildi\\n" %
      (fmt_n(nr), fmt_n(rep["lines_analyzed"])))
    A("> HARDCORE_EAT (gh_hardcore.py, MOD-14) \u00e7\u0131kt\u0131s\u0131 \u00b7 kaynak: virtualmachine_detect.md koleksiyonu \u00b7 tema: VM tespit/engelleme/bypass (CPUID, WMI/SMBIOS, MAC, artefakt, anti-debug, hook)\\n")
''')

# ── 9) Katalog snippet grupları ──────────────────────────────────────────
span_replace("katalog-gruplar", "    for s in snips:", "for g in (",
'''    for s in snips:
        nm = (s.get("name") or "").lower()
        for key, rxs in (
                ("cpuid_io", ("cpuid", "hyperv", "vendor", "sig", "leaf", "backdoor", "vmxh", "vmx")),
                ("wmi_smbios", ("wmi", "smbios", "bios", "win32", "registr", "dmidecode", "firmware", "rsmb")),
                ("timing_idt", ("rdtsc", "timing", "sidt", "sgdt", "idt", "gdt", "tsc")),
                ("artifact_mac", ("artifact", "mac", "adapter", "process", "service", "window", "file", "driver", "vmtools", "vbox", "disk")),
                ("bypass_hook", ("hook", "detour", "patch", "bypass", "spoof", "trampoline", "hide", "fake", "reflect", "isolation", "hypercall")),
                ("anti_debug", ("debug", "tracer", "breakpoint", "dbg", "ptrace"))):
            if any(x in nm for x in rxs):
                groups.setdefault(key, []).append(s); break
        else:
            groups.setdefault("diger", []).append(s)
    for g in ("cpuid_io", "wmi_smbios", "timing_idt", "artifact_mac", "bypass_hook", "anti_debug", "diger"):
''', include_start=False)

# ── 10) harvest docstring ────────────────────────────────────────────────
lit_replace("harvest-doc",
            '''    fpy.write('# -*- coding: utf-8 -*-\\n"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek '
              'unpacker kodları.\\nKaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""\\n\\n')''',
            '''    fpy.write('# -*- coding: utf-8 -*-\\n"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek '
              'VM tespit/engelleme/bypass kodları.\\nKaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""\\n\\n')''')

# ── 11) src/ iskeleti (ölçülmüş sıralamaya göre) ─────────────────────────
span_replace("src-iskelet", "    # ---- src/ iskeleti (ölçülmüş sıralamaya göre) ----",
             '"\\n".join(r for r in reqs if r) + "\\n")',
'''    # ---- src/ iskeleti (ölçülmüş sıralamaya göre) ----
    top_eng = [k for k in ("smbios_wmi", "cpuid_vendor", "registry_probe", "mac_oui", "file_artifact", "vm_strings")
               if k in tech]
    top_eng.sort(key=lambda k: -rep["technique_repos"].get(k, 0))   # ölçülen yaygınlık sırası
    top_eng = top_eng or ["smbios_wmi"]
    W(os.path.join(src, "vmdetect.py"), PRE_TPL
      .replace("@@NR@@", fmt_n(nr))
      .replace("@@WMI@@", fmt_n(trepo.get("smbios_wmi", 0)))
      .replace("@@REG@@", fmt_n(trepo.get("registry_probe", 0)))
      .replace("@@CPUID@@", fmt_n(trepo.get("cpuid_vendor", 0)))
      .replace("@@MAC@@", fmt_n(trepo.get("mac_oui", 0))))
    W(os.path.join(src, "engine.py"), OCR_TPL
      .replace("@@NR@@", fmt_n(nr)).replace("@@TOP@@", ", ".join(top_eng[:3])))
    W(os.path.join(src, "lab.py"), SOLVER_TPL
      .replace("@@DBG@@", fmt_n(trepo.get("anti_debug", 0)))
      .replace("@@DEPS@@", ", ".join(rep["top_deps"][:8]))
      .replace("@@NR@@", fmt_n(nr)))
    W(os.path.join(proj, "README.md"), PROJ_README
      .replace("@@NR@@", fmt_n(nr)).replace("@@LINES@@", fmt_n(rep["lines_analyzed"]))
      .replace("@@MB@@", fmt_n(rep["download_mb"]))
      .replace("@@CF@@", fmt_n(rep["code_files"]))
      .replace("@@ENG@@", top_eng[0])
      .replace("@@SNIP@@", str(kept_py + kept_js)))
    reqs = ["pywin32", "wmi", "construct"]
    W(os.path.join(proj, "requirements.txt"),
      "\\n".join(r for r in reqs if r) + "\\n")
''')

# ── 12) PRE_TPL / OCR_TPL / SOLVER_TPL / PROJ_README ─────────────────────
span_replace("tpl-tumu", "PRE_TPL = '''", "Kullanım: `pip install -r requirements.txt` sonra `python3 -m src.lab`.\n'''",
'''PRE_TPL = \'\'\'# -*- coding: utf-8 -*-
"""VM_DETECT_LAB çekirdek — @@NR@@ repodan ölçülmüş en yaygın tespit zinciri.
Evren taraması: wmi/smbios @@WMI@@ repo, registry @@REG@@, cpuid @@CPUID@@, mac @@MAC@@."""
import ctypes, platform


def bios_vendor() -> str:
    """SMBIOS üreticisi — ölçülen 1 numaralı aile: smbios_wmi (RSMB / /sys/class/dmi)."""
    if platform.system() == "Windows":
        import ctypes.wintypes as wt
        g = ctypes.windll.kernel32.GetSystemFirmwareTable
        g.argtypes = [wt.DWORD, wt.DWORD, ctypes.POINTER(ctypes.c_char), wt.DWORD]
        need = g(0x52534D42, 0, None, 0)            # 'RSMB'
        if need:
            buf = ctypes.create_string_buffer(need)
            g(0x52534D42, 0, buf, need)
            txt = buf.raw.decode("utf-8", "ignore").lower()
            for sig in ("vmware", "innotek", "virtualbox", "qemu", "xen", "hyper-v", "parallels"):
                if sig in txt:
                    return sig
        return ""
    for p in ("/sys/class/dmi/id/sys_vendor", "/sys/class/dmi/id/product_name"):
        try:
            return open(p).read().strip().lower()
        except OSError:
            continue
    return ""


def is_vm() -> bool:
    """Birleşik sezgi: SMBIOS üreticisi biliniyorsa VM.
    Ölçülen çekirdek aileler: cpuid_vendor + smbios_wmi (bkz. docs/ALGORITMA_KATALOGU.md)."""
    return bios_vendor() != ""
\'\'\'

OCR_TPL = \'\'\'# -*- coding: utf-8 -*-
"""VM_DETECT_LAB motor seçici — @@NR@@ repoda ölçülen en yaygın sıralama: @@TOP@@.
Adaptor deseni: mevcut ilk kanalı otomatik seçer (wmi/smbios → registry → cpuid)."""


def make_engine(prefer=None):
    import importlib
    prefer = prefer or "wmi"
    for name in (prefer, "wmi", "winreg", "ctypes"):
        try:
            return importlib.import_module(name), name
        except ImportError:
            continue
    return None, "yok"


if __name__ == "__main__":
    print("make_engine(prefer) → (modül, ad); ayrıntı: docs/ALGORITMA_KATALOGU.md")
\'\'\'

SOLVER_TPL = \'\'\'# -*- coding: utf-8 -*-
"""VM_DETECT_LAB orkestratör — vmdetect.bios_vendor → is_vm → engine kanalı.
Ölçüm: anti-debug @@DBG@@ repoda görüldü (IsDebuggerPresent/NtQuery*).
Evren: @@NR@@ repo · Yaygın ekosistem: @@DEPS@@"""
from vmdetect import bios_vendor, is_vm
from engine import make_engine


def run():
    mod, name = make_engine()
    return {"vm": is_vm(), "vendor": bios_vendor(), "engine": name}


if __name__ == "__main__":
    print(run())
\'\'\'

PROJ_README = \'\'\'# VM_DETECT_LAB
HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **@@NR@@ repo / @@LINES@@ satır
kaynak kodun canlı analizinden** sentezlenen VM tespit laboratuvarı.
Tema: VM tespit/engelleme/bypass — CPUID, RDTSC, SIDT, WMI/SMBIOS, MAC OUI,
artefaktlar, anti-debug, hook/bypass, .vmx yamaları.

- Analiz kapsamı: @@MB@@ MB tarball indirildi, @@CF@@ kod dosyası satır satır tarandı.
- Ölçülen en yaygın kanal: `@@ENG@@`
- `harvest/`: analiz sırasında hasat edilen @@SNIP@@ gerçek VM tespit/bypass kodu (kaynak atıflı).
- `docs/ALGORITMA_KATALOGU.md`: tüm yöntem dağılımı + top repo listesi + en iyi kodlar.
- `src/`: ölçülmüş mimariye göre bios_vendor → is_vm → engine zinciri.

Kullanım: `pip install -r requirements.txt` sonra `python3 -m src.lab`.
''')

# ── 13) CLI varsayılanları ───────────────────────────────────────────────
lit_replace("cli-out", '    ap.add_argument("-o", "--out", default="results/hardcore_unpacker")',
            '    ap.add_argument("-o", "--out", default="results/hardcore_vmdetect")')
lit_replace("cli-mddir", '    ap.add_argument("--md-dir", default="CAPTCHA_COZ", help="repo içindeki MD klasörü")',
            '    ap.add_argument("--md-dir", default="virtualmachine_detect", help="repo içindeki MD klasörü")')
lit_replace("cli-tag", '    ap.add_argument("--tag", default="unpacker", help="harvest dosya etiketi")',
            '    ap.add_argument("--tag", default="vmdetect", help="harvest dosya etiketi")')

if fails:
    print("\nFAIL x%d:" % len(fails))
    for f in fails:
        print("  -", f)
    sys.exit(1)

open(P, "w", encoding="utf-8").write(src)
py_compile.compile(P, doraise=True)

# doğrulama: yeni tema marker'ları dosyada var mı?
need = ["VM_DETEKT uyarlaması", '"cpuid_vendor":', '"vmx_patch":',
        'CORE_SET = {"cpuid_vendor"', "vmware.log", "00:0C:29",
        "VM_DETECT_LAB", "results/hardcore_vmdetect", 'default="vmdetect"']
miss = [m for m in need if m not in open(P, encoding="utf-8").read()]
if miss:
    print("DOĞRULAMA FAIL:", miss)
    sys.exit(1)
print("\ngh_hardcore.py VM_DETEKT uyarlaması yazıldı + py_compile OK + marker doğrulama OK")
