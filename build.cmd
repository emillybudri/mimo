@echo off
rem Mimo - (c) 2026 Emilly Budri - MIT License - https://github.com/emillybudri/mimo
setlocal enabledelayedexpansion
cd /d "%~dp0"
if not exist dist mkdir dist
set FILES=
for %%f in (src\*.cpp src\widgets\*.cpp) do set FILES=!FILES! %%f
zig c++ -target x86_64-windows-gnu -std=c++17 -O2 -s -municode -fno-exceptions -fno-rtti -static ^
    -Wall -Wextra -Wl,--subsystem,windows ^
    -o dist\mimo.exe %FILES% res\mimo.rc ^
    -ld2d1 -ldwrite -lwindowscodecs -lole32 -luser32 -lgdi32 -lshell32 -luuid -liphlpapi
if errorlevel 1 exit /b 1
echo dist\mimo.exe
