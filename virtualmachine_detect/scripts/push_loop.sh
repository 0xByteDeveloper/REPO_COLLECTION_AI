#!/bin/bash
# push_loop.sh — 10 DAKİKADA BİR GitHub push + durum dosyası (kullanıcı emri).
# PROGRESS.md'yi parti durumundan üretir, sync_push.sh ile repoya iter.
set -u
SCR=/home/z/my-project/scripts
REPO=/home/z/my-project/repo/REPO_COLLECTION_AI
LOG="$SCR/push_loop.log"

cd "$SCR"
echo "[push_loop] başladı: $(date)" >> "$LOG"

while true; do
    python3 - >> "$LOG" 2>&1 <<'PYEOF'
import json, time, os, datetime

SCR = "/home/z/my-project/scripts"
PROG = os.path.join("/home/z/my-project/repo/REPO_COLLECTION_AI",
                    "virtualmachine_detect", "PROGRESS.md")

try:
    st = json.load(open(os.path.join(SCR, "data", "parti1_status.json")))
except Exception:
    st = {}
done = st.get("done_total", 0)
sel = st.get("selected", 0)
errs = st.get("errors", 0)
last = st.get("last_repo", "?")
ts = st.get("ts", 0)

# Kümülatif sayımlar (parti-başı sıfırlanan status sayaçları yerine): bulgulu repo
# sayısı findings.jsonl'den (dedup), korunan bayt parti_files ağacından ölçülür.
hits = 0
try:
    seen = set()
    with open(os.path.join(SCR, "data", "parti1_findings.jsonl")) as f:
        for line in f:
            try:
                d = json.loads(line)
                if d.get("families") and d.get("repo") not in seen:
                    seen.add(d["repo"])
                    hits += 1
            except Exception:
                pass
except Exception:
    pass

kept = 0
try:
    import os.path as _p
    for _root, _dirs, _files in os.walk(os.path.join(SCR, "data", "parti1_files")):
        for _fn in _files:
            try:
                kept += _p.getsize(_p.join(_root, _fn))
            except Exception:
                pass
except Exception:
    pass

# DEV metrik sayısı (canlı derlemeden)
try:
    import subprocess
    out = subprocess.run(["/home/z/my-project/download/DEV/build/vmd_scan"],
                         capture_output=True, text=True, timeout=120).stdout
    line = [l for l in out.split("\n") if "metrik" in l]
    metrics = [s for s in line[0].split("—") if "metrik" in s][0].strip().split()[0] if line else "?"
except Exception:
    metrics = "?"

when = datetime.datetime.fromtimestamp(ts).strftime("%F %T") if ts else "?"
now = datetime.datetime.now().strftime("%F %T")

txt = f"""# virtualmachine_detect — Canlı İlerleme

> Bu dosya otomatik yazılır (push_loop.sh) — elle değiştirmeyin.
> GitHub push ritmi: ~10 dakikada bir. Parti sürücüsü: parti_loop.sh.

## Şu anki durum  (güncelleme: {now})

| Alan | Değer |
| --- | --- |
| Havuz | 60.676 repo (firstscan.md) |
| İşlenen repo | {done} / 60.676 |
| Seçim penceresi | {sel} (bu zincir koşusu) |
| Bulgulu repo | {hits} |
| Hata (boş/silinmiş) | {errs} |
| Korunan kaynak | {kept/1e6:.1f} MB (%80 disk kuralı) |
| DEV metrik motoru | {metrics} |
| Son repo | {last} |
| Son koşu zamanı | {when} |

## Zincir

1. parti1_batch.py (indir + 17 aile imza motoru + kanıt kalıcılığı)
2. feed_dev.py → DEV/src/metrics/generated_signatures.h (besleme)
3. g++ derleme + 8/8 duman testi (Linux kanalı)
4. sync_push.sh → bu repo

## Oturum günlüğü

- D1: Parti 1 (2000 repo) — 48 metrik iskeleti + besleme kanıtı
- D2: 12 Windows kanalı (WMI/RSMB/RSDT/NtQSI/VMXh-SEH/GetAdaptersInfo/IOCTL_STORAGE/
  snapshot/GetUserNameA/NtQueryDirectoryObject/PnP-ACPI/services) → 101 metrik;
  Parti 2 bitti; Windows CI YEŞİL (MSVC+MASM, Azure koşucu VM yakalandı).
- D3: DUVAR v2 — VMP 3.x runtime kazıması (xiangu) → katmanlı zırh; FP katmanı → 103 metrik.
- D9 (bu oturum): MOD 4 VM_REALPC_controlmanager D5-1..6 (üç katman yama motoru + x1
  panel + skor paneli + konuk-ölçüm + SSN çözümü) + LIVESTEP FAZ 3 sembol katmanı
  (funcs/sym/bt/apilog); CI Azure kanıtı yeşil; 9-parti zinciri (10'dan itibaren).
"""
open(PROG, "w", encoding="utf-8").write(txt)
print("[push_loop] PROGRESS.md yazıldı: done=%s metrics=%s" % (done, metrics))
PYEOF

    DONE=$(wc -l < "$SCR/data/parti1_done.txt" 2>/dev/null || echo 0)
    "$SCR/sync_push.sh" "virtualmachine_detect otomatik durum: $DONE/60676 repo — $(date +%F\ %H:%M)" >> "$LOG" 2>&1
    sleep 600
done
