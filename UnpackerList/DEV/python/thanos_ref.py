#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
THANOS Referans Tarayıcı (Python) — thanos_ref.py
=================================================
C++ çekirdeğinin bağımlılıksız Python karşılığı (H + A motorları + mini T motoru).
Derleme yapmadan hızlı kontrol / çapraz doğrulama / betiklerde kullanım için.
Sıfır harici bağımlılık — kendi mini PE ayrıştırıcısını içerir.

Kaynak mantık: PyPackerDetect (5 dedektör), pe-anomaly (9 kural),
Spinel (7.2 eşiği, min 256), entropy-map (chi²/printable).

Kullanım:
    python3 thanos_ref.py <dosya> [<dosya2> ...]
    python3 thanos_ref.py --json <dosya>
"""
import sys, os, json, math, struct

# THANOS+ v2: küçük-harf duyarsız eşleşme + Spinel .vmp+digit kuralı
def _family_for_section(name):
    low = name.lower()
    if len(low) > 4 and low.startswith(".vmp") and low[4].isdigit():
        return "VMProtect"
    for k, v in PACKER_SECTIONS.items():
        if k.startswith("."):
            if low == k or low.startswith(k):
                return v
        else:
            if k in low:
                return v
    return ""

PACKER_SECTIONS = {
    "upx0": "UPX", "upx1": "UPX", "upx2": "UPX", "upx!": "UPX",
    ".aspack": "ASPack", ".adata": "ASPack",
    ".vmp0": "VMProtect", ".vmp1": "VMProtect", ".vmp2": "VMProtect",
    "themida": "Themida", ".themida": "Themida", "winlicen": "WinLicense",
    ".enigma1": "Enigma Protector", ".enigma2": "Enigma Protector",
    ".mpress1": "MPRESS", ".mpress2": "MPRESS", "pec2": "PECompact",
    "pecompact2": "PECompact", ".nsp0": "NSPack", ".nsp1": "NSPack", ".nsp2": "NSPack",
    ".petite": "Petite", "fsg!": "FSG", "mew": "MEW", ".rlpack": "RLPack",
    ".obsidium": "Obsidium", ".sforce3": "StarForce", ".neolite": "NeoLite",
    ".tsuarch": "TSULoader", ".upack": "Upack", "vprotect": "VProtect",
    ".wwpack": "WWPack", ".y0da": "Y0da", ".rmnet": "Ramnit (malware)",
}
WHITELIST = set(""".text .rdata .data .pdata .idata .edata .reloc .rsrc .tls .bss .crt .xdata
.code .didat .debug .itext .ndata .sxdata .text0 .text1 .text2 .text3 .tls$
.didata .impdata .gfids .00cfg .buildid .vsdata .udata .srdata .sbss .shared
""".split())

def entropy(d):
    if not d: return 0.0
    hist = [0]*256
    for b in d: hist[b] += 1
    n = len(d)
    return -sum((c/n)*math.log2(c/n) for c in hist if c)

def section_family(name):
    low = name.lower()
    for k, v in PACKER_SECTIONS.items():
        if low.startswith(k): return v
    return ""

def parse_pe(d):
    info = {"format": "bilinmeyen", "sections": [], "imports": [], "ep": None, "overlay": (False, 0, 0),
            "net": False, "rich": False, "text": False}
    if len(d) < 0x40 or d[:2] != b"MZ":
        if d[:4] == b"\x7fELF": info["format"] = "ELF"
        return info
    lfanew = struct.unpack_from("<I", d, 0x3C)[0]
    if lfanew + 24 > len(d) or d[lfanew:lfanew+4] != b"PE\0\0":
        info["format"] = "MSDOS"
        return info
    machine, nsec = struct.unpack_from("<HH", d, lfanew+4)
    info["format"] = "PE32+" if struct.unpack_from("<H", d, lfanew+24)[0] == 0x20B else "PE32"
    opt = lfanew + 24
    optsize = struct.unpack_from("<H", d, lfanew+20)[0]
    ep_rva = struct.unpack_from("<I", d, opt+16)[0]
    numrva = struct.unpack_from("<I", d, opt+(92 if info["format"]=="PE32" else 108))[0]
    dd = opt + (96 if info["format"]=="PE32" else 112)
    if numrva > 14 and dd+14*8+8 <= len(d):
        info["net"] = struct.unpack_from("<I", d, dd+14*8)[0] != 0
    sect = opt + optsize
    maxend = 0
    for i in range(min(nsec, 96)):
        s = sect + i*40
        if s+40 > len(d): break
        name = d[s:s+8].rstrip(b"\0").decode("latin1", "replace")
        vsize, vaddr, rsize, roff = struct.unpack_from("<IIII", d, s+8)
        chars = struct.unpack_from("<I", d, s+36)[0]
        if rsize and roff+rsize <= len(d): maxend = max(maxend, roff+rsize)
        info["sections"].append({"name": name, "vaddr": vaddr, "vsize": vsize,
                                 "rawoff": roff, "rawsize": rsize, "chars": chars,
                                 "exec": bool(chars & 0x20000000), "write": bool(chars & 0x80000000)})
        if name == ".text": info["text"] = True
    # EP bölümü
    for i, s in enumerate(info["sections"]):
        if s["vaddr"] <= ep_rva < s["vaddr"] + max(s["vsize"], s["rawsize"]):
            info["ep"] = i
            if s["rawsize"]:
                info["ep_off"] = s["rawoff"] + (ep_rva - s["vaddr"])
            break
    if maxend and len(d) > maxend:
        info["overlay"] = (True, maxend, len(d)-maxend)
    # Rich
    info["rich"] = b"Rich" in d[:lfanew] and b"DanS" not in d[:0x40]
    # import sayımı (kaba)
    try:
        if numrva >= 2:
            imp_rva = struct.unpack_from("<I", d, dd+8)[0]
            for s in info["sections"]:
                if s["vaddr"] <= imp_rva < s["vaddr"]+s["vsize"] and s["rawsize"]:
                    off = s["rawoff"] + (imp_rva - s["vaddr"])
                    for e in range(256):
                        if off+e*20+20 > len(d): break
                        name_rva, _, thunk = struct.unpack_from("<II", d, off+e*20+12)
                        if not name_rva and not thunk: break
                        cnt = 0
                        for s2 in info["sections"]:
                            if s2["vaddr"] <= thunk < s2["vaddr"]+s2["vsize"] and s2["rawsize"]:
                                toff = s2["rawoff"] + (thunk - s2["vaddr"])
                                for k in range(512):
                                    v = struct.unpack_from("<Q" if info["format"]=="PE32+" else "<I", d, toff+k*(8 if info["format"]=="PE32+" else 4))[0]
                                    if not v: break
                                    cnt += 1
                        if cnt: info["imports"].append(cnt)
                    break
    except Exception:
        pass
    return info

def scan(path):
    d = open(path, "rb").read()
    r = {"file": os.path.basename(path), "size": len(d), "findings": [], "family": "", "verdict": "CLEAN", "score": 0}
    pe = parse_pe(d)
    r["format"] = pe["format"]
    H = entropy(d[:min(len(d), 64*1024*1024)])
    r["entropy"] = round(H, 3)
    score = 0
    def add(t, sev, fam=""):
        r["findings"].append({"title": t, "sev": sev, "family": fam})
        return {"info": 0, "low": 4, "medium": 10, "high": 20, "critical": 30}[sev]
    if pe["format"].startswith("PE"):
        fam = ""
        for s in pe["sections"]:
            sf = section_family(s["name"])
            if sf:
                score += add(f"bilinen packer bölümü: {s['name']}", "high", sf); fam = fam or sf
            if s["exec"] and s["write"] and s["rawsize"]:
                score += add(f"RWX bölüm: {s['name']}", "high")
            if s["rawsize"] == 0 and s["vsize"] > 0:
                score += add(f"sanal bölüm: {s['name']}", "high")
            if s["rawsize"] and s["vsize"] > s["rawsize"]*5 and s["vsize"] > 0x100000:
                score += add(f"vsize>>raw: {s['name']}", "medium")
        # bölüm entropileri
        for s in pe["sections"]:
            if not s["rawsize"] or "rsrc" in s["name"].lower(): continue
            meas = min(s["rawsize"], s["vsize"] or s["rawsize"], 8*1024*1024)
            if meas < 256 or s["rawoff"]+meas > len(d): continue
            e = entropy(d[s["rawoff"]:s["rawoff"]+meas])
            if e >= 7.2 and s["exec"]:
                score += add(f"yüksek entropi kod bölümü: {s['name']} H={e:.2f}", "high" if e >= 7.4 else "medium")
        nimp = sum(pe["imports"])
        if not pe["net"]:
            if nimp <= 10: score += add(f"az import ({nimp})", "medium" if nimp else "high")
        if pe["ep"] is None:
            score += add("orphan entry point", "critical")
        elif section_family(pe["sections"][pe["ep"]]["name"]):
            score += add("EP packer bölümünde", "high")
        if not pe["text"] and not pe["net"]:
            score += add(".text yok", "medium")
        ov = pe["overlay"]
        if ov[0] and (ov[2] > 1024*1024 or ov[2] > len(d)*0.2):
            score += add(f"overlay {ov[2]} bayt", "medium")
        if fam: r["family"] = fam
    elif d[:4] == b"\x7fELF":
        r["format"] = "ELF"
        if b"UPX!" in d[:4096]:
            score += add("ELF içinde UPX! imzası", "high", "UPX"); r["family"] = "UPX"
        if H >= 7.2: score += add(f"yüksek entropi H={H:.2f}", "medium")
    else:
        if H >= 7.2 and len(d) >= 4096:
            score += add(f"bilinmeyen biçim + yüksek entropi H={H:.2f}", "medium")
    r["score"] = min(100, score)
    r["verdict"] = "PACKED" if score >= 45 or any(f["sev"] in ("high","critical") and f["family"] for f in r["findings"]) \
                   else "SUSPICIOUS" if score >= 20 else "CLEAN"
    return r

if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    asjson = "--json" in sys.argv
    if not args:
        print(__doc__); sys.exit(1)
    for p in args:
        try:
            r = scan(p)
        except Exception as e:
            print(f"HATA {p}: {e}", file=sys.stderr); continue
        if asjson:
            print(json.dumps(r, ensure_ascii=False))
        else:
            vcol = {"PACKED": "\033[31m", "SUSPICIOUS": "\033[33m", "CLEAN": "\033[32m"}.get(r["verdict"], "")
            print(f"{vcol}{r['verdict']}\033[0m  {r['family'] or '-':24s} {r['format']:6s} H={r['entropy']:.2f}  {r['file']}")
            for f in r["findings"]:
                print(f"    [{f['sev']:6s}] {f['title']}" + (f"  [{f['family']}]" if f["family"] else ""))
