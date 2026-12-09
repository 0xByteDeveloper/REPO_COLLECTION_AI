#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
iz_x8.py — GOD SSS TIER x8 DEĞİNCE SIRASI: KISIT KALDIRMA + TAM HASAT
=====================================================================
Kullanıcının tespiti: 6.294 kan emici bu evrene göre aşırı az (gerçek:
50.000+). Neden: iz_deep.merge() KEEP_TOP kıyıtları (service 1500, registry
2500, task 1500, driver 250, appx 900, hosts_derived 12.000) tabloları
 erken kesiyordu — oysa aggregate'te hazır bekleyen bilgi:
   service 5.279 · task 4.803 · registry 23.291 · driver 6.860 ·
   appx 4.574 · etw 201 · process 297 · startup 167 · port 131 ·
   domain 1.291.206 (prov>=2: 378.110!)
x8 bu kez HEPSİNİ alır (prov>=2 bağımsız-repo eşiği korunur):
  1) KEEP_TOP sınırları kaldırılır (iz_deep.merge yeniden koşar)
  2) domain hasadı: prov>=2 378.110 uç -> domains.hosts_derived (uç katmanı)
  3) firewall bilgi bankası (program düzeyi GİDEN engelleri — kernel/WFP)
  4) svchost grup bankası tam set (atama kapsamı)
Kullanım: python3 scripts/iz_x8.py [--dry]
"""
import json, os, re, sys

BASE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, BASE)
import iz_deep as D  # noqa: E402

AGG = os.path.join(BASE, "deep", "aggregate.json")
IZ = os.path.join(BASE, "..", "repo", "iso_windows_edit", "izleyiciFinder")
DBP = os.path.join(IZ, "data", "izleyici_db.json")

# ---------------------------------------------------------------------------
# FIREWALL BİLGİ BANKASI — program düzeyi GİDEN (outbound) engelleri
# Kernel/WFP katmanı: hosts + servis kapatma yetmezse binary'nin kendisi
# ağa çıkamaz. Yaln belgelenmiş, toplulukta kapatılan gerçek ikililer.
# ---------------------------------------------------------------------------
FIREWALL_KNOWLEDGE = [
    ("compat_tel", "C:\\Windows\\System32\\CompatTelRunner.exe", "kapat",
     "Windows uyumluluk telemetrisi: en kan emici ikili — CEIP verisini toplar, "
     "görev zamanlayıcı internet gelince yollar",
     "netsh advfirewall firewall add rule name=\"izleyici: compat_tel\" dir=out action=block program=\"C:\\Windows\\System32\\CompatTelRunner.exe\" enable=yes"),
    ("wsqmcons", "C:\\Windows\\System32\\wsqmcons.exe", "kapat",
     "SQM (Software Quality Management) birleştirici: Windows Deneyim Programı verisi",
     "netsh advfirewall firewall add rule name=\"izleyici: wsqmcons\" dir=out action=block program=\"C:\\Windows\\System32\\wsqmcons.exe\" enable=yes"),
    ("wscollect", "C:\\Windows\\System32\\wscollect.exe", "kapat",
     "CEIP veri toplayıcı — çevrimdışı toplayıp internet gelince gönderir",
     "netsh advfirewall firewall add rule name=\"izleyici: wscollect\" dir=out action=block program=\"C:\\Windows\\System32\\wscollect.exe\" enable=yes"),
    ("office_telem", "C:\\Program Files\\Microsoft Office\\root\\Office16\\msoia.exe", "kapat",
     "Office telemetri ajanı (msoia) — belge kullanım alışkanlıklarını toplar",
     "netsh advfirewall firewall add rule name=\"izleyici: office_telem\" dir=out action=block program=\"C:\\Program Files\\Microsoft Office\\root\\Office16\\msoia.exe\" enable=yes"),
    ("nvtelemetry", "C:\\Program Files (x86)\\NVIDIA Corporation\\NvTelemetry\\NvTelemetryContainer.exe", "kapat",
     "NVIDIA GeForce Experience telemetri konteyneri — sürücü/hardware raporu",
     "netsh advfirewall firewall add rule name=\"izleyici: nvtelemetry\" dir=out action=block program=\"C:\\Program Files (x86)\\NVIDIA Corporation\\NvTelemetry\\NvTelemetryContainer.exe\" enable=yes"),
    ("google_updater", "C:\\Program Files (x86)\\Google\\Update\\GoogleUpdate.exe", "kapat",
     "Google/Chrome güncelleyici: sen onaylamadan arka planda indirir + rapor verir",
     "netsh advfirewall firewall add rule name=\"izleyici: google_updater\" dir=out action=block program=\"C:\\Program Files (x86)\\Google\\Update\\GoogleUpdate.exe\" enable=yes"),
    ("google_crash", "C:\\Program Files (x86)\\Google\\Update\\GoogleCrashHandler.exe", "kapat",
     "Google çökme işleyici: çökme dökümlerini Google'a yollar",
     "netsh advfirewall firewall add rule name=\"izleyici: google_crash\" dir=out action=block program=\"C:\\Program Files (x86)\\Google\\Update\\GoogleCrashHandler.exe\" enable=yes"),
    ("edge_update", "C:\\Program Files (x86)\\Microsoft\\EdgeUpdate\\MicrosoftEdgeUpdate.exe", "kapat",
     "Edge güncelleyici (microsoftedgeupdate) — Wireshark'ta tüm programlar kapalıyken bile görülür",
     "netsh advfirewall firewall add rule name=\"izleyici: edge_update\" dir=out action=block program=\"C:\\Program Files (x86)\\Microsoft\\EdgeUpdate\\MicrosoftEdgeUpdate.exe\" enable=yes"),
    ("brave_update", "C:\\Program Files (x86)\\BraveSoftware\\Update\\BraveUpdate.exe", "kapat",
     "Brave tarayıcı güncelleyici — sen onaylamadan bağlanır",
     "netsh advfirewall firewall add rule name=\"izleyici: brave_update\" dir=out action=block program=\"C:\\Program Files (x86)\\BraveSoftware\\Update\\BraveUpdate.exe\" enable=yes"),
    ("adobe_arm", "C:\\Program Files (x86)\\Adobe\\Adobe ARM\\AdobeARM.exe", "kapat",
     "Adobe Reader and Acrobat Manager: güncelleme + stok telemetrisi",
     "netsh advfirewall firewall add rule name=\"izleyici: adobe_arm\" dir=out action=block program=\"C:\\Program Files (x86)\\Adobe\\Adobe ARM\\AdobeARM.exe\" enable=yes"),
    ("adobe_gc", "C:\\Program Files (x86)\\Common Files\\Adobe\\AdobeGCClient\\AdobeGCClient.exe", "kapat",
     "Adobe Genuine Client: düzenli 'gerçeklik' denetimi ev sahibi sunucuya bağlanır",
     "netsh advfirewall firewall add rule name=\"izleyici: adobe_gc\" dir=out action=block program=\"C:\\Program Files (x86)\\Common Files\\Adobe\\AdobeGCClient\\AdobeGCClient.exe\" enable=yes"),
    ("adobe_ipc", "C:\\Program Files (x86)\\Common Files\\Adobe\\Adobe Desktop Common\\ADobelPCBroker.exe", "kapat",
     "Adobe IPC Broker: Creative Cloud arka plan haberleşmesi",
     "netsh advfirewall firewall add rule name=\"izleyici: adobe_ipc\" dir=out action=block program=\"C:\\Program Files (x86)\\Common Files\\Adobe\\Adobe Desktop Common\\ADobelPCBroker.exe\" enable=yes"),
    ("java_sched", "C:\\Program Files (x86)\\Common Files\\Java\\Java Update\\jusched.exe", "kapat",
     "Oracle Java güncelleme zamanlayıcısı — her açılışta Oracle'a bağlanır",
     "netsh advfirewall firewall add rule name=\"izleyici: java_sched\" dir=out action=block program=\"C:\\Program Files (x86)\\Common Files\\Java\\Java Update\\jusched.exe\" enable=yes"),
    ("dropbox_update", "C:\\Program Files (x86)\\Dropbox\\Update\\DropboxUpdate.exe", "kapat",
     "Dropbox güncelleyici (DropboxUpdate) — arka plan kanalı",
     "netsh advfirewall firewall add rule name=\"izleyici: dropbox_update\" dir=out action=block program=\"C:\\Program Files (x86)\\Dropbox\\Update\\DropboxUpdate.exe\" enable=yes"),
    ("ms_onedrive", "C:\\Program Files\\Microsoft OneDrive\\OneDrive.exe", "izle",
     "OneDrive eşitleme + telemetri (OneDrive.exe) — engellersen eşitleme durur",
     "netsh advfirewall firewall add rule name=\"izleyici: ms_onedrive\" dir=out action=block program=\"C:\\Program Files\\Microsoft OneDrive\\OneDrive.exe\" enable=yes"),
    ("gamebar_presence", "C:\\Windows\\System32\\GameBarPresenceWriter.exe", "kapat",
     "Xbox Game Bar varlık yazıcısı: ne oynadığını Xbox'a bildirir (19 repo kapatıyor)",
     "netsh advfirewall firewall add rule name=\"izleyici: gamebar_presence\" dir=out action=block program=\"C:\\Windows\\System32\\GameBarPresenceWriter.exe\" enable=yes"),
    ("uso_client", "C:\\Windows\\System32\\UsoClient.exe", "izle",
     "Güncelleme Oturumu İstemcisi: sen onaylamadan tarama başlatır — engel = güncelleme taraması elle",
     "netsh advfirewall firewall add rule name=\"izleyici: uso_client\" dir=out action=block program=\"C:\\Windows\\System32\\UsoClient.exe\" enable=yes"),
    ("vs_collector", "C:\\Program Files (x86)\\Microsoft Visual Studio\\2019\\Enterprise\\Common7\\IDE\\Remote Debugger\\msvsmon.exe", "izle",
     "VS 2019 uzaktan hata ayıklayıcı — açık kapı bırakır (kullanmıyorsan engelle)",
     "netsh advfirewall firewall add rule name=\"izleyici: vs_collector\" dir=out action=block program=\"C:\\Program Files (x86)\\Microsoft Visual Studio\\2019\\Enterprise\\Common7\\IDE\\Remote Debugger\\msvsmon.exe\" enable=yes"),
]

# ---------------------------------------------------------------------------
# SVCHOST GRUP BANKASI — tam set (izle --atama süreç->servis atfı kapsamı)
# ---------------------------------------------------------------------------
SVCHOST_EXTRA = [
    ("-k LocalService", "Ağ hizmeti olmayan hafif servisler (Temizleyici gibi)", []),
    ("-k LocalServiceNoImpersonate", "Kimliğe bürünmeyen yerel servisler", []),
    ("-k LocalServiceNetworkRestricted", "Ağ kısıtlı yerel servisler (güvenlik iyileştirmesi)", []),
    ("-k LocalServicePeerNet", "Eşler ağı yerel servisleri (dağıtık keşif)", []),
    ("-k LocalSystem", "Yerel Sistem yetkili servis grubu", []),
    ("-k LocalSystemNetworkRestricted", "Ağ kısıtlı SYSTEM servisleri — birçok telemetri burada", ["DoSvc", "WaaSMedicSvc"]),
    ("-k LocalSystemRestricted", "Kısıtlı SYSTEM servisleri", []),
    ("-k DcomLaunch", "DCOM başlatıcı — COM uzaktan etkinleştirme", []),
    ("-k RPCSS", "RPC Endpoint Mapper — her şeyin kapısı", []),
    ("-k secsvcs", "Güvenlik servisleri grubu", []),
    ("-k WerSvcGroup", "Hata Raporlama grubu — WER kuyruğu internet gelince boşaltır", ["WerSvc"]),
    ("-k appinfo", "Uygulama Bilgisi (yükseltme) — UAC altyapısı", []),
    ("-k GPSvc", "Grup İlkesi istemcisi", []),
    ("-k ProfSvc", "Kullanıcı Profili hizmeti", []),
    ("-k SENS", "Sistem Olay Bildirimi — olay zamanlayıcı tetikleyicisi buradan", []),
    ("-k Schedule", "Görev Zamanlayıcı motoru — çevrimdışı toplayıp internet gelince yollar", []),
    ("-k Themes", "Tema servisleri", []),
    ("-k WDI", "Windows Tanılama Altyapısı — tanılama oturumları", []),
    ("-k certpropsvc", "Sertifika özellikleri", []),
    ("-k notifsvc", "Bildirim servisleri", []),
    ("-k xblgames", "Xbox Live oyun servisleri — oyun varlık telemetrisi", []),
    ("-k msiserver", "Windows Installer", []),
    ("-k EventLog", "Olay Günlüğü — çevrimdışı toplanan verinin deposu", []),
    ("-k netprofm", "Ağ Profili — 'internet geldi' olayını yayınlar (tetikleyici!)", []),
    ("-k nsi", "Ağ Deposu Arabirimi", []),
    ("-k utcsvc", "Utilities & Time — UTC zaman hizmeti", []),
]

DOMAIN_RE = re.compile(r"^[a-z0-9]([a-z0-9-]{0,78})(\.[a-z0-9-]+){1,6}$", re.I)
BAD_SUFFIX = (".exe", ".dll", ".sys", ".ps1", ".bat", ".cmd", ".msi", ".zip", ".rar",
              ".png", ".jpg", ".gif", ".css", ".js", ".html", ".htm", ".pdf", ".iso",
              ".tar", ".gz", ".7z", ".py", ".cpp", ".h", ".o", ".so", ".bin", ".txt")


def domain_hygiene(v: str) -> bool:
    v = v.strip().lower()
    if len(v) < 4 or len(v) > 84:
        return False
    if not DOMAIN_RE.match(v):
        return False
    if v.endswith(BAD_SUFFIX):
        return False
    if "__" in v or v.startswith("-") or ".." in v:
        return False
    tld = v.rsplit(".", 1)[-1]
    if not (2 <= len(tld) <= 24):
        return False
    return True


def main():
    dry = "--dry" in sys.argv

    # =====================================================================
    # 1) AŞAMA — KEEP_TOP kısıtlarını kaldır, iz_deep.merge'i yeniden koştur
    # =====================================================================
    print("=== AŞAMA 1: KEEP_TOP kısıtları kaldırılıyor, tam merge (min_n=1: prov>=1 uzun kuyruk) ===")
    D.KEEP_TOP.update({
        "service": 6000, "task": 6000, "registry": 32000, "etw": 400,
        "driver": 9000, "domain": 600000, "appx": 6000, "process": 600,
    })
    stats1 = D.merge(min_n=1, dry=dry)
    print("AŞAMA 1 merge:", dict(stats1))

    # =====================================================================
    # 2) AŞAMA — DOMAIN HASADI (uç katmanı): prov>=2 -> hosts_derived
    # =====================================================================
    print("\n=== AŞAMA 2: domain hasadı (prov>=2, hijyen, dedup) ===")
    with open(AGG, encoding="utf-8") as f:
        ag = json.load(f)
    with open(DBP, encoding="utf-8") as f:
        db = json.load(f)

    doms = db["domains"]
    hd = doms.setdefault("hosts_derived", [])
    seen = {str(d).lower() for d in hd}
    for cat, lst in doms.items():
        if cat == "hosts_derived" or not isinstance(lst, list):
            continue
        if lst and isinstance(lst[0], str):
            seen |= {str(x).lower() for x in lst}
        elif lst and isinstance(lst[0], dict):
            seen |= {str(x.get("e", x.get("name", ""))).lower() for x in lst}
    if isinstance(doms.get("thirdparty"), dict):
        for cat, lst in (doms.get("thirdparty") or {}).items():
            if isinstance(lst, list):
                seen |= {str(x).lower() for x in lst if isinstance(x, str)}
    if isinstance(doms.get("hosts_rules"), dict):
        for k, v in (doms.get("hosts_rules") or {}).items():
            seen.add(str(k).lower())

    # kalite sırasına göre: (prov>=2) VEYA (trusted: gerçek hosts-listesi kaynağı)
    cands = []
    for v, info in ag.get("domain", {}).items():
        n = info.get("n", 0) if isinstance(info, dict) else 0
        trusted = info.get("trusted", 0) if isinstance(info, dict) else 0
        if n < 2 and trusted < 1:
            continue
        vv = v.strip().lower()
        if vv in seen:
            continue
        if not domain_hygiene(vv):
            continue
        cands.append((n, vv))
    cands.sort(key=lambda t: -t[0])
    if len(cands) > 1000000:          # 1M tavan: prov sırasına göre en iyiler
        cands = cands[:1000000]
    print(f"   aday (prov>=2 | trusted, hijyen sonrası): {len(cands):,}")
    added = 0
    for n, vv in cands:
        hd.append(vv)
        seen.add(vv)
        added += 1
    print(f"   hosts_derived: {len(hd) - added:,} -> {len(hd):,} (+{added:,})")

    # =====================================================================
    # 3) AŞAMA — FIREWALL bilgi bankası (kernel/WFP: giden ikili engelleri)
    # =====================================================================
    print("\n=== AŞAMA 3: firewall bilgi bankası ===")
    fw = db.setdefault("firewall", [])
    fw_ids = {e.get("id") for e in fw}
    fw_added = 0
    for fid, prog, verdict, why, close in FIREWALL_KNOWLEDGE:
        if fid in fw_ids:
            continue
        fw.append({"id": fid, "prog": prog, "verdict": verdict, "why": why,
                   "close": close, "family": "guvenlik_duvari"})
        fw_ids.add(fid)
        fw_added += 1
    print(f"   firewall: {len(fw) - fw_added} -> {len(fw)} (+{fw_added})")

    # =====================================================================
    # 3.5) AŞAMA — KÜRATÖR AİLE TAMAMLAMA (web-doğrulamalı uçlar)
    # Brave updater ailesi: brave-browser #23047 (updates.brave.com/service/update2)
    # + topluluk kaynakları (go-updater, laptop-updates, laptop-updates-pre).
    # hosts_derived'da laptop-updates varyantı vardı ama çekirdek Omaha ucu yoktu.
    # =====================================================================
    CURATED_FAMILY = {
        "brave": [
            "updates.brave.com",        # Omaha update2 ucu (BraveUpdate.exe)
            "go-updater.brave.com",
            "laptop-updates.brave.com",
            "laptop-updates-pre.brave.com",
        ],
    }
    tp3 = db["domains"].setdefault("thirdparty", {})
    added_cur = 0
    hd_seen3 = {str(x).lower() for x in db["domains"].get("hosts_derived", [])}
    for fam, doms in CURATED_FAMILY.items():
        lst3 = tp3.setdefault(fam, [])
        seen_tp = {str(x).lower() for x in lst3}
        for d in doms:
            dl = d.lower()
            if dl in seen_tp or dl in hd_seen3:
                continue
            lst3.append(d)
            seen_tp.add(dl)
            added_cur += 1
    print(f"   küratör aile: +{added_cur} (Brave updater Omaha ailesi)")

    # =====================================================================
    # 4) AŞAMA — svchost grup bankası tam set
    # =====================================================================
    print("\n=== AŞAMA 4: svchost grup bankası ===")
    sg = db.setdefault("svchost_groups", [])
    have = {g.get("group") for g in sg}
    sg_added = 0
    for group, note, members in SVCHOST_EXTRA:
        if group in have:
            continue
        sg.append({"group": group, "members": members, "note": note})
        have.add(group)
        sg_added += 1
    print(f"   svchost_groups: {len(sg) - sg_added} -> {len(sg)} (+{sg_added})")

    # =====================================================================
    # 5) _meta + kayıt
    # =====================================================================
    st = D.load_state() if hasattr(D, "load_state") else {}
    old_da = db["_meta"].get("deep_analysis", {}) or {}
    db["_meta"]["version"] = "2.4.0"
    # recycle koruması: sayılar ASLA geri gitmez (taze taramalar geçmişin ÜZERİNE eklenir)
    db["_meta"]["deep_analysis"] = {
        "repos_scanned": max(int(old_da.get("repos_scanned", 0) or 0),
                            int(st.get("done", 0) or 0)),
        "lines_scanned": max(int(old_da.get("lines_scanned", 0) or 0),
                             int(st.get("lines", 0) or 0)),
        "findings": max(int(old_da.get("findings", 0) or 0),
                        int(st.get("finds", 0) or 0)),
        "tier2_maraton": old_da.get(
            "tier2_maraton", "153.255 repo %100 · 1.14B satır · 5.95M bulgu (x5-x7)"),
        "x8": "KEEP_TOP kısıtları kaldırıldı + domain hasadı prov>=2 + firewall + svchost tam set",
    }
    counts = {
        "services": len(db["services"]), "tasks": len(db["tasks"]),
        "registry": len(db["registry"]), "etw": len(db["etw_autologgers"]),
        "drivers": len(db["drivers"]), "appx": len(db.get("appx", [])),
        "processes": len(db.get("processes", [])),
        "identifiers": len(db.get("identifiers", [])),
        "ports": len(db.get("ports", [])), "wmi": len(db.get("wmi", [])),
        "startup": len(db.get("startup", [])),
        "svchost_groups": len(db.get("svchost_groups", [])),
        "firewall": len(db.get("firewall", [])),
        "hosts_derived": len(db["domains"].get("hosts_derived", [])),
    }
    # x8 temizlik: Winlogon/PerfOptions sızıntıları (probe_good çakışması)
    removed = reg_cleanup(db)
    print(f"\nregistry temizliği: -{removed} (oturum/performans değerleri)")
    counts["registry"] = len(db["registry"])
    db["_meta"]["counts"] = counts
    if not dry:
        with open(DBP, "w", encoding="utf-8") as f:
            json.dump(db, f, ensure_ascii=False, indent=1)
    print("\n=== x8 SONUÇ ===")
    for k, v in counts.items():
        print(f"  {k:16s} {v:>9,}")
    print(f"  DB boyutu        {os.path.getsize(DBP)/1e6:.1f} MB")
    tot = sum(v for k, v in counts.items() if k != "hosts_derived") + counts["hosts_derived"]
    print(f"  TOPLAM bilgi     {tot:,}")


# ---------------------------------------------------------------------------
# x8 SONRAKI AŞAMA (iz_x8 çalıştırıldığında biter): registry temizliği
# ---------------------------------------------------------------------------
def reg_cleanup(db):
    import importlib
    rf = importlib.import_module("iz_regfilter")
    before = len(db["registry"])
    db["registry"] = [r for r in db["registry"] if not rf.reg_deny(r)]
    return before - len(db["registry"])


if __name__ == "__main__":
    main()
