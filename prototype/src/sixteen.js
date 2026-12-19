// Polly Selecta — "Resolves in 16 bars": polymetric presets whose layers drift apart and all land together
// exactly at bar 17 (16 bars of 4/4 = 64 beats), then repeat. Pairs of lanes may meet earlier; all of them meet only at 16.
// Four ways to make odd cycles land on a 16-bar phrase:
//  1. Truncate: odd loops restart at the 16-bar line (Meshuggah "Lethargica", Periphery "Atropos").
//  2. Cadence-fix: the last cycle before the line plays the riff's ending so it lands on beat 1 (Pieslak's "tail").
//  3. 16-bar chains: groups that add up to exactly 128 eighths (Pieslak: "Stengah", "Rational Gaze").
//  4. 64-pulse cycles in an odd subdivision: 64 triplets, quintuplets or septuplets fill a whole number of 4/4 bars only at 16.
(function (root) {
'use strict';
const SET = 'Resolves in 16 bars';
const ILL = 'The drum parts are ours; the cycle arithmetic is the point.';
const T16 = { policy: 'truncate', frameBars: 16 }, C16 = { policy: 'cadence', frameBars: 16 };
const mk = (name, bpm, level, tech, notes, lanes, genre, origin) => ({ name, bpm, notes, lanes,
  tags: { set: [SET], tech: ['Polymeter'].concat(tech || []), genre: genre || ['Metal'], origin: origin || ['Imagined'], level } });
/** One hit at the start of each group plus optional extras at fixed offsets inside each group. */
function chain(groups, inner, acc) {
  let p = '';
  groups.forEach(g => { const c = Array(g).fill('.'); c[0] = acc === false ? 'x' : 'X'; (inner || []).forEach(o => { if (o < g) c[o] = 'x'; }); p += c.join(''); });
  return p;
}
/** Hits only at fixed offsets inside each group (no group-start hit). */
function inside(groups, offs) { return groups.map(g => { const c = Array(g).fill('.'); offs.forEach(o => { if (o < g) c[o] = 'x'; }); return c.join(''); }).join(''); }
const frame = { sound: 'crash', name: 'Crash (bar 1 of 16)', len: 128, div: 2, p: 'X' + '.'.repeat(127), level: 0.45 };
const fourFour = (snare) => [
  { sound: 'chat', name: 'Hat (4/4)', len: 8, div: 2, p: 'x.x.x.x.', level: 0.4 },
  { sound: 'snare', name: 'Snare (4/4)', p: snare || '....X.......X...' }];

const lethargica = [23, 23, 18];
const stengah = [11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 7];
const lateral = [9, 8, 7, 9, 8, 7, 9, 8, 7, 9, 8, 7, 9, 8, 7, 8];
const grow = [3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 11];
const fib = [2, 3, 5, 8, 13, 21, 34, 21, 13, 5, 3];
const tihai = Array(8).fill(5); // phrase of 40 eighths = 8 groups of 5

const SIXTEEN = [
mk('Seven and nine, cut at sixteen', 120, 2, [],
  { what: 'A 7-step kick figure and a 9-step tom figure loop against a 4/4 hat and snare. Both are truncated at the 16-bar line, so they restart together with the bar: the Periphery "Atropos" method stretched to a full 16-bar phrase.', numbers: '7 meets the bar after 7 bars and 9 after 9 bars, but all three meet only at bar 17 (7 × 9 × 16 = 1,008 sixteenths would take 63 bars without the cut). ' + ILL, listen: 'Periphery, "Atropos"; Meshuggah, "Lethargica".' },
  [ { sound: 'kick', name: 'Kick (7)', len: 7, p: 'X..x.x.', reset: T16 }, ...fourFour(), { sound: 'tom', name: 'Tom (9)', len: 9, p: 'x..x.xx..', reset: T16, level: 0.6 }, frame ]),
mk('Lethargica: 23 over a 16-bar section', 132, 2, [],
  { what: 'Olivia Lucas describes "Lethargica" as a 23-quarter-note riff looping across a 16-bar section. Here a 23-beat kick riff plays twice in full, then is cut 18 beats into its third pass when the section restarts.', numbers: '23 + 23 + 18 = 64 beats = 16 bars. Documented structure; the riff\'s rhythm is ours.', listen: 'Meshuggah, "Lethargica" (obZen, 2008).', src: [['Lucas 2018, MTO', 'https://www.mtosmt.org/ojs/index.php/mto/article/view/231/20']] },
  [ { sound: 'kick', name: 'Riff (23 beats)', len: 92, p: chain([5, 6, 6, 6], [1, 3]).repeat(4), reset: T16 }, ...fourFour('........X.......'), { sound: 'ride', name: 'Cymbal (quarters)', len: 4, p: 'x...', level: 0.35 }, frame ]),
mk('Twenty-five with a tail (cadence-fix)', 134, 3, [],
  { what: 'Pieslak shows "Rational Gaze" playing a 25-sixteenth riff four times and then a longer tail so the total lands on an 8-bar line. Stretched to 16 bars: the 25-step riff plays ten times, and Cadence-fix turns the last 6 steps into the riff\'s ending so it lands on bar 17.', numbers: '10 × 25 + 6 = 256 sixteenths = 16 bars. ' + ILL, listen: 'Meshuggah, "Rational Gaze" (Nothing, 2002).', src: [['Pieslak 2007 (PDF)', 'https://core.ac.uk/download/357279956.pdf']] },
  [ { sound: 'kick', name: 'Riff (25)', len: 25, p: 'X.xx.x.xx.x.xx.x.x.xx.x.x', reset: C16 }, ...fourFour('........X.......'), { sound: 'ride', name: 'Cymbal (quarters)', len: 4, p: 'x...', level: 0.35 }, frame ]),
mk('Stengah doubled: 11 × 11 + 7', 120, 2, [],
  { what: 'Pieslak counts "Stengah" as five cycles of 11/8 plus one of 9/8 = 8 bars. Doubled to 16 bars: eleven cycles of 11/8 and one of 7/8, written as a single 128-eighth chain against a 4/4 hat and snare.', numbers: '11 × 11 + 7 = 128 eighths = 16 bars. ' + ILL, listen: 'Meshuggah, "Stengah" (Nothing, 2002).', src: [['Pieslak 2007 (PDF)', 'https://core.ac.uk/download/357279956.pdf']] },
  [ { sound: 'kick', name: 'Riff 11×11 + 7', len: 128, div: 2, chain: stengah.join('+'), p: chain(stengah, [2, 3, 6, 8]) }, ...fourFour('....X...'.repeat(2)), frame ]),
mk('Lateralus to sixteen: 9+8+7, five times, then 8', 98, 2, ['Odd & mixed meter'],
  { what: 'Tool\'s chorus chain 9/8, 8/8, 7/8 adds up to three bars of 4/4. Five times through is 120 eighths; one extra bar of 8/8 completes 16 bars, so the chain and the 4/4 lanes meet on bar 17.', numbers: '5 × (9 + 8 + 7) + 8 = 128 eighths. ' + ILL, listen: 'Tool, "Lateralus" (2001).' , src: [['Lateralus (song)', 'https://en.wikipedia.org/wiki/Lateralus_(song)']] },
  [ { sound: 'tom', name: 'Chain 9+8+7 ×5 + 8', len: 128, div: 2, chain: lateral.join('+'), p: chain(lateral, [3, 6]) }, { sound: 'kick', name: 'Kick (4/4)', len: 4, div: 1, p: 'X...' }, ...fourFour(), frame ], ['Prog']),
mk('Growing bars: 3 to 15, then 11', 126, 3, ['Odd & mixed meter'],
  { what: 'An additive process in the spirit of Philip Glass and the TTNG bridge: each bar of the chain is one eighth longer than the last, from 3/8 up to 15/8, and a closing 11/8 brings the total to 16 bars of 4/4.', numbers: '3 + 4 + … + 15 + 11 = 128 eighths. ' + ILL, listen: 'Philip Glass, Music in Fifths; TTNG, "Cat Fantastic".' },
  [ { sound: 'kick', name: 'Growing chain', len: 128, div: 2, chain: grow.join('+'), p: chain(grow, [2]) }, { sound: 'clap', name: 'Clap (chain bars)', len: 128, div: 2, p: inside(grow, [2]), level: 0.4 }, ...fourFour(), frame ], ['Math rock', 'Minimalism & art music']),
mk('Fibonacci arch', 110, 3, ['Odd & mixed meter'],
  { what: 'A chain of Fibonacci-length bars that rises and falls: 2, 3, 5, 8, 13, 21, 34, then back down 21, 13, 5, 3. The long middle bar floats over the 4/4 pulse; the arch closes exactly on bar 17.', numbers: '2 + 3 + 5 + 8 + 13 + 21 + 34 + 21 + 13 + 5 + 3 = 128 eighths. ' + ILL, listen: 'Imagined.' },
  [ { sound: 'kick', name: 'Fibonacci chain', len: 128, div: 2, chain: fib.join('+'), p: chain(fib, [1]) }, { sound: 'clave', name: 'Rim (chain inner)', len: 128, div: 2, p: inside(fib, [3, 5, 8, 13, 21]), level: 0.45 }, ...fourFour(), frame ], ['Prog']),
mk('Sixteen-bar tihai', 100, 3, ['Timelines & cycles'],
  { what: 'A tihai stretched to a whole 16-bar phrase: a 40-eighth phrase (eight groups of five) played three times with two 4-eighth rests, so the last stroke of the third phrase falls on bar 17, the sam. The fives also cut across the 4/4 kick the whole way.', numbers: '3 × 40 + 2 × 4 = 128 eighths. Tihai arithmetic is traditional; this phrase is ours.', listen: 'Any Hindustani tabla solo ending; Shakti.', src: [['Tihai', 'https://en.wikipedia.org/wiki/Tihai']] },
  [ { sound: 'congahi', name: 'Tihai (5s)', len: 128, div: 2, p: chain(tihai, [2, 3]) + '....' + chain(tihai, [2, 3]) + '....' + chain(tihai, [2, 3]) },
    { sound: 'kick', name: 'Kick (4/4)', len: 4, div: 1, p: 'X.x.' }, { sound: 'chat', name: 'Hat', len: 2, div: 2, p: 'x.', level: 0.35 }, { sound: 'clap', name: 'Sam (bar 1 of 16)', len: 128, div: 2, p: 'X' + '.'.repeat(127), level: 0.6 } ], ['Classical Indian'], ['South Asia']),
mk('Sixty-four triplets', 104, 3, ['Polyrhythm'],
  { what: 'A 64-step bell line in triplet eighths: it fills 21⅓ beats, so it starts each pass at a new point in the 4/4 bar and only lands back on beat 1 after three passes, which is exactly 16 bars.', numbers: '64 triplet eighths × 3 = 192 = 64 beats = 16 bars. ' + ILL, listen: 'Imagined.' },
  [ { sound: 'kick', name: 'Kick (4/4)', p: 'X.....x...X.....' }, ...fourFour(), { sound: 'bell', name: 'Bell (64 triplets)', len: 64, div: 3, p: 'X.x.xx.x.x.x'.repeat(5) + 'x.x.' }, frame ], ['Foundations']),
mk('Sixty-four quintuplets', 92, 4, ['Polyrhythm'],
  { what: 'Hats in quintuplet 16ths on a 64-step loop: each pass lasts 12.8 beats and starts somewhere new against the 4/4 kick and snare, landing back on beat 1 only after five passes, at bar 17.', numbers: '64 quintuplets × 5 = 320 = 64 beats = 16 bars. ' + ILL, listen: 'Imagined; think Animals as Leaders\' quintuplets.' },
  [ { sound: 'kick', name: 'Kick', p: 'X.......X..x....' }, { sound: 'snare', name: 'Snare', p: '....X.......X...' }, { sound: 'chat', name: 'Hat (64 quintuplets)', len: 64, div: 5, p: 'Xxxgx'.repeat(12) + 'Xxgx', level: 0.45 }, frame ], ['Prog', 'Metal']),
mk('Sixty-four septuplets', 84, 4, ['Polyrhythm'],
  { what: 'A rim line in septuplet 16ths on a 64-step loop, accented in 4s so it also pulls against its own beat: each pass lasts about 9.1 beats, and after seven passes it lands on bar 17 with the 4/4 kit.', numbers: '64 septuplets × 7 = 448 = 64 beats = 16 bars. ' + ILL, listen: 'Imagined.' },
  [ { sound: 'kick', name: 'Kick', p: 'X.........x.....' }, { sound: 'snare', name: 'Snare', p: '....X.......X...' }, { sound: 'clave', name: 'Rim (64 septuplets)', len: 64, div: 7, p: 'Xxgx'.repeat(16), level: 0.5 }, { sound: 'ride', name: 'Ride', len: 4, p: 'x...', level: 0.3 }, frame ], ['Prog']),
mk('Primes 5, 7 and 11, cut at sixteen', 112, 3, [],
  { what: 'Three percussion loops of 5, 7 and 11 sixteenths over a plain kick and snare. Any two of them meet at their own times, but all of them meet the bar only when the 16-bar truncation brings them home.', numbers: 'LCM of 5, 7, 11 and 16 is 6,160 sixteenths (385 bars); truncation makes it 16. ' + ILL, listen: 'Imagined.' },
  [ { sound: 'kick', name: 'Kick', p: 'X.......X.......' }, { sound: 'snare', name: 'Snare', p: '....X.......X...' }, { sound: 'clave', name: 'Rim (5)', len: 5, p: 'X.x..', reset: T16, level: 0.5 }, { sound: 'congalo', name: 'Low perc (7)', len: 7, p: 'X..x.x.', reset: T16 }, { sound: 'congahi', name: 'High perc (11)', len: 11, p: 'x.x..x.x.x.', reset: T16, level: 0.5 }, frame ], ['Electronic']),
mk('Djent 13 and 15', 90, 3, [],
  { what: 'Two low riffs, 13 and 15 sixteenths long, against a 4/4 china and backbeat. They slide past each other and the bar for the whole phrase, then truncation snaps them back on bar 17.', numbers: '13 × 15 × 16 = 3,120 sixteenths without the cut; 256 with it. ' + ILL, listen: 'Periphery; Meshuggah.' },
  [ { sound: 'kick', name: 'Kick riff (13)', len: 13, p: 'X.xx.x..xx.x.', reset: T16 }, { sound: 'snare', name: 'Snare (beat 3)', p: '........X.......' }, { sound: 'tom', name: 'Low riff (15)', len: 15, p: 'x..x.x..x..xx..', reset: T16, level: 0.6 }, { sound: 'crash', name: 'China (quarters)', len: 4, p: 'x...', level: 0.4 } ]),
mk('Rachenitsa and kopanitsa over four', 140, 3, ['Odd & mixed meter'],
  { what: 'Two Balkan aksak meters at once against 4/4: a rachenitsa (7/8 as 2+2+3) on the toms and a kopanitsa (11/16 as 2+2+3+2+2) on the rim, both truncated at the 16-bar line.', numbers: 'Cycles of 3.5 and 2.75 beats against 4: all three meet only at 16 bars. Aksak groupings are traditional; the layering is ours.', listen: 'Bulgarian wedding bands; Ivo Papazov.', src: [['Aksak', 'https://en.wikipedia.org/wiki/Aksak']] },
  [ { sound: 'kick', name: 'Kick (4/4)', len: 4, div: 1, p: 'X...' }, { sound: 'snare', name: 'Snare (4/4)', p: '....X.......X...', level: 0.6 }, { sound: 'tom', name: 'Rachenitsa 7/8', len: 7, div: 2, groups: '2+2+3', p: 'X.X.X..', reset: T16 }, { sound: 'clave', name: 'Kopanitsa 11/16', len: 11, groups: '2+2+3+2+2', p: 'X.X.X..X.X.', reset: T16, level: 0.5 } ], ['Folk & traditional'], ['Balkans & Turkey']),
mk('Clave in five, bell in seven', 108, 3, ['Timelines & cycles'],
  { what: 'A 2-3 son clave stretched into a 5/4 bar (20 sixteenths) and a bell figure in 7/8 (14 sixteenths) over a 4/4 conga groove. Both are truncated at 16 bars, where everything lines up again.', numbers: 'LCM of 20, 14 and 16 is 560 sixteenths (35 bars); truncation makes it 16. ' + ILL, listen: 'Imagined.' },
  [ { sound: 'kick', name: 'Kick (4/4)', p: 'X.......X.......' }, { sound: 'clave', name: 'Clave (5/4)', len: 20, p: '..x.x...X..x...x....', reset: T16 }, { sound: 'congalo', name: 'Conga (4/4)', p: '..x.xx....x.xx.x', level: 0.5 }, { sound: 'agogo', name: 'Bell (7/8)', len: 14, p: 'X.x.xx.x.x.x..', reset: T16, level: 0.55 }, frame ], ['Latin & Caribbean'], ['Cuba & Caribbean']),
mk('Four loops, one landing', 116, 4, [],
  { what: 'Loops of 5, 6, 7 and 9 sixteenths, each with a different way home: the 5 and 7 are truncated at the 16-bar line, while the 6 and 9 use Cadence-fix and play their endings into it. Listen to how differently each lane arrives on bar 17.', numbers: 'LCM of 5, 6, 7, 9 and 16 is 5,040 sixteenths; the policies make it 256. ' + ILL, listen: 'Imagined.' },
  [ { sound: 'kick', name: 'Kick (5, truncate)', len: 5, p: 'X..x.', reset: T16 }, { sound: 'snare', name: 'Snare (4/4)', p: '....X.......X...' }, { sound: 'clap', name: 'Clap (6, cadence)', len: 6, p: '...x.x', reset: C16, level: 0.5 }, { sound: 'chat', name: 'Hat (7, truncate)', len: 7, p: 'x.xx.x.', reset: T16, level: 0.4 }, { sound: 'tom', name: 'Tom (9, cadence)', len: 9, p: 'X...x..xx', reset: C16, level: 0.6 }, frame ], ['Electronic']),
mk('Displaced bells: 17 against 16', 104, 2, [],
  { what: 'One bell line exactly one sixteenth longer than the bar: every bar it starts a sixteenth later, sliding all the way around the bar, until the 16-bar truncation brings it home just before it would have come back by itself.', numbers: '17 against 16 would realign after 17 bars; truncation lands it at 16. ' + ILL, listen: 'Imagined; a cousin of Reich\'s phasing and Gavin Harrison\'s displacement.' },
  [ { sound: 'kick', name: 'Kick', p: 'X.....x...X.....' }, { sound: 'snare', name: 'Snare', p: '....X.......X...' }, { sound: 'chat', name: 'Hat', p: 'x.x.x.x.x.x.x.x.', level: 0.35 }, { sound: 'agogo', name: 'Bell (17)', len: 17, p: 'X..x..x...x.x..x.', reset: T16 }, frame ], ['Minimalism & art music']),
];

const api = { SIXTEEN, SET };
if (typeof module !== 'undefined' && module.exports) module.exports = api; else root.PolySixteen = api;
})(typeof window !== 'undefined' ? window : globalThis);
