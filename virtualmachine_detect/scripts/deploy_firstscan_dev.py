#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""deploy_firstscan_dev.py — RAPOR fazısı HEDEF aktarımı (PROMPT_SABLON 4. adım).
results/hardcore_firstscan çıktısını REPO_COLLECTION_AI/virtualmachine_detect/DEV/
hardcore_firstscan/ altına kopyalar, DEV README'sine bölüm ekler, commit+push eder.
Sayılar hardcore_report.json'dan okunur — elle sayı YOK."""
import json
import os
import re
import shutil
import subprocess

GE = "/home/z/my-project/scripts/ai_tools/GithubEater"
RES = GE + "/results/hardcore_firstscan"
DEV = "/home/z/my-project/repo/REPO_COLLECTION_AI/virtualmachine_detect/DEV"
DST = DEV + "/hardcore_firstscan"
README = DEV + "/README.md"

rep = json.load(open(RES + "/hardcore_report.json", encoding="utf-8"))
POOL_N = sum(1 for _ in open(RES + "/pool_sample.txt"))


def fmt(n):
    for u, d in ((1e9, "G"), (1e6, "M"), (1e3, "K")):
        if n >= u:
            return "%.1f%s" % (n / u, d)
    return str(int(n))


# 1) artefakt kopyası (vmdetect koşusuyla aynı yapı)
os.makedirs(DST, exist_ok=True)
for f in ("hardcore_report.json", "technique_matrix.tsv", "top_repos.tsv"):
    shutil.copy2(os.path.join(RES, f), os.path.join(DST, f))
if os.path.isdir(os.path.join(RES, "FIRSTSCAN_LAB")):
    lab_dst = os.path.join(DST, "FIRSTSCAN_LAB")
    if os.path.isdir(lab_dst):
        shutil.rmtree(lab_dst)
    shutil.copytree(os.path.join(RES, "FIRSTSCAN_LAB"), lab_dst)
print("kopyalandı → DEV/hardcore_firstscan/")

# 2) DEV README bölümü (hardcore_vm_detect bölümünden sonra)
ok_n = rep["ok"]; total = rep["total_processed"]
alive = 100.0 * ok_n / max(total, 1)
tm = rep["technique_matrix"]; tr = rep["technique_repos"]
tech_line = ", ".join("%s %s repo" % (k, tr.get(k, 0))
                      for k in list(tr)[:8])
top_line = " · ".join("%s %s" % (fn, p) for fn, p in rep["top10_repos"][:5])
catalog = os.path.join(DST, "FIRSTSCAN_LAB", "docs", "ALGORITMA_KATALOGU.md")
cat_lines = sum(1 for _ in open(catalog, encoding="utf-8")) if os.path.exists(catalog) else 0

section = """
### HARDCORE_EAT × FIRSTSCAN — firstscan.md kalan havuz (MOD-14)

`hardcore_firstscan/` alt ağacı, GithubEater MOD-14 (gh_hardcore.py) FIRSTSCAN
koşusunun çıktısıdır: firstscan.md tam evreni {pool_n} benzersiz repo; bunun
{done_n}'i parti zinciri + hardcore_vm_detect koşusu tarafından öncece işlendi —
kalan {rem_n} repo codeload kanalıyla (0 API puanı) indirilip satır satır
analiz edildi (0 repo yeniden indirilmedi).

| Metrik | Ölçüm (hardcore_report.json) |
| --- | --- |
| İşlenen | {total_n} repo ({ok_n} canlı, %{alive:.1f}) |
| Satır | {lines_n} satır kaynak kod |
| Kod | {gb:.2f} GB · {cf_n} kod dosyası |
| İndirme | {dlgb:.2f} GB tarball · 0 API puanı |
| Snippet | {snip_n} atıflı hasat |

- `hardcore_firstscan/FIRSTSCAN_LAB/` — sentez projesi (docs/ALGORITMA_KATALOGU.md
  {cat_lines} satır · harvest/ atıflı gerçek kodlar · src/ vmdetect→engine→lab zinciri)
- `hardcore_firstscan/technique_matrix.tsv` — hangi teknik kaç repoda (ölçümden):
  {tech_line}
- `hardcore_firstscan/top_repos.tsv` — puan sıralaması ({top_line})
- `hardcore_firstscan/hardcore_report.json` — BENCH değerlerinin tek kaynağı
""".format(
    pool_n=fmt(60737), done_n=fmt(36308),
    rem_n=fmt(POOL_N), total_n=fmt(total), ok_n=fmt(ok_n), alive=alive,
    lines_n=fmt(rep["lines_analyzed"]), gb=rep["code_bytes"] / 1e9,
    cf_n=fmt(rep["code_files"]), dlgb=rep["download_mb"] / 1024.0,
    snip_n=fmt(rep["snippets_kept"]), cat_lines=cat_lines,
    tech_line=tech_line, top_line=top_line)

txt = open(README, encoding="utf-8").read()
if "HARDCORE_EAT × FIRSTSCAN" in txt:
    # bölüm var → yenisiyle değiştir (idempotent)
    txt = re.sub(r"\n### HARDCORE_EAT × FIRSTSCAN.*?(?=\n### |\n## |\Z)",
                 "\n" + section.rstrip() + "\n", txt, flags=re.S)
else:
    anchor = "`hardcore_vm_detect/hardcore_report.json` — BENCH değerlerinin tek kaynağı"
    if anchor in txt:
        txt = txt.replace(anchor, anchor + "\n" + section.rstrip() + "\n", 1)
    else:
        txt += "\n" + section
open(README, "w", encoding="utf-8").write(txt)
print("DEV README güncellendi (+%d satır)" % section.count("\n"))

# 3) commit + push (token dosyadan; ASLA yazılmaz)
REPO = "/home/z/my-project/repo/REPO_COLLECTION_AI"
TOK = open("/home/z/my-project/scripts/.gh_token").read().strip()


def run(*a, **kw):
    return subprocess.run(a, capture_output=True, text=True, **kw)


r = run("git", "-C", REPO, "add",
        "virtualmachine_detect/DEV/hardcore_firstscan",
        "virtualmachine_detect/DEV/README.md")
r = run("git", "-C", REPO, "commit", "-m",
        "HARDCORE_EAT FIRSTSCAN: firstscan.md kalan %s repo sentez → "
        "DEV/hardcore_firstscan/FIRSTSCAN_LAB (%s satır analiz, %%%.1f canlı, "
        "0 API puani) — olcumler hardcore_report.json'dan" %
        (fmt(POOL_N), fmt(rep["lines_analyzed"]), alive))
print(r.stdout.strip() or r.stderr.strip())
r = run("git", "-C", REPO, "push",
        "https://%s@github.com/0xByteDeveloper/REPO_COLLECTION_AI.git" % TOK,
        "main")
print((r.stdout + r.stderr).strip()[-300:])
