#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
iz_deep.py — FAZ-5 DERİN KOD ANALİZ MOTORU (GOD SSS TIER)
=========================================================
306.872 repoluk koleksiyondan S-tier kuyruk kurar; her repoyu tek tek indirir
(codeload HEAD tarball), HER DOSYAYI HER SATIRI tarar, her tespiti provenance'lı
çıkarır (servis/görev/registry/ETW/sürücü/domain/süreç/appx/yöntem), sonra
konsensüsle izleyiciFinder DB'sine birleştirir.

Kalibrasyon: Windows10Debloater, dansymon, W1X, Aetherinox, ChrisTitusTech
gibi gerçek debloat repolarında doğrulandı (PS dizileri, Set-Registry
yardımcıları, registry'den servis kapatma, pipe-ayraçlı batch tabloları...).

Alt komutlar:
  queue                — chunk'lardan S-tier öncelik kuyruğu kur
  run -n N             — N repo derin tara (resume'lu)
  part [-n 5000]       — N repo tara + agg + merge + embed + make + test
  agg                  — findings -> aggregate.json (konsensüs)
  merge                — aggregate -> izleyici_db.json v2 (derin girişler)
  status               — ilerleme durumu
"""
import argparse, gzip, hashlib, io, json, os, re, sys, tarfile, time, traceback
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor, as_completed
from concurrent.futures.process import BrokenProcessPool
from urllib.request import urlopen, Request
from urllib.error import HTTPError, URLError

BASE = os.path.dirname(os.path.abspath(__file__))
RC_DATA = os.path.join(BASE, "..", "repo", "iso_windows_edit", "repo_collection", "data")
DEEP = os.path.join(BASE, "deep")
FIND_DIR = os.path.join(DEEP, "findings")
ST = os.path.join(DEEP, "state.json")
QUEUE = os.path.join(DEEP, "queue.jsonl")
DONE_TXT = os.path.join(DEEP, "done.txt")   # kalıcı taranmış-repo kaydı (append-only)
AGG = os.path.join(DEEP, "aggregate.json")
IZ = os.path.join(BASE, "..", "repo", "iso_windows_edit", "izleyiciFinder")

os.makedirs(FIND_DIR, exist_ok=True)


# ============================================================================
# KUYRUK — S-tier repo seçimi (konu eşleşmesi + star ağırlığı)
# ============================================================================
KW = [
    ("telemetry", 40), ("telemetri", 40), ("debloat", 40), ("spy", 35),
    ("surveillance", 35), ("tracking", 30), ("phoning home", 35),
    ("privacy", 25), ("blocklist", 25), ("hosts file", 25), ("firewall", 20),
    ("svchost", 25), ("schtasks", 20), ("scheduled task", 20), ("regedit", 15),
    ("registry", 15), ("bloatware", 35), ("windows 10", 15), ("windows 11", 15),
    ("win10", 10), ("win11", 10), ("windows", 10), ("disable", 15),
    ("remove", 10), ("uninstall", 15), ("powershell", 10), ("batch", 8),
    ("copilot", 25), ("onedrive", 15), ("defender", 12), ("windows update", 18),
    ("microsoft", 5), ("adblock", 15), ("dns", 8), ("network monitor", 10),
    ("packet", 8), ("pcap", 10), ("etw", 25), ("wdac", 15), ("gpo", 12),
    ("hardening", 15), ("security baseline", 12), ("anti-spy", 30),
]
LANG_BONUS = {".ps1": 20, ".bat": 15, ".cmd": 15, ".reg": 18, ".psm1": 15}

def build_queue(thr=30):
    seen, rows = set(), []
    for i in range(4):
        p = os.path.join(RC_DATA, f"chunk_{i:04d}.jsonl.gz")
        try:
            f = gzip.open(p, "rt", encoding="utf-8", errors="replace")
        except OSError:
            continue
        with f:
            try:
                for line in f:
                    line = line.strip()
                    if not line:
                        continue
                    try:
                        d = json.loads(line)
                    except Exception:
                        continue
                    fn = d.get("r") or d.get("full_name") or ""
                    if not fn or fn in seen or d.get("a") or d.get("archived"):
                        continue
                    seen.add(fn)
                    stars = d.get("s", 0) or d.get("stargazers_count", 0) or 0
                    desc = (d.get("d") or d.get("description") or "")[:300]
                    topics = " ".join(d.get("t") or [])
                    text = (fn + " " + desc + " " + topics).lower()
                    score = min(stars, 4000) / 20.0
                    for kw, pts in KW:
                        if kw in text:
                            score += pts
                    if score >= thr:
                        rows.append({"repo": fn, "score": round(score, 1), "stars": stars})
            except (EOFError, OSError):
                pass  # kesik chunk — kurtarılan kısmı kullan
        f.close()
    rows.sort(key=lambda r: (-r["score"], -r["stars"]))
    with open(QUEUE, "w", encoding="utf-8") as f:
        for r in rows:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    print(f"kuyruk: {len(rows)} repo (skor ≥{thr}) -> {QUEUE}")
    return rows

# ============================================================================
# DERİN TARAYICI — her dosya, her satır
# ============================================================================
SCAN_EXT = {".ps1", ".psm1", ".psd1", ".bat", ".cmd", ".reg", ".py", ".cpp",
            ".c", ".h", ".hpp", ".cs", ".sh", ".nsi", ".ahk", ".lua", ".rb",
            ".js", ".ts", ".json", ".yml", ".yaml", ".toml", ".inf", ".cfg"}
HOSTS_NAMES = {"hosts", "hosts.txt", "host", "hostlist.txt"}
SKIP_DIRS = {".git", "node_modules", "__pycache__", ".github/workflows/testsuite",
             "test", "tests", "testdata", "examples/media"}
MAX_FILE = 1_500_000        # 1.5 MB / dosya (RAM güvenliği)
MAX_REPO_BYTES = 20_000_000 # 20 MB / repo (RAM güvenliği — işçi başına)
MAX_DEPTH = 6
LINE_CAP = 200_000
MAX_FINDS_REPO = 300_000   # repo başına tespit tavanı (OOM kalkanı: portmaster dersi)
RSS_GUARD_MB = 500        # işçi başına RSS tavanı — aşarsa o repo yarım kalır (rss_guard)

def _self_rss_mb():
    """Bu işlemin RSS'i (MB) — /proc üzerinden, bağımlılık yok."""
    try:
        with open("/proc/self/status", encoding="ascii") as f:
            for line in f:
                if line.startswith("VmRSS:"):
                    return int(line.split()[1]) // 1024
    except OSError:
        pass
    return 0

# ---- güvenlik filtreleri (yanlış pozitif kalibrasyonu) ----
FAKE_DRIVERS = {"pagefile.sys", "hiberfil.sys", "swapfile.sys", "dump_dumpfve.sys",
                "dump_diskdump.sys", "dump_sdump.sys", "dump_dumpstack.sys",
                "dump_storahci.sys", "dump_iaStorAfs.sys", "dump_nvolio.sys"}
SECURITY_SVCS = {  # güvenlik servisleri — kapatma listesine GİRMEZ
    "windefend", "wdnisdrv", "wdnissvc", "msmpsvc", "wdfilter", "wdboot",
    "securityhealthservice", "mpssvc", "bfe", "ksdefender", "sgrmbroker"}
DOC_DOMAINS = {"github.com", "github.io", "githubusercontent.com", "githubassets.com",
               "microsoft.com", "google.com", "apple.com", "mozilla.org", "w3.org",
               "example.com", "schema.org", "openssl.org", "python.org", "gnu.org",
               "apache.org", "sourceforge.net", "stackoverflow.com", "reddit.com",
               "youtube.com", "twitter.com", "x.com", "facebook.com", "wikipedia.org",
               "gravatar.com", "shields.io", "badge.svg", "npmjs.org", "pypi.org",
               "visualstudio.com", "azure.com", "office.com", "live.com", "bing.com",
               "linkedin.com", "medium.com", "wordpress.org", "jquery.com",
               "bootstrapcdn.com", "cloudflare.com", "amazonaws.com", "discord.com",
               "telegram.org", "whatsapp.com", "adobe.com", "oracle.com", "intel.com",
               "amd.com", "nvidia.com", "readthedocs.io", "gitlab.com", "gitter.im"}
TLD_OK = re.compile(r"^[a-z0-9-]+(\.[a-z0-9-]+)*\.[a-z]{2,24}$", re.I)

def valid_name(s, kind):
    """Tespit adı hijyen filtresi."""
    if not s or "$" in s or "%" in s or "{" in s or "}" in s or "<" in s or ">" in s:
        return False
    s = s.strip()
    if not (2 <= len(s) <= 90):
        return False
    if kind == "service":
        # servis: CamelCase/düz kelime, nokta YOK (registry değer adı sızması önlenir),
        # boşluk YOK, en az bir harf, rakamla başlamaz
        if "." in s or " " in s or "\\" in s or "/" in s or "=" in s:
            return False
        if not re.match(r"^[A-Za-z][A-Za-z0-9_-]{1,40}$", s):
            return False
        if s.lower() in SECURITY_SVCS:
            return False
        return True
    if kind == "task":
        if " " in s.strip("\\").strip() and "\\" not in s:
            return False
        return bool(re.match(r"^\\[A-Za-z][^<>:\"|?*]{2,80}$", s)) or \
               bool(re.match(r"^[A-Za-z][^<>:\"|?*]{2,80}$", s))
    if kind == "driver":
        return s.lower() not in FAKE_DRIVERS and re.match(r"^[A-Za-z0-9_.-]{2,48}\.sys$", s, re.I) is not None
    if kind == "domain":
        h = s.lower().strip(".")
        if not TLD_OK.match(h):
            return False
        if h in DOC_DOMAINS or h.split(".", 1)[-1] in DOC_DOMAINS and h.count(".") <= 1:
            return False
        for dd in DOC_DOMAINS:
            if h == dd or h.endswith("." + dd):
                return False
        return True
    if kind == "appx":
        return bool(re.match(r"^[A-Za-z][A-Za-z0-9]*(\.[A-Za-z][A-Za-z0-9]*){1,6}$", s)) and len(s) <= 70
    if kind == "process":
        return bool(re.match(r"^[A-Za-z0-9][A-Za-z0-9 _.()-]{0,60}\.(exe|dll)", s, re.I))
    return True

# ---- registry yol normalizasyonu (önceki oturumda sessiz çökme kaynağı!) ----
HIVES = [("hkey_local_machine", "HKLM"), ("hkey_current_user", "HKCU"),
         ("hkey_classes_root", "HKCR"), ("hkey_users", "HKU"),
         ("hkey_current_config", "HKCC"), ("hklm", "HKLM"), ("hkcu", "HKCU"),
         ("hkcr", "HKCR"), ("hku", "HKU"), ("hkcc", "HKCC")]

def norm_reg_path(s):
    s = s.strip().strip('"').strip("'").rstrip("\\").rstrip(":")
    s = s.replace("/", "\\")
    low = s.lower()
    for h, canon in HIVES:
        if low.startswith(h + ":"):
            s = canon + s[len(h) + 1:]
            low = s.lower()
            break
        if low.startswith(h + "\\"):
            s = canon + s[len(h):]
            low = s.lower()
            break
    # çift bölüleri teke indir — lambda replacement (re.sub escape tuzağı YOK)
    s = re.sub(r"\\+", lambda m: "\\", s)
    return s

def hive_of(path):
    low = path.lower()
    for h, canon in HIVES:
        if low.startswith(canon.lower() + "\\"):
            return canon
    return ""

# ---- regex havuzu ----
R = {
    # servisler
    "sc_cfg":  re.compile(r'\bsc\s+(?:config|stop|delete|failure)\s+"([^"]{2,60})"', re.I),
    "sc_cfg2": re.compile(r"\bsc\s+(?:config|stop|delete)\s+(\S{2,60})", re.I),
    "ps_stop": re.compile(r'(?:Stop|Remove|Suspend|Disable)-Service\s+(?:[^\n-]*?-Name\s+)?["\']?([A-Za-z][\w.-]{1,40})["\']?', re.I),
    "ps_setsvc": re.compile(r'Set-Service\s+(?:[^\n-]*?-Name\s+)?["\']?([A-Za-z][\w.-]{1,40})["\']?', re.I),
    "reg_svc": re.compile(r'(?:HKEY_LOCAL_MACHINE|HKLM)[:\\]?\\SYSTEM\\CurrentControlSet\\Services\\([A-Za-z][\w.-]{1,40})["\\\s].{0,120}?Start', re.I),
    "reg_svc2": re.compile(r'\\Services\\([A-Za-z][\w-]{2,40})["\']?\s*\|', re.I),
    # görevler
    "scht":    re.compile(r'schtasks\s+/[Cc]hange\s+/[Tt][Nn]\s+"([^"]{2,120})"', re.I),
    "scht_del": re.compile(r'schtasks\s+/(?:[Dd]elete|[Ee]nd)\s+/[Tt][Nn]\s+"([^"]{2,120})"', re.I),
    "ps_dst":  re.compile(r'(?:Disable|Unregister)-ScheduledTask\s+(?:[^\n;]*?-Task(?:Name|Path)\s+)?"?(\\[^"\s;]{2,120}|[A-Za-z][^"\s;]{2,80})"?', re.I),
    "task_lit": re.compile(r'["\']?(\\(?:Microsoft|MicrosoftEdge|OneDrive)\\Windows?[^"\';\s]{2,100})["\']?'),
    "scht_create": re.compile(r'schtasks\s+/[Cc]reate', re.I),  # FILTRE: kendi görevi
    # registry
    "reg_add": re.compile(r'reg\s+add\s+"?((?:HKLM|HKCU|HKCR|HKU|HKCC|HKEY_\w+)[\\/][^"\s|]{3,200})"?\s+/v\s+(\w[\w .()-]{0,60})\s+(?:/t\s+(\w+)\s+)?/d\s+(\S{1,60})', re.I),
    "reg_add_v": re.compile(r'reg\s+add\s+"?((?:HKLM|HKCU|HKCR|HKU|HKCC|HKEY_\w+)[\\/][^"\s|]{3,200})"?\s+/v\s+(\w[\w .()-]{0,60})', re.I),
    "ps_regpath": re.compile(r'["\']((?:HKLM|HKCU|HKCR|HKU|HKCC|HKEY_\w+):[\\/][^"\']{3,200})["\']'),
    "ps_newprop": re.compile(r'New-ItemProperty\s+(?:[^;\n]*?-Path\s+)?"?((?:HKLM|HKCU|HKCR|HKU|HKCC|HKEY_\w+):[^"\n;]{3,200})"?\s+(?:[^;\n]*?-Name\s+)"?([\w .()-]{1,60})"?\s+(?:[^;\n]*?-Value\s+)(\S{1,60})', re.I),
    "set_registry": re.compile(r'(?:Set-Registry|Set-RegKey|Set-RegistryValue|Set-ItemPropertyforced?)\s+(?:[^;\n]*?-Path\s+)["\']?((?:HKLM|HKCU|HKCR|HKU|HKCC|HKEY_\w+)[:\\/][^"\n;]{3,200})["\']?\s+(?:[^;\n]*?-Name\s+)"?([\w .()-]{1,60})"?\s+(?:[^;\n]*?-[Vv]alue\s+)(\S{1,60})', re.I),
    "batch_tab": re.compile(r'^\s*reg\s+add\s+([^|&\r\n]{4,200})\|([^|&\r\n]{1,60})\|([^|&\r\n]{1,40})\|([^|&\r\n]{1,60})', re.I | re.M),
    # ETW
    "autologger": re.compile(r'[Aa]utologger[\\/]+([\w][\w -]{1,60})'),
    "logman": re.compile(r'logman\s+(?:stop|delete)\s+"?([\w][\w -]{1,60})"?', re.I),
    # sürücüler
    "driver": re.compile(r'\b([A-Za-z][\w-]{1,40}\.sys)\b', re.I),
    # domain
    "hosts": re.compile(r'^(?:0\.0\.0\.0|127\.0\.0\.1|::1|0)\s+([\w.-]+)\s*$', re.M),
    "fw_addr": re.compile(r'-RemoteAddress\s+(?:\[)?(?:\()?([\w.,/-]{2,300})', re.I),
    # süreç
    "taskkill": re.compile(r'taskkill\s+[^/\n]*/(?:im|IM)\s+([\w.-]+)', re.I),
    "ps_kill": re.compile(r'(?:Stop|Kill)-Process\s+(?:[^\n-]*?-Name\s+)["\']?([\w.-]+\.(?:exe|dll))["\']?', re.I),
    # appx
    "appx_rm": re.compile(r'(?:Remove|Disable)-Appx(?:Provisioned)?Package', re.I),
    "appx_name": re.compile(r'\b((?:Microsoft|Windows|OneNote|LinkedIn|Bing|Skype|Spotify|Disney|Facebook|Instagram|Twitter|TikTok|Netflix|Amazon|Adobe|CyberLink|McAfee|Dolby)\.[A-Za-z][\w]*(?:\.[A-Za-z][\w]*){0,5})\b'),
    # yöntem etiketleri
    "m_wu_kill": re.compile(r'UsoClient|WaaSMedicSvc|wuauserv|UpdateOrchestrator|DoUpdate|sdstub|WuauEng|MusNotification', re.I),
    "m_wu_reg": re.compile(r'(?:reschedul|restore).{0,40}(?:wuauserv|UsoClient|WaaSMedic)|wu_reg_persist|noautoappraiser', re.I),
    "m_copilot": re.compile(r'Copilot|BingChat|WindowsAI|TurnOffWindowsCopilot', re.I),
    "m_onedrive": re.compile(r'OneDrive.{0,60}(?:kill|stop|remove|disable|uninstall)', re.I),
    "m_smartrm": re.compile(r'SmartScreen|smartscreen.{0,40}(?:off|disable)', re.I),
    "m_defender": re.compile(r'Defender.{0,50}(?:off|disable|remove)|DisableAntiSpyware', re.I),
    "m_telemetry": re.compile(r'AllowTelemetry|DiagTrack|dmclient|CEIP|sqmserver|RemoteAssistance', re.I),
    "m_defender_sense": re.compile(r'Sense|Defender.{0,30}Cloud|WDEndpoint', re.I),
}
# PS dizi hasadı — çok satırlı
RE_PS_ARRAY = re.compile(r'@\((\s*"[^"]+"\s*(?:,[^)]{0,2000})?)\)', re.S)
RE_ARRAY_ELEMS = re.compile(r'"([^"]{2,90})"')

def scan_text(text, rel, repo):
    """Tek dosya metni -> tespit listesi (provenance'lı)."""
    out = []
    def add(kind, value, extra=None):
        out.append({"t": kind, "v": value, "f": rel,
                    "e": extra if extra is not None else ""})

    low = text.lower()
    # ---- bağlam bayrakları ----
    has_appx_ctx = bool(R["appx_rm"].search(text))
    has_scht_create = bool(R["scht_create"].search(text))
    lines = text.splitlines()

    # 1) SATIR BAZLI: sc config/stop "X"
    for m in R["sc_cfg"].finditer(text):
        v = m.group(1).strip()
        if valid_name(v, "service"):
            add("service", v, "sc")
    for m in R["sc_cfg2"].finditer(text):
        v = m.group(1).strip().strip('"')
        if v.lower() in ("queryex", "query", "config", "stop", "start", "delete", "qc", "sdset", "failure"):
            continue
        if valid_name(v, "service"):
            add("service", v, "sc")

    # 2) PowerShell servis cmdlet'leri
    for m in R["ps_stop"].finditer(text):
        v = m.group(1)
        if valid_name(v, "service"):
            add("service", v, "ps")
    for m in R["ps_setsvc"].finditer(text):
        v = m.group(1)
        if valid_name(v, "service"):
            add("service", v, "ps-set")

    # 3) registry'den servis kapatma (Services\X ... Start=4)
    for m in R["reg_svc"].finditer(text):
        v = m.group(1)
        if valid_name(v, "service"):
            add("service", v, "reg-svc")

    # 4) görevler — schtasks /Change + /Delete (Create HARİÇ)
    for m in list(R["scht"].finditer(text)) + list(R["scht_del"].finditer(text)):
        v = m.group(1).strip()
        # Create komutunun hedefi mi? (aynı satırda /Create varsa atla)
        seg = text[max(0, m.start() - 60):m.end() + 10]
        if re.search(r'schtasks\s+/[Cc]reate', seg, re.I):
            continue
        if valid_name(v, "task"):
            add("task", v, "schtasks")

    # 5) Disable-ScheduledTask -TaskName
    for m in R["ps_dst"].finditer(text):
        v = m.group(1).strip()
        if valid_name(v, "task"):
            add("task", v, "ps-dst")

    # 6) literal görev yolları — yalnızca disable/delete/change bağlamında
    if re.search(r'(?:[Dd]isable|[Dd]elete|[Uu]nregister|[Ee]nable).{0,120}Task|schtasks|ScheduledTask', text):
        for m in R["task_lit"].finditer(text):
            v = m.group(1).strip()
            if "\\" in v and valid_name(v, "task"):
                # sonda joker/task-adı temizliği
                add("task", v, "literal")

    # 7) registry — reg add (tam: /v /t /d)
    for m in R["reg_add"].finditer(text):
        p = norm_reg_path(m.group(1))
        h = hive_of(p)
        if h:
            add("registry", p + "|" + m.group(2).strip(),
                (m.group(3) or "").lower() + "|" + m.group(4).strip())
    for m in R["reg_add_v"].finditer(text):
        p = norm_reg_path(m.group(1))
        if hive_of(p):
            add("registry", p + "|" + m.group(2).strip(), "")

    # 8) PS provider yolları (HKLM:\SOFTWARE\...)
    for m in R["ps_regpath"].finditer(text):
        p = norm_reg_path(m.group(1))
        if hive_of(p):
            add("registry", p, "path")

    # 9) New-ItemProperty -Path -Name -Value
    for m in R["ps_newprop"].finditer(text):
        p = norm_reg_path(m.group(1))
        if hive_of(p):
            add("registry", p + "|" + m.group(2).strip(), "ps|" + m.group(3).strip())

    # 10) Set-Registry tarzı yardımcılar
    for m in R["set_registry"].finditer(text):
        p = norm_reg_path(m.group(1))
        if hive_of(p):
            add("registry", p + "|" + m.group(2).strip(), "helper|" + m.group(3).strip())

    # 11) pipe-ayraçlı batch tabloları (Aetherinox tarzı)
    for m in R["batch_tab"].finditer(text):
        p = norm_reg_path(m.group(1))
        if hive_of(p):
            add("registry", p + "|" + m.group(2).strip(),
                (m.group(3) or "").lower() + "|" + m.group(4).strip())

    # 12) ETW Autologger
    for m in R["autologger"].finditer(text):
        v = m.group(1).strip()
        if 3 <= len(v) <= 60 and "$" not in v:
            add("etw", v, "autologger")
    for m in R["logman"].finditer(text):
        v = m.group(1).strip()
        if 3 <= len(v) <= 60 and "$" not in v and v.lower() not in ("trace", "counter", "data", "providers"):
            add("etw", v, "logman")

    # 13) sürücüler
    for m in R["driver"].finditer(text):
        v = m.group(1)
        if valid_name(v, "driver") and v.lower() not in FAKE_DRIVERS:
            add("driver", v.lower(), "")

    # 14) hosts domainleri
    for m in R["hosts"].finditer(text):
        v = m.group(1).strip().lower()
        if valid_name(v, "domain"):
            add("domain", v, "hosts")
    # hosts dosyası değilse de 0.0.0.0 satırları zaten yukarıda yakalanır

    # 15) firewall RemoteAddress
    for m in R["fw_addr"].finditer(text):
        for part in re.split(r"[,\s]+", m.group(1)):
            v = part.strip().strip("()[]").lower()
            if v and not v[0].isdigit() and valid_name(v, "domain"):
                add("domain", v, "fw")

    # 16) süreç öldürme (explorer.exe HARİÇ — kabuk restart deseni)
    for m in R["taskkill"].finditer(text):
        v = m.group(1)
        if v.lower() != "explorer.exe" and valid_name(v, "process"):
            add("process", v.lower(), "taskkill")
    for m in R["ps_kill"].finditer(text):
        v = m.group(1)
        if v.lower() != "explorer.exe" and valid_name(v, "process"):
            add("process", v.lower(), "ps")

    # 17) appx paketleri (Remove-AppxPackage bağlamı + genel Microsoft.X desenleri)
    if has_appx_ctx or ".ps1" in rel.lower() or ".psm1" in rel.lower() or ".txt" in rel.lower():
        for m in R["appx_name"].finditer(text):
            v = m.group(1)
            if valid_name(v, "appx"):
                add("appx", v, "appx-cmd")

    # 18) PS dizileri — değişken tipine göre (dansymon/Windows10Debloater kalibrasyonu)
    for m in RE_PS_ARRAY.finditer(text):
        body = m.group(0)
        if len(body) > 20000:
            continue
        elems = RE_ARRAY_ELEMS.findall(body)
        if not (1 <= len(elems) <= 200):
            continue
        # dizi bağlamı: dizi tanımından sonraki 300 karakterdeki cmdlet/ipucu
        ctx = text[m.end():m.end() + 300].lower()
        pre = text[max(0, m.start() - 200):m.start()].lower() + body[:60].lower()
        is_svc = ("stop-service" in ctx or "sc config" in ctx or "set-service" in ctx
                  or "$service" in pre or "servic" in pre)
        is_task = ("schtasks" in ctx or "scheduledtask" in ctx or "disable-sched" in ctx
                   or "$task" in pre or "sched" in pre)
        is_appx = ("appx" in ctx or "appx" in pre or "provisioned" in ctx)
        is_dom = ("hosts" in pre or "0.0.0.0" in body or "127.0.0.1" in body or "remoteaddress" in ctx)
        is_reg = ("new-itemproperty" in ctx or "reg add" in ctx or "set-reg" in ctx or "-path" in ctx)
        for e in elems:
            e = e.strip()
            if "\\" in e and is_task and valid_name(e, "task"):
                add("task", e, "ps-array")
            elif "." in e and e.count(".") >= 2 and is_dom and valid_name(e, "domain"):
                add("domain", e.lower(), "ps-array")
            elif re.match(r"^[A-Za-z]+(\.[A-Za-z]+)+$", e) and is_appx and valid_name(e, "appx"):
                add("appx", e, "ps-array")
            elif is_svc and "." not in e and "\\" not in e and valid_name(e, "service"):
                add("service", e, "ps-array")

    # 19) registry'den görev devre dışı bırakma (TaskCache) — literal görev yolundan
    # (yukarıda task_lit kapsıyor)

    # 20) yöntem etiketleri (repo-düzeyi algoritma imzaları)
    methods = []
    if R["m_wu_kill"].search(text): methods.append("wu_kill")
    if R["m_wu_reg"].search(text): methods.append("wu_reg_persist")
    if R["m_copilot"].search(text) and ("polic" in low or "disable" in low or "off" in low):
        methods.append("copilot_kapat")
    if R["m_onedrive"].search(text): methods.append("onedrive_kapat")
    if R["m_smartrm"].search(text): methods.append("smartscreen_kapat")
    if R["m_defender"].search(text): methods.append("defender_kapat")
    if R["m_telemetry"].search(text): methods.append("telemetry_kapat")
    for mm in methods:
        add("method", mm, rel)
    return out


def fetch_repo_tarball(full_name, timeout=40):
    """Codeload HEAD tarball — PARÇALI okuma: MAX_REPO_BYTES aşınca indirme
    yarıda kesilir (1GB'lik repolar RAM'i yemesin — 2.2GB balonun asıl kaynağı)."""
    url = f"https://codeload.github.com/{full_name}/tar.gz/HEAD"
    req = Request(url, headers={"User-Agent": "izleyiciFinder-deep/2.0"})
    with urlopen(req, timeout=timeout) as r:
        chunks, total = [], 0
        while True:
            b = r.read(1 << 20)          # 1MB parça
            if not b:
                break
            total += len(b)
            if total > MAX_REPO_BYTES:
                return b""                # çok büyük — tamamen indirilmeden vazgeç
            chunks.append(b)
        return b"".join(chunks)


def process_repo(full_name, stars=0):
    """Tek repo: indir -> aç -> her dosyayı her satırı tara -> tespitler."""
    res = {"repo": full_name, "ok": False, "files": 0, "lines": 0,
           "finds": [], "err": ""}
    seen_kv = set()
    scanned_files = 0
    try:
        raw = fetch_repo_tarball(full_name)
        if not raw or len(raw) > MAX_REPO_BYTES:
            res["err"] = "empty_or_too_big"
            return res
        with tarfile.open(fileobj=io.BytesIO(raw), mode="r:gz") as tf:
            total = 0
            for m in tf.getmembers():
                if not m.isfile() or m.size > MAX_FILE:
                    continue
                name = m.name
                # path traversal + derinlik koruması
                parts = name.split("/")
                if any(p.startswith("..") for p in parts) or len(parts) > MAX_DEPTH + 1:
                    continue
                rel = "/".join(parts[1:]) if len(parts) > 1 else name
                if not rel:
                    continue
                rl = rel.lower()
                if any(rl.startswith(d + "/") or ("/" + d + "/") in ("/" + rl) for d in SKIP_DIRS):
                    continue
                base = rl.rsplit("/", 1)[-1]
                ext = "." + base.rsplit(".", 1)[-1] if "." in base else ""
                is_hosts = base in HOSTS_NAMES or "hosts" in base[:12]
                if not (ext in SCAN_EXT or is_hosts):
                    continue
                total += m.size
                if total > MAX_REPO_BYTES:
                    break
                try:
                    data = tf.extractfile(m).read()
                    text = data.decode("utf-8", errors="replace")
                except Exception:
                    continue
                if len(text) > MAX_FILE * 2:
                    continue
                # NUL/binary koruması
                if text.count("\x00") > 4:
                    continue
                res["files"] += 1
                res["lines"] += text.count("\n") + 1
                # RAM kalkanı: repo içinde (tip,değer) TEKILLEŞTİR — aynı değer binlerce
                # dosyada tekrarlanıyorsa (portmaster dil JSON'ları, blocklist'ler)
                # listede bir kez tutulur; konsensüs zaten repo-bazlı sayar.
                file_finds = scan_text(text, rel, full_name)
                for fnd in file_finds:
                    k = (fnd["t"], fnd["v"])
                    if k in seen_kv:
                        continue
                    seen_kv.add(k)
                    res["finds"].append(fnd)
                # OOM kalkanı 2: tavana takılınca kalan dosyaları atla (kısmi — ok kalır)
                if len(res["finds"]) >= MAX_FINDS_REPO:
                    res["err"] = "finds_cap"
                    break
                # OOM kalkanı 3: işçi RSS tavanı — 2.2GB balonlaşma kaynağını yakalar;
                # aşan repo 'rss_guard' ile yarıda kalır (taranan kısım geçerli sayılır)
                if (scanned_files % 8) == 0:
                    rss = _self_rss_mb()
                    if rss > RSS_GUARD_MB:
                        res["err"] = f"rss_guard:{rss}mb@{res['files']}dosya"
                        break
                scanned_files += 1
        res["ok"] = True
    except HTTPError as e:
        res["err"] = f"http_{e.code}"
    except (URLError, OSError, tarfile.TarError, MemoryError, RecursionError) as e:
        res["err"] = type(e).__name__[:30]
    except Exception:
        res["err"] = "unknown:" + traceback.format_exc(limit=1).splitlines()[-1][:60]
    return res


# ============================================================================
# RUN — süreç havuzu ile derin tarama (resume'lu)
# ============================================================================
def load_state():
    if os.path.exists(ST):
        with open(ST, encoding="utf-8") as f:
            return json.load(f)
    return {"qpos": 0, "done": 0, "failed": 0, "finds": 0, "lines": 0,
            "repos_done": [], "last_f": 0}

def save_state(s):
    # repos_done listesi büyürse budar (sadece sayı tut, küme aggregate'te)
    if len(s.get("repos_done", [])) > 60000:
        s["repos_done"] = []
    with open(ST, "w", encoding="utf-8") as f:
        json.dump(s, f, ensure_ascii=False)

def load_queue():
    if not os.path.exists(QUEUE):
        build_queue()
    rows = []
    with open(QUEUE, encoding="utf-8") as f:
        for line in f:
            if line.strip():
                rows.append(json.loads(line))
    return rows

def load_done_set():
    """Taranmış repo kümesi — state silinse/budansa bile kalıcı (done.txt)."""
    names = set()
    if os.path.exists(DONE_TXT):
        with open(DONE_TXT, encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if line:
                    names.add(line)
    st = load_state() if os.path.exists(ST) else {}
    names |= set(st.get("repos_done", []))
    names |= set(st.get("repos_failed", []))
    return names

def run(n_repos, workers=8):
    q = load_queue()
    st = load_state()
    done_idx = set(st.get("done_idx", []))   # tamamlanan kuyruk indeksleri (resume güvenliği)
    done_set = load_done_set()
    # kuyruktan işlenecekler — (indeks, repo) çiftleriyle; qpos ASLA önceden atlamaz!
    todo = []
    qi = st["qpos"]
    while len(todo) < n_repos and qi < len(q):
        r = q[qi]
        if qi in done_idx or r["repo"] in done_set:
            qi += 1
            continue
        todo.append((qi, r))
        qi += 1
    if not todo:
        print(f"kuyruk {len(q)} | qpos {st['qpos']} | KALAN YOK — tarama tamam")
        return
    print(f"kuyruk {len(q)} | qpos {st['qpos']} | bu tur: {len(todo)} repo | workers {workers}", flush=True)
    t0 = time.time()
    fcount = st["last_f"]
    buf, names_buf = [], []
    completed = 0

    def advance_qpos():
        """Ardışık tamamlanan öneke göre qpos'u güvenle ilerlet."""
        p = st["qpos"]
        while p in done_idx:
            p += 1
        st["qpos"] = p

    def flush_and_save():
        """Buf'u findings'e + isimleri done.txt'e yaz, durumu kaydet."""
        nonlocal fcount, buf, names_buf
        if buf:
            fcount += 1
            with open(os.path.join(FIND_DIR, f"f_{fcount:04d}.jsonl"), "a", encoding="utf-8") as f:
                f.write("\n".join(buf) + "\n")
            buf, st["last_f"] = [], fcount
        if names_buf:
            with open(DONE_TXT, "a", encoding="utf-8") as f:
                f.write("\n".join(names_buf) + "\n")
            names_buf = []
        advance_qpos()
        st["done_idx"] = sorted(done_idx)[-8000:]
        save_state(st)

    try:
        with ProcessPoolExecutor(max_workers=workers) as ex:
            futs = {}
            for idx, r in todo:
                futs[ex.submit(process_repo, r["repo"], r.get("stars", 0))] = idx
            for fut in as_completed(futs):
                idx = futs[fut]
                r = fut.result()
                completed += 1
                done_idx.add(idx)
                if r["ok"]:
                    st["done"] += 1
                    st["repos_done"].append(r["repo"])
                    st["lines"] += r["lines"]
                    st["finds"] += len(r["finds"])
                    names_buf.append(r["repo"])
                    if r["finds"]:
                        buf.append(json.dumps({"repo": r["repo"], "files": r["files"],
                                               "lines": r["lines"], "f": r["finds"]},
                                              ensure_ascii=False))
                    # ağır repo günlüğü — OOM avcısı: hangi repo ne kadar üretti?
                    if len(r["finds"]) > 30000 or r.get("err"):
                        print(f"    [ağır] {r['repo']}: {len(r['finds'])} bulgu"
                              + (f" err={r['err']}" if r.get("err") else ""), flush=True)
                else:
                    st["failed"] += 1
                    st.setdefault("repos_failed", []).append(r["repo"])
                    names_buf.append(r["repo"])
                    print(f"    [hata] {r['repo']}: {r.get('err','?')}", flush=True)
                # flush her 100 repo (büyük blocklist repo'larında RAM spike'ı düşürür)
                if len(buf) >= 100:
                    flush_and_save()
                if completed % 250 == 0:
                    el = time.time() - t0
                    advance_qpos()
                    print(f"  {completed}/{len(todo)} · {completed/el:.1f} repo/s · finds {st['finds']}", flush=True)
    except BrokenProcessPool:
        # 10 saatlik maraton dayanıklılığı: kopan işçiler asla durumu kaybetmez
        print(f"UYARI: havuz koptu (OOM/sinyal) — {completed}/{len(todo)} tamam, durum kaydedildi", flush=True)
        flush_and_save()
        return
    flush_and_save()
    el = time.time() - t0
    print(f"BİTTİ: {completed} repo · {completed/max(el,1):.1f} repo/s · toplam finds {st['finds']} · toplam satır {st['lines']}", flush=True)

# ============================================================================
# AGG — konsensüs agregasyonu (repo bazlı kümeleme = idempotent)
# ============================================================================
# KANITLANMIŞ blocklist kaynakları — tekli doğrulama yeterli (GOD SSS TIER: içerik direkt alınır)
TRUSTED_BLOCKLISTS = {
    "stevenblack/hosts", "crazy-max/windowsspyblocker", "hagezi-dns/blocklist",
    "badmojr/1hosts", "perflyst/dns", "dnsforfamily/dns-blocklists",
    "lightswitch05/hosts", "jpillora/blocklist", "mhw-dns/mhwdns-things",
    "smed79/blacklist", "firebog/net", "dibdot/DoH-Server-blocklist",
    "d3ward/toolz", "elliotwutingfeng/in-orez-tracker-blocklist",
    "nextdns/native-tracking-domains", "AdroitAdorKhan/antipopads",
    "anudeepND/blacklist", "notracking/hosts-blocklists", "oisd/large",
}

def agg():
    files = sorted(f for f in os.listdir(FIND_DIR) if f.endswith(".jsonl"))
    # tip -> değer -> set(repos) + toplam vuruş (İÇ İÇE defaultdict!)
    data = defaultdict(lambda: defaultdict(lambda: {"repos": set(), "hits": 0, "extra": Counter(), "trusted": 0}))
    nrepo = 0
    for fn in files:
        with open(os.path.join(FIND_DIR, fn), encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                try:
                    d = json.loads(line)
                except Exception:
                    continue
                nrepo += 1
                repo = d["repo"]
                trusted_src = repo.lower() in TRUSTED_BLOCKLISTS
                seen_vals = defaultdict(set)  # tip başına bu repoda eklenenler
                for fnd in d.get("f", []):
                    t, v = fnd["t"], fnd["v"]
                    if v in seen_vals[t]:
                        continue
                    seen_vals[t].add(v)
                    data[t][v]["repos"].add(repo)
                    data[t][v]["hits"] += 1
                    if trusted_src:
                        data[t][v]["trusted"] += 1
                    if fnd.get("e"):
                        data[t][v]["extra"][str(fnd["e"])[:40]] += 1
    out = {}
    for t, vals in data.items():
        out[t] = {}
        for v, info in vals.items():
            out[t][v] = {"n": len(info["repos"]), "hits": info["hits"],
                         "trusted": info["trusted"],
                         "top": info["extra"].most_common(3)}
    with open(AGG, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False)
    print(f"agg: {nrepo} repo kaydı -> {AGG}")
    for t in sorted(out, key=lambda k: -len(out[k])):
        print(f"  {t}: {len(out[t])} benzersiz değer")
    return out

# ============================================================================
# MERGE — konsensüs -> izleyiciFinder DB (v2.0.0 derin girişler)
# ============================================================================
# mevcut DB'de bilinen (el yapımı v1) değerler — otomatik korunan
FAMILY_GUESS = [
    (re.compile(r"telemetr|diagtrack|ceip|dmclient|sqm|universal telemetry", re.I), "telemetri"),
    (re.compile(r"copilot|bing|cortana|windowsai", re.I), "copilot"),
    (re.compile(r"onedrive", re.I), "onedrive"),
    (re.compile(r"update|uso|waas|wuauserv|musnotification", re.I), "wu"),
    (re.compile(r"delivery.?optimi|do_svc|dosvc", re.I), "wu"),
    (re.compile(r"contentdelivery|cbm|cloudcontent|suggested|ads|promoted", re.I), "cbm"),
    (re.compile(r"error.?report|wer|watson|oca\.|crash", re.I), "telemetri"),
    (re.compile(r"nvidia|amd|radeon|geforce|intel", re.I), "ucuncuparti"),
    (re.compile(r"edge|chrome|firefox|browser|google|vsceip|visualstudio|office|aria", re.I), "ucuncuparti"),
    (re.compile(r"defender|security.?health|signature|mpengine", re.I), "guvenlik"),
    (re.compile(r"wifinetworkmanager|wlan|hotspot|connecteddevices|sync|feedback|experience", re.I), "telemetri"),
]
def guess_family(text):
    for pat, fam in FAMILY_GUESS:
        if pat.search(text):
            return fam
    return "topluluk"

MERGE_MIN = {"service": 2, "task": 2, "registry": 2, "etw": 2, "driver": 2,
             "domain": 2, "appx": 2, "process": 2, "method": 1}
KEEP_TOP = {"service": 1500, "task": 1500, "registry": 2500, "etw": 200,
            "driver": 250, "domain": 3000, "appx": 900, "process": 120, "method": 40}

def merge(min_n=None, dry=False):
    if not os.path.exists(AGG):
        agg()
    with open(AGG, encoding="utf-8") as f:
        ag = json.load(f)
    dbp = os.path.join(IZ, "data", "izleyici_db.json")
    with open(dbp, encoding="utf-8") as f:
        db = json.load(f)

    known_svc = {s["name"].lower() for s in db["services"]}
    known_task = {t["path"].lower() for t in db["tasks"]}
    known_reg = {(r["hive"] + "\\" + r["path"] + "|" + r["value"]).lower() for r in db["registry"]}
    known_etw = {e["name"].lower() for e in db["etw_autologgers"]}
    known_drv = {d["name"].lower() for d in db["drivers"]}
    known_appx = set()
    if "appx" in db and isinstance(db["appx"], list):
        known_appx = {a["name"].lower() if isinstance(a, dict) else str(a).lower() for a in db["appx"]}

    stats = defaultdict(int)

    def items_sorted(t):
        d = ag.get(t, {})
        return sorted(d.items(), key=lambda kv: (-kv[1]["n"], -kv[1]["hits"]))

    # --- SERVİSLER ---
    for v, info in items_sorted("service"):
        if len(db["services"]) >= 41 + KEEP_TOP["service"]:
            break
        if v.lower() in known_svc:
            continue
        n = max(2, MERGE_MIN["service"] if min_n is None else min_n)
        if info["n"] < n:
            continue
        fam = guess_family(v)
        src = " + ".join(k for k, _ in (info.get("top") or [])[:2])[:40]
        db["services"].append({
            "name": v, "display": f"[derin] {v} — topluluk tespiti ({info['n']} repo)",
            "family": fam, "risk": f"306k-repo derin analiz: {info['n']} bağımsız projede kapatılıyor ({src})",
            "deep": True, "repos": info["n"]})
        known_svc.add(v.lower())
        stats["svc+"] += 1

    # --- GÖREVLER --- (klasör yolları \* jokerine; schtasks /TN = gerçek ad, birebir)
    for v, info in items_sorted("task"):
        if len(db["tasks"]) >= 40 + KEEP_TOP["task"]:
            break
        p = v.strip().rstrip("\\")
        if not p or p.lower() in known_task:
            continue
        n = max(2, MERGE_MIN["task"] if min_n is None else min_n)
        if info["n"] < n:
            continue
        # kaynak ayrımı: schtasks /TN ile yakalanan = gerçek görev adı (birebir);
        # literal/ps-dst/ps-array yakalamaları ağırlıklı klasördür -> tüm alt görevler
        extras = dict((k, c) for k, c in (info.get("top") or []))
        entry = p if "schtasks" in extras else p + "\\*"
        if entry.lower() in known_task:
            continue
        fam = guess_family(p)
        db["tasks"].append({
            "path": entry, "family": fam,
            "risk": f"derin analiz: {info['n']} repo bu görev(ler)i kapatıyor",
            "deep": True, "repos": info["n"]})
        known_task.add(entry.lower())
        stats["task+"] += 1

    # --- REGISTRY --- (değer adı + iyi-değer + tip; hive öneki yoldan temizlenir)
    reg_seen = known_reg
    for v, info in items_sorted("registry"):
        if len(db["registry"]) >= 71 + KEEP_TOP["registry"]:
            break
        # v = "HKLM\...\|ValueName" (pattern 7/9/10/11) — salt yol (pattern 8) ATLANIR:
        # değer adı olmayan anahtar DB'ye girmez (kapama eylemi tanımsız olur)
        if "|" not in v:
            continue
        path, val = v.rsplit("|", 1)
        val = val.strip()
        if not val or len(val) > 60 or val.lower() == "(default)":
            continue
        # değişken/şablon sızıntısı ($Name, $($svc.Name), %WinDir% ...)
        if re.search(r"[$%{}<>]", path + "|" + val):
            continue
        hive = hive_of(path)
        if not hive:
            continue
        # HKLM\HKLM\... düzeltmesi: hive önekini yoldan kopar (kısa + UZUN form)
        path = re.sub(r"^(?:HKLM|HKCU|HKCR|HKU|HKCC|"
                      r"HKEY_LOCAL_MACHINE|HKEY_CURRENT_USER|HKEY_CLASSES_ROOT|"
                      r"HKEY_USERS|HKEY_CURRENT_CONFIG)\\", "", path, flags=re.I).rstrip("\\")
        if not path or len(path) > 200:
            continue
        # Services\X doğrudan anahtar = servis kapatma işlemi (reg değil; servis tespiti zaten var)
        if re.match(r"(?i)^SYSTEM\\CurrentControlSet\\Services\\[^\\]+$", path):
            continue
        key = (hive + "\\" + path + "|" + val).lower()
        if key in reg_seen:
            continue
        n = max(2, MERGE_MIN["registry"] if min_n is None else min_n)
        if info["n"] < n:
            continue
        # iyi-değer + tip: en yaygın ekstradan ("dword|0", "helper|1", "reg_sz|...")
        top_extra = (info.get("top") or [("", 0)])[0][0] or ""
        m2 = re.match(r"^(?:(dword|reg_dword|reg_sz|reg_expand_sz|sz|ps|helper)\|)?(.*)$",
                      top_extra, re.I)
        tok = (m2.group(1) or "").lower()
        dat = (m2.group(2) or "").strip().strip('"')
        if tok in ("reg_sz", "reg_expand_sz", "sz"):
            rtype, goodv = "sz", dat[:60]
        else:
            rtype = "dword"
            goodv = dat if dat.isdigit() else ""
        if rtype == "dword" and goodv == "":
            goodv = "0"   # debloat anahtarlarında iyi değer %99 '0' (kapalı)
        # güvenlik anahtarlarında iyi değer 1'dir (0 yanlış yön = zayıflatma)
        GOOD_OVERRIDE = {"vulnerabledriverblocklistenabled": "1",
                         "rpcauthnlevelprivacyenabled": "1",
                         "enablelua": "1", "noautoupdate": "1",
                         "enablesmartscreen": "1", "disablebadwin10search": "0"}
        if val.lower().replace(" ", "") in GOOD_OVERRIDE:
            goodv = GOOD_OVERRIDE[val.lower().replace(" ", "")]
        fam = guess_family(path + " " + val)
        db["registry"].append({
            "hive": hive, "path": path, "value": val,
            "type": rtype, "good": goodv, "family": fam,
            "risk": f"derin analiz: {info['n']} repo bu anahtarı düzenliyor",
            "deep": True, "repos": info["n"]})
        reg_seen.add(key)
        stats["reg+"] += 1

    # --- ETW ---
    for v, info in items_sorted("etw"):
        if len(db["etw_autologgers"]) >= 7 + KEEP_TOP["etw"]:
            break
        if v.lower() in known_etw:
            continue
        if info["n"] < max(2, MERGE_MIN["etw"] if min_n is None else min_n):
            continue
        db["etw_autologgers"].append({
            "name": v, "risk": f"derin analiz: {info['n']} repo oturumu kapatıyor",
            "deep": True, "repos": info["n"]})
        known_etw.add(v.lower())
        stats["etw+"] += 1

    # --- SÜRÜCÜLER ---
    for v, info in items_sorted("driver"):
        if len(db["drivers"]) >= 5 + KEEP_TOP["driver"]:
            break
        if v.lower() in known_drv:
            continue
        if info["n"] < max(2, MERGE_MIN["driver"] if min_n is None else min_n):
            continue
        db["drivers"].append({
            "name": v, "family": guess_family(v),
            "risk": f"derin analiz: {info['n']} repo bu sürücüyü ele alıyor",
            "deep": True, "repos": info["n"]})
        known_drv.add(v.lower())
        stats["drv+"] += 1

    # --- DOMAINLER --- hosts_derived kategorisine
    hd = db["domains"].setdefault("hosts_derived", [])
    hd_set = {d.lower() for d in hd}
    added_d = 0
    for v, info in items_sorted("domain"):
        if len(hd) >= 12000:
            break
        if v in hd_set:
            continue
        # mevcut kategorilerde var mı? (dup kontrolü)
        dup = False
        for cat, lst in db["domains"].items():
            if cat == "hosts_derived" or not isinstance(lst, list):
                continue
            if v in [str(x).lower() for x in lst]:
                dup = True
                break
        if dup:
            continue
        # konsensüs: 2 bağımsız repo VEYA güvenilir blocklist kaynağı
        if info["n"] < 2 and info.get("trusted", 0) < 1:
            continue
        if min_n is not None and info["n"] < min_n and info.get("trusted", 0) < 1:
            continue
        hd.append(v)
        hd_set.add(v)
        added_d += 1
        if added_d >= KEEP_TOP["domain"]:
            break
    stats["dom+"] = added_d

    # --- APPX --- (yeni liste alanı)
    appx_list = db.setdefault("appx", [])
    ax_set = {a["name"].lower() for a in appx_list if isinstance(a, dict)} | known_appx
    for v, info in items_sorted("appx"):
        if len(appx_list) >= KEEP_TOP["appx"]:
            break
        if v.lower() in ax_set:
            continue
        if info["n"] < max(2, MERGE_MIN["appx"] if min_n is None else min_n):
            continue
        appx_list.append({"name": v, "risk": f"derin analiz: {info['n']} repo kaldırıyor",
                          "deep": True, "repos": info["n"]})
        ax_set.add(v.lower())
        stats["appx+"] += 1

    # --- SÜREÇLER ---
    proc_list = db.setdefault("processes", [])
    pr_set = {p["name"].lower() for p in proc_list}
    for v, info in items_sorted("process"):
        if len(proc_list) >= KEEP_TOP["process"]:
            break
        if v.lower() in pr_set:
            continue
        if info["n"] < max(2, MERGE_MIN["process"] if min_n is None else min_n):
            continue
        proc_list.append({"name": v, "risk": f"derin analiz: {info['n']} repo öldürüyor",
                          "deep": True, "repos": info["n"]})
        pr_set.add(v.lower())
        stats["proc+"] += 1

    # --- YÖNTEMLER --- (bilgi amaçlı meta)
    m_list = db.setdefault("_deep_methods", [])
    m_set = {m["name"] for m in m_list}
    for v, info in items_sorted("method"):
        if v in m_set:
            continue
        m_list.append({"name": v, "repos": info["n"], "hits": info["hits"]})
        m_set.add(v)
        stats["m+"] += 1

    # _meta güncelle
    db["_meta"]["version"] = "2.0.0"
    db["_meta"]["deep_analysis"] = {
        "repos_scanned": load_state().get("done", 0),
        "lines_scanned": load_state().get("lines", 0),
        "findings": load_state().get("finds", 0),
    }
    if not dry:
        with open(dbp, "w", encoding="utf-8") as f:
            json.dump(db, f, ensure_ascii=False, indent=1)
    print("MERGE:", dict(stats))
    print(f"  services={len(db['services'])} tasks={len(db['tasks'])} registry={len(db['registry'])} "
          f"etw={len(db['etw_autologgers'])} drivers={len(db['drivers'])} "
          f"domains={sum(len(v) for v in db['domains'].values() if isinstance(v,list))} "
          f"appx={len(db.get('appx',[]))} processes={len(db.get('processes',[]))}")
    return stats

# ============================================================================
# PART — 5000 repo + tam zincir (kullanıcının part protokolü)
# ============================================================================
def part(n=5000, workers=8, skip_build=False):
    print(f"=== PART BAŞLIYOR: {n} repo ===", flush=True)
    run(n, workers=workers)
    print("=== agg ===", flush=True)
    agg()
    print("=== merge ===", flush=True)
    merge()
    if not skip_build:
        print("=== embed + derle + test ===", flush=True)
        os.system(f"cd '{IZ}' && python3 tools/embed_db.py && make -j2 2>&1 | tail -2 && ./izleyici bul --demo 2>/dev/null | grep -E 'kan emici|skor|SKOR' | tail -4")
    print("=== PART BİTTİ ===", flush=True)

def status():
    st = load_state()
    q = load_queue() if os.path.exists(QUEUE) else []
    print(f"kuyruk: {len(q)} | qpos: {st['qpos']} | tamam: {st['done']} | "
          f"hata: {st['failed']} | satır: {st['lines']:,} | finds: {st['finds']:,}")
    if os.path.exists(AGG):
        with open(AGG, encoding="utf-8") as f:
            ag = json.load(f)
        for t in sorted(ag, key=lambda k: -len(ag[k]))[:10]:
            top = sorted(ag[t].items(), key=lambda kv: -kv[1]["n"])[:5]
            print(f"  {t} ({len(ag[t])}): " + " · ".join(f"{v}({i['n']})" for v, i in top))

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["queue", "run", "part", "agg", "merge", "status"])
    ap.add_argument("-n", type=int, default=5000)
    ap.add_argument("-w", "--workers", type=int, default=8)
    ap.add_argument("--min", type=int, default=None)
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--thr", type=int, default=30, help="kuyruk skor eşiği (30=S-tier, 10=tier-2)")
    a = ap.parse_args()
    if a.cmd == "queue":
        build_queue(a.thr)
    elif a.cmd == "run":
        run(a.n, a.workers)
    elif a.cmd == "part":
        part(a.n, a.workers)
    elif a.cmd == "agg":
        agg()
    elif a.cmd == "merge":
        merge(a.min, a.dry)
    else:
        status()
