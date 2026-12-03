#!/usr/bin/env sh
# Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
set -eu
cd "$(dirname "$0")"
mkdir -p dist
zig c++ -target x86_64-windows-gnu -std=c++17 -O2 -s -municode -fno-exceptions -fno-rtti -static \
    -Wall -Wextra -Wl,--subsystem,windows \
    -o dist/mimo.exe src/*.cpp src/widgets/*.cpp res/mimo.rc \
    -ld2d1 -ldwrite -lwindowscodecs -lole32 -luser32 -lgdi32 -lshell32 -luuid -liphlpapi
echo "dist/mimo.exe"
