#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""embed_db.py — data/izleyici_db.json → src/db_data.cpp (gömülü dizge).
Derleme sırasında Makefile çağırır. İkili, DB'yi kendi içinde taşır."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "data" / "izleyici_db.json"
DST = ROOT / "src" / "db_data.cpp"


def c_str(data: bytes) -> str:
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
    body = (
        "// db_data.cpp — OTOMATİK ÜRETİLDİ (tools/embed_db.py). DÜZENLEMEYE GEREK YOK\n"
        "// izleyici_db.json gömülü kopyası — ikili tek başına DB'yi taşır\n"
        "#include \"iz.hpp\"\n\nnamespace iz {\nnamespace data {\n\n"
        "const char* EMBEDDED_DB_JSON() {\n"
        "    static const char DB[] =\n"
        + c_str(blob) +
        "\n    \"\\x00\";\n"
        "    (void)DB;\n"
        "    // return via lambda to avoid array-decay warnings\n"
        "    return DB;\n"
        "}\n\n}  // namespace data\n}  // namespace iz\n"
    )
    DST.write_text(body)
    print(f"OK: {SRC.name} ({len(blob)/1024:.1f} KB) -> {DST}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
