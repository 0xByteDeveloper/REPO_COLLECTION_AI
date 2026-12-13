#!/bin/sh
# multiclient_guard/DEV — Linux geliştirme derlemesi (Windows dışı: SIM modu)
# Windows gerçek derleme için: build_windows.bat (MSVC) veya CMake + MinGW
set -e
DEV="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$DEV/build"
g++ -std=c++17 -O2 -Wall -I"$DEV/include" \
    "$DEV/src/main.cpp" \
    "$DEV/src/core/metrics.cpp" \
    "$DEV/src/core/vm_detect.cpp" \
    "$DEV/src/core/anti_debug.cpp" \
    "$DEV/src/core/anticheat_deep.cpp" \
    "$DEV/src/core/disasm_guard.cpp" \
    "$DEV/src/core/hook_scan.cpp" \
    "$DEV/src/core/env_check.cpp" \
    "$DEV/src/core/inject_guard.cpp" \
    "$DEV/src/core/hwid.cpp" \
    "$DEV/src/core/multiclient.cpp" \
    "$DEV/src/core/process_inspect.cpp" \
    "$DEV/src/core/pe_file.cpp" \
    "$DEV/src/core/emu_preview.cpp" \
    "$DEV/src/core/rule_engine.cpp" \
    "$DEV/src/core/report.cpp" \
    "$DEV/src/core/sig_scan.cpp" \
    "$DEV/src/core/self_guard.cpp" \
    "$DEV/src/core/config.cpp" \
    "$DEV/src/core/kernel_bridge.cpp" \
    "$DEV/src/core/selftest.cpp" \
    "$DEV/src/core/hardcore_table.cpp" \
    -o "$DEV/build/mcg" -pthread
echo "OK -> $DEV/build/mcg"
