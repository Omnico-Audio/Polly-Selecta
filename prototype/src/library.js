// Polly Selecta — preset library: the atlas conversion plus the Minimal, Drunken master and Nested tuplets collections.
(function (root) {
'use strict';
const P = typeof module !== 'undefined' && module.exports ? require('./presets.js') : root.PolyPresets;
const A = typeof module !== 'undefined' && module.exports ? require('./atlas-data.js') : (typeof PolyAtlas !== 'undefined' ? PolyAtlas : root.PolyAtlas);
const SX = typeof module !== 'undefined' && module.exports ? require('./sixteen.js') : root.PolySixteen;
const MO = typeof module !== 'undefined' && module.exports ? require('./more.js') : root.PolyMore;
const RP = typeof module !== 'undefined' && module.exports ? require('./report.js') : root.PolyReport;
const TL = typeof module !== 'undefined' && module.exports ? require('./tool.js') : root.PolyTool;

// ---------- the menu's categories ----------
const CATS = {
  set: ['Start here', 'Twos and threes', 'Resolves in 16 bars', 'Artist studies', 'Minimal', 'Drunken master', 'Nested tuplets', 'African & diaspora', 'Electronic & IDM', 'Rhythm atlas', 'Genre survey'],
  tech: ['Polyrhythm', 'Polymeter', 'Polytempo', 'Odd & mixed meter', 'Additive rhythm', 'Tuplets', 'Microtiming', 'Syncopation', 'Interlocking', 'Timelines & cycles', 'Subdivision & speed'],
  genre: ['Foundations', 'Metal', 'Prog', 'Math rock', 'Electronic', 'Hip-hop & neo-soul', 'Jazz', 'Minimalism & art music', 'Afrobeat & African pop', 'Latin & Caribbean', 'Folk & traditional', 'Classical Indian', 'Gamelan'],
  origin: ['West Africa', 'Central & East Africa', 'Southern Africa', 'North Africa', 'Cuba & Caribbean', 'South America', 'North America', 'Europe', 'Balkans & Turkey', 'Middle East', 'South Asia', 'Southeast Asia', 'East Asia', 'Oceania', 'Found worldwide', 'Original'],
  level: ['Beginner', 'Intermediate', 'Advanced', 'Extreme'],
};

// ---------- small helpers ----------
const rng = seed => { let a = seed >>> 0; return () => { a = (a + 0x6D2B79F5) >>> 0; let t = Math.imul(a ^ (a >>> 15), 1 | a); t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; };
const rep = (str, n) => str.repeat(n);
const semis = (f, base) => 12 * Math.log2(f / base);
const r2 = x => Math.round(x * 100) / 100;

/** A seeded random walk of nudges (fractions of a step) that wanders up to `max` and comes home by the end. */
function walk(n, seed, stepSize, max, opts) {
  const r = rng(seed), out = new Array(n).fill(0); let x = (opts && opts.start) || 0;
  for (let i = 0; i < n; i++) {
    x += (r() * 2 - 1) * stepSize;
    if (opts && opts.bias) x += opts.bias(i / n);
    x = Math.max(-max, Math.min(max, x));
    const home = opts && opts.home === false ? 1 : Math.min(1, (n - i) / (n * 0.15)); // ease back to the grid
    out[i] = r2(x * home);
  }
  return out;
}

// ---------- atlas conversion ----------
const VOICE = { kick: 'kick', low: 'congalo', log: 'sub', floor: 'tom', snare: 'snare', high: 'congahi', tom: 'tom', clave: 'clave', clap: 'clap', clap2: 'clap', ride: 'ride', hh: 'chat', shaker: 'shaker', bell: 'bell', crash: 'crash', click: 'click', tone: 'kalimba' };
const BASIS = { trad: 'Traditional or documented pattern', struct: 'Documented structure, illustrative groove', demo: 'Concept demo' };
const ATLAS_TAGS = {
  'three-two': [['Polyrhythm'], ['Foundations'], ['Universal'], 1],
  'four-three': [['Polyrhythm'], ['Foundations', 'Jazz'], ['Universal'], 2],
  'polymeter': [['Polymeter'], ['Foundations'], ['Universal'], 1],
  'euclid': [['Timelines & cycles'], ['Foundations'], ['Universal'], 1],
  'bleed': [['Polymeter'], ['Metal'], ['Europe'], 3],
  'rational-gaze': [['Polymeter'], ['Metal'], ['Europe'], 4],
  'stengah': [['Polymeter'], ['Metal'], ['Europe'], 4],
  'atropos': [['Polymeter'], ['Metal'], ['North America'], 3],
  'fives': [['Polyrhythm', 'Tuplets'], ['Metal', 'Prog'], ['North America'], 3],
  'blast': [['Subdivision & speed'], ['Metal'], ['Europe'], 2],
  'time-feels': [['Subdivision & speed'], ['Metal'], ['Universal'], 1],
  'schism': [['Odd & mixed meter'], ['Prog', 'Metal'], ['North America'], 3],
  'lateralus': [['Odd & mixed meter'], ['Prog'], ['North America'], 2],
  'pneuma': [['Odd & mixed meter'], ['Prog'], ['North America'], 3],
  'fear': [['Polymeter', 'Odd & mixed meter'], ['Prog'], ['North America'], 4],
  'judith': [['Odd & mixed meter'], ['Prog'], ['North America'], 1],
  'pyramid': [['Odd & mixed meter'], ['Prog'], ['Europe'], 2],
  'never-meant': [['Polymeter'], ['Math rock'], ['North America'], 2],
  'weird-circles': [['Odd & mixed meter'], ['Math rock'], ['North America'], 2],
  'ttng': [['Odd & mixed meter'], ['Math rock'], ['Europe'], 2],
  'schaffel': [['Subdivision & speed', 'Polyrhythm'], ['Math rock', 'Electronic'], ['Europe'], 1],
  'seq-loops': [['Polymeter'], ['Electronic'], ['Europe'], 1],
  'dub': [['Polyrhythm'], ['Electronic'], ['Europe'], 2],
  'footwork': [['Polymeter'], ['Electronic'], ['North America'], 2],
  'dilla': [['Microtiming'], ['Hip-hop & neo-soul'], ['North America'], 2],
  'bell': [['Polyrhythm', 'Timelines & cycles'], ['Folk & traditional'], ['West Africa'], 1],
  'amadinda': [['Interlocking'], ['Folk & traditional'], ['Central & East Africa'], 2],
  'afrobeat': [['Interlocking'], ['Afrobeat & African pop'], ['West Africa'], 2],
  'amapiano': [['Interlocking'], ['Afrobeat & African pop'], ['Southern Africa'], 1],
  'clave': [['Timelines & cycles'], ['Latin & Caribbean'], ['Cuba & Caribbean'], 1],
  'dembow': [['Timelines & cycles'], ['Latin & Caribbean'], ['Cuba & Caribbean'], 1],
  'cumbia': [['Interlocking'], ['Latin & Caribbean'], ['South America'], 1],
  'chacarera': [['Polyrhythm'], ['Latin & Caribbean', 'Folk & traditional'], ['South America'], 2],
  'joropo': [['Odd & mixed meter'], ['Latin & Caribbean', 'Folk & traditional'], ['South America'], 2],
  'aksak': [['Odd & mixed meter'], ['Folk & traditional', 'Jazz'], ['Balkans & Turkey'], 2],
  'maqsum': [['Timelines & cycles'], ['Folk & traditional'], ['Middle East'], 1],
  'teental': [['Timelines & cycles'], ['Classical Indian'], ['South Asia'], 2],
  'jhaptal': [['Timelines & cycles', 'Odd & mixed meter'], ['Classical Indian'], ['South Asia'], 2],
  'adi': [['Timelines & cycles'], ['Classical Indian'], ['South Asia'], 2],
  'nadai': [['Tuplets'], ['Classical Indian'], ['South Asia'], 2],
  'tihai': [['Timelines & cycles'], ['Classical Indian'], ['South Asia'], 3],
  'kotekan': [['Interlocking'], ['Gamelan'], ['Southeast Asia'], 2],
  'irama': [['Subdivision & speed'], ['Gamelan'], ['Southeast Asia'], 2],
};
const EUCLID_ORIGIN = { 'Tresillo E(3,8)': 'Cuba & Caribbean', 'Cinquillo E(5,8)': 'Cuba & Caribbean', 'Bell E(7,12)': 'West Africa', '2+2+3 E(3,7)': 'Balkans & Turkey' };
// atlas entries built by hand below (their times don't sit on a grid), or already covered by an artist study
const SKIP = new Set(['nested', 'trap', 'manjanin', 'stambeli', 'nancarrow', 'clapping', 'eno', 'blast', 'time-feels']);

function barsOf(Pv) {
  let t = 0;
  return Pv.bars.map(b => {
    let ts = null, g = null, len;
    if (typeof b === 'string') ts = b; else if (typeof b[0] === 'number') { len = b[0]; ts = b[1]; g = b[2]; } else { ts = b[0]; g = b[1]; }
    if (len == null) { const [n, d] = ts.split('/').map(Number); len = n * Pv.pu / d; }
    const o = { start: t, len, ts, g }; t += len; return o;
  });
}

function convertLane(l, Pv, total, groups) {
  const out = { name: l.lab, sound: VOICE[l.v] || 'click', p: l.p };
  if (l.v === 'clap2') out.tune = 4;
  let len = l.p.length;
  if (len > total) { out.p = l.p.slice(0, total); len = total; }
  out.len = Math.min(128, len);
  const bars = total / Pv.pu; // in bars of 4/4
  if (l.m === 'span') { out.mode = 'span'; out.spanBeats = (l.span || total) * 4 / Pv.pu; }
  else {
    out.div = Pv.pu / 4;
    if (l.reset && Number.isInteger(l.reset / Pv.pu)) out.reset = { policy: 'truncate', frameBars: l.reset / Pv.pu };
    else if (total % len !== 0 && Number.isInteger(bars)) out.reset = { policy: 'truncate', frameBars: bars };
  }
  if (l.sw) out.swing = l.sw;
  if (l.sh) out.nudges = Array.from(out.p, ch => (ch !== '.' ? l.sh : 0));
  if (l.f) {
    const fs = Array.isArray(l.f) ? l.f : [l.f];
    const low = Math.min(...fs) < 140;
    if (l.v === 'log' || low) { out.sound = 'sub'; out.pitches = Array.from(out.p, (_, k) => r2(semis(fs[k % fs.length] * (l.v === 'log' ? 1 : 1), 65.41))); }
    else out.pitches = Array.from(out.p, (_, k) => r2(semis(fs[k % fs.length], 440)));
  }
  if (l.mute) out.mute = true;
  if (groups && len === total) out.groups = groups;
  return out;
}

function convert(ex, variant, params, label) {
  const Pv = Object.assign({}, ex, variant || {});
  if (ex.make) Object.assign(Pv, ex.make(params || ex.params || {}, Pv));
  if (!Pv.bars || Pv.lanes.some(l => l.t)) return null;
  const B = barsOf(Pv), total = B.reduce((a, b) => a + b.len, 0);
  const explicit = B.some(b => b.g) || B.some(b => b.ts && b.ts !== '4/4');
  const groups = explicit ? B.map(b => (b.g || [b.len]).join('+')).join('+') : '';
  const lanes = Pv.lanes.map(l => convertLane(l, Pv, total, groups)).slice(0, P.LANES);
  const tg = ATLAS_TAGS[ex.id] || [['Polyrhythm'], ['Foundations'], ['Universal'], 2];
  const origin = label && EUCLID_ORIGIN[label] ? [EUCLID_ORIGIN[label]] : tg[2];
  const bpm = Math.round((Pv.bpm || 100) * Pv.ppb * 4 / Pv.pu);
  return {
    name: ex.title.replace(/[“”]/g, '"') + (label ? ' · ' + label : ''),
    concept: 'mixed', bpm: Math.max(30, Math.min(300, bpm)),
    tags: { set: ['Atlas patterns'], tech: tg[0], genre: tg[1], origin, level: tg[3] },
    notes: { what: ex.text, numbers: `${ex.dev}. ${BASIS[ex.basis]}.`, listen: 'From your Layered time notation atlas.', src: ex.src || [] },
    lanes,
  };
}

// Presets removed because nothing in them is poly: every lane shares one grid and lines up every bar
// (bar-aligned timelines, mixed meter played by everyone at once, single-grid grooves).
const NOT_POLY = new Set([
 "Tihai skeleton",
 "Euclidean rhythms · Tresillo E(3,8)",
 "Euclidean rhythms · Cinquillo E(5,8)",
 "Euclidean rhythms · Bell E(7,12)",
 "Euclidean rhythms · 2+2+3 E(3,7)",
 "Euclidean rhythms · E(5,16)",
 "Tool, \"Schism\" (main alternation)",
 "Tool, \"Lateralus\" (chorus meters)",
 "Tool, \"Pneuma\" (verse cycle)",
 "A Perfect Circle, \"Judith\"",
 "Radiohead, \"Pyramid Song\" (chord rhythm)",
 "Tera Melos, \"Weird Circles\" (bridge)",
 "Growing bars (TTNG bridge)",
 "Schaffel shuffle (Battles, \"Atlas\")",
 "Amadinda interlocking (Uganda)",
 "Afrobeat-style groove",
 "Amapiano-style log drum",
 "Clave: son and rumba, 3-2 and 2-3 · Son 3-2",
 "Clave: son and rumba, 3-2 and 2-3 · Son 2-3",
 "Clave: son and rumba, 3-2 and 2-3 · Rumba 3-2",
 "Tresillo, cinquillo and dembow · Tresillo",
 "Tresillo, cinquillo and dembow · Cinquillo",
 "Tresillo, cinquillo and dembow · Dembow",
 "Cumbia (Colombian roots)",
 "Joropo: 6/8 and 3/4 in alternation",
 "Aksak: Balkan and Turkish asymmetric meters · Rachenitsa 7/8",
 "Aksak: Balkan and Turkish asymmetric meters · Kopanitsa 11/16",
 "Aksak: Balkan and Turkish asymmetric meters · 9/8 as 2+2+2+3",
 "Aksak: Balkan and Turkish asymmetric meters · 9/8 as 3+3+3",
 "Maqsum (Arabic rhythm)",
 "Teental (16 beats, Hindustani)",
 "Jhaptal (10 beats: 2+3+2+3)",
 "Adi tala (8 beats: 4+2+2, Carnatic)",
 "Nadai: changing the beat’s subdivision · Chatusra 4",
 "Tihai: a phrase three times, landing on sam",
 "Kotekan (Bali): interlocking parts",
 "Irama (Java): tempo levels · Irama I (2 per beat)",
 "Irama (Java): tempo levels · Irama II (4)",
 "Irama (Java): tempo levels · Irama III (8)",
 "Irama (Java): tempo levels · Irama IV (16)",
 "Highlife: clave on the bell",
 "Jùjú: interlocking guitars and talking drum",
 "Ethio-jazz 6/8 sway",
 "Songo (Los Van Van style)",
 "Batá conversation",
 "Bomba sicá: the dancer leads",
 "Landó cajón",
 "Samba batucada: three surdos",
 "Maracatu alfaias",
 "Baião",
 "Ten-beat dum-tak cycle (3+2+2+3)",
 "Kecak: interlocking chak, accelerating",
 "Eotmori: ten beats of 3s and 2s",
 "Taiko: jiuchi and ma",
 "Rush \"YYZ\": Morse code in 10/8",
 "Mathcore: the whole band changes meter",
 "Dance of Eternity: a new meter every bar",
 "Stravinsky: displaced accents",
 "Gahu",
 "Kpanlogo (Accra, 1960s)",
 "Kuku (djembe and dunun)",
 "Sabar and mbalax",
 "Soukous sebene (cavacha)",
 "Makossa (Douala)",
 "Afrobeats bounce",
 "Kwaito (slowed house)",
 "Shangaan electro",
 "Amen-style jungle break",
 "UK garage 2-step",
 "Drum and bass two-step",
 "Chicago house",
 "Electro (808)",
 "Ingoma: Burundi royal drummers",
 "Fontomfrom (Akan royal drums)",
 "Dùndún talking drums (Yoruba)",
 "Candomblé ijexá (Bahia)",
 "Garifuna punta",
 "Powwow drum: straight beat and honor beats",
 "Clapsticks and didgeridoo pulse",
 "Qawwali: claps and dholak"
]);

function atlasPresets() {
  const out = [];
  for (const ex of A.EX) {
    if (SKIP.has(ex.id)) continue;
    if (ex.presets) ex.presets.forEach(([lab, prm]) => { const c = convert(ex, null, prm, lab); if (c) out.push(c); });
    else if (ex.variants) ex.variants.forEach(v => { const c = convert(ex, v, null, v.name); if (c) out.push(c); });
    else { const c = convert(ex); if (c) out.push(c); }
  }
  return out;
}

// ---------- hand-built: patterns whose timing is off-grid or nested ----------
const NESTED = [
{
  name: 'Nested tuplets (Black Page style)', bpm: 56,
  tags: { set: ['Nested tuplets', 'Atlas patterns'], tech: ['Tuplets'], genre: ['Prog'], origin: ['North America'], level: 4 },
  notes: { what: 'Frank Zappa\'s "The Black Page" is in plain 4/4 but fills it with tuplets inside tuplets. Here a quarter-note triplet spans the first half bar, and its middle note is split into a quintuplet; the second half is straight 8ths. In the grid, the wide cell is the triplet, the bracket labels show the nesting.', numbers: 'Triplet across 8 sixteenths (3:2 against quarters), middle third split 5 ways: 5 notes in the time of 2/3 of a beat.', listen: '"The Black Page" (Zappa in New York, 1978).', src: [['The Black Page', 'https://en.wikipedia.org/wiki/The_Black_Page']] },
  lanes: [
    { sound: 'snare', name: 'Snare', len: 16, p: 'X.......X.x.x.x.', steps: { 0: { sub: 3, span: 8, nest: [1, 5, 1] } } },
    { sound: 'kick', name: 'Kick', len: 16, p: 'X.......X.......' },
    { sound: 'chat', name: 'Quarter pulse', len: 4, div: 1, p: 'xxxx', mute: true },
  ],
},
{
  name: 'Triplet of 5, 5 and 6', bpm: 60,
  tags: { set: ['Nested tuplets'], tech: ['Tuplets'], genre: ['Prog', 'Jazz'], origin: ['Imagined'], level: 4 },
  notes: { what: 'The figure the atlas describes from "The Black Page": a half-note triplet whose three notes are divided into 5, 5 and 6. Beat 3 is a quintuplet and beat 4 a septuplet, so every beat of the bar has a different subdivision.', numbers: 'Bar 1: triplet across 2 beats, parts split 5, 5, 6 (16 notes), then 5 in a beat, then 7 in a beat.', listen: 'Compare with the straight quarter pulse (unmute it).', src: [] },
  lanes: [
    { sound: 'snare', name: 'Snare', len: 16, p: 'X.......X...X...', steps: { 0: { sub: 3, span: 8, nest: [5, 5, 6] }, 8: { sub: 5, span: 4 }, 12: { sub: 7, span: 4 } } },
    { sound: 'kick', name: 'Kick', len: 4, div: 1, p: 'X...' },
    { sound: 'chat', name: 'Quarter pulse', len: 4, div: 1, p: 'xxxx', mute: true },
  ],
},
{
  name: 'Nadai: 4 · 3 · 5 · 7 in turn', bpm: 66,
  tags: { set: ['Nested tuplets', 'Atlas patterns'], tech: ['Tuplets'], genre: ['Classical Indian'], origin: ['South Asia'], level: 2 },
  notes: { what: 'Carnatic rhythm keeps the beat but changes how many syllables fill it. Each beat here is one tuplet cell: 4 (chatusra), 3 (tisra), 5 (khanda), 7 (misra). In konnakol: ta ka di mi · ta ki ta · ta di gi na tom · ta ka di mi ta ki ta.', numbers: 'One beat = 4 sixteenth steps; each cell spans 4 steps and holds 4, 3, 5 or 7 hits.', listen: 'From your atlas (Nadai, "All in turn").', src: [['Tala (music)', 'https://en.wikipedia.org/wiki/Tala_(music)']] },
  lanes: [
    { sound: 'snare', name: '4 · 3 · 5 · 7', len: 16, p: 'X...X...X...X...', steps: { 0: { sub: 4, span: 4 }, 4: { sub: 3, span: 4 }, 8: { sub: 5, span: 4 }, 12: { sub: 7, span: 4 } } },
    { sound: 'kick', name: 'Beat', len: 4, div: 1, p: 'xxxx' },
  ],
},
{
  name: 'Trap hat rolls', bpm: 75,
  tags: { set: ['Nested tuplets', 'Atlas patterns'], tech: ['Subdivision & speed', 'Tuplets'], genre: ['Hip-hop & neo-soul', 'Math rock'], origin: ['North America'], level: 2 },
  notes: { what: 'Trap hi-hats switch subdivision mid-bar: 16ths, 32nd-note rolls, then a 16th-note sextuplet across the last beat. Polyphia\'s drummer takes elements of this into guitar music. Rhythmic density rather than meter play.', numbers: '32nd rolls are 2 hits per step; the sextuplet is 6 hits spanning 4 steps.', listen: 'From your atlas (trap-style hi-hats).', src: [['MusicRadar (Polyphia)', 'https://www.musicradar.com/news/polyphia-we-make-rap-music-through-guitars']] },
  lanes: [
    { sound: 'chat', name: 'Hats', len: 32, p: 'xxxxxxxxxxxxxxxxxxxxxxxxxxxxX...', steps: { 6: { sub: 2 }, 7: { sub: 2 }, 22: { sub: 2 }, 23: { sub: 2 }, 28: { sub: 6, span: 4 } } },
    { sound: 'clap', name: 'Clap (half time)', len: 16, p: '........X.......' },
    { sound: 'sub', name: '808 kick', len: 32, p: 'X......x..x.....X.........x..x..', tune: -3 },
  ],
},
{
  name: 'Ratchet ladder', bpm: 84,
  tags: { set: ['Nested tuplets', 'Minimal'], tech: ['Tuplets', 'Subdivision & speed'], genre: ['Foundations'], origin: ['Imagined'], level: 1 },
  notes: { what: 'Each 8th note of the bar holds one more hit than the last: 1, 2, 3, 4, 5, 6, 7, 8. The roll accelerates in steps while the kick holds the quarter note. A quick way to hear every tuplet from single hit to 32nd-note octuplets.', numbers: 'Steps are 8ths; tuplets 1 through 8 inside each.', listen: 'Slow the tempo to count each cell.', src: [] },
  lanes: [
    { sound: 'snare', name: 'Ladder 1→8', len: 8, div: 2, p: 'Xxxxxxxx', steps: { 1: { sub: 2 }, 2: { sub: 3 }, 3: { sub: 4 }, 4: { sub: 5 }, 5: { sub: 6 }, 6: { sub: 7 }, 7: { sub: 8 } } },
    { sound: 'kick', name: 'Quarters', len: 4, div: 1, p: 'Xxxx' },
  ],
},
{
  name: 'Djembe feel: Manjanin (Mali)', bpm: 150,
  tags: { set: ['Atlas patterns'], tech: ['Microtiming'], genre: ['Folk & traditional'], origin: ['West Africa'], level: 3 },
  notes: { what: 'Rainer Polak measured the lead djembe\'s three pulses per beat at about 25:33:42 and the second djembe at about 60:40, steady from 135 to 205 bpm. The unevenness is part of the meter. Here each is a 3- or 2-step lane with per-step nudges; unmute "even triplets" to compare. In the grid, the shifted blocks show the measured positions against the even slots.', numbers: 'Lead: hits at 0, 0.25 and 0.58 of the beat (even would be 0, 0.33, 0.67). Second: 0 and 0.6 (even would be 0.5).', listen: 'From your atlas.', src: [['Polak, MTO 16.4 (2010)', 'https://mtosmt.org/issues/mto.10.16.4/mto.10.16.4.polak.html']] },
  lanes: [
    { sound: 'congahi', name: 'Lead djembe 25:33:42', len: 3, div: 3, p: 'Xxx', nudges: [0, -0.25, -0.26] },
    { sound: 'tom', name: 'Second djembe 60:40', len: 2, div: 2, p: 'xx', nudges: [0, 0.2] },
    { sound: 'congalo', name: 'Dunun (beat)', len: 1, div: 1, p: 'X' },
    { sound: 'chat', name: 'Even triplets', len: 3, div: 3, p: 'xxx', mute: true },
  ],
},
{
  name: 'Stambeli: slow and fast feels', bpm: 96,
  tags: { set: ['Atlas patterns'], tech: ['Microtiming'], genre: ['Folk & traditional'], origin: ['North Africa'], level: 3 },
  notes: { what: 'In Tunisian stambeli the sūdānī cycle sits between duple and triple. Jankowsky measured 44:18:38 at 96 cycles a minute and 36:32:32 at 147: as the ritual speeds toward trance the strokes even out. Lane 1 is the slow feel, lane 2 the fast feel (mute one to hear the other); the click lanes are even duple and triple references.', numbers: 'Slow: strokes at 0, 0.44, 0.62 of the cycle. Fast: 0, 0.36, 0.68.', listen: 'From your atlas.', src: [['Jankowsky, AAWM 3.1 (PDF)', 'https://oldaawmjournal.iftawm.org/articles/2014a/Jankowsky_AAWM_Vol_3_1.pdf']] },
  lanes: [
    { sound: 'chat', name: 'Shqāshiq 44:18:38 (slow)', len: 3, div: 3, p: 'Xxx', nudges: [0, 0.32, -0.14] },
    { sound: 'shaker', name: 'Shqāshiq 36:32:32 (fast)', len: 3, div: 3, p: 'Xxx', nudges: [0, 0.08, 0.04], mute: true },
    { sound: 'congalo', name: 'Drum (cycle start)', len: 1, div: 1, p: 'X' },
    { sound: 'click', name: 'Duple reference', len: 2, div: 2, p: 'xx', mute: true },
    { sound: 'click', name: 'Triple reference', len: 3, div: 3, p: 'xxx', mute: true, tune: 5 },
  ],
},
{
  name: 'Tempo canon 4:5:6', bpm: 90,
  tags: { set: ['Atlas patterns'], tech: ['Polytempo'], genre: ['Minimalism & art music'], origin: ['North America'], level: 3 },
  notes: { what: 'The same melody at three tempos in the ratio 4:5:6, as in Nancarrow\'s Studies 49a–c. The voices drift apart and realign only after the slow voice plays it 4 times, the middle 5 and the fast 6.', numbers: 'Tempo ratios 1, 5:4 and 3:2 of the host; full realignment every 4 cycles of the slowest voice.', listen: 'From your atlas.', src: [['Conlon Nancarrow', 'https://en.wikipedia.org/wiki/Conlon_Nancarrow']] },
  lanes: [4, 5, 6].map((r, j) => ({ sound: 'kalimba', name: 'Tempo ' + r, len: 8, div: 2, p: 'X.xxx.x.', tempo: r / 4, pitches: [262, 0, 330, 392, 330, 0, 294, 0].map(f => (f ? r2(semis(f * [1, 1.5, 2][j], 440)) : 0)), pan: [-0.6, 0, 0.6][j] })),
},
];

// ---------- Minimal: two or three sparse lanes ----------
const MINIMAL = [
{ name: 'Two clocks (3:2)', bpm: 84, tags: { set: ['Minimal'], tech: ['Polyrhythm'], genre: ['Foundations'], origin: ['Universal'], level: 1 },
  notes: { what: 'Three bell strokes against two low drums in the same two beats. Nothing else. The cell under African cross-rhythm, sesquiáltera and hemiola.', numbers: '3 in the space of 2 beats against 2 in the same space; they meet every 2 beats.', listen: 'Circle view shows it best.' },
  lanes: [{ sound: 'bell', mode: 'span', len: 3, spanBeats: 2, p: 'Xxx' }, { sound: 'congalo', mode: 'span', len: 2, spanBeats: 2, p: 'Xx' }] },
{ name: 'Five over the pulse', bpm: 100, tags: { set: ['Minimal'], tech: ['Polymeter'], genre: ['Foundations'], origin: ['Universal'], level: 1 },
  notes: { what: 'A rim click every 5 sixteenths over a plain quarter-note kick. The click walks across the beat and lands back on it every 5 beats.', numbers: '5 against 4 sixteenths: realigns every 20 steps (5 beats).', listen: 'Watch the forecast count down to each realignment.' },
  lanes: [{ sound: 'clave', len: 5, p: 'X....' }, { sound: 'kick', len: 4, div: 1, p: 'X...' }] },
{ name: 'Heartbeat drift', bpm: 70, tags: { set: ['Minimal'], tech: ['Polytempo'], genre: ['Minimalism & art music'], origin: ['Imagined'], level: 1 },
  notes: { what: 'Two heartbeats (lub-dub) at almost the same tempo. The right one runs 0.25% slow, so the doubled beat slowly blurs into an echo, then a gallop, then back to one heart.', numbers: '399:400 tempo ratio: realigns after 400 bars.', listen: 'Jump to realignment to hear the two hearts meet again.' },
  lanes: [{ sound: 'congalo', len: 8, div: 2, p: 'Xx......', pan: -0.7 }, { sound: 'congalo', len: 8, div: 2, p: 'Xx......', pan: 0.7, tempo: 0.9975, tune: -0.3 }] },
{ name: 'Seven against sixteen', bpm: 110, tags: { set: ['Minimal'], tech: ['Polymeter'], genre: ['Foundations'], origin: ['Universal'], level: 1 },
  notes: { what: 'A 7-step clave figure against a 16-step hat. Two layers, one realignment every 7 bars.', numbers: 'LCM(7, 16) = 112 steps = 7 bars.', listen: 'Set the grid to 8 bars to see the whole cycle.' },
  lanes: [{ sound: 'clave', len: 7, p: 'X..x.x.' }, { sound: 'chat', len: 16, p: 'x...x...x...x...' }] },
{ name: 'Lone bell and the dance', bpm: 165, tags: { set: ['Minimal'], tech: ['Timelines & cycles', 'Polyrhythm'], genre: ['Folk & traditional'], origin: ['West Africa'], level: 1 },
  notes: { what: 'The standard bell pattern and only the dancers\' four beats under it. Agawu\'s point: 12/8 is a cycle of four. Everything else in the music pulls against these two.', numbers: '7 strokes in 12 pulses; 4 beats per cycle.', listen: 'Ewe Agbadza recordings.' },
  lanes: [{ sound: 'bell', len: 12, div: 3, p: 'X.x.xx.x.x.x' }, { sound: 'congalo', len: 3, div: 3, p: 'X..' }] },
{ name: 'Primes: 5, 7, 11', bpm: 120, tags: { set: ['Minimal'], tech: ['Polymeter'], genre: ['Minimalism & art music'], origin: ['Imagined'], level: 2 },
  notes: { what: 'Three tuned single notes on loops of 5, 7 and 11 sixteenths. Prime lengths share no factors, so the three only meet every 385 steps, a little over 24 bars, and spell every possible combination on the way.', numbers: '5 × 7 × 11 = 385 steps.', listen: 'Let it run; it is a slow chord that never repeats inside the cycle.' },
  lanes: [{ sound: 'kalimba', len: 5, p: 'X....', tune: -5 }, { sound: 'kalimba', len: 7, p: 'X......', tune: 2 }, { sound: 'belltone', len: 11, p: 'X..........', tune: -3 }] },
{ name: 'Breath (√2:2)', bpm: 72, converge: 9, tags: { set: ['Minimal'], tech: ['Polytempo'], genre: ['Minimalism & art music'], origin: ['Imagined'], level: 2 },
  notes: { what: 'A low tone at the host tempo and a bell tone at √2:2 of it, an irrational ratio, so they never line up by themselves. A convergence flag is set at bar 9: they close in, meet exactly once, and drift apart forever.', numbers: 'Ratio 0.7071…; one meeting, on the flag.', listen: 'Move the flag in the header to place the meeting elsewhere.' },
  lanes: [{ sound: 'sub', len: 4, div: 1, p: 'X...', tune: 7 }, { sound: 'belltone', len: 4, div: 1, p: 'X...', tempo: Math.SQRT2 / 2 }] },
{ name: 'Tihai skeleton', bpm: 100, tags: { set: ['Minimal'], tech: ['Timelines & cycles'], genre: ['Classical Indian'], origin: ['South Asia'], level: 2 },
  notes: { what: 'Only the arithmetic of a tihai: a 4-stroke phrase, 2 rests, three times, landing on sam (beat 1) of the 16-beat cycle. The clap marks sam.', numbers: '4 + 2 + 4 + 2 + 4 = 16, starting on beat 2, so the last stroke falls on the next sam.', listen: 'From your atlas (tihai).' },
  lanes: [{ sound: 'congahi', len: 16, div: 1, p: '.xxxX..xxxX..xxx', steps: {} , nudges: [] }, { sound: 'clap', len: 16, div: 1, p: 'X...............' }] },
];

// ---------- Drunken master: sloppy feels over 4 to 8 bars ----------
function drunk() {
  const out = [];
  // 1. The stagger: rock beat, hats wander, snare lags more each bar, a trip in bar 3
  {
    const n = 64, hat = rep('x.x.x.x.x.x.x.x.', 4).split('');
    hat[40] = '.'; hat[42] = 'g'; // bar 3 trips: a missed hat, a weak one
    const snareNudge = Array.from({ length: n }, (_, i) => (i % 8 === 4 ? r2(0.08 + 0.07 * Math.floor(i / 16)) : 0));
    const sn = rep('....X.......X...', 4).split(''); sn[43] = 'g'; // a flam-like ghost before the bar-3 backbeat
    out.push({ name: 'Drunken master: the stagger', bpm: 92,
      tags: { set: ['Drunken master'], tech: ['Microtiming'], genre: ['Foundations'], origin: ['Imagined'], level: 2 },
      notes: { what: 'A plain rock beat played by someone three drinks in. The hats wander early and late on a random walk, the snare lags a little more every bar, and bar 3 trips: a missed hat, a stray ghost note. By bar 5 the walk eases home and the loop lands clean on the one.', numbers: '4 bars (64 steps). Hat nudges wander up to ±35% of a 16th; snare lag grows from 8% to 29%.', listen: 'Grid view, 4 bars: the shifted blocks are the drunk timing against the straight slots.' },
      lanes: [
        { sound: 'chat', name: 'Hats (wandering)', len: n, p: hat.join(''), nudges: walk(n, 7, 0.12, 0.35) },
        { sound: 'snare', name: 'Snare (lagging)', len: n, p: sn.join(''), nudges: snareNudge.map((v, i) => (i === 43 ? 0.4 : v)) },
        { sound: 'kick', name: 'Kick', len: n, p: rep('X.....x.x.......', 4), nudges: walk(n, 11, 0.06, 0.15) },
      ] });
  }
  // 2. Last call: 8 bars, rushes then drags, limbs disagree
  {
    const n = 128;
    const curve = (i, sgn) => r2(sgn * 0.32 * Math.sin(Math.PI * 2 * i / n));
    out.push({ name: 'Drunken master: last call (8 bars)', bpm: 84,
      tags: { set: ['Drunken master'], tech: ['Microtiming'], genre: ['Hip-hop & neo-soul'], origin: ['Imagined'], level: 3 },
      notes: { what: 'Eight bars where the hands rush through the first half and drag through the second, while the feet do the opposite: the limbs disagree about where the beat is, then shake hands on bar 9. A slow tempo wobble made from per-step nudges, so it stays locked to the DAW.', numbers: 'Hands: nudge follows a sine from 0 to −32% (early) and back through +32% (late). Feet: the mirror image.', listen: 'Set the grid to 8 bars and watch the blocks lean one way, then the other.' },
      lanes: [
        { sound: 'chat', name: 'Hats (hands)', len: n, p: rep('xgxg', 32), nudges: Array.from({ length: n }, (_, i) => curve(i, -1)) },
        { sound: 'snare', name: 'Snare (hands)', len: n, p: rep('....X.......X...', 8), nudges: Array.from({ length: n }, (_, i) => curve(i, -1)) },
        { sound: 'kick', name: 'Kick (feet)', len: n, p: rep('X......x..x.....', 8), nudges: Array.from({ length: n }, (_, i) => curve(i, 1)) },
      ] });
  }
  // 3. Stumble and recover: a 12-step stumble over 16
  out.push({ name: 'Drunken master: stumble and recover', bpm: 100,
    tags: { set: ['Drunken master'], tech: ['Microtiming', 'Polymeter'], genre: ['Foundations'], origin: ['Imagined'], level: 3 },
    notes: { what: 'The groove itself is steady, but a 12-step "stumble" lane trips over it: a doubled hit (a 32nd-note double), a late lurch, a dropped note. Because the stumble is 12 steps against 16, it lands somewhere new each bar and only lines up with the groove every 3 bars, so the falls never feel scripted.', numbers: '12 against 16 steps: realigns every 48 steps (3 bars).', listen: 'Mute the stumble lane to hear the sober groove underneath.' },
    lanes: [
      { sound: 'chat', name: 'Hats', len: 16, p: 'x.x.x.x.x.x.x.x.' },
      { sound: 'snare', name: 'Snare', len: 16, p: '....X.......X...' },
      { sound: 'kick', name: 'Kick', len: 16, p: 'X.....x...x.....' },
      { sound: 'tom', name: 'Stumble (12)', len: 12, p: 'x..g.x....x.', steps: { 0: { sub: 2 }, 5: { nudge: 0.4 }, 10: { nudge: -0.3 } } },
    ] });
  // 4. Dilla after hours
  {
    const n = 64, swingPerBar = [0.18, 0.3, 0.42, 0.24];
    out.push({ name: 'Drunken master: Dilla after hours', bpm: 86,
      tags: { set: ['Drunken master'], tech: ['Microtiming'], genre: ['Hip-hop & neo-soul'], origin: ['Imagined'], level: 2 },
      notes: { what: 'Dilla\'s straight-against-swung feel, but late at night: the hat swing changes every bar (18%, 30%, 42%, 24%), the snare sits a quarter of a 16th late, a clap doubles it slightly early, and the kick pushes ahead on its off-beats. Each bar feels different; the four-bar loop is identical every time.', numbers: '4 bars. Per-bar hat swing as nudges on the off 16ths.', listen: 'J Dilla, Slum Village "Get Dis Money" for the sober version.' },
      lanes: [
        { sound: 'chat', name: 'Hats (swing per bar)', len: n, p: rep('xgxg', 16), nudges: Array.from({ length: n }, (_, i) => (i % 2 ? swingPerBar[Math.floor(i / 16)] : 0)) },
        { sound: 'snare', name: 'Snare (late)', len: 16, p: '....X.......X...', nudges: Array.from({ length: 16 }, (_, i) => (i === 4 || i === 12 ? 0.25 : 0)) },
        { sound: 'clap', name: 'Clap (early)', len: 16, p: '....x.......x...', nudges: Array.from({ length: 16 }, (_, i) => (i === 4 || i === 12 ? -0.18 : 0)), level: 0.5 },
        { sound: 'kick', name: 'Kick (pushing)', len: 16, p: 'X......x..x.....', nudges: [0, 0, 0, 0, 0, 0, 0, -0.15, 0, 0, -0.2] },
        { sound: 'sub', name: 'Sub', len: 16, p: 'X......x..x.....', tune: 3, nudges: [0, 0, 0, 0, 0, 0, 0, -0.15, 0, 0, -0.2] },
      ] });
  }
  // 5. Garage band flams
  out.push({ name: 'Drunken master: garage band flams', bpm: 124,
    tags: { set: ['Drunken master'], tech: ['Microtiming'], genre: ['Foundations'], origin: ['Imagined'], level: 2 },
    notes: { what: 'Two hands that never quite agree: every backbeat is a flam (a second snare lane a few percent off, different each time), the crash on each bar lands late, and the bar-4 fill is a lopsided set of tuplets (3, then 5, then a rushed 2).', numbers: '4 bars. Flam spread 6–20% of a 16th, seeded so it repeats exactly.', listen: 'Mute "Flam hand" to hear how much the flams carry the sloppiness.' },
    lanes: [
      { sound: 'chat', name: 'Hats', len: 64, p: rep('x.x.x.x.x.x.x.x.', 4), nudges: walk(64, 23, 0.08, 0.2) },
      { sound: 'snare', name: 'Snare', len: 64, p: rep('....X.......X...', 3) + '....X...X...X.X.', steps: { 56: { sub: 3, span: 4 }, 60: { sub: 5, span: 2 }, 62: { sub: 2, nudge: -0.2 } } },
      { sound: 'snare', name: 'Flam hand', len: 64, p: rep('....g.......g...', 4), nudges: Array.from({ length: 64 }, (_, i) => (i % 8 === 4 ? r2(-0.06 - 0.14 * rng(i * 7 + 3)()) : 0)), tune: 1.5 },
      { sound: 'crash', name: 'Crash (late)', len: 64, p: 'X...............' + rep('.', 48), nudges: [0.3] },
      { sound: 'kick', name: 'Kick', len: 16, p: 'X.....x.X.......' },
    ] });
  // 6. Seasick canon: drunk phasing
  out.push({ name: 'Drunken master: seasick canon', bpm: 96,
    tags: { set: ['Drunken master'], tech: ['Polytempo', 'Microtiming'], genre: ['Minimalism & art music'], origin: ['Imagined'], level: 3 },
    notes: { what: 'Reich\'s phasing, played drunk. Two copies of one 8-bar loop: the left at the host tempo, the right 0.7% slow, and both with their own seeded wobble. They slide apart unevenly, lurch past each other and realign after a long while.', numbers: '1000:993 tempo ratio plus random-walk nudges up to ±25%.', listen: 'Steve Reich, "It\'s Gonna Rain", for the sober version.' },
    lanes: [
      { sound: 'kalimba', name: 'Loop (left)', len: 32, div: 2, p: rep('X.xx.x.x', 4), pan: -0.8, nudges: walk(32, 31, 0.1, 0.25) },
      { sound: 'kalimba', name: 'Loop (right, slow)', len: 32, div: 2, p: rep('X.xx.x.x', 4), pan: 0.8, tempo: 0.993, tune: -0.1, nudges: walk(32, 37, 0.1, 0.25) },
      { sound: 'congalo', name: 'Anchor', len: 4, div: 1, p: 'X...', level: 0.5 },
    ] });
  // 7. Drunken bell: the timeline wobbles, the dancers hold
  out.push({ name: 'Drunken master: wobbling bell', bpm: 165,
    tags: { set: ['Drunken master'], tech: ['Microtiming', 'Timelines & cycles'], genre: ['Folk & traditional'], origin: ['Imagined'], level: 2 },
    notes: { what: 'The report\'s big idea, tested: everything can pull against a reference as long as the reference never moves. Here the bell timeline itself wanders over 4 cycles while the dancers\' four beats stay perfectly steady, and the groove survives.', numbers: '4 cycles of the 12-pulse bell (48 steps) with a random walk up to ±30%.', listen: 'Mute the dance lane and the wobble suddenly sounds lost.' },
    lanes: [
      { sound: 'bell', name: 'Bell (wobbling)', len: 48, div: 3, p: rep('X.x.xx.x.x.x', 4), nudges: walk(48, 41, 0.12, 0.3) },
      { sound: 'congalo', name: 'Dancers\' beat (steady)', len: 3, div: 3, p: 'X..' },
      { sound: 'shaker', name: 'Shaker', len: 48, div: 3, p: rep('.xx', 16), nudges: walk(48, 43, 0.1, 0.25), level: 0.5 },
    ] });
  // 8. Sobering up: loose to tight over 8 bars
  {
    const n = 128, r = rng(53);
    const loose = (i, amp) => r2((r() * 2 - 1) * amp * Math.max(0, 1 - i / (n * 0.875)));
    const hn = [], sn = [], kn = [];
    for (let i = 0; i < n; i++) { hn.push(loose(i, 0.45)); sn.push(loose(i, 0.4)); kn.push(loose(i, 0.35)); }
    out.push({ name: 'Drunken master: sobering up (8 bars)', bpm: 96,
      tags: { set: ['Drunken master'], tech: ['Microtiming'], genre: ['Foundations'], origin: ['Imagined'], level: 1 },
      notes: { what: 'Eight bars that start very loose (every hit up to 45% of a 16th off) and tighten steadily until bar 8 is dead on the grid, then the loop starts drunk again. A practice tool for hearing how much looseness a groove can take before it falls apart.', numbers: 'Random nudges scaled from full to zero over bars 1–7; bar 8 is exact.', listen: 'Grid view, 8 bars.' },
      lanes: [
        { sound: 'chat', name: 'Hats', len: n, p: rep('x.x.x.x.x.x.x.x.', 8), nudges: hn },
        { sound: 'snare', name: 'Snare', len: n, p: rep('....X.......X...', 8), nudges: sn },
        { sound: 'kick', name: 'Kick', len: n, p: rep('X.....x.X.......', 8), nudges: kn },
      ] });
  }
  return out;
}

/** The whole library: tagged presets for the menu. */
function library() {
  const own = P.PRESETS;
  const all0 = [...own, ...NESTED, ...MINIMAL, ...drunk(), ...atlasPresets(), ...RP.REPORT, ...MO.MORE, ...SX.SIXTEEN, ...TL.TOOL];
  const all = all0.filter(p => !NOT_POLY.has(p.name));
  // Names shown in the browser: plain words instead of where a preset came from inside the project.
  const RENAME = { 'Atlas patterns': 'Rhythm atlas', 'From the report': 'Genre survey', Imagined: 'Original', Universal: 'Found worldwide' };
  const ren = a => [...new Set((a || []).map(x => RENAME[x] || x))];
  all.forEach(p => { p.tags = p.tags || { set: [], tech: [], genre: [], origin: [], level: 2 }; for (const k of ['set', 'tech', 'genre', 'origin']) p.tags[k] = ren(p.tags[k]); p.tags.set = p.tags.set.filter(x => x !== 'Start here'); });
  // Start here: one short, clear preset per idea, in teaching order.
  const START = ['Three clocks', 'Two clocks (3:2)', 'Five over the pulse', 'Heartbeat drift', 'Ratchet ladder', '9/8 as 3 2 2 2, kick in threes', 'Lone bell and the dance', 'Dilla offsets'];
  START.forEach((n, k) => { const p = all.find(q => q.name === n); if (p) { p.tags.set.unshift('Start here'); p.startOrder = k; } });
  all.sort((a, b) => (a.startOrder ?? 99) - (b.startOrder ?? 99));
  all.forEach((p, i) => { p.id = i; });
  return all;
}

const api = { CATS, library, walk };
if (typeof module !== 'undefined' && module.exports) module.exports = api; else root.PolyLibrary = api;
})(typeof window !== 'undefined' ? window : globalThis);
