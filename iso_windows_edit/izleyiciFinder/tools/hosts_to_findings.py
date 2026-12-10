#!/usr/bin/env python3
"""
hosts_to_findings.py — YETİM HOSTS/BLOCKLIST DOSYALARINI BULGU HATTINA TAŞI
Sorun: iz_hosts.py (Faz 3) 14 gerçek liste dosyasını data/izleyici/hosts/'a
indirdi ama bunlar HİÇBİR ZAMAN findings/*.jsonl'e dönüşmedi — WSB spy/extra,
1Hosts Lite, Mozilla-Blocker, hagezi... kanonun DIŞINDA kaldı.
Ayrıca dev repo taramaları 20MB limitini aştığı için (notracking, badmojr Pro)
raw çekip aynı hatta besliyoruz.

Çıktı: scripts/deep/findings/f_XXXX.jsonl (maraton formatı) — repo adı =
listenin gerçek sahibi (trusted provenance agg'de otomatik işler).
Ek formatlar: hosts (0.0.0.0 d) + dnsmasq (address=/d/) + adblock (||d^)
+ unbound (local-zone: "d" refuse) + düz-domain listesi (güvenli koşullu).
"""
import json, os, re, sys, urllib.request

BASE = os.path.dirname(os.path.abspath(__file__))
HOSTS_DIR = os.path.join(BASE, "..", "data", "izleyici", "hosts")
FIND_DIR = os.path.join(BASE, "deep", "findings")
TOOLS = os.path.join(BASE, "..", "work", "rcai", "iso_windows_edit", "izleyiciFinder", "tools")
sys.path.insert(0, TOOLS)
import iz_deep as D  # noqa: E402

# --- ek raw hedefler: dev repo (>20MB tarball limitini aşanlar) ---
RAW_TARGETS = [
    ("notracking/hosts-blocklists", "hostnames.txt", "https://raw.githubusercontent.com/notracking/hosts-blocklists/master/hostnames.txt"),
    ("badmojr/1Hosts", "Pro/hosts.txt", "https://raw.githubusercontent.com/badmojr/1Hosts/master/Pro/hosts.txt"),
    ("badmojr/1Hosts", "Mini/hosts.txt", "https://raw.githubusercontent.com/badmojr/1Hosts/master/Mini/hosts.txt"),
    # WSB proxifier domain listeleri — updater/telemetry uçları burada (updates.brave.com...)
    ("crazy-max/WindowsSpyBlocker", "data/proxifier/spy/domains.txt", "https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/proxifier/spy/domains.txt"),
    ("crazy-max/WindowsSpyBlocker", "data/proxifier/extra/domains.txt", "https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/proxifier/extra/domains.txt"),
    ("crazy-max/WindowsSpyBlocker", "data/proxifier/update/domains.txt", "https://raw.githubusercontent.com/crazy-max/WindowsSpyBlocker/master/data/proxifier/update/domains.txt"),
]

RE_HOSTS = D.R["hosts"]                                   # 0.0.0.0 d / 127.0.0.1 d / ::1 d
RE_DNSMASQ = re.compile(r'^(?:address|server)=/([A-Za-z0-9._-]+)/', re.M)
RE_ADBLOCK = re.compile(r'^\|\|([A-Za-z0-9._-]+)\^', re.M)
RE_UNBOUND = re.compile(r'^local-zone:\s*"([A-Za-z0-9._-]+)"', re.M)
RE_PLAIN = re.compile(r'^([A-Za-z0-9]([A-Za-z0-9_-]*[A-Za-z0-9])?\.)+[A-Za-z]{2,24}\s*$', re.M)
# proxifier formatı: "*.domain.com;" — joker önek + ; son eki (iç jokerli olanlarda
# son "*."den sonraki kayıtlı alan alınır: "*.ads*.msads.net" -> msads.net)
RE_PROX_WILD = re.compile(r'^\*\.([A-Za-z0-9._*.-]+);?\s*$', re.M)
RE_COMMENT = re.compile(r'^\s*(#|!|//|;)')


def next_f_index():
    mx = 0
    for fn in os.listdir(FIND_DIR):
        if fn.startswith("f_") and fn.endswith(".jsonl"):
            try:
                mx = max(mx, int(fn[2:6]))
            except ValueError:
                pass
    return mx + 1


def valid_dom(v):
    return D.valid_name(v.strip().lower(), "domain")


def extract_domains(text, rel):
    """Dosya içeriği -> benzersiz domain seti (format farkı gözetmeksizin)."""
    doms, seen = [], set()
    def push(v):
        v = v.strip().lower().rstrip(".")
        if not v or v in seen:
            return
        if not valid_dom(v):
            return
        seen.add(v)
        doms.append(v)
    for m in RE_HOSTS.finditer(text):
        push(m.group(1))
    # proxifier/joker satırları: *.ads*.msads.net -> msads.net
    for m in RE_PROX_WILD.finditer(text):
        v = m.group(1)
        if "*" in v:
            v = v.rsplit("*.", 1)[-1]
        push(v)
    for m in RE_DNSMASQ.finditer(text):
        push(m.group(1))
    for m in RE_ADBLOCK.finditer(text):
        push(m.group(1))
    for m in RE_UNBOUND.finditer(text):
        push(m.group(1))
    # düz-domain satırları: yalnızca dosya ağırlıklı olarak liste ise (≥60%)
    body = [l for l in text.splitlines() if l.strip() and not RE_COMMENT.match(l)]
    if body:
        plain_hits = [m.group(0).strip() for m in RE_PLAIN.finditer("\n".join(body))]
        # RE_PLAIN satır-bazlı; body'de zaten yorumlar atıldı
        if len(plain_hits) >= 20 and len(plain_hits) * 100 >= 60 * len(body):
            for v in plain_hits:
                push(v)
    return doms


def parse_repo_and_path(fname):
    """'owner__repo__path' -> (owner/repo, path)"""
    parts = fname.split("__", 2)
    if len(parts) < 3:
        return None, None
    owner, repo, path = parts[0], parts[1], parts[2].replace("__", "/")
    return f"{owner}/{repo}", path


def main():
    jobs = []
    for fn in sorted(os.listdir(HOSTS_DIR)):
        p = os.path.join(HOSTS_DIR, fn)
        if not os.path.isfile(p):
            continue
        repo, path = parse_repo_and_path(fn)
        if not repo:
            print(f"  [atla] {fn} — repo adı çözülemedi")
            continue
        text = open(p, encoding="utf-8", errors="replace").read()
        jobs.append((repo, path, text, fn))
    # raw hedefler
    for repo, path, url in RAW_TARGETS:
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "izleyiciFinder-hosts/1.0"})
            with urllib.request.urlopen(req, timeout=60) as r:
                text = r.read().decode("utf-8", errors="replace")
            jobs.append((repo, path, text, url.rsplit("/", 1)[-1]))
            print(f"  [raw-ok] {repo}:{path} ({len(text)//1024} KB)")
        except Exception as e:
            print(f"  [raw-hata] {repo}:{path} — {type(e).__name__}")

    # repo başına birleştir
    per_repo = {}
    for repo, path, text, srcname in jobs:
        doms = extract_domains(text, path)
        # scan_text de koş — servis/görev/reg çıkarımı (nedense listelerde de olur)
        try:
            fs = D.scan_text(text, path, repo)
        except Exception:
            fs = []
        fnd = [{"t": "domain", "v": d, "f": path, "e": "hosts-raw"} for d in doms]
        for f in fs:
            if f["t"] != "domain":          # domainleri bizim listeyle deduple edeceğiz
                fnd.append(f)
        acc = per_repo.setdefault(repo, {"files": 0, "lines": 0, "f": [], "seen": set()})
        acc["files"] += 1
        acc["lines"] += text.count("\n") + 1
        for f in fnd:
            k = (f["t"], f["v"])
            if k in acc["seen"]:
                continue
            acc["seen"].add(k)
            acc["f"].append(f)
        print(f"  [dönüştü] {repo}:{path} -> {len(doms)} domain")

    out_path = os.path.join(FIND_DIR, f"f_{next_f_index():04d}.jsonl")
    with open(out_path, "w", encoding="utf-8") as f:
        for repo, acc in sorted(per_repo.items()):
            f.write(json.dumps({"repo": repo, "files": acc["files"],
                                "lines": acc["lines"], "f": acc["f"]},
                               ensure_ascii=False) + "\n")
    total = sum(len(a["f"]) for a in per_repo.values())
    print(f"\nOK: {len(per_repo)} repo · {total} bulgu -> {out_path}")
    for repo, acc in sorted(per_repo.items(), key=lambda kv: -len(kv[1]["f"])):
        nd = sum(1 for x in acc["f"] if x["t"] == "domain")
        print(f"  {repo}: {nd} domain + {len(acc['f'])-nd} diğer")


if __name__ == "__main__":
    main()
