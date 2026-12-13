cmake_minimum_required(VERSION 3.15)
project(multiclient_guard_dev LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(mcg
    src/main.cpp
    src/core/metrics.cpp
    src/core/vm_detect.cpp
    src/core/anti_debug.cpp
    src/core/anticheat_deep.cpp
    src/core/disasm_guard.cpp
    src/core/hook_scan.cpp
    src/core/env_check.cpp
    src/core/inject_guard.cpp
    src/core/hwid.cpp
    src/core/multiclient.cpp
    src/core/process_inspect.cpp
    src/core/pe_file.cpp
    src/core/emu_preview.cpp
    src/core/rule_engine.cpp
    src/core/report.cpp
    src/core/sig_scan.cpp
    src/core/self_guard.cpp
    src/core/config.cpp
    src/core/kernel_bridge.cpp
    src/core/selftest.cpp
    src/core/hardcore_table.cpp
)

if(MSVC)
    target_link_libraries(mcg PRIVATE advapi32 ole32 oleaut32 wbemuuid iphlpapi user32 psapi wtsapi32)
else()
    target_link_libraries(mcg PRIVATE pthread)
endif()

target_include_directories(mcg PRIVATE include)
