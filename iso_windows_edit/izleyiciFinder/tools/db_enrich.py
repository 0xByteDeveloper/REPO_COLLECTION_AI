#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""db_enrich.py v2 — Faz-4 IOC'lerini izleyici_db.json'a GÜVENLİ şekilde birleştirir.
v2 dersleri (gürültü önleme):
  - drivers: ALINMAZ (README'lerdeki .sys geçişleri dokümantasyon gürültüsü)
  - registry: ALINMAZ (iyi-değer ('good') IOC'den çıkarılamaz — yanlış 0 önermek tehlikeli)
  - services: >= 6 kez geçenler (kapatma komutu güvenli, şemaya uygun)
  - tasks: >= 4 kez geçenler
  - domains_hosts: SADECE telemetri-marka setine ait ikinci-seviye alan adlarının
    alt alan adları (microsoft.com, msn.com, windows.com, msedge.net, bing.com,
    live.com, xbox.com, office.com/net, visualstudio.com, nvidia.com, google.com,
    googleapis.com, gvt2.com, doubleclick.net, msft.net, msocsp.com ...)
    VE >= 3 hosts dosyasında geçenler; üst sınır 400.
Yedek: izleyici_db.json.bak"""
import json
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DB = ROOT / "data" / "izleyici_db.json"
IOC = Path("/home/z/my-project/data/izleyici/ioc.json")

ES_SVC = 6
ES_TASK = 4
ES_DOM = 3
DOM_CAP = 400

# telemetri-marka ikinci seviye alan adları (hosts'tan gelenler bunların alt alan adlarıysa)
BRAND = {
    "microsoft.com", "msn.com", "windows.com", "msedge.net", "bing.com",
    "live.com", "xbox.com", "office.com", "office.net", "visualstudio.com",
    "nvidia.com", "google.com", "googleapis.com", "gvt2.com", "doubleclick.net",
    "msft.net", "msocsp.com", "microsoftonline.com", "microsoftstore.com",
    "windowsupdate.com", "delivery.mp.microsoft.com", "windows.net", "azure.com",
    "akamai.net", "cloudfront.net",
}


def brand_root(dom: str) -> bool:
    parts = dom.split(".")
    if len(parts) < 3:
        return False
    return ".".join(parts[-3:]) in BRAND or ".".join(parts[-2:]) in BRAND


def main():
    if not IOC.exists():
        print(f"HATA: {IOC} yok — once iz_pipeline.py phase4", file=sys.stderr)
        return 1
    ioc = json.loads(IOC.read_text())
    db = json.loads(DB.read_text())
    have_svc = {e["name"].lower() for e in db["services"]}
    have_task = {e["path"].lower() for e in db["tasks"]}
    have_dom = set()
    for lst in (db["domains"].get("ms_telemetry", []),
                *db["domains"].get("thirdparty", {}).values()):
        have_dom.update(lst)
    added = {"svc": 0, "task": 0, "dom": 0}

    for name, cnt in ioc.get("services", {}).items():
        if cnt < ES_SVC or name.lower() in have_svc:
            continue
        if len(name) > 48 or not name[0].isalpha() or "." in name and not name.count(".") <= 1:
            continue
        db["services"].append({
            "name": name, "display": f"(analizden: {name})", "family": "ioc",
            "risk": f"306k repo analizinde {cnt} kez kapatılması önerilen servis",
            "close": f'sc stop "{name}" & sc config "{name}" start= disabled',
            "source": f"ioc-faz4 ({cnt} kez)",
        })
        have_svc.add(name.lower())
        added["svc"] += 1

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

    derived = []
    for dom, cnt in sorted(ioc.get("domains_hosts", {}).items(), key=lambda kv: -kv[1]):
        if len(derived) >= DOM_CAP:
            break
        if cnt < ES_DOM or dom in have_dom or len(dom) > 60 or " " in dom:
            continue
        if not brand_root(dom):
            continue
        derived.append(dom)
    if derived:
        db["domains"]["hosts_derived"] = derived
        added["dom"] = len(derived)

    shutil.copy(DB, DB.with_suffix(".json.bak"))
    DB.write_text(json.dumps(db, ensure_ascii=False, indent=2))
    print(f"OK: zenginlestirildi: +{added['svc']} servis, +{added['task']} gorev, "
          f"+{added['dom']} hosts-domain (marka-filtreli, max {DOM_CAP})")
    print("Sonraki: cd izleyiciFinder && make && ./izleyici selfcheck && ./izleyici db domains | grep -c .")
    return 0


if __name__ == "__main__":
    sys.exit(main())
