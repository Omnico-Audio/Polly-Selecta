# Installing Polly Selecta

Each zip holds the plugin in VST3 and CLAP formats, plus AU on macOS and a standalone app on macOS and Windows. Install one or
both formats, then rescan plugins in your DAW. It shows up as **Polly Selecta 0.4**, an
instrument. Each version has its own name, so a newer version installs next to this one
instead of replacing it.

## Windows

- VST3: copy the `Polly Selecta 0.4.vst3` folder to `C:\Program Files\Common Files\VST3`
- CLAP: copy `Polly Selecta 0.4.clap` to `C:\Program Files\Common Files\CLAP`
- The `.exe` runs on its own, with no DAW.

Windows may warn that the file comes from an unknown publisher, because the build is not
signed with a paid certificate. Choose **More info → Run anyway** for the standalone app.

## macOS 12 or later (Apple Silicon and Intel)

- VST3: copy the `.vst3` to `~/Library/Audio/Plug-Ins/VST3`
- CLAP: copy the `.clap` to `~/Library/Audio/Plug-Ins/CLAP`
- AU (Logic Pro): copy the `.component` to `~/Library/Audio/Plug-Ins/Components`

The build is not notarised by Apple. If macOS refuses to open it, run this once in Terminal,
then rescan:

    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Polly Selecta 0.4.vst3"

## Linux

- VST3: copy the `.vst3` folder to `~/.vst3`
- CLAP: copy the `.clap` to `~/.clap`

## Using it

Press play in your DAW, or press [PLAY] in the plugin to run it on its own. Pick one of the eight **Start here** presets. The status line counts down to the bar where the lanes meet again.

To play your own drum machine, open **Output**, pick the device and route the plugin's MIDI to it. For separate tracks, turn on outputs 2 to 8 in your DAW and press [One each] or [By group].
