#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gh_search2.py — Vn+Vn+1 DERİN KAZI FAZI.
Yeni sorgu dalgaları + kod araması (CPUID imza dizileri) + awesome-list tirmanması.
Çıktılar: scripts/data/raw_<phase>.json (build_md2.py birleştirir)
Kullanım: python3 gh_search2.py wave1|wave2|code|awesome|all
Not: token scripts/.gh_token dosyasından okunur, çıktılara asla yazılmaz.
"""
import base64
import glob
import json
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gh_search import search, slim

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
TOKEN_PATH = os.path.join(HERE, ".gh_token")
BASE = "https://api.github.com"

with open(TOKEN_PATH, "r", encoding="utf-8") as f:
    TOKEN = f.read().strip()

_STATE = {"use_token": bool(TOKEN)}


def api_core(path):
    """Core API (repos, readme) — saatlik 5000 limiti, 0.75s aralık."""
    url = BASE + path
    for attempt in range(3):
        headers = {"Accept": "application/vnd.github+json",
                   "User-Agent": "repo-collection-research/1.0"}
        if _STATE["use_token"]:
            headers["Authorization"] = "Bearer " + TOKEN
        try:
            req = urllib.request.Request(url, headers=headers)
            with urllib.request.urlopen(req, timeout=30) as r:
                time.sleep(0.75)
                return json.loads(r.read().decode("utf-8"))
        except urllib.error.HTTPError as e:
            if e.code == 401 and _STATE["use_token"]:
                _STATE["use_token"] = False
                continue
            if e.code in (403, 429):
                print(f"    core HTTP {e.code} -> 65s bekle", flush=True)
                time.sleep(65)
                continue
            return None
        except Exception as e:
            print(f"    core hata: {e} -> 5s", flush=True)
            time.sleep(5)
    return None


def api_search_code(q):
    """Kod araması — tek deneme, hızlı başarısızlık (scope 403 ise turkup atla)."""
    url = BASE + "/search/code?" + urllib.parse.urlencode({"q": q, "per_page": 100})
    headers = {"Accept": "application/vnd.github+json",
               "User-Agent": "repo-collection-research/1.0"}
    if _STATE["use_token"]:
        headers["Authorization"] = "Bearer " + TOKEN
    try:
        req = urllib.request.Request(url, headers=headers)
        with urllib.request.urlopen(req, timeout=30) as r:
            time.sleep(2.4)
            return json.loads(r.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        if e.code == 401 and _STATE["use_token"]:
            _STATE["use_token"] = False
            return api_search_code(q)
        print(f"    kod arama HTTP {e.code} — sorgu atlanıyor", flush=True)
        return None
    except Exception as e:
        print(f"    kod arama hatası: {e}", flush=True)
        return None


PHASES2 = {
    "syn1": [
        ("vm fingerprint", None, 1),
        ("anti virtualization", None, 1),
        ("anti-virtualization", None, 1),
        ("virtualization detection", None, 2),
        ("vm anti-detection", None, 1),
        ("anti-detection", "stars", 1),
        ("vm stealth", None, 1),
        ("hide vm", None, 1),
        ("vm spoof", None, 1),
        ("spoof vm", None, 1),
    ],
    "syn2": [
        ("vm blocker", None, 1),
        ("block vm", None, 1),
        ("sandbox blocker", None, 1),
    ],
    "protect": [
        ("vmprotect", "stars", 2),
        ("vmprotect", None, 2),
        ("vmprotect analysis", None, 1),
        ("vmprotect unpacker", None, 1),
        ("devirtualize", None, 1),
        ("devirtualization", None, 1),
        ("code virtualizer", None, 1),
        ("themida", None, 1),
        ("enigma protector", None, 1),
        ("anti-tamper", "stars", 1),
        ("anti-tamper", None, 1),
    ],
    "hwid": [
        ("hwid spoofer", "stars", 2),
        ("hwid spoof", None, 1),
        ("hwid ban", None, 1),
        ("hwid bypass", None, 1),
        ("hwid", None, 1),
    ],
    "anticheat2": [
        ("battleye", None, 1),
        ("easyanticheat", None, 1),
        ("easy anti cheat", None, 1),
        ("anticheat vanguard", None, 1),
        ("kernel anticheat", None, 1),
        ("anticheat driver", None, 1),
        ("anticheat research", None, 1),
        ("anticheat emulator", None, 1),
    ],
    "sandbox2": [
        ("anti emulation", None, 1),
        ("emulation detection", None, 1),
        ("anti emulator", None, 1),
        ("sandbox checker", None, 1),
        ("windows vm detection", None, 1),
        ("anti frida", None, 1),
        ("frida detection", None, 1),
        ("anti-debug", "stars", 1),
        ("sandbox detection", "stars", 1),
        ("anti-analysis", "stars", 1),
    ],
    "cn": [
        ("虚拟机检测", None, 2),
        ("反虚拟机", None, 1),
        ("反调试", "stars", 2),
        ("反沙箱", None, 1),
        ("虚拟机 过检测", None, 1),
        ("防检测 虚拟机", None, 1),
        ("反作弊", None, 2),
        ("虚拟机绕过", None, 1),
        ("硬件指纹", None, 1),
    ],
    "detect2": [
        ("detect virtualization", None, 1),
        ("hypervisor fingerprint", None, 1),
        ("nested virtualization", None, 1),
        ("is virtual machine", None, 1),
        ("vm check", None, 1),
        ("parallels detection", None, 1),
        ("virtual pc detection", None, 1),
        ("sandboxie detection", None, 1),
        ("wine detection", None, 1),
        ("vm artifacts", None, 1),
        ("guest additions detection", None, 1),
        ("vm detection library", None, 1),
    ],
    "misc": [
        ("red pill vm", None, 1),
        ("redpill", None, 1),
        ("scoopydoo", None, 1),
        ("vmchecker", None, 1),
        ("hardened vm", None, 1),
        ("rdtsc", None, 1),
        ("cpuid detection", None, 1),
        ("anti anti vm", None, 1),
    ],
    "topics": [
        ("topic:anti-vm", None, 1),
        ("topic:vm-detection", None, 1),
        ("topic:virtual-machine-detection", None, 1),
        ("topic:sandbox-evasion", None, 1),
        ("topic:anticheat", None, 1),
        ("topic:anti-cheat", None, 1),
        ("topic:anti-debugging", None, 1),
        ("topic:anti-analysis", None, 1),
    ],
}

CODE_QUERIES = [
    "VMwareVMware",
    "VBoxVBoxVBox",
    "KVMKVMKVM",
    "XenVMMXenVMM",
    "VBoxGuestAdditions",
    "vmtoolsd.exe",
    "prl_tools",
    "qemu-ga",
]

AWESOME_FALLBACK = [
    "rshipp/awesome-malware-analysis",
    "gmh5225/awesome-game-security",
    "ZX41R/awesome-reverse-engineering-and-malware-analysis",
    "lmy375/awesome-vmp",
]

AWESOME_SEL_KEYWORDS = ["malware", "game", "reverse", "evasion", "sandbox",
                         "anticheat", "anti-cheat", "vm", "virtualization", "vmp",
                         "anti-debug", "anti-analysis"]

AWESOME_KEYWORDS = ["vm", "virtual", "vmware", "virtualbox", "qemu", "kvm", "hyper-v",
                     "hypervisor", "xen", "sandbox", "anticheat", "anti-cheat", "evasion",
                     "anti-debug", "antidebug", "anti-analysis", "anti-vm", "hwid",
                     "vmprotect", "themida", "unpack", "obfuscat", "emulator", "detect",
                     "malware", "reverse", "game", "virtualization", "decompil"]

BAD_OWNERS = {"topics", "features", "about", "sponsors", "site", "marketplace",
              "settings", "orgs", "enterprises", "app"}


def existing_names():
    names = set()
    for p in glob.glob(os.path.join(DATA, "raw_*.json")):
        try:
            with open(p, encoding="utf-8") as f:
                for r in json.load(f):
                    if r.get("full_name"):
                        names.add(r["full_name"])
        except Exception:
            pass
    return names


def run_phase(name):
    print(f"== faz: {name} ==", flush=True)
    out = []
    for (q, sort, pages) in PHASES2[name]:
        out.extend(search(q, sort, pages))
    path = os.path.join(DATA, f"raw_{name}.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    print(f"-> raw_{name}.json: {len(out)} kayit", flush=True)


def run_code():
    print("== faz: code — CPUID imza dizileriyle kod araması ==", flush=True)
    found = set()
    for q in CODE_QUERIES:
        data = api_search_code(q)
        items = (data or {}).get("items") or []
        names = []
        for it in items:
            rn = (it.get("repository") or {}).get("full_name")
            if rn:
                names.append(rn)
        found.update(names)
        print(f"  kod:'{q}' -> {len(names)} repo (kümülatif {len(found)})", flush=True)
    existing = existing_names()
    out = []
    fetched = 0
    path = os.path.join(DATA, "raw_code.json")
    for fn in sorted(found):
        if fetched >= 400:
            break
        if fn in existing:
            continue
        d = api_core("/repos/" + fn)
        fetched += 1
        if d and d.get("full_name"):
            out.append(slim(d))
            existing.add(fn)
        if fetched % 150 == 0:
            with open(path, "w", encoding="utf-8") as f:
                json.dump(out, f, ensure_ascii=False, indent=1)
            print(f"    ara kayıt: {len(out)} repo", flush=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    print(f"-> raw_code.json: {len(out)} kayit (kod-araması havuzu {len(found)}, metadata {fetched})", flush=True)


def pick_awesome_lists():
    cands = {}
    for p in glob.glob(os.path.join(DATA, "raw_*.json")):
        try:
            with open(p, encoding="utf-8") as f:
                items = json.load(f)
        except Exception:
            continue
        for r in items:
            fn = r.get("full_name")
            if not fn:
                continue
            blob = (fn + " " + (r.get("description") or "")).lower()
            if "awesome" in blob and any(k in blob for k in AWESOME_SEL_KEYWORDS):
                cur = cands.get(fn)
                if cur is None or (r.get("stargazers_count") or 0) > (cur.get("stargazers_count") or 0):
                    cands[fn] = r
    ranked = sorted(cands.values(), key=lambda r: r.get("stargazers_count") or 0, reverse=True)
    lists = [r["full_name"] for r in ranked]
    for fb in AWESOME_FALLBACK:
        if fb not in lists:
            lists.append(fb)
    lists = lists[:8]
    with open(os.path.join(DATA, "awesome_lists.json"), "w", encoding="utf-8") as f:
        json.dump(lists, f, ensure_ascii=False, indent=1)
    return lists


def run_awesome():
    lists = pick_awesome_lists()
    print(f"== faz: awesome tirmanması ({len(lists)} liste) ==", flush=True)
    for x in lists:
        print("   liste:", x, flush=True)
    pat_md = re.compile(r'\[([^\]\[]{2,120})\]\(\s*https?://github\.com/([A-Za-z0-9_.\-]+)/([A-Za-z0-9_.\-]+)')
    pat_plain = re.compile(r'https?://github\.com/([A-Za-z0-9_.\-]+)/([A-Za-z0-9_.\-]+)')
    cands = {}
    for full in lists:
        rd = api_core("/repos/" + full + "/readme")
        if not rd or not rd.get("content"):
            print("   readme yok:", full, flush=True)
            continue
        try:
            text = base64.b64decode(rd["content"]).decode("utf-8", "ignore")
        except Exception:
            continue
        for m in pat_md.finditer(text):
            t, owner, repo = m.group(1).strip(), m.group(2), m.group(3)
            if owner.lower() in BAD_OWNERS:
                continue
            cands.setdefault(f"{owner}/{repo}", t)
        for m in pat_plain.finditer(text):
            owner, repo = m.group(1), m.group(2)
            if owner.lower() in BAD_OWNERS:
                continue
            cands.setdefault(f"{owner}/{repo}", "")
    keep = {}
    for fn, t in cands.items():
        blob = (fn + " " + t).lower()
        if any(k in blob for k in AWESOME_KEYWORDS):
            keep[fn] = t
    print(f"   bağlantı aday: {len(cands)} | anahtar geçen: {len(keep)}", flush=True)
    existing = existing_names()
    out = []
    fetched = 0
    path = os.path.join(DATA, "raw_awesome.json")
    for fn in sorted(keep):
        if fetched >= 300:
            break
        if fn in existing:
            continue
        d = api_core("/repos/" + fn)
        fetched += 1
        if d and d.get("full_name"):
            out.append(slim(d))
            existing.add(fn)
        if fetched % 100 == 0:
            with open(path, "w", encoding="utf-8") as f:
                json.dump(out, f, ensure_ascii=False, indent=1)
            print(f"    ara kayıt: {len(out)} repo", flush=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    print(f"-> raw_awesome.json: {len(out)} kayit (metadata {fetched})", flush=True)


PHASE_GROUP = {
    "wave1": ["syn1", "syn2", "protect", "hwid"],
    "wave2": ["anticheat2", "sandbox2", "cn", "detect2", "misc", "topics"],
}

if __name__ == "__main__":
    phase = sys.argv[1] if len(sys.argv) > 1 else "all"
    if phase in PHASE_GROUP:
        for p in PHASE_GROUP[phase]:
            run_phase(p)
    elif phase in PHASES2:
        run_phase(phase)
    elif phase == "code":
        run_code()
    elif phase == "awesome":
        run_awesome()
    elif phase == "all":
        for g in ("wave1", "wave2"):
            for p in PHASE_GROUP[g]:
                run_phase(p)
        run_code()
        run_awesome()
    else:
        print("bilinmeyen faz:", phase)
        sys.exit(2)
