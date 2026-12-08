#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
IZLEYICI PIPELINE — 306k repo koleksiyonunu indir+analiz et, IOC çıkar.
Fazlar:
  phase1  yerel: chunk'ları oku, sınıflandır, kategori başına aday listeleri çıkar
  phase2  API  : aday repoların README'lerini çek (core limit, resume'lı)
  phase3  free : hosts-dns repolarından gerçek hosts/domain dosyalarını raw'dan çek
  phase4  IOC  : README + hosts'lerden IOC çıkar (servis/görev/reg/driver/etw/domain)
Kullanım: python3 iz_pipeline.py <faz> [--max N]
"""
import argparse, gzip, json, os, re, sys, time
import urllib.request, urllib.error
from pathlib import Path
from collections import Counter, defaultdict

BASE = Path("/home/z/my-project")
REPOCOLL = BASE / "repo/iso_windows_edit/repo_collection"
OUT = BASE / "data/izleyici"
README_DIR = OUT / "readme"
HOSTS_DIR = OUT / "hosts"
TOKEN = (BASE / ".secrets/github_token").read_text().strip() if (BASE / ".secrets/github_token").exists() else ""
STATE = OUT / "state.json"
IOC_OUT = OUT / "ioc.json"

API = "https://api.github.com"
UA = {"User-Agent": "iwx-izleyici-pipeline/1.0",
      "Authorization": f"Bearer {TOKEN}",
      "Accept": "application/vnd.github+json"}


def api_get(url, accept=None, tries=4):
    hdr = dict(API_HEADERS)
    if accept:
        hdr["Accept"] = accept
    for i in range(tries):
        try:
            req = urllib.request.Request(url, headers=hdr)
            with urllib.request.urlopen(req, timeout=30) as r:
                return r.read(), dict(r.headers)
        except urllib.error.HTTPError as e:
            if e.code in (403, 429):
                time.sleep(20 * (i + 1))
                continue
            if e.code in (404, 451):   # README yok / erişim yasak → atla
                return None, {}
            raise
        except Exception:
            time.sleep(5 * (i + 1))
    return None, {}


API_HEADERS = {"User-Agent": "iwx-izleyici-pipeline/1.0",
               "Authorization": f"Bearer {TOKEN}",
               "Accept": "application/vnd.github+json"}


def load_state(default):
    if STATE.exists():
        try:
            return json.loads(STATE.read_text())
        except Exception:
            pass
    return default


def save_state(st):
    STATE.parent.mkdir(parents=True, exist_ok=True)
    STATE.write_text(json.dumps(st, ensure_ascii=False))


# ---------------- FAZ 1: yerel sınıflandırma ----------------
# aggregate.py ile aynı kural seti (tutarlılık için) + IOC-odaklı ek kurallar
RULES = [
    ("telemetry", ["telemetry", "diagtrack", "ceip", "shutup10", "anti-beacon", "antispy",
                   "spy blocker", "donotspy", "spydish", "windows spying", "telemetri",
                   "spying", "spyware"]),
    ("debloat", ["debloat", "bloatware", "bloat", "tiny11", "tiny10", "ameliorated",
                 "atlasos", "revios", "stripped", "preinstalled", "cortana", "onedrive"]),
    ("privacy", ["privacy", "surveillance", "anti-tracking", "gizlilik", "tracking"]),
    ("hosts-dns", ["hosts file", "hosts list", "hosts block", "blocklist", "pihole",
                   "pi-hole", "adblock", "dns block", "domain block", "host file"]),
    ("firewall", ["firewall", "wfp", "windows filtering", "simplewall", "portmaster"]),
    ("services-svchost", ["svchost", "service control", "windows service", "services manager",
                          "service disable", "services disable"]),
    ("scheduled-tasks", ["task scheduler", "scheduled task", "scheduled-task", "zamanlan"]),
    ("registry-gpo", ["registry", "regedit", "group policy", "gpedit", "policy editor", "gpo "]),
    ("kernel-driver-etw", ["kernel", "driver", "etw", "event tracing", "wdm", "minifilter",
                           "autologger", "xperf", "wpp"]),
    ("update-control", ["windows update", "update blocker", "stopupdate", "waasmedic",
                        "usoclient", "wuaueng", "update orchestrator", "windowsupdate"]),
    ("iso-imaging", ["iso", "install.wim", "install.esd", "wimlib", "dism", "msmg",
                     "nlite", "unattend", "uup", "esd", "winpe", "wim "]),
    ("optimization", ["optimi", "tweak", "speed up", "performance", "fps", "latency",
                      "hizland", "accelerat"]),
    ("network-analysis", ["wireshark", "pcap", "packet", "sniff", "tshark", "traffic",
                          "network monitor", "netsh", "network analysis"]),
    ("nvidia", ["nvidia", "geforce", "cuda", "nvclean"]),
    ("amd-intel", ["amd", "radeon", "intel", "management engine"]),
    ("edge-browser", ["microsoft edge", "msedge", "edge chromium", "edge remove",
                      "edge debloat"]),
    ("vs-vscode", ["visual studio", "vscode", "vs code", "vscodium", "vs extensions"]),
    ("office", ["office", "outlook", "excel", "powerpoint", "microsoft 365", "msword"]),
    ("google", ["google", "chrome", "chromium", "android"]),
    ("apps-telemetry", ["discord", "telegram", "spotify", "firefox", "mozilla", "adobe",
                        "steam", "electron"]),
    ("security-hardening", ["hardening", "harden", "security baseline", "cis-", "stig",
                            "attack surface", "defender", "antivirus", "malware", "asr",
                            "security"]),
    ("admin-tools", ["sysinternals", "autoruns", "procmon", "process explorer", "tcpview",
                     "chocolatey", "scoop", "winget", "package manager"]),
    ("powershell", ["powershell", "psmodule", "ps1"]),
    ("windows-general", ["windows", "win10", "win11", "win32", "winapi", "microsoft",
                         "dotnet", "csharp"]),
]


def classify(rec):
    text = " ".join([rec.get("r", "").lower(), (rec.get("d") or "").lower(),
                     " ".join(t.lower() for t in (rec.get("t") or []))])
    cats = []
    for cat, kws in RULES:
        for kw in kws:
            if kw in text:
                cats.append(cat)
                break
    return cats or ["diger"]


def score(rec, cats):
    """Derin-dalış önceliği: yıldız ağırlıklı + hedef kategori bonusu."""
    s = rec.get("s", 0) or 0
    bonus = 0
    for c in cats:
        if c in ("telemetry", "debloat", "privacy", "hosts-dns", "services-svchost",
                 "scheduled-tasks", "update-control", "nvidia", "vs-vscode", "edge-browser",
                 "kernel-driver-etw", "network-analysis"):
            bonus += 30
        elif c in ("registry-gpo", "firewall", "amd-intel", "apps-telemetry", "google",
                   "office", "security-hardening"):
            bonus += 18
    import math
    return bonus + (math.log2(s + 2) * 6)


def phase1():
    OUT.mkdir(parents=True, exist_ok=True)
    recs, seen = [], set()
    for p in sorted((REPOCOLL / "data").glob("chunk_*.jsonl.gz")):
        n_err = 0
        try:
            fh = gzip.open(p, "rt", encoding="utf-8", errors="replace")
            while True:
                try:
                    line = fh.readline()
                except (EOFError, OSError) as e:
                    # yarım kalmış aktif chunk: kısmi veriyi kullan, gerisini atla
                    print(f"  UYARI: {p.name} yarım dosya ({e}); kısmi okundu")
                    break
                if not line:
                    break
                line = line.strip()
                if not line:
                    continue
                try:
                    rec = json.loads(line)
                except Exception:
                    n_err += 1
                    continue
                key = rec.get("r") or rec.get("id")
                if key in seen:
                    continue
                seen.add(key)
                recs.append(rec)
            fh.close()
        except (EOFError, OSError) as e:
            print(f"  UYARI: {p.name} açılamadı/yarım ({e}); atlandı")
        if n_err:
            print(f"  {p.name}: {n_err} bozuk satır atlandı")
    total = len(recs)
    cat_recs = defaultdict(list)
    for rec in recs:
        cats = classify(rec)
        rec["_cats"] = cats
        for c in cats:
            cat_recs[c].append(rec)
    # adaylar: kategori başına en yüksek skorlı 120
    candidates = {}
    for cat, lst in cat_recs.items():
        lst.sort(key=lambda r: -score(r, r["_cats"]))
        candidates[cat] = [{"r": r["r"], "id": r.get("id"), "s": r.get("s", 0),
                            "d": (r.get("d") or "")[:200], "l": r.get("l")}
                           for r in lst[:120]]
    out = {"total": total, "cats": {c: len(v) for c, v in sorted(cat_recs.items())},
           "generated": time.strftime("%Y-%m-%d %H:%M:%S")}
    (OUT / "phase1.json").write_text(json.dumps(out, ensure_ascii=False, indent=1))
    (OUT / "top_candidates.json").write_text(
        json.dumps(candidates, ensure_ascii=False, indent=1))
    print(f"FAZ1: {total} benzersiz repo, {len(cat_recs)} kategori, "
          f"aday listeleri -> top_candidates.json")
    for c in sorted(cat_recs, key=lambda x: -len(cat_recs[x]))[:12]:
        print(f"  {c:20s} {len(cat_recs[c]):7d}")


# ---------------- FAZ 2: README çekimi (API, resume'lı) ----------------
def phase2(max_fetch=2000):
    README_DIR.mkdir(parents=True, exist_ok=True)
    st = load_state({"phase2_done": []})
    done = set(st.get("phase2_done", []))
    cands = json.loads((OUT / "top_candidates.json").read_text())
    # hedef sırası: en ilgili kategoriler önce
    order = ["telemetry", "debloat", "hosts-dns", "privacy", "services-svchost",
             "scheduled-tasks", "update-control", "registry-gpo", "nvidia", "vs-vscode",
             "edge-browser", "kernel-driver-etw", "network-analysis", "firewall",
             "amd-intel", "apps-telemetry", "google", "office", "security-hardening",
             "admin-tools", "optimization", "powershell", "windows-general", "iso-imaging",
             "diger"]
    queue = []
    seen = set()
    for cat in order:
        for it in cands.get(cat, []):
            key = it["r"]
            if key in seen or key in done or not key:
                continue
            seen.add(key)
            queue.append((cat, key, it.get("id")))
    fetched = 0
    t0 = time.time()
    for cat, full, rid in queue:
        if fetched >= max_fetch:
            break
        dest = README_DIR / f"{cat}__{full.replace('/', '__')}.md"
        if dest.exists():
            done.add(full)
            continue
        body, hdr = api_get(f"{API}/repos/{full}/readme",
                            accept="application/vnd.github.raw+json")
        if body is None:
            continue
        dest.write_bytes(body)
        done.add(full)
        fetched += 1
        if fetched % 50 == 0:
            st["phase2_done"] = sorted(done)
            save_state(st)
            el = time.time() - t0
            print(f"  {fetched} README ({el:.0f}s) — kuyruk kalan: dikkat")
    st["phase2_done"] = sorted(done)
    save_state(st)
    print(f"FAZ2: {fetched} yeni README çekildi; toplam {len(done)} hazır "
          f"({README_DIR})")


# ---------------- FAZ 3: hosts/domain dosyaları (raw, API'siz) ----------------
KNOWN_HOSTS_PATHS = [
    "hosts.txt", "hosts", "data/hosts.txt", "data/hosts", "lists/hosts.txt",
    "hosts_file.txt", "blocklist.txt", "blocklist-hosts.txt", "spy.txt", "extra.txt",
    "update.txt", "data/spy.txt", "data/extra.txt", "data/update.txt",
    "WindowsSpyBlocker/hosts/spy.txt", "WindowsSpyBlocker/hosts/extra.txt",
    "WindowsSpyBlocker/hosts/update.txt", "WindowsSpyBlocker/hosts/spy_v4.txt",
    "easylist.txt", "adguard.txt",
]


def phase3(max_fetch=400):
    HOSTS_DIR.mkdir(parents=True, exist_ok=True)
    st = load_state({"phase3_done": []})
    done = set(st.get("phase3_done", []))
    cands = json.loads((OUT / "top_candidates.json").read_text())
    queue = []
    seen = set()
    for cat in ("hosts-dns", "telemetry", "debloat", "privacy"):
        for it in cands.get(cat, [])[:60]:
            full = it["r"]
            if full in seen or full in done:
                continue
            seen.add(full)
            queue.append((cat, full, it.get("s", 0)))
    fetched = 0
    for cat, full, stars in queue:
        if fetched >= max_fetch:
            break
        got_any = False
        for path in KNOWN_HOSTS_PATHS:
            url = f"https://raw.githubusercontent.com/{full}/master/{path}"
            try:
                req = urllib.request.Request(url, headers={"User-Agent": "iwx-hosts/1.0"})
                with urllib.request.urlopen(req, timeout=20) as r:
                    data = r.read()
            except Exception:
                try:
                    url2 = f"https://raw.githubusercontent.com/{full}/main/{path}"
                    req = urllib.request.Request(url2, headers={"User-Agent": "iwx-hosts/1.0"})
                    with urllib.request.urlopen(req, timeout=20) as r:
                        data = r.read()
                except Exception:
                    continue
            if b"<!DOCTYPE html" in data[:200] or len(data) < 200:
                continue
            name = f"{cat}__{full.replace('/', '__')}__{path.replace('/', '_')}"
            (HOSTS_DIR / name).write_bytes(data)
            got_any = True
        if got_any:
            fetched += 1
            done.add(full)
    st["phase3_done"] = sorted(done)
    save_state(st)
    files = list(HOSTS_DIR.iterdir())
    total_bytes = sum(f.stat().st_size for f in files)
    print(f"FAZ3: {len(done)} repodan hosts/domain dosyası çekildi "
          f"({len(files)} dosya, {total_bytes/1024:.0f} KB)")


# ---------------- FAZ 4: IOC çıkarımı ----------------
RE_SVC = re.compile(r'(?:\bsc\s+(?:config|stop|query|delete|qc|failure)\s+["\']?([A-Za-z0-9_.\-]{3,40})["\']?'
                    r'|\b(?:Stop|Set|Disable|Remove)-Service\s+(?:-Name\s+)?["\']?([A-Za-z0-9_.\-]{3,40})'
                    r'|Disable-ScheduledTask\s+(?:-TaskPath\s+)?["\']?([A-Za-z0-9_.\-]{3,40}))', re.I)
RE_TASK = re.compile(r'(?:schtasks[^\n]*?/TN\s+["\']?([^"\n\s]+\\Microsoft[^"\n\s]+)'
                     r'|Disable-ScheduledTask[^\n]*?-(?:TaskName|Path)\s+["\']?([^"\n]+(?:\\Microsoft|NvTm|GoogleUpdate|EdgeUpdate|OfficeTelemetry)[^"\n]*)["\']?'
                     r'|Unregister-ScheduledTask[^\n]*?-Task(?!Path)Name?\s+["\']?([^"\n]+\\Microsoft[^"\n]*)["\']?)', re.I)
RE_REG = re.compile(r'((?:HKLM|HKCU|HKCC|HKU)(?::|\\)[^\s\'"]{8,120}|'
                    r'HKEY_(?:LOCAL_MACHINE|CURRENT_USER|CLASSES_ROOT|USERS|CONFIG)\\[^\s\'"]{8,120})')
RE_DRIVER = re.compile(r'\b([A-Za-z0-9_\-]{3,40}\.(?:sys|inf))\b', re.I)
RE_DOMAIN = re.compile(r'\b((?:[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\.)+'
                       r'(?:microsoft|msn|windows|azure|msedge|bing|live|office|net|com|org)'
                       r'(?::[0-9]+)?(?:/[^\s"\'<>]*)?)\b', re.I)
SUSPECT_DOMAIN_PAT = re.compile(
    r'(?:settings|data|telemetry|diagnostics|prod|reporting|metrics|stats|'
    r'feedback|ceip|watson|update|delivery|do|spynet|ads|advert|bing|'
    r'msftconnecttest|msftncsi|clients|browser|config|sync|activity|'
    r'smartscreen|defender|wdcp|telem)\b', re.I)
SKIP_DOMAIN_TOKENS = {"github.com", "githubusercontent.com", "example.com", "localhost",
                      "w3.org", "schema.org", "apache.org", "gnu.org", "mozilla.org",
                      "google.com", "googleapis.com", "stackoverflow.com", "npmjs.org",
                      "pypi.org", "microsoft.com", "codeplex.com", "sourceforge.net",
                      "reddit.com", "youtube.com", "twitter.com", "x.com", "gnu.org"}

KNOWN_SVCS = {"DiagTrack", "WerSvc", "BITS", "DoSvc", "dmwappushservice", "SysMain",
              "WSearch", "MapsBroker", "lfsvc", "RetailDemo", "PcaSvc", "RemoteRegistry",
              "WaaSMedicSvc", "UsoSvc", "wuauserv", "TrkWks", "Wecsvc", "SSDPSRV",
              "XblAuthManager", "XblGameSave", "XboxNetApiSvc", "WPCSvc", "PhoneSvc",
              "TapiSrv", "SENS", "Schedule", "Spooler", "Fax", "WdiServiceHost",
              "diagnosticshub.standardcollector.service", "diagsvc",
              "Microsoft Compatibility Appraiser"}
KNOWN_TASK_ROOTS = ["\\Microsoft\\Windows\\Application Experience\\",
                    "\\Microsoft\\Windows\\Autochk\\", "\\Microsoft\\Windows\\Customer Experience Improvement Program\\",
                    "\\Microsoft\\Windows\\DiskDiagnostic\\", "\\Microsoft\\Windows\\Maintenance\\",
                    "\\Microsoft\\Windows\\Power Efficiency Diagnostics\\", "\\Microsoft\\Windows\\Windows Error Reporting\\",
                    "\\Microsoft\\Windows\\WindowsUpdate\\", "\\Microsoft\\Office\\",
                    "\\Microsoft\\VisualStudio\\", "NvTmMon", "NvTmRep", "GoogleTask",
                    "\\Microsoft\\Windows\\Feedback\\", "\\Microsoft\\Windows\\Location\\",
                    "\\Microsoft\\Windows\\Device Information\\", "\\Microsoft\\Windows\\PushToInstall\\",
                    "\\Microsoft\\Windows\\NetTrace\\", "\\Microsoft\\Windows\\Chkdsk\\",
                    "\\Microsoft\\Windows\\Bluetooth\\", "\\Microsoft\\Windows\\SkyDrive\\",
                    "\\Microsoft\\Windows\\FileHistory\\", "\\Microsoft\\Windows\\Wininet\\CacheTask\\"]


def phase4():
    svcs, tasks, regs, drivers, domains = Counter(), Counter(), Counter(), Counter(), Counter()
    reg_examples, task_examples = defaultdict(list), defaultdict(list)
    readme_files = list(README_DIR.glob("*.md")) if README_DIR.exists() else []
    hosts_files = list(HOSTS_DIR.iterdir()) if HOSTS_DIR.exists() else []
    for p in readme_files:
        try:
            txt = p.read_text("utf-8", errors="replace")
        except Exception:
            continue
        for m in RE_SVC.finditer(txt):
            name = next(g for g in m.groups() if g)
            if len(name) >= 3 and not name.lower().startswith(("http", "registry")):
                svcs[name] += 1
        for m in RE_TASK.finditer(txt):
            name = next((g for g in m.groups() if g), "")
            if name:
                tasks[name.strip("'\"")] += 1
                if len(task_examples[name.strip("'\"")]) < 3:
                    task_examples[name.strip("'\"")].append(p.name)
        for m in RE_REG.finditer(txt):
            path = m.group(1).rstrip('\\')
            regs[path] += 1
            if len(reg_examples[path]) < 3:
                reg_examples[path].append(p.name)
        for m in RE_DRIVER.finditer(txt):
            drivers[m.group(1).lower()] += 1
        for m in RE_DOMAIN.finditer(txt):
            d = m.group(1).lower().split("/")[0]
            if d in SKIP_DOMAIN_TOKENS or len(d) < 7:
                continue
            if SUSPECT_DOMAIN_PAT.search(d) or d.endswith((".msn.com", ".msedge.net",
                    ".windows.com", ".microsoft.com", ".live.com", ".net", ".smartscreen")):
                domains[d] += 1
    # hosts dosyalarından domainler (0.0.0.0/127.0.0.1 satırları)
    hosts_domains = Counter()
    for p in hosts_files:
        try:
            txt = p.read_text("utf-8", errors="replace")
        except Exception:
            continue
        for line in txt.splitlines():
            line = line.split("#")[0].strip()
            parts = line.split()
            if len(parts) >= 2 and parts[0] in ("0.0.0.0", "127.0.0.1", "::1"):
                for d in parts[1:]:
                    d = d.lower().strip(".")
                    if d and "." in d and not d.startswith("#") and len(d) < 80:
                        hosts_domains[d] += 1
    # birleştirme: known-listelerle birleş
    svc_out = {k: v for k, v in svcs.most_common(400)
               if v >= 2 or k in KNOWN_SVCS or v >= 1 and k.lower().endswith(("svc", "service"))}
    task_out = {k: v for k, v in tasks.most_common(300) if v >= 2}
    reg_out = {k: v for k, v in regs.most_common(400) if v >= 2}
    drv_out = {k: v for k, v in drivers.most_common(200) if v >= 2}
    dom_out = {k: v for k, v in domains.most_common(500) if v >= 2}
    ioc = {
        "generated": time.strftime("%Y-%m-%d %H:%M:%S"),
        "source": {"readme": len(readme_files), "hosts_files": len(hosts_files),
                   "collection": "306,872 repo (chunk_0000..0003)"},
        "services": dict(svc_out),
        "services_known_extra": sorted(k for k in svcs if k in KNOWN_SVCS),
        "tasks": dict(task_out),
        "registry": dict(reg_out),
        "drivers": dict(drv_out),
        "domains_readme": dict(dom_out),
        "domains_hosts": dict(hosts_domains.most_common(4000)),
        "task_examples": {k: v[:2] for k, v in list(task_examples.items())[:80]},
        "reg_examples": {k: v[:2] for k, v in list(reg_examples.items())[:80]},
    }
    IOC_OUT.write_text(json.dumps(ioc, ensure_ascii=False, indent=1))
    print(f"FAZ4: IOC çıkarıldı -> {IOC_OUT}")
    print(f"  servis aday: {len(svc_out)} | görev: {len(task_out)} | reg: {len(reg_out)}")
    print(f"  driver: {len(drv_out)} | domain(readme): {len(dom_out)} | "
          f"domain(hosts): {len(hosts_domains)}")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("faz", choices=["phase1", "phase2", "phase3", "phase4"])
    ap.add_argument("--max", type=int, default=None)
    a = ap.parse_args()
    if a.faz == "phase1":
        phase1()
    elif a.faz == "phase2":
        phase2(a.max or 2000)
    elif a.faz == "phase3":
        phase3(a.max or 400)
    elif a.faz == "phase4":
        phase4()
