@echo off
rem multiclient_guard/DEV — Windows (MSVC x64) gerçek ölçüm derlemesi
rem Kullanım: VS x64 Native Tools Command Prompt -> build_windows.bat
set SRC=src
set CORE=src\core
cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 ^
   /I include ^
   %SRC%\main.cpp %CORE%\metrics.cpp %CORE%\vm_detect.cpp %CORE%\anti_debug.cpp ^
   %CORE%\hwid.cpp %CORE%\multiclient.cpp %CORE%\process_inspect.cpp ^
   %CORE%\pe_file.cpp %CORE%\emu_preview.cpp ^
   /Fe:build\mcg.exe ^
   /link advapi32.lib ole32.lib oleaut32.lib wbemuuid.lib iphlpapi.lib user32.lib psapi.lib
echo OK -^> build\mcg.exe
