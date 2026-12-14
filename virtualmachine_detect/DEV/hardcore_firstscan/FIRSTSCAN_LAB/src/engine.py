# -*- coding: utf-8 -*-
"""FIRSTSCAN_LAB motor seçici — 23.7K repoda ölçülen en yaygın sıralama: vm_strings, smbios_wmi, cpuid_vendor.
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
