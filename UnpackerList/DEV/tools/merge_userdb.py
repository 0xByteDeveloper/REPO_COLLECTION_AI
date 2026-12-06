#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
THANOS — merge_userdb.py
========================
Kategori 12 'Packer Tespit & Analiz' (95 depo) içindeki TÜM PEiD imza veritabanlarını
tek bir master dosyada birleştirir + K-atc peid.yar (11 kaynaklı, 7616 kural) YARA
kurallarını klasik userdb formatına geri çevirir.

Kaynaklar (öncelik sırasıyla):
  1. packing-box/peid           userdb.txt   (5.591 imza — BobSoft+BobSoft_big+PEiDTab+ExeinfoPe+PEV birleşimi, 2021)
  2. neoz/peid-rs               userdb.txt   (4.457 imza — BobSoft 2023 revizyonu, ~150 modern imza)
  3. horsicq/Detect-It-Easy     peid_rules/  (4.445 imza — kategori etiketli: packer/protector/installer...)
  4. wesinator                  userdb.ini   (4.276 imza — FP temizliği yapılmış)
  5. AidoWedo                   userdb.txt   (3.712 imza — SANS güncellemesi)
  6. wolfram77web/app-peid      userdb.txt   (4.445 imza — orijinal PEiD v0.95 BobSoft DB)
  7. ynadji/peid                userdb.txt   (4.445 imza — BobSoft hattı)
  8. libcrack/python-peid       userdb.txt   (3.592 imza — SANS jclausing)
  9. cylance/PyPackerDetect     short+long   (1.832 + long DB)
 10. K-atc/PEiD                 peid.yar     (7.616 YARA kuralı → userdb'ye geri çevrim)

Çıktılar:
  signatures/peid_master.sig   — birleşik, dedup edilmiş, kaynak-etiketli master DB
  signatures/master_stats.json — istatistikler
"""
import os, re, sys, json, collections

DEV = "/home/z/my-project/scripts/devrepos"
OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "signatures")
os.makedirs(OUT_DIR, exist_ok=True)

SRC_USERDB = [
    (f"{DEV}/packing-box__peid/src/peid/db/userdb.txt", "packing-box/peid", 10, "GPL-3.0 (data: BobSoft/PEiDTab/ExeinfoPe/PEV community DBs)"),
    (f"{DEV}/neoz__peid-rs/userdb.txt", "neoz/peid-rs", 9, "userdb, BobSoft 2023 rev"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/packer.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/protector.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/protection.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/installer.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/compiler.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/file_format.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/joiner.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/overlay.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/horsicq__Detect-It-Easy/peid_rules/PE/sfx_archive.userdb.txt", "horsicq/DIE peid_rules", 8, "MIT"),
    (f"{DEV}/wesinator__PEiD-signature-improved/userdb.ini", "wesinator/PEiD-signature-improved", 7, "cleaned userdb"),
    (f"{DEV}/AidoWedo__PEid-Updated-Userdb/userdb.txt", "AidoWedo/PEid-Updated-Userdb", 6, "SANS update"),
    (f"{DEV}/wolfram77web__app-peid/userdb.txt", "wolfram77web/app-peid", 5, "PEiD v0.95 original"),
    (f"{DEV}/ynadji__peid/userdb.txt", "ynadji/peid", 5, "BobSoft lineage"),
    (f"{DEV}/libcrack__python-peid/data/userdb.txt", "libcrack/python-peid", 4, "SANS jclausing"),
    (f"{DEV}/cylance__PyPackerDetect/deps/peid/signatures_short.txt", "cylance/PyPackerDetect short", 3, "AGPL-3.0"),
    (f"{DEV}/cylance__PyPackerDetect/deps/peid/signatures_long.txt", "cylance/PyPackerDetect long", 2, "AGPL-3.0"),
]
YARA_SRC = "/tmp/katc_rules/rules/Packers/peid.yar"

HEXRE = re.compile(r"^[0-9A-Fa-f?]{2}$")

def canon_tokens(tokens):
    """Sondaki ?? jokerlerini atarak kanonik dizi üret (packing-box trie davranışı)."""
    t = list(tokens)
    while t and t[-1] == "??":
        t.pop()
    return tuple(t)

def parse_userdb(path):
    """Klasik userdb formatını ayrıştır. Bozuk tokenları (J3, V4...) at."""
    out, bad = [], 0
    name, sig, ep_only, sec_start = None, [], None, False
    def flush():
        nonlocal name, sig, ep_only, sec_start
        if name and sig:
            out.append({"name": name.strip(), "sig": sig, "ep": bool(ep_only), "sec": sec_start})
        name, sig, ep_only, sec_start = None, [], None, False
    with open(path, encoding="utf-8", errors="ignore") as f:
        for line in f:
            s = line.strip()
            if s.startswith(";") or not s:
                continue
            if s.startswith("[") and s.endswith("]"):
                flush()
                name = s[1:-1]
                continue
            m = re.match(r"signature\s*=\s*(.*)", s, re.I)
            if m and name is not None:
                toks = [t.upper() for t in re.split(r"\s+", m.group(1).strip()) if t]
                good = all(HEXRE.match(t) for t in toks)
                if not good:
                    # çok satırlı imza olabilir; sonraki satırlar devam eder — kötü tokenı atlayıp devam
                    toks = [t for t in toks if HEXRE.match(t)]
                    bad += 1
                sig.extend(toks)
                continue
            m = re.match(r"ep_only\s*=\s*(\w+)", s, re.I)
            if m and name is not None:
                ep_only = m.group(1).lower() in ("true", "1", "yes")
                continue
            m = re.match(r"section_start_only\s*=\s*(\w+)", s, re.I)
            if m and name is not None:
                sec_start = m.group(1).lower() in ("true", "1", "yes")
                continue
        flush()
    return out, bad

def parse_peid_yar(path):
    """K-atc peid.yar → userdb kayıtları.
    `$a at pe.entry_point` → ep_only=true
    `for any of ($*) : ( $ at pe.entry_point )` → her string ayrı EP imzası (semantik: any-of)
    Diğer koşullar atlanır (istatistiğe yazılır).
    """
    text = open(path, encoding="utf-8", errors="ignore").read()
    rules = re.findall(r"rule\s+([\w:]+)\s*(?::\s*[\w\s]+)?\{(.*?)\n\}", text, re.S)
    recs, skipped, conv_rules = [], 0, 0
    for rname, body in rules:
        strings = re.findall(r"\$(\w+)\s*=\s*\{([^}]*)\}", body)
        cond = ""
        m = re.search(r"condition:\s*(.*?)$", body, re.S)
        if m:
            cond = " ".join(m.group(1).split())
        hexstrs = []
        ok = True
        for sid, hx in strings:
            toks = [t.upper() for t in re.split(r"\s+", hx.strip()) if t]
            if toks and all(HEXRE.match(t) for t in toks):
                hexstrs.append((sid, toks))
            else:
                ok = False
        if not ok or not hexstrs:
            skipped += 1
            continue
        if re.search(r"\$\w+\s+at\s+pe\.entry_point", cond) and len(hexstrs) == 1:
            recs.append({"name": rname.replace("_", " ").strip(), "sig": hexstrs[0][1], "ep": True, "sec": False})
            conv_rules += 1
        elif "for any of ($*)" in cond and "pe.entry_point" in cond:
            for sid, toks in hexstrs:
                recs.append({"name": rname.replace("_", " ").strip(), "sig": toks, "ep": True, "sec": False})
            conv_rules += 1
        else:
            skipped += 1
    return recs, conv_rules, skipped, len(rules)

def main():
    merged = {}   # canonical_sig -> record
    stats = {"sources": [], "total_parsed": 0, "dup_merged": 0, "alias_records": 0}
    fam_counter = collections.Counter()

    def add(rec, src, prio, lic):
        stats["total_parsed"] += 1
        key = canon_tokens(rec["sig"])
        if not key:
            return
        if key in merged:
            e = merged[key]
            if prio > e["prio"]:
                # yüksek öncelikli isim kazanır; eski isim takma ad olarak kalır
                e["aliases"].append(e["name"])
                e["name"], e["prio"], e["source"] = rec["name"], prio, src
            else:
                e["aliases"].append(rec["name"])
            if rec["ep"] and not e["ep"]:
                e["ep"] = True  # EP çapası daha güçlüdür
            stats["dup_merged"] += 1
            return
        merged[key] = {
            "name": rec["name"], "sig": list(key), "ep": rec["ep"], "sec": rec["sec"],
            "source": src, "prio": prio, "license": lic, "aliases": [],
        }

    for path, label, prio, lic in SRC_USERDB:
        if not os.path.exists(path):
            print(f"  !! yok, atlandı: {path}")
            continue
        recs, bad = parse_userdb(path)
        before = len(merged)
        for r in recs:
            add(r, label, prio, lic)
        stats["sources"].append({"label": label, "file": os.path.basename(path), "parsed": len(recs),
                                 "bad_tokens": bad, "new_unique": len(merged) - before, "priority": prio, "license": lic})
        print(f"  {label:42s} ayrıştırılan={len(recs):5d}  yeni-özgün={len(merged)-before:5d}  (kötü token: {bad})")

    if os.path.exists(YARA_SRC):
        recs, conv, skipped, total = parse_peid_yar(YARA_SRC)
        before = len(merged)
        for r in recs:
            add(r, "K-atc/PEiD peid2yara (11 kaynak)", 1, "YARA rules by Jaume Martin (peid2yara)")
        stats["sources"].append({"label": "K-atc/PEiD peid.yar", "parsed": len(recs), "rules_total": total,
                                 "rules_converted": conv, "rules_skipped": skipped, "new_unique": len(merged) - before})
        print(f"  K-atc/PEiD peid.yar (YARA→userdb)     kural={total} çevrilen={conv} atlanan={skipped}  yeni-özgün={len(merged)-before}")

    # Aile istatistiği (kaba aile çıkarımı — C++ tarafında detaylı normalizasyon var)
    FAM = ["vmprotect","upx","aspack","themida","winlicense","enigma","mpress","pecompact","pec2",
           "nspack","petite","fsg","mew","rlpack","upack","obsidium","pelock","telock","armadillo",
           "molebox","neolite","expressor","exe32pack","jdpack","bero","packman","yoda","pespin",
           "starforce","svkp","wwpack","asprotect","asprotect","nsis","installshield","autoit",
           "confuserex","smartassembly","reactor","eazfuscator","agile","babel","crypto"]
    for e in merged.values():
        low = e["name"].lower()
        for f in FAM:
            if f in low:
                fam_counter[f] += 1
                break
        else:
            fam_counter["(diğer)"] += 1

    ep_count = sum(1 for e in merged.values() if e["ep"])
    sec_count = sum(1 for e in merged.values() if e["sec"])
    max_len = max(len(e["sig"]) for e in merged.values())

    # Master dosya yazımı (klasik userdb formatı + ; yorum etiketleri)
    master = os.path.join(OUT_DIR, "peid_master.sig")
    with open(master, "w", encoding="utf-8") as f:
        f.write("; ======================================================================\n")
        f.write("; THANOS Master PEiD Signature Database\n")
        f.write("; Packer Tespit & Analiz kategorisindeki 95 GitHub deposundan birleştirildi\n")
        f.write(f"; Toplam özgün imza: {len(merged)}  (EP-anchored: {ep_count}, tam-dosya: {len(merged)-ep_count-sec_count}, section-start: {sec_count})\n")
        f.write(f"; En uzun imza: {max_len} bayt\n")
        f.write("; Üretim: tools/merge_userdb.py  —  Tarih: 2026-12-07\n")
        f.write("; Biçim: klasik PEiD userdb ([ad] / signature = / ep_only =) — '?' joker bayt\n")
        f.write("; Ek yorum alanları: ; src= (kaynak) — tüm PEiD uyumlu araçlar yok sayar\n")
        f.write("; ----------------------------------------------------------------------\n")
        for s in stats["sources"]:
            f.write(f"; kaynak: {s['label']}  (ayrıştırılan={s.get('parsed',0)}, yeni-özgün={s.get('new_unique',0)})\n")
        f.write("; ======================================================================\n\n")
        order = sorted(merged.values(), key=lambda e: (e["name"].upper()))
        for e in order:
            f.write(f"[{e['name']}]\n")
            f.write(f"; src={e['source']}\n")
            sigline = " ".join(e["sig"])
            f.write(f"signature = {sigline}\n")
            f.write(f"ep_only = {'true' if e['ep'] else 'false'}\n")
            if e["sec"]:
                f.write("section_start_only = true\n")
            f.write("\n")

    stats_final = {
        "total_unique": len(merged),
        "ep_only": ep_count,
        "section_start": sec_count,
        "full_file": len(merged) - ep_count - sec_count,
        "max_sig_len": max_len,
        "dup_merged": stats["dup_merged"],
        "total_parsed": stats["total_parsed"],
        "families": dict(fam_counter.most_common()),
        "sources": stats["sources"],
    }
    with open(os.path.join(OUT_DIR, "master_stats.json"), "w", encoding="utf-8") as f:
        json.dump(stats_final, f, ensure_ascii=False, indent=1)

    print(f"\n=== MASTER DB: {len(merged)} özgün imza ===")
    print(f"  EP-anchored : {ep_count}")
    print(f"  tam-dosya   : {len(merged)-ep_count-sec_count}")
    print(f"  section-str : {sec_count}")
    print(f"  en uzun     : {max_len} bayt")
    print(f"  dedup edilen: {stats['dup_merged']} (toplam ayrıştırılan {stats['total_parsed']})")
    print(f"  boyut       : {os.path.getsize(master)/1024/1024:.2f} MB")
    print(f"  dosya       : {master}")

if __name__ == "__main__":
    main()
