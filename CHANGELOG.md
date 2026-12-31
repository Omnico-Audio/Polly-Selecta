# Changelog

## 0.4

- **Polly Selecta is a plugin.** VST3, CLAP and standalone, plus AU on macOS. The Mac version runs on Apple Silicon and Intel. Everything in the prototype came along: three clocks per lane, the forecast, the convergence flag, the Groups builder, both views and all 118 presets, which play the same hits at the same times.
- **It keeps drifting.** The new Phrase Lock is off until you ask for it. Set it to 8, 16 or 32 bars and every lane comes home on the phrase; press [D] on a lane to let that one keep its own clock.
- **Play it live.** Eight patterns, a morph between them, eight snapshots, hold-to-change, mute groups and MIDI learn, all on the new Perform tab. Changes wait for the next beat, bar or phrase.
- **Get it out.** Eight stereo outputs, a duck signal that follows the kick pattern even when the kick is muted, MIDI out for a TR-8S, a Digitakt or any General MIDI drum sound, and MIDI you can drag into your DAW.
- **Club Pass** cleans up a rough sample so it holds up next to commercial drums. Switch it on per sound.
- **Undo covers every edit** to patterns, lanes, sounds and snapshots, including loading a preset. Mutes, levels and the morph are live controls your DAW records, so they sit outside undo. Your samples are saved inside the project and inside your own presets.
- **A new lane button, D,** next to L, M and S.
- **Lanes in seconds keep their time when the tempo changes** while the song plays. With Phrase Lock on they follow the phrase instead; press [D] on such a lane if your song has a tempo ramp.
- Step pitch changes Polly's own sounds only. MIDI out sends one note per lane.

## 0.3

- **Groups builder.** A new section in the Rhythm tab builds riffs the way Tool's are built, following the five principles in a video analysis of their bass and guitar parts:
  1. **Count in twos and threes.** Write groups such as `3 2 2 2` at 8th or 16th scale. A group can be a single accented hit (`3`), filled (`3x`), end in a triplet (`3t`) or stay silent (`(3)`).
  2. **Combine bars before dividing.** Write the total over several bars and the builder shows where the group lines put the bar lines. It gives both the nearest reading and the other one, because Tool's notation follows the phrase: 2 3 2 2 3 over two bars of 6/8 reads as 5/8 + 7/8.
  3. **Delay.** Make a group a 16th late (`>3`) or an 8th late (`>>3`), or delay the whole pattern. Lengthening or shortening a group changes the bar length.
  4. **Motifs.** Write motifs A, B and C, then arrange them in a sequence such as `A B C B` (`A*3` repeats one).
  5. **Layering.** [Layer on next lane] writes a different grouping of the same length into the next empty lane.
- An option raises the first note of each group an octave.
- Nine example buttons load groupings from the analysis into the builder.
- **"Twos and threes" collection.** Eleven presets, one or more principles each, built from the groupings in "Jambi", "The Grudge", "Schism" and "The Pot". Every preset keeps a lane on another cycle, so it drifts and realigns after 3 to 27 bars. The drum parts are ours.
- The library now has 118 presets.
- **Windows is a Phase 1 target.** The plugin will build as a VST3 and standalone app for both macOS (Apple Silicon) and Windows (x64), with CI building and testing both, as Pullup Selecta does.
- **Simpler preset browser.**
  - Tabs along the top: [All] first, then Start here, Collections, Technique, Genre and Origin, with [User] last.
  - Complexity is now a LEVEL filter you can combine with any tab, instead of a column of its own.
  - Each preset shows its level, ideas and genre, and a one-line summary.
  - "Start here" now holds eight short presets, numbered in the order to learn them.
  - Plainer names: "Atlas patterns" is now "Rhythm atlas", "From the report" is now "Genre survey", the origins "Imagined" and "Universal" are now "Original" and "Found worldwide", and "Additive rhythm" and "Syncopation" now appear under Technique.
  - The browser stays open while you click through presets, and Enter in the search box loads the first result.

## 0.2

- **The Selecta family look.** Polly Selecta now looks and works like Pullup Selecta and Nodal Selecta, so you can move between them without relearning anything. It uses the shared Matrix Pastel colours, monospaced type and bracketed controls, with amethyst as its own accent.
- **Shared layout.** From the top: the transport, then the preset row with the preset's style and origin, then a status line with BAR, STEP, HITS, the realignment countdown and the latest message. Below that come the grid with a label column, the key and panel toggles, the realignment controls, the lane settings as macros, and the kit.
- **Lane buttons ‹ › L M S.** ‹ › step through sounds, L keeps a lane's sound when you change preset, and M and S mute and solo. Each lane has its fixed family colour (kick salmon, snare apricot and so on) in every preset.
- **Hits drawn the family way, in Polly's own shape.** Hits are circles sized by velocity (Pullup Selecta uses squares, Nodal Selecta triangles), empty steps are small dots, and a dotted trail shows how long each sound really rings. Tuplet brackets, cycle-start ticks and the amber realignment flash stay, because they are what Polly Selecta is about.
- **New gestures.** Drag a hit up or down to change its velocity (Shift for fine), right-click a hit to edit the step, and double-click a slider to reset it. The ← and → keys change preset.
- **Kit tab.** The kit is the last panel tab, after Sound, so the window stays compact. It has one row per lane with a sound picker and Keep, plus a drop box for one sample or up to 8 at once.
- The unsaved-change mark is now an asterisk after the preset name. User presets and saved state from 0.1 still load.

## 0.1

- First browser prototype: three clocks per lane (polyrhythm, polymeter, polytempo), the realignment forecast and convergence flag, nested tuplets, 107 poly presets with notes and sources, user presets with Init, Write and Copy, and multi-file sample loading.
