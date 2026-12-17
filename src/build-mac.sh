#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
app=../吧啦.app
base="$app/Contents"
mkdir -p "$base/MacOS" "$base/Resources"
cp atlas.bin menu.txt "$base/Resources"
cp icon.icns "$base/Resources/Bala.icns"
cp Info.plist "$base"
clang -DBALA_NATIVE_PLATE -arch arm64 -arch x86_64 -mmacosx-version-min=12.0 -Wall -Wextra -O2 -fobjc-arc -framework Cocoa -framework QuartzCore -framework CoreGraphics -framework CoreVideo mac.m pet.c -o "$base/MacOS/Bala"
codesign --force --sign - "$app"
codesign --verify --deep --strict --verbose=2 "$app"
