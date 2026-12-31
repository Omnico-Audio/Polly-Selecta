# Polly Selecta

A drum sampler and sequencer built around **polyrhythm, polymeter and polytempo**. Eight drum lanes, each with three independent clocks (ratio, length and tempo), and a forecast that always knows when the lanes will line up again. Sister plugin to [Pullup Selecta](https://github.com/Omnico-Audio/Pullup-Selecta).

Polly Selecta is part of the Selecta sequencer family and follows the family development brief: the shared Matrix Pastel look and layout, with **amethyst `#A98BDB`** as its accent.

**Version 0.4 is the first plugin**, in C++ with JUCE: a free plugin, as VST3, CLAP and a standalone app for macOS (Apple Silicon and Intel) and Windows (x64), and AU on macOS. The browser prototype (0.3) stays here as the reference: the plugin's engine is checked against it hit by hit on all 118 presets. [How to install](docs/INSTALL.md).

## The plugin

- **Lanes drift, as in the prototype.** Eight lanes, three clocks each, the realignment forecast, the convergence flag, the Groups builder, nested tuplets, grid and circle views, and all 118 presets.
- **Phrase Lock** (Perform tab, off until you turn it on) brings every lane back together every 8, 16 or 32 bars. [D] on a lane lets that one keep drifting. The forecast takes the lock into account.
- **Eight patterns** with an A/B morph that drops the quietest hits first. Morphing into an empty pattern strips the groove back to its kick. Eight snapshots, hold-to-change, mute groups, MIDI learn, and a morph you can record.
- **Out of the plugin:** eight stereo outputs, a duck signal from the kick pattern, MIDI out with General MIDI, TR-8S and Digitakt note maps, and MIDI you can drag into the DAW, either one phrase or the last 8 bars as you played them.
- **Club Pass** per sound: role filters, punch, sub, tuning to a key, level and a layer. Off until you switch it on.
- **Floor meter**, with an optional guard that puts the kick, snare or hats back when a bar drifts too far.
- **Undo for every edit**, samples saved inside the project, and your own presets as files.

### Build it

You need access to the private `selecta-core` repo. Put a checkout in `third_party/selecta-core`, pass `-DSELECTA_CORE_DIR=<path>`, or let CMake download it with your own GitHub access.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release     # downloads JUCE 9.0.7 and clap-juce-extensions
cmake --build build --config Release -j 4
ctest --test-dir build -C Release             # the engine against the prototype, the plugin as a DAW drives it, selecta-core
```

After changing the prototype's engine or presets, run `node tools/export_presets.cjs` and `node tools/make_reference.cjs`.

## The prototype

`prototype/dist/index.html` is the whole prototype in one file. Open it in desktop Chrome and press Play.

- **Three clocks per lane:** span mode for polyrhythm (for example 3 notes in the space of 4 beats), lane lengths up to 128 steps for polymeter, and tempo ratios to the host for polytempo, including irrational ones.
- **Realignment forecast:** when every lane meets again, how often, and the next partial meeting. A convergence flag makes drifting lanes meet on a chosen bar.
- **Family layout:** top row, preset row, status line (BAR, STEP, HITS, realignment and messages), the grid with a label column and ‹ › L M S lane buttons, the key and panel toggles, the selected lane's settings as macros, with the kit as the last panel tab.
- **Grid and circle views:** hits are circles in their lane's colour, sized by velocity, with a dotted trail for how long the sound rings. Tuplets keep a bracket with their ratio, and off-grid hits sit at their true time. Click to toggle, drag up or down for velocity, right-click to edit the step.
- **Fixed drum-first lane order** for kit presets: kick, snare, rim, clap, hat, low perc, high perc, bell or cymbal. Samples you load stay in their lane when you change preset.
- **Drag and drop:** drop one or more audio files on a lane or grid row; several files fill lanes in filename order.
- **Groups builder (the Tool grammar):** in the Rhythm tab, write riffs as groups of twos and threes (`3 2 2 2`) at 8th or 16th scale. Groups can be filled (`3x`), end in a triplet (`3t`), stay silent (`(3)`) or come a 16th late (`>3`). Arrange motifs A, B and C in a sequence (`A A B A`), delay the whole pattern, and see how the groups read against bar lines when the total is written over several bars (12/8 as `2 3 2 2 3` reads as 5/8 + 7/8). **[Layer on next lane]** writes a different grouping of the same length into the next empty lane.
- **118 poly presets** in a browser grouped by collection, technique, genre, origin and complexity, each with notes and sources. Includes the "Twos and threes" collection (Tool's five principles of riff building) and "Resolves in 16 bars".
- **User presets:** an Init patch, Write (with confirmation) and Copy. Factory presets are read-only. In the prototype, user presets are stored in the browser.

Sounds are synthesized placeholders.

## Layout

| Path | What it is |
| --- | --- |
| `Source/engine/` | The C++ engine, presets, kit, bar planner and voices. No JUCE. |
| `Source/plugin/` | The JUCE plugin and its editor. |
| `third_party/selecta-core/` | Not in this repo. The shared Selecta library is private; the build fetches it at the commit named in `CMakeLists.txt`. |
| `presets/presets.json` | The 118 presets, exported from the prototype. |
| `tests/` | `EngineGolden.cpp` (against the prototype) and `PluginTests.cpp`. |
| `prototype/src/engine.js` | Timing engine: lane clocks from song position, tuplets, nudges, reset policies, forecast, convergence. No DOM or audio. |
| `prototype/src/kit.js` | Synthesized starter kit (pure math to Float32Array). |
| `prototype/src/presets.js` | Preset builder, pattern parser, lane slot order. |
| `prototype/src/library.js`, `atlas-data.js`, `report.js`, `more.js`, `sixteen.js`, `tool.js` | The preset library and its tags. |
| `prototype/src/app.js`, `template.html` | UI, audio scheduling, preset browser, user presets. |
| `prototype/build.py` | Inlines everything into `prototype/dist/index.html`. |
| `prototype/test/` | `engine.test.js` (node) and Playwright browser checks. |
| `CHANGELOG.md` | What changed in each version. |
| `assets/logo/` | Logo (Interference mark), SVG and PNG, and the script that draws it. |

## Build and test the prototype

```sh
cd prototype
python3 build.py                 # writes dist/index.html
node test/engine.test.js         # timing engine unit tests
python3 test/lib.py              # loads every preset in headless Chrome (needs Playwright)
python3 test/user.py             # Init, Write, Copy, Delete and persistence
python3 test/kit.py              # multi-file sample loading and kept lanes
python3 test/sixteen.py          # the 16-bar collection realigns at bar 17
python3 test/family.py           # family controls: drag velocity, ‹ › L M S, keys, slider reset
python3 test/tool.py             # Groups builder, layering and the Twos and threes collection
```

The browser tests expect Chrome at `/usr/bin/google-chrome`; change `executable_path` in the scripts if yours lives elsewhere.

## Licensing

Polly Selecta is built on **JUCE**, used under the commercial JUCE licence rather than the AGPLv3, as with the other Selecta plugins. The CLAP wrapper (clap-juce-extensions) and the VST3 SDK are MIT-licensed. The source is © Omnico Audio, all rights reserved.
