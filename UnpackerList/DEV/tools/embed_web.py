#!/usr/bin/env python3
"""web/ dosyalarını src/web_assets.cpp içine gömer (tek dosyalık .exe için)."""
import os

WEB = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "web")
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "src", "web_assets.cpp")

FILES = [("INDEX_HTML", "index.html"), ("APP_JS", "app.js"),
         ("STYLE_CSS", "style.css"), ("FAVICON_SVG", "favicon.svg")]

def cesc(data: bytes) -> str:
    out = []
    for b in data:
        c = chr(b)
        if c == '"': out.append('\\"')
        elif c == '\\': out.append('\\\\')
        elif c == '\n': out.append('\\n')
        elif c == '\r': out.append('\\r')
        elif c == '\t': out.append('\\t')
        elif 32 <= b < 127: out.append(c)
        else: out.append(f"\\{b:03o}")   # oktal: hex kaçışının sonraki hex karakterini yutmasını önler
    return "".join(out)

with open(OUT, "w", encoding="utf-8") as f:
    f.write("// Otomatik üretildi: tools/embed_web.py — elle düzenlemeyin\n")
    f.write("// THANOS WebGUI varlıkları (web/ klasöründen)\n")
    f.write('#include <cstddef>\n\nnamespace thanos {\nnamespace webassets {\n\n')
    for var, fn in FILES:
        p = os.path.join(WEB, fn)
        data = open(p, "rb").read()
        s = cesc(data)
        f.write(f'extern const char* {var} = "{s}";\n')
        f.write(f'extern const size_t {var}_LEN = {len(data)};\n\n')
    f.write("} // namespace webassets\n} // namespace thanos\n")

print(f"web_assets.cpp yazıldı: {OUT} ({os.path.getsize(OUT)//1024} KB)")
