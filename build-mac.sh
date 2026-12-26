#!/usr/bin/env sh
# Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
set -eu
cd "$(dirname "$0")"
app=dist/Mimo.app
archs=${ARCHS:-"arm64 x86_64"}
version=$(sed -n 's/.*"FileVersion", "\([^"]*\)".*/\1/p' res/mimo.rc)
rm -rf "$app" dist/mimo.iconset
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" dist/mimo.iconset

# shellcheck disable=SC2046
xcrun clang++ $(printf -- "-arch %s " $archs) -mmacosx-version-min=13.0 -std=c++17 -Os -fobjc-arc -fno-exceptions -fno-rtti \
    -Wall -Wextra -Wno-unused-parameter -Wl,-dead_strip \
    -o "$app/Contents/MacOS/mimo" src/mac/*.mm src/theme.cpp src/util.cpp src/widgets.cpp src/widgets/*.cpp \
    -framework Cocoa -framework CoreText -framework CoreServices -framework ImageIO -framework IOKit -framework IOSurface \
    -framework ServiceManagement -framework UniformTypeIdentifiers
strip -x "$app/Contents/MacOS/mimo"

for size in 16 32 128 256; do
    sips -z $size $size docs/icone.png --out dist/mimo.iconset/icon_${size}x${size}.png >/dev/null
done
for size in 16 32 128; do
    sips -z $((size * 2)) $((size * 2)) docs/icone.png --out dist/mimo.iconset/icon_${size}x${size}@2x.png >/dev/null
done
iconutil -c icns -o "$app/Contents/Resources/mimo.icns" dist/mimo.iconset
rm -rf dist/mimo.iconset

sed "s/@VERSION@/$version/" res/Info.plist >"$app/Contents/Info.plist"
cp LICENSE "$app/Contents/Resources/LICENSE"
codesign --force --sign - "$app"
echo "$app"
