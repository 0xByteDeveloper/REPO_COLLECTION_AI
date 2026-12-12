#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""db_kalkan.py — KRİTİK KALKAN DB temizleyici (x15 · v1.5.1)

Kök neden (Clone of Admib VM kazası, 2026-12-11): iz_deep.py'nin 306k-repo
madenciliği data/izleyici_db.json 'processes' dizisine svchost.exe, dwm.exe,
sihost.exe, MsMpEng.exe, TrustedInstaller.exe, dllhost.exe... gibi sistem
süreçlerini sokmuştu. find.cpp süreç modülü bunları 'çalışıyor + ağa bağlı'
görünce KAN EMİCİ sayıp taskkill üretiyor, kapatan --uygula da çalıştırıyordu
→ svchost.exe her VM'de ağa bağlıdır → taskkill /f /im "svchost.exe" → tüm
servis taşıyıcıları öldü → 0xEF CRITICAL_PROCESS_DIED mavi ekran.

Bu araç processes dizisini kalkan.hpp'teki vetted İZİNLİ listeye indirger
(src/kalkan.hpp IZINLILER ile aynı küme — tek kaynak orası, burada kopyadır;
değiştirirsen ikisini birlikte güncelle). Çıkarılan girişler rapor olarak
state/kalkan_cikarilan.json'a yazılır — kayıp yok, iz var.

Kullanım:  python3 tools/db_kalkan.py            (data/izleyici_db.json yerinde)
           python3 tools/db_kalkan.py --yedek    (önce .kalkan_yedek kopyası)
"""
import json
import sys
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DB = ROOT / "data" / "izleyici_db.json"
RAPOR = ROOT / "state" / "kalkan_cikarilan.json"

# src/kalkan.hpp IZINLILER — vetted telemetri/güncelleme/gözlemci kümesi
IZINLI = {
    "compattelrunner", "wsqmcons", "msoia", "vsceip", "wuauclt", "mousocoreworker",
    "onedrive", "widgets",
    "nvtelemetrycontainer", "nvbackend", "nvcontainer", "nvsmiter",
    "googleupdate", "googleupdater", "googlecrashhandler", "googlecrashhandler64",
    "microsoftedgeupdate", "edgeupdate", "braveupdate", "opera_autoupdate",
    "jusched", "adobearm", "esrv",
    "lghub_agent", "logioptionsplus_agent", "razersynapse",
    "steelseriesgg", "steelseriesggclient",
    "usoclient", "waasmedic", "devicecensus", "celpprov", "percossession",
    "officeclicktorun", "integrator", "onedrivestandaloneupdater",
}

# YASAK adları İZİNLİ olmayan her şey zaten çıkar; bunlar raporda ayrıca
# 'KRİTİK' etiketiyle işaretlenir (kaza kanıt zinciri görünsün diye)
YASAK = {
    "smss", "csrss", "wininit", "winlogon", "services", "lsass", "svchost",
    "system", "registry", "memcompression", "memory compression", "idle",
    "secure system", "dwm", "dwminit", "sihost", "taskhostw", "taskhost",
    "explorer", "userinit", "conhost", "fontdrvhost", "dllhost", "runtimebroker",
    "shellhost", "startmenuexperiencehost", "searchhost", "searchapp", "searchui",
    "textinputhost", "ctfmon", "applicationframehost", "systemsettings",
    "audiodg", "wudfhost", "spoolsv", "wermgr", "sppsvc", "searchindexer",
    "gamingservices", "gamingservicesnet", "msmpeng", "nissrv",
    "securityhealthservice", "securityhealthsystray", "trustedinstaller",
    "tiworker", "wusa", "vmtoolsd", "vm3dservice", "vmwaretray", "vmwareuser",
}


def norm(ad: str) -> str:
    s = ad.strip().strip('"')
    par = s.find(" (")
    if par != -1:
        s = s[:par]
    s = s.lower()
    if s.endswith(".exe") or s.endswith(".dll"):
        s = s.rsplit(".", 1)[0]
    return s.strip()


def main() -> int:
    if not DB.exists():
        print(f"HATA: {DB} yok"); return 1
    yedekle = "--yedek" in sys.argv
    if yedekle:
        shutil.copy2(DB, DB.with_suffix(".json.kalkan_yedek"))
        print(f"yedek: {DB.with_suffix('.json.kalkan_yedek').name}")

    db = json.loads(DB.read_text(encoding="utf-8"))
    procs = db.get("processes", [])
    kalan, cikarilan = [], []
    for e in procs:
        ad = e.get("name", "")
        n = norm(ad)
        if n in IZINLI:
            e["vetted"] = True
            e["risk"] = e.get("risk", "") + " · KRİTİK KALKAN: vetted izinli (x15)"
            kalan.append(e)
        else:
            cikarilan.append({
                "name": ad,
                "etiket": "KRİTİK/YASAK" if n in YASAK else "VETTED-DEĞİL",
                "gerekce": ("kaza kök nedeni sınıfı — asla taskkill edilemez (kalkan.hpp YASAKLAR)"
                            if n in YASAK else
                            "vetted izinli listede değil — DOKUNMA (yanlış suçlama yok)"),
                "kayit": e,
            })
    db["processes"] = kalan

    RAPOR.parent.mkdir(parents=True, exist_ok=True)
    RAPOR.write_text(json.dumps({
        "tarih": "2026-12-12",
        "arac": "db_kalkan.py (x15 KRİTİK KALKAN)",
        "kaynak": "data/izleyici_db.json",
        "toplam_once": len(procs),
        "kalan_vetted": len(kalan),
        "cikarilan": len(cikarilan),
        "kritik_sayi": sum(1 for c in cikarilan if c["etiket"] == "KRİTİK/YASAK"),
        "cikarilan_liste": cikarilan,
    }, ensure_ascii=False, indent=1), encoding="utf-8")

    DB.write_text(json.dumps(db, ensure_ascii=False, separators=(",", ":")),
                  encoding="utf-8")

    print(f"processes: {len(procs)} → {len(kalan)} vetted "
          f"({len(cikarilan)} çıkarıldı, {sum(1 for c in cikarilan if c['etiket'] == 'KRİTİK/YASAK')} kritik)")
    print(f"rapor:     {RAPOR}")
    if any(norm(c['name']) in {"svchost", "dwm", "sihost", "msmpeng", "trustedinstaller"}
           for c in cikarilan):
        print("NOT: svchost/dwm/sihost/MsMpEng/TrustedInstaller bu listede — "
              "v1.5.0 mavi ekran zincirinin ta kendisi.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
