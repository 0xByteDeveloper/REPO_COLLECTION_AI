#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""embed_web.py — web/panel.html -> src/web_data.cpp (gömülü dizge).
x10 UI: panel HTML'i ikilinin İÇİNE gömülür — izleyiciFinder.exe tek başına
web panelini taşır, yanında dosya istemez (embed_db.py ile aynı yaklaşım).
Geliştirme kipi: web/panel.html varsa sunucu dosyayı okur (yeniden derlemeden
panel güncellenir); yoksa gömülü kopya kullanılır."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "web" / "panel.html"
DST = ROOT / "src" / "web_data.cpp"
DELIM = "izweb10raw"


def main():
    if not SRC.exists():
        print(f"HATA: {SRC} yok", file=sys.stderr)
        return 1
    text = SRC.read_text(encoding="utf-8")
    if (")" + DELIM + '"') in text:
        print("HATA: panel.html'de sınırlayıcı çakışması", file=sys.stderr)
        return 1
    body = (
        "// web_data.cpp — OTOMATİK ÜRETİLDİ (tools/embed_web.py). DÜZENLEMEYE GEREK YOK\n"
        "// web/panel.html gömülü kopyası — ikili tek başına UI'ı taşır (x10 UI)\n"
        '#include "iz.hpp"\n\nnamespace iz {\nnamespace data {\n\n'
        "const char* EMBEDDED_PANEL_HTML() {\n"
        f'    static const char PANEL[] = R"{DELIM}(\n'
        + text +
        f'\n){DELIM}";\n'
        "    (void)PANEL;\n"
        "    return PANEL;\n"
        "}\n\n}  // namespace data\n}  // namespace iz\n"
    )
    DST.write_text(body, encoding="utf-8")
    print(f"OK: panel.html ({len(text)/1024:.1f} KB) -> {DST} [raw literal]")
    return 0


if __name__ == "__main__":
    sys.exit(main())
