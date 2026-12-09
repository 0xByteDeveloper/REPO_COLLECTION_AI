#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
phase2_extract.py — AŞAMA 2: kaynak kod seviyesinde teknik çıkarım (50 repo hedefi).
GithubEater gh_lib kullanır: token havuzlu, duvar-farkında; dosyalar KOTA-DIŞI
raw CDN kanalından iner. Kesintiye dayanıklı: data/phase2_done.txt (repo repo).
Çıktı: data/phase2_findings.jsonl (repo başına teknik bulguları) + data/phase2_selection.json
Token: scripts/.gh_token (hicbir ciktiya yazilmaz).
"""
import fnmatch
import json
import os
import re
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
GE = os.path.join(HERE, "ai_tools", "GithubEater")
sys.path.insert(0, GE)
from gh_lib import GH  # noqa: E402

DATA = os.path.join(HERE, "data")
FILES_DIR = os.path.join(DATA, "repo_files")
SEL_F = os.path.join(DATA, "phase2_selection.json")
DONE_F = os.path.join(DATA, "phase2_done.txt")
FIND_F = os.path.join(DATA, "phase2_findings.jsonl")
TOKEN = open(os.path.join(HERE, ".gh_token")).read().strip()

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

MAX_FILES = 60          # repo basina dosya tavanı
MAX_FILE_B = 250_000    # tek dosya tavanı
MAX_TOTAL = 2_500_000   # repo basina toplam bayt tavanı

# ---------------------------------------------------------------- havuz indeksi
def pool_index():
    import glob
    idx = {}
    def add(fn, rec):
        if not fn:
            return
        cur = idx.get(fn)
        if cur is None or (rec.get("stars") or 0) > (cur.get("stars") or 0):
            idx[fn] = rec
    for f in glob.glob(os.path.join(DATA, "raw_*.json")):
        try:
            j = json.load(open(f, encoding="utf-8"))
        except Exception:
            continue
        if isinstance(j, dict):
            items = j.get("items", [])
        elif isinstance(j, list):
            items = j
        else:
            items = []
        for it in items:
            if isinstance(it, dict) and it.get("full_name"):
                add(it["full_name"], {
                    "stars": it.get("stargazers_count"),
                    "desc": it.get("description") or "",
                    "lang": it.get("language"),
                    "pushed": it.get("pushed_at"),
                    "url": it.get("html_url") or ("https://github.com/" + it["full_name"]),
                })
    for line in open(os.path.join(DATA, "expand_raw.jsonl"), encoding="utf-8"):
        try:
            j = json.loads(line)
        except Exception:
            continue
        if isinstance(j, dict) and j.get("full_name"):
            add(j["full_name"], {
                "stars": j.get("stars") or j.get("stargazers_count") or 0,
                "desc": j.get("description") or "",
                "lang": j.get("language"),
                "pushed": j.get("pushed_at"),
                "url": j.get("html_url") or ("https://github.com/" + j["full_name"]),
            })
    for line in open(os.path.join(DATA, "codesearch_raw.jsonl"), encoding="utf-8"):
        try:
            j = json.loads(line)
        except Exception:
            continue
        if isinstance(j, dict) and j.get("full_name"):
            add(j["full_name"], {
                "stars": j.get("stars") or 0,
                "desc": j.get("description") or "",
                "lang": j.get("language"),
                "pushed": j.get("pushed_at"),
                "url": j.get("html_url") or ("https://github.com/" + j["full_name"]),
                "code_query": j.get("code_query"),
            })
    return idx

# ---------------------------------------------------------------- seçim
LEGENDS = [
    "ayoubfaouzi/al-khaser", "a0rtega/pafish", "NotRequiem/VMAware",
    "KiExitDispatcher/GoDefender", "IgorKorkin/HypervisorsDetection",
    "hzqst/VmwareHardenedLoader", "hfiref0x/VBoxHardenedLoader",
    "zhaodice/qemu-anti-detection", "ShellCode33/VM-Detection",
    "MojtabaTajik/Sandbox-Detection", "uzokingkong/Anti-VM",
    "arxhr007/Sandbox-Detection-Techniques", "fern89/sandbox-detect",
    "cev-api/vm-detect", "LukeGoule/compact-vm-detector",
    "plisskien/VMProtect-3.x-Emulator-Memory-Dumper",
]

STRONG_KW = [
    "vm detection", "vm detect", "vm-detect", "vmdetect", "anti-vm", "anti vm",
    "anti vm", "antivm", "sandbox detection", "detect sandbox", "anti-sandbox",
    "virtual machine detection", "virtualization detection",
    "hypervisor detection", "anti virtual", "anti analysis", "anti-analysis",
    "anti debug", "anti-debug", "hwid spoofer", "hwid spoof", "anticheat",
    "anti-cheat", "anti cheat", "bypass vm", "vm bypass", "vmware bypass",
    "virtualbox bypass", "eac bypass", "battleye bypass", "hypervisor escape",
    "fingerprint", "anti-detect", "antidetect", "spoof", "hide qemu",
    "hide vmware", "hide kvm", "anti analysis", "detect vmware",
]

def kw_score(rec):
    text = ((rec.get("desc") or "") + " " + rec.get("url", "").lower()).lower()
    s = 0
    for kw in STRONG_KW:
        if kw in text:
            s += 3
    st = rec.get("stars") or 0
    import math
    s += math.log10(max(1, st)) * 0.8
    lang = (rec.get("lang") or "").lower()
    s += {"c": 1.2, "c++": 1.2, "assembly": 1.5, "rust": 1.0, "go": 0.9,
          "python": 0.7, "c#": 0.7}.get(lang, 0.3)
    if rec.get("pushed"):
        if rec["pushed"] > "2025-06":
            s += 1.2
    return s

def select_50(idx):
    sel = [fn for fn in LEGENDS if fn in idx]
    missing = [fn for fn in LEGENDS if fn not in idx]
    remain = [fn for fn in idx if fn not in sel]
    scored = sorted(remain, key=lambda fn: -kw_score(idx[fn]))

    def lang_ok(fn):
        return (idx[fn].get("lang") or "") in ("C", "C++", "Assembly", "Rust", "Go", "Python", "C#")

    big = [fn for fn in scored if (idx[fn].get("stars") or 0) >= 50 and lang_ok(fn)]
    small = [fn for fn in scored if 0 < (idx[fn].get("stars") or 0) < 50 and lang_ok(fn)]
    zero = [fn for fn in scored if not (idx[fn].get("stars") or 0) and lang_ok(fn)]

    need = 50 - len(sel)
    for fn in big[:max(0, need - 22)]:
        sel.append(fn)
    for fn in small[:8]:
        if len(sel) < 50:
            sel.append(fn)
    for fn in zero[:14]:
        if len(sel) < 50:
            sel.append(fn)
    for fn in big:  # yedek doldurma
        if len(sel) >= 50:
            break
        if fn not in sel:
            sel.append(fn)
    sel = sel[:50]
    return sel, missing

# ---------------------------------------------------------------- dosya seçimi
SRCEXT = {".asm", ".s", ".c", ".h", ".cpp", ".cc", ".cxx", ".hpp", ".cs", ".py",
          ".rs", ".go", ".ps1", ".sh", ".java", ".rb", ".php"}
NAMEKEY = ("vm", "anti", "detect", "sandbox", "hyperv", "escape", "harden",
           "spoof", "hwid", "cpuid", "rdtsc", "bios", "firmware", "registry",
           "check", "evasion", "fingerprint", "machine", "main", "tools",
           "util", "hook", "patch", "win", "sys", "driver", "loader",
           "symbol", "table", "pnp", "cleanup", "vmdetect", "vmdis", "idt")

def pick_files(tree):
    """Ağaçtan taramaya değer dosyaları seç (öncelik: README > asm > anahtar isim)."""
    out, prio = [], []
    for t in tree:
        p = t.get("path") or ""
        low = p.lower()
        if any(x in low for x in ("test", "doc/", "example", ".github",
                                  "node_modules", "vendor", "third", "license",
                                  "changelog", "screenshot", "image")):
            continue
        if t.get("size", 0) > MAX_FILE_B:
            continue
        base = low.rsplit("/", 1)[-1]
        ext = os.path.splitext(base)[1]
        score = 99
        if base.startswith("readme"):
            score = 0
        elif ext in (".asm", ".s"):
            score = 1
        elif ext in SRCEXT and any(k in base for k in NAMEKEY):
            score = 2
        elif ext in (".inc", ".def", ".rc") and any(k in base for k in NAMEKEY):
            score = 3
        else:
            continue
        prio.append((score, t.get("size", 0), p))
    prio.sort(key=lambda x: (x[0], x[1]))
    total = 0
    for score, size, p in prio:
        if len(out) >= MAX_FILES or total + size > MAX_TOTAL:
            break
        out.append(p)
        total += size
    return out

# ---------------------------------------------------------------- imza motoru (16 aile)
FAMILIES = [
    ("CPUID vendor imzaları (VMwareVMware/KVMKVMKVM/XenVMM/VBox/Microsoft Hv/prl hyperv)",
     re.compile(r"VMwareVMware|KVMKVMKVM|XenVMMXenVMM|VBoxVBoxVBox|Microsoft Hv|prl hyperv|VrVrVr|TCGTCG|lrpepyh", re.I)),
    ("CPUID hypervisor yaprağı (0x40000000-03)",
     re.compile(r"0x4000000[0-3]|40000000h|40000001h|40000002h|40000003h|CPUID_HYPERV", re.I)),
    ("I/O port kapısı (VMXh / 0x5658 VMware backdoor)",
     re.compile(r"VMXh|0x5658|0x5659|VX86|VY86", re.I)),
    ("RDTSC zamanlama taraması",
     re.compile(r"__rdtsc|\brdtsc\b|ReadTSC", re.I)),
    ("Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR)",
     re.compile(r"__sidt|\bsidt\b|__sgdt|\bsgdt\b|__sldt|\bsldt\b|\bsmsw\b|IDTR|GDTR|LDTR", re.I)),
    ("Kayıt defteri anahtarları (VBoxDrv/vmtoolsd/BIOS)",
     re.compile(r"VBoxDrv|VBoxMouse|VBoxVideo|VBoxGuest|VBoxSF|VBoxUSB|vmtoolsd|vmci|vmmouse|vboxservice|vboxtray|xenservice|qemu-ga|SystemBiosVersion|System\\BIOS|HARDWARE\\DESCRIPTION\\System|prl_tools|prl_cc|vmwareuser", re.I)),
    ("MAC adresi önekleri (sanal kart imzaları)",
     re.compile(r"00:0[Cc]:29|00:50:56|00:05:69|08:00:27|00:15:5[Dd]|00:1[Cc]:42|52:54:00", re.I)),
    ("SMBIOS/DMI/WMI donanım sorguları",
     re.compile(r"GetSystemFirmwareTable|EnumSystemFirmwareTables|FirmwareTable|FIRMWARE_TABLE|Win32_BIOS|Win32_ComputerSystem|Win32_BaseBoard|Win32_DiskDrive|Win32_NetworkAdapter|Win32_Processor|root\\CIMV2|ManagementObjectSearcher|SELECT \* FROM Win32|wmic ", re.I)),
    ("Sanal sürücü/dosya artefaktları",
     re.compile(r"VBoxMouse\.sys|VBoxGuest\.sys|VBoxVideo\.sys|vmtoolsd\.exe|VBoxService\.exe|VBoxTray\.exe|qemu-ga\.exe|xenservice\.exe|prl_tools\.exe|vmwareuser\.exe|vmwaretray\.exe|vmmouse\.dll|vmguest\.dll|vmci\.sys|vboxsf\.sys|vboxvideo\.sys|vboxguest\.dll|drivers\\VBox", re.I)),
    ("Süreç/pencere sayımı",
     re.compile(r"CreateToolhelp32Snapshot|Process32First|Process32Next|FindWindow[AW]?|EnumProcesses|NtQuerySystemInformation|K32EnumProcesses", re.I)),
    ("Sanal disk/BIOS model dizileri",
     re.compile(r"VBOX HARDDISK|QEMU HARDDISK|VMware Virtual|VBOX CD|QEMU DVD|virtio|XENSRC|VBOX__|Motherboard", re.I)),
    ("Zamanlama sezgileri (GetTickCount/QPC/Sleep)",
     re.compile(r"GetTickCount|QueryPerformanceCounter|timeGetTime|Sleep\(", re.I)),
    ("Anti-debug yoldaşları (IsDebuggerPresent/NtQIP)",
     re.compile(r"IsDebuggerPresent|CheckRemoteDebuggerPresent|NtQueryInformationProcess|ProcessDebugPort|NtSetInformationThread|HideFromDebugger|OutputDebugString", re.I)),
    ("VM/korumalı bölge karakter dizileri",
     re.compile(r"vm detection|vm detected|vm_detected|virtual machine detected|anti.?vm|anti.?sandbox|sandbox detection|sandbox detected|vmware detection|hypervisor detection|is_vm|isvm|detect_vm|vm_detect|VMDETECT|inside.?vm|under.?vm", re.I)),
    ("HWID/parmak izi değiştirme (spoof tarafı)",
     re.compile(r"hwid|spoofer|spoof|serial.?number|disk.?serial|volume.?serial|SMBIOS.?serial|machine.?guid|fingerprint", re.I)),
    ("Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall)",
     re.compile(r"vmcall|hypercall|vmport|CPUID.?\(?0x40000000|KbdServiceCtl|hg_service|port.?0x5658", re.I)),
    ("VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen)",
     re.compile(r"vmware|virtualbox|vbox|qemu|\bxen\b|hyper-?v|parallels|bochs|innotek", re.I)),
]

GENERIC = {7, 8, 10, 11, 12, 14, 16}  # bu aileler tek başına genel geçer olabilir: eş-geçiş ister
VM_HINT = re.compile(r"\bvm\b|vmware|virtualbox|vbox|qemu|kvm|hyper|sandbox|hypervisor|virtual|vm_|\bvm\d?\b", re.I)

def scan_text(text, path):
    """Tek dosyayı tara → {family_idx: [kanıt parçaları]}"""
    found = {}
    lines = text.split("\n")
    for i, (name, rx) in enumerate(FAMILIES):
        hits = []
        for ln, line in enumerate(lines):
            m = rx.search(line)
            if m:
                start = max(0, m.start() - 40)
                ev = line[start:m.end() + 40].strip()
                hits.append((ln + 1, ev))
                if len(hits) >= 4:
                    break
        if hits:
            found[i] = hits
    # genel geçer aileler: dosyada VM ipucu YOKSA ve yalnız bu aile vurduysa at
    if len(found) == 1 and next(iter(found)) in GENERIC:
        joined = "\n".join(lines[:400])
        if not VM_HINT.search(joined) and not VM_HINT.search(path):
            return {}
    return found

# ---------------------------------------------------------------- indirme + tarama
def fetch_raw(gh, owner, repo, ref, path):
    st, data = gh.raw(f"{owner}/{repo}/{ref}/{path}", deadline=25.0)
    if st == 200:
        return data
    return None

def process_repo(gh, fn, rec):
    owner, repo = fn.split("/", 1)
    st, info, _ = gh.get(f"/repos/{owner}/{repo}", pool="core")
    if st != 200 or not isinstance(info, dict):
        return {"repo": fn, "error": f"repo bilgisi HTTP {st}"}
    ref = info.get("default_branch") or "master"
    st, tr, _ = gh.get(f"/repos/{owner}/{repo}/git/trees/{ref}?recursive=1", pool="core")
    if st != 200 or not isinstance(tr, dict):
        return {"repo": fn, "error": f"ağaç HTTP {st}"}
    tree = [t for t in tr.get("tree", []) if t.get("type") == "blob"]
    paths = pick_files(tree)
    findings = {}
    n_bytes = 0
    lock = threading.Lock()

    def work(p):
        nonlocal n_bytes
        try:
            data = fetch_raw(gh, owner, repo, ref, p)
        except Exception:
            data = None
        if not data:
            return
        try:
            text = data.decode("utf-8", "replace")
        except Exception:
            return
        with lock:
            n_bytes += len(data)
        res = scan_text(text, p)
        if res:
            with lock:
                for fam, ev in res.items():
                    findings.setdefault(fam, []).extend(
                        {"file": p, "line": ln, "snippet": sn} for ln, sn in ev)

    with ThreadPoolExecutor(max_workers=10) as ex:
        list(ex.map(work, paths))

    out = {
        "repo": fn,
        "stars": rec.get("stars"),
        "lang": rec.get("lang"),
        "pushed": rec.get("pushed"),
        "desc": rec.get("desc"),
        "branch": ref,
        "tree_files": len(tree),
        "files_scanned": len(paths),
        "bytes": n_bytes,
        "techniques": {FAMILIES[k][0]: v[:6] for k, v in findings.items()},
        "n_families": len(findings),
    }
    return out
def main():
    os.makedirs(DATA, exist_ok=True)
    idx = pool_index()
    sel, missing = select_50(idx)
    print(f"Seçim: {len(sel)} repo | zincirde eksik: {missing}", flush=True)
    json.dump({"selected": sel, "missing_legends": missing},
              open(SEL_F, "w", encoding="utf-8"), ensure_ascii=False, indent=1)

    done = set()
    if os.path.exists(DONE_F):
        done = {l.strip() for l in open(DONE_F) if l.strip()}
    gh = GH(token=TOKEN, log=lambda m: print(m, flush=True))

    for fn in sel:
        if fn in done:
            continue
        try:
            res = process_repo(gh, fn, idx.get(fn) or {})
        except Exception as e:
            res = {"repo": fn, "error": str(e)}
        with open(FIND_F, "a", encoding="utf-8") as f:
            f.write(json.dumps(res, ensure_ascii=False) + "\n")
        with open(DONE_F, "a", encoding="utf-8") as f:
            f.write(fn + "\n")
        t = res.get("n_families", 0)
        print(f"[{fn}] {t} teknik ailesi · {res.get('files_scanned', 0)} dosya "
              f"· {res.get('bytes', 0) // 1024} KB", flush=True)
    print("Aşama 2 çıkarımı tamam.", flush=True)

if __name__ == "__main__":
    main()
