#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""embed_db.py — data/izleyici_db.json -> src/db_data.cpp (gömülü dizge).
x8: ham dizge değişmezi (raw string literal) — hex kaçışı yerine 1:1 gömülüm;
17.8 MB DB 74 MB'lık TU üretmez, derleme belleği/süresi düşer.
Derleme sırasında Makefile çağırır. İkili, DB'yi kendi içinde taşır."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "data" / "izleyici_db.json"
DST = ROOT / "src" / "db_data.cpp"
DELIM = "izdb8x8raw"          # )izdb8x8raw" dizisi JSON'da asla olmamalı


def c_str_raw(blob: bytes) -> str:
    text = blob.decode("utf-8", errors="strict")
    if (")" + DELIM + '"') in text:
        # paranoia: sınırlayıcı çakışması — hex kipine düş (asla beklenmez)
        return None
    return text


def c_str_hex(data: bytes) -> str:
    out = []
    line = []
    for b in data:
        line.append(f"\\x{b:02x}")
        if len(line) >= 20:
            out.append('"' + "".join(line) + '"')
            line = []
    if line:
        out.append('"' + "".join(line) + '"')
    return "\n".join(out)


def main():
    if not SRC.exists():
        print(f"HATA: {SRC} yok", file=sys.stderr)
        return 1
    blob = SRC.read_bytes()
    raw = c_str_raw(blob)
    if raw is not None:
        body = (
            "// db_data.cpp — OTOMATİK ÜRETİLDİ (tools/embed_db.py). DÜZENLEMEYE GEREK YOK\n"
            "// izleyici_db.json gömülü kopyası — ikili tek başına DB'yi taşır (x8: raw literal)\n"
            '#include "iz.hpp"\n\nnamespace iz {\nnamespace data {\n\n'
            "const char* EMBEDDED_DB_JSON() {\n"
            f'    static const char DB[] = R"{DELIM}(\n'
            + raw +
            f'\n){DELIM}";\n'
            "    (void)DB;\n"
            "    return DB;\n"
            "}\n\n}  // namespace data\n}  // namespace iz\n"
        )
        print(f"OK: {SRC.name} ({len(blob)/1024:.1f} KB) -> {DST} [raw literal]")
    else:
        body = (
            "// db_data.cpp — OTOMATİK ÜRETİLDİ (tools/embed_db.py). DÜZENLEMEYE GEREK YOK\n"
            "// izleyici_db.json gömülü kopyası (hex kipi — sınırlayıcı çakışması)\n"
            '#include "iz.hpp"\n\nnamespace iz {\nnamespace data {\n\n'
            "const char* EMBEDDED_DB_JSON() {\n"
            "    static const char DB[] =\n"
            + c_str_hex(blob) +
            '\n    "\\x00";\n'
            "    (void)DB;\n"
            "    return DB;\n"
            "}\n\n}  // namespace data\n}  // namespace iz\n"
        )
        print(f"OK: {SRC.name} ({len(blob)/1024:.1f} KB) -> {DST} [hex fallback]")
    DST.write_text(body, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
