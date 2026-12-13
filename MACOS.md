# Tine on Mac

The same `Tine.vst3` works on Apple Silicon (arm64) and Intel (x86_64). The build targets macOS 11 or later. Check that your version of Live also supports your version of macOS.

[Download Tine.dmg](https://github.com/sunhithsunder/Tine/raw/main/VST3/macOS/Tine.dmg) · [Manual install ZIP](https://github.com/sunhithsunder/Tine/raw/main/VST3/macOS/Tine-macOS-universal.zip)

![Tine on macOS](Tine-mac.png)

## Installing the test build

If you installed Tine from the ZIP, you already have the same plug-in. To switch to the installer, quit Live and remove the old copy from your user Library first.

1. Quit Live and open **Tine.dmg**.
2. Double-click **Install Tine.pkg**. Follow the prompts and enter an administrator password when asked. The package installs `/Library/Audio/Plug-Ins/VST3/Tine.vst3` for all users.
3. Eject the Tine disk image. Open Live, go to **Settings → Plug-Ins**, enable **Use VST3 Plug-In System Folders** and rescan. Search for Tine.

For a single-user install, unzip the manual download. In Finder, press **Shift + Command + G** and paste `~/Library/Audio/Plug-Ins/VST3/`. Create the VST3 folder if needed and drag **Tine.vst3** into it. Keep just one installed copy.

Try a kick on an audio track or put Tine after Drum Rack on a MIDI track. Pick a key and switch between **Root** and **Root + 5th** while the loop plays. Click **Active** to compare the result with the original. Tine adds about 44 ms of delay.

The installer is unsigned. The plug-in has an ad hoc signature. It hasn't been signed with a Developer ID or notarized by Apple, so macOS may block a downloaded copy. If that happens, you can build from source on your Mac using the steps below.

To remove Tine, quit Live and move the installed Tine.vst3 bundle to the Trash.

[Ableton's guide to VST3 on macOS](https://help.ableton.com/hc/en-us/articles/209068929-Using-AU-and-VST-plug-ins-on-macOS)

## Building it yourself

With Xcode Command Line Tools installed, open Terminal in the project folder and run

```sh
bash Source/mac/build.sh
```

The script compiles both architectures, checks the signature and runs the plug-in in a small native test host. It leaves the archive, a checksum and an editor screenshot in `Source/build/mac/`. The script never installs the plug-in or changes system settings.

To make a disk image from your own build, run `bash Source/mac/dmg.sh Source/build/mac/Tine-macOS-universal.zip` from the project folder. The script writes `Source/build/mac/Tine.dmg`.

The [Mac workflow](.github/workflows/macos.yml) builds and tests the universal archive independently on Apple Silicon and Intel. The tests cover mono and stereo processing, all the scales, host automation, saving and restoring settings, editor drawing, mouse input and resizing. Loading a real Live Set remains a separate check.

The ZIP above passed the [Apple Silicon tests](https://github.com/sunhithsunder/Tine/actions/runs/49145524719/job/151180178494) and a [second run of the same ZIP on Intel](https://github.com/sunhithsunder/Tine/actions/runs/49146068486/job/151181911914).

SHA-256 of the Mac ZIP  
`9a1af7f40452156158c3af26a632aa693bfb6d53f31280735e598925848bd3eb`

The [disk image tests](https://github.com/sunhithsunder/Tine/actions/runs/49146843114) mounted the same DMG on Apple Silicon and Intel, installed the package and compared its files with the original VST3. Both machines ran the native test host against the installed plug-in.

SHA-256 of Tine.dmg  
`840e49e3ea3935b7f296a13279c52ea3b22a4ad32edee26c8c0f1b49d60730c2`
