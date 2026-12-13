# Tine on Mac

The same `Tine.vst3` works on Apple Silicon (arm64) and Intel (x86_64). The build targets macOS 11 or later. Check that your version of Live also supports your version of macOS.

[Download Tine-macOS-universal.zip](https://github.com/sunhithsunder/Tine/raw/main/VST3/macOS/Tine-macOS-universal.zip)

![Tine on macOS](Tine-mac.png)

## Installing the test build

1. Quit Live and unzip `Tine-macOS-universal.zip`. If you downloaded a GitHub Actions artifact, unzip the outer archive first.
2. In Finder, press **Shift + Command + G** and paste `~/Library/Audio/Plug-Ins/VST3/`. Create the VST3 folder if it's missing.
3. Drag **Tine.vst3** into that folder. Keep the bundle intact. If you already have a copy in the system VST3 folder, keep just one.
4. Open Live and go to **Settings → Plug-Ins**. Enable **Use VST3 Plug-In System Folders**, rescan and search for Tine.

Try a kick on an audio track or put Tine after Drum Rack on a MIDI track. Pick a key and switch between **Root** and **Root + 5th** while the loop plays. Click **Active** to compare the result with the original. Tine adds about 44 ms of delay.

The test build has an ad hoc signature. It hasn't been signed with a Developer ID or notarized by Apple, so macOS may block a downloaded copy. If that happens, you can build from source on your Mac using the steps below.

To remove Tine, quit Live and move the installed Tine.vst3 bundle to the Trash.

[Ableton's guide to VST3 on macOS](https://help.ableton.com/hc/en-us/articles/209068929-Using-AU-and-VST-plug-ins-on-macOS)

## Building it yourself

With Xcode Command Line Tools installed, open Terminal in the project folder and run

```sh
bash Source/mac/build.sh
```

The script compiles both architectures, checks the signature and runs the plug-in in a small native test host. It leaves the archive, a checksum and an editor screenshot in `Source/build/mac/`. The script never installs the plug-in or changes system settings.

The [Mac workflow](.github/workflows/macos.yml) builds and tests the universal archive independently on Apple Silicon and Intel. The tests cover mono and stereo processing, all the scales, host automation, saving and restoring settings, editor drawing, mouse input and resizing. Loading a real Live Set remains a separate check.

The ZIP above passed the [Apple Silicon tests](https://github.com/sunhithsunder/Tine/actions/runs/49145524719/job/151180178494) and a [second run of the same ZIP on Intel](https://github.com/sunhithsunder/Tine/actions/runs/49146068486/job/151181911914).

SHA-256 of the Mac ZIP  
`9a1af7f40452156158c3af26a632aa693bfb6d53f31280735e598925848bd3eb`
