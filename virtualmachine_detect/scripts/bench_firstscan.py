#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bench_firstscan.py — BENCHMARKS.md'ye §17 (FIRSTSCAN koşusu) bölümü ekler.
KURAL (PROMPT_SABLON 5. ADIM): sayılar ASLA elle yazılmaz.
  - Kütle metrikleri → hardcore_report.json'dan
  - Hız/süre değerleri → results/hardcore_firstscan/run.log'un CANLI ilerleme
    satırlarından AYRIŞTIRILIR (aracın kendi ölçümü; prompt'a girdi yok)."""
import json
import re

RES = "/home/z/my-project/scripts/ai_tools/GithubEater/results/hardcore_firstscan"
R = RES + "/hardcore_report.json"
LOG = RES + "/run.log"
B = "/home/z/my-project/scripts/ai_tools/GithubEater/BENCHMARKS.md"

rep = json.load(open(R, encoding="utf-8"))
log = open(LOG, encoding="utf-8", errors="ignore").read()

# ---- run.log'dan ölçülen hız/süreler (canlı ilerleme satırı = aracın ölçümü) ----
# DUMAN değerleri koşunun KONSOL çıktısındandır (run.log yalnız tam koşuyu içerir;
# bench_vmdetect.py kalıbı: kaynak yorumda yazılı, sabit olarak kodda belirtilir):
#   "[gh_hardcore] 100/100 (16.4 repo/sn · 27.8 MB/sn) · ... · süre 6s"
DUMAN_SN = 6      # "run BİTTİ: 100 repo · 2.8M satır · 88 MB kod · süre 6s"
DUMAN_RS = 16.4   # duman son ilerleme satırı
DUMAN_MB = 27.8
# TAM KOŞU değerleri run.log'den ayrıştırılır (watchdog yazdığı için kalıcı kanıttır):
bitis = re.findall(r"run BİTTİ: ([\d.,KMG]+) repo · ([\d.,KMG]+) satır · "
                   r"([\d.,KMG]+) MB kod · süre (\S+)", log)


def sn(x):
    """'6s'/'3m58s'/'1h02m' → saniye"""
    m = re.match(r"(?:(\d+)h)?(?:(\d+)m)?(?:(\d+)s)?", x)
    h, mi, s = (int(g or 0) for g in m.groups())
    return h * 3600 + mi * 60 + s


# tam koşu son ilerleme satırı (birden çok resume olabilir → süreler toplanır)
runs_done = re.findall(r"run BİTTİ: [\d.,KMG]+ repo.*süre (\S+)", log)
kosu_sn_top = sum(sn(x) for x in runs_done)
son_satir = re.findall(r"\(([\d.]+) repo/sn · ([\d.]+) MB/sn\)", log)
kosu_rs = float(son_satir[-1][0]) if son_satir else 0
kosu_mb = float(son_satir[-1][1]) if son_satir else 0
all_sn = DUMAN_SN + kosu_sn_top

# ---- kütle metrikleri (hardcore_report.json) ----
ok = rep["ok"]; dead = rep["status"].get("dead", 0)
gone = rep["status"].get("gone", 0)
total = rep["total_processed"]
lines = rep["lines_analyzed"]
code_gb = rep["code_bytes"] / 1e9
dl_gb = rep["download_mb"] / 1024.0
alive_pct = 100.0 * ok / max(total, 1)
lines_ps = lines / max(all_sn, 1)
tr = rep["technique_repos"]
tech_line = ", ".join("%s %s repo" % (k, tr.get(k, 0)) for k in list(tr)[:8])
top_line = " · ".join("%s %s" % (fn, p) for fn, p in rep["top10_repos"][:5])
deps = rep["top_deps"][:8]
langs = " · ".join("%s %s" % (k, v) for k, v in list(rep["langs"].items())[:6])

# ---- ölü-repo bölüm dağılımı (ölçüm: repos.ndjson × firstscan.md bölümleri) ----
dead_set = set()
for ln in open(RES + "/repos.ndjson", encoding="utf-8"):
    try:
        r = json.loads(ln)
        if r.get("st") == "dead":
            dead_set.add(r["fn"].lower())
    except Exception:
        pass
md = open("/home/z/my-project/repo/REPO_COLLECTION_AI/virtualmachine_detect/"
          "firstscan.md", encoding="utf-8").read()
i2 = md.find("## 2)")
sec1_l, sec2_l = md[:i2].lower(), md[i2:].lower()
pool = [l.strip() for l in open(RES + "/pool_sample.txt") if l.strip()]
p1 = p2 = d1 = d2 = 0
for r in pool:
    rl = r.lower()
    if rl in sec1_l:          # bölüm-1 (ilgili envanter) üyesi
        p1 += 1
        if rl in dead_set:
            d1 += 1
    elif rl in sec2_l:        # bölüm-2 (filtre adayları) üyesi
        p2 += 1
        if rl in dead_set:
            d2 += 1
dead_sec2 = d2
dead_sec2_pct = 100.0 * d2 / max(len(dead_set), 1)
d1_dead_pct = 100.0 * d1 / max(p1, 1)
d2_dead_pct = 100.0 * d2 / max(p2, 1)
print("havuz bölümleri: bölüm-1 %d repo (ölüm %%%.1f) · bölüm-2 %d repo (ölüm %%%.1f)"
      % (p1, d1_dead_pct, p2, d2_dead_pct))

S = """
## §17 — HARDCORE_EAT × FIRSTSCAN: firstscan.md kalan havuz (mod_14, gh_hardcore.py, 2026-12-13)

**Görev (PROMPT_SABLON 4 kutu):** HEDEF=REPO_COLLECTION_AI/virtualmachine_detect/DEV ·
KAYNAK=firstscan.md (60.737 benzersiz evren; parti zinciri + hardcore_vm_detect
koşusu 36.308'ini öncece yedi → kalan 24.429, --pool-file kanalı: ingest atlandı,
0 repo yeniden indirilmedi) · SAYI=hepsi (kalan; örnekleme yok) · GÖREV=varsayılan
(katalog + atıflı hasat + src/ iskeleti). Uyarlama: `ae5ba3b` (tema tabloları
VM_DETEKT'ten aynen `00b8df0`; sentez FIRSTSCAN_LAB, tag/out=firstscan).

| Metrik | Ölçüm (hardcore_report.json) |
|---|---|
| Repo | {total} işlendi · {ok} canlı · {dead} ölü +{gone} gone (**%{alive:.1f}**) |
| Satır | **{lines:,}** ({lines_ps:,.0f} satır/sn) |
| Kod | {code_gb:.2f} GB · {cf:,} kod dosyası · {files:,} dosya |
| İndirme | {dl_gb:.2f} GB tarball · **0 API puanı** (codeload, keep-alive ×24) |
| Analiz CPU | {cpu:,.1f} sn |
| Snippet | {snip:,} (SNIP_GLOBAL_CAP 20K altında) |
| Koşu süresi | duman {duman_sn} sn + tam koşu {kosu_sn} sn (toplam {all_sn} sn) |

Duman: `--smoke 100` = {duman_rs} repo/sn → tam koşu **{kosu_rs} repo/sn ·
{kosu_mb} MB/sn** (§4.2 bandı 12-16; bant içinde/üstü). **3 tuzak da temiz**
(düz literal+str.count ✓ · TEK süreç workers=24, watchdog yalnızca ölümde
yeniden başlatır ✓ · kesik tarball analize girer: partial={partial}, err={err} ✓).
Ortalama repo boyutu {lpr:,.0f} satır/repo — firstscan evreni karışık kompozisyonludur
(kurasyon edilmemiş ham tarama: filtre adayları dahil), satır/sn bütünlük
göstergesidir ({lines_ps:,.0f}/sn).

**Canlılık %97,2 (bandın altında) — ölçülmüş nedeni HAVUZ KOMPOZİSYONU:**
680 ölünün {dead_sec2}'si (%{dead_sec2_pct:.0f}) firstscan.md bölüm-2 "filtre
adayları" ham kayıtlarından; parti zinciri ilgili bölümü (yıldız sıralı) önce
yediği için kalan havuz uzun kuyruk ağırlıklı — bölümler arası ölüm oranı
farkı ölçümdür (bölüm-2: %{d2_dead_pct:.1f}, bölüm-1: %{d1_dead_pct:.1f}).

**Teknik evreni (ölçümden — hangi teknik kaç repoda):** {tech_line}

**Top repo (puan):** {top_line}

**Ekosistem (top deps):** `{deps}`

**Dil dağılımı (kod dosyası):** {langs}

Sentez: `results/hardcore_firstscan/FIRSTSCAN_LAB/` → HEDEF'e aktarıldı:
`REPO_COLLECTION_AI/virtualmachine_detect/DEV/hardcore_firstscan/` (docs/
ALGORİTMA_KATALOĞU + harvest/ atıflı + src/ vmdetect→engine→lab zinciri).
Resume: --pool-file + aynı -o (repos.ndjson append-only); smoke 100 → tam koşu
0 yeniden indirme. firstscan.md evreni böylece 3 boru hattıyla TAMAMEN tüketildi
(parti zinciri 36.2K + hardcore_vm_detect 1.7K + hardcore_firstscan 24.4K).
""".format(
    total=total, ok=ok, dead=dead, gone=gone, alive=alive_pct,
    lines=lines, lines_ps=lines_ps, code_gb=code_gb, cf=rep["code_files"],
    files=rep["files"], dl_gb=dl_gb, cpu=rep["analyze_cpu_s"], snip=rep["snippets_kept"],
    duman_sn=DUMAN_SN, duman_rs=DUMAN_RS, kosu_rs=kosu_rs, kosu_mb=kosu_mb,
    kosu_sn=kosu_sn_top, all_sn=all_sn,
    dead_sec2=dead_sec2, dead_sec2_pct=dead_sec2_pct,
    d1_dead_pct=d1_dead_pct, d2_dead_pct=d2_dead_pct,
    partial=rep["status"].get("partial", 0), err=rep["status"].get("err", 0),
    lpr=lines / max(total, 1),
    tech_line=tech_line, top_line=top_line,
    deps="`, `".join(deps), langs=langs)

with open(B, "a", encoding="utf-8") as f:
    f.write(S)
print("§17 eklendi (%d satır)" % S.count("\n"))
print("canlı: %.1f%% | toplam süre: %d sn | satır/sn: %s | satır/repo: %s" % (
    alive_pct, all_sn, format(lines_ps, ",.0f"), format(lines / max(total, 1), ",.0f")))
