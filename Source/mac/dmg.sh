#!/bin/bash
# Build a read-only disk image from the universal Mac archive.
set -euo pipefail
cd "$(dirname "$0")/../.."
input="${1:-VST3/macOS/Tine-macOS-universal.zip}"
out="$PWD/Source/build/mac"
mkdir -p "$out"
tmp=$(mktemp -d "$out/image.XXXXXXXX")
mkdir "$tmp/root" "$tmp/image" "$tmp/resources"
ditto -x -k "$input" "$tmp/root"
bundle="$tmp/root/Tine.vst3"
test -x "$bundle/Contents/MacOS/Tine"
lipo "$bundle/Contents/MacOS/Tine" -verify_arch arm64 x86_64
codesign --verify --strict --all-architectures "$bundle"
version=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$bundle/Contents/Info.plist")
[[ "$version" =~ ^[0-9]+[.][0-9]+[.][0-9]+$ ]]
# Package the bundle alone, with no installer scripts or relocation.
mkdir "$tmp/payload"
ditto "$bundle" "$tmp/payload/Tine.vst3"
id=com.tineaudio.tine.vst3.pkg
pkgbuild --root "$tmp/payload" --install-location /Library/Audio/Plug-Ins/VST3 \
  --identifier "$id" --version "$version" --ownership recommended "$tmp/TineComponent.pkg"
cat > "$tmp/resources/Welcome.txt" <<EOF
Tine    /    Drum tuner                                      $version

This installer adds Tine to the VST3 folder for all users on this Mac.
It works on Apple Silicon and Intel Macs.

Quit your audio software before continuing. If you previously installed
Tine in your user Library, remove that copy to avoid duplicate entries.

Install location
/Library/Audio/Plug-Ins/VST3/Tine.vst3

This Mac test build is not notarized.
EOF
cat > "$tmp/resources/Finish.txt" <<'EOF'
Tine is installed.

Open your audio software and rescan your VST3 plug-ins.
Put Tine on a drum track or after your drum instrument.

Try Root + 5th on a loop. Click Active to compare the two versions.
EOF
cat > "$tmp/Distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
 <title>Tine</title>
 <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
 <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
 <volume-check><allowed-os-versions><os-version min="11.0"/></allowed-os-versions></volume-check>
 <welcome file="Welcome.txt" mime-type="text/plain"/>
 <conclusion file="Finish.txt" mime-type="text/plain"/>
 <choices-outline><line choice="tine"/></choices-outline>
 <choice id="tine" title="Tine VST3" visible="false"><pkg-ref id="$id"/></choice>
 <pkg-ref id="$id" version="$version" onConclusion="none">TineComponent.pkg</pkg-ref>
</installer-gui-script>
EOF
productbuild --distribution "$tmp/Distribution.xml" --resources "$tmp/resources" \
  --package-path "$tmp" "$tmp/image/Install Tine.pkg"
cat > "$tmp/image/Read Me.txt" <<EOF
Tine $version for macOS    /    Apple Silicon and Intel

Quit your audio software. Double-click Install Tine.pkg and follow
the prompts. Installation requires an administrator account.

Already installed the ZIP? Keep one copy of Tine. Remove any previous
user copy from ~/Library/Audio/Plug-Ins/VST3 before installing.

The Mac test build is ad hoc signed. The installer is unsigned and has
not been notarized by Apple. If macOS blocks it, see the source build
instructions at https://github.com/sunhithsunder/Tine/blob/main/MACOS.md

When installation is complete, eject the disk image. Rescan VST3
plug-ins in your audio software and search for Tine. On a MIDI track,
put it after the drum instrument.

To uninstall, quit your audio software and move the following bundle
to the Trash in Finder using Shift + Command + G.

/Library/Audio/Plug-Ins/VST3/Tine.vst3
EOF
hdiutil create -quiet -fs HFS+ -volname "Tine" -format UDZO -srcfolder "$tmp/image" "$tmp/Tine.dmg"
hdiutil verify "$tmp/Tine.dmg"
mv "$tmp/Tine.dmg" "$out/Tine.dmg"
(cd "$out"; shasum -a 256 Tine.dmg | tee Tine.dmg.sha256)
