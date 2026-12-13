#!/bin/bash
set -euo pipefail
work="$1"
cd "$(dirname "$0")/.."
xcrun clang++ -std=c++17 -O2 -c check.cpp -o "$work/check.o"
xcrun clang++ -std=c++17 -O2 -fobjc-arc mac/test.mm "$work/check.o" -framework AppKit -framework CoreFoundation -o "$work/check"
cd "$work"
echo "Testing $(uname -m) host"
codesign --verify --strict --all-architectures Tine.vst3
./check
