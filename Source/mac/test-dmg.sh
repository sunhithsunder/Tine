#!/bin/bash
# Run only on a disposable GitHub-hosted Mac. Never replace an installed copy.
set -euo pipefail
[[ "${GITHUB_ACTIONS:-}" == true && "${RUNNER_ENVIRONMENT:-}" == github-hosted ]]
cd "$(dirname "$0")/../.."
dest="/Library/Audio/Plug-Ins/VST3/Tine.vst3"
[[ ! -e "$dest" && ! -L "$dest" ]]
tmp=$(mktemp -d "$RUNNER_TEMP/tine-test.XXXXXXXX")
mkdir "$tmp/mnt"
hdiutil verify "$1"
hdiutil attach -readonly -nobrowse -noautoopen -mountpoint "$tmp/mnt" "$1"
trap 'hdiutil detach "$tmp/mnt"' EXIT
test -s "$tmp/mnt/Read Me.txt"
pkg="$tmp/mnt/Install Tine.pkg"
test -s "$pkg"
sudo /usr/sbin/installer -pkg "$pkg" -target /
pkgutil --pkg-info com.tineaudio.tine.vst3.pkg
ditto -x -k VST3/macOS/Tine-macOS-universal.zip "$tmp/reference"
diff -qr "$tmp/reference/Tine.vst3" "$dest"
lipo "$dest/Contents/MacOS/Tine" -verify_arch arm64 x86_64
codesign --verify --strict --all-architectures "$dest"
ln -s "$dest" "$tmp/Tine.vst3"
bash Source/mac/test.sh "$tmp"
