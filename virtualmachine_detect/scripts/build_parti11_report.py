#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_parti11_report.py — parti11_report.md üretir (download/ altına).
Parti 11 (repo 20001-22000) segment istatistikleri + D10 turu derin işi
(rampatch v2: SMBIOS T1 + kovan dizeleri; guestfix v2: SSN çözümü + kayıt-yama kabuğu disasm kanıtı).
Kullanım: python3 build_parti10_report.py [--final]
"""
import argparse
import json
import os
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
FIND = os.path.join(HERE, "data", "parti1_findings.jsonl")
STATUS_F = os.path.join(HERE, "data", "parti1_status.json")
OUT = os.path.join(HERE, "..", "download", "parti11_report.md")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

D10_WORK = """### D10 turu (bu oturumun 2. derin iş dalgası) — Mod 4 derinleştirme

**rampatch v2:** SMBIOS Type 1 GERÇEK alan yaması (_DMI_ EPS çözümleme + yapı yürüyüşü +
dize tablosu + eş-uzunluk boşluk-dolgulu yazım: üretici/ürün/seri; geri-okuma doğrulaması)
+ kovan UTF-16 dize yaması (RAM-geneli VMware/innotek/VirtualBox dizeleri konak
değerleriyle — volatile-hive kanalı, açılış-sonrası görev).

**guestfix v2:** vekilde ntdll export çözümü + Nt* SSN taraması (ssn komutu; NtSetValueKey/
NtCreateKey/NtCreateFile/NtQuerySystemInformation... 8 fonksiyon) + **kayıt-yama KABUĞU**
(NtOpenKey→NtSetValueKey REG_SZ→NtClose): konum-izleyici iki-geçişli inşa, RIP-göreli gömülü
UTF-16 veri, yığın paritesi korunur, SSN'ler canlı çözülür. **objdump disasm kanıtı**: kabuk
tam geçerli x64 (jl→epilogue; lea 0xC8/0x130/0x158 hedefleri; imm 0x14 doğru). 28/28 test.

**CI Azure (run 40-43) YEŞİL.** İmza tabloları otomatik büyüyor (parti beslemesi)."""

PREV = """### Önceki partiler (aynı zincirde)

P3: 607 · P4: 137 · P5: 874 · P6: 780 · P7: 941 · P8: 328 · P9: 970 bulgulu — kümülatif
6217 (P9 sonunda). İmza tablosu büyümesi P10'da: registry 80+, files 65+, disk 83+,
mac 22+, wmi 44+ (besleme otomatik her partide)."""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--final", action="store_true")
    args = ap.parse_args()

    finds = []
    with open(FIND) as f:
        for line in f:
            try:
                finds.append(json.loads(line))
            except Exception:
                pass
    # Kesin dilimleme: done.txt işleniş sırası — Parti 10 = 18001..20000.
    done_list = [l.strip() for l in open(os.path.join(HERE, "data", "parti1_done.txt")) if l.strip()]
    pos = {r: i + 1 for i, r in enumerate(done_list)}
    by_repo = {}
    for d in finds:
        by_repo[d.get("repo", "?")] = d          # son kayıt kazanır (tekrarlar)
    seg = [d for r, d in by_repo.items() if 20000 < pos.get(r, 0) <= 22000]

    st = {}
    try:
        st = json.load(open(STATUS_F))
    except Exception:
        pass

    fam_count = Counter()
    rich = []
    for d in seg:
        fams = d.get("families", {})
        if isinstance(fams, dict) and fams:
            for fam in fams:
                fam_count[fam] += 1
            if len(fams) >= 5:
                rich.append((d.get("repo"), len(fams), sorted(fams.keys())))

    done_total = st.get("done_total", 0)
    seg_with = [d for d in seg if d.get("families")]
    hits = len(seg_with)
    n_fam = len(fam_count)
    top_fam = fam_count.most_common(8)

    out = []
    out.append("# Parti 11 Raporu (repo 20001-22000) — Zincir Devam")
    out.append("")
    out.append(f"> Durum: {'FINAL' if args.final else 'ARA'} — işlenen toplam {done_total}/60.676, "
               f"Parti-11 dilim bulgulu repo {hits}")
    out.append("")
    out.append("## Segment istatistikleri")
    out.append("")
    out.append("| Ölçüm | Değer |")
    out.append("| --- | --- |")
    out.append(f"| İşlenen toplam (havuz) | {done_total} / 60.676 |")
    out.append(f"| Parti-11 dilim işlenen | {len(seg)} |")
    out.append(f"| Parti-11 bulgulu repo | {hits} |")
    out.append(f"| Aile kapsamı (bulgulu) | {n_fam} |")
    out.append(f"| Korunan kaynak | {st.get('kept_bytes', 0)/1e6:.1f} MB (%80 disk kuralı) |")
    out.append(f"| Son repo | {st.get('last_repo', '?')} |")
    out.append("")
    out.append("### Aile dağılımı (aile → bulgulu repo sayısı)")
    out.append("")
    out.append("| Aile | Bulgulu repo |")
    out.append("| --- | --- |")
    for k, v in top_fam:
        out.append(f"| {k} | {v} |")
    out.append("")
    out.append("### En zengin repolar (≥5 aile)")
    out.append("")
    out.append("| Repo | Aile sayısı |")
    out.append("| --- | --- |")
    for r in rich[:15]:
        out.append(f"| {r[0]} | {r[1]} |")
    out.append("")
    out.append(PREV)
    out.append("")
    out.append(D10_WORK)
    out.append("")
    out.append("""### Zincir (9-parti emri sürüyor — bu oturum: 10'dan itibaren zincir)

Parti 10 bitti → Parti 11 otomatik (hedef 22000) → 60.676'ya dek parti_loop.sh +
push_loop.sh (~10 dk'da bir PROGRESS.md + push) arka planda.
""")
    out.append("""### D10 kuyruğu (sıradaki derin işler)

1. guestfix v2: gerçek Nt* syscall kabukları (ntdll export'larından SSN çözümü +
   NtSetValueKey/NtCreateKey kalıcı kayıt düzeltmeleri).
2. livestep Faz 3+ : PDBX/PDBless motorlarının engine yanına taşınması (gerçek
   sembol çözümü — export+çağrı-hedef üstüne).
3. rampatch v2: SMBIOS System Information tablosunda gerçek seri/UUID yazımı +
   regf hive CM_KEY_NODE değer düzeltmeleri (konuk-registry katman 2/3 karışımı).
""")

    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    print(f"[parti11_report] yazıldı: {OUT} ({'FINAL' if args.final else 'ARA'})")
    print(f"  bulgulu: {hits}, aile: {n_fam}, zengin: {len(rich)}")


if __name__ == "__main__":
    main()
