#!/usr/bin/env bash
# THANOS+ v2.0 hızlı derleme (Linux + Windows çapraz)
set -e
cd "$(dirname "$0")"
echo "[1/3] Web varlıkları gömülüyor..."
python3 tools/embed_web.py
echo "[2/3] Linux binary..."
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter src/*.cpp -o thanos -pthread
echo "[3/3] Windows binary (MinGW varsa)..."
if command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
    x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wno-unused-parameter src/*.cpp -o thanos.exe -lws2_32 -static
else
    echo "  (x86_64-w64-mingw32-g++ yok — atlandı)"
fi
echo "Bitti: ./thanos $( [ -f thanos.exe ] && echo './thanos.exe' )"
./thanos --info
