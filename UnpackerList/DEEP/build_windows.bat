@echo off
rem DEEP - Windows derleme (MinGW-w64)
rem Gereksinim: x86_64-w64-mingw32-g++ (MSYS2: pacman -S mingw-w64-x86_64-gcc)
rem MSVC alternatifi (Visual Studio Geliştirici Komut Istemi):
rem   cl /utf-8 /std:c++17 /EHsc /O2 src\main.cpp /Fe:bin\DEEP.exe ws2_32.lib shell32.lib

setlocal
if not exist bin mkdir bin

where x86_64-w64-mingw32-g++ >nul 2>nul
if %errorlevel%==0 (
  x86_64-w64-mingw32-g++ -std=c++17 -O2 -static src\main.cpp -o bin\DEEP.exe -lws2_32 -lshell32
  goto done
)

where g++ >nul 2>nul
if %errorlevel%==0 (
  g++ -std=c++17 -O2 -static src\main.cpp -o bin\DEEP.exe -lws2_32 -lshell32
  goto done
)

echo HATA: MinGW-w64 (x86_64-w64-mingw32-g++ veya g++) bulunamadi.
echo MSYS2 kurulumu: https://www.msys2.org/  ^(pacman -S mingw-w64-x86_64-gcc^)
exit /b 1

:done
if exist bin\DEEP.exe (
  echo OK: bin\DEEP.exe uretildi.
) else (
  echo HATA: derleme basarisiz.
  exit /b 1
)
