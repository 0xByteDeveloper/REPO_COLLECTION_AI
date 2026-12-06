#!/usr/bin/env bash
# THANOS_PLUS_HARDCORE v3.0 derleme (Linux + Windows çapraz)
# Windows: llvm-mingw (clang tabanlı) — DERLENİNCEK komut aşağıda
set -e
cd "$(dirname "$0")"
echo "[1/4] Veri hattı (95 depo → imza DB + .inc tabloları)..."
[ -f signatures/hardcore_extract.json ] || ./tools/run_extract.sh
echo "[2/4] Linux binary..."
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter src/*.cpp -o thanos -pthread
echo "[3/4] Windows binary (llvm-mingw varsa)..."
M=""
for c in /tmp/my-project/scripts/deep_build/llvm-mingw x86_64-w64-mingw32; do
  if [ -x "$c/bin/x86_64-w64-mingw32-clang++" ]; then M=$c; break; fi
done
if command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
  x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wno-unused-parameter src/*.cpp -o thanos.exe -lws2_32 -static
elif [ -n "$M" ]; then
  $M/bin/x86_64-w64-mingw32-clang++ -std=c++17 -O2 -Wno-unused-parameter \
    -nostdinc++ -isystem $M/generic-w64-mingw32/include/c++/v1 -isystem $M/generic-w64-mingw32/include \
    src/*.cpp -o thanos.exe -lws2_32 -lc++ -lunwind
else
  echo "  (Windows çapraz-derleyici yok — atlandı)"
fi
echo "[4/4] Bitti: ./thanos$( [ -f thanos.exe ] && echo ' ./thanos.exe' )"
./thanos --info
