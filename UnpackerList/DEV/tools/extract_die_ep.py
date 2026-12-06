#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
THANOS+ — DIE .sg EP desen çıkarıcı
====================================
horsicq/Detect-It-Easy db/{PE,ELF}/*.sg dosyalarındaki PE.compareEP /
ELF.compareEP desenlerini klasik userdb formatına çevirir.

.sg hex biçimi: her karakter bir nibble; '.' = joker nibble.
  "60BE........8DBE" → 60 BE ?? ?? ?? ?? 8D BE
ASCII içi:  'text' kesimleri literal baytlara çevrilir.
Offsetli çağrılar (compareEP(hex, N)) → N adet ?? önekiyle EP'ye sabitlenir.

Çıktı: signatures/die_ep_sigs.txt  (+ istatistik stdout)
"""
import re, os, glob, sys, collections

DEV = "/home/z/my-project/scripts/devrepos"
OUT = "/home/z/my-project/scripts/thanos_build/signatures/die_ep_sigs.txt"

def parse_die_string(s):
    """DIE hex dizesini userdb token listesine çevir.
    'text' → ASCII baytlar; hex çiftleri → bayt; '.' → nibble joker.
    Dönen: token listesi (her token 2 karakter: 'XX', '??', '?X', 'X?')"""
    toks = []
    i = 0
    cur = []  # (hi, lo) her biri 0-15 veya None
    def flush_nibble():
        nonlocal cur
        if len(cur) == 1:  # tek nibble — hata, atla
            cur = []
    # önce 'text' parçalarını baytlara çevirip hex'i normalize et
    # tam dizeyi bayt seviyesinde işle: parçalara ayır
    parts = []  # (tip, içerik) tip: 'hex' | 'ascii'
    i = 0
    while i < len(s):
        if s[i] == "'":
            j = s.find("'", i + 1)
            if j == -1:
                parts.append(('hex', s[i:])); break
            parts.append(('ascii', s[i+1:j]))
            i = j + 1
        else:
            j = s.find("'", i)
            if j == -1:
                parts.append(('hex', s[i:])); break
            parts.append(('hex', s[i:j]))
            i = j
    for typ, content in parts:
        if typ == 'ascii':
            for ch in content:
                toks.append("%02X" % ord(ch))
        else:
            content = content.replace(" ", "")
            for k in range(0, len(content) - 1, 2):
                hi, lo = content[k], content[k+1]
                toks.append("%s%s" % (hi.upper() if hi != '.' else '?',
                                       lo.upper() if lo != '.' else '?'))
            if len(content) % 2 == 1:
                # yarım bayt sarkması — son nibble'ı at (DIE'de nadiren)
                pass
    return toks

def valid_token(t):
    if len(t) != 2: return False
    for c in t:
        if c in '0123456789ABCDEF': continue
        if c == '?': continue
        return False
    return True

def extract_repo(repo_dir, out_recs, stats):
    for sg in sorted(glob.glob(f"{repo_dir}/db/PE/*.sg")) + sorted(glob.glob(f"{repo_dir}/db/ELF/*.sg")):
        try:
            txt = open(sg, encoding="utf-8", errors="ignore").read()
        except Exception:
            continue
        # meta satırları: meta("packer", "UPX");  meta("protector", "Name", "version");
        metas = re.findall(r'meta\(\s*"([^"]+)"\s*,\s*"([^"]+)"', txt)
        mtype = metas[0][0] if metas else ""
        mname = metas[0][1] if metas else os.path.basename(sg)
        is_elf = "/db/ELF/" in sg.replace("\\", "/")
        # compareEP çağrıları
        for m in re.finditer(r'(?:PE|ELF)\.compareEP\(\s*"([^"]*)"\s*(?:,\s*([^)]+?))?\)', txt):
            hexstr, offexpr = m.group(1), m.group(2)
            off = 0
            if offexpr:
                om = re.match(r'\s*(\d+)', offexpr)
                if om: off = int(om.group(1))
                else: continue  # karmaşık ifade (EP.compareEP iç içe) — atla
            toks = parse_die_string(hexstr)
            if off > 0:
                toks = ['??'] * off + toks
            toks = [t for t in toks if valid_token(t)]
            # somut bayt oranı: en az 4 somut bayt ve toplam >= 6 bayt
            concrete = sum(1 for t in toks if '?' not in t)
            if len(toks) < 6 or concrete < 4:
                stats['too_short'] += 1
                continue
            # sondaki tam jokerleri at
            while toks and toks[-1] == '??':
                toks.pop()
            if not toks:
                continue
            # isim: meta adı + dosya kökeni
            base = os.path.basename(sg).replace('.sg', '')
            fam = mname if mname and not mname.startswith('(') else (mname or base)
            name = f"DIE {fam} [{base}]"
            key = tuple(toks)
            rec = {"name": name, "sig": toks, "elf": is_elf, "type": mtype, "file": base}
            out_recs.setdefault(key, rec)
            stats['extracted'] += 1

def main():
    stats = collections.Counter()
    recs = {}
    for repo in ["horsicq__Detect-It-Easy", "0netdbg__Detect-It-Easy",
                 "JNACHO2001__Detect-It-Easy", "sunzu94__Detect-It-Easy"]:
        d = f"{DEV}/{repo}"
        if os.path.isdir(d + "/db"):
            before = len(recs)
            extract_repo(d, recs, stats)
            print(f"  {repo}: +{len(recs)-before} özgün (toplam {len(recs)})")
    # ELF/PE ayrımı
    elf = [r for r in recs.values() if r["elf"]]
    pe = [r for r in recs.values() if not r["elf"]]
    print(f"  PE desen: {len(pe)}  ELF desen: {len(elf)}  (çok kısa atlanan: {stats['too_short']})")
    # mevcut master DB ile dedup (kanonik anahtar: sondaki ?? atılmış dizi)
    master = set()
    mp = "/home/z/my-project/scripts/thanos_build/signatures/peid_master.sig"
    if os.path.exists(mp):
        cur = []
        for line in open(mp, encoding="utf-8", errors="ignore"):
            line = line.strip()
            m = re.match(r'signature\s*=\s*(.*)', line, re.I)
            if m:
                t = [x.upper() for x in m.group(1).split() if x]
                while t and t[-1] == '??': t.pop()
                master.add(tuple(t))
    dup = 0
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("; ======================================================================\n")
        f.write("; THANOS+ — DIE .sg compareEP deseni çıkarımı\n")
        f.write(f"; {len(recs)} özgün EP deseni (PE: {len(pe)}, ELF: {len(elf)})\n")
        f.write("; Kaynak: horsicq/Detect-It-Easy + fork'ları (0netdbg, JNACHO2001, sunzu94)\n")
        f.write("; Biçim: userdb — '?X'/'X?' yarım-bayt joker (PackiD/DIE uyumlu)\n")
        f.write("; ======================================================================\n\n")
        for r in sorted(recs.values(), key=lambda x: x["name"]):
            key = tuple(r["sig"])
            while key and key[-1] == '??': key = key[:-1]
            if key in master:
                dup += 1
                continue
            f.write(f"[{r['name']}]\n")
            f.write(f"; src=DIE {r['file']} ({r['type']})\n")
            f.write("signature = " + " ".join(r["sig"]) + "\n")
            f.write("ep_only = true\n")
            f.write(f"; format = {'elf' if r['elf'] else 'pe'}\n")
            f.write("\n")
    print(f"  master'da zaten var (atlandı): {dup}")
    print(f"  yeni yazılan: {len(recs) - dup}")
    print(f"  dosya: {OUT}")

if __name__ == "__main__":
    main()
