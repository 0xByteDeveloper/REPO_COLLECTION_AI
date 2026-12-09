#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_parti3_report.py — parti3_report.md üretir (download/ altına).
Parti 3 (repo 4001-6000) segment istatistikleri + D3 (bu oturum) gerçeklemeleri:
DUVAR v2 (VMP runtime kazıması), FP katmanı, Windows CI inject provası, tek-oturum
4-part emri. Kullanım: python3 build_parti3_report.py [--final]
"""
import argparse
import json
import os
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
FIND = os.path.join(HERE, "data", "parti1_findings.jsonl")
STATUS_F = os.path.join(HERE, "data", "parti1_status.json")
OUT = os.path.join(HERE, "..", "download", "parti3_report.md")

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

D3_WORK = """### D3 — DUVAR v2 + FP katmanı (bu oturum; kaynak: xiangu/universalObfusPublicSrc)

VMProtect 3.x TAM kaynak kodu (21 MB) indirildi + kazındı (görev D3-WALL-ANALYZE) →
`src/wall/wall2.cpp` katmanlı zırh, her teknik dosya:satır kanıtlı:

| Katman | Teknik | VMP kaynağı (kanıt) |
| --- | --- | --- |
| A | CRC bölge tablosu + tablonun self-CRC'si + rastgele pencere boyu | core/intel.cc:21444-21513 |
| A | Tembel örnekleme: her kapıda 1 rastgele bölge | core/intel.cc:9366-9428 |
| A | Açılış tam tarama | runtime/loader.cc:1910-1935 |
| B | PEB doğrudan GS/FS okuma (API'siz BeingDebugged) | runtime/core.cc:759-765 |
| B | NtQIP ProcessDebugPort(0x7)/DebugObjectHandle(0x1e) | runtime/core.cc:785-801 |
| B | CloseHandle(0xDEADC0DE) hilesi (izole SEH yardımcısı) | runtime/loader.cc:2427-2440 |
| B | 0xCC (INT3) giriş taraması — kritik fonksiyon gövdeleri | runtime/loader.cc:2113-2127 |
| B | Linux: TracerPid harf-harf parse + SIGTRAP yutma testi | runtime/core.cc:407-443 |
| C | Geç-ölüm zehri: mesajsız, kapı çağrılarına yayılmış doğal başarısızlık | core/intel.cc:9366 (dönüş-adr. zehri deseni) |
| D | Kapı: motor kararı + zırh oyları — karar zamana yayılır | (bizim tasarım) |

Mühendislik dersleri (CI'da kanıtlandı):
1. MSVC C2712: `__try` unwinding gerektiren fonksiyonda olamaz → SEH izole yardımcıya.
2. DllMain loader-lock: ağır tarama orada yasak (0xC0000409 fail-fast) → karar
   `std::call_once` ile ilk dış sorguya ertelendi (VMP loader deseni).
3. MSVC semboller dışa kapalı: `__declspec(dllexport)` şart (entry-point hatası).

**FP katmanı:** Hyper-V kök-partisyon istisnası (VMP core.cc:271-281 deseni —
0x40000003.**EBX** bit0; EAX değil) → `cpuid.hyperv_root_partition` metrik + motor
istisnası: hipervizör-bit tek aile kanıtıysa VM kararı düşürülür (VBS/Hyper-V
sunucu konakta yanlış-pozitif savunması) + `ScanReport::fp_note` + `--audit` FP
matrisi + JSON katı-geçerli kaçışlar → **103 metrik / 17 aile**.

**Yeni Parti-3 teknik kazıması:** `wmi2.sensor_classes_empty` — QEMU yamasının
kapatamadığı delik (zhaodice/qemu-anti-detection 'Flaws'): Win32_Fan +
VoltageProbe + CacheMemory + TemperatureProbe DÖRDÜ birden boş → zayıf, çapraz
doğrulanan VM ipucu.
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
    seg = [d for r, d in by_repo.items() if pos.get(r, 0) > 4000]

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
    out.append("# Parti 3 Raporu (repo 4001-6000) + D3 Turu")
    out.append("")
    out.append(f"> Durum: {'FINAL' if args.final else 'ARA'} — işlenen toplam {done_total}/60.676, "
               f"Parti-3 dilim bulgulu repo {hits} (ara okuma)")
    out.append("")
    out.append("## Segment istatistikleri")
    out.append("")
    out.append("| Ölçüm | Değer |")
    out.append("| --- | --- |")
    out.append(f"| İşlenen toplam (havuz) | {done_total} / 60.676 |")
    out.append(f"| Parti-3 dilim işlenen | {len(seg)} |")
    out.append(f"| Parti-3 bulgulu repo | {hits} |")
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
    out.append(D3_WORK)
    out.append(CI_PROOF)
    out.append("""### Zincir (kullanıcı emri: tek oturumda 4+ part, ~10 dk'da bir push)

`parti_loop.sh` parti bitince otomatik: sonraki 2000'lik dilim + feed_dev.py besleme +
g++ derleme + test + push. `push_loop.sh` ~10 dakikada bir PROGRESS.md + kod iter.
Bu oturum hedefi: Parti 3 → 4 → 5 → 6 zinciri (→ 12.000/60.676).
""")
    out.append("""### D4 kuyruğu

1. Parti 4-6+ zinciri (otomatik).
2. Mod 3 ön-analiz: MVP_GOD_SSS_TIER_SIMULATOR_UI + i4MConsoleLoader (livestep).
3. Mod 4 ön-analiz: CMx1x2_v3.25_PRO (VMware otomasyon cihazı → VM_REALPC_controlmanager).
""")

    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    print(f"[parti3_report] yazıldı: {OUT} ({'FINAL' if args.final else 'ARA'})")
    print(f"  bulgulu: {hits}, aile: {n_fam}, zengin: {len(rich)}")


if __name__ == "__main__":
    main()
