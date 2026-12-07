#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
IWX MEGA REPO COLLECTION — agregator.
Ham chunk'ları (JSONL.gz) okur; icerik bazli kategorize eder;
hedef dizine README.md, STATS.md, TOP_REPOS.md yazar.

Kullanim:
  python3 aggregate.py --target <dizin> [--chunks done|all]
    done -> sadece tamamlanmis chunk'lar (push icin)
    all  -> yerel tum chunk'lar (final rapor icin)
"""
import argparse, gzip, json, sys, time, heapq
from pathlib import Path
from collections import Counter

RAW = Path("/home/z/my-project/data/repos/raw")
STATE = Path("/home/z/my-project/data/repos/state")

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
    ("registry-gpo", ["registry", "regedit", "group policy", "gpedit", "policy editor",
                      "gpo "]),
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
    text = " ".join([
        rec.get("r", "").lower(),
        (rec.get("d") or "").lower(),
        " ".join(t.lower() for t in (rec.get("t") or [])),
    ])
    cats = []
    for cat, kws in RULES:
        for kw in kws:
            if kw in text:
                cats.append(cat)
                break
    if not cats:
        cats = ["diger"]
    return cats

def esc(s):
    return (s or "").replace("|", "\\|").replace("\n", " ").replace("\r", " ")

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--target", required=True)
    ap.add_argument("--chunks", choices=["done", "all", "partial"], default="done")
    args = ap.parse_args()
    target = Path(args.target)
    target.mkdir(parents=True, exist_ok=True)

    if args.chunks == "all":
        files = sorted(RAW.glob("chunk_*.jsonl.gz"))
    else:
        cur = -1
        if (STATE / "state.json").exists():
            cur = json.loads((STATE / "state.json").read_text())["chunk"]
        if args.chunks == "partial":
            files = sorted(RAW.glob("chunk_*.jsonl.gz"))
        else:  # done
            files = sorted(p for p in RAW.glob("chunk_*.jsonl.gz")
                           if int(p.stem.split("_")[1]) < cur)

    total = 0
    cat_counts = Counter()
    lang_counts = Counter()
    star_hist = Counter()
    pushed_recent = 0
    archived = 0
    top_overall = []           # heap (-stars, name, rec)
    cat_top = {}               # cat -> heap
    err_lines = 0

    def process(rec):
        nonlocal total, pushed_recent, archived
        total += 1
        stars = rec.get("s", 0) or 0
        lang = rec.get("l") or "bilinmiyor"
        lang_counts[lang] += 1
        if stars <= 0:
            star_hist["0 yildiz"] += 1
        elif stars < 10:
            star_hist["1-9"] += 1
        elif stars < 100:
            star_hist["10-99"] += 1
        elif stars < 1000:
            star_hist["100-999"] += 1
        elif stars < 10000:
            star_hist["1k-10k"] += 1
        else:
            star_hist["10k+"] += 1
        if (rec.get("p") or "") >= "2024-01-01":
            pushed_recent += 1
        if rec.get("a"):
            archived += 1
        heapq.heappush(top_overall, (-stars, rec.get("r", "?"), rec))
        if len(top_overall) > 100:
            heapq.heappop(top_overall)
        for cat in classify(rec):
            cat_counts[cat] += 1
            h = cat_top.setdefault(cat, [])
            heapq.heappush(h, (-stars, rec.get("r", "?"), rec))
            if len(h) > 30:
                heapq.heappop(h)

    for fp in files:
        try:
            f = gzip.open(fp, "rt", encoding="utf-8", errors="replace")
        except Exception:
            continue
        with f:
            try:
                iterator = iter(f)
                while True:
                    try:
                        line = next(iterator)
                    except StopIteration:
                        break
                    except (EOFError, OSError, UnicodeError):
                        # kesik gzip uyesi: dosyanin geri kalani atlanir
                        break
                    line = line.strip()
                    if not line:
                        continue
                    try:
                        rec = json.loads(line)
                    except Exception:
                        err_lines += 1
                        continue
                    process(rec)
            except Exception:
                pass

    # ---------- STATS.md ----------
    now = time.strftime("%Y-%m-%d %H:%M:%S")
    L = []
    L.append("# IWX MEGA REPO COLLECTION — Istatistikler\n")
    L.append("Uretim: %s | Kaynak: GitHub Search API | Depo: REPO_COLLECTION_AI/iso_windows_edit\n" % now)
    L.append("## Genel\n")
    L.append("| Metrik | Deger |")
    L.append("|---|---|")
    L.append("| Toplam benzersiz repo | **%s** |" % format(total, ","))
    L.append("| Taranan chunk dosyasi | %d |" % len(files))
    L.append("| 2024+ itibariyla aktif (push) | %s (%.1f%%) |" % (format(pushed_recent, ","), 100.0 * pushed_recent / max(total, 1)))
    L.append("| Arsivlenmis | %s (%.1f%%) |" % (format(archived, ","), 100.0 * archived / max(total, 1)))
    L.append("| Bozuk satir (atlandi) | %d |" % err_lines)
    L.append("")
    L.append("## Kategori dagilimi (icerik bazli, bir repo birden fazla kategoride olabilir)\n")
    L.append("| Kategori | Repo sayisi |")
    L.append("|---|---|")
    for cat, n in cat_counts.most_common():
        L.append("| %s | %s |" % (cat, format(n, ",")))
    L.append("")
    L.append("## Yildiz dagilimi\n")
    L.append("| Aralik | Repo sayisi |")
    L.append("|---|---|")
    for k in ["0 yildiz", "1-9", "10-99", "100-999", "1k-10k", "10k+"]:
        L.append("| %s | %s |" % (k, format(star_hist.get(k, 0), ",")))
    L.append("")
    L.append("## En yaygin diller (ilk 20)\n")
    L.append("| Dil | Repo sayisi |")
    L.append("|---|---|")
    for lang, n in lang_counts.most_common(20):
        L.append("| %s | %s |" % (lang, format(n, ",")))
    (target / "STATS.md").write_text("\n".join(L), encoding="utf-8")

    # ---------- TOP_REPOS.md ----------
    T = []
    T.append("# IWX MEGA REPO COLLECTION — Kategori Bazli En Iyi Repolar\n")
    T.append("Toplam %s benzersiz repo arasindan; kategori bazli icerik siniflandirmasi, yildiz siralamasi.\n" % format(total, ","))
    order = [c for c, _ in cat_counts.most_common()]
    for cat in order:
        h = cat_top.get(cat, [])
        items = sorted(h, key=lambda x: (x[0], x[1]))
        T.append("\n## %s (%s repo)\n" % (cat, format(cat_counts[cat], ",")))
        T.append("| # | Repo | Yildiz | Dil | Aciklama |")
        T.append("|---|---|---|---|---|")
        for i, (ns, name, rec) in enumerate(items, 1):
            T.append("| %d | [%s](https://github.com/%s) | %s | %s | %s |" % (
                i, name, name, format(-ns, ","), rec.get("l") or "-",
                esc((rec.get("d") or "")[:100])))
    T.append("\n## Genel En Iyi 100\n")
    T.append("| # | Repo | Yildiz | Dil | Aciklama |")
    T.append("|---|---|---|---|---|")
    for i, (ns, name, rec) in enumerate(sorted(top_overall, key=lambda x: (x[0], x[1])), 1):
        T.append("| %d | [%s](https://github.com/%s) | %s | %s | %s |" % (
            i, name, name, format(-ns, ","), rec.get("l") or "-",
            esc((rec.get("d") or "")[:100])))
    (target / "TOP_REPOS.md").write_text("\n".join(T), encoding="utf-8")

    print(json.dumps({
        "total": total, "files": len(files), "cats": dict(cat_counts.most_common()),
        "err_lines": err_lines,
    }, ensure_ascii=False))

if __name__ == "__main__":
    main()
