#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
reset_deep.py — izleyiciFinder DB'den tüm 'deep' girişleri söker.
Merge hataları (HKLM\\HKLM çift öneki, (Default) değerleri, değişken sızıntıları,
\\* jokersiz klasör görevleri) temiz bir şekilde YENİDEN eklenmek üzere geri alınır.
El yapımı v1 girişleri (deep işaretsiz) DOKUNULMAZ kalır.
Kullanım: python3 scripts/reset_deep.py [--dry]
"""
import json, os, sys

DB = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                  "..", "repo", "iso_windows_edit", "izleyiciFinder", "data", "izleyici_db.json")
DRY = "--dry" in sys.argv

with open(DB, encoding="utf-8") as f:
    db = json.load(f)

report = {}

def strip_list(key):
    if key not in db or not isinstance(db[key], list):
        return
    before = len(db[key])
    db[key] = [e for e in db[key]
               if not (isinstance(e, dict) and e.get("deep"))]
    report[key] = (before, before - len(db[key]))

for k in ("services", "tasks", "registry", "etw_autologgers", "drivers", "appx", "processes"):
    strip_list(k)

# hosts_derived alanı: deep merge'dan gelenler — v1'de yoktu, hepsi derin analizden
doms = db.get("domains", {})
if "hosts_derived" in doms and isinstance(doms["hosts_derived"], list):
    n = len(doms["hosts_derived"])
    del doms["hosts_derived"]
    report["domains.hosts_derived"] = (n, n)

# derin analiz metasını geri al (yeniden yazılacak)
db.setdefault("_meta", {})
if "deep_analysis" in db["_meta"]:
    del db["_meta"]["deep_analysis"]
db.pop("_deep_methods", None)

print("SÖKÜLEN DERİN GİRİŞLER:")
for k, (b, r) in report.items():
    print(f"  {k}: {b} -> {b - r}  (-{r})")
if not report:
    print("  (hiçbir deep girişi yok)")

if DRY:
    print("DRY — kayıt yok")
else:
    with open(DB, "w", encoding="utf-8") as f:
        json.dump(db, f, ensure_ascii=False, indent=1)
    print(f"YAZILDI: {DB}")
