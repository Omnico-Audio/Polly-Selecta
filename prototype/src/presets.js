// Polly Selecta — artist presets. Each models a technique (not a recording) and carries teaching notes.
(function (root) {
'use strict';
const SND = { kick: 0, snare: 1, clap: 2, chat: 3, ohat: 4, clave: 5, shaker: 6, congahi: 7, congalo: 8, bell: 9, agogo: 10, tom: 11, belltone: 12, kalimba: 13, click: 14, sub: 15, ride: 16, crash: 17 };

const LANES = 8;
const range = n => Array.from({ length: n }, (_, i) => i);

const PRESETS = [
{
  name: 'Three clocks', concept: 'mixed',
  tags: { set: ['Start here'], tech: ['Polyrhythm', 'Polymeter', 'Polytempo'], genre: ['Foundations'], origin: ['Imagined'], level: 1 },
  bpm: 112,
  notes: {
    what: 'A tour of all three ideas at once. Kick and snare keep a plain 16-step bar. The hat runs 12 steps (polymeter), the conga plays 3 notes across 4 beats (polyrhythm), and the bell runs at 3:2 of the host tempo (polytempo).',
    numbers: '16 against 12 steps realign every 48 steps (3 bars). The 3:2 bell starts a cycle with the bar every 2 bars. Everything lines up together every 6 bars, which is what the forecast in the header counts down to.',
    listen: 'Mute lanes one at a time to hear each clock on its own, then switch to the circle view.',
  },
  lanes: [
    { sound: 'kick', hits: [0, 6, 10], acc: [0] },
    { sound: 'snare', hits: [4, 12] },
    { sound: 'chat', len: 12, hits: [0, 2, 3, 5, 6, 8, 9, 11], acc: [0] },
    { sound: 'congahi', mode: 'span', len: 3, spanBeats: 4, hits: [0, 1, 2], acc: [0] },
    { sound: 'bell', len: 8, div: 2, tempo: 1.5, hits: [0, 3, 5], acc: [0] },
  ],
},
{
  name: 'Agbadza bell', concept: 'rhythm',
  tags: { set: ['Artist studies'], tech: ['Polyrhythm', 'Timelines & cycles'], genre: ['Folk & traditional'], origin: ['West Africa'], level: 1 },
  bpm: 120,
  notes: {
    what: 'The Ewe standard bell pattern from Ghana: 7 strokes over 12 pulses. It works as a timeline that every other part is measured against. Here the other lanes divide the same bar into 2, 3, 4 and 6.',
    numbers: 'Bell X.X.XX.X.X.X over 12 pulses. The 4-lane is the four main beats and the 3-lane plays three against them (3:4). The shaker starts on the bell\'s second stroke, as the axatse rattle does.',
    listen: 'Ewe Agbadza recordings; David Locke\'s Agbadza study is the standard reference.',
  },
  lanes: [
    { sound: 'bell', len: 12, div: 3, hits: [0, 2, 4, 5, 7, 9, 11], acc: [0] },
    { sound: 'shaker', len: 12, div: 3, hits: [2, 3, 5, 6, 8, 9, 11, 0] },
    { sound: 'kick', name: 'Beats (4)', mode: 'span', len: 4, spanBeats: 4, hits: [0, 1, 2, 3], acc: [0] },
    { sound: 'congalo', name: 'Two (2)', mode: 'span', len: 2, spanBeats: 4, hits: [0, 1] },
    { sound: 'congahi', name: 'Three (3)', mode: 'span', len: 3, spanBeats: 4, hits: [0, 1, 2], acc: [0] },
    { sound: 'chat', name: 'Six (6)', mode: 'span', len: 6, spanBeats: 4, hits: range(6), level: 0.5 },
  ],
},
{
  name: 'Afro Blue 3:2', concept: 'rhythm',
  tags: { set: ['Artist studies'], tech: ['Polyrhythm'], genre: ['Jazz', 'Latin & Caribbean'], origin: ['Cuba & Caribbean', 'North America'], level: 2 },
  bpm: 96,
  notes: {
    what: 'Three against two, the cross-rhythm Mongo Santamaría built "Afro Blue" on. The clave lane is the 12/8 son clave with the 12↔16 morph switched on: drag Morph in the Rhythm tab and the same five strokes slide into 4/4 son clave.',
    numbers: '3 notes in the time of 2 beats against 2 notes in the same span. 12/8 clave strokes 1, 3, 5, 8, 10 become 4/4 strokes 1, 4, 7, 11, 13.',
    listen: 'Mongo Santamaría "Afro Blue" (1959); John Coltrane\'s version with Elvin Jones (1963).',
  },
  lanes: [
    { sound: 'clave', len: 12, mode: 'span', spanBeats: 4, morph: { on: true, amt: 0 }, hits: [0, 2, 4, 7, 9], acc: [0] },
    { sound: 'congahi', name: 'Three', mode: 'span', len: 3, spanBeats: 2, hits: [0, 1, 2], acc: [0] },
    { sound: 'congalo', name: 'Two', mode: 'span', len: 2, spanBeats: 2, hits: [0, 1] },
    { sound: 'chat', name: 'Ride', len: 12, div: 3, hits: [0, 2, 3, 5, 6, 8, 9, 11], acc: [0, 3, 6, 9], level: 0.55 },
    { sound: 'sub', mode: 'span', len: 4, spanBeats: 4, hits: [0, 2], tune: 7 },
  ],
},
{
  name: 'Tony Allen limbs', concept: 'rhythm',
  tags: { set: ['Artist studies'], tech: ['Polyrhythm', 'Interlocking'], genre: ['Afrobeat & African pop'], origin: ['West Africa'], level: 3 },
  bpm: 112,
  notes: {
    what: 'Afrobeat drumming as four independent limbs, each in its own subdivision, which Tony Allen described as orchestration by itself. Hat in 16ths, snare in 8th-note triplets, kick in 16ths with double strokes, hat foot in quintuplets.',
    numbers: 'Lanes divide the bar into 16, 12, 16 and 5. The triplet snare ghost notes rub against the straight hat; the 5-lane realigns with the bar every bar but never matches any other grid inside it.',
    listen: 'Fela Kuti with Tony Allen, "Zombie" (1976) and "No Agreement" (1977).',
  },
  lanes: [
    { sound: 'chat', name: 'Right hand', hits: [0, 2, 3, 4, 6, 7, 8, 10, 11, 12, 14, 15], acc: [2, 6, 10, 14], level: 0.6 },
    { sound: 'snare', name: 'Left hand', len: 12, mode: 'span', spanBeats: 4, hits: [3, 5, 9, 11], acc: [3, 9], level: 0.7 },
    { sound: 'kick', name: 'Right foot', hits: [0, 1, 8, 10, 11], acc: [0] },
    { sound: 'click', name: 'Left foot', mode: 'span', len: 5, spanBeats: 4, hits: range(5), level: 0.45 },
    { sound: 'congalo', hits: [6, 14], level: 0.5 },
  ],
},
{
  name: 'Dilla offsets', concept: 'rhythm',
  tags: { set: ['Artist studies'], tech: ['Microtiming'], genre: ['Hip-hop & neo-soul'], origin: ['North America'], level: 2 },
  bpm: 88,
  notes: {
    what: 'J Dilla\'s "drunk" feel: some parts sit on the grid while others sit early or late by a fixed amount, the same way every bar. Here the snare is straight, the clap is 14 ms early and the hats are 22 ms late with a light swing.',
    numbers: 'Offsets in milliseconds, set per lane in the Rhythm tab. Because they repeat exactly, the feel is a deliberate cross-rhythm, not sloppiness.',
    listen: 'Slum Village "Get Dis Money"; J Dilla "E=mc2".',
  },
  lanes: [
    { sound: 'kick', hits: [0, 7, 10], acc: [0] },
    { sound: 'snare', hits: [4, 12] },
    { sound: 'clap', hits: [4, 12], msOffset: -14, level: 0.55 },
    { sound: 'chat', hits: [0, 2, 4, 6, 8, 10, 11, 12, 14], acc: [0, 8], msOffset: 22, swing: 0.16, level: 0.55 },
    { sound: 'sub', hits: [0, 7, 10], tune: 3 },
  ],
},
{
  name: 'Clapping Music', concept: 'meter',
  tags: { set: ['Artist studies'], tech: ['Polymeter'], genre: ['Minimalism & art music'], origin: ['North America'], level: 2 },
  bpm: 60,
  notes: {
    what: 'Steve Reich\'s piece for two clappers. Both play the same 12-pulse pattern; the second moves one pulse ahead every 8 repeats (Rotate on wrap in the Meter tab) until, after 12 moves, they are back in unison.',
    numbers: 'Pattern XXX.XX.X.XX. over 12 pulses. 12 shifts × 8 repeats = 96 bars to return to unison, which is what the forecast shows.',
    listen: 'Steve Reich, Clapping Music (1972).',
  },
  lanes: [
    { sound: 'clap', name: 'Clapper 1', len: 12, div: 3, hits: [0, 1, 2, 4, 5, 7, 9, 10], pan: -0.6 },
    { sound: 'clap', name: 'Clapper 2', len: 12, div: 3, hits: [0, 1, 2, 4, 5, 7, 9, 10], pan: 0.6, tune: 3, rotate: { amt: 1, every: 8 } },
  ],
},
{
  name: 'Bleed', concept: 'meter',
  tags: { set: ['Artist studies'], tech: ['Polymeter'], genre: ['Metal'], origin: ['Europe'], level: 3 },
  bpm: 115,
  notes: {
    what: 'Meshuggah\'s approach: a short odd-length kick cell loops against a steady 4/4 hat and snare. Here a 3-step kick cell (16th-16th-8th) runs against 16 steps, and the Truncate reset policy cuts it off and restarts it every 4 bars, so the phrase still lands.',
    numbers: '3 against 16 would realign after 48 steps (3 bars). The 4-bar frame (64 steps) leaves one step over, so the cell is truncated, as in "Lethargica". Switch the policy to Free to hear it run on, or Cadence-fix to rewrite the last cell.',
    listen: 'Meshuggah "Bleed" (obZen, 2008).',
  },
  lanes: [
    { sound: 'kick', name: 'Kick cell', len: 3, hits: [0, 1], acc: [0], reset: { policy: 'truncate', frameBars: 4 } },
    { sound: 'chat', name: 'Hat (4/4)', len: 8, div: 2, hits: range(8), acc: [0, 2, 4, 6], level: 0.55 },
    { sound: 'snare', hits: [8], acc: [8] },
    { sound: 'ohat', hits: [0], level: 0.35, len: 16 },
  ],
},
{
  name: 'Lateralus chain', concept: 'meter',
  tags: { set: ['Artist studies'], tech: ['Odd & mixed meter'], genre: ['Prog'], origin: ['North America'], level: 2 },
  bpm: 98,
  notes: {
    what: 'Tool\'s "Lateralus" chorus steps through bars of 9/8, 8/8 and 7/8. The tom lane is a meter chain 9+8+7: its accents mark each bar of the chain, and it lines up with the plain 4/4 lanes whenever the chain total meets the bar line.',
    numbers: '9 + 8 + 7 = 24 eighth notes = exactly 3 bars of 4/4, so the realignment flash fires every 3 bars. Danny Carey later noted 987 is a Fibonacci number.',
    listen: 'Tool "Lateralus" and "Schism" (Lateralus, 2001).',
  },
  lanes: [
    { sound: 'tom', name: 'Chain 9+8+7', len: 24, div: 2, chain: '9+8+7', hits: [0, 3, 6, 9, 11, 13, 15, 17, 19, 21], acc: [] },
    { sound: 'chat', name: 'Hat 4/4', len: 8, div: 2, hits: range(8), level: 0.5 },
    { sound: 'kick', len: 4, div: 1, hits: [0], acc: [0] },
    { sound: 'snare', len: 8, div: 2, hits: [4] },
  ],
},
{
  name: 'Miśra chāpu over Ādi', concept: 'meter',
  tags: { set: ['Artist studies'], tech: ['Polymeter', 'Timelines & cycles'], genre: ['Classical Indian'], origin: ['South Asia'], level: 3 },
  bpm: 120,
  notes: {
    what: 'Two Carnatic tāla cycles layered on one beat. Miśra chāpu is 7 beats grouped 3+2+2; Ādi is 8 beats grouped 4+2+2. Each lane carries its own accents (typed in Groups), so the layers keep their inner stress while they drift.',
    numbers: '7 against 8 beats realign after 56 beats (14 bars). The shaker counts the aksharas, 4 per beat.',
    listen: 'Carnatic performances in Miśra chāpu and Ādi tāla.',
  },
  lanes: [
    { sound: 'congahi', name: 'Miśra chāpu 7', len: 7, div: 1, groups: '3+2+2', hits: [0, 3, 5, 6] },
    { sound: 'congalo', name: 'Ādi 8', len: 8, div: 1, groups: '4+2+2', hits: [0, 4, 6] },
    { sound: 'shaker', name: 'Aksharas', len: 4, hits: [0, 1, 2, 3], level: 0.4 },
    { sound: 'agogo', len: 7, div: 1, hits: [0], level: 0.5, tune: 5 },
  ],
},
{
  name: "It's Gonna Rain", concept: 'tempo',
  tags: { set: ['Artist studies'], tech: ['Polytempo'], genre: ['Minimalism & art music'], origin: ['North America'], level: 2 },
  bpm: 100,
  notes: {
    what: 'Steve Reich\'s tape phasing: two copies of one loop on two machines that run at very slightly different speeds. The right copy (the phase twin) runs 0.5% fast, so it slides ahead through every offset, panned hard left and right.',
    numbers: '201:200 tempo ratio. The twin gains one full 4-beat loop every 800 beats, so the two realign after 200 bars, which the forecast shows. Watch the phase readout drift.',
    listen: 'Steve Reich "It\'s Gonna Rain" (1965) and "Piano Phase" (1967).',
  },
  lanes: [
    { sound: 'kalimba', name: 'Loop (left)', len: 8, div: 2, hits: [0, 1, 3, 4, 6], acc: [0], pan: -0.9 },
    { sound: 'kalimba', name: 'Twin (right)', len: 8, div: 2, hits: [0, 1, 3, 4, 6], acc: [0], pan: 0.9, tempo: 1.005, tune: 0.07 },
  ],
},
{
  name: 'Nancarrow 17:18:19:20', concept: 'tempo',
  tags: { set: ['Artist studies'], tech: ['Polytempo'], genre: ['Minimalism & art music'], origin: ['North America'], level: 4 },
  bpm: 100,
  notes: {
    what: 'Conlon Nancarrow\'s tempo canon: four voices play the same material at tempos 85, 90, 95 and 100. A convergence point has been set at bar 17, so the voices close in, meet exactly there, then spread apart again (an arch canon).',
    numbers: 'Tempo ratios 17:20, 18:20, 19:20, 20:20. Use the convergence flag in the header to move the meeting point.',
    listen: 'Conlon Nancarrow, Study for Player Piano No. 36.',
  },
  converge: 17,
  lanes: [
    { sound: 'belltone', name: 'Voice 85', len: 8, div: 2, hits: [0, 2, 3, 5, 6], acc: [0], tempo: 17 / 20, tune: -5, pan: -0.6 },
    { sound: 'belltone', name: 'Voice 90', len: 8, div: 2, hits: [0, 2, 3, 5, 6], acc: [0], tempo: 18 / 20, tune: 0, pan: -0.2 },
    { sound: 'belltone', name: 'Voice 95', len: 8, div: 2, hits: [0, 2, 3, 5, 6], acc: [0], tempo: 19 / 20, tune: 4, pan: 0.2 },
    { sound: 'belltone', name: 'Voice 100', len: 8, div: 2, hits: [0, 2, 3, 5, 6], acc: [0], tempo: 1, tune: 7, pan: 0.6 },
  ],
},
{
  name: 'Unanswered Question', concept: 'tempo',
  tags: { set: ['Artist studies'], tech: ['Polytempo'], genre: ['Minimalism & art music'], origin: ['North America'], level: 3 },
  bpm: 72,
  notes: {
    what: 'Charles Ives sets slow strings at one unchanging tempo while the woodwinds answer faster with each entry, so their bar lines stop matching. The low lane is the anchor locked to the host; the two upper lanes follow a tempo staircase that steps up every 4 bars.',
    numbers: 'Staircase ×1, ×1.25, ×1.5, ×1.875, ×2.25, ×2.75 at bars 1, 5, 9, 13, 17, 21. Restart the transport to hear it from the start.',
    listen: 'Charles Ives, The Unanswered Question (1908, revised 1930–35).',
  },
  lanes: [
    { sound: 'sub', name: 'Strings (anchor)', len: 8, div: 1, hits: [0, 4], level: 0.7 },
    { sound: 'belltone', name: 'Question', len: 16, div: 1, hits: [0, 1, 2, 3, 5], tune: -2, level: 0.5 },
    { sound: 'kalimba', name: 'Winds', len: 6, div: 2, hits: [0, 1, 2, 4], tempoMap: [{ bar: 0, m: 1 }, { bar: 4, m: 1.25 }, { bar: 8, m: 1.5 }, { bar: 12, m: 1.875 }, { bar: 16, m: 2.25 }, { bar: 20, m: 2.75 }] },
    { sound: 'clave', name: 'Winds 2', len: 5, div: 2, hits: [0, 2, 3], level: 0.45, tempoMap: [{ bar: 0, m: 1 }, { bar: 4, m: 1.25 }, { bar: 8, m: 1.5 }, { bar: 12, m: 1.875 }, { bar: 16, m: 2.25 }, { bar: 20, m: 2.75 }] },
  ],
},
{
  name: 'Airport loops', concept: 'tempo',
  tags: { set: ['Artist studies'], tech: ['Polytempo'], genre: ['Electronic', 'Minimalism & art music'], origin: ['Europe'], level: 2 },
  bpm: 100,
  notes: {
    what: 'Brian Eno built Music for Airports from tape loops of unrelated lengths, so the notes keep meeting in new combinations. These lanes have lengths in seconds rather than steps, still clocked by the host transport.',
    numbers: 'Loops of 23.5, 25.875, 29.94 and 31.8 seconds. Eno said they were not likely to come back into sync; the forecast agrees, showing no realignment within 10,000 bars.',
    listen: 'Brian Eno, Ambient 1: Music for Airports (1978), especially "2/1".',
  },
  lanes: [
    { sound: 'belltone', name: 'Loop 23.5 s', len: 8, spanSec: 23.5, hits: [0, 3], tune: 0 },
    { sound: 'kalimba', name: 'Loop 25.9 s', len: 8, spanSec: 25.875, hits: [0, 5], tune: -5 },
    { sound: 'belltone', name: 'Loop 29.9 s', len: 8, spanSec: 29.9375, hits: [2], tune: 7 },
    { sound: 'sub', name: 'Loop 31.8 s', len: 4, spanSec: 31.8, hits: [0], tune: 12, level: 0.6 },
  ],
},
];

/** Pattern string: X accent, x hit, g ghost, 1-9 velocity, anything else rest. */
function parsePattern(str) {
  return Array.from(str).map(ch => {
    if (ch === 'X') return { v: 2 };
    if (ch === 'x') return { v: 1 };
    if (ch === 'g') return { v: 1, vel: 0.28 };
    if (ch >= '1' && ch <= '9') return { v: 1, vel: +ch / 9 };
    return { v: 0 };
  });
}

/** Fixed lane order, drum first, like Pullup Selecta's Bank A: every preset puts each part in the slot of its role,
 *  so a sample loaded into a slot stays meaningful when you change preset. */
const SLOTS = [['Kick', 'kick'], ['Snare', 'snare'], ['Rim', 'clave'], ['Clap', 'clap'], ['Hat', 'chat'], ['Low perc', 'congalo'], ['High perc', 'congahi'], ['Bell / cymbal', 'agogo']];
// Only drum-kit parts have fixed slots; hand drums, bells and tuned parts keep the preset's own order in the free lanes.
const ROUTE = { kick: [0], snare: [1, 3], clave: [2], clap: [3, 1], chat: [4, 7], shaker: [4, 7], ohat: [7, 4], ride: [7, 4], crash: [7, 4] };
const FALLBACK = [5, 6, 7, 2, 3, 4, 1, 0];
const soundId = snd => typeof snd === 'string' ? snd : Object.keys(SND).find(k => SND[k] === snd);

/** Which slot each preset part goes to. Drum-kit presets (a snare, or a kick with clap or hats) put kit parts in fixed lanes;
 *  ensembles (most traditional and international presets) keep their own order. */
function assignSlots(specs) {
  const ids = specs.map(sp => soundId(sp.sound));
  const kit = ids.includes('snare') || (ids.includes('kick') && ids.some(x => x === 'clap' || x === 'chat'));
  if (!kit) return specs.map((_, i) => i); // an ensemble, not a drum kit: keep its order
  const slotOf = Array(specs.length).fill(-1), used = Array(SLOTS.length).fill(false);
  const take = (i, s) => { if (s != null && !used[s] && slotOf[i] < 0) { used[s] = true; slotOf[i] = s; } };
  const PRI = ['kick', 'snare', 'clap', 'chat', 'clave', 'ohat', 'ride', 'crash', 'shaker'];
  const order = ids.map((_, i) => i).sort((x, y) => (PRI.indexOf(ids[x]) + 99) % 99 - (PRI.indexOf(ids[y]) + 99) % 99 || x - y);
  order.forEach(i => take(i, (ROUTE[ids[i]] || [])[0]));
  ids.forEach((id, i) => (ROUTE[id] || []).forEach(s => take(i, s)));
  ids.forEach((id, i) => FALLBACK.forEach(s => take(i, s)));
  return slotOf;
}

/** Build the full set of lanes from a preset, each part in its role's slot. */
function build(preset, E, soundNames) {
  const lanes = Array.from({ length: LANES }, (_, i) => {
    const l = E.newLane(i);
    l.sound = SND[SLOTS[i][1]];
    l.name = SLOTS[i][0];
    return l;
  });
  const slotOf = assignSlots(preset.lanes);
  preset.lanes.forEach((spec, i) => {
    const l = lanes[slotOf[i]];
    const sound = typeof spec.sound === 'string' ? SND[spec.sound] : spec.sound;
    l.sound = sound;
    l.name = spec.name || (soundNames ? soundNames[sound] : l.name);
    for (const k of ['len', 'mode', 'div', 'spanBeats', 'spanSec', 'tempo', 'tempoMap', 'msOffset', 'swing', 'groups', 'chain', 'level', 'pan', 'tune', 'decay', 'cutoff', 'concept']) {
      if (spec[k] !== undefined) l[k] = JSON.parse(JSON.stringify(spec[k]));
    }
    if (spec.morph) l.morph = Object.assign({}, spec.morph);
    if (spec.rotate) l.rotate = Object.assign({}, spec.rotate);
    if (spec.reset) l.reset = Object.assign({}, spec.reset);
    if (spec.build && E.buildGroups) {
      const r = E.buildGroups(spec.build);
      if (r.err) throw new Error(`${preset.name}: ${r.err}`);
      l.mode = 'grid'; l.div = 4; l.len = r.len; l.groups = ''; l.chain = '';
      r.steps.forEach((st, i) => Object.assign(l.pattern[i], E.newStep(), st));
      l.build = JSON.parse(JSON.stringify(spec.build));
    }
    if (spec.p) parsePattern(spec.p).forEach((st, i) => { if (i < l.pattern.length) Object.assign(l.pattern[i], st); });
    (spec.hits || []).forEach(h => { l.pattern[h].v = 1; });
    (spec.acc || []).forEach(h => { l.pattern[h].v = 2; });
    Object.entries(spec.subs || {}).forEach(([h, n]) => { l.pattern[h].sub = n; });
    (spec.nudges || []).forEach((n, i) => { if (n && l.pattern[i]) l.pattern[i].nudge = Math.max(-0.5, Math.min(0.5, n)); });
    (spec.pitches || []).forEach((n, i) => { if (n && l.pattern[i]) l.pattern[i].pitch = n; });
    Object.entries(spec.steps || {}).forEach(([h, o]) => { Object.assign(l.pattern[h], o); });
    if (spec.mute) l.mute = true;
  });
  return lanes;
}

const api = { PRESETS, SND, build, LANES, parsePattern, SLOTS, assignSlots };
if (typeof module !== 'undefined' && module.exports) module.exports = api; else root.PolyPresets = api;
})(typeof window !== 'undefined' ? window : globalThis);
