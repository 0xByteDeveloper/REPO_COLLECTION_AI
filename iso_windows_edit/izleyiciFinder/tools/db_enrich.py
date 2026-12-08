#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""db_enrich.py — Faz-4 IOC çıktısını (ioc.json) izleyici_db.json'a birleştirir.
Yüksek güvenilirlik eşiği: sadece analiste çok geçen adlar girer.
Kaynak işareti: "ioc-faz4 (306k repo analizi, N kez)".
Yedek: izleyici_db.json.bak"""
import json
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DB = ROOT / "data" / "izleyici_db.json"
IOC = Path("/home/z/my-project/data/izleyici/ioc.json")

ES_SVC = 8     # servis adı: en az 8 kez
ES_TASK = 6
ES_REG = 6
ES_DRV = 8
ES_DOM = 5      # hosts depolarında en az 5 kez engellenmiş

KNOWN_HIVE = {"HKLM": "HKLM", "HKCU": "HKCU"}


def main():
    if not IOC.exists():
        print(f"HATA: {IOC} yok — önce iz_pipeline.py phase4 calistir", file=sys.stderr)
        return 1
    ioc = json.loads(IOC.read_text())
    db = json.loads(DB.read_text())

    have_svc = {e["name"].lower() for e in db["services"]}
    have_task = {e["path"].lower() for e in db["tasks"]}
    have_reg = {(e["hive"], e["path"], e["value"]).__str__().lower() for e in db["registry"]}
    have_dom = set()
    for lst in (db["domains"].get("ms_telemetry", []),
                *db["domains"].get("thirdparty", {}).values()):
        have_dom.update(lst)

    added = {"svc": 0, "task": 0, "reg": 0, "drv": 0, "dom": 0}

    # --- servisler ---
    for name, cnt in ioc.get("services", {}).items():
        if cnt < ES_SVC or name.lower() in have_svc:
            continue
        if len(name) > 48 or not name[0].isalpha():
            continue
        db["services"].append({
            "name": name, "display": f"(analizden: {name})", "family": "ioc",
            "risk": f"306k repo analizinde {cnt} kez geçen servis — kapatılması önerilir",
            "close": f'sc stop "{name}" & sc config "{name}" start= disabled',
            "source": f"ioc-faz4 ({cnt} kez)",
        })
        have_svc.add(name.lower())
        added["svc"] += 1

    # --- görevler ---
    for path, cnt in ioc.get("tasks", {}).items():
        if cnt < ES_TASK or path.lower() in have_task:
            continue
        db["tasks"].append({
            "path": path, "family": "ioc",
            "risk": f"306k repo analizinde {cnt} kez devre dışı bırakılan görev",
            "close": f'schtasks /change /tn "{path}" /disable',
        })
        have_task.add(path.lower())
        added["task"] += 1

    # --- registry ---
    for path, cnt in ioc.get("registry", {}).items():
        if cnt < ES_REG:
            continue
        p = path.replace("/", "\\")
        hive, rest = (p.split("\\", 1) + [""])[:2]
        hive = {"HKLM": "HKLM", "HKCU": "HKCU", "HKCR": "HKLM",
                "HKEY_LOCAL_MACHINE": "HKLM", "HKEY_CURRENT_USER": "HKCU"}.get(hive)
        if not hive or not rest:
            continue
        key = (hive, rest, "").__str__().lower()
        if (hive, rest).__str__().lower() in {k.rsplit("|", 2)[0] for k in have_reg}:
            continue
        # değer adı çıkarımı: son segment (yoksa AllowTelemetry benzeri olmayabilir) — yol kaydı olarak ekle
        db["registry"].append({
            "hive": hive, "path": rest, "value": "",
            "type": "dword", "good": "0",
            "risk": f"306k repo analizinde {cnt} kez geçen anahtar yolu",
            "why": "analiz kaynaklı anahtar — elle doğrula",
            "source": f"ioc-faz4 ({cnt} kez)",
        })
        added["reg"] += 1

    # --- sürücüler ---
    for name, cnt in ioc.get("drivers", {}).items():
        if cnt < ES_DRV or name.lower() in {d["name"].lower() for d in db["drivers"]}:
            continue
        if not name.endswith((".sys", ".inf")):
            continue
        db["drivers"].append({
            "name": name, "family": "ioc",
            "risk": f"306k repo analizinde {cnt} kez geçen sürücü dosyası — incele",
            "verdict": "izle",
        })
        added["drv"] += 1

    # --- domainler (hosts depolarından) ---
    derived = []
    for dom, cnt in ioc.get("domains_hosts", {}).items():
        if cnt < ES_DOM or dom in have_dom:
            continue
        if len(dom) > 60 or " " in dom:
            continue
        derived.append(dom)
    if derived:
        db["domains"]["hosts_derived"] = derived
        added["dom"] = len(derived)

    # yedek + yaz
    shutil.copy(DB, DB.with_suffix(".json.bak"))
    DB.write_text(json.dumps(db, ensure_ascii=False, indent=2))
    print(f"OK: {DB.name} zenginlestirildi: "
          f"+{added['svc']} servis, +{added['task']} gorev, +{added['reg']} reg, "
          f"+{added['drv']} surucu, +{added['dom']} hosts-domain")
    print("Yedek: izleyici_db.json.bak")
    print("Sonraki: cd izleyiciFinder && make && ./izleyici selfcheck")
    return 0


if __name__ == "__main__":
    sys.exit(main())
