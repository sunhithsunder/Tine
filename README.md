# Tine

**Drum tuning for Windows x64 · VST3 audio effect · Version 1.0.0**

Tine listens for drum hits and moves their pitched resonances toward a key or scale you choose. Use it on a single 808, a rack of toms or a stereo drum loop. It keeps the original samples and MIDI mapping intact.

**[Download the Windows installer (.exe)](Tine-Setup-1.0-x64.exe?raw=true)** · [Hear the before-and-after demo](Listen.wav?raw=true) · [Read the test results](Checks.txt)

![Tine showing a kick detected at 52 Hz and shifted toward A in D minor](Tine.png)

The [eight-second demo](Listen.wav) plays the same two bars twice. The first four seconds are dry. The next four use **D · Root + 5th** at the same gain.

> **Compatibility** — This unsigned build passed the included Windows VST3 test host. Ableton's scanner failed to start with Windows error 623 on the test machine, so loading inside Live 12 Suite is still unverified. Tine adds about **44 ms** of latency.

## Install in Ableton Live 12

1. Close Live and any other audio hosts. [Download Tine-Setup-1.0-x64.exe](Tine-Setup-1.0-x64.exe?raw=true). This single file includes the plug-in.
2. Double-click the EXE, choose **Install** and approve the Windows administrator prompt. Setup installs Tine for all users and verifies the installed file.
3. When you see **Tine is installed**, click **Done**. Open Live and go to **Settings → Plug-Ins**.
4. Enable **Use VST3 Plug-In System Folder**, click **Rescan**, then search for **Tine** under **Plug-Ins**.

The installer is unsigned, so Windows may show an unknown publisher warning. The SHA-256 for the installer in this repository is `9444bec77052eeaf512346228a07ae6b45bc9aeafa2eb000a6dd45a76e27cc6f`.

**Already installed?** If setup finds the same version, close the window to keep it. To uninstall, close Live, run the same EXE again, click **Remove** and confirm. Setup leaves other builds and unrelated files alone.

**Manual installation** — If you prefer to copy the plug-in yourself, extract [the original Windows ZIP](Tine-1.0-Windows-x64.zip?raw=true). Copy the entire `VST3\Tine.vst3` folder into `C:\Program Files\Common Files\VST3\`, then follow steps 3 and 4 above. Only install one copy.

## Tune your first track

| Source | Where to put Tine |
| --- | --- |
| Audio clip or drum loop | Drag Tine onto the audio track. Try it before reverb and delay. |
| MIDI drum track | Place Tine **after** Drum Rack, Simpler or another instrument so it receives audio. |
| One Drum Rack pad | Open the pad's device chain and place Tine directly after its instrument. The other pads stay untouched. |

For a song in **D minor**, try this first.

1. Loop a few bars and select **D** in the note grid.
2. For a kick that should land on D, select **Root** and set **Tuning** to **100%**. For a full kit, try **Minor** with **70%** tuning to keep more of the pitch differences between drums.
3. Start with **Output** at **−3 dB**. Watch the peak meter, then match the playback level by ear. Tine has no limiter.
4. Watch **Detected**, **Target** and **Shift**. Click **Active** to compare with bypass. If the tail sounds unstable, lower **Sensitivity** or process individual pads.

### Starting settings

| Material | Scale | Tuning | Sensitivity |
| --- | --- | ---: | ---: |
| Long kick or 808 | Root | 100% | 55% |
| Toms | Minor or Major | 70–90% | 55% |
| Mixed drum loop | Root + 5th | 60–80% | 45% |

### Controls and display

- **Key** sets the root note. Short bars under notes show the other pitches allowed by the selected scale.
- **Scale** chooses the closest allowed note. **Root** uses the selected note in any octave. **Root + 5th** adds its perfect fifth. **Minor** uses natural minor. **Major** uses the major scale. **Chromatic** allows all 12 notes regardless of the key.
- **Tuning** sets how far the resonance moves. At 0% the pitch stays unchanged. At 100% the engine aims for the displayed target.
- **Sensitivity** controls how readily Tine follows quiet hits and secondary resonances. Raise it for missed soft hits or lower it for bleed.
- **Output** adjusts gain from −18 to +6 dB. Hold **Shift** while dragging a fader for finer changes. Double-click a fader to reset it.
- **Hit Monitor** marks attacks on the waveform and estimates the dominant drum type. **Detected** shows the measured pitch, **Target** shows the full destination, and **Shift** shows the requested correction in cents at the current tuning strength. A dash indicates no reliable pitch. Tine uses A = 440 Hz and displays MIDI note 60 as C3.
- **Active** toggles internal bypass. The controls support host automation and save with the session.

## Troubleshooting

| Symptom | What to try |
| --- | --- |
| Tine is missing from Live | Check that the installed file ends in `Tine.vst3\Contents\x86_64-win\Tine.vst3`. Keep only one installed copy. Enable the VST3 system folder and rescan. |
| Pads feel late | Remove Tine while recording pads and add it back for playback. Internal bypass keeps the delay for comparison. Leave delay compensation enabled when mixing. |
| A hi-hat shows no note | Broadband noise often has no stable pitch. Tine leaves most cymbal wash and attack noise alone. |
| A low tom reads as a kick | The drum label is an estimate. Tuning follows the measured resonance. Use a separate pad chain for precise control. |
| Fast rolls or layered drums sound uneven | Reduce Tuning or Sensitivity. Tine tracks up to six resonances around 25–900 Hz. It cannot isolate every drum in a mixed recording or identify drum-machine models. |

## Build and test

Install Visual Studio 2022 with **Desktop development with C++** and the Windows SDK. From an **x64 Native Tools Command Prompt**, open the repository root and run

```bat
Source\build.cmd
```

The script compiles [the VST3 module](Source/tine.cpp) to `Source\build\Tine.vst3` and runs [the test host](Source/check.cpp). The audio engine lives in [engine.h](Source/engine.h) and the native Windows editor in [editor.h](Source/editor.h).

To build the single-file installer from the repository, run `Source\Setup\build.cmd` in the same prompt. It embeds the bundled VST3 from `VST3\Tine.vst3\Contents\x86_64-win\Tine.vst3` and writes the EXE to `Source\build`. To package a new local build, replace that bundled binary first. The [setup tests](Source/Setup/test.h) compare the embedded bytes and check install, reinstall, removal, locked files and conflicting versions in a temporary folder. They do not install anything into Program Files.

The [test log](Checks.txt) covers all 12 roots, mono and stereo signals, simultaneous tones, bypass, parameter recall and editor controls. The compiled module also processed 80 local 606, 707, 808 and 909 one-shots. The commercial samples are excluded. [demo.cpp](Source/demo.cpp) synthesizes the included demo.

[Installation guide](START-HERE.txt) · [Ableton's Windows VST guide](https://help.ableton.com/hc/en-us/articles/209071729-Using-VST-plug-ins-on-Windows) · [Live 12 device chains](https://www.ableton.com/en/manual/working-with-instruments-and-effects/)
