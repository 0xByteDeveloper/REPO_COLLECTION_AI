#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_parti4_report.py — parti4_report.md üretir (download/ altına).
Parti 4 (repo 6001-8000) segment istatistikleri + D4 turu (Mod 3/4 kaynak analizi
+ LIVESTEP/VM_REALPC tasarım brifleri). Kullanım: python3 build_parti4_report.py [--final]
"""
import argparse
import json
import os
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
FIND = os.path.join(HERE, "data", "parti1_findings.jsonl")
STATUS_F = os.path.join(HERE, "data", "parti1_status.json")
OUT = os.path.join(HERE, "..", "download", "parti4_report.md")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

D4_WORK = """### D4 — Mod 3/4 kaynak analizi + tasarım brifleri (bu oturum)

- **Mod 3 (kırıcı):** MVP_GOD_SSS_TIER_SIMULATOR_UI (98 MB) çözümlendi — engine/
  (mapper+sim K0-K10+emulate Unicorn) UI'den TAMAMEN bağımsız; engine/main.cpp'te hazır
  ama derlenmeyen konsol CLI keşfedildi. i4MConsoleLoader (PEManualMapper+InstanceManager)
  REPL+edit-undo desenleri çıkarıldı. → `mod3_livestep_brief.md` (D5: map→mem→edit→run REPL).
- **Mod 4 (VM_REALPC):** CMx1x2_v3.25_PRO çözümlendi — vmxgate3.cpp (agentless .vmem
  okuma/YAZMA, KTRAP taraması, vekil C2 = konukta Nt* çağrısı) + ControlManagerUI (x1/x2/x3,
  vmrun güç kontrolü) + BENIOKU v318-325 dersleri → 3 katmanlı plan (.vmx ayar → RAM yaması →
  vekil kalıcı) → `mod4_vmrealpc_brief.md`.
"""

CI_PROOF = """### Windows CI (Azure koşucu = gerçek VM) — D3 kanıtları

- `vmd_scan --wall2`: rapor basılır → DUVAR sessiz çıkış 0 ("VM kararı alındı ve
  yaptırım sessizce uygulandı") — erişilemez duvarın Azure VM'de kanıtı.
- `vmd_guard.dll` inject provası (PowerShell LoadLibrary = konak süreç): DllMain
  artık hafif (loader-lock kuralı), ilk `VMD_GateIsDown()` çağrısında ertelenmiş
  karar koşar → kapı = 1 (VM), `VMD_Check` = 2 (VIRTUAL_MACHINE), süreç yaşar.
"""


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
    # Kesin dilimleme: done.txt işleniş SIRASI (1..2000 Parti 1, 2001..4000 Parti 2,
    # 4001..6000 Parti 3). Bulgular tekrar içerebilir (çifte-koşu geçmişi) — en son
    # kayıt tutulur; repo → done konumu eşlemesiyle Parti-3 dilimi seçilir.
    done_list = [l.strip() for l in open(os.path.join(HERE, "data", "parti1_done.txt")) if l.strip()]
    pos = {r: i + 1 for i, r in enumerate(done_list)}
    by_repo = {}
    for d in finds:
        by_repo[d.get("repo", "?")] = d          # son kayıt kazanır (tekrarlar)
    seg = [d for r, d in by_repo.items() if pos.get(r, 0) > 6000]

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
    out.append("# Parti 4 Raporu (repo 6001-8000) + D4 Turu")
    out.append("")
    out.append(f"> Durum: {'FINAL' if args.final else 'ARA'} — işlenen toplam {done_total}/60.676, "
               f"Parti-4 dilim bulgulu repo {hits} (ara okuma)")
    out.append("")
    out.append("## Segment istatistikleri")
    out.append("")
    out.append("| Ölçüm | Değer |")
    out.append("| --- | --- |")
    out.append(f"| İşlenen toplam (havuz) | {done_total} / 60.676 |")
    out.append(f"| Parti-4 dilim işlenen | {len(seg)} |")
    out.append(f"| Parti-4 bulgulu repo | {hits} |")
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
    out.append(D4_WORK)
    out.append("""### CI durumu (D3 sonrası): tüm adımlar YEŞİL
MSVC derleme + test + vmd_scan + DUVAR v2 wall2 kanıtı + vmd_guard.dll NATİF konak inject
provası + PowerShell/.NET konak varyantı — hepsi geçer (Azure koşucuda).
""")
    out.append("""### Zincir (tek oturumda 4+ part emri sürüyor)

Parti 3 bitti → Parti 4 bu rapor → Parti 5-6 zincirde. PROGRESS.md kümülatif bulgu
sayar artık; push_loop ~10 dk'da bir iter.
""")
    out.append("""### D5 kuyruğu

1. Parti 5-6+ zinciri (otomatik, 60.676'ya dek).
2. Mod 3: mod3_livestep/ uygulaması (Faz 1: map/görüntüle → Faz 2: koş/edit → Faz 3: tam process).
3. Mod 4: VMRealPC.cpp 3 katman (D5-1..D5-6 planı brifte).
""")

    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    print(f"[parti3_report] yazıldı: {OUT} ({'FINAL' if args.final else 'ARA'})")
    print(f"  bulgulu: {hits}, aile: {n_fam}, zengin: {len(rich)}")


if __name__ == "__main__":
    main()
