@echo off
rem UIManager — Windows derlemesi (MSVC)
cd /d "%~dp0"
python tools\embed.py
if not exist bin mkdir bin
cl /utf-8 /std:c++17 /EHsc /O2 src\main.cpp /Fe:bin\UIManager.exe ws2_32.lib shell32.lib
echo OK: bin\UIManager.exe uretildi.
