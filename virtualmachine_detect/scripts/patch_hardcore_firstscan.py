# -*- coding: utf-8 -*-
"""gh_hardcore.py firstscan uyarlamasi — PROMPT_SABLON UYARLAMA adimi.
Tema tablolari (TECH_LITERALS/TECH_W/HOT_FUNC) VM-tespit icin zaten uyarli
(00b8df0); bu kosuda degisen: kaynak adi (firstscan.md kalan havuz),
sentez klasoru (VM_DETECT_LAB -> FIRSTSCAN_LAB), varsayilanlar (tag/out).
"""
import io
import sys

P = "/home/z/my-project/scripts/ai_tools/GithubEater/gh_hardcore.py"
t = io.open(P, encoding="utf-8").read()
orig = t

REPL = [
    # 1) docstring basligi + havuz satiri
    ('gh_hardcore.py — GithubEater MOD-14 "HARDCORE_EAT" — VM_DETEKT uyarlaması',
     'gh_hardcore.py — GithubEater MOD-14 "HARDCORE_EAT" — VM_DETEKT uyarlaması (firstscan koşusu)'),
    ('kendi projemize (VM_DETECT_LAB → REPO_COLLECTION_AI/virtualmachine_detect/DEV)',
     'kendi projemize (FIRSTSCAN_LAB → REPO_COLLECTION_AI/virtualmachine_detect/DEV)'),
    ('Havuz: virtualmachine_detect.md (REPO_COLLECTION_AI/virtualmachine_detect).',
     'Havuz: firstscan.md KALAN havuzu — REPO_COLLECTION_AI/virtualmachine_detect/\nfirstscan.md (60.737 benzersiz evren; parti zinciri + hardcore_vm_detect koşusu\n36.308\'ini yedi; kalanlar pool_sample.txt ile verilir — 0 repo yeniden indirilir).'),
    # 2) rapor fazı cikti klasoru adi
    ('            + VM_DETECT_LAB/ projesi (ölçülmüş verilere göre üretilir)',
     '            + FIRSTSCAN_LAB/ projesi (ölçülmüş verilere göre üretilir)'),
    # 3) kullanim ornekleri
    ('python3 gh_hardcore.py -o results/hardcore_vmdetect --pool-file havuz.txt --workers 24',
     'python3 gh_hardcore.py -o results/hardcore_firstscan --pool-file kalan.txt --workers 24'),
    ('python3 gh_hardcore.py -o results/hardcore_vmdetect --phase run --smoke 100  # hız testi',
     'python3 gh_hardcore.py -o results/hardcore_firstscan --phase run --smoke 100  # hız testi'),
    ('python3 gh_hardcore.py -o results/hardcore_vmdetect --phase report           # sadece rapor',
     'python3 gh_hardcore.py -o results/hardcore_firstscan --phase report           # sadece rapor'),
    ('python3 gh_hardcore.py -o results/hardcore_vmdetect --phase run              # kaldığı yerden',
     'python3 gh_hardcore.py -o results/hardcore_firstscan --phase run              # kaldığı yerden'),
    # 4) report log satiri
    ('"katalog+proje → %s/VM_DETECT_LAB/" % (U, fmt_n(len(ok)), fmt_n(lines), outdir, outdir))',
     '"katalog+proje → %s/FIRSTSCAN_LAB/" % (U, fmt_n(len(ok)), fmt_n(lines), outdir, outdir))'),
    # 5) sentez klasoru
    ('    proj = os.path.join(outdir, "VM_DETECT_LAB")',
     '    proj = os.path.join(outdir, "FIRSTSCAN_LAB")'),
    # 6) katalog basligi + kaynak satiri
    ('A("# ALGORİTMA KATALOĞU (VM_DETECT_LAB) — %s repo, %s satır canlı analizden üretildi\\n" %',
     'A("# ALGORİTMA KATALOĞU (FIRSTSCAN_LAB) — %s repo, %s satır canlı analizden üretildi\\n" %'),
    ('A("> HARDCORE_EAT (gh_hardcore.py, MOD-14) çıktısı · kaynak: virtualmachine_detect.md koleksiyonu · tema: VM tespit/engelleme/bypass (CPUID, WMI/SMBIOS, MAC, artefakt, anti-debug, hook)\\n")',
     'A("> HARDCORE_EAT (gh_hardcore.py, MOD-14) çıktısı · kaynak: firstscan.md KALAN havuzu (60.737 benzersiz evren − 36.308 öncece işlenen) · tema: VM tespit/engelleme/bypass (CPUID, WMI/SMBIOS, MAC, artefakt, anti-debug, hook)\\n")'),
    # 7) src sablon basliklari
    ('"""VM_DETECT_LAB çekirdek — @@NR@@ repodan ölçülmüş en yaygın tespit zinciri.',
     '"""FIRSTSCAN_LAB çekirdek — @@NR@@ repodan ölçülmüş en yaygın tespit zinciri.'),
    ('"""VM_DETECT_LAB motor seçici — @@NR@@ repoda ölçülen en yaygın sıralama: @@TOP@@.',
     '"""FIRSTSCAN_LAB motor seçici — @@NR@@ repoda ölçülen en yaygın sıralama: @@TOP@@.'),
    ('"""VM_DETECT_LAB orkestratör — vmdetect.bios_vendor → is_vm → engine kanalı.',
     '"""FIRSTSCAN_LAB orkestratör — vmdetect.bios_vendor → is_vm → engine kanalı.'),
    # 8) PROJE README
    ("PROJ_README = '''# VM_DETECT_LAB",
     "PROJ_README = '''# FIRSTSCAN_LAB"),
    ('''HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **@@NR@@ repo / @@LINES@@ satır
kaynak kodun canlı analizinden** sentezlenen VM tespit laboratuvarı.
Tema: VM tespit/engelleme/bypass''',
     '''HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **@@NR@@ repo / @@LINES@@ satır
kaynak kodun canlı analizinden** sentezlenen VM tespit laboratuvarı.
Kaynak: firstscan.md KALAN havuzu (60.737 benzersiz evrenin öncece işlenmemiş kısmı;
parti zinciri + hardcore_vm_detect koşusu 36.308'ini yedi).
Tema: VM tespit/engelleme/bypass'''),
    # 9) varsayilanlar: -o ve --tag
    ('ap.add_argument("-o", "--out", default="results/hardcore_vmdetect")',
     'ap.add_argument("-o", "--out", default="results/hardcore_firstscan")'),
    ('ap.add_argument("--tag", default="vmdetect", help="harvest dosya etiketi")',
     'ap.add_argument("--tag", default="firstscan", help="harvest dosya etiketi")'),
]

miss = []
for old, new in REPL:
    if old not in t:
        miss.append(old[:80])
        continue
    if t.count(old) != 1:
        miss.append("NON-UNIQUE(%d): %s" % (t.count(old), old[:60]))
        continue
    t = t.replace(old, new)

if miss:
    print("BULUNAMAYAN/LİSTEDIĞI GİBİ OLMAYAN (%d):" % len(miss))
    for m in miss:
        print("  !", m)
    sys.exit(1)

io.open(P, "w", encoding="utf-8").write(t)
print("OK — %d değişiklik uygulandı, dosya %d → %d bayt" % (len(REPL), len(orig), len(t)))
