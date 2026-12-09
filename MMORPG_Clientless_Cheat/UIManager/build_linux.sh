#!/usr/bin/env bash
# UIManager — Linux derlemesi
set -e
cd "$(dirname "$0")"
python3 tools/embed.py   # veri + HTML gom (kaynak degistiyse)
mkdir -p bin
g++ -std=c++17 -O2 -Wall src/main.cpp -o bin/UIManager
echo "OK: bin/UIManager uretildi. Calistirmak icin: ./bin/UIManager"
