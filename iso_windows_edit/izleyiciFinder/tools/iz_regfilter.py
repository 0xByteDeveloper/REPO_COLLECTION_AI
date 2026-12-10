#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
iz_regfilter.py — x8 hasat sonrası registry temizlik
Giriş kaynağı agresif PS ayrıştırma: oturum/performans sabitleme betiklerinden
sızan, telemetri OLMAYAN Winlogon/PerfOptions değerleri registry tablosuna
dword-good-0 olarak girmiş. Bunlar startup katmanının işi (Shell/Userinit
hijack denetimi st_wl_* girişlerinde) — registry'de dword olarak dururlarsa
probe_good çakışması yaratırlar (temiz modda HIJACK yanlış pozitifi).
"""
import json, os, re, sys

BASE = os.path.dirname(os.path.abspath(__file__))
DBP = os.path.join(BASE, "..", "repo", "iso_windows_edit", "izleyiciFinder",
                   "data", "izleyici_db.json")

# telemetri DEĞIL: oturum kabuğu / performans / oturum açma sabitleme değerleri
DENY_VALUES = {
    "shell", "userinit", "waittokillservicetimeout", "autorestartshell",
    "autoadminlogon", "cachedlogonscount", "forceunlocklogon",
    "syncforegroundpolicy", "enablefirstlogonanimation", "restartapps",
    "cpupriority", "iopriority", "cpupriorityclass", "iopriorityclass",
    "cpupriorityclass -type", "iopriorityclass -type", "cpupriority -type",
    "iopriority -type", "autologoncount", "dontdisplaylastusername",
}
DENY_PATH = re.compile(r"(?i)winlogon|perfoptions|image file execution")


def reg_deny(row) -> bool:
    v = (row.get("value", "") or "").strip().lower()
    p = (row.get("path", "") or "")
    return v in DENY_VALUES and DENY_PATH.search(p) is not None


def main():
    dry = "--dry" in sys.argv
    with open(DBP, encoding="utf-8") as f:
        db = json.load(f)
    before = len(db["registry"])
    removed = [r for r in db["registry"] if reg_deny(r)]
    db["registry"] = [r for r in db["registry"] if not reg_deny(r)]
    print(f"registry: {before:,} -> {len(db['registry']):,} (çıkarılan: {len(removed)})")
    for r in removed[:15]:
        print("  -", r.get("value"), "@", (r.get("path", "")[:60]))
    if len(removed) > 15:
        print(f"  … +{len(removed) - 15} daha")
    if not dry:
        with open(DBP, "w", encoding="utf-8") as f:
            json.dump(db, f, ensure_ascii=False, indent=1)
        print("KAYDEDİLDİ")


if __name__ == "__main__":
    main()
