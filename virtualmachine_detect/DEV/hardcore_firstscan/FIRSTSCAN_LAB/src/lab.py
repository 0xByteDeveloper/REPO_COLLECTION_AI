# -*- coding: utf-8 -*-
"""FIRSTSCAN_LAB orkestratör — vmdetect.bios_vendor → is_vm → engine kanalı.
Ölçüm: anti-debug 581 repoda görüldü (IsDebuggerPresent/NtQuery*).
Evren: 23.7K repo · Yaygın ekosistem: numpy, @types/node, typescript, react, requests, react-dom, pandas, matplotlib"""
from vmdetect import bios_vendor, is_vm
from engine import make_engine


def run():
    mod, name = make_engine()
    return {"vm": is_vm(), "vendor": bios_vendor(), "engine": name}


if __name__ == "__main__":
    print(run())
