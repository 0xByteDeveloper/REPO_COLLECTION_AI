# vmd — DEV C++ projesi (REPO_COLLECTION_AI/virtualmachine_detect/DEV)
# Hedef: Windows 7/10/11 x64 (MSVC/clang-cl/MinGW) birincil; Linux x64 geliştirme doğrulaması.
cmake_minimum_required(VERSION 3.16)
project(vmd LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(vmd_core STATIC
    src/engine/engine.cpp
    src/engine/report.cpp
    src/metrics/metrics.cpp
    src/metrics/family_cpuid.cpp
    src/metrics/family_ioport.cpp
    src/metrics/family_timing.cpp
    src/metrics/family_descriptor.cpp
    src/metrics/family_registry.cpp
    src/metrics/family_firmware.cpp
    src/metrics/family_mac.cpp
    src/metrics/family_artifacts.cpp
    src/metrics/family_processes.cpp
    src/metrics/family_disk.cpp
    src/metrics/family_kernel.cpp
    src/metrics/family_sandbox.cpp
    src/metrics/family_generated.cpp
    src/wall/wall.cpp
    src/harden/obfuscate.cpp
    src/harden/crc.cpp
)
target_include_directories(vmd_core PUBLIC include)

# EXE kılığı (2.2): algılayıcı CLI + duvar.
add_executable(vmd_scan src/dispatch/exe_main.cpp)
target_link_libraries(vmd_scan PRIVATE vmd_core)

# DLL kılığı (2.1): DllMain sessiz karar + kapı.
add_library(vmd_guard SHARED src/dispatch/dll_main.cpp)
target_link_libraries(vmd_guard PRIVATE vmd_core)
set_target_properties(vmd_guard PROPERTIES PREFIX "")

# Test (motor duman testi — Linux'ta canlı kanallarla koşar).
enable_testing()
add_executable(vmd_test tests/test_engine.cpp)
target_link_libraries(vmd_test PRIVATE vmd_core)
add_test(NAME engine-smoke COMMAND vmd_test)

# Windows özel: /DYNAMICBASE /NXCOMPAT; sürüm kaynağı (D2).
if (MSVC)
    target_compile_options(vmd_core PUBLIC /W4)
endif()
