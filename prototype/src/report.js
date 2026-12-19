// Polly Selecta — "From the report": presets for traditions, artists and techniques named in the
// polyrhythm / polymeter / polytempo report that the notation atlas does not cover.
// Honesty rule: a pattern is called documented only when the pattern itself comes from a source.
// Otherwise the notes say "documented structure, illustrative groove" or "illustrative".
(function (root) {
'use strict';
const rep = (s, n) => s.repeat(n);
const r2 = x => Math.round(x * 100) / 100;
const semi = n => r2(12 * Math.log2(n));
const DOC = 'Documented pattern.', STRUCT = 'Documented structure, illustrative groove: the cycle or grouping comes from the report\'s sources, the drum part is written to demonstrate it.', ILL = 'Illustrative: a generic example of the style or technique, not a transcription.';
const T = (tech, genre, origin, level, extra) => ({ set: ['From the report'].concat(extra || []), tech, genre, origin, level: level || 2 });

/** A lane whose hits fall at fractional step positions: each lands on its nearest step with a nudge. */
function freeTimes(times, len, acc) {
  const p = Array(len).fill('.'), nudges = Array(len).fill(0);
  times.forEach((t, k) => { const s = Math.round(t); p[s % len] = acc && acc.includes(k) ? 'X' : 'x'; nudges[s % len] = r2(t - s); });
  return { p: p.join(''), nudges };
}
/** Hits at the start of each group, plus optional extra offsets inside each group. */
function grouped(groups, inner) {
  let p = '';
  groups.forEach(g => { const cell = Array(g).fill('.'); cell[0] = 'X'; (inner || []).forEach(o => { if (o < g) cell[o] = 'x'; }); p += cell.join(''); });
  return p;
}

const REPORT = [
// ---------------- Africa ----------------
{ name: 'Mbira: kushaura and kutsinhira', bpm: 112,
  tags: T(['Interlocking', 'Polyrhythm'], ['Folk & traditional'], ['Southern Africa']),
  notes: { what: 'Shona mbira music from Zimbabwe: the kushaura (leading) and kutsinhira (following) parts interlock eighth by eighth, and in "Nhemamusasa" the left hand plays four beats against six cross-beats in the right, a 6:4 cross-rhythm. The hosho shaker keeps the triplet pulse.', numbers: '4 against 6 in one cycle; the kutsinhira fills every gap the kushaura leaves. ' + STRUCT + ' Pitches are placeholders.', listen: 'Nonesuch, Zimbabwe: The Soul of Mbira.', src: [['Kushaura', 'https://en.wikipedia.org/wiki/Kushaura'], ['Cross-beat', 'https://en.wikipedia.org/wiki/Cross_beat']] },
  lanes: [
    { sound: 'kalimba', name: 'Left hand (4 beats)', mode: 'span', len: 4, spanBeats: 4, p: 'Xxxx', pitches: [-12, -10, -14, -12] },
    { sound: 'kalimba', name: 'Right hand (6 cross-beats)', mode: 'span', len: 6, spanBeats: 4, p: 'xxxxxx', pitches: [0, 3, 7, 5, 3, 2] },
    { sound: 'kalimba', name: 'Kutsinhira (interlocking)', len: 12, div: 3, p: '.x.x.x.x.x.x', pitches: [0, 5, 0, 8, 0, 7, 0, 3, 0, 5, 0, 10], pan: 0.6, level: 0.6 },
    { sound: 'shaker', name: 'Hosho', len: 3, div: 3, p: 'Xgx', level: 0.5 },
  ] },
{ name: 'Gnawa: between duple and triple', bpm: 100,
  tags: T(['Microtiming', 'Polyrhythm'], ['Folk & traditional'], ['North Africa']),
  notes: { what: 'Moroccan Gnawa music is "characterized by interplay between triple and duple meters", anchored by iron castanets (qraqab) and the three-string guembri. Here the qraqab play three strokes a beat pulled toward a long-short swing, the hand claps play two, and the guembri walks underneath.', numbers: '3 against 2 per beat, with the qraqab stroke timing between the two grids. ' + ILL, listen: 'An all-night lila ceremony recording; Gnawa collaborations with Pharoah Sanders.', src: [['Gnawa music', 'https://en.wikipedia.org/wiki/Gnawa_music']] },
  lanes: [
    { sound: 'shaker', name: 'Qraqab', len: 3, div: 3, p: 'Xxx', nudges: [0, 0.2, -0.12] },
    { sound: 'clap', name: 'Claps (duple)', len: 2, div: 2, p: 'x.', level: 0.55 },
    { sound: 'sub', name: 'Guembri', len: 12, div: 3, p: 'X..x.xX..x..', pitches: [0, 0, 0, 3, 0, 5, 0, 0, 0, 7, 0, 0], tune: 5 },
    { sound: 'congalo', name: 'Tbel drum', len: 6, div: 3, p: 'X.....' },
  ] },
{ name: 'Highlife: clave on the bell', bpm: 116,
  tags: T(['Timelines & cycles'], ['Afrobeat & African pop'], ['West Africa'], 1),
  notes: { what: 'Ghana\'s highlife uses "the bell pattern known in Cuba as clave", and its guitar figures are nearly identical to the 3-2 clave motif. Bell on son clave, conga and shaker around it, a plain kick.', numbers: 'Son clave 3-2 over a two-beat kick. ' + ILL, listen: 'E.T. Mensah; later highlife bands.', src: [['Highlife', 'https://en.wikipedia.org/wiki/Highlife']] },
  lanes: [
    { sound: 'agogo', name: 'Bell (clave)', p: 'X..x..x...x.x...' },
    { sound: 'congahi', name: 'Conga', p: '..x...xx..x...xx', level: 0.6 },
    { sound: 'shaker', name: 'Shaker', p: 'x.x.x.x.x.x.x.x.', level: 0.45 },
    { sound: 'kick', name: 'Kick', p: 'X.......X.......' },
  ] },
{ name: 'Jùjú: interlocking guitars and talking drum', bpm: 104,
  tags: T(['Interlocking'], ['Afrobeat & African pop'], ['West Africa']),
  notes: { what: 'Nigerian jùjú arranges several electric guitars "in interlocking patterns like drums in a traditional ensemble", with the gangan talking drum imitating speech tones. Two guitars hocket 16ths here, and the talking drum bends its pitch phrase by phrase.', numbers: 'Two lanes on alternate 16ths make one continuous line. ' + ILL + ' Pitches are placeholders.', listen: 'King Sunny Adé.', src: [['Jùjú music', 'https://en.wikipedia.org/wiki/J%C3%B9j%C3%BA_music']] },
  lanes: [
    { sound: 'kalimba', name: 'Guitar 1', p: 'x.x.x.x.x.x.x.x.', pitches: [0, 0, 4, 0, 7, 0, 4, 0, 0, 0, 4, 0, 9, 0, 7, 0], pan: -0.5, level: 0.6 },
    { sound: 'kalimba', name: 'Guitar 2', p: '.x.x.x.x.x.x.x.x', pitches: [0, 12, 0, 11, 0, 9, 0, 7, 0, 12, 0, 11, 0, 9, 0, 7], pan: 0.5, level: 0.55 },
    { sound: 'tom', name: 'Talking drum', len: 32, p: 'X..x..x...x.x..xX..x.x...x.x....', pitches: [0, 0, 0, 5, 0, 0, 3, 0, 0, 0, -2, 0, 0, 0, 0, 2, 0, 0, 0, 5, 0, 7, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0] },
    { sound: 'shaker', name: 'Shekere', p: 'Xgxg', len: 4, level: 0.45 },
    { sound: 'kick', name: 'Kick', p: 'X...X...X...X...', level: 0.7 },
  ] },
{ name: 'Ethio-jazz 6/8 sway', bpm: 100,
  tags: T(['Polyrhythm'], ['Jazz', 'Afrobeat & African pop'], ['Central & East Africa'], 1),
  notes: { what: 'Mulatu Astatke, Berklee\'s first African student, fused Ethiopian music with jazz and Latin rhythm as "Ethio-jazz". A swaying compound-meter groove in that spirit: triplet hats, a backbeat on 2 and 4 of the four-beat cycle, a minor bass line.', numbers: '12 pulses grouped in four beats of three. ' + ILL, listen: 'Mulatu Astatke, Éthiopiques Vol. 4.', src: [['Mulatu Astatke', 'https://en.wikipedia.org/wiki/Mulatu_Astatke']] },
  lanes: [
    { sound: 'ride', name: 'Ride (triplets)', len: 3, div: 3, p: 'X.x', level: 0.5 },
    { sound: 'snare', name: 'Snare', len: 12, div: 3, p: '...X.....X..' },
    { sound: 'kick', name: 'Kick', len: 12, div: 3, p: 'X.....X..x..' },
    { sound: 'sub', name: 'Bass', len: 12, div: 3, p: 'X..x..x..x..', pitches: [0, 0, 0, 3, 0, 0, 5, 0, 0, 7, 0, 0], tune: 9 },
    { sound: 'agogo', name: 'Bell', len: 12, div: 3, p: 'x..x.x..x.x.', level: 0.45 },
  ] },

// ---------------- Latin America and the Caribbean ----------------
{ name: 'Songo (Los Van Van style)', bpm: 104,
  tags: T(['Timelines & cycles', 'Interlocking'], ['Latin & Caribbean'], ['Cuba & Caribbean']),
  notes: { what: 'Songo, developed in the 1970s by Los Van Van and drummer Changuito, was the first Cuban dance rhythm to blend rumba with North American funk. A drum-kit pattern in that style, locked to 2-3 rumba clave.', numbers: 'Rumba clave 2-3 as the grid; kick and rim answer it. ' + ILL, listen: 'Los Van Van.', src: [['Songo music', 'https://en.wikipedia.org/wiki/Songo_music']] },
  lanes: [
    { sound: 'clave', name: 'Clave 2-3 (rumba)', p: '..x.x...X..x...x' },
    { sound: 'chat', name: 'Hat', p: 'x.x.x.x.x.x.x.x.', level: 0.45 },
    { sound: 'snare', name: 'Rim and snare', p: '..x..X.x..x..X.g', level: 0.6 },
    { sound: 'kick', name: 'Kick', p: '...x.......x..x.' },
    { sound: 'congahi', name: 'Conga', p: '......xx......xx', level: 0.55 },
  ] },
{ name: 'Batá conversation', bpm: 110,
  tags: T(['Interlocking', 'Polyrhythm'], ['Folk & traditional', 'Latin & Caribbean'], ['Cuba & Caribbean']),
  notes: { what: 'Sacred batá drumming uses three hourglass drums: the master drummer on the large iyá leads, the middle itótele "converses" with it, and the small okónkolo holds the steady rhythm. The iyá phrase here runs two cycles before repeating.', numbers: '12/8 feel: okónkolo repeats every beat, itótele every cycle, iyá every two cycles. ' + ILL, listen: 'Recordings of Lucumí batá toques.', src: [['PBS: batá', 'https://www.pbs.org/buenavista/music/a_bata.html']] },
  lanes: [
    { sound: 'congahi', name: 'Okónkolo (steady)', len: 3, div: 3, p: 'Xx.', level: 0.6 },
    { sound: 'tom', name: 'Itótele (answers)', len: 12, div: 3, p: '..x..x.xx..x', level: 0.7 },
    { sound: 'congalo', name: 'Iyá (leads)', len: 24, div: 3, p: 'X....x..x..X.x....x..x.x' },
  ] },
{ name: 'Manteca: straight against swung', bpm: 116,
  tags: T(['Microtiming'], ['Jazz', 'Latin & Caribbean'], ['Cuba & Caribbean', 'North America'], 2),
  notes: { what: 'In Dizzy Gillespie\'s "Manteca" (1947), Chano Pozo played even eighths while the band swung, so two subdivision feels sounded at once. The congas here are dead straight and the ride is swung by a third of an eighth.', numbers: 'Same eighth-note grid, two placements of every off-beat. ' + STRUCT, listen: 'Dizzy Gillespie with Chano Pozo, "Manteca" (1947).', src: [['Manteca (song)', 'https://en.wikipedia.org/wiki/Manteca_(song)']] },
  lanes: [
    { sound: 'congahi', name: 'Conga (straight)', len: 8, div: 2, p: 'XxxxXxxx', level: 0.6 },
    { sound: 'ride', name: 'Ride (swung)', len: 8, div: 2, p: 'x.xxx.xx', swing: 0.33, level: 0.55 },
    { sound: 'sub', name: 'Bass (tresillo)', len: 8, div: 2, p: 'X..x..x.', tune: 2 },
    { sound: 'kick', name: 'Kick', len: 4, div: 1, p: 'X...', level: 0.6 },
  ] },
{ name: 'Bomba sicá: the dancer leads', bpm: 100,
  tags: T(['Timelines & cycles'], ['Folk & traditional', 'Latin & Caribbean'], ['Cuba & Caribbean']),
  notes: { what: 'In Puerto Rican bomba "it is the drummer who follows the lead set by the dancer". The sicá rhythm is a 3-3-2 pattern: the buleador drum holds it, the cuá sticks keep time on wood, the maraca runs, and the subidor drum answers the dancer\'s moves.', numbers: '3+3+2 in each half bar. ' + ILL + ' The subidor part is a fixed example of an answer to the dancer.', listen: 'Los Pleneros de la 21.', src: [['Bomba (Puerto Rico)', 'https://en.wikipedia.org/wiki/Bomba_(Puerto_Rico)']] },
  lanes: [
    { sound: 'congalo', name: 'Buleador (3-3-2)', p: 'X..x..x.X..x..x.' },
    { sound: 'clave', name: 'Cuá', p: 'X.x.xx.x.x.xx.x.', level: 0.5 },
    { sound: 'shaker', name: 'Maraca', p: 'x.x.x.x.x.x.x.x.', level: 0.4 },
    { sound: 'congahi', name: 'Subidor (answers)', len: 32, p: 'x.......x..x....X...........x.x.' },
  ] },
{ name: 'Merengue quintillo', bpm: 132,
  tags: T(['Tuplets', 'Timelines & cycles'], ['Latin & Caribbean'], ['Cuba & Caribbean'], 3, ['Nested tuplets']),
  notes: { what: 'The Dominican merengue tambora figure called quintillo "breaks across beats 2 and 3". Here it is a five-note tuplet spanning those two beats, over a steady güira.', numbers: 'Quintuplet across two beats (5:8 sixteenths). ' + ILL, listen: 'Traditional perico ripiao merengue.', src: [['Merengue music', 'https://en.wikipedia.org/wiki/Merengue_music']] },
  lanes: [
    { sound: 'congalo', name: 'Tambora (quintillo)', p: 'X...x.......x.x.', steps: { 4: { sub: 5, span: 8 } } },
    { sound: 'shaker', name: 'Güira', p: 'Xxxx', len: 4, level: 0.45 },
    { sound: 'sub', name: 'Bass', p: 'X.......X.......', tune: 5 },
  ] },
{ name: 'Landó cajón', bpm: 90,
  tags: T(['Timelines & cycles'], ['Folk & traditional', 'Latin & Caribbean'], ['South America']),
  notes: { what: 'Afro-Peruvian landó uses a two-bar cajón figure "closely related to a bell pattern found in many African-based rhythms". Here the cajón accents follow the standard bell pattern in the first bar and vary it in the second, with the quijada (jawbone) rattle on top.', numbers: '24 pulses: two 12/8 bars. ' + ILL, listen: 'Susana Baca.', src: [['Landó (music)', 'https://en.wikipedia.org/wiki/Land%C3%B3_(music)']] },
  lanes: [
    { sound: 'congalo', name: 'Cajón (bass)', len: 24, div: 3, p: 'X.....X..x..X.....X.....' },
    { sound: 'congahi', name: 'Cajón (slap)', len: 24, div: 3, p: '..x.xx.x.x.x..x.x..x.x.x', level: 0.6 },
    { sound: 'click', name: 'Quijada', len: 12, div: 3, p: 'X.....x.....', tune: -5, level: 0.5 },
  ] },
{ name: 'Samba batucada: three surdos', bpm: 100,
  tags: T(['Interlocking'], ['Latin & Caribbean'], ['South America']),
  notes: { what: 'In samba school batucada three surdo bass drums answer each other: the primeira on 2 and 4, the segunda on 1 and 3, the terceira syncopating between, under caixa snare, tamborim and agogô.', numbers: 'Surdo roles as described in the report. ' + STRUCT, listen: 'Any samba school bateria; Paulinho da Viola for partido alto.', src: [['Batucada', 'https://en.wikipedia.org/wiki/Batucada']] },
  lanes: [
    { sound: 'congalo', name: 'Surdo primeira (2 and 4)', p: '....X.......X...', tune: -5 },
    { sound: 'tom', name: 'Surdo segunda (1 and 3)', p: 'X.......X.......', tune: -3 },
    { sound: 'congalo', name: 'Surdo terceira', p: 'x..x..x.x.x...x.', level: 0.6 },
    { sound: 'snare', name: 'Caixa', p: 'gxgXgxgXgxgXgxgX', level: 0.5 },
    { sound: 'clave', name: 'Tamborim', p: 'x.xx.x.xx.x.x.xx', level: 0.5 },
    { sound: 'agogo', name: 'Agogô', p: 'X.x..x.xX.x..x.x', level: 0.5 },
  ] },
{ name: 'Maracatu alfaias', bpm: 88,
  tags: T(['Interlocking'], ['Folk & traditional', 'Latin & Caribbean'], ['South America']),
  notes: { what: 'Recife\'s maracatu parades 80 to 100 drummers on rope-tuned alfaias. A heavy two-bar alfaia call against a gonguê bell and caixa roll.', numbers: 'Two-bar alfaia phrase over a one-bar bell. ' + ILL, listen: 'Maracatu Nação recordings.', src: [['Maracatu', 'https://en.wikipedia.org/wiki/Maracatu']] },
  lanes: [
    { sound: 'congalo', name: 'Alfaias', len: 32, p: 'X..x..x.x.x.x...X..x..x...X.X.X.', tune: -7 },
    { sound: 'agogo', name: 'Gonguê', p: 'x.x.xx.x.x.xx.x.', level: 0.5 },
    { sound: 'snare', name: 'Caixa', p: 'xgxgXgxgxgxgXgxg', level: 0.45 },
  ] },
{ name: 'Baião', bpm: 100,
  tags: T(['Timelines & cycles'], ['Folk & traditional', 'Latin & Caribbean'], ['South America'], 1),
  notes: { what: 'Baião rests on the syncopated 2/4 pulse of the zabumba drum and was popularized by Luiz Gonzaga in 1946. Zabumba bass, its high stick (bacalhau) on the off-beats, and the triangle.', numbers: 'One 2/4 bar of 16ths, repeated. ' + ILL, listen: 'Luiz Gonzaga.', src: [['Baião (music)', 'https://en.wikipedia.org/wiki/Bai%C3%A3o_(music)']] },
  lanes: [
    { sound: 'congalo', name: 'Zabumba', len: 8, p: 'X..x..x.', tune: -4 },
    { sound: 'click', name: 'Bacalhau', len: 8, p: '..x...x.', level: 0.5 },
    { sound: 'chat', name: 'Triangle', len: 8, p: 'xgXgxgXg', tune: 6, level: 0.5 },
  ] },
{ name: 'Son jarocho: 6/8 and 3/4 at once', bpm: 90,
  tags: T(['Polyrhythm'], ['Folk & traditional', 'Latin & Caribbean'], ['North America']),
  notes: { what: 'In Mexican son jarocho the 3/4–6/8 combination "predominates", and the dancers\' zapateado footwork on a wooden platform supplies most of the percussion. Feet in 6/8, jarana strums in 3/4, over the same six pulses.', numbers: '2 against 3 over every six pulses (sesquiáltera). ' + ILL, listen: 'José Gutiérrez & Los Hermanos Ochoa, La Bamba: Sones Jarochos.', src: [['Son mexicano', 'https://en.wikipedia.org/wiki/Mexican_son']] },
  lanes: [
    { sound: 'tom', name: 'Zapateado (6/8)', len: 6, div: 3, p: 'X.xX.x', level: 0.7 },
    { sound: 'kalimba', name: 'Jarana (3/4)', mode: 'span', len: 3, spanBeats: 2, p: 'Xxx', pitches: [0, 4, 7] },
    { sound: 'congalo', name: 'Two (6/8 beats)', mode: 'span', len: 2, spanBeats: 2, p: 'Xx', level: 0.5 },
  ] },

// ---------------- South Asia, Middle East, East and Southeast Asia ----------------
{ name: 'Shakti remainder bars: 11 and 15', bpm: 100,
  tags: T(['Polymeter', 'Odd & mixed meter'], ['Classical Indian', 'Jazz'], ['South Asia']),
  notes: { what: 'Shakti divided long cycles into 4s plus a short accented "remainder bar": 11 = 4-4-3 and 15 = 4-4-4-3. Here the 11 and the 15 run at the same time over a plain 16, so the remainders keep landing somewhere new. Structurally it is the same move as Meshuggah\'s odd riff plus tail.', numbers: '11, 15 and 16 sixteenths realign after 2,640 steps (165 bars). ' + STRUCT, listen: 'Shakti, Natural Elements; This Moment (2023).', src: [['Ragajunglism: Shakti remainder bars', 'https://ragajunglism.org/guitar/shakti-remainder-bar-rhythms/']] },
  lanes: [
    { sound: 'congahi', name: '11 = 4+4+3', len: 11, groups: '4+4+3', p: 'X.x.X.x.X.x' },
    { sound: 'clave', name: '15 = 4+4+4+3', len: 15, groups: '4+4+4+3', p: 'X...X...X...X..', level: 0.6 },
    { sound: 'congalo', name: 'Bayan (1 of 16)', p: 'X.......x.......' },
    { sound: 'chat', name: '16ths', p: 'x.x.x.x.x.x.x.x.', level: 0.35 },
  ] },
{ name: 'Ten-beat dum-tak cycle (3+2+2+3)', bpm: 96,
  tags: T(['Timelines & cycles', 'Odd & mixed meter'], ['Folk & traditional'], ['Middle East']),
  notes: { what: 'Arabic iqa\'at are cycles of low dum and sharp tak strokes; sama\'i thaqil, used for the instrumental sama\'i, runs in 10/8. This is a ten-pulse dum-tak skeleton grouped 3+2+2+3 to show how such a cycle feels, not the exact sama\'i thaqil pattern, which players learn from teachers or MaqamWorld.', numbers: '10 eighths per cycle against a plain 4/4 pulse: realigns every 5 bars. ' + ILL, listen: 'Takht Ensemble of Cairo, "Sama\'i Bayati".', src: [['MaqamWorld: Sama\'i Thaqil', 'https://maqamworld.com/en/iqaa/samai_thaqil.php']] },
  lanes: [
    { sound: 'congalo', name: 'Dum', len: 10, div: 2, groups: '3+2+2+3', p: 'X....x.x..' },
    { sound: 'congahi', name: 'Tak', len: 10, div: 2, p: '..x.x..xx.', level: 0.65 },
    { sound: 'click', name: '4/4 pulse', len: 2, div: 2, p: 'x.', mute: true },
  ] },
{ name: 'Kecak: interlocking chak, accelerating', bpm: 92,
  tags: T(['Interlocking', 'Polytempo'], ['Folk & traditional'], ['Southeast Asia']),
  notes: { what: 'Balinese kecak is a chorus of 50 to 150 men chanting "chak", groups interlocking in fast patterns, with rhythms that gradually accelerate. Three groups here, each with its own offset pattern, plus a leader; the whole texture speeds up every 4 bars.', numbers: 'Tempo staircase ×1, 1.1, 1.22, 1.35, 1.5 at bars 1, 5, 9, 13 and 17. ' + ILL, listen: 'Kecak performances from Bali.', src: [['Kecak', 'https://en.wikipedia.org/wiki/Kecak']] },
  lanes: [0, 1, 2].map(k => ({ sound: 'clap', name: 'Group ' + (k + 1), p: ['x..x..x.x..x..x.', '.x..x..x.x..x..x', '..x..x.x..x..x.x'][k], tune: [0, 3, 6][k], pan: [-0.6, 0, 0.6][k], level: 0.55,
    tempoMap: [{ bar: 0, m: 1 }, { bar: 4, m: 1.1 }, { bar: 8, m: 1.22 }, { bar: 12, m: 1.35 }, { bar: 16, m: 1.5 }] }))
    .concat([{ sound: 'congalo', name: 'Leader', p: 'X.......X.......', tempoMap: [{ bar: 0, m: 1 }, { bar: 4, m: 1.1 }, { bar: 8, m: 1.22 }, { bar: 12, m: 1.35 }, { bar: 16, m: 1.5 }] }]) },
{ name: 'Sanjo: one long acceleration', bpm: 50,
  tags: T(['Polytempo', 'Timelines & cycles'], ['Folk & traditional'], ['East Asia']),
  notes: { what: 'Korean sanjo builds a whole performance as one long acceleration, from the slow jinyangjo cycle to a very fast one. A janggu drum cycle and a soloist\'s line that speed up together, a step every 4 bars, while a slow drone stays put as the reference.', numbers: 'Staircase ×1, 1.33, 1.78, 2.37, 3.16 (each step a third faster). ' + ILL + ' The jangdan shown is a simplified six-beat cycle.', listen: 'Daegeum sanjo (Yi Saenggang lineage).', src: [['Sanjo (music)', 'https://en.wikipedia.org/wiki/Sanjo_(music)']] },
  lanes: [
    { sound: 'congalo', name: 'Janggu (bass side)', len: 6, div: 1, p: 'X..x.x', tempoMap: [{ bar: 0, m: 1 }, { bar: 4, m: 1.33 }, { bar: 8, m: 1.78 }, { bar: 12, m: 2.37 }, { bar: 16, m: 3.16 }] },
    { sound: 'clave', name: 'Janggu (stick side)', len: 6, div: 1, p: '.x.x.x', level: 0.6, tempoMap: [{ bar: 0, m: 1 }, { bar: 4, m: 1.33 }, { bar: 8, m: 1.78 }, { bar: 12, m: 2.37 }, { bar: 16, m: 3.16 }] },
    { sound: 'kalimba', name: 'Soloist', len: 12, div: 2, p: 'X..x.x..x..x', pitches: [0, 0, 0, 3, 0, 5, 0, 0, 7, 0, 0, 5], tempoMap: [{ bar: 0, m: 1 }, { bar: 4, m: 1.33 }, { bar: 8, m: 1.78 }, { bar: 12, m: 2.37 }, { bar: 16, m: 3.16 }] },
    { sound: 'sub', name: 'Drone (steady)', len: 8, div: 1, p: 'X.......', tune: 12, level: 0.5 },
  ] },
{ name: 'Eotmori: ten beats of 3s and 2s', bpm: 120,
  tags: T(['Odd & mixed meter', 'Timelines & cycles'], ['Folk & traditional'], ['East Asia']),
  notes: { what: 'Korean jangdan cycles include a 10-beat eotmori built from 3s and 2s, shown here as 3+2+3+2 on the janggu.', numbers: 'Ten 8ths per cycle against a 4/4 click: realigns every 5 bars. ' + STRUCT, listen: 'Korean pansori and sanjo accompaniment.', src: [['Traditional Korean rhythm', 'https://en.wikipedia.org/wiki/Traditional_Korean_rhythm']] },
  lanes: [
    { sound: 'congalo', name: 'Janggu (gung)', len: 10, div: 2, groups: '3+2+3+2', p: 'X..x.X..x.' },
    { sound: 'clave', name: 'Janggu (yeol)', len: 10, div: 2, p: '.xx.x.xx.x', level: 0.55 },
    { sound: 'click', name: '4/4 click', len: 2, div: 2, p: 'x.', mute: true },
  ] },
{ name: 'Taiko: jiuchi and ma', bpm: 110,
  tags: T(['Timelines & cycles'], ['Folk & traditional'], ['East Asia'], 1),
  notes: { what: 'Modern ensemble taiko layers a base rhythm (jiuchi) under lead parts and values ma, the meaningful silence between strokes. A swung don-ko jiuchi, a shime keeping time, and an odaiko lead that leaves long gaps.', numbers: 'Two-bar lead phrase over a one-beat jiuchi. ' + ILL, listen: 'Kodo, "Zoku"; Ondekoza, "Yatai-bayashi".', src: [['Taiko', 'https://en.wikipedia.org/wiki/Taiko']] },
  lanes: [
    { sound: 'congalo', name: 'Jiuchi (don-ko)', len: 2, div: 2, p: 'Xx', swing: 0.3, level: 0.6 },
    { sound: 'clave', name: 'Shime', len: 4, p: 'x.x.', level: 0.45 },
    { sound: 'tom', name: 'Odaiko lead', len: 32, p: 'X...X.X.....X.X.X...X...X..XX...', tune: -9 },
  ] },
(() => { // accelerating kakko roll: intervals shrinking from 5 sixteenths to 1
  const iv = [5, 4.5, 4, 3.5, 3, 2.5, 2, 1.75, 1.5, 1.25, 1, 1];
  const t = [0]; iv.slice(0, -1).forEach(d => t.push(t[t.length - 1] + d));
  const f = freeTimes(t, 32, [0]);
  return { name: 'Gagaku kakko: an elastic roll', bpm: 60,
    tags: T(['Microtiming'], ['Folk & traditional'], ['East Asia'], 3, ['Minimal']),
    notes: { what: 'Japanese gagaku keeps fluid, elastic timing led by the kakko drum, whose rolls accelerate. Twelve strokes over two bars, each gap shorter than the last (5 sixteenths down to 1), placed off the grid with per-step nudges. The taiko and shōko mark the cycle.', numbers: 'Gaps 5, 4.5, 4, 3.5, 3, 2.5, 2, 1.75, 1.5, 1.25, 1 sixteenths. ' + ILL, listen: 'Gagaku recordings of the Imperial Household ensemble.', src: [['Gagaku', 'https://en.wikipedia.org/wiki/Gagaku']] },
    lanes: [
      { sound: 'clave', name: 'Kakko (roll)', len: 32, p: f.p, nudges: f.nudges },
      { sound: 'congalo', name: 'Taiko', len: 32, p: 'X...............................', tune: -7 },
      { sound: 'agogo', name: 'Shōko', len: 32, p: '................X...............', tune: 7, level: 0.5 },
    ] };
})(),

// ---------------- Prog, metal and math ----------------
{ name: 'Rush "YYZ": Morse code in 10/8', bpm: 140,
  tags: T(['Odd & mixed meter'], ['Prog'], ['North America'], 2),
  notes: { what: 'Rush\'s "YYZ" opens with the Toronto airport code spelled in Morse code in 10/8. Here each dash is two eighths with an accent and each dot one eighth: Y (-.--), Y (-.--), Z (--..) fill exactly two bars of 10/8.', numbers: '7 + 7 + 6 = 20 eighths = two bars of 10/8. Morse in 10/8 is documented; the dash = 2, dot = 1 mapping is ours.', listen: 'Rush, "YYZ" (Moving Pictures, 1981).', src: [['YYZ (instrumental)', 'https://en.wikipedia.org/wiki/YYZ_(instrumental)']] },
  lanes: [
    { sound: 'clave', name: 'Morse Y Y Z', len: 20, div: 2, p: 'X.xX.X.X.xX.X.X.X.xx' },
    { sound: 'kick', name: 'Bar downbeats', len: 10, div: 2, groups: '3+3+2+2', p: 'X.........' },
    { sound: 'chat', name: '8ths', len: 2, div: 2, p: 'x.', level: 0.4 },
  ] },
{ name: 'Gavin Harrison: displacement', bpm: 96,
  tags: T(['Polymeter'], ['Prog'], ['Europe'], 3),
  notes: { what: 'Gavin Harrison found that starting the same pattern at different points in the bar produced "the same groove but perceived differently", and built Rhythmic Illusions around it. The whole groove here slides one 16th later every two bars (Rotate on wrap on every lane) while the click holds beat 1.', numbers: '16 displacements of 2 bars each: the groove is home again after 32 bars. ' + ILL, listen: 'Porcupine Tree; Gavin Harrison, Rhythmic Illusions.', src: [['Modern Drummer 2006', 'https://moderndrummer.com/2006/12/gavin-harrison/']] },
  lanes: [
    { sound: 'chat', name: 'Hats', p: 'x.x.x.xxx.x.x.x.', rotate: { amt: -1, every: 2 }, level: 0.5 },
    { sound: 'snare', name: 'Snare', p: '....X..g....X...', rotate: { amt: -1, every: 2 } },
    { sound: 'kick', name: 'Kick', p: 'X.....x.x.....x.', rotate: { amt: -1, every: 2 } },
    { sound: 'click', name: 'Click (beat 1)', len: 16, p: 'X...............', level: 0.5 },
  ] },
{ name: 'Zappa ratio: 11 against 17', bpm: 72,
  tags: T(['Polyrhythm'], ['Prog'], ['North America'], 4),
  notes: { what: 'Frank Zappa explored ratios like 11:17. Eleven even notes and seventeen even notes share the same two bars, meeting only on the first downbeat, over a plain quarter-note pulse.', numbers: '11 in 8 beats against 17 in 8 beats. ' + ILL, listen: 'Frank Zappa, "The Black Page".', src: [['Polyrhythm', 'https://en.wikipedia.org/wiki/Polyrhythm']] },
  lanes: [
    { sound: 'congahi', name: '11 in 2 bars', mode: 'span', len: 11, spanBeats: 8, p: 'X' + 'x'.repeat(10) },
    { sound: 'clave', name: '17 in 2 bars', mode: 'span', len: 17, spanBeats: 8, p: 'X' + 'x'.repeat(16), level: 0.6 },
    { sound: 'kick', name: 'Quarters', len: 4, div: 1, p: 'Xxxx', level: 0.6 },
  ] },
{ name: 'Mathcore: the whole band changes meter', bpm: 150,
  tags: T(['Odd & mixed meter'], ['Metal', 'Math rock'], ['North America'], 4),
  notes: { what: 'In mathcore the documented device is shifting meter that the whole band plays together, not stacked layers; Ben Weinman\'s aim for Calculating Infinity: "We weren\'t interested in someone being able to tap their foot to it." Every lane here follows the same chain of bars: 7, 5, 9, 3 and 6 eighths.', numbers: 'Chain 7+5+9+3+6 = 30 eighths, against nothing steady. ' + ILL, listen: 'The Dillinger Escape Plan, Calculating Infinity (1999).', src: [['Mathcore', 'https://en.wikipedia.org/wiki/Mathcore']] },
  lanes: [
    { sound: 'kick', name: 'Kick', len: 30, div: 2, chain: '7+5+9+3+6', p: grouped([7, 5, 9, 3, 6], [1, 4]) },
    { sound: 'snare', name: 'Snare', len: 30, div: 2, p: grouped([7, 5, 9, 3, 6], [3, 6]).replace(/X/g, '.') },
    { sound: 'crash', name: 'Crash (bar starts)', len: 30, div: 2, p: grouped([7, 5, 9, 3, 6]), level: 0.5 },
  ] },
{ name: 'Car Bomb: fives and sevens over four', bpm: 128,
  tags: T(['Polymeter'], ['Metal'], ['North America'], 3),
  notes: { what: 'Car Bomb, a Meshuggah-influenced band, combines parts in "five, seven, and split divisions": "We\'re all counting the whole time and yet we\'re not thinking about the count." A 5-step kick and a 7-step snare figure over a 4/4 china, both cut off and restarted every 4 bars.', numbers: '5 and 7 against 16, truncated at the 4-bar line. ' + ILL, listen: 'Car Bomb, Meta (2016).', src: [['Knotfest: Car Bomb', 'https://knotfest.com/blogs/exclusive-interviews/song-exploders-car-bomb-devastate-on-tiles-whispers-dreams']] },
  lanes: [
    { sound: 'crash', name: 'China (quarters)', p: 'x...x...x...x...', level: 0.45 },
    { sound: 'kick', name: 'Kick in 5', len: 5, p: 'X.xx.', reset: { policy: 'truncate', frameBars: 4 } },
    { sound: 'snare', name: 'Snare in 7', len: 7, p: '...X..g', reset: { policy: 'truncate', frameBars: 4 } },
  ] },
{ name: 'Dance of Eternity: a new meter every bar', bpm: 140,
  tags: T(['Odd & mixed meter'], ['Prog', 'Metal'], ['North America'], 4),
  notes: { what: 'Dream Theater\'s "The Dance of Eternity" changes meter almost every bar (counts range from 108 to 127 changes). A chain of 7/8, 6/8, 5/8, 7/8, 9/8 and 4/8 to feel that restlessness; the bar lengths are ours.', numbers: 'Chain 7+6+5+7+9+4 = 38 eighths. ' + ILL, listen: 'Dream Theater, "The Dance of Eternity" (1999).', src: [['Pianote', 'https://blog.pianote.com/dance-of-eternity/']] },
  lanes: [
    { sound: 'kick', name: 'Kick', len: 38, div: 2, chain: '7+6+5+7+9+4', p: grouped([7, 6, 5, 7, 9, 4], [2, 5]) },
    { sound: 'snare', name: 'Snare', len: 38, div: 2, p: grouped([7, 6, 5, 7, 9, 4], [3]).replace(/X/g, '.') },
    { sound: 'ride', name: 'Ride', len: 2, div: 2, p: 'x.', level: 0.4 },
  ] },
{ name: 'Polygondwanaland: 5/4 against 7/8', bpm: 120,
  tags: T(['Polymeter'], ['Prog'], ['Universal'], 2),
  notes: { what: 'King Gizzard & the Lizard Wizard\'s Polygondwanaland (2017) uses "extensive odd-meter polymeters", with no song entirely in 4/4. A 5/4 drum groove under a 7/8 guitar figure, sharing the eighth note.', numbers: '10 against 7 eighths: realign every 70 eighths (35 beats). ' + ILL, listen: 'King Gizzard & the Lizard Wizard, Polygondwanaland (2017).', src: [['Polygondwanaland', 'https://en.wikipedia.org/wiki/Polygondwanaland']] },
  lanes: [
    { sound: 'kick', name: 'Kick (5/4)', len: 10, div: 2, p: 'X...x.x...' },
    { sound: 'snare', name: 'Snare (5/4)', len: 10, div: 2, p: '..X....X..' },
    { sound: 'kalimba', name: 'Guitar (7/8)', len: 7, div: 2, p: 'X.xx.x.', pitches: [0, 0, 3, 5, 0, 7, 0], level: 0.55 },
    { sound: 'chat', name: 'Hats', len: 2, div: 2, p: 'xg', level: 0.35 },
  ] },

// ---------------- Electronic ----------------
{ name: 'Breakcore in 7/4', bpm: 180,
  tags: T(['Odd & mixed meter', 'Subdivision & speed', 'Tuplets'], ['Electronic'], ['North America'], 4),
  notes: { what: 'Venetian Snares is known for "dizzying time signatures", including 180 bpm breakcore "tripping over 7/4". A chopped break across a 28-sixteenth bar with snare ratchets of 3, 4 and 6.', numbers: '28 sixteenths per bar. ' + ILL, listen: 'Venetian Snares.', src: [['Bandcamp Daily: Venetian Snares', 'https://daily.bandcamp.com/lists/venetian-snares-guide']] },
  lanes: [
    { sound: 'kick', name: 'Kick', len: 28, p: 'X.....x...x....X..x...x.....' },
    { sound: 'snare', name: 'Snare (ratchets)', len: 28, p: '....X..x....X...g..X....X.X.', steps: { 7: { sub: 3 }, 19: { sub: 4 }, 24: { sub: 6 } } },
    { sound: 'chat', name: 'Hats', len: 28, p: rep('x.x.', 7), level: 0.4 },
    { sound: 'ride', name: 'Ride (7/4 beats)', len: 28, p: rep('x...', 7), level: 0.3 },
  ] },
{ name: 'Burial: timed by eye', bpm: 136,
  tags: T(['Microtiming'], ['Electronic'], ['Europe'], 2, ['Drunken master']),
  notes: { what: 'Burial made Untrue (2007) in Sound Forge, an audio editor with no sequencer, timing drums "by ear" until they looked "like a nice fishbone". A 2-step garage beat with every hat and snare placed slightly off the grid, the same way every bar, the way hand-placed audio would be.', numbers: 'Fixed per-step nudges of up to 30% of a 16th. ' + ILL, listen: 'Burial, Untrue (2007).', src: [['MusicRadar: Burial', 'https://www.musicradar.com/artists/once-i-change-something-i-can-never-un-change-it-how-the-rigid-limitations-of-basic-audio-editing-software-were-key-to-the-magic-of-burials-greatest-album']] },
  lanes: [
    { sound: 'kick', name: 'Kick (2-step)', len: 32, p: 'X.........x.....X.......x.......', nudges: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.12, 0, 0, 0, 0, 0, -0.05, 0, 0, 0, 0, 0, 0, 0, 0.2] },
    { sound: 'snare', name: 'Snare (late)', len: 16, p: '....X.......X...', nudges: [0, 0, 0, 0, 0.18, 0, 0, 0, 0, 0, 0, 0, 0.26] },
    { sound: 'shaker', name: 'Hats (hand-placed)', len: 16, p: '..x..x.x..x...xx', nudges: [0, 0, -0.08, 0, 0, 0.22, 0, 0.3, 0, 0, -0.1, 0, 0, 0, 0.15, 0.28], level: 0.5 },
    { sound: 'click', name: 'Crackle', len: 32, p: '...g......g.......g.....g....g..', level: 0.3, nudges: [0, 0, 0, 0.3, 0, 0, 0, 0, 0, 0, -0.4, 0, 0, 0, 0, 0, 0, 0, 0.2, 0, 0, 0, 0, 0, 0.45, 0, 0, 0, 0, -0.2] },
  ] },
{ name: 'Tracker flurry (Aphex style)', bpm: 170,
  tags: T(['Tuplets', 'Subdivision & speed'], ['Electronic'], ['Europe'], 4, ['Nested tuplets']),
  notes: { what: 'Aphex Twin\'s "Vordhosbn" is "a 170bpm, jungle-inspired flurry of chopped break", widely believed to be made in a tracker that makes it easy to insert minute changes. Two bars of break with ratchets from 2 to 8 and seeded probability, so the flurry changes but repeats exactly.', numbers: 'Ratchets of 2, 3, 4, 5, 6 and 8 inside single steps. ' + ILL, listen: 'Aphex Twin, Drukqs (2001).', src: [['Attack Magazine: Vordhosbn', 'https://www.attackmagazine.com/technique/deconstructed/aphex-twin-vordhosbn/']] },
  lanes: [
    { sound: 'kick', name: 'Kick', len: 32, p: 'X.........X.x...X.....x...X..x..' },
    { sound: 'snare', name: 'Snare (ratchets)', len: 32, p: '....X..x..x.X..x....X.x.x...XxXx', steps: { 7: { sub: 3 }, 10: { sub: 2 }, 15: { sub: 5, prob: 0.7 }, 22: { sub: 4 }, 24: { sub: 6 }, 28: { sub: 2 }, 29: { sub: 3 }, 30: { sub: 4 }, 31: { sub: 8 } } },
    { sound: 'chat', name: 'Hats', len: 16, p: 'xxgxxgxxxgxxgxgx', level: 0.4, steps: { 5: { sub: 3, prob: 0.5 }, 13: { sub: 2 } } },
  ] },
{ name: 'Rule-based loops (Autechre spirit)', bpm: 104,
  tags: T(['Polymeter'], ['Electronic'], ['Europe'], 3),
  notes: { what: 'Autechre\'s Confield beats are "based on sets of rules" ("we don\'t use random operators"). Here every lane follows fixed rules: loops of 13, 11 and 9 steps, each rotating by a different amount on every wrap, so the texture keeps changing yet replays identically.', numbers: 'Loops of 13, 11 and 9 rotating by 3, 2 and 4 every cycle. ' + ILL, listen: 'Autechre, Confield (2001).', src: [['Sound On Sound: Autechre', 'https://www.soundonsound.com/people/autechre']] },
  lanes: [
    { sound: 'kick', name: 'Kick (13, rot 3)', len: 13, p: 'X..x.....x.x.', rotate: { amt: 3, every: 1 } },
    { sound: 'snare', name: 'Snare (11, rot 2)', len: 11, p: '....X..g..x', rotate: { amt: 2, every: 1 } },
    { sound: 'click', name: 'Clicks (9, rot 4)', len: 9, p: 'xx.x..x.g', rotate: { amt: 4, every: 1 }, level: 0.55 },
    { sound: 'sub', name: 'Sub (16)', p: 'X.......x.......', tune: 1 },
  ] },

// ---------------- Western art music ----------------
{ name: 'Don Giovanni: three meters at once', bpm: 100,
  tags: T(['Polymeter'], ['Minimalism & art music'], ['Europe'], 2),
  notes: { what: 'Mozart\'s Don Giovanni ballroom scene puts three onstage orchestras in 3/4, 2/4 and 3/8 at once: a true polymeter. Three lanes on one eighth-note pulse, each accenting its own downbeat.', numbers: 'Bars of 6, 4 and 3 eighths: all three downbeats meet every 12 eighths. Simultaneous 3/4, 2/4 and 3/8 is documented; the parts are placeholders.', listen: 'Mozart, Don Giovanni, Act 1 finale.', src: [['Polyrhythm', 'https://en.wikipedia.org/wiki/Polyrhythm']] },
  lanes: [
    { sound: 'kalimba', name: 'Minuet (3/4)', len: 6, div: 2, p: 'X.x.x.', pitches: [0, 0, 4, 0, 7, 0] },
    { sound: 'belltone', name: 'Contredanse (2/4)', len: 4, div: 2, p: 'X.x.', pitches: [0, 0, -5, 0], level: 0.5 },
    { sound: 'click', name: 'Allemande (3/8)', len: 3, div: 2, p: 'Xxx', tune: 7, level: 0.5 },
  ] },
{ name: 'Stravinsky: displaced accents', bpm: 100,
  tags: T(['Odd & mixed meter'], ['Minimalism & art music'], ['Europe'], 2),
  notes: { what: 'Stravinsky\'s Rite of Spring shifts accents "on and off the beat" so that two rhythmic orders interfere. Steady string eighths with accents at irregular places, in the manner of "The Augurs of Spring"; the accent positions are ours.', numbers: '32 even eighths, 8 irregular accents. ' + ILL, listen: 'Stravinsky, The Rite of Spring (1913).', src: [['The Rite of Spring', 'https://en.wikipedia.org/wiki/The_Rite_of_Spring']] },
  lanes: [
    { sound: 'congalo', name: 'Strings (eighths)', len: 32, div: 2, p: 'xxxxxxxxxXxXxxxXxxxxxXxxXxXxxxxX'.replace(/^x/, 'X') },
    { sound: 'agogo', name: 'Horns (accents)', len: 32, div: 2, p: '.........x.x...x.....x..x.x....x', level: 0.6 },
    { sound: 'click', name: '2/4 pulse', len: 4, div: 2, p: 'x.x.', mute: true },
  ] },
{ name: 'Messiaen: non-retrogradable rhythms', bpm: 96,
  tags: T(['Polymeter'], ['Minimalism & art music'], ['Europe'], 2),
  notes: { what: 'Messiaen codified palindromic "non-retrogradable" rhythms, which sound the same backwards. Two palindromes here, durations 3-5-8-5-3 and 2-3-5-3-2 sixteenths, looping at their own lengths.', numbers: 'Lengths 24 and 15: realign after 120 sixteenths (7.5 bars). ' + ILL, listen: 'Messiaen, Quatuor pour la fin du temps.', src: [['Olivier Messiaen', 'https://en.wikipedia.org/wiki/Olivier_Messiaen']] },
  lanes: [
    { sound: 'belltone', name: '3-5-8-5-3', len: 24, p: 'X..x....x.......x....x..', pitches: [0, 0, 0, 3, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0] },
    { sound: 'kalimba', name: '2-3-5-3-2', len: 15, p: 'X.x..x....x..x.', pitches: [0, 0, 5, 0, 0, 10, 0, 0, 0, 0, 5] },
    { sound: 'congalo', name: 'Beat', len: 4, p: 'x...', level: 0.4 },
  ] },
{ name: 'Ligeti "Désordre": hands drifting', bpm: 120,
  tags: T(['Polymeter'], ['Minimalism & art music'], ['Europe'], 3),
  notes: { what: 'In Ligeti\'s piano étude Désordre the two hands drift out of phase. Here both hands play 3+5 groupings of fast notes, but the left hand\'s cycle is one note shorter, so the accents slide apart and only meet again after 15 bars.', numbers: '16 against 15 steps: realign after 240 steps. ' + ILL, listen: 'Ligeti, Études pour piano, Book 1, No. 1 (1985).', src: [['Études (Ligeti)', 'https://en.wikipedia.org/wiki/%C3%89tudes_(Ligeti)']] },
  lanes: [
    { sound: 'kalimba', name: 'Right hand (3+5+3+5)', len: 16, groups: '3+5+3+5', p: rep('x', 16), pitches: [0, 2, 4, 5, 7, 9, 11, 12, 0, 2, 4, 7, 9, 11, 12, 14], pan: 0.5, level: 0.55 },
    { sound: 'kalimba', name: 'Left hand (3+5+3+4)', len: 15, groups: '3+5+3+4', p: rep('x', 15), pitches: [-12, -10, -8, -7, -5, -3, -1, 0, -12, -10, -8, -5, -3, -1, 0], pan: -0.5, level: 0.55 },
  ] },
{ name: 'Gruppen: a chord of tempos', bpm: 60, converge: 9,
  tags: T(['Polytempo'], ['Minimalism & art music'], ['Europe'], 4),
  notes: { what: 'Stockhausen\'s Gruppen draws its tempos from a 12-step "chromatic" scale of speeds from ♩=60 to 120, so each step is 2^(1/12) faster. Three lanes at steps 0, 4 and 7 (♩=60, about 75.6 and 89.9) make a major chord of tempos, each tuned to the matching pitch. The ratios are irrational, so a convergence flag at bar 9 is the only place they meet.', numbers: 'Tempo ratios 1 : 2^(4/12) : 2^(7/12). ' + STRUCT, listen: 'Stockhausen, Gruppen for three orchestras (1955–57).', src: [['Gruppen', 'https://en.wikipedia.org/wiki/Gruppen_(Stockhausen)']] },
  lanes: [0, 4, 7].map((k, j) => ({ sound: 'belltone', name: 'Orchestra ' + (j + 1) + ' (step ' + k + ')', len: 4, div: 1, p: 'Xxxx', tempo: Math.pow(2, k / 12), tune: k, pan: [-0.6, 0, 0.6][j], level: 0.5 })) },
{ name: 'Rhythmicon: harmonic lanes', bpm: 60,
  tags: T(['Polyrhythm'], ['Minimalism & art music'], ['North America'], 2, ['Minimal']),
  notes: { what: 'Henry Cowell and Léon Theremin\'s Rhythmicon (1930–31) plays up to 16 rhythms, each pitched on the overtone whose frequency ratio matches its rhythmic ratio. Lane n plays n notes per bar and sounds partial n, so the rhythm chord and the pitch chord are the same arithmetic.', numbers: 'Lanes divide the bar into 1 to 8; lane n is tuned to 12·log2(n) semitones. Documented principle.', listen: 'Cowell, Rhythmicana (1931).', src: [['Rhythmicon', 'https://en.wikipedia.org/wiki/Rhythmicon']] },
  lanes: [1, 2, 3, 4, 5, 6, 7, 8].map(n => ({ sound: 'sub', name: n + ' per bar', mode: 'span', len: n, spanBeats: 4, p: 'X' + 'x'.repeat(n - 1), tune: semi(n), level: r2(0.75 - n * 0.05), decay: 0.4 })) },
];

const api = { REPORT };
if (typeof module !== 'undefined' && module.exports) module.exports = api; else root.PolyReport = api;
})(typeof window !== 'undefined' ? window : globalThis);
