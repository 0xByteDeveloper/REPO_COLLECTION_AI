# -*- coding: utf-8 -*-
"""FIRSTSCAN_LAB çekirdek — 23.7K repodan ölçülmüş en yaygın tespit zinciri.
Evren taraması: wmi/smbios 1.8K repo, registry 859, cpuid 1.3K, mac 746."""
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
