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
    src/metrics/family_d2firmware.cpp
    src/metrics/family_d2wmi.cpp
    src/metrics/family_d2sysinfo.cpp
    src/wall/wall.cpp
    src/wall/wall2.cpp
    src/harden/obfuscate.cpp
    src/harden/crc.cpp
    src/mod4/vmrealpc.cpp
    src/mod4/vmxpatch_text.cpp
    src/mod4/shellbuild.cpp
    src/mod4/shellrun.cpp
    src/mod4/gmeasure.cpp
)
target_include_directories(vmd_core PUBLIC include)

# EXE kılığı (2.2): algılayıcı CLI + duvar.
add_executable(vmd_scan src/dispatch/exe_main.cpp)
target_link_libraries(vmd_scan PRIVATE vmd_core)

# DLL kılığı (2.1): DllMain sessiz karar + kapı.
add_library(vmd_guard SHARED src/dispatch/dll_main.cpp)
target_link_libraries(vmd_guard PRIVATE vmd_core)
set_target_properties(vmd_guard PROPERTIES PREFIX "")

# 2.1 inject provası: native konak (vmd_guard.dll'i LoadLibrary ile yükler).
if (WIN32)
    add_executable(vmd_host tests/host_inject.cpp)
    target_link_libraries(vmd_host PRIVATE vmd_core)
endif()

# Mod 4 — VM_REALPC_controlmanager (D5-1..6): x1 paneli + 3 katman yama motoru.
# Windows'ta vmrun/vmx/vmem zinciri canlı; Linux'ta vmxpatch/audit/selftest kanalı.
add_executable(vmd_realpc src/dispatch/realpc_main.cpp src/mod4/guestfix.cpp src/mod4/shellbuild.cpp src/mod4/shellrun.cpp src/mod4/gmeasure.cpp)
target_link_libraries(vmd_realpc PRIVATE vmd_core)

# D20: PID ile hedef konsol okuyucu (ZBX gerçek-VM testleri; Windows-only).
if (WIN32)
    add_executable(conread tools/conread.cpp)
    target_link_libraries(conread PRIVATE vmd_core)
endif()

# Test (motor duman testi — Linux'ta canlı kanallarla koşar).
enable_testing()
add_executable(vmd_test tests/test_engine.cpp)
target_link_libraries(vmd_test PRIVATE vmd_core)
add_test(NAME engine-smoke COMMAND vmd_test)
add_test(NAME mod4-selftest COMMAND vmd_realpc selftest)

# Windows özel: /DYNAMICBASE /NXCOMPAT; sürüm kaynağı (D2).
if (MSVC)
    target_compile_options(vmd_core PUBLIC /W4)
    target_compile_definitions(vmd_core PUBLIC _WIN32_WINNT=0x0A00 WINVER=0x0A00)
    # VMXh backdoor (MSVC x64): MASM çevirisi + VMD_HAVE_MASM
    enable_language(ASM_MASM)
    target_sources(vmd_core PRIVATE src/metrics/vmd_backdoor_x64.asm)
    target_compile_definitions(vmd_core PRIVATE VMD_HAVE_MASM=1)
    target_link_libraries(vmd_core PUBLIC ole32 oleaut32 wbemuuid iphlpapi advapi32 shell32)  # shell32: SHGetFolderPathW (Mod4 inventory)
    # Mod 4: advapi32 (SeDebugPrivilege) + psapi (process imgeleri)
    target_link_libraries(vmd_realpc PRIVATE advapi32 psapi)
elseif (WIN32)
    # MinGW: COM/WMI + iphlpapi; _WIN32_WINNT gereksinimi
    target_compile_definitions(vmd_core PUBLIC _WIN32_WINNT=0x0A00 WINVER=0x0A00)
    target_link_libraries(vmd_core PUBLIC ole32 oleaut32 wbemuuid iphlpapi ws2_32)
    target_link_libraries(vmd_realpc PRIVATE advapi32 psapi)
endif()
