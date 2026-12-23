{
const E = PolyEngine, K = PolyKit, P = PolyPresets, LIB = PolyLibrary.library(), CATS = PolyLibrary.CATS;
const LEVELS = ['Beginner', 'Intermediate', 'Advanced', 'Extreme'];
const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
// Selecta family tokens (Matrix Pastel) plus Polly Selecta's accent and realignment colour.
const COL = { acc: '#A98BDB', sync: '#F2D27A', ink: '#E8E6DA', ink2: '#BDBBAF', mute: '#6A6B60', faint: '#1A1B17', beat: '#34362E', track: '#171814', bg: '#070807', panel: '#0D0E0B', off: '#1A1B17', ring: '#34362E' };
/** One colour per lane in lane order, the family's Bank A row colours, so a kick looks the same in every Selecta. */
const ROWC = ['#F09A86', '#EBB487', '#D9C27A', '#B7C784', '#93D8CA', '#93B6DD', '#AECDA4', '#DDA7B8'];
const CONCEPT_NAME = { rhythm: 'Polyrhythm', meter: 'Polymeter', tempo: 'Polytempo', base: 'Plain bar' };

// ---------- state ----------
const kit = K.render();
const sounds = kit.map(s => ({ name: s.name, data: s.data, sr: K.SR, buf: null }));
const BASE_SOUNDS = sounds.length;
const S = { kit: Array.from({ length: P.LANES }, () => ({ locked: false, sound: null })), lanes: [], bpm: 112, preset: 0, sel: 0, tab: 'notes', view: 'grid', win: 2, pick: -1, ver: 0, pos: 0 };
const undo = [];

function snapshot() { return JSON.stringify({ lanes: S.lanes, bpm: S.bpm }); }
function edit(fn, opts) {
  undo.push(snapshot()); if (undo.length > 60) undo.shift();
  fn(); S.ver++; S.dirty = true; showName(); save(); evCache.clear(); forecastDirty = true;
  renderLanes(); if (!opts || opts.panel !== false) renderPane();
}
function save() { try { localStorage.setItem('polyrmt2', JSON.stringify({ lanes: S.lanes, bpm: S.bpm, preset: S.preset, presetName: (LIB[S.preset] || {}).name, dirty: !!S.dirty, view: S.view, win: S.win, kit: S.kit.map(k => k.locked && k.sound < BASE_SOUNDS ? k : { locked: false, sound: null }) })); } catch (e) {} }
function load() { try { return JSON.parse(localStorage.getItem('polyrmt2') || 'null'); } catch (e) { return null; } }

function concept(l) { return E.conceptOf(l, S.bpm); }
function colorOf(l) { const i = S.lanes.indexOf(l); return ROWC[i >= 0 ? i % ROWC.length : 0]; }

// ---------- audio ----------
let ac = null, master = null;
const T = { playing: false, t0: 0, b0: 0, sched: 0 };
function ensureAudio() {
  if (ac) return ac;
  ac = new (window.AudioContext || window.webkitAudioContext)();
  const comp = ac.createDynamicsCompressor(); comp.threshold.value = -10; comp.ratio.value = 4;
  master = ac.createGain(); master.gain.value = 0.8; master.connect(comp); comp.connect(ac.destination);
  return ac;
}
function bufferOf(i) {
  const s = sounds[i] || sounds[0];
  if (!s.buf) { s.buf = ac.createBuffer(1, s.data.length, s.sr); s.buf.copyToChannel(s.data, 0); }
  return s.buf;
}
function voice(lane, t, vel, pitch) {
  const src = ac.createBufferSource(); src.buffer = bufferOf(lane.sound);
  const rate = Math.pow(2, (lane.tune + (pitch || 0)) / 12); src.playbackRate.value = rate;
  const g = ac.createGain(), f = ac.createBiquadFilter(), p = ac.createStereoPanner ? ac.createStereoPanner() : null;
  f.type = 'lowpass'; f.frequency.value = 120 * Math.pow(166, lane.cutoff); f.Q.value = 0.7;
  const amp = vel * lane.level;
  g.gain.setValueAtTime(amp, t);
  const dur = src.buffer.duration / rate;
  if (lane.decay < 0.999) { const end = t + Math.max(0.02, dur * lane.decay); g.gain.setValueAtTime(amp, t + 0.003); g.gain.exponentialRampToValueAtTime(0.0008, end); src._stopAt = end + 0.02; }
  src.connect(f); f.connect(g);
  if (p) { p.pan.value = lane.pan; g.connect(p); p.connect(master); } else g.connect(master);
  src.start(Math.max(t, ac.currentTime));
  if (src._stopAt) src.stop(Math.max(src._stopAt, ac.currentTime + 0.03));
}
const songBeatAt = t => T.b0 + (t - T.t0) * S.bpm / 60;
const timeAt = b => T.t0 + (b - T.b0) * 60 / S.bpm;
function nowBeat() { return T.playing ? Math.max(T.b0, songBeatAt(ac.currentTime - (ac.outputLatency || 0))) : S.pos; }

const flashes = []; // {time, lanes:Set, full}
function tick() {
  if (!T.playing) return;
  const bEnd = songBeatAt(ac.currentTime + 0.12);
  const b1 = T.sched; if (bEnd <= b1) return;
  const solo = S.lanes.some(l => l.solo);
  const starts = [];
  S.lanes.forEach((l, li) => {
    if (l.coincidence || !E.laneHasHits(l)) return;
    const audible = !l.mute && (!solo || l.solo);
    for (const ev of E.laneEvents(l, b1, bEnd, S.bpm)) {
      if (ev.cycleStart && audible) starts.push({ b: ev.b, li });
      const st = l.pattern[ev.idx];
      if (!audible || !st.v || ev.covered) continue;
      if (st.prob < 1 && E.hash01(li + 1, ev.c, ev.s * 16 + ev.j) >= st.prob) continue;
      voice(l, timeAt(ev.b) + (l.msOffset || 0) / 1000, E.hitVelocity(l, ev), st.pitch || 0);
    }
  });
  starts.sort((a, b) => a.b - b.b);
  const audibleCount = E.audibleLanes(S.lanes).length;
  for (let k = 0; k < starts.length;) {
    const g = [starts[k]]; while (k + 1 < starts.length && Math.abs(starts[k + 1].b - starts[k].b) < 1e-6) g.push(starts[++k]); k++;
    const ids = [...new Set(g.map(x => x.li))];
    if (ids.length < 2) continue;
    const periods = ids.map(i => E.songPeriod(S.lanes[i], S.bpm));
    const interesting = periods.some(p => Math.abs(p - periods[0]) > 1e-9);
    const full = ids.length === audibleCount && audibleCount >= 2;
    if (!interesting && !full) continue;
    const t = timeAt(g[0].b);
    flashes.push({ time: t, lanes: new Set(ids), full: full && interesting });
    S.lanes.forEach(l => { if (l.coincidence && !l.mute) voice(l, t, 1); });
  }
  T.sched = bEnd;
}
setInterval(tick, 25);

function play() {
  ensureAudio(); ac.resume();
  if (T.playing) { S.pos = nowBeat(); T.playing = false; $('play').classList.remove('on'); $('play').setAttribute('aria-pressed', 'false'); return; }
  T.playing = true; T.b0 = S.pos; T.t0 = ac.currentTime + 0.06; T.sched = S.pos;
  $('play').classList.add('on'); $('play').setAttribute('aria-pressed', 'true'); forecastDirty = true;
}
function seek(b) {
  S.pos = Math.max(0, b);
  if (T.playing) { T.b0 = S.pos; T.t0 = ac.currentTime + 0.05; T.sched = S.pos; flashes.length = 0; }
  forecastDirty = true;
}
function setBpm(v) {
  v = Math.min(300, Math.max(30, +v || 112));
  if (T.playing) { const b = songBeatAt(ac.currentTime); T.b0 = b; T.t0 = ac.currentTime; }
  S.bpm = v; $('bpm').value = v; evCache.clear(); forecastDirty = true; save();
}

// ---------- presets ----------
// ---------- user presets ----------
const USER_KEY = 'polyrmt-user';
const USER_NOTES = { what: 'Your preset. Factory presets are never changed: Write saves over your own presets only, and Copy makes a new one you can change.', numbers: 'Samples you dropped in are not stored with a preset in this prototype; built-in sounds are.', listen: '' };
const userTags = () => ({ set: ['User'], tech: [], genre: [], origin: ['Imagined'], level: 2 });
LIB.push({ name: 'Init', bpm: 120, init: true, lanes: [], tags: userTags(), notes: { what: 'An empty starting point: eight lanes in the standard order (kick, snare, rim, clap, hat, low perc, high perc, bell), all 16 steps, nothing playing. Build from here, then Write it as your own preset.', numbers: 'Everything at 1:1 on a 16th-note grid.', listen: '' } });
LIB.forEach((p, i) => { p.id = i; });
function readUser() { try { return JSON.parse(localStorage.getItem(USER_KEY) || '[]').filter(u => u && u.name && Array.isArray(u.lanes)); } catch (e) { return []; } }
function writeUser() {
  try { localStorage.setItem(USER_KEY, JSON.stringify(LIB.filter(p => p.user).map(p => ({ uid: p.uid, name: p.name, bpm: p.bpm, lanes: p.lanes, created: p.created, from: p.from })))); return true; }
  catch (e) { toast('This browser would not store presets (storage is blocked or full).'); return false; }
}
function addUserPreset(u) {
  const p = { name: u.name, bpm: u.bpm, user: true, uid: u.uid, created: u.created, from: u.from, lanes: u.lanes, tags: userTags(), notes: Object.assign({}, USER_NOTES, { what: (u.from ? `Your copy of "${u.from}". ` : '') + USER_NOTES.what }) };
  p.id = LIB.length; LIB.push(p); return p;
}
readUser().forEach(addUserPreset);
function uniqueName(name, exceptId) {
  const taken = n => LIB.some(p => p.name.toLowerCase() === n.toLowerCase() && p.id !== exceptId);
  let n = name.trim().slice(0, 60) || 'My preset', k = 2; const base = n;
  while (taken(n)) n = `${base} ${k++}`;
  return n;
}
/** The current lanes, cleaned for storing: samples that only live in this page fall back to the lane's standard sound. */
function lanesForSave() {
  return JSON.parse(JSON.stringify(S.lanes)).map((l, i) => { if (l.sound >= BASE_SOUNDS) l.sound = P.SND[P.SLOTS[i][1]]; return l; });
}
function showName() {
  const pr = LIB[S.preset]; if (!pr) return;
  $('presetName').textContent = pr.name + (S.dirty ? ' *' : '');
  $('write').classList.toggle('on', !!S.dirty);
  const tg = pr.tags || {};
  $('family').textContent = [...(tg.tech || []).slice(0, 2), ...(tg.genre || []).slice(0, 1), ...(tg.origin || []).slice(0, 1)].join(' · ');
  $('family').title = $('family').textContent;
}

function loadPreset(i, keepTab) {
  S.preset = (i + LIB.length) % LIB.length;
  const pr = LIB[S.preset];
  if (pr.user) S.lanes = JSON.parse(JSON.stringify(pr.lanes)).map((l, k) => { if (!sounds[l.sound]) l.sound = P.SND[P.SLOTS[k][1]]; return l; });
  else S.lanes = P.build(pr, E, sounds.map(s => s.name));
  applyKit();
  if (pr.converge) E.converge(S.lanes, pr.converge, pr.bpm);
  setBpm(pr.bpm); S.dirty = false; showName(); S.sel = 0; S.pick = -1; closeBrowser();
  if (!keepTab) S.tab = 'notes';
  $('cvBar').value = pr.converge || 9;
  seek(0); S.ver++; evCache.clear(); undo.length = 0; save(); renderLanes(); renderPane();
}

/** Slots whose sound you chose (a loaded sample or a pick in the Sound tab) keep it across presets. */
function applyKit() {
  S.lanes.forEach((l, i) => { const k = S.kit[i]; if (k && k.locked && sounds[k.sound]) { l.sound = k.sound; l.tune = 0; } });
}
function lockSlot(i, sound) { S.kit[i] = { locked: true, sound }; }
// ---------- forecast ----------
let fc = null, forecastDirty = true, fcAt = 0;
function bars(b) { return b / 4; }
function fmtTime(beats) { const s = beats * 60 / S.bpm; if (s >= 3600) return Math.floor(s / 3600) + ' h ' + Math.round(s % 3600 / 60) + ' m'; const m = Math.floor(s / 60); return m + ':' + String(Math.floor(s % 60)).padStart(2, '0'); }
function barLabel(b) { const bar = Math.floor(b / 4) + 1, beat = Math.floor(b % 4) + 1; return bar + '.' + beat; }
function updateForecast(now) {
  if (forecastDirty || !fc || (fc.full != null && now > fc.full) || (fc.partial && now > fc.partial.b) || performance.now() - fcAt > 4000) {
    fc = E.forecast(S.lanes, now, S.bpm, 10000); fcAt = performance.now(); forecastDirty = false;
    fc.period = null;
    fc.after = null;
    if (fc.full != null) {
      const f2 = E.forecast(S.lanes, fc.full + 1e-6, S.bpm, 10000);
      if (f2.full != null) {
        fc.after = f2.full;
        const f3 = E.forecast(S.lanes, f2.full + 1e-6, S.bpm, 10000);
        if (f3.full != null && Math.abs((f3.full - f2.full) - (f2.full - fc.full)) < 1e-6) fc.period = f2.full - fc.full;
      }
    }
  }
  const n = fc.lanes.length;
  if (n < 2) { $('fcFull').innerHTML = 'REALIGN <b>–</b> add hits to two or more lanes to see when they meet'; $('fcPart').textContent = ''; return; }
  if (fc.full == null) $('fcFull').innerHTML = `REALIGN <b>${n} lanes</b>: no full realignment within 10,000 bars`;
  else {
    const left = fc.full - now, b = bars(left), at = Math.floor(fc.full / 4) + 1 + (fc.full % 4 ? '.' + (Math.floor(fc.full % 4) + 1) : '');
    const per = fc.period == null ? (fc.after != null ? `then again at bar ${barLabel(fc.after)}` : 'then not again within 10,000 bars') : Math.abs(fc.period - 4) < 1e-6 ? 'they share every bar line' : `every ${+(fc.period / 4).toFixed(2)} bars (${fmtTime(fc.period)})`;
    $('fcFull').innerHTML = `REALIGN ${n} lanes at bar <b>${at}</b>, in <b>${b < 10 ? b.toFixed(1) : Math.ceil(b)}</b> bars · ${per}`;
  }
  if (fc.partial) {
    const names = fc.partial.lanes.map(i => S.lanes[i].name).slice(0, 4).join(' + ') + (fc.partial.lanes.length > 4 ? ' …' : '');
    $('fcPart').innerHTML = `PARTIAL ${esc(names)} at bar <b>${barLabel(fc.partial.b)}</b>`;
  } else $('fcPart').textContent = fc.full != null ? 'PARTIAL none before then' : '';
}

// ---------- lanes list ----------
function phaseInfo(l, now) {
  const C = E.cycleLen(l, S.bpm), d = E.stepDur(l, S.bpm);
  let lp, ts;
  if (E.isFramed(l)) { const FB = l.reset.frameBars * 4, fs = Math.floor(now / FB) * FB; lp = (now - fs) * l.tempo; ts = fs + Math.floor(lp / C) * C / l.tempo; }
  else { const ck = E.makeClock(l); lp = ck.fwd(now); ts = ck.inv(Math.floor(lp / C) * C); }
  const step = Math.floor(E.mod(lp, C) / d + 1e-9) % l.len;
  const offB = ts - Math.round(ts / 4) * 4;
  return { step, ms: offB * 60000 / S.bpm };
}
// ---------- row menus: the lane's clock and a pattern ----------
function clockLabel(l) {
  let t = l.spanSec > 0 ? `${l.len} in ${+l.spanSec.toFixed(1)}s` : l.mode === 'span' ? `${l.len} in ${+l.spanBeats.toFixed(2)}bt` : `${l.len}×${({ 1: '1/4', 2: '1/8', 3: '1/8t', 4: '1/16', 5: '1/16q', 6: '1/16t', 7: '1/16s', 8: '1/32' })[l.div] || '1/' + l.div}`;
  if (l.tempoMap) t += ' stair'; else if (l.tempo !== 1) t += ' ×' + E.ratioLabel(l.tempo);
  return t;
}
const CLOCKS = [
  ['Polymeter: steps', [3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 16, 24, 32].map(n => ['len:' + n, n + ' steps'])],
  ['Polyrhythm: notes in a span', [[2, 4], [3, 4], [5, 4], [6, 4], [7, 4], [3, 2], [4, 3], [5, 3], [7, 8]].map(([n, b]) => [`span:${n}:${b}`, `${n} in ${b} beats`])],
  ['Polytempo: ratio to host', [[1, '1:1'], [3 / 2, '3:2'], [4 / 3, '4:3'], [5 / 4, '5:4'], [2 / 3, '2:3'], [3 / 4, '3:4'], [1.005, '201:200 (phase twin)'], [Math.SQRT2 / 2, '√2:2']].map(([v, n]) => ['tempo:' + v, '× ' + n])],
];
function clockSelect(l, i) {
  return `<select class="rsel clk" data-clock="${i}" aria-label="Clock for ${esc(l.name)}" title="${esc(CONCEPT_NAME[concept(l)])}: ${esc(rhythmLabel(l))}. Pick a new clock for this lane."><option value="">${esc(clockLabel(l))} ▾</option>${CLOCKS.map(([g, opts]) => `<optgroup label="${g}">${opts.map(([v, n]) => `<option value="${v}">${n}</option>`).join('')}</optgroup>`).join('')}</select>`;
}
const euclid = (k, n) => Array.from({ length: n }, (_, i) => ((i * k) % n < k ? (i ? 'x' : 'X') : '.')).join('');
const NAMED = [['Tresillo', 'X..x..x.'], ['Cinquillo', 'X.xx.xx.'], ['Son clave 3-2', 'X..x..x...x.x...'], ['Rumba clave 3-2', 'X..x...x..x.x...'], ['Backbeat', '....X.......X...'], ['Four on the floor', 'X...x...x...x...'], ['Off-beat 8ths', '..x...x...x...x.'], ['Bell (12)', 'X.x.xx.x.x.x'], ['Rachenitsa 2+2+3', 'X.x.x..'], ['Kopanitsa 2+2+3+2+2', 'X.x.x..x.x.'], ['Bleed cell (3)', 'Xx.'], ['Tihai (16)', '.xxxX..xxxX..xxx']];
function patternSelect(l, i) {
  const n = l.len, ks = [];
  for (let k = 1; k < n && ks.length < 12; k++) if (n <= 16 || k % Math.max(1, Math.round(n / 16)) === 0) ks.push(k);
  const named = NAMED.filter(([, p]) => p.length === n || (n % p.length === 0 && n <= 32));
  return `<select class="rsel pat" data-pat="${i}" aria-label="Pattern for ${esc(l.name)}" title="Write a pattern into this lane: Euclidean, named rhythms, rotate, invert or clear"><option value="">pat▾</option>
    <optgroup label="Euclidean: k hits over ${n}">${ks.map(k => `<option value="e:${k}">E(${k},${n})</option>`).join('')}</optgroup>
    ${named.length ? `<optgroup label="Named patterns">${named.map(([nm, p]) => `<option value="p:${p}">${nm}</option>`).join('')}</optgroup>` : ''}
    <optgroup label="Edit"><option value="a:down">Downbeat only</option><option value="a:all">Every step</option><option value="a:rotr">Rotate →</option><option value="a:rotl">Rotate ←</option><option value="a:inv">Invert</option><option value="a:clear">Clear</option></optgroup></select>`;
}
function applyClock(l, v) {
  const [kind, a, b] = v.split(':');
  const ensureHits = all => { if (!l.pattern.slice(0, l.len).some(st => st.v)) for (let i = 0; i < (all ? l.len : 1); i++) l.pattern[i].v = i ? 1 : 2; };
  if (kind === 'len') { const wasSpan = l.mode !== 'grid' || l.spanSec > 0; l.mode = 'grid'; l.spanSec = 0; if (wasSpan || !l.div) l.div = 4; l.len = +a; ensureHits(false); }
  else if (kind === 'span') { l.mode = 'span'; l.spanSec = 0; l.len = +a; l.spanBeats = +b; ensureHits(true); }
  else if (kind === 'tempo') { l.tempo = +a; l.tempoMap = null; }
}
function applyPattern(l, v) {
  const n = l.len, seg = l.pattern.slice(0, n);
  const setStr = str => { for (let i = 0; i < n; i++) { const ch = str[i % str.length]; Object.assign(l.pattern[i], E.newStep(), ch === 'X' ? { v: 2 } : ch === 'x' ? { v: 1 } : { v: 0 }); delete l.pattern[i].nudge; delete l.pattern[i].nest; delete l.pattern[i].span; delete l.pattern[i].vel; } };
  if (v.startsWith('e:')) setStr(euclid(+v.slice(2), n));
  else if (v.startsWith('p:')) setStr(v.slice(2));
  else if (v === 'a:down') setStr('X' + '.'.repeat(n - 1));
  else if (v === 'a:all') setStr('X' + 'x'.repeat(n - 1));
  else if (v === 'a:clear') setStr('.');
  else if (v === 'a:inv') seg.forEach((st, i) => { st.v = st.v ? 0 : 1; });
  else if (v === 'a:rotr' || v === 'a:rotl') { const k = v === 'a:rotl' ? 1 : n - 1; seg.slice(k).concat(seg.slice(0, k)).forEach((st, i) => { l.pattern[i] = st; }); }
}
function renderLanes() {
  const now = nowBeat();
  $('lanes').innerHTML = S.lanes.map((l, i) => {
    const has = E.laneHasHits(l) || l.coincidence;
    const kept = S.kit[i] && S.kit[i].locked, nm = esc(l.name);
    return `<div class="lane${i === S.sel ? ' sel' : ''}${has ? '' : ' empty'}" data-i="${i}" style="--c:${colorOf(l)}"><span class="mk"></span><span class="nmw"><span class="nm">${nm}${l.coincidence ? ' ◎' : ''}</span><span class="ph mono" data-ph="${i}"></span></span>${clockSelect(l, i)}${patternSelect(l, i)}<span class="lb"><button data-a="prev" data-snd="${i}" data-d="-1" title="Previous sound for ${nm}" aria-label="Previous sound">‹</button><button data-a="next" data-snd="${i}" data-d="1" title="Next sound for ${nm}" aria-label="Next sound">›</button><button data-a="lock" class="l${kept ? ' on' : ''}" data-lock="${i}" title="${kept ? 'Kept: this sound stays in lane ' + (i + 1) + ' when you change preset. Click to release.' : 'Keep this sound in lane ' + (i + 1) + ' when you change preset'}" aria-label="Keep sound" aria-pressed="${!!kept}">L</button><button class="m${l.mute ? ' on' : ''}" data-mute="${i}" title="Mute ${nm}" aria-label="Mute" aria-pressed="${!!l.mute}">M</button><button class="s${l.solo ? ' on' : ''}" data-solo="${i}" title="Solo ${nm}" aria-label="Solo" aria-pressed="${!!l.solo}">S</button></span></div>`;
  }).join('');
  updatePhases(now);
  renderKit();
}
/** Step through the sounds for a lane with ‹ ›; the choice is kept across presets, like a loaded sample. */
function stepSound(i, d) {
  const l = S.lanes[i], n = sounds.length;
  edit(() => { l.sound = ((l.sound + d) % n + n) % n; lockSlot(i, l.sound); }, { panel: false });
  toast(`${l.name}: ${sounds[l.sound].name}. Kept in lane ${i + 1} across presets (L to release).`);
}
function toggleKeep(i) {
  const k = S.kit[i];
  S.kit[i] = k && k.locked ? { locked: false, sound: null } : { locked: true, sound: S.lanes[i].sound };
  save(); renderLanes(); if (S.tab === 'kit') renderPane();
  toast(S.kit[i].locked ? `Lane ${i + 1} keeps ${sounds[S.lanes[i].sound].name} when you change preset.` : `Lane ${i + 1} released: presets choose its sound again.`);
}
function renderKit() {
  const host = $('krows'); if (!host) return;
  host.innerHTML = S.lanes.map((l, i) => {
    const kept = S.kit[i] && S.kit[i].locked;
    return `<div class="krow" style="--c:${colorOf(l)}"><span class="mk"></span><span class="nm">${esc(P.SLOTS[i] ? P.SLOTS[i][0] : l.name)}</span><select data-ksnd="${i}" aria-label="Sound for lane ${i + 1}" title="Sound for lane ${i + 1}">${sounds.map((s, k) => `<option value="${k}"${l.sound === k ? ' selected' : ''}>${esc(s.name)}</option>`).join('')}</select><button data-klock="${i}" class="${kept ? 'on' : ''}" aria-pressed="${!!kept}" title="${kept ? 'Kept across presets. Click to release.' : 'Keep this sound when you change preset'}">${kept ? '[Kept]' : '[Keep]'}</button></div>`;
  }).join('');
}
$('lanes').addEventListener('change', e => {
  const c = e.target.closest('[data-clock]'), p = e.target.closest('[data-pat]');
  if (c && c.value) { const i = +c.dataset.clock; S.sel = i; edit(() => applyClock(S.lanes[i], c.value)); }
  if (p && p.value) { const i = +p.dataset.pat; S.sel = i; S.pick = -1; edit(() => applyPattern(S.lanes[i], p.value)); }
});
function updatePhases(now) {
  S.lanes.forEach((l, i) => {
    const el = document.querySelector(`[data-ph="${i}"]`); if (!el) return;
    const snd = (sounds[l.sound] || sounds[0]).name + (S.kit[i] && S.kit[i].locked ? ' (kept)' : '');
    if (!E.laneHasHits(l)) { el.textContent = snd; return; }
    const p = phaseInfo(l, now), ms = Math.round(p.ms);
    el.textContent = `${snd} · ${p.step + 1}/${l.len}${ms ? ' · ' + (ms > 0 ? '+' : '') + ms + ' ms' : ''}`;
  });
}
$('lanes').addEventListener('click', e => {
  const m = e.target.closest('[data-mute]'), so = e.target.closest('[data-solo]');
  if (m) { edit(() => { const l = S.lanes[+m.dataset.mute]; l.mute = !l.mute; }, { panel: false }); return; }
  if (so) { edit(() => { const l = S.lanes[+so.dataset.solo]; l.solo = !l.solo; }, { panel: false }); return; }
  const sn = e.target.closest('[data-snd]'); if (sn) { stepSound(+sn.dataset.snd, +sn.dataset.d); return; }
  const lk = e.target.closest('[data-lock]'); if (lk) { toggleKeep(+lk.dataset.lock); return; }
  if (e.target.closest('select')) return;
  const row = e.target.closest('.lane'); if (row) { S.sel = +row.dataset.i; S.pick = -1; renderLanes(); renderPane(); }
});

// drag and drop samples onto lanes
['dragover', 'dragenter'].forEach(t => document.addEventListener(t, e => { e.preventDefault(); const r = e.target.closest && e.target.closest('.lane'); document.querySelectorAll('.lane.drop').forEach(x => x.classList.remove('drop')); if (r) r.classList.add('drop'); const dz = $('drop'); if (dz) dz.classList.toggle('over', !!(e.target.closest && e.target.closest('#drop'))); }));
function dropTarget(e) {
  const r = e.target.closest && e.target.closest('.lane');
  if (r) return +r.dataset.i;
  if (e.target === cv && S.view === 'grid') { const y = e.clientY - cv.getBoundingClientRect().top, li = Math.floor((y - TOP) / ROW); if (li >= 0 && li < LANES) return li; }
  return 0;
}
document.addEventListener('drop', e => {
  e.preventDefault(); document.querySelectorAll('.lane.drop').forEach(x => x.classList.remove('drop')); if ($('drop')) $('drop').classList.remove('over');
  const files = [...((e.dataTransfer && e.dataTransfer.files) || [])];
  if (files.length) loadSamples(files, e.target.closest && e.target.closest('#drop') ? (files.length > 1 ? 0 : S.sel) : dropTarget(e));
});
const natural = (a, b) => a.name.localeCompare(b.name, undefined, { numeric: true, sensitivity: 'base' });
/** Load one or more audio files into consecutive slots from `start`, in natural filename order. */
async function loadSamples(files, start) {
  ensureAudio();
  const audio = files.filter(f => /^audio\//.test(f.type) || /\.(wav|aiff?|flac|mp3|ogg|m4a|aac)$/i.test(f.name)).sort(natural);
  const skipped = files.length - audio.length, room = LANES - start, use = audio.slice(0, room);
  const loaded = [], failed = [], trimmed = [];
  for (const f of use) {
    try {
      const ab = await ac.decodeAudioData(await f.arrayBuffer());
      const max = Math.min(ab.length, Math.round(ab.sampleRate * 30)), ch = ab.numberOfChannels, data = new Float32Array(max);
      for (let c = 0; c < ch; c++) { const d = ab.getChannelData(c); for (let k = 0; k < max; k++) data[k] += d[k] / ch; }
      if (ab.length > max) trimmed.push(f.name);
      sounds.push({ name: f.name.replace(/\.[^.]+$/, '').slice(0, 40), data, sr: ab.sampleRate, buf: null });
      loaded.push(sounds.length - 1);
    } catch (err) { failed.push(f.name); }
  }
  if (loaded.length) {
    edit(() => loaded.forEach((snd, k) => { const li = start + k, l = S.lanes[li]; lockSlot(li, snd); l.sound = snd; l.tune = 0; if (!E.laneHasHits(l)) l.pattern[0].v = 1; }));
    S.sel = start; renderLanes(); renderPane();
  }
  const msg = [];
  if (loaded.length) msg.push(`Loaded ${loaded.length} sample${loaded.length > 1 ? 's' : ''} into lane${loaded.length > 1 ? `s ${start + 1}–${start + loaded.length}` : ' ' + (start + 1)}; ${loaded.length > 1 ? 'they stay' : 'it stays'} there when you change preset.`);
  if (audio.length > room) msg.push(`${audio.length - room} didn't fit${start ? ': drop onto lane 1 to use all 8' : ''}.`);
  if (trimmed.length) msg.push(`${trimmed.length} trimmed to 30 s.`);
  if (failed.length) msg.push(`Couldn't read ${failed.join(', ')}.`);
  if (skipped) msg.push(`${skipped} non-audio file${skipped > 1 ? 's' : ''} skipped.`);
  toast(msg.join(' ') || 'No audio files found.');
}
async function loadSample(file, li) { return loadSamples([file], li); }
let toastT = 0;
function toast(msg) { const t = $('toast'); t.textContent = msg; clearTimeout(toastT); toastT = setTimeout(() => { t.textContent = ''; }, 7000); }

// ---------- display ----------
const cv = $('cv'), ctx = cv.getContext('2d');
let CW = 0, CH = 0;
const ro = new ResizeObserver(() => { const r = cv.getBoundingClientRect(), dpr = window.devicePixelRatio || 1; CW = r.width; CH = r.height; cv.width = Math.round(CW * dpr); cv.height = Math.round(CH * dpr); ctx.setTransform(dpr, 0, 0, dpr, 0, 0); });
ro.observe($('fig'));
const evCache = new Map();
function windowEvents(li, ws, we) {
  const key = S.ver + '|' + li + '|' + ws + '|' + we + '|' + S.bpm;
  let v = evCache.get(key);
  if (!v) { v = E.laneEvents(S.lanes[li], ws, we, S.bpm, { subs: false }); evCache.set(key, v); if (evCache.size > 400) evCache.delete(evCache.keys().next().value); }
  return v;
}
const LANES = P.LANES, ROW = 40, TOP = 24;
let hitBoxes = [];
function alpha(hex, a) { const n = parseInt(hex.slice(1), 16); return `rgba(${n >> 16},${n >> 8 & 255},${n & 255},${a})`; }
function activeFlash() {
  if (!ac) return null;
  const t = ac.currentTime - (ac.outputLatency || 0);
  while (flashes.length && flashes[0].time < t - 0.35) flashes.shift();
  return flashes.find(f => f.time <= t && t < f.time + 0.3) || null;
}
/** Velocity 0..1 of a step as drawn and played: its own velocity, else accent full and normal 0.72. */
const velOf = st => st.vel != null ? st.vel : (st.v === 2 ? 1 : 0.72);
/** Square size for a velocity, 7 to 16 px as in every Selecta. */
const sizeOf = v => 7 + 9 * Math.max(0, Math.min(1, v));
/** How long a hit really sounds, in song beats: sample length over pitch ratio, cut by decay. */
function ringBeats(l, st) {
  const s = sounds[l.sound] || sounds[0], rate = Math.pow(2, (l.tune + ((st && st.pitch) || 0)) / 12);
  const sec = s.data.length / s.sr / rate * (l.decay < 0.999 ? l.decay : 1);
  return sec * S.bpm / 60;
}
/** A hit: a circle centred on its onset, its diameter set by velocity (Polly Selecta's shape; Pullup uses squares, Nodal triangles). */
function hitDot(x, cy, size, c, a, cur) {
  ctx.fillStyle = alpha(c, a); ctx.beginPath(); ctx.arc(x, cy, size / 2, 0, Math.PI * 2); ctx.fill();
  if (cur) { ctx.strokeStyle = COL.ink; ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(x, cy, size / 2 + 2.5, 0, Math.PI * 2); ctx.stroke(); }
}
function emptyDot(x, cy, c) { ctx.fillStyle = c; ctx.beginPath(); ctx.arc(x, cy, 1.6, 0, Math.PI * 2); ctx.fill(); }
function trail(x0, x1, cy, c) {
  if (x1 - x0 < 4) return;
  ctx.fillStyle = alpha(c, 0.55);
  for (let x = x0 + 3; x < x1; x += 5) ctx.fillRect(Math.round(x), cy - 1, Math.min(2, x1 - x), 2);
}
/**
 * A tuplet: a thin bracket with its ratio over the cell, and one circle per hit at its true time,
 * smaller for the inner hits. Nested splits get a second, fainter bracket inside their part.
 */
function drawTuplet(st, xa, y, cw, slot, c, a0, X, b0, d, rate, ring, x1) {
  const n = Math.max(1, st.sub || 1), part = cw / n, span = Math.max(1, st.span || 1);
  const nest = st.nest && st.nest.some(m => m > 1) ? st.nest : null, nx = (st.nudge || 0) * slot, cy = y + ROW / 2 + 3;
  const lab = span > 1 ? n + ':' + span : String(n);
  ctx.font = '9px JetBrains Mono, ui-monospace, monospace'; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
  const tw = ctx.measureText(lab).width + 6, mid = xa + cw / 2, by = y + 7;
  ctx.strokeStyle = alpha(c, 0.7); ctx.lineWidth = 1;
  if (cw > tw + 8) {
    ctx.beginPath(); ctx.moveTo(xa + 0.5, by + 3); ctx.lineTo(xa + 0.5, by); ctx.lineTo(mid - tw / 2, by);
    ctx.moveTo(mid + tw / 2, by); ctx.lineTo(xa + cw - 0.5, by); ctx.lineTo(xa + cw - 0.5, by + 3); ctx.stroke();
    ctx.fillStyle = COL.ink2; ctx.fillText(lab, mid, by);
  }
  const v = velOf(st);
  for (let j = 0; j < n; j++) {
    const px = xa + j * part, m = nest ? Math.max(1, nest[j] || 1) : 1;
    if (m > 1 && part > 14) {
      const ny = y + 14, l2 = String(m), t2 = ctx.measureText(l2).width + 4, m2 = px + part / 2;
      ctx.strokeStyle = alpha(COL.ink2, 0.4);
      ctx.beginPath(); ctx.moveTo(px + 2, ny + 2); ctx.lineTo(px + 2, ny); ctx.lineTo(m2 - t2 / 2, ny); ctx.moveTo(m2 + t2 / 2, ny); ctx.lineTo(px + part - 2, ny); ctx.lineTo(px + part - 2, ny + 2); ctx.stroke();
      ctx.fillStyle = COL.mute; ctx.fillText(l2, m2, ny);
    }
    for (let k = 0; k < m; k++) {
      const hx = px + k * part / m + nx, inner = j || k;
      const size = Math.max(3, Math.min(sizeOf(inner ? v * 0.8 : v), part / m - 1.5));
      if (j === n - 1 && k === m - 1) trail(hx + size / 2, Math.min(x1, hx + (X(b0 + ring) - X(b0))), cy, c);
      hitDot(hx, cy, size, c, a0, false);
    }
  }
  ctx.textAlign = 'left';
}
function drawGrid(now, fl) {
  const W = S.win * 4, ws = Math.floor(now / W) * W, we = ws + W, x0 = 10, x1 = CW - 10;
  const X = b => x0 + (b - ws) / W * (x1 - x0), pxBeat = (x1 - x0) / W;
  ctx.font = '10px JetBrains Mono, ui-monospace, monospace'; ctx.textBaseline = 'middle'; ctx.textAlign = 'center';
  for (let b = ws; b < we; b++) {
    const isBar = b % 4 === 0, x = X(b);
    if (isBar) { ctx.fillStyle = COL.ink2; ctx.fillText(String(b / 4 + 1), x, 10); }
    else if (pxBeat > 26) { ctx.fillStyle = COL.mute; ctx.fillText('.' + (b % 4 + 1), x, 10); }
    if (isBar && b > ws) { ctx.fillStyle = COL.faint; ctx.fillRect(Math.round(x), TOP, 1, ROW * LANES); }
  }
  ctx.textAlign = 'left';
  hitBoxes = [];
  S.lanes.forEach((l, li) => {
    const y = TOP + li * ROW, has = E.laneHasHits(l), cy = y + ROW / 2;
    if (li === S.sel) { ctx.fillStyle = COL.panel; ctx.fillRect(0, y, CW, ROW); }
    if (fl && fl.lanes.has(li)) { ctx.fillStyle = alpha(COL.sync, 0.12); ctx.fillRect(0, y, CW, ROW); }
    const evs = windowEvents(li, ws, we), c = colorOf(l), audible = !l.mute && !(S.lanes.some(q => q.solo) && !l.solo);
    const rate = E.makeClock(l).rate(now) || 1, d = E.stepDur(l, S.bpm);
    const gs = E.groupStarts(l.groups || l.chain);
    const later = [];
    for (let k = 0; k < evs.length; k++) {
      const ev = evs[k], xa = X(ev.b);
      const xb = k + 1 < evs.length ? X(evs[k + 1].b) : Math.min(X(we), X(ev.b + d / rate));
      const slot = xb - xa, st = l.pattern[ev.idx];
      const cur = T.playing && now >= ev.b && (k + 1 >= evs.length ? now < ev.b + d / rate : now < evs[k + 1].b);
      if (ev.cycleStart && has) { ctx.fillStyle = alpha(COL.ink2, 0.5); ctx.fillRect(Math.round(xa), y + 4, 1, 6); }
      if (gs.has(ev.idx)) { ctx.fillStyle = COL.beat; ctx.fillRect(Math.round(xa), y + ROW - 6, Math.max(3, slot - 3), 1); }
      if (ev.covered) continue;
      const span = st.v ? Math.max(1, st.span || 1) : 1, n = st.v ? Math.max(1, st.sub || 1) : 1;
      const cw = Math.max(2, slot * span - 1);
      hitBoxes.push({ x: xa, w: Math.max(8, span > 1 ? cw : slot), y, li, idx: ev.idx });
      if (!st.v) {
        const onBeat = Math.abs(ev.b - Math.round(ev.b)) < 1e-6;
        emptyDot(xa, cy, onBeat ? COL.beat : COL.faint);
        continue;
      }
      later.push({ ev, xa, slot, cw, st, cur, span, n });
    }
    // trails first, circles on top
    const a0 = !audible ? 0.3 : 1;
    for (const h of later) {
      const { ev, xa, slot, cw, st, cur, span, n } = h, ring = ringBeats(l, st), pa = (st.prob < 1 ? 0.45 : 1) * a0;
      if (span === 1 && n === 1 && !st.nest) {
        const v = velOf(st), size = Math.min(sizeOf(v), Math.max(3, slot - 1)), nx = (st.nudge || 0) * slot;
        if (nx) emptyDot(xa, cy, COL.beat);
        trail(xa + nx + size / 2, Math.min(x1, X(ev.b + ring)), cy, c);
        hitDot(xa + nx, cy, size, c, pa, cur);
      } else drawTuplet(st, xa, y, cw, slot, c, pa, X, ev.b, d, rate, ring, x1);
    }
  });
  const px = Math.round(X(now)) + 0.5;
  ctx.strokeStyle = fl && fl.full ? COL.sync : COL.acc; ctx.lineWidth = fl && fl.full ? 2 : 1;
  ctx.beginPath(); ctx.moveTo(px, TOP - 4); ctx.lineTo(px, TOP + ROW * LANES); ctx.stroke();
}
function drawCircle(now, fl) {
  const act = S.lanes.map((l, i) => ({ l, i })).filter(({ l, i }) => E.laneHasHits(l) || i === S.sel);
  const cx = CW / 2, cy = CH / 2, R = Math.min(CW, CH) / 2 - 18, r0 = Math.max(28, R * 0.22);
  const n = act.length;
  hitBoxes = [];
  // host bar hand
  const barPh = E.mod(now, 4) / 4, ba = -Math.PI / 2 + barPh * 2 * Math.PI;
  ctx.strokeStyle = alpha(COL.mute, 0.5); ctx.lineWidth = 1; ctx.setLineDash([3, 4]);
  ctx.beginPath(); ctx.moveTo(cx, cy); ctx.lineTo(cx + Math.cos(ba) * (R + 6), cy + Math.sin(ba) * (R + 6)); ctx.stroke(); ctx.setLineDash([]);
  act.forEach(({ l, i }, k) => {
    const r = n === 1 ? R : r0 + (R - r0) * k / (n - 1), c = colorOf(l);
    const C = E.cycleLen(l, S.bpm), offs = E.stepOffsets(l, S.bpm);
    let lp;
    if (E.isFramed(l)) { const FB = l.reset.frameBars * 4; lp = (now - Math.floor(now / FB) * FB) * l.tempo; } else lp = E.makeClock(l).fwd(now);
    const cyc = Math.floor(lp / C), ph = E.mod(lp, C) / C;
    const flashing = fl && fl.lanes.has(i);
    ctx.strokeStyle = flashing ? COL.sync : (i === S.sel ? COL.mute : COL.ring); ctx.lineWidth = flashing ? 2 : 1;
    ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.stroke();
    const dr = Math.max(2.5, Math.min(6, (R - r0) / Math.max(1, n) / 3.2));
    const dd = E.stepDur(l, S.bpm);
    for (let s = 0; s < l.len; s++) {
      const pi = E.patternIndex(l, s, cyc), st = l.pattern[pi];
      const on = st.v && !E.isCovered(l, pi);
      const hits = on ? E.stepHits(st, dd) : [{ o: 0, j: 0, n: 1 }];
      for (const h of hits) {
        const a = -Math.PI / 2 + (offs[s] + (on ? (st.nudge || 0) * dd : 0) + h.o) / C * 2 * Math.PI;
        const x = cx + Math.cos(a) * r, y = cy + Math.sin(a) * r;
        const big = on && st.v === 2 && h.j === 0;
        ctx.fillStyle = on ? alpha(c, big ? 1 : st.vel != null ? Math.max(0.3, st.vel) : 0.65) : (E.isCovered(l, pi) ? 'transparent' : COL.off);
        ctx.beginPath(); ctx.arc(x, y, on ? (big ? dr * 1.25 : h.n > 1 ? dr * 0.75 : dr) : dr * 0.55, 0, Math.PI * 2); ctx.fill();
      }
    }
    const a = -Math.PI / 2 + ph * 2 * Math.PI;
    ctx.strokeStyle = c; ctx.lineWidth = 2;
    ctx.beginPath(); ctx.moveTo(cx + Math.cos(a) * (r - 7), cy + Math.sin(a) * (r - 7)); ctx.lineTo(cx + Math.cos(a) * (r + 7), cy + Math.sin(a) * (r + 7)); ctx.stroke();
    ctx.fillStyle = i === S.sel ? COL.ink : COL.mute; ctx.font = '11px JetBrains Mono, ui-monospace, monospace'; ctx.textBaseline = 'middle';
    ctx.fillText(l.name.slice(0, 14), cx + 6, cy - r);
  });
  ctx.fillStyle = fl && fl.full ? COL.sync : COL.ink; ctx.textAlign = 'center'; ctx.font = '500 15px JetBrains Mono, ui-monospace, monospace';
  if (fc && fc.full != null) { const b = (fc.full - now) / 4; ctx.fillText(b < 10 ? b.toFixed(1) : String(Math.ceil(b)), cx, cy - 7); ctx.fillStyle = COL.mute; ctx.font = '11px JetBrains Mono, ui-monospace, monospace'; ctx.fillText('bars to realign', cx, cy + 10); }
  else { ctx.fillStyle = COL.mute; ctx.font = '11px JetBrains Mono, ui-monospace, monospace'; ctx.fillText(fc && fc.lanes.length > 1 ? 'no realignment' : '', cx, cy); }
  ctx.textAlign = 'left';
}
let lastUi = 0;
function frame(ts) {
  const now = nowBeat();
  ctx.clearRect(0, 0, CW, CH);
  const fl = activeFlash();
  if (S.view === 'grid') drawGrid(now, fl); else drawCircle(now, fl);
  $('fc').classList.toggle('flash', !!(fl && fl.full));
  if (ts - lastUi > 90) {
    lastUi = ts; $('pos').textContent = barLabel(now); updateForecast(now); updatePhases(now);
    const sl = S.lanes[S.sel];
    if (sl) { const p = phaseInfo(sl, now); $('stepRO').innerHTML = `STEP <b>${p.step + 1}</b>/${sl.len} ${esc(sl.name)}`; }
    $('hits').textContent = S.lanes.reduce((a, l) => a + (l.coincidence ? 0 : l.pattern.slice(0, l.len).filter((st, i) => st.v && !E.isCovered(l, i)).length), 0);
    if (S.tab === 'pattern') { const l = S.lanes[S.sel], p = phaseInfo(l, now); document.querySelectorAll('.steps button').forEach((b, i) => b.classList.toggle('cur', T.playing && i === p.step)); }
  }
  requestAnimationFrame(frame);
}
function hitAt(e) {
  const r = cv.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
  return { x, y, h: hitBoxes.find(b => x >= b.x - 8 && x <= b.x + b.w && y >= b.y && y < b.y + ROW) };
}
// Click toggles, drag a hit up or down for velocity (Shift for fine), right-click edits the step.
let drag = null;
cv.addEventListener('pointerdown', e => {
  if (S.view !== 'grid' || e.button !== 0) return;
  const { y, h } = hitAt(e);
  if (!h) { const li = Math.floor((y - TOP) / ROW); if (li >= 0 && li < LANES) { S.sel = li; renderLanes(); renderPane(); } return; }
  const st = S.lanes[h.li].pattern[h.idx];
  drag = { h, y0: e.clientY, v0: velOf(st), on: !!st.v, moved: false, shift: e.shiftKey };
  cv.setPointerCapture(e.pointerId);
});
cv.addEventListener('pointermove', e => {
  if (!drag) return;
  const dy = drag.y0 - e.clientY;
  if (!drag.moved && Math.abs(dy) < 4) return;
  if (!drag.on) return; // only existing hits have a velocity to drag
  const st = S.lanes[drag.h.li].pattern[drag.h.idx];
  if (!drag.moved) { undo.push(snapshot()); if (undo.length > 60) undo.shift(); drag.moved = true; }
  st.vel = Math.round(Math.max(0.1, Math.min(1, drag.v0 + dy / (e.shiftKey ? 400 : 100))) * 100) / 100;
  S.ver++; evCache.clear(); S.dirty = true;
  toast(`${S.lanes[drag.h.li].name} step ${drag.h.idx + 1}: velocity ${Math.round(st.vel * 127)} of 127`);
});
cv.addEventListener('pointerup', e => {
  if (!drag) return;
  const d = drag; drag = null;
  if (d.moved) { showName(); save(); renderPane(); return; }
  S.sel = d.h.li; toggleStep(d.h.li, d.h.idx, d.shift);
});
cv.addEventListener('pointercancel', () => { drag = null; });
cv.addEventListener('contextmenu', e => {
  if (S.view !== 'grid') return;
  const { h } = hitAt(e); if (!h) return;
  e.preventDefault(); S.sel = h.li; S.pick = h.idx; S.tab = 'pattern'; renderLanes(); renderPane();
  $('pane').scrollIntoView({ block: 'nearest', behavior: 'smooth' });
});
function toggleStep(li, idx, accent) {
  edit(() => { const st = S.lanes[li].pattern[idx]; st.v = accent ? (st.v === 2 ? 1 : 2) : (st.v ? 0 : 1); });
}

// ---------- parameter panel ----------
const TABS = [['notes', 'Notes'], ['pattern', 'Pattern'], ['rhythm', 'Rhythm'], ['meter', 'Meter'], ['tempo', 'Tempo'], ['sound', 'Sound'], ['kit', 'Kit']];
const TAB_TIPS = { notes: 'Where this preset comes from, the numbers behind it and what to listen for', pattern: 'The selected lane\'s steps, tuplets, nudges, velocity and probability', rhythm: 'Polyrhythm: steps per beat, spans, additive groups, swing', meter: 'Polymeter: lane length, meter chains, reset policy, rotation', tempo: 'Polytempo: tempo ratio to the host, pivots, staircases', sound: 'The selected lane\'s level, pan, tune, decay and filter', kit: 'All eight lanes\' sounds in one place: pick, keep across presets, or drop in your own samples' };
function renderTabs() { $('tabs').innerHTML = TABS.map(([k, n]) => `<button data-tab="${k}" class="${S.tab === k ? 'on' : ''}" aria-pressed="${S.tab === k}" title="${TAB_TIPS[k]}">[${n}]</button>`).join(''); }
$('tabs').addEventListener('click', e => { const b = e.target.closest('[data-tab]'); if (b) { S.tab = b.dataset.tab; renderPane(); } });
const get = (o, path) => path.split('.').reduce((a, k) => a[k], o);
const set = (o, path, v) => { const ks = path.split('.'), last = ks.pop(); ks.reduce((a, k) => a[k], o)[last] = v; };
function ctl(label, inner, help) { return `<div class="ctl"><label>${label}</label><div class="line">${inner}</div>${help ? `<div class="help">${help}</div>` : ''}</div>`; }
function num(k, min, max, step) { const v = get(S.lanes[S.sel], k); return `<input type="number" data-k="${k}" min="${min}" max="${max}" step="${step}" value="${+(+v).toFixed(6)}">`; }
function rng(k, min, max, step, fmt) { const v = get(S.lanes[S.sel], k); return `<input type="range" data-k="${k}" min="${min}" max="${max}" step="${step}" value="${v}"><span class="mono" data-out="${k}">${fmt ? fmt(v) : v}</span>`; }
/** A macro in the family style: label and value above a thin accent bar. Double-click resets to `def`. */
function macHtml({ label, attr = 'data-k', key, min, max, step, value, out, help, def, outAttr = 'data-out' }) {
  return `<div class="mac"${help ? ` title="${esc(help)} Drag to change, double-click to reset."` : ''}><div class="hd"><label>${label}</label><span class="v mono" ${outAttr}="${key}">${out}</span></div><input type="range" ${attr}="${key}" min="${min}" max="${max}" step="${step}" value="${value}" data-def="${def != null ? def : value}" aria-label="${esc(label)}">${help ? `<div class="help" style="font-size:11px;color:var(--mute)">${help}</div>` : ''}</div>`;
}
const DEF = { swing: 0, msOffset: 0, 'morph.amt': 0, level: 0.8, pan: 0, tune: 0, decay: 1, cutoff: 1 };
function mac(label, k, min, max, step, fmt, help) { const v = get(S.lanes[S.sel], k); return macHtml({ label, key: k, min, max, step, value: v, out: fmt ? fmt(v) : v, help, def: DEF[k] }); }
function sel(k, opts) { const v = String(get(S.lanes[S.sel], k)); return `<select data-k="${k}">${opts.map(([val, n]) => `<option value="${val}"${String(val) === v ? ' selected' : ''}>${n}</option>`).join('')}</select>`; }
function txt(k, ph) { return `<input type="text" data-k="${k}" placeholder="${ph}" value="${esc(get(S.lanes[S.sel], k) || '')}">`; }
const FMT = { 'swing': v => Math.round(v * 100) + '%', 'msOffset': v => (v > 0 ? '+' : '') + v + ' ms', 'morph.amt': v => Math.round(v * 100) + '%', 'level': v => Math.round(v * 100) + '%', 'pan': v => v == 0 ? 'C' : (v < 0 ? 'L' : 'R') + Math.round(Math.abs(v) * 100), 'tune': v => (v > 0 ? '+' : '') + (+v).toFixed(2).replace(/\.?0+$/, '') + ' st', 'decay': v => v >= 1 ? 'full' : Math.round(v * 100) + '%', 'cutoff': v => Math.round(120 * Math.pow(166, v)) + ' Hz' };

function rhythmLabel(l) {
  if (l.spanSec > 0) return `${l.len} steps over ${l.spanSec} s`;
  if (l.mode === 'span') return `${l.len} in the space of ${+l.spanBeats.toFixed(3)} beat${l.spanBeats === 1 ? '' : 's'}`;
  return `${l.len} steps of 1/${l.div} beat (${+(l.len / l.div).toFixed(3)} beats)`;
}
// ---------- group builder (twos and threes, motifs, delays: the Tool grammar) ----------
const BX = [
  ['9/8 as 3 2 2 2', { A: '3 2 2 2', unit: 2, bars: 1 }, 'Count in twos and threes: 9/8 grouped 3+2+2+2 rather than three threes.'],
  ['5/8, both ways', { A: '2 3', B: '3 2', seq: 'A B', unit: 2, bars: 2 }, 'One 5/8 bar as 2+3, the next as 3+2.'],
  ['12/8 as 2 3 2 2 3', { A: '2 3 2 2 3', unit: 2, bars: 2, octave: true }, 'Combine two bars of 6/8, then divide: the groups cross the middle bar line, so it reads as 5/8 + 7/8.'],
  ['Two 7/8 as 3 2 3 3 3x', { A: '3 2 3 3 3x', unit: 2, bars: 2 }, 'Two bars of 7/8 regrouped; the last three becomes straight 8ths. Notated 5/8 + 9/8.'],
  ['Two 4/4 as 3 3 3 2 3 2', { A: '3x 3x 3x 2 3x 2', unit: 2, bars: 2 }, 'Two bars of 4/4 regrouped and filled: reads as 9/8 + 7/8.'],
  ['Delayed second bar', { A: '3 2 2 3', B: '>6 >4', seq: 'A B', unit: 1, bars: 2 }, 'Two 5/8 bars in 16ths: the second bar\'s groups each come a 16th late (syncopation).'],
  ['Late downbeat', { A: '2 3 3', B: '>2 3 3', seq: 'A B', unit: 2, bars: 2 }, 'The downbeat of bar 2 is delayed by a 16th, so the riff also reads as threes shifted by an 8th.'],
  ['Motif LEGO', { A: '3 3 2 2', B: '2 3 2 3', C: '3 (3) 2 2', seq: 'A B C B A C A B', unit: 1, bars: 8 }, 'Three 10-sixteenth motifs swapped in and out: replace one half, then the other, then come home.'],
  ['Threes, then twos', { A: '3x', B: '2x', seq: 'A*4 B*2', unit: 2, bars: 2 }, 'A three-note motif four times, then a two-note motif twice: 6/8, 6/8, 2/4.'],
];
const BUILD_DEF = { A: '', B: '', C: '', seq: 'A', unit: 2, offset: 0, bars: 1, octave: false };
function laneBuild(l) { return Object.assign({}, BUILD_DEF, l.build || {}); }
function buildReadout(b) {
  const r = E.buildGroups(b);
  if (r.err) return { html: `<span style="color:var(--warn)">${esc(r.err)}</span>`, r };
  const q = E.renotate(r, b.bars), per = q.den === 8 ? 2 : 1, total = `${r.len / per}/${q.den}`;
  const lens = r.groups.map(g => g.n);
  return { r, html: `<b>${total}</b> in ${r.groups.length} groups (${lens.join(' ')})${+b.bars > 1 ? ` · written over ${q.nominal}, the group lines put the bar lines at <b>${q.reads.join(' + ')}</b>${q.alt ? ` (or ${q.alt.join(' + ')})` : ''}` : ''}${b.offset ? ` · whole pattern ${b.offset > 0 ? 'delayed' : 'pulled early'} by ${Math.abs(b.offset)} sixteenth${Math.abs(b.offset) > 1 ? 's' : ''}` : ''}` };
}
function builderHtml(l) {
  const b = laneBuild(l), ro = buildReadout(b);
  const tin = (k, ph, w) => `<input type="text" data-bk="${k}" value="${esc(b[k] || '')}" placeholder="${ph}" style="width:${w || 20}ch" aria-label="${k === 'seq' ? 'Sequence' : 'Motif ' + k}">`;
  return `<div class="build">
    <div class="ptitle" style="margin:0 0 10px"><h2>GROUPS</h2><span>Count in twos and threes, stretch groups across bar lines, delay them, and build riffs from motifs. Write it into this lane, then layer a different grouping on the next one.</span></div>
    <div class="brow"><label>A</label>${tin('A', '3 2 2 2')}<label>B</label>${tin('B', '2 3')}<label>C</label>${tin('C', '(3) 2')}<label>SEQUENCE</label>${tin('seq', 'A A B A', 16)}</div>
    <div class="brow"><label>UNIT</label><select data-bk="unit" title="Whether a group of 3 means three 8ths or three 16ths"><option value="2"${+b.unit !== 1 ? ' selected' : ''}>8ths ▾</option><option value="1"${+b.unit === 1 ? ' selected' : ''}>16ths ▾</option></select>
      <label>OVER</label><input type="number" data-bk="bars" min="1" max="8" step="1" value="${b.bars}" title="Write the total over this many equal bars to see where the group lines put the bar lines"><span class="lab">BARS</span>
      <label>DELAY ALL</label><input type="number" data-bk="offset" min="-16" max="16" step="1" value="${b.offset}" title="Move the whole pattern later (or earlier, negative) by sixteenths"><span class="lab">16THS</span>
      <label style="display:flex;gap:6px;align-items:center"><input type="checkbox" data-bk="octave"${b.octave ? ' checked' : ''}> FIRST OF EACH GROUP AN OCTAVE UP</label></div>
    <div class="bread" id="bRead">${ro.html}</div>
    <div class="brow"><button data-act="build-write" class="hi" title="Replace this lane's steps with the grouping; its length becomes the total">[Write to lane]</button><button data-act="build-layer" title="Write a different grouping of the same length into the next empty lane, so the two layers cross">[Layer on next lane]</button><span class="sp"></span><span class="lab">EXAMPLES</span>${BX.map(([n, , tip], i) => `<button data-bex="${i}" title="${esc(tip)}">[${esc(n)}]</button>`).join('')}</div>
    <div class="help">3 = one hit at the start of a group of three · 3x = a hit on every unit · 3t = last unit split into a triplet · (3) = silent group · &gt;3 = a 16th late, &gt;&gt;3 an 8th late · | is a bar marker · A*2 repeats a motif in the sequence.</div>
  </div>`;
}
function writeBuild(l, b) {
  const r = E.buildGroups(b);
  if (r.err) { toast(r.err); return false; }
  l.build = Object.assign({}, b); l.mode = 'grid'; l.div = 4; l.spanSec = 0; l.len = r.len; l.groups = ''; l.chain = '';
  l.pattern.forEach((st, i) => { Object.assign(st, E.newStep()); delete st.nest; delete st.nudge; delete st.vel; delete st.pitch; delete st.span; if (i < r.len) Object.assign(st, r.steps[i]); });
  return true;
}
/** A different grouping of the same length, for layering: all threes if they fit, else all twos, else the groups reversed. */
function layerOf(b) {
  const r = E.buildGroups(b); if (r.err) return null;
  const units = r.len / (+b.unit === 1 ? 1 : 2), src = r.groups.map(g => g.n).join(' ');
  const tries = [units % 3 === 0 ? Array(units / 3).fill(3).join(' ') : '', units % 2 === 0 ? Array(units / 2).fill(2).join(' ') : '', r.groups.map(g => g.n).reverse().join(' ')];
  const A = tries.find(t => t && t !== src) || '';
  return A ? { A, B: '', C: '', seq: 'A', unit: b.unit, bars: b.bars, offset: 0, octave: false } : null;
}

function renderPane() {
  renderTabs();
  const l = S.lanes[S.sel], c = colorOf(l), con = concept(l);
  const head = `<div class="ptitle"><h2><span class="mk" style="--c:${c}"></span>${esc(l.name.toUpperCase())}</h2><span>${CONCEPT_NAME[con]} · ${rhythmLabel(l)}${(l.tempo !== 1 || l.tempoMap) ? ' · tempo ' + (l.tempoMap ? 'staircase' : E.ratioLabel(l.tempo)) : ''}</span></div>`;
  let h = '';
  if (S.tab === 'notes') {
    const pr = LIB[S.preset], tg = pr.tags;
    const chips = [...tg.set, ...tg.tech, ...tg.genre, ...tg.origin, LEVELS[tg.level - 1]].filter(Boolean).map(x => `<span class="tag">${esc(x)}</span>`).join('');
    const src = (pr.notes.src || []).map(([t, u]) => `<a href="${esc(u)}" target="_blank" rel="noopener">${esc(t)}</a>`).join(' · ');
    h = `<div class="notes"><div class="ptitle"><h2>${esc(pr.name)}</h2></div><div class="tags">${chips}</div><p>${esc(pr.notes.what)}</p>${pr.notes.numbers ? `<p><b>The numbers.</b> ${esc(pr.notes.numbers)}</p>` : ''}${pr.notes.listen ? `<p><b>Listen.</b> ${esc(pr.notes.listen)}</p>` : ''}${src ? `<p class="src"><b>Sources.</b> ${src}</p>` : ''}</div>`;
  } else if (S.tab === 'pattern') {
    const gs = E.groupStarts(l.groups || l.chain);
    const btns = Array.from({ length: l.len }, (_, i) => {
      const st = l.pattern[i], cov = E.isCovered(l, i), n = st.sub || 1, sp = st.span || 1;
      const badge = st.v && (n > 1 || sp > 1) ? `<span class="sub">${n}${sp > 1 ? ':' + sp : ''}${st.nest ? '*' : ''}</span>` : '';
      const nud = st.v && st.nudge ? `<span class="nud" style="left:${50 + st.nudge * 80}%"></span>` : '';
      const op = st.v && st.vel != null ? `;opacity:${Math.max(0.35, st.vel).toFixed(2)}` : '';
      return `<button data-step="${i}" class="${st.v ? 'v' + st.v : ''}${gs.has(i) ? ' g' : ''}${S.pick === i ? ' pick' : ''}${cov ? ' cov' : ''}" style="--c:${c}${op}" title="${cov ? 'Covered by a tuplet' : 'Step ' + (i + 1)}">${i + 1}${badge}${st.v && st.prob < 1 ? '<span class="sub" style="top:auto;bottom:1px">?</span>' : ''}${nud}</button>`;
    }).join('');
    h = head + `<div class="steps">${btns}</div>`;
    if (S.pick >= 0 && S.pick < l.len) {
      const st = l.pattern[S.pick], n = st.sub || 1, sp = st.span || 1;
      const pct = v => (v > 0 ? '+' : '') + Math.round(v * 100) + '%';
      h += `<div class="rows">${ctl(`Step ${S.pick + 1}`, `<select data-sk="v"><option value="0"${st.v === 0 ? ' selected' : ''}>Off</option><option value="1"${st.v === 1 ? ' selected' : ''}>On</option><option value="2"${st.v === 2 ? ' selected' : ''}>Accent</option></select>`)}
      ${ctl('Tuplet', `<select data-sk="sub">${Array.from({ length: 13 }, (_, i) => `<option value="${i + 1}"${n === i + 1 ? ' selected' : ''}>${i === 0 ? 'Single hit' : (i + 1) + ' hits'}</option>`).join('')}</select><span style="color:var(--mute)">across</span><select data-sk="span">${Array.from({ length: 8 }, (_, i) => `<option value="${i + 1}"${sp === i + 1 ? ' selected' : ''}>${i + 1} step${i ? 's' : ''}</option>`).join('')}</select>`, `${n} in the space of ${sp} step${sp > 1 ? 's' : ''}. A tuplet across several steps silences the steps it covers.`)}
      ${ctl('Nested split', `<input type="text" data-sk="nest" placeholder="${Array(n).fill(1).join(',')}" value="${st.nest ? st.nest.join(',') : ''}" style="width:150px"><span class="mono" style="color:var(--mute)">${n} part${n > 1 ? 's' : ''}</span>`, `Split each of the ${n} parts again, e.g. ${n === 3 ? '5,5,6 (The Black Page)' : Array(n).fill(2).join(',')}. One number per part, 1 to 9.`)}<div class="help" id="nestErr" style="color:#ff8a7a"></div>
      ${macHtml({ label: 'Nudge', attr: 'data-sk', outAttr: 'data-sout', key: 'nudge', min: -0.5, max: 0.5, step: 0.01, value: st.nudge || 0, def: 0, out: pct(st.nudge || 0), help: 'Early or late by a share of the step. Drawn shifted against its slot in the grid.' })}
      ${macHtml({ label: 'Velocity', attr: 'data-sk', outAttr: 'data-sout', key: 'vel', min: 0.1, max: 1, step: 0.01, value: velOf(st), def: st.v === 2 ? 1 : 0.72, out: Math.round(velOf(st) * 100) + '%', help: 'Low values make ghost notes. Drawn as the size of the circle.' })}
      ${macHtml({ label: 'Pitch', attr: 'data-sk', outAttr: 'data-sout', key: 'pitch', min: -24, max: 24, step: 1, value: st.pitch || 0, def: 0, out: (st.pitch > 0 ? '+' : '') + (st.pitch || 0) + ' st', help: 'Added to the lane\'s tune for this step only.' })}
      ${macHtml({ label: 'Probability', attr: 'data-sk', outAttr: 'data-sout', key: 'prob', min: 0.05, max: 1, step: 0.05, value: st.prob, def: 1, out: Math.round(st.prob * 100) + '%', help: 'Seeded, so the same bar always plays the same way. Faint circles have a chance below 100%.' })}</div>`;
    } else h += `<div class="help" style="color:var(--mute)">Right-click a step for tuplets, nesting, nudge, velocity, pitch and probability.</div>`;
    h += `<div class="line" style="margin-top:18px;display:flex;gap:4px 14px;flex-wrap:wrap"><button data-act="clear" title="Remove every hit from this lane">[Clear lane]</button><button data-act="fill" title="Turn on every step">[Every step]</button><button data-act="shift-l" title="Move the pattern one step earlier">[Shift ←]</button><button data-act="shift-r" title="Move the pattern one step later">[Shift →]</button></div>`;
  } else if (S.tab === 'rhythm') {
    h = head + builderHtml(l) + `<div class="rows">
      ${ctl('Mode', sel('mode', [['grid', 'Grid: steps of a beat'], ['span', 'Span: steps across a time span']]), 'Span mode makes polyrhythms: 3 steps in the space of 4 beats is 3 against 4.')}
      ${l.mode === 'grid' ? ctl('Steps per beat', sel('div', [[1, '1 (quarters)'], [2, '2 (8ths)'], [3, '3 (8th triplets)'], [4, '4 (16ths)'], [5, '5 (quintuplets)'], [6, '6 (16th triplets)'], [7, '7 (septuplets)'], [8, '8 (32nds)']])) : ctl('Span in beats', num('spanBeats', 0.25, 64, 0.25), `${l.len} steps share ${l.spanBeats} beats: ratio ${l.len}:${+l.spanBeats.toFixed(3)} against quarter notes.`)}
      ${ctl('Additive grouping', txt('groups', '3+2+3') + `<button data-act="groups-len">[Set length]</button>`, 'Accents the first step of each group (Ligeti, Balkan aksak, Carnatic tāla).')}
      ${l.len === 12 && l.mode === 'span' ? ctl('12 ↔ 16 pulse morph', `<label><input type="checkbox" data-k="morph.on"${l.morph.on ? ' checked' : ''}> On</label>`) + mac('Morph amount', 'morph.amt', 0, 1, 0.01, FMT['morph.amt'], '0% is 12/8, 100% is the same strokes mapped to 4/4 (son clave 12/8 → 4/4). The in-between values are real "between" feels.') : ctl('12 ↔ 16 pulse morph', '<span style="color:var(--mute)">Needs a 12-step lane in Span mode</span>')}
      ${mac('Swing', 'swing', 0, 0.6, 0.01, FMT.swing, 'Delays every second step (grid mode).')}
      ${mac('Micro-offset', 'msOffset', -60, 60, 1, FMT.msOffset, 'Moves the whole lane early or late by fixed milliseconds (J Dilla).')}
    </div>`;
  } else if (S.tab === 'meter') {
    h = head + `<div class="rows">
      ${ctl('Length in steps', num('len', 1, 128, 1), 'Lanes of different lengths drift apart and realign after the least common multiple.')}
      ${ctl('Meter chain', txt('chain', '9+8+7') + `<button data-act="chain-len">[Apply]</button>`, 'Bar lengths played in a row (Tool "Lateralus"). Sets the length to the total and accents each bar.')}
      ${ctl('Reset policy', sel('reset.policy', [['free', 'Free: run to the LCM'], ['truncate', 'Truncate at phrase end'], ['cadence', 'Cadence-fix the last cycle']]) + num('reset.frameBars', 1, 64, 1) + '<span style="color:var(--mute)">bar phrase</span>', 'Meshuggah: Truncate cuts the cell at the phrase line; Cadence-fix plays the pattern\'s ending so it lands on beat 1.')}
      ${ctl('Rotate on wrap', num('rotate.amt', -16, 16, 1) + '<span style="color:var(--mute)">steps every</span>' + num('rotate.every', 1, 64, 1) + '<span style="color:var(--mute)">cycles</span>', 'Reich "Clapping Music": shift by 1 every 8 cycles.')}
      ${ctl('Coincidence lane', `<label style="display:flex;gap:6px;align-items:center;color:var(--ink)"><input type="checkbox" data-k="coincidence"${l.coincidence ? ' checked' : ''}> Fire only when lanes of different lengths start together</label>`, 'Turns this pad into a realignment bell; its own pattern is ignored.')}
    </div>`;
  } else if (S.tab === 'tempo') {
    const ratios = [[1, '1:1'], [3 / 2, '3:2'], [2 / 3, '2:3'], [4 / 3, '4:3'], [3 / 4, '3:4'], [5 / 4, '5:4'], [1.005, '201:200'], [17 / 20, '17:20'], [Math.SQRT2 / 2, '√2:2'], [Math.E / Math.PI, 'e:π']];
    h = head + `<div class="rows">
      ${ctl('Tempo ratio to the host', num('tempo', 0.05, 8, 0.0001) + `<span class="mono" style="color:var(--mute)">${E.ratioLabel(l.tempo)}</span>`, 'The lane runs at this multiple of the DAW tempo and drifts against the other lanes.')}
      ${ctl('Quick ratios', `<div class="chips">${ratios.map(([v, n]) => `<button data-ratio="${v}" class="${Math.abs(l.tempo - v) < 1e-9 ? 'on' : ''}" title="Run this lane at ${n} of the host tempo">[${n}]</button>`).join('')}</div>`, 'Irrational ratios (√2:2, e:π) never realign on their own: use the convergence flag.')}
      ${ctl('Pivot modulation', `<div class="chips"><button data-pivot="1.5" title="Multiply this lane's tempo: Triplet 8th → 8th (×3/2)">[Triplet 8th → 8th (×3/2)]</button><button data-pivot="0.6666666666666666" title="Multiply this lane's tempo: 8th → triplet 8th (×2/3)">[8th → triplet 8th (×2/3)]</button><button data-pivot="1.3333333333333333" title="Multiply this lane's tempo: Dotted 8th → quarter (×4/3)">[Dotted 8th → quarter (×4/3)]</button><button data-pivot="0.75" title="Multiply this lane's tempo: Quarter → dotted 8th (×3/4)">[Quarter → dotted 8th (×3/4)]</button><button data-pivot="1.25" title="Multiply this lane's tempo: Quintuplet 16th → 16th (×5/4)">[Quintuplet 16th → 16th (×5/4)]</button></div>`, 'Elliott Carter: a note value before the change becomes the new pulse.')}
      ${ctl('Phase twin', `<button data-act="twin">[Make a twin at +0.5%]</button>`, 'Copies this lane to the first empty pad, 0.5% faster and panned opposite (Reich, "It\'s Gonna Rain").')}
      ${ctl('Length in seconds', num('spanSec', 0, 120, 0.001) + '<span style="color:var(--mute)">s (0 = off)</span>', 'Eno-style loops whose length ignores bars entirely.')}
      ${l.tempoMap ? ctl('Tempo staircase', `<span class="mono">${l.tempoMap.map(s => 'bar ' + (s.bar + 1) + ' ×' + s.m).join(' · ')}</span><button data-act="nostair">[Remove]</button>`) : ctl('Tempo staircase', `<button data-act="stair">[Add Ives staircase]</button>`, 'Steps the tempo up every 4 bars: ×1, 1.25, 1.5, 1.875, 2.25, 2.75.')}
    </div>`;
  } else if (S.tab === 'sound') {
    h = head + `<div class="rows">
      ${ctl('Sound', `<span style="color:var(--ink2)">${esc((sounds[l.sound] || sounds[0]).name)}${S.kit[S.sel].locked ? ' · kept across presets' : ''}</span>`, 'Change it with ‹ › on the lane, or pick and load samples in the Kit panel.')}
    ${ctl('Name', txt('name', 'Lane name'))}
      ${mac('Level', 'level', 0, 1, 0.01, FMT.level)}
      ${mac('Pan', 'pan', -1, 1, 0.01, FMT.pan)}
      ${mac('Tune', 'tune', -24, 24, 0.01, FMT.tune)}
      ${mac('Decay', 'decay', 0.03, 1, 0.01, FMT.decay)}
      ${mac('Low-pass filter', 'cutoff', 0, 1, 0.01, FMT.cutoff)}
    </div>`;
  } else if (S.tab === 'kit') {
    h = `<div class="ptitle"><h2>KIT</h2><span>Lanes always run kick, snare, rim, clap, hat, low perc, high perc, bell. A sound you pick or load here stays in its lane when you change preset.</span><span class="sp"></span><button id="unlockAll" title="Let every preset choose its own sounds again">[Release all lanes]</button></div>
      <div id="drop" tabindex="0" role="button" title="Drop one sample on a lane, or up to 8 at once to fill lanes in filename order"><b>[+] Drop samples</b> · one file, or up to 8 at once to fill lanes in filename order · WAV, AIFF, FLAC, MP3 or OGG, first 30 s · or click to choose files for the selected lane (${esc(l.name)})</div>
      <div class="krows" id="krows"></div>`;
  }
  $('pane').innerHTML = h;
  if (S.tab === 'kit') renderKit();
  $('pane').querySelectorAll('input[type=range]').forEach(paintRange);
}
/** Fill a slider's thin bar with the accent: from the left, or from the centre for bipolar ranges such as pan. */
function paintRange(el) {
  const lo = +el.min, hi = +el.max, v = +el.value, p = (v - lo) / (hi - lo) * 100;
  const c = lo < 0 && hi > 0 ? (0 - lo) / (hi - lo) * 100 : 0;
  el.style.setProperty('--a', Math.min(c, p) + '%'); el.style.setProperty('--b', Math.max(c, p) + '%');
}
const STRUCT = new Set(['mode', 'morph.on', 'len', 'reset.policy', 'sound', 'coincidence', 'div']);
function onCtl(e) {
  const t = e.target, l = S.lanes[S.sel];
  if (t.dataset.bk) {
    const k = t.dataset.bk, b = laneBuild(l);
    b[k] = t.type === 'checkbox' ? t.checked : (k === 'unit' || k === 'bars' || k === 'offset') ? Math.round(+t.value || 0) : t.value;
    if (k === 'bars') b.bars = Math.max(1, Math.min(8, b.bars || 1));
    l.build = b; save();
    const el = $('bRead'); if (el) el.innerHTML = buildReadout(b).html;
    return;
  }
  if (t.dataset.k) {
    const k = t.dataset.k; let v;
    if (t.type === 'checkbox') v = t.checked; else if (t.type === 'text' || k === 'mode' || k === 'reset.policy') v = t.value; else v = +t.value;
    if (typeof v === 'number' && !isFinite(v)) return;
    if (k === 'len') v = Math.max(1, Math.min(128, Math.round(v)));
    if (k === 'tempo') v = Math.max(0.05, Math.min(8, v));
    if (k === 'spanBeats' && v <= 0) return;
    if (k === 'reset.frameBars' || k === 'rotate.every') v = Math.max(1, Math.round(v));
    const isRange = t.type === 'range';
    if (isRange !== (e.type === 'input')) return; // ranges update live; everything else on change
    edit(() => set(l, k, v), { panel: !isRange || STRUCT.has(k) });
    const out = document.querySelector(`[data-out="${k}"]`); if (out) out.textContent = FMT[k] ? FMT[k](v) : v;
  } else if (t.dataset.sk) {
    const k = t.dataset.sk, st = l.pattern[S.pick];
    const live = ['prob', 'nudge', 'vel', 'pitch'];
    if (k === 'nest') {
      if (e.type !== 'change') return;
      const txt = t.value.trim(), n = st.sub || 1;
      if (!txt) { edit(() => { delete st.nest; }); return; }
      const arr = txt.split(/[^0-9]+/).filter(Boolean).map(Number);
      if (arr.length !== n || arr.some(x => x < 1 || x > 9)) { $('nestErr').textContent = `Enter ${n} number${n > 1 ? 's' : ''} from 1 to 9, one per part.`; return; }
      edit(() => { st.nest = arr; if (!st.v) st.v = 1; });
      return;
    }
    const v = +t.value;
    if (live.includes(k) !== (e.type === 'input')) return;
    edit(() => {
      st[k] = v;
      if (k === 'sub' && st.nest && st.nest.length !== v) delete st.nest;
      if ((k === 'sub' || k === 'span') && !st.v && (v > 1)) st.v = 1;
    }, { panel: !live.includes(k) });
    const out = document.querySelector(`[data-sout="${k}"]`);
    if (out) out.textContent = k === 'prob' || k === 'vel' ? Math.round(v * 100) + '%' : k === 'nudge' ? (v > 0 ? '+' : '') + Math.round(v * 100) + '%' : (v > 0 ? '+' : '') + v + ' st';
  }
}
$('pane').addEventListener('input', e => { if (e.target.type === 'range') paintRange(e.target); onCtl(e); });
$('pane').addEventListener('dblclick', e => {
  const r = e.target.closest('input[type=range][data-def]'); if (!r) return;
  r.value = r.dataset.def; paintRange(r);
  r.dispatchEvent(new Event('input', { bubbles: true })); r.dispatchEvent(new Event('change', { bubbles: true }));
});
$('pane').addEventListener('change', e => {
  if (e.target.dataset.k === 'sound') lockSlot(S.sel, +e.target.value);
  onCtl(e);
});
$('pane').addEventListener('contextmenu', e => { const b = e.target.closest('[data-step]'); if (b) { e.preventDefault(); S.pick = +b.dataset.step; renderPane(); } });
$('pane').addEventListener('click', e => {
  const l = S.lanes[S.sel];
  const st = e.target.closest('[data-step]'); if (st) { const i = +st.dataset.step; if (e.altKey) { S.pick = i; renderPane(); return; } S.pick = i; toggleStep(S.sel, i, e.shiftKey); return; }
  const r = e.target.closest('[data-ratio]'); if (r) { edit(() => { l.tempo = +r.dataset.ratio; l.tempoMap = null; }); return; }
  const pv = e.target.closest('[data-pivot]'); if (pv) { edit(() => { l.tempo = Math.max(0.05, Math.min(8, l.tempo * +pv.dataset.pivot)); }); return; }
  const bx = e.target.closest('[data-bex]');
  if (bx) { const [n, ex] = BX[+bx.dataset.bex]; l.build = Object.assign({}, BUILD_DEF, ex); save(); renderPane(); toast(`Example "${n}" loaded into the builder. [Write to lane] to hear it.`); return; }
  const a = e.target.closest('[data-act]'); if (!a) return;
  const act = a.dataset.act;
  if (act === 'clear') edit(() => l.pattern.forEach(s => { s.v = 0; s.sub = 1; s.prob = 1; }));
  else if (act === 'fill') edit(() => { for (let i = 0; i < l.len; i++) if (!l.pattern[i].v) l.pattern[i].v = 1; });
  else if (act === 'shift-l' || act === 'shift-r') edit(() => { const seg = l.pattern.slice(0, l.len); const k = act === 'shift-l' ? 1 : l.len - 1; const r2 = seg.slice(k).concat(seg.slice(0, k)); r2.forEach((s, i) => { l.pattern[i] = s; }); });
  else if (act === 'groups-len') { const g = E.parseGroups(l.groups); if (g.length) edit(() => { l.len = Math.min(128, g.reduce((x, y) => x + y, 0)); }); }
  else if (act === 'chain-len') { const g = E.parseGroups(l.chain); if (g.length) edit(() => { l.len = Math.min(128, g.reduce((x, y) => x + y, 0)); l.groups = ''; let acc = 0; for (const n of g) { if (acc < 128) l.pattern[acc].v = Math.max(l.pattern[acc].v, 2); acc += n; } }); }
  else if (act === 'build-write') { const b = laneBuild(l); if (E.buildGroups(b).err) { toast(E.buildGroups(b).err); return; } edit(() => writeBuild(l, b)); toast(`${l.name}: grouping written, ${l.len} sixteenths long.`); }
  else if (act === 'build-layer') {
    const b2 = layerOf(laneBuild(l)); if (!b2) { toast('Write a grouping in motif A first'); return; }
    const j = S.lanes.findIndex((x, i) => i > S.sel && !E.laneHasHits(x) && !x.coincidence);
    const k = j >= 0 ? j : S.lanes.findIndex((x, i) => i !== S.sel && !E.laneHasHits(x) && !x.coincidence);
    if (k < 0) { toast('No empty lane left to layer on'); return; }
    edit(() => { writeBuild(S.lanes[k], b2); S.lanes[k].mute = false; });
    toast(`Layered ${b2.A} on ${S.lanes[k].name} against ${(laneBuild(l).A || '').trim()}.`);
  }
  else if (act === 'twin') {
    const j = S.lanes.findIndex((x, i) => i !== S.sel && !E.laneHasHits(x) && !x.coincidence);
    if (j < 0) { toast('No empty pad left for the twin'); return; }
    edit(() => { const tw = JSON.parse(JSON.stringify(l)); tw.name = l.name + ' twin'; tw.tempo = l.tempo * 1.005; tw.pan = l.pan ? -l.pan : 0.9; if (!l.pan) l.pan = -0.9; tw.mute = tw.solo = false; S.lanes[j] = tw; });
  }
  else if (act === 'stair') edit(() => { l.tempoMap = [{ bar: 0, m: 1 }, { bar: 4, m: 1.25 }, { bar: 8, m: 1.5 }, { bar: 12, m: 1.875 }, { bar: 16, m: 2.25 }, { bar: 20, m: 2.75 }]; });
  else if (act === 'nostair') edit(() => { l.tempoMap = null; });
  else if (act === 'file') $('file').click();
  else if (act === 'unlock-all') { S.kit.forEach(k => { k.locked = false; }); save(); renderLanes(); renderPane(); toast('All lanes released: presets choose their own sounds again.'); }
});

// ---------- header controls ----------
// ---------- preset browser ----------
const B = { group: 'all', sub: '', q: '', lv: new Set() };
// Ways to browse. Start here, All and User are flat lists; the others pick a value in the left column.
const GROUPS = [['all', 'All'], ['start', 'Start here'], ['set', 'Collections'], ['tech', 'Technique'], ['genre', 'Genre'], ['origin', 'Origin'], ['user', 'User']];
const FLAT = new Set(['start', 'all', 'user']);
const GTIP = { start: 'Eight short presets, one per idea, in the order to learn them', set: 'Hand-picked sets: Tool\'s twos and threes, 16-bar resolutions, artist studies and more', tech: 'By the timing idea a preset shows', genre: 'By musical style', origin: 'By where the rhythm comes from', all: 'Every factory preset', user: 'Presets you have written or copied, and the empty Init patch' };
const tagOf = (p, g, v) => (p.tags[g] || []).includes(v);
const lvOk = p => !B.lv.size || B.lv.has(p.tags.level);
const firstLine = p => { const w = (p.notes && p.notes.what) || ''; const m = /^(.+?[.!?])(\s|$)/.exec(w); return (m ? m[1] : w).slice(0, 150); };
function browserList() {
  const factory = LIB.filter(p => !p.user && !p.init);
  if (B.q) {
    const q = B.q.toLowerCase();
    return factory.filter(p => lvOk(p) && (p.name + ' ' + [...p.tags.set, ...p.tags.tech, ...p.tags.genre, ...p.tags.origin, LEVELS[p.tags.level - 1], firstLine(p)].join(' ')).toLowerCase().includes(q));
  }
  if (B.group === 'user') return LIB.filter(p => p.user || p.init);
  if (B.group === 'start') return factory.filter(p => tagOf(p, 'set', 'Start here')).sort((x, y) => x.startOrder - y.startOrder);
  if (B.group === 'all') return factory.filter(lvOk);
  return factory.filter(p => lvOk(p) && tagOf(p, B.group, B.sub));
}
function subsOf(g) { return (CATS[g] || []).filter(v => v !== 'Start here').map(v => [v, LIB.filter(p => !p.user && lvOk(p) && tagOf(p, g, v)).length]).filter(([, n]) => n); }
function renderBrowser() {
  const flat = FLAT.has(B.group) || !!B.q;
  if (!flat && !subsOf(B.group).some(([v]) => v === B.sub)) B.sub = (subsOf(B.group)[0] || [''])[0];
  const list = browserList();
  const dots = lv => '●'.repeat(lv) + '○'.repeat(4 - lv);
  $('pbG').innerHTML = GROUPS.map(([k, n]) => `<button data-g="${k}" class="${B.group === k && !B.q ? 'on' : ''}" aria-pressed="${B.group === k && !B.q}" title="${GTIP[k]}">[${n}]</button>`).join('');
  $('pbLv').innerHTML = `<span class="lab">LEVEL</span>` + LEVELS.map((n, i) => `<button data-lv="${i + 1}" class="${B.lv.has(i + 1) ? 'on' : ''}" aria-pressed="${B.lv.has(i + 1)}" title="Show only ${n.toLowerCase()} presets (pick several, or none for all)"><i>${dots(i + 1)}</i> ${n}</button>`).join('');
  $('pbLv').hidden = B.group === 'start' || B.group === 'user';
  $('pb').classList.toggle('flat', flat);
  $('pbS').innerHTML = flat ? '' : subsOf(B.group).map(([v, n]) => `<button data-s="${esc(v)}" class="${B.sub === v ? 'on' : ''}">${esc(v)}<span>${n}</span></button>`).join('');
  const heading = B.q ? `${list.length} result${list.length === 1 ? '' : 's'} for "${esc(B.q)}"` : B.group === 'start' ? 'New here? Play these in order: each adds one idea.' : B.group === 'user' ? 'Your presets. Factory presets are read-only; Copy one to change it.' : B.group === 'all' ? `${list.length} presets` : `${esc(B.sub)} · ${list.length}`;
  let rows;
  if (B.group === 'user' && !B.q) {
    const when = t => t ? new Date(t).toLocaleDateString(undefined, { month: 'short', day: 'numeric' }) : '';
    rows = list.map(p => `<div class="urow"><button data-p="${p.id}" class="${p.id === S.preset ? 'on' : ''}"><b>${esc(p.name)}</b><span>${p.init ? 'Empty starting point · read-only' : esc((p.from ? 'Copied from ' + p.from + ' · ' : 'Saved ') + when(p.created))}</span></button>${p.user ? `<button class="udel" data-del="${p.id}" aria-label="Delete ${esc(p.name)}" title="Delete">✕</button>` : ''}</div>`).join('')
      + (list.length < 2 ? '<div class="pbh">No presets of your own yet. Change any preset and press [Write], or press [Copy] to make an editable copy.</div>' : '');
  } else rows = list.length ? list.map((p, k) => `<button data-p="${p.id}" class="${p.id === S.preset ? 'on' : ''}"><b>${B.group === 'start' && !B.q ? (k + 1) + '. ' : ''}${esc(p.name)}</b><span class="meta"><i title="${LEVELS[p.tags.level - 1]}">${dots(p.tags.level)}</i> ${esc(p.tags.tech.slice(0, 2).join(' · '))}${p.tags.genre[0] ? ' · ' + esc(p.tags.genre[0]) : ''}</span><span class="sum">${esc(firstLine(p))}</span></button>`).join('')
    : `<div class="pbh">No presets match${B.lv.size ? ' at this level. Clear the LEVEL filter to see more.' : '.'}</div>`;
  $('pbL').innerHTML = `<div class="pbhead">${heading}</div>` + rows;
}
function openBrowser() {
  const pr = LIB[S.preset];
  if (!B.q && !FLAT.has(B.group) && !tagOf(pr, B.group, B.sub)) { B.group = 'set'; B.sub = pr.tags.set[0] || CATS.set[1]; }
  if (B.group === 'start' && pr && !tagOf(pr, 'set', 'Start here') && !pr.user && !pr.init) { B.group = 'set'; B.sub = pr.tags.set[0] || CATS.set[1]; }
  $('pb').hidden = false; $('presetBtn').setAttribute('aria-expanded', 'true'); renderBrowser();
  const on = $('pbL').querySelector('.on'); if (on) on.scrollIntoView({ block: 'nearest' });
  $('pbQ').focus();
}
function closeBrowser() { $('pb').hidden = true; $('presetBtn').setAttribute('aria-expanded', 'false'); }
$('presetBtn').onclick = () => ($('pb').hidden ? openBrowser() : closeBrowser());
$('pbClose').onclick = closeBrowser;
$('pbQ').addEventListener('input', e => { B.q = e.target.value.trim(); renderBrowser(); });
$('pbQ').addEventListener('keydown', e => { if (e.key === 'Enter') { const f = $('pbL').querySelector('[data-p]'); if (f) f.click(); } });
$('pb').addEventListener('click', e => {
  const g = e.target.closest('[data-g]'), sb = e.target.closest('[data-s]'), pr = e.target.closest('[data-p]'), lv = e.target.closest('[data-lv]');
  if (g) { B.group = g.dataset.g; B.q = ''; $('pbQ').value = ''; B.sub = FLAT.has(B.group) ? '' : (subsOf(B.group)[0] || [''])[0]; renderBrowser(); }
  else if (lv) { const n = +lv.dataset.lv; B.lv.has(n) ? B.lv.delete(n) : B.lv.add(n); renderBrowser(); }
  else if (sb) { B.sub = sb.dataset.s; renderBrowser(); }
  else if (e.target.closest('[data-del]')) askDelete(+e.target.closest('[data-del]').dataset.del);
  else if (pr) { loadPreset(+pr.dataset.p); renderBrowser(); }
});
document.addEventListener('keydown', e => { if (e.key === 'Escape' && !$('pb').hidden && $('modal').hidden) closeBrowser(); });

// ---------- confirm dialog (built into the page) ----------
let modalOk = null, modalFocus = null;
function openModal({ title, text, ok, danger, name }) {
  $('mTitle').textContent = title; $('mText').textContent = text; $('mOk').textContent = ok;
  $('mOk').classList.toggle('danger', !!danger);
  $('mNameWrap').hidden = name == null; if (name != null) $('mName').value = name;
  modalFocus = document.activeElement; $('modal').hidden = false;
  setTimeout(() => (name != null ? $('mName') : $('mCancel')).focus(), 0);
  if (name != null) $('mName').select();
  return new Promise(res => { modalOk = res; });
}
function closeModal(v) { $('modal').hidden = true; const r = modalOk; modalOk = null; if (modalFocus) modalFocus.focus(); if (r) r(v); }
$('mCancel').onclick = () => closeModal(null);
$('mOk').onclick = () => { const n = $('mNameWrap').hidden ? true : $('mName').value.trim(); if (n === '') { $('mName').focus(); return; } closeModal(n); };
$('modal').addEventListener('click', e => { if (e.target.id === 'modal') closeModal(null); });
$('modal').addEventListener('keydown', e => {
  if (e.key === 'Escape') { e.preventDefault(); e.stopPropagation(); closeModal(null); }
  else if (e.key === 'Enter' && e.target.tagName !== 'BUTTON') { e.preventDefault(); $('mOk').click(); }
  else if (e.key === 'Tab') { const f = [...$('modal').querySelectorAll('input:not([hidden]),button')].filter(x => x.offsetParent); const i = f.indexOf(document.activeElement); if (e.shiftKey && i <= 0) { e.preventDefault(); f[f.length - 1].focus(); } else if (!e.shiftKey && i === f.length - 1) { e.preventDefault(); f[0].focus(); } }
});

// ---------- write, copy, delete ----------
function saveAsNew(name, from) {
  const p = addUserPreset({ uid: 'u' + Date.now().toString(36), name: uniqueName(name), bpm: S.bpm, lanes: lanesForSave(), created: Date.now(), from });
  if (!writeUser()) { LIB.pop(); return; }
  S.preset = p.id; S.dirty = false; showName(); save(); renderPane();
  toast(`Saved "${p.name}" to User.`);
}
async function doWrite() {
  const pr = LIB[S.preset];
  if (!pr.user) {
    const name = await openModal({ title: 'Factory presets are read-only', text: `"${pr.name}" can't be overwritten. Save your version as a new preset in User instead?`, ok: 'Save as new', name: pr.init ? 'My preset' : `${pr.name} (mine)` });
    if (name) saveAsNew(name, pr.init ? null : pr.name);
    return;
  }
  const name = await openModal({ title: `Overwrite "${pr.name}"?`, text: 'This replaces the saved version of your preset with what you hear now. It can\'t be undone.', ok: 'Write', name: pr.name });
  if (!name) return;
  const prev = { name: pr.name, bpm: pr.bpm, lanes: pr.lanes };
  pr.name = uniqueName(name, pr.id); pr.bpm = S.bpm; pr.lanes = lanesForSave();
  if (!writeUser()) { Object.assign(pr, prev); return; }
  S.dirty = false; showName(); save(); renderPane();
  toast(`Wrote "${pr.name}".`);
}
async function doCopy() {
  const pr = LIB[S.preset];
  const name = await openModal({ title: 'Copy to User', text: `Make an editable copy of "${pr.name}"${S.dirty ? ', including your unsaved changes' : ''}. The original stays as it is.`, ok: 'Copy', name: `${pr.name} copy` });
  if (name) saveAsNew(name, pr.init ? null : pr.name);
}
async function askDelete(id) {
  const pr = LIB[id]; if (!pr || !pr.user) return;
  const ok = await openModal({ title: `Delete "${pr.name}"?`, text: 'This removes your preset for good. Factory presets are not affected.', ok: 'Delete', danger: true });
  if (!ok) return;
  const wasCurrent = S.preset === id;
  LIB.splice(id, 1); LIB.forEach((p, i) => { p.id = i; });
  writeUser();
  if (wasCurrent) { S.preset = LIB.findIndex(p => p.init); S.dirty = true; showName(); save(); }
  else if (S.preset > id) S.preset--;
  renderBrowser(); toast(`Deleted "${pr.name}".`);
}
$('write').onclick = doWrite;
$('copy').onclick = doCopy;
/** ‹ › step through the list open in the browser; a list of one steps through every factory preset instead. */
function stepList() { const l = browserList(); return l.length > 1 && l.some(p => p.id === S.preset) ? l : LIB.filter(p => !p.user && !p.init); }
$('prev').onclick = () => { const l = stepList(), k = l.findIndex(p => p.id === S.preset); loadPreset(k >= 0 ? l[(k - 1 + l.length) % l.length].id : l[l.length - 1].id);  if (!$('pb').hidden) renderBrowser(); };
$('next').onclick = () => { const l = stepList(), k = l.findIndex(p => p.id === S.preset); loadPreset(k >= 0 ? l[(k + 1) % l.length].id : l[0].id);  if (!$('pb').hidden) renderBrowser(); };
$('play').onclick = play;
$('restart').onclick = () => seek(0);
$('bpm').addEventListener('change', e => setBpm(e.target.value));
$('vGrid').onclick = () => { S.view = 'grid'; $('vGrid').classList.add('on'); $('vCircle').classList.remove('on'); save(); };
$('vCircle').onclick = () => { S.view = 'circle'; $('vCircle').classList.add('on'); $('vGrid').classList.remove('on'); save(); };
$('win').addEventListener('change', e => { S.win = +e.target.value; save(); });
$('jump').onclick = () => {
  const now = nowBeat(); const f = fc || E.forecast(S.lanes, now, S.bpm, 10000);
  const target = f.full != null ? f.full : f.partial ? f.partial.b : null;
  if (target == null) { toast('Nothing to jump to: no realignment within 10,000 bars'); return; }
  seek(target - 4);
};
$('cvGo').onclick = () => {
  const bar = Math.max(1, Math.round(+$('cvBar').value || 1));
  edit(() => E.converge(S.lanes, bar, S.bpm), { panel: false });
};
$('cvClear').onclick = () => edit(() => S.lanes.forEach(l => { l.offsetBeats = 0; }), { panel: false });
document.addEventListener('keydown', e => {
  const tag = (e.target.tagName || '').toLowerCase();
  if ((e.ctrlKey || e.metaKey) && e.key === 'z' && tag !== 'input') { e.preventDefault(); const s = undo.pop(); if (s) { const o = JSON.parse(s); S.lanes = o.lanes; S.bpm = o.bpm; $('bpm').value = S.bpm; S.ver++; evCache.clear(); forecastDirty = true; save(); renderLanes(); renderPane(); } return; }
  if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 's') { e.preventDefault(); if ($('modal').hidden) doWrite(); return; }
  if (!$('modal').hidden) return;
  if (tag === 'input' || tag === 'select' || tag === 'textarea') return;
  if (e.code === 'Space') { e.preventDefault(); play(); }
  else if (e.key === 'ArrowLeft' && !e.altKey && !e.metaKey && !e.ctrlKey) { e.preventDefault(); $('prev').click(); }
  else if (e.key === 'ArrowRight' && !e.altKey && !e.metaKey && !e.ctrlKey) { e.preventDefault(); $('next').click(); }
});

// ---------- kit section ----------
$('file').addEventListener('change', e => { if (e.target.files.length) loadSamples([...e.target.files], e.target.files.length > 1 ? 0 : S.sel); e.target.value = ''; });
$('pane').addEventListener('click', e => {
  if (e.target.closest('#drop')) { $('file').click(); return; }
  if (e.target.closest('#unlockAll')) { S.kit.forEach(k => { k.locked = false; }); save(); renderLanes(); renderPane(); toast('All lanes released: presets choose their own sounds again.'); return; }
  const b = e.target.closest('[data-klock]'); if (b) toggleKeep(+b.dataset.klock);
});
$('pane').addEventListener('keydown', e => { if (e.target.id === 'drop' && (e.key === 'Enter' || e.key === ' ')) { e.preventDefault(); $('file').click(); } });
$('pane').addEventListener('change', e => {
  const k = e.target.closest('[data-ksnd]'); if (!k) return;
  const i = +k.dataset.ksnd, v = +k.value;
  edit(() => { S.lanes[i].sound = v; lockSlot(i, v); });
  toast(`Lane ${i + 1}: ${sounds[v].name}, kept across presets.`);
});

// ---------- start ----------
const saved = load();
if (saved && saved.lanes && saved.lanes.length >= LANES) {
  S.lanes = saved.lanes.slice(0, LANES); S.preset = Math.max(0, LIB.findIndex(p => p.name === saved.presetName));
  if (Array.isArray(saved.kit)) saved.kit.slice(0, LANES).forEach((k, i) => { if (k && k.locked && k.sound < sounds.length) S.kit[i] = k; });
  S.lanes.forEach(l => { while (l.pattern.length < E.MAXLEN) l.pattern.push(E.newStep()); }); S.bpm = saved.bpm || 112; S.view = saved.view || 'grid'; S.win = saved.win || 2;
  S.lanes.forEach(l => { if (l.sound >= sounds.length) l.sound = 0; });
  $('bpm').value = S.bpm; S.dirty = !!saved.dirty; showName(); $('win').value = S.win;
  if (S.view === 'circle') $('vCircle').click();
  renderLanes(); renderPane();
} else loadPreset(0);
requestAnimationFrame(frame);
}
