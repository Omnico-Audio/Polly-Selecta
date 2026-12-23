// Polly Selecta — "Twos and threes": the rhythm grammar behind Tool's riffs, after a video analysis of how
// Justin Chancellor's bass and Adam Jones' guitar parts are built. Five principles:
//  1. Count everything in twos and threes, at the 8th, the 16th and larger scales.
//  2. Combine two bars before dividing, so groups cross the middle bar line (12/8 as 2 3 2 2 3 reads as 5/8 + 7/8).
//  3. Delay notes, groups or whole patterns (syncopation at every scale); lengthen or shorten a group to change the bar.
//  4. Break riffs into motifs and rearrange them like building blocks.
//  5. Layer patterns that share a grid but group it differently.
// Every lane here is written with the group builder (lane.build), so the Rhythm tab shows and edits its grammar.
// The drum parts are ours; each preset keeps at least one lane on a different cycle, so the lanes drift and realign.
(function (root) {
'use strict';
const SET = 'Twos and threes';
const SRC = [['Tool (band)', 'https://en.wikipedia.org/wiki/Tool_(band)']];
const NOTE = 'Groupings follow the analysis; the drum parts are ours.';
const mk = (name, bpm, level, tech, notes, lanes) => ({ name, bpm, notes: Object.assign({ src: SRC }, notes), lanes,
  tags: { set: [SET, 'Artist studies'], tech: ['Odd & mixed meter', 'Polymeter'].concat(tech || []), genre: ['Prog', 'Metal'], origin: ['Imagined'], level } });
const hat44 = (lvl) => ({ sound: 'chat', name: 'Hat (4/4 8ths)', len: 8, div: 2, p: 'x.x.x.x.', level: lvl || 0.32 });
const back44 = { sound: 'snare', name: 'Snare (4/4)', p: '....X.......X...' };

const TOOL = [
mk('9/8 as 3 2 2 2, kick in threes', 112, 2, ['Additive rhythm'],
  { what: 'A 9/8 riff counted 3+2+2+2 instead of three even threes, the way the analysis hears the opening of "Jambi". Under it the kick divides the same bar as a compound 3+3+3, and a second layer regroups it as 2+2+2+3. A plain 4/4 hat runs against all of it. (Principle 1 and 5.)', numbers: '9/8 = 18 sixteenths against a 16-sixteenth bar: the 9/8 lanes meet the hat every 9 bars of 4/4. Open the Rhythm tab to see each lane\'s grouping. ' + NOTE, listen: 'Tool, "Jambi" (10,000 Days, 2006).' },
  [ { sound: 'tom', name: 'Riff 3 2 2 2', build: { A: '3 2 2 2', unit: 2, octave: true } },
    { sound: 'kick', name: 'Kick 3 3 3', build: { A: '3 3 3', unit: 2 } },
    { sound: 'snare', name: 'Snare (group 3)', build: { A: '(3) (2) 2 (2)', unit: 2 }, level: 0.7 },
    { sound: 'congalo', name: 'Layer 2 2 2 3', build: { A: '2 2 2 3', unit: 2 }, level: 0.55 },
    hat44() ]),
mk('5/8 both ways: 2+3, then 3+2', 128, 2, ['Additive rhythm'],
  { what: 'The analysis points out that "The Grudge" never settles on one way of splitting 5/8: it alternates 2+3 and 3+2. The rim plays the opening idea at the 16th scale, 3 2 3 2 sixteenths, inside the same 5/8. (Principle 1.)', numbers: 'Two 5/8 bars = 20 sixteenths against 16: the riff and the 4/4 hat meet every 5 bars. ' + NOTE, listen: 'Tool, "The Grudge" (Lateralus, 2001).' },
  [ { sound: 'kick', name: 'Kick 2 3 | 3 2', build: { A: '2 3', B: '3 2', seq: 'A B', unit: 2, bars: 2 } },
    { sound: 'snare', name: 'Snare (second group)', build: { A: '(2) 3', B: '(3) 2', seq: 'A B', unit: 2, bars: 2 }, level: 0.75 },
    { sound: 'clave', name: 'Rim 3 2 3 2 (16ths)', build: { A: '3x 2 3x 2', unit: 1 }, level: 0.5 },
    hat44() ]),
mk('12/8 as 2 3 2 2 3: reads 5/8 + 7/8', 104, 3, ['Additive rhythm', 'Tuplets'],
  { what: 'Take two bars of 6/8 as one bar of 12/8 and group it 2 3 2 2 3. The groups cross the middle bar line, which is why the analysis says the "Schism" main riff is usually written 5/8 + 7/8. The tom raises the first note of each group an octave and splits the end of each three into a triplet. A ride on the dotted quarter keeps the original 6/8 pulse, and 4/4 quarters run underneath. (Principle 2.)', numbers: '12 eighths = 6 quarters, so the riff meets the 4/4 lane every 3 bars of 4/4. The builder shows 2 × 6/8 reading as 5/8 + 7/8. ' + NOTE, listen: 'Tool, "Schism" (Lateralus, 2001).' },
  [ { sound: 'tom', name: 'Riff 2 3t 2 2 3t', build: { A: '2 3t 2 2 3t', unit: 2, bars: 2, octave: true } },
    { sound: 'kick', name: 'Kick 2 3 2 2 3', build: { A: '2 3 2 2 3', unit: 2, bars: 2 } },
    { sound: 'ride', name: 'Ride (6/8 pulse)', build: { A: '3 3 3 3', unit: 2, bars: 2 }, level: 0.4 },
    { sound: 'clap', name: 'Quarters (4/4)', len: 4, div: 1, p: 'x.x.', level: 0.35 } ]),
mk('Two 7/8 bars: reads 5/8 + 9/8', 116, 3, ['Additive rhythm'],
  { what: 'Two bars of 7/8 regrouped 3 2 3 3 3, with the last three filled with straight 8ths, the shape the analysis finds in another "Schism" riff. The builder shows both readings, 8/8 + 6/8 by the nearest group line and 5/8 + 9/8 as it is usually written, because notation follows the phrase. (Principle 2 again.)', numbers: '14 eighths against a 4/4 hat of 8: they meet every 7 bars of 4/4. ' + NOTE, listen: 'Tool, "Schism" (Lateralus, 2001).' },
  [ { sound: 'tom', name: 'Riff 3 2 3 3 3x', build: { A: '3 2 3 3 3x', unit: 2, bars: 2, octave: true } },
    { sound: 'kick', name: 'Kick 3 2 3 3 3', build: { A: '3 2 3 3 3', unit: 2, bars: 2 } },
    { sound: 'snare', name: 'Snare', build: { A: '(3) 2 (3) 3 (3)', unit: 2, bars: 2 }, level: 0.7 },
    hat44() ]),
mk('Two 4/4 bars as 9/8 + 7/8', 100, 3, ['Additive rhythm'],
  { what: 'Two plain bars of 4/4, regrouped: the 16 eighths become 3 3 3 2 3 2, each three filled in, as in the last riff of "The Pot". It now reads as 9/8 + 7/8. A cowbell on the dotted quarter (groups of three, forever) keeps cutting across. (Principle 2, from the other side.)', numbers: 'The riff is 2 bars long; the cowbell\'s 3-eighth cycle meets it every 6 bars. ' + NOTE, listen: 'Tool, "The Pot" (10,000 Days, 2006).' },
  [ { sound: 'tom', name: 'Riff 3x 3x 3x 2 3x 2', build: { A: '3x 3x 3x 2 3x 2', unit: 2, bars: 2 } },
    { sound: 'kick', name: 'Kick 3 3 3 2 3 2', build: { A: '3 3 3 2 3 2', unit: 2, bars: 2 } },
    back44,
    { sound: 'agogo', name: 'Cowbell (threes)', build: { A: '3', unit: 2 }, level: 0.45 } ]),
mk('Syncopated second bar (two 5/8)', 120, 3, ['Syncopation', 'Microtiming'],
  { what: 'Two bars of 5/8 in 16ths. In the first, the middle 8ths come a 16th late, so it splits 3 2 2 3. In the second, the bar splits 3+2 and each group starts a 16th late, so every note sits just after the beat. The kick plays the same two bars straight underneath so you can hear the delay. (Principle 3.)', numbers: '20 sixteenths against 16: the riff meets the 4/4 hat every 5 bars. ' + NOTE, listen: 'Tool, "The Grudge" (Lateralus, 2001).' },
  [ { sound: 'clave', name: 'Riff 3 2 2 3 | >6 >4', build: { A: '3 2 2 3', B: '>6 >4', seq: 'A B', unit: 1, bars: 2 } },
    { sound: 'kick', name: 'Kick straight 6 4 | 6 4', build: { A: '6 4', seq: 'A A', unit: 1, bars: 2 } },
    back44, hat44() ]),
mk('Late downbeat: threes shifted by an 8th', 96, 3, ['Syncopation'],
  { what: 'Two bars of 4/4 grouped 2 3 3, but the downbeat of the second bar comes a 16th late, the move the analysis calls elegant in the "The Pot" bass riff. Heard against bar lines, it is syncopated; heard as threes, the whole riff is just shifted by an 8th. The cowbell plays those shifted threes so you can hear both at once. (Principle 3 at the bar scale.)', numbers: 'The cowbell\'s 3-eighth cycle, delayed by an 8th, meets the 2-bar riff every 6 bars. ' + NOTE, listen: 'Tool, "The Pot" (10,000 Days, 2006).' },
  [ { sound: 'tom', name: 'Riff 2 3 3 | >2 3 3', build: { A: '2 3 3', B: '>2 3 3', seq: 'A B', unit: 2, bars: 2, octave: true } },
    { sound: 'kick', name: 'Kick 2 3 3', build: { A: '2 3 3', unit: 2 } },
    back44,
    { sound: 'agogo', name: 'Cowbell (threes, an 8th late)', build: { A: '3', unit: 2, offset: 2 }, level: 0.45 } ]),
mk('Motif LEGO: swap one half, then the other', 124, 4, ['Additive rhythm'],
  { what: 'Three 10-sixteenth motifs: A (3 3 2 2), B (2 3 2 3) and C (3, a silent 3, then 2 2). The sequence A B, C B, A C, A B replaces the first half, then the second, then moves a motif across and comes home, like the evolving riff the analysis traces in "The Grudge". The kick keeps playing motif A so you hear what changes. (Principle 4.)', numbers: '8 motifs × 10 = 80 sixteenths = 5 bars of 4/4; the kick\'s 10-sixteenth loop meets the 4/4 hat every 5 bars. ' + NOTE, listen: 'Tool, "The Grudge" (Lateralus, 2001), around 3:18.' },
  [ { sound: 'tom', name: 'Riff A B C B A C A B', build: { A: '3x 3 2 2', B: '2 3x 2 3', C: '3x (3) 2 2', seq: 'A B C B A C A B', unit: 1, bars: 5 } },
    { sound: 'kick', name: 'Kick (motif A)', build: { A: '3 3 2 2', unit: 1 } },
    back44, hat44() ]),
mk('Three times instead of two: 6/8, then 9/8', 132, 3, ['Additive rhythm'],
  { what: 'A three-note motif (a dotted quarter of 8ths) would make plain 6/8 if it came in pairs, but here it comes nine times, so the last pair becomes a group of three and the phrase ends with a 9/8. The analysis hears the same trick in the middle of "The Grudge". The kick marks each pair and the hat stays in 4/4. (Principle 4 as an odd structure.)', numbers: '27 eighths: 6/8 three times, then 9/8. Against the 4/4 hat it realigns only every 27 bars of 4/4. ' + NOTE, listen: 'Tool, "The Grudge" (Lateralus, 2001).' },
  [ { sound: 'tom', name: 'Motif 3x, nine times', build: { A: '3x', seq: 'A*9', unit: 2 } },
    { sound: 'kick', name: 'Kick 6 6 6 9', build: { A: '6 6 6 9', unit: 2 } },
    { sound: 'snare', name: 'Snare', build: { A: '(3) 3 (3) 3 (3) 3 (3) 3 (3)', unit: 2 }, level: 0.7 },
    hat44() ]),
mk('Threes, then twos: 6/8, 6/8, 2/4', 110, 2, ['Additive rhythm'],
  { what: 'A three-note motif four times, then a two-note motif twice, as in the "Schism" riff at about 3:32. The phrase totals two bars of 4/4 but feels like 6/8, 6/8, 2/4. A dotted-quarter ride keeps the threes going underneath the twos. (Principle 4, with two motifs.)', numbers: 'The riff is 2 bars of 4/4; the ride\'s 3-eighth cycle meets it every 6 bars. ' + NOTE, listen: 'Tool, "Schism" (Lateralus, 2001).' },
  [ { sound: 'tom', name: 'Riff 3x×4 2x×2', build: { A: '3x', B: '2x', seq: 'A*4 B*2', unit: 2, bars: 2, octave: true } },
    { sound: 'kick', name: 'Kick 3 3 3 3 2 2', build: { A: '3 3 3 3 2 2', unit: 2, bars: 2 } },
    back44,
    { sound: 'ride', name: 'Ride (threes)', build: { A: '3', unit: 2 }, level: 0.4 } ]),
mk('Three ways to split 7/8, layered', 118, 2, ['Additive rhythm'],
  { what: 'Three lanes share one 7/8 grid but group it differently: 2 2 3, 3 2 2 and 2 3 2. Because they are the same length, they lock into one repeating polyrhythm, which the analysis says is why Tool\'s layered riffs are easy to follow: repetition makes them sound right. A 4/4 hat drifts against the whole block. (Principle 5.)', numbers: '7/8 = 14 sixteenths; the block meets the 4/4 hat every 7 bars of 4/4. ' + NOTE, listen: 'Tool, "The Pot" and "Jambi" (10,000 Days, 2006).' },
  [ { sound: 'kick', name: 'Kick 2 2 3', build: { A: '2 2 3', unit: 2 } },
    { sound: 'tom', name: 'Tom 3 2 2', build: { A: '3 2 2', unit: 2 }, level: 0.7 },
    { sound: 'congahi', name: 'Conga 2 3 2', build: { A: '2x 3 2', unit: 2 }, level: 0.55 },
    hat44(0.3) ]),
];

const api = { TOOL, SET };
if (typeof module !== 'undefined' && module.exports) module.exports = api; else root.PolyTool = api;
})(typeof window !== 'undefined' ? window : globalThis);
