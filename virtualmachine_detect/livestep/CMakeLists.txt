# ============================================================================
#  livestep — MOD 3: LIVESTEP (MVP_GOD engine — UI'sız konsol kılığı)
#  "Dosyayı AÇMADAN process belleği gibi gör/editle/koş (Unicorn+stack)"
#  Derleme: cmake -B build && cmake --build build
#  Çalıştırma: ./build/livestep  →  load <exe>  →  mem/disasm/edit/run
# ============================================================================
cmake_minimum_required(VERSION 3.16)
project(livestep LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (NOT MSVC)
    add_compile_options(-Wno-unused-parameter)
endif()

set(_TP ${CMAKE_CURRENT_SOURCE_DIR}/third_party)

# ---- motor: MVP_GOD engine/ (mapper + sim K0-K10 + emulate Unicorn) --------
add_library(godsim_core STATIC
    engine/core/log.cpp
    engine/core/util.cpp
    engine/format/pe.cpp
    engine/format/elf.cpp
    engine/format/image.cpp
    engine/mapper/mapper.cpp
    engine/emulate/emulator.cpp
    engine/emulate/apishim.cpp
    engine/sim/simtypes.cpp
    engine/sim/handles.cpp
    engine/sim/vmm.cpp
    engine/sim/vfs.cpp
    engine/sim/pebteb.cpp
    engine/sim/scheduler.cpp
    engine/sim/winsock.cpp
    engine/sim/trace2.cpp
    engine/sim/process.cpp
    engine/sim/explore.cpp
    engine/sim/godmode.cpp
    engine/sim/traceanalyst.cpp
    engine/sim/apicatalog.cpp
    engine/sim/apimonitor.cpp
    engine/sim/megamode.cpp
)
target_include_directories(godsim_core PUBLIC engine ${_TP}/include)

# ---- LIVESTEP REPL ------------------------------------------------------------
add_executable(livestep livestep_main.cpp)
target_link_libraries(livestep PRIVATE godsim_core
    ${_TP}/lib/libunicorn.so ${_TP}/lib/libcapstone.so pthread dl)
set_target_properties(livestep PROPERTIES BUILD_RPATH "${_TP}/lib" INSTALL_RPATH "${_TP}/lib")
