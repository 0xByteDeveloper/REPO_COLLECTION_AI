#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
msvc_macro_fix.py — VMD_METRIC gövdelerini MSVC-güvenli biçime dönüştürür.
Sorun: #if/#endif önişlemci yönergesi makro argümanı içinde geçersiz (MSVC C2121;
GCC uzantı olarak yutuyordu). Çözüm: her VMD_METRIC("id","fam",w,{ BODY }); bloğu →
  static void mb_<slug>(MetricResult& r, const MetricContext& ctx) { BODY }   (isim uzayı kapsamında)
  VMD_METRIC_FN("id","fam",w, mb_<slug>);                                    (kayıt, yerinde kalır)
Yapı: gövde satırları değişmez; yalnızca barındırma değişir → davranış özdeş.
"""
import glob
import re
import sys

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

DEV = "/home/z/my-project/download/DEV"
OPEN_RX = re.compile(
    r'^(\s*)VMD_METRIC\(\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*([0-9.]+f)\s*,\s*\{\s*$')


def transform(path):
    lines = open(path, encoding="utf-8").read().split("\n")
    blocks = []   # (start, end_inclusive, indent, id, fam, w, body)
    i = 0
    while i < len(lines):
        m = OPEN_RX.match(lines[i])
        if not m:
            i += 1
            continue
        indent, mid, fam, w = m.group(1), m.group(2), m.group(3), m.group(4)
        body = []
        j = i + 1
        close = indent + "});"
        while j < len(lines) and lines[j].rstrip() != close:
            body.append(lines[j])
            j += 1
        if j >= len(lines):
            print(f"[HATA] {path}: '{mid}' bloğu kapanmadi!"); sys.exit(1)
        blocks.append((i, j, indent, mid, fam, w, body))
        i = j + 1

    if not blocks:
        return 0

    # kayıt satırları: blok → tek VMD_METRIC_FN satırı
    out = []
    repl = {}   # start -> replacement line
    for (start, end, indent, mid, fam, w, body) in blocks:
        slug = re.sub(r"[^A-Za-z0-9_]", "_", mid)
        repl[start] = f'{indent}VMD_METRIC_FN("{mid}", "{fam}", {w}, mb_{slug});'
    # dosya yeniden kur: bloklarını FN satırıyla değiştir
    skip_until = -1
    for idx, line in enumerate(lines):
        if idx <= skip_until:
            continue
        if idx in repl:
            out.append(repl[idx])
            # gövde satırlarını atla (blok kapanışına kadar)
            for (start, end, *_r) in blocks:
                if start == idx:
                    skip_until = end
                    break
        else:
            out.append(line)

    # yardımcı fonksiyonlar: register_family_ satırından ÖNCE isim uzayı kapsamına
    helpers = []
    for (start, end, indent, mid, fam, w, body) in blocks:
        slug = re.sub(r"[^A-Za-z0-9_]", "_", mid)
        helpers.append(f"{indent}static void mb_{slug}(MetricResult& r, const MetricContext& ctx) {{")
        helpers.extend(body)
        helpers.append(f"{indent}}}")
        helpers.append("")

    reg_rx = re.compile(r'^void\s+register_family_\w+\(\s*\)\s*\{')
    final = []
    inserted = False
    for line in out:
        if not inserted and reg_rx.match(line):
            final.extend(helpers)
            inserted = True
        final.append(line)
    if not inserted:
        print(f"[HATA] {path}: register_family bulunamadi!"); sys.exit(1)

    open(path, "w", encoding="utf-8").write("\n".join(final))
    return len(blocks)


total = 0
for path in sorted(glob.glob(DEV + "/src/metrics/family_*.cpp")):
    n = transform(path)
    total += n
    print(f"[msvc_fix] {path.split('/')[-1]}: {n} metrik dönüştürüldü")
print(f"[msvc_fix] TOPLAM: {total}")
