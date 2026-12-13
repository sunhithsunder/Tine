# Tine

I wanted to be able to drop a drum loop into Ableton, pick the key of the song and hear how it’d sound without tuning every sample by hand. That’s what Tine does. It’s a VST3 effect for Windows.

[Download Tine 1.1 for Windows x64](Tine-Setup-1.1-x64.exe?raw=true)

[Listen to the same loop twice](Listen.wav?raw=true). Tine comes in at **0:04**. Listen to the tail of the kick. With **Root + 5th** selected in the key of D, the drums can land on either D or A.

![Tine bringing a 52 Hz hit up to A in D minor](Tine.png)

## Getting it running in Live 12

This build passed the [standalone tests](Checks.txt). I haven’t verified it in Live 12 Suite yet because Ableton’s scanner stopped with Windows error 623 before it could check Tine.

Close Live, open the installer and choose **Install**. If you already have the original 1.0 build, choose **Update**. Windows will ask for administrator access and may show “Unknown publisher” because the installer is unsigned.

Open Live again. Under **Settings → Plug-Ins**, turn on **Use VST3 Plug-In System Folder** and click **Rescan**. Search for Tine in the browser.

If you’re working with an audio loop, drop Tine straight onto the track. On a MIDI track, put it **after Drum Rack or Simpler**. If you only want to tune the kick, put it after the instrument on that pad’s chain.

## Where I’d start

Say the song’s in D minor and you like the kick, but the low end sounds off against the bass. Loop the two together, pick **D**, choose **Root** and turn **Tuning** all the way up. Click **Active** to compare it with the original. If you like the original pitch bend better, ease the tuning back until the tail sits right.

For a whole kit, I’d start with **Minor** and about **70%** tuning. That gives the toms room to play different notes. In the screenshot above, the kick is ringing at 52 Hz, just below A. Tine moves it up to A because that’s the closest note in D minor.

If you only want the toms landing on D, F and A, choose **Custom** and leave just those three notes lit. Click the big **D** to move the whole pattern to another key. You can also [start with a scale and edit it](Custom.png). The **Volume** slider at the top right works on both pages.

## Tuning one drum by ear

Say the kick sounds good but you want the snare a little lower. Open **Kit**, play a bar or two and click **Pause scan**. Tine keeps following the sounds it’s heard. Click the play button beside a row to check which hit you’re working on. A question mark means Tine’s guessing. Click the name to give it your own label.

![Kit with a kick set to A, a hi-hat suggestion and a snare down 65 cents](Kit.png)

Choose **Manual only** to leave the rest of the kit alone. On the snare row, set **Target** to **Offset** and drag the slider left. Hold Shift for smaller moves. You can also pick a specific note, or choose **Dry** to leave that hit alone while Tine tunes the others.

A hat often has no clear note. If you see **High band**, you can still pitch the bright part up or down by ear.

Tine groups up to 16 sounds by what it hears. Two similar kicks can share a row, and a snare and hat played together can end up in the same preview. If a change catches another drum, put Tine on that pad’s chain.

If you play pads live, keep in mind that Tine adds about **44 ms** of delay. I’d record the part first and add Tine afterwards. Bypassing Tine keeps the delay.

<details>
<summary>Manual install, removal and checksum</summary>

If you prefer the [ZIP](Tine-1.1-Windows-x64.zip?raw=true), extract it and copy the whole `VST3\Tine.vst3` folder into `C:\Program Files\Common Files\VST3\`. Keep just one copy and rescan in Live.

To uninstall, close Live, open the same installer again and choose **Remove**.

Installer SHA-256  
`12e65347958ad597a9106126d0d13d6112956411209d8e85d3829aeb51511fa2`

</details>

<details>
<summary>Building from source</summary>

You’ll need Visual Studio 2022 with Desktop development with C++ and the Windows SDK. Open an x64 Native Tools Command Prompt in the repository root and run `Source\build.cmd`. It builds `Source\build\Tine.vst3` and runs the [test host](Source/check.cpp).

Start with [engine.h](Source/engine.h) for pitch tracking, [kit.h](Source/kit.h) for grouping hits, [editor.h](Source/editor.h) for the interface or [demo.cpp](Source/demo.cpp) for the drum loop.

To build the installer, run `Source\Setup\build.cmd`. It packages the binary at `VST3\Tine.vst3\Contents\x86_64-win\Tine.vst3`. If you’ve changed the plug-in, copy your new build there first.

</details>
