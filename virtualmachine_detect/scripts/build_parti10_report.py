#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_parti10_report.py — parti10_report.md üretir (download/ altına).
Parti 10 (repo 18001-20000) segment istatistikleri + D9 turu derin işi
(MOD 4 VM_REALPC_controlmanager D5-1..6 + livestep Faz 3 sembol katmanı).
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
OUT = os.path.join(HERE, "..", "download", "parti10_report.md")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

D9_WORK = """### D9 turu (bu oturumun derin işi) — MOD 4 KURULDU + FAZ 3 SEMBOLLER

**MOD 4 VM_REALPC_controlmanager (D5-1..6)** — `DEV/src/mod4/` + `vmd_realpc` CLI:
- Katman 1 (.vmx): idempotent plan + .vmdbackup geri alma + denetim (Linux test kapsamı);
- Katman 2 (RAM): vmxgate zinciri (SeDebug→vmx bul→.vmem eşleme PCI deliğiyle→RPM/WPM
  + dosya modu→4-düzey yürüyüş→Virt R/W) + _DMI_/KSD(PML4[495])/ACPI çapaları,
  tarama-yama-doğrula;
- Katman 3 (vekil): EPROCESS imza→vmtoolsd DTB→.text mağara (PTE Exec/RW)→KTRAP_FRAME
  (CS=0x33/SS=0x2B/syscall 0F05@rip-2)→RIP 8-bayt ATOMİK yazım→marker 0x600DCAFE;
- x1 paneli (vmrun list+vmls+.vmx; ▶/⏸/⏵/⏻g/⏻h/⟳/⏲/⏲; 50sn sınırı);
- D5-2 konuk-içi ölçüm: vmrun -gu/-gp runProgramInGuest + VM-deseni taraması;
- D5-5 skor paneli: GECTI/KALDI + TUM METRIKLER GECTI; D5-6 sertleştirme (rollback/audit).

**LIVESTEP FAZ 3 (sembol katmanı):** funcs (pdbless E8/E9 çağrı-hedef taraması — gerçek
ControlManagerCMD.exe'de 579 fonksiyon; refs=güven skoru), sym (name+off), bt (koşu-sonrası
yığın dönüş adresleri sembollerle — pe/04_stacktest.exe kanıtı), apilog (çağıran sembolleri).

**CI KANITLARI (Azure Windows, run 35+36 YEŞİL):** "MOD 4 KANIT: katman-1 motoru canli
(idempotent + skor paneli)" + wall2 + 2.1 inject provası + PowerShell varyantı hepsi geçti.
Motor 20/20 test + selftest 7/7. MSVC dersleri: SE_DEBUG_NAME geniş-dize, e_lfanew kapsam
sızması (Linux TU boş derlendiği için CI'da ortaya çıktı), shell32, göreli selftest yolu."""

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
    seg = [d for r, d in by_repo.items() if 18000 < pos.get(r, 0) <= 20000]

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
    out.append("# Parti 10 Raporu (repo 18001-20000) — Zincir Devam")
    out.append("")
    out.append(f"> Durum: {'FINAL' if args.final else 'ARA'} — işlenen toplam {done_total}/60.676, "
               f"Parti-10 dilim bulgulu repo {hits}")
    out.append("")
    out.append("## Segment istatistikleri")
    out.append("")
    out.append("| Ölçüm | Değer |")
    out.append("| --- | --- |")
    out.append(f"| İşlenen toplam (havuz) | {done_total} / 60.676 |")
    out.append(f"| Parti-10 dilim işlenen | {len(seg)} |")
    out.append(f"| Parti-10 bulgulu repo | {hits} |")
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
    out.append(D9_WORK)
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
    print(f"[parti10_report] yazıldı: {OUT} ({'FINAL' if args.final else 'ARA'})")
    print(f"  bulgulu: {hits}, aile: {n_fam}, zengin: {len(rich)}")


if __name__ == "__main__":
    main()
