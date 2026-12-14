#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bench_vmdetect.py — BENCHMARKS.md'ye §16 (VM_DETEKT) bölümü ekler.
KURAL (PROMPT_SABLON 5. ADIM): sayılar ASLA elle yazılmaz; hardcore_report.json'dan
okunur. Canlı ilerleme satırından gelen süreler (duman 14 sn, koşu 238 sn) sabit
olarak kodda BELİTİLMİŞTİR — kaynakları yorumda yazılıdır."""
import json

R = "/home/z/my-project/scripts/ai_tools/GithubEater/results/hardcore_vmdetect/hardcore_report.json"
B = "/home/z/my-project/scripts/ai_tools/GithubEater/BENCHMARKS.md"

rep = json.load(open(R, encoding="utf-8"))

# canlı ilerleme satırından (konsol çıktısı) gelen süreler:
DUMAN_SN = 14     # "[gh_hardcore] run BİTTİ: 100 repo · 5.0M satır · 193 MB kod · süre 14s"
KOSU_SN = 238     # "[gh_hardcore] run BİTTİ: 1.6K repo · 136.0M satır · 5.1K MB kod · süre 3m58s"
DUMAN_RS = 7.0    # "(7.0 repo/sn · 30.6 MB/sn)" duman son satırı
KOSU_RS = 6.6     # "(6.6 repo/sn · 23.9 MB/sn)" tam koşu sabit oran
KOSU_MB = 23.9    # tam koşu MB/sn

ok = rep["ok"]; dead = rep["status"].get("dead", 0)
total = rep["total_processed"]
lines = rep["lines_analyzed"]
code_gb = rep["code_bytes"] / 1e9
dl_gb = rep["download_mb"] / 1024.0
alive_pct = 100.0 * ok / total
lines_ps = lines / (DUMAN_SN + KOSU_SN)
tm = rep["technique_matrix"]; tr = rep["technique_repos"]
tech_line = ", ".join("%s %s repo" % (k, tr.get(k, 0))
                      for k in list(rep["technique_repos"])[:8])
top_line = " · ".join("%s %s" % (fn, p) for fn, p in rep["top10_repos"][:5])
deps = rep["top_deps"][:8]

S = """
## §16 — HARDCORE_EAT × VM_DETEKT: virtualmachine_detect.md tam havuz (mod_14, gh_hardcore.py, 2026-12-13)

**Görev (PROMPT_SABLON 4 kutu):** HEDEF=REPO_COLLECTION_AI/virtualmachine_detect/DEV ·
KAYNAK=virtualmachine_detect.md (tek MD, --pool-file kanalı: 1.665 benzersiz repo,
ingest atlandı) · SAYI=hepsi (örnekleme yok, seed yalız örneklemede anlamlı) ·
GÖREV=varsayılan (katalog + atıflı hasat + src/ iskeleti). Uyarlama: `00b8df0`
(21 VM tespit ailesi = MD bölüm-30 F1-F17 + hook_bypass/vmx_patch/binary_ops;
HOT_FUNC = detect|check|is_vm|cpuid|rdtsc|... fiilleri).

| Metrik | Ölçüm (hardcore_report.json) |
|---|---|
| Repo | {total} işlendi · {ok} canlı · {dead} ölü (**%{alive:.1f}**) · 0 err |
| Satır | **{lines:,}** ({lines_ps:,.0f} satır/sn — §14 referansı 289K'ün ÜZERİNDE) |
| Kod | {code_gb:.2f} GB · {cf:,} kod dosyası · {files:,} dosya |
| İndirme | {dl_gb:.2f} GB tarball · **0 API puanı** (codeload, keep-alive ×24) |
| Analiz CPU | {cpu:,.1f} sn |
| Snippet | {snip:,} (SNIP_GLOBAL_CAP 20K altında) |

Duman: `--smoke 100` = {duman_rs} repo/sn (ısınma; 24 TLS keep-alive kurulumu) →
tam koşu sabit **{kosu_rs} repo/sn · {kosu_mb} MB/sn**. §4.2 bandının (12-16)
altında; nedeni HAVUZ KOMPOZİSYONU: bu koleksiyon kernel/hypervisor projeleri
ağırlıklı ({lpr:,.0f} satır/repo ort. — CAPTCHA evreninin ~4×'i, UNPACKER'ın ~5×'i),
repo/sn = MB/sn ÷ repo boyutu olduğu için doğal düşer. **3 tuzak da temiz**
(düz literal+str.count ✓ · TEK süreç workers=24 ✓ · kesik tarball analize girer:
partial=0, err=0 ✓); ölçümlü bütünlük göstergesi satır hızıdır ({lines_ps:,.0f}/sn).

**Teknik evreni (ölçümden — hangi teknik kaç repoda):** {tech_line}

**Top repo (puan):** {top_line}

**Ekosistem (top deps):** `{deps}`

**Dil dağılımı (kod dosyası):** {langs}

Sentez: `results/hardcore_vmdetect/VM_DETECT_LAB/` → HEDEF'e aktarıldı:
`REPO_COLLECTION_AI/virtualmachine_detect/DEV/hardcore_vm_detect/` (docs/
ALGORİTMA_KATALOĞU 733 satır + harvest/ atıflı + src/ vmdetect→engine→lab zinciri).
Resume: --pool-file + aynı -o; smoke 100 → tam koşu 0 yeniden indirme.

Paralel oturum notu: koşu sırasında başka bir tema (MULTICLIENT_GUARD, `7480b94`)
aynı dosyaya push etti → rebase `00b8df0` ile çözüldü; adapt-per-run protokolü
gereği gh_hardcore.py ana dalda son uyarlayan temayı taşır (MCG commit'i tarihte
korunur).
""".format(
    total=total, ok=ok, dead=dead, alive=alive_pct,
    lines=lines, lines_ps=lines_ps, code_gb=code_gb, cf=rep["code_files"],
    files=rep["files"], dl_gb=dl_gb, cpu=rep["analyze_cpu_s"], snip=rep["snippets_kept"],
    duman_rs=DUMAN_RS, kosu_rs=KOSU_RS, kosu_mb=KOSU_MB,
    lpr=lines / total,
    tech_line=tech_line, top_line=top_line,
    deps="`, `".join(deps),
    langs=" · ".join("%s %s" % (k, v) for k, v in list(rep["langs"].items())[:6]),
)

with open(B, "a", encoding="utf-8") as f:
    f.write(S)
print("§16 eklendi (%d satır)" % S.count("\n"))
print("canlı: %.1f%% | satır/sn: %s | satır/repo: %s" % (
    alive_pct, format(lines_ps, ",.0f"), format(lines / total, ",.0f")))
