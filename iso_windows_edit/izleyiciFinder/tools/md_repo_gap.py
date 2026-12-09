#!/usr/bin/env python3
"""
md_repo_gap.py — MD'LERDEKİ REPO'LAR vs ANALİZ EDİLENLER — TAM DIFF (GOD SSS)
Kullanıcının sorusu: "md mizdeki bütün repoları indirip analiz ettin mi?"
Bu script:
  1) MD'lerdeki TÜM github.com/owner/repo referanslarını çıkarır
     (Arastirma, DEV_Arastirma, Cantsee, yöntemler, guided = 'BİZİM MD'
      + firstscan, multiclient_guard = dev çalışma logları)
  2) Analiz kümeleriyle diff alır:
     done.txt (153k taranmış) + findings (bulgu üretenler) + phase2 readme
  3) Çıktı: scripts/deep/md_gap.json — hiç taranmamış repo listesi
Kullanım: python3 scripts/md_repo_gap.py [--scan]
"""
import json, os, re, sys

BASE = os.path.dirname(os.path.abspath(__file__))
DEEP = os.path.join(BASE, "deep")

MD_RESEARCH = [  # "bizim MD" — kan emici kapatma sahne araştırması
    os.path.join(BASE, "..", "download", "Arastirma.md"),
    os.path.join(BASE, "..", "download", "DEV_Arastirma.md"),
    os.path.join(BASE, "..", "download", "Cantsee.md"),
    os.path.join(BASE, "..", "work", "rcai", "iso_windows_edit", "yöntemler.md"),
    os.path.join(BASE, "..", "work", "rcai", "guided.md"),
]
MD_DEV = [  # dev çalışma logları — tam kapsam için
    os.path.join(BASE, "..", "work", "rcai", "firstscan.md"),
    os.path.join(BASE, "..", "work", "rcai", "multiclient_guard.md"),
]

URL_RE = re.compile(r'github\.com/([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)', re.I)
# github URL'lerinde owner/repo'dan sonraki kısımları at (issues, blob, releases..)
STOP_REPO = {
    "settings", "profile", "orgs", "topics", "features", "about", "pricing",
    "login", "join", "explore", "sponsors", "marketplace", "organizations",
    "dashboard", "new", "notifications", "pulls", "issues", "search",
    "collections", "trending", "enterprise", "security", "team", "customer-stories",
}
BAD_SUFFIX = (".git", ".png", ".jpg", ".svg", ".io", ".md", ".com", ".org", ".net", ".dev", ".app", ".me", ".tv", ".so", ".sh", ".py", ".exe", ".zip", ".tar", ".gz")


def extract_refs(paths):
    """MD'lerden (owner/repo) kümesi üretir."""
    per_file, all_refs = {}, set()
    for p in paths:
        refs = set()
        if os.path.exists(p):
            t = open(p, encoding="utf-8", errors="replace").read()
            for m in URL_RE.finditer(t):
                o, r = m.group(1), m.group(2).rstrip(".")
                rl = r.lower()
                if rl in STOP_REPO or rl.startswith("settings/") or o.lower() in ("git", "www", "pages", "gist"):
                    continue
                if rl.endswith(BAD_SUFFIX) and "." in rl[:-4] is False:
                    continue
                if len(o) < 2 or len(rl) < 2 or "." in o and o.count(".") > 2:
                    continue
                refs.add(f"{o}/{r}")
        per_file[os.path.basename(p)] = refs
        all_refs |= refs
    return per_file, all_refs


def load_analyzed():
    """Taranmış küme + bulgu üreten küme."""
    done = set()
    dt = os.path.join(DEEP, "done.txt")
    if os.path.exists(dt):
        for l in open(dt, encoding="utf-8"):
            l = l.strip()
            if l:
                done.add(l)
    withfind = set()
    fdir = os.path.join(DEEP, "findings")
    for fn in os.listdir(fdir):
        if not fn.endswith(".jsonl"):
            continue
        for l in open(os.path.join(fdir, fn), encoding="utf-8"):
            l = l.strip()
            if not l.startswith("{"):
                continue
            try:
                d = json.loads(l)
                if d.get("f"):
                    withfind.add(d.get("repo"))
            except Exception:
                pass
    return done, withfind


def main():
    per_file, md_refs = extract_refs(MD_RESEARCH)
    _, dev_refs = extract_refs(MD_DEV)
    done, withfind = load_analyzed()

    def ci(s):  # case-insensitive karşılyksma için normalleşmiş
        return s.lower()

    done_ci = {ci(x) for x in done}
    wf_ci = {ci(x) for x in withfind}

    # --- rapor ---
    print("=" * 72)
    print("MD REPO GAP RAPORU — 'bizim MD' (araştırma) kümesi")
    print("=" * 72)
    gap_research, zero_research = [], []
    for fn, refs in sorted(per_file.items()):
        g = sorted(r for r in refs if ci(r) not in done_ci)
        z = sorted(r for r in refs - set(g) if ci(r) not in wf_ci)
        gap_research += g
        zero_research += z
        print(f"{fn}: {len(refs)} referans · {len(g)} TARANMAMIŞ · {len(z)} taranmış-sıfır-bulgu")
    gap_research = sorted(set(gap_research))
    zero_research = sorted(set(zero_research) - set(gap_research))
    print(f"\nARAŞTIRMA MD TOPLAM: {len(md_refs)} benzersiz · TARANMAMIŞ: {len(gap_research)} · SIFIR-BULGU: {len(zero_research)}")
    for r in gap_research[:60]:
        print("  GAP:", r)

    # --- dev kümesi (tam kapsam) ---
    dev_gap = sorted(r for r in (dev_refs - md_refs) if ci(r) not in done_ci)
    print(f"\nDEV LOG TOPLAM: {len(dev_refs)} benzersiz · ek taranmamış: {len(dev_gap)}")
    for r in dev_gap[:40]:
        print("  DEV-GAP:", r)

    out = {
        "md_refs": sorted(md_refs),
        "gap_research": gap_research,
        "zero_findings_research": zero_research,
        "dev_refs": sorted(dev_refs),
        "dev_gap": dev_gap,
    }
    with open(os.path.join(DEEP, "md_gap.json"), "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=1)
    print(f"\n→ {os.path.join(DEEP, 'md_gap.json')} yazıldı")
    print(f"ÖZET: araştırma-gap={len(gap_research)} dev-gap={len(dev_gap)} — şimdi --scan ile madencilik")


if __name__ == "__main__":
    main()
