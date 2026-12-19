# Polly Selecta

A drum sampler and sequencer built around **polyrhythm, polymeter and polytempo**. Eight drum lanes, each with three independent clocks (ratio, length and tempo), and a forecast that always knows when the lanes will line up again. Sister plugin to [Pullup Selecta](https://github.com/Omnico-Audio/Pullup-Selecta).

This repository currently holds **Phase 0**, the browser prototype. Phase 1, the JUCE VST3 plugin, will live alongside it.

## The prototype

`prototype/dist/index.html` is the whole prototype in one file. Open it in desktop Chrome and press Play.

- **Three clocks per lane:** span mode for polyrhythm (for example 3 notes in the space of 4 beats), lane lengths up to 128 steps for polymeter, and tempo ratios to the host for polytempo, including irrational ones.
- **Realignment forecast:** when every lane meets again, how often, and the next partial meeting. A convergence flag makes drifting lanes meet on a chosen bar.
- **Grid and circle views,** phase readouts, nested tuplets drawn as merged cells, and off-grid hits shown at their true time.
- **Fixed drum-first lane order** for kit presets: kick, snare, rim, clap, hat, low perc, high perc, bell or cymbal. Samples you load stay in their lane when you change preset.
- **Drag and drop:** drop one or more audio files on a lane or grid row; several files fill lanes in filename order.
- **107 poly presets** in a browser grouped by collection, technique, genre, origin and complexity, each with notes and sources. Includes a "Resolves in 16 bars" collection.
- **User presets:** an Init patch, Write (with confirmation) and Copy. Factory presets are read-only. In the prototype, user presets are stored in the browser.

Sounds are synthesized placeholders.

## Layout

| Path | What it is |
| --- | --- |
| `prototype/src/engine.js` | Timing engine: lane clocks from song position, tuplets, nudges, reset policies, forecast, convergence. No DOM or audio. |
| `prototype/src/kit.js` | Synthesized starter kit (pure math to Float32Array). |
| `prototype/src/presets.js` | Preset builder, pattern parser, lane slot order. |
| `prototype/src/library.js`, `atlas-data.js`, `report.js`, `more.js`, `sixteen.js` | The preset library and its tags. |
| `prototype/src/app.js`, `template.html` | UI, audio scheduling, preset browser, user presets. |
| `prototype/build.py` | Inlines everything into `prototype/dist/index.html`. |
| `prototype/test/` | `engine.test.js` (node) and Playwright browser checks. |
| `assets/logo/` | Logo (Interference mark), SVG and PNG, and the script that draws it. |

## Build and test

```sh
cd prototype
python3 build.py                 # writes dist/index.html
node test/engine.test.js         # timing engine unit tests
python3 test/lib.py              # loads every preset in headless Chrome (needs Playwright)
python3 test/user.py             # Init, Write, Copy, Delete and persistence
```

The browser tests expect Chrome at `/usr/bin/google-chrome`; change `executable_path` in the scripts if yours lives elsewhere.
