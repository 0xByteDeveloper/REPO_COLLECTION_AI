# -*- coding: utf-8 -*-
"""VM_DETECT_LAB orkestratör — vmdetect.bios_vendor → is_vm → engine kanalı.
Ölçüm: anti-debug 197 repoda görüldü (IsDebuggerPresent/NtQuery*).
Evren: 1.7K repo · Yaygın ekosistem: @types/node, @types/react, @types/react-dom, typescript, ast, fcntl, authors, errno"""
from vmdetect import bios_vendor, is_vm
from engine import make_engine


def run():
    mod, name = make_engine()
    return {"vm": is_vm(), "vendor": bios_vendor(), "engine": name}


if __name__ == "__main__":
    print(run())
