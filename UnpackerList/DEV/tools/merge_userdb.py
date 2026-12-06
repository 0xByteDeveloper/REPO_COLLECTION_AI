#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
THANOS+ — merge_userdb.py v2
============================
Kategori 12 'Packer Tespit & Analiz' (95 depo) içindeki TÜM PEiD imza veritabanlarını
tek bir master dosyada birleştirir. v2 yenilikleri:

  * Yarım-bayt (nibble) joker desteği: '?X' ve 'X?' tokenleri KORUNUR
    (PackiD/DIE/flaxa uyumlu — v1'de bunlar sessizce atılıyordu = bug)
  * Yeni kaynaklar (v1'de hiç alınmamış):
      11. mesaleh/PackiD               userdb.txt   (4.319 imza — özgün soy)
      12. tavris/Python-PEiD           UserDB.TXT   (1.832 imza — Neil/BobSoft)
      13. tavris/Python-PEiD           userdb.txt   (3.592 imza — SANS hattı)
      14. fatrolls/UpxPackerDetector   UPXSignatures.h (35 UPX stub EP imzası — ARTeam)
      15. DIE .sg compareEP çıkarımı   die_ep_sigs.txt (DIE db/PE+db/ELF, 4 fork birleşimi)
  * FP kara listesi: FFRI değerlendirmesinde yanlış-pozitif ürettiği KANITLANMIŞ
    imzalar (yodas_Protector_v1033*) çıkarılır.
  * ELF imzaları '; format = elf' etiketiyle işaretlenir (motor yalnız ELF'de arar)

Çıktılar:
  signatures/peid_master.sig   — birleşik, dedup, kaynak-etiketli master DB
  signatures/master_stats.json — istatistikler
"""
import os, re, sys, json, collections

DEV = "/home/z/my-project/scripts/devrepos"
THANOS = "/home/z/my-project/scripts/thanos_build"
OUT_DIR = os.path.join(THANOS, "signatures")
os.makedirs(OUT_DIR, exist_ok=True)

SRC_USERDB = [
    (f"{DEV}/packing-box__peid/src/peid/db/userdb.txt", "packing-box/peid", 10, "GPL-3.0 (BobSoft/PEiDTab/ExeinfoPe/PEV)"),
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
    # ---- v2: v1'de hiç alınmamış kaynaklar ----
    (f"{DEV}/mesaleh__PackiD/userdb.txt", "mesaleh/PackiD", 4, "özgün PackiD DB (4.319)"),
    (f"{DEV}/tavris__Python-PEiD/data/UserDB.TXT", "tavris/Python-PEiD UserDB", 5, "Neil HippieKiller/BobSoft"),
    (f"{DEV}/tavris__Python-PEiD/data/userdb.txt", "tavris/Python-PEiD userdb", 4, "SANS hattı"),
]
DIE_EP_SRC = os.path.join(OUT_DIR, "die_ep_sigs.txt")
FATROLLS_SRC = f"{DEV}/fatrolls__UpxPackerDetector/UPXSignatures.h"
YARA_SRC = "/tmp/katc_rules/rules/Packers/peid.yar"

# FFRI/PackerDetectionToolEvaluation kanıtıyla FP üreten imzalar (kara liste)
FP_BLACKLIST = [
    re.compile(r"yodas_Protector_v1033", re.I),  # 6+ ailede ateşlenir (FFRI PackingData)
]

# v2 token regex: tam bayt (XX), tam joker (??), yarım joker (?X / X?)
HEXRE = re.compile(r"^[0-9A-Fa-f?]{2}$")
NIBBLE = re.compile(r"^[0-9A-F]\?|\?[0-9A-F]$")

def canon_tokens(tokens):
    t = list(tokens)
    while t and t[-1] == "??":
        t.pop()
    return tuple(t)

def is_blacklisted(name):
    return any(rx.search(name) for rx in FP_BLACKLIST)

def parse_userdb(path):
    out, bad = [], 0
    name, sig, ep_only, sec_start, fmt = None, [], None, False, "pe"
    def flush():
        nonlocal name, sig, ep_only, sec_start, fmt
        if name and sig:
            out.append({"name": name.strip(), "sig": sig, "ep": bool(ep_only),
                        "sec": sec_start, "fmt": fmt})
        name, sig, ep_only, sec_start, fmt = None, [], None, False, "pe"
    with open(path, encoding="utf-8", errors="ignore") as f:
        for line in f:
            s = line.strip()
            if s.startswith(";"):
                m = re.match(r";\s*format\s*=\s*(\w+)", s)
                if m: fmt = m.group(1).lower()
                continue
            if not s:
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
                    # v2: geçersiz tokeni ATMA — satırı at (v1 bayt kaydırıyordu!)
                    bad += 1
                    sig = []
                    continue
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

def parse_fatrolls(path):
    """UPXSignatures.h: çiftler halinde "hex" ardından "[name]"."""
    out = []
    txt = open(path, encoding="utf-8", errors="ignore").read()
    items = re.findall(r'"([^"]*)"', txt)
    for i in range(0, len(items) - 1, 2):
        hx, nm = items[i].strip(), items[i+1].strip()
        if not hx or not nm.startswith("["):
            continue
        # sürekli hex → 2'li tokenlere böl
        hx = hx.replace(" ", "")
        if len(hx) % 2 or not re.match(r"^[0-9A-Fa-f?]+$", hx):
            continue
        toks = [hx[k:k+2].upper() for k in range(0, len(hx), 2)]
        name = nm.strip("[]")
        out.append({"name": f"UPX stub {name} (ARTeam)", "sig": toks, "ep": True, "sec": False, "fmt": "pe"})
    return out

def parse_peid_yar(path):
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
            recs.append({"name": rname.replace("_", " ").strip(), "sig": hexstrs[0][1], "ep": True, "sec": False, "fmt": "pe"})
            conv_rules += 1
        elif "for any of ($*)" in cond and "pe.entry_point" in cond:
            for sid, toks in hexstrs:
                recs.append({"name": rname.replace("_", " ").strip(), "sig": toks, "ep": True, "sec": False, "fmt": "pe"})
            conv_rules += 1
        else:
            skipped += 1
    return recs, conv_rules, skipped, len(rules)

def main():
    merged = {}
    stats = {"sources": [], "total_parsed": 0, "dup_merged": 0, "fp_blacklisted": 0,
             "nibble_kept": 0}
    fam_counter = collections.Counter()

    def add(rec, src, prio, lic):
        if is_blacklisted(rec["name"]):
            stats["fp_blacklisted"] += 1
            return
        stats["total_parsed"] += 1
        key = (canon_tokens(rec["sig"]), rec.get("fmt", "pe"))
        if not key[0]:
            return
        if any(NIBBLE.match(t) for t in key[0]):
            stats["nibble_kept"] += 1
        if key in merged:
            e = merged[key]
            if prio > e["prio"]:
                e["aliases"].append(e["name"])
                e["name"], e["prio"], e["source"] = rec["name"], prio, src
            else:
                e["aliases"].append(rec["name"])
            if rec["ep"] and not e["ep"]:
                e["ep"] = True
            if rec["sec"] and not e["sec"]:
                e["sec"] = True
            stats["dup_merged"] += 1
            return
        merged[key] = {
            "name": rec["name"], "sig": list(key[0]), "ep": rec["ep"], "sec": rec["sec"],
            "fmt": rec.get("fmt", "pe"), "source": src, "prio": prio,
            "license": lic, "aliases": [],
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
                                 "bad_blocks": bad, "new_unique": len(merged) - before, "priority": prio, "license": lic})
        print(f"  {label:42s} ayrıştırılan={len(recs):5d}  yeni-özgün={len(merged)-before:5d}")

    # fatrolls UPX stub'ları
    if os.path.exists(FATROLLS_SRC):
        recs = parse_fatrolls(FATROLLS_SRC)
        before = len(merged)
        for r in recs:
            add(r, "fatrolls/UpxPackerDetector (ARTeam)", 6, "UPX stub EP imzaları")
        stats["sources"].append({"label": "fatrolls/UpxPackerDetector", "parsed": len(recs), "new_unique": len(merged) - before})
        print(f"  {'fatrolls/UpxPackerDetector (ARTeam)':42s} ayrıştırılan={len(recs):5d}  yeni-özgün={len(merged)-before:5d}")

    # DIE .sg EP desenleri
    if os.path.exists(DIE_EP_SRC):
        recs, _ = parse_userdb(DIE_EP_SRC)
        before = len(merged)
        for r in recs:
            add(r, "DIE .sg compareEP (4 fork)", 7, "MIT — horsicq/0netdbg/JNACHO2001/sunzu94")
        stats["sources"].append({"label": "DIE .sg compareEP çıkarımı", "parsed": len(recs), "new_unique": len(merged) - before})
        print(f"  {'DIE .sg compareEP (4 fork)':42s} ayrıştırılan={len(recs):5d}  yeni-özgün={len(merged)-before:5d}")

    if os.path.exists(YARA_SRC):
        recs, conv, skipped, total = parse_peid_yar(YARA_SRC)
        before = len(merged)
        for r in recs:
            add(r, "K-atc/PEiD peid2yara (11 kaynak)", 1, "YARA rules by Jaume Martin")
        stats["sources"].append({"label": "K-atc/PEiD peid.yar", "parsed": len(recs), "rules_total": total,
                                 "rules_converted": conv, "rules_skipped": skipped, "new_unique": len(merged) - before})
        print(f"  K-atc/PEiD peid.yar kural={total} çevrilen={conv} yeni-özgün={len(merged)-before}")

    FAM = ["vmprotect","upx","aspack","themida","winlicense","enigma","mpress","pecompact","pec2",
           "nspack","petite","fsg","mew","rlpack","upack","obsidium","pelock","telock","armadillo",
           "molebox","neolite","expressor","exe32pack","jdpack","bero","packman","yoda","pespin",
           "starforce","svkp","wwpack","asprotect","nsis","installshield","autoit",
           "confuserex","smartassembly","reactor","eazfuscator","agile","babel","crypto","execryptor",
           "asprotect","safedisc","securom","acprotect","zprotect"]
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
    elf_count = sum(1 for e in merged.values() if e["fmt"] == "elf")
    max_len = max(len(e["sig"]) for e in merged.values())

    master = os.path.join(OUT_DIR, "peid_master.sig")
    with open(master, "w", encoding="utf-8") as f:
        f.write("; ======================================================================\n")
        f.write("; THANOS+ Master PEiD Signature Database v2\n")
        f.write("; Packer Tespit & Analiz kategorisindeki 95 GitHub deposundan birleştirildi\n")
        f.write(f"; Toplam özgün imza: {len(merged)}  (EP: {ep_count}, tam-dosya: {len(merged)-ep_count-sec_count}, bölüm-başı: {sec_count}, ELF: {elf_count})\n")
        f.write(f"; En uzun imza: {max_len} bayt · Yarım-bayt jokerli imza: {stats['nibble_kept']}\n")
        f.write("; Üretim: tools/merge_userdb.py v2 — 2026-12-07\n")
        f.write("; Biçim: klasik PEiD userdb + '?X'/'X?' yarım-bayt joker (PackiD/DIE uyumlu)\n")
        f.write("; FP kara listesi: FFRI kanıtlı imzalar çıkarıldı (yodas_Protector_v1033)\n")
        f.write("; ----------------------------------------------------------------------\n")
        for s in stats["sources"]:
            f.write(f"; kaynak: {s['label']}  (ayrıştırılan={s.get('parsed',0)}, yeni-özgün={s.get('new_unique',0)})\n")
        f.write("; ======================================================================\n\n")
        order = sorted(merged.values(), key=lambda e: (e["name"].upper()))
        for e in order:
            f.write(f"[{e['name']}]\n")
            f.write(f"; src={e['source']}\n")
            f.write("signature = " + " ".join(e["sig"]) + "\n")
            f.write(f"ep_only = {'true' if e['ep'] else 'false'}\n")
            if e["sec"]:
                f.write("section_start_only = true\n")
            if e["fmt"] != "pe":
                f.write(f"; format = {e['fmt']}\n")
            f.write("\n")

    stats_final = {
        "version": 2,
        "total_unique": len(merged),
        "ep_only": ep_count,
        "section_start": sec_count,
        "full_file": len(merged) - ep_count - sec_count,
        "elf_sigs": elf_count,
        "max_sig_len": max_len,
        "dup_merged": stats["dup_merged"],
        "total_parsed": stats["total_parsed"],
        "fp_blacklisted": stats["fp_blacklisted"],
        "nibble_wildcard_sigs": stats["nibble_kept"],
        "families": dict(fam_counter.most_common()),
        "sources": stats["sources"],
    }
    with open(os.path.join(OUT_DIR, "master_stats.json"), "w", encoding="utf-8") as f:
        json.dump(stats_final, f, ensure_ascii=False, indent=1)

    print(f"\n=== MASTER DB v2: {len(merged)} özgün imza ===")
    print(f"  EP-anchored : {ep_count}")
    print(f"  tam-dosya   : {len(merged)-ep_count-sec_count}")
    print(f"  bölüm-başı  : {sec_count}")
    print(f"  ELF imzası  : {elf_count}")
    print(f"  en uzun     : {max_len} bayt")
    print(f"  yarım-joker : {stats['nibble_kept']} imza (v1'de bozuluyordu — artık korunur)")
    print(f"  FP kara liste: {stats['fp_blacklisted']} kayıt çıkarıldı")
    print(f"  dedup       : {stats['dup_merged']} (toplam ayrıştırılan {stats['total_parsed']})")
    print(f"  boyut       : {os.path.getsize(master)/1024/1024:.2f} MB")

if __name__ == "__main__":
    main()
