#!/usr/bin/env bash
# DEEP — Linux derlemesi
set -e
cd "$(dirname "$0")"
mkdir -p bin
g++ -std=c++17 -O2 -Wall src/main.cpp -o bin/DEEP
echo "OK: bin/DEEP uretildi. Calistirmak icin: ./bin/DEEP"
