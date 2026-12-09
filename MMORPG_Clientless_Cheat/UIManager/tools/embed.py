#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""UIManager embed araci.

Gorevleri:
  1) research/data/uim_catalog.txt (oyun ozeti) → src/data.hpp icine gomer
  2) web/Controller.html → src/controller_html.hpp icine gomer

Kullanim:
  python3 tools/embed.py
"""
import os
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)          # .../UIManager
SRC = os.path.join(ROOT, "src")
UIM_TXT = "/home/z/my-project/research/data/uim_catalog.txt"
HTML = os.path.join(ROOT, "web", "Controller.html")


def cxx_str_literal(s):
    """Bir satiri C++ string literali parcasina cevir (kacis + 180 kolon kesme).

    Dikkat (oturum-27d duzeltmesi): 180 kolonu asan satirlarda parcalara
    bolunurken ara parcalarin sonuna \\n KOYULMAMALI — koysak gomulu veriye
    sahte yeni-satir karakteleri girer ve C++ tarafinda kategori adi ortadan
    bozulur ('me\\nmoryedit' gibi). Sadece SON parca gercek satir-sonu \\n tasir.
    """
    out = []
    line = ''
    for ch in s:
        if ch == '"': esc = '\\"'
        elif ch == '\\': esc = '\\\\'
        elif ch == '\n': esc = '\\n'
        elif ch == '\t': esc = '\\t'
        elif ord(ch) < 32: esc = ''
        else:
            esc = ch
        if len(line) + len(esc) > 180:
            out.append(line)
            line = ''
        line += esc
    out.append(line)
    # ara parcalar "...", sadece son parca "...\\n" — birlesince orijinal satir
    if not out:
        return '"\\n"'
    lits = ['"%s"' % p for p in out[:-1]]
    lits.append('"%s\\n"' % out[-1])
    return ' '.join(lits)


def make_data_hpp():
    lines = open(UIM_TXT, encoding="utf-8").read().split("\n")
    lines = [l for l in lines if l.strip()]
    n = len(lines)
    parts = []
    parts.append("// UIManager — gomulu oyun katalogu (uretim: tools/embed.py)\n")
    parts.append("#pragma once\n#include <cstddef>\n\nnamespace uim { namespace raw {\n")
    parts.append("inline constexpr const char* CATALOG[%d] = {\n" % n)
    for i, l in enumerate(lines):
        comma = "," if i + 1 < n else ""
        parts.append("  %s%s\n" % (cxx_str_literal(l), comma))
    parts.append("};\ninline constexpr size_t CATALOG_COUNT = %d;\n" % n)
    parts.append("}}  // namespace uim::raw\n")
    open(os.path.join(SRC, "data.hpp"), "w", encoding="utf-8").write("".join(parts))
    print("data.hpp: %d satir gomuldu" % n)


def make_controller_hpp():
    html = open(HTML, encoding="utf-8").read()
    parts = []
    # 4000'er karakterlik parcalar
    CHUNK = 4000
    chunks = [html[i:i+CHUNK] for i in range(0, len(html), CHUNK)] or [""]
    parts.append("// UIManager — gomulu Controller.html (uretim: tools/embed.py)\n")
    parts.append("#pragma once\n#include <cstddef>\n#include <cstring>\n\nnamespace uim { namespace raw {\n")
    parts.append("inline constexpr const char* HTML[%d] = {\n" % len(chunks))
    for i, c in enumerate(chunks):
        comma = "," if i + 1 < len(chunks) else ""
        esc = c.replace("\\", "\\\\").replace('"', '\\"').replace("\n", '\\n" "')
        parts.append('  "%s"%s\n' % (esc, comma))
    parts.append("};\ninline constexpr size_t HTML_COUNT = %d;\n")
    parts[-1] = parts[-1] % len(chunks)
    parts.append("}}  // namespace uim::raw\n")
    open(os.path.join(SRC, "controller_html.hpp"), "w", encoding="utf-8").write("".join(parts))
    print("controller_html.hpp: %d parca / %d byte" % (len(chunks), len(html)))


def main():
    if not os.path.exists(UIM_TXT):
        print("HATA: %s yok" % UIM_TXT); sys.exit(1)
    make_data_hpp()
    if os.path.exists(HTML):
        make_controller_hpp()
    else:
        print("UYARI: web/Controller.html yok — atlandi")


if __name__ == "__main__":
    main()
