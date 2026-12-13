#!/bin/bash
# Run with bash Source/mac/build.sh from a Mac with Xcode Command Line Tools.
set -euo pipefail
cd "$(dirname "$0")/.."
export MACOSX_DEPLOYMENT_TARGET=11.0
out="$PWD/build/mac"
mkdir -p "$out"
work=$(mktemp -d "$out/stage.XXXXXXXX")
bundle="$work/Tine.vst3"
mkdir -p "$bundle/Contents/MacOS"
cp mac/Info.plist "$bundle/Contents/Info.plist"
plutil -lint "$bundle/Contents/Info.plist"
binary="$bundle/Contents/MacOS/Tine"
flags=(-std=c++17 -O3 -fvisibility=hidden -fvisibility-inlines-hidden -arch arm64 -arch x86_64)
xcrun clang++ "${flags[@]}" -c tine.cpp -o "$work/tine.o"
xcrun clang++ "${flags[@]}" -fobjc-arc -c mac/cocoa.mm -o "$work/cocoa.o"
xcrun clang++ -bundle -arch arm64 -arch x86_64 "$work/tine.o" "$work/cocoa.o" -framework AppKit -framework CoreGraphics -o "$binary"
codesign --force --sign - --timestamp=none "$bundle"
lipo -verify_arch arm64 x86_64 "$binary"
codesign --verify --strict --all-architectures --verbose=2 "$bundle"
lipo -info "$binary"
# Publish the complete bundle in one archive so macOS permissions survive transport.
ditto -c -k --keepParent --norsrc "$bundle" "$out/Tine-macOS-universal.zip"
mkdir "$work/unpacked"
ditto -x -k "$out/Tine-macOS-universal.zip" "$work/unpacked"
cmp "$binary" "$work/unpacked/Tine.vst3/Contents/MacOS/Tine"
bash mac/test.sh "$work/unpacked"
cp "$work/unpacked/Tine-mac.png" "$out/Tine-mac.png"
cd "$out"
shasum -a 256 Tine-macOS-universal.zip > SHA256SUMS
cat SHA256SUMS
echo "Tested bundle available at $bundle"
