@echo off
rem multiclient_guard/DEV — Windows (MSVC x64) gerçek ölçüm derlemesi
rem Kullanım: VS x64 Native Tools Command Prompt -> build_windows.bat
set SRC=src
set CORE=src\core
cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 ^
   /I include ^
   %SRC%\main.cpp %CORE%\metrics.cpp %CORE%\vm_detect.cpp %CORE%\anti_debug.cpp ^
   %CORE%\anticheat_deep.cpp %CORE%\disasm_guard.cpp ^
   %CORE%\hook_scan.cpp %CORE%\env_check.cpp %CORE%\inject_guard.cpp ^
   %CORE%\hwid.cpp %CORE%\multiclient.cpp %CORE%\process_inspect.cpp ^
   %CORE%\pe_file.cpp %CORE%\emu_preview.cpp ^
   %CORE%\rule_engine.cpp %CORE%\report.cpp %CORE%\sig_scan.cpp ^
   %CORE%\self_guard.cpp %CORE%\config.cpp %CORE%\kernel_bridge.cpp ^
   %CORE%\selftest.cpp ^
   %CORE%\hardcore_table.cpp ^
   /Fe:build\mcg.exe ^
   /link advapi32.lib ole32.lib oleaut32.lib wbemuuid.lib iphlpapi.lib user32.lib psapi.lib wtsapi32.lib
echo OK -^> build\mcg.exe
