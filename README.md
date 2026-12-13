# Tine

I wanted to be able to drop a drum loop into Ableton, pick the key of the song and hear how it’d sound without tuning every sample by hand. That’s what Tine does. It’s a VST3 effect for Windows.

[Download Tine for Windows x64](https://github.com/sunhithsunder/Tine/releases/latest/download/tine.exe)

[Listen to the same loop twice](Listen.wav?raw=true). Tine comes in at **0:04**. Listen to the tail of the kick. With **Root + 5th** selected in the key of D, the drums can land on either D or A.

![Tine bringing a 52 Hz hit up to A in D minor](Tine.png)

## Getting it running in Live 12

This build passed the [standalone tests](Checks.txt). I haven’t verified it in Live 12 Suite yet because Ableton’s scanner stopped with Windows error 623 before it could check Tine.

Close Live, open `tine.exe` and choose **Install**. If you already have 1.0 or 1.1, choose **Update**. Windows will ask for administrator access and may show “Unknown publisher” because the installer is unsigned.

If you used the Kit page in 1.1, bounce any parts you want to keep before updating. The new version keeps your main tuner settings and drops the per-hit edits.

Open Live again. Under **Settings → Plug-Ins**, turn on **Use VST3 Plug-In System Folder** and click **Rescan**. Search for Tine in the browser.

If you’re working with an audio loop, drop Tine straight onto the track. On a MIDI track, put it **after Drum Rack or Simpler**. If you only want to tune the kick, put it after the instrument on that pad’s chain.

## Where I’d start

Say the song’s in D minor and you like the kick, but the low end sounds off against the bass. Loop the two together, pick **D**, choose **Root** and turn **Tuning** all the way up. Click **Active** to compare it with the original. If you like the original pitch bend better, ease the tuning back until the tail sits right.

For a whole kit, I’d start with **Minor** and about **70%** tuning. That gives the toms room to play different notes. In the screenshot above, the kick is ringing at 52 Hz, just below A. Tine moves it up to A because that’s the closest note in D minor.

All the scales are in one dropdown. For a different feel, try **Dorian** or **Minor pentatonic**. If you only want the toms landing on D, F and A, pick **D**, choose [Custom](Custom.png) and leave just those three notes lit. Click the big **D** to transpose the pattern.

Use **Volume** at the top right to match the level when you compare. If the pitch jumps around during a busy fill, lower **Sensitivity** a little. Hi-hats and cymbals often have no steady note to tune.

If you play pads live, keep in mind that Tine adds about **44 ms** of delay. I’d record the part first and add Tine afterwards. Bypassing Tine keeps the delay.

<details>
<summary>Manual install, removal and checksum</summary>

For a manual install, download the source archive from [Releases](https://github.com/sunhithsunder/Tine/releases/latest), extract it and copy the whole `VST3\Tine.vst3` folder into `C:\Program Files\Common Files\VST3\`. Keep just one copy and rescan in Live.

To uninstall, close Live, open the same installer again and choose **Remove**.

Installer SHA-256  
`a31ec05f0e000f108ab95197f12038926bfea202eda03e349a2b2efc57463ddd`

</details>

<details>
<summary>Building from source</summary>

You’ll need Visual Studio 2022 with Desktop development with C++ and the Windows SDK. Open an x64 Native Tools Command Prompt in the repository root and run `Source\build.cmd`. It builds `Source\build\Tine.vst3` and runs the [test host](Source/check.cpp).

Start with [engine.h](Source/engine.h) for pitch tracking, [parameters.h](Source/parameters.h) for scales, [editor.h](Source/editor.h) for the interface or [demo.cpp](Source/demo.cpp) for the drum loop.

To build the installer, run `Source\Setup\build.cmd`. It packages the binary at `VST3\Tine.vst3\Contents\x86_64-win\Tine.vst3`. If you’ve changed the plug-in, copy your new build there first.

</details>
