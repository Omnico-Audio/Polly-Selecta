// Polly Selecta — timing engine. Plain JS, no DOM, no audio: testable in node.
// Every lane position is computed from the host song position (in beats), never accumulated.
(function (root) {
'use strict';

const EPS = 1e-6;
const MAXLEN = 128; // 8 bars of 16ths
const MORPH_MAP = [0, 2, 3]; // 12/8 pulse within a beat -> 16th within a beat (son clave mapping)

function mod(a, n) { return ((a % n) + n) % n; }

function parseGroups(str) {
  if (!str) return [];
  return String(str).split(/[^0-9]+/).map(Number).filter(n => n > 0);
}

function groupStarts(str) {
  const g = parseGroups(str);
  const set = new Set();
  let acc = 0;
  for (const n of g) { set.add(acc); acc += n; }
  return set;
}

function newStep() { return { v: 0, sub: 1, prob: 1 }; }

function newLane(i) {
  return {
    name: 'Pad ' + (i + 1), sound: i % 16, len: 16,
    pattern: Array.from({ length: MAXLEN }, newStep),
    mode: 'grid', div: 4, spanBeats: 4, spanSec: 0,
    tempo: 1, tempoMap: null, offsetBeats: 0, msOffset: 0, swing: 0,
    groups: '', chain: '', morph: { on: false, amt: 0 },
    rotate: { amt: 0, every: 1 }, reset: { policy: 'free', frameBars: 4 },
    coincidence: false,
    level: 0.8, pan: 0, tune: 0, decay: 1, cutoff: 1,
    mute: false, solo: false, concept: null,
  };
}

/** Lane beats per step. */
function stepDur(lane, bpm) {
  if (lane.spanSec > 0) return lane.spanSec * bpm / 60 / lane.len;
  if (lane.mode === 'span') return lane.spanBeats / lane.len;
  return 1 / lane.div;
}

function cycleLen(lane, bpm) { return stepDur(lane, bpm) * lane.len; }

/** Offsets (lane beats) of each step within one cycle: swing and the 12->16 morph bend them. */
function stepOffsets(lane, bpm) {
  const d = stepDur(lane, bpm), L = lane.len, C = d * L;
  const out = new Array(L);
  const morph = lane.morph && lane.morph.on && L === 12;
  for (let s = 0; s < L; s++) {
    let o = s * d;
    if (morph) {
      const a = lane.morph.amt;
      const pos16 = (1 - a) * (s * 16 / 12) + a * (4 * Math.floor(s / 3) + MORPH_MAP[s % 3]);
      o = pos16 / 16 * C;
    } else if (lane.swing && lane.mode === 'grid' && !(lane.spanSec > 0) && s % 2 === 1) {
      o += lane.swing * d;
    }
    out[s] = o;
  }
  return out;
}

/** Is this lane restarted at each phrase frame (Truncate or Cadence-fix)? */
function isFramed(lane) {
  return lane.reset && lane.reset.policy !== 'free' && lane.reset.frameBars > 0 && !lane.tempoMap;
}

/** Piecewise-linear map between song beats and lane beats (tempo ratio, staircase, offset). */
function makeClock(lane) {
  const segs = [];
  const map = (lane.tempoMap || []).slice().sort((a, b) => a.bar - b.bar);
  let b0 = 0, l0 = lane.offsetBeats || 0, m = lane.tempo || 1;
  if (map.length && map[0].bar <= 0) m = map[0].m;
  segs.push({ b0: -1e12, l0: l0 - 1e12 * m, m }); // extend backwards
  segs.push({ b0: 0, l0, m });
  for (const seg of map) {
    if (seg.bar <= 0) continue;
    const bs = seg.bar * 4;
    const prev = segs[segs.length - 1];
    const ls = prev.l0 + (bs - prev.b0) * prev.m;
    segs.push({ b0: bs, l0: ls, m: seg.m });
  }
  return {
    segs,
    fwd(b) { let k = segs.length - 1; while (k > 0 && segs[k].b0 > b) k--; const s = segs[k]; return s.l0 + (b - s.b0) * s.m; },
    inv(l) { let k = segs.length - 1; while (k > 0 && segs[k].l0 > l) k--; const s = segs[k]; return s.b0 + (l - s.l0) / s.m; },
    rate(b) { let k = segs.length - 1; while (k > 0 && segs[k].b0 > b) k--; return segs[k].m; },
  };
}

/** Pattern index played at cycle step s of cycle c (rotation, cadence-fix). */
function patternIndex(lane, s, c, cadenceShift) {
  const L = lane.len;
  let shift = 0;
  if (lane.rotate && lane.rotate.amt) shift = lane.rotate.amt * Math.floor(c / Math.max(1, lane.rotate.every));
  return mod(s + shift + (cadenceShift || 0), L);
}

/** Is this pattern step silenced because an earlier step's tuplet spans over it? */
function isCovered(lane, idx) {
  const L = lane.len;
  for (let k = 1; k < 8 && k < L; k++) {
    const p = lane.pattern[mod(idx - k, L)];
    if (p && p.v && (p.span || 1) > k) return true;
  }
  return false;
}

/** Hit offsets (lane beats) of one step: a tuplet of `sub` parts across `span` steps, each part optionally split again (`nest`). */
function stepHits(step, d) {
  const span = Math.max(1, step.span | 0 || 1), n = Math.max(1, step.sub | 0 || 1);
  const part = span * d / n, out = [];
  for (let j = 0; j < n; j++) {
    const m = step.nest && step.nest[j] ? Math.max(1, step.nest[j] | 0) : 1;
    for (let k = 0; k < m; k++) out.push({ o: j * part + k * part / m, part: j, sub: k });
  }
  out.forEach((h, i) => { h.j = i; h.n = out.length; });
  return out;
}

/**
 * Step events of a lane between song beats [b1, b2).
 * Each event: { b, s, idx, c, j, n, cycleStart } — j is the tuplet hit within the step (0..n-1).
 * Returns every step slot (hit or not); the caller checks the pattern.
 */
function laneEvents(lane, b1, b2, bpm, opts) {
  const withSubs = !opts || opts.subs !== false;
  const d = stepDur(lane, bpm), L = lane.len, C = d * L;
  const offs = stepOffsets(lane, bpm);
  const out = [];
  const gen = (l1, l2, inv, FL) => {
    const cA = Math.floor((l1 - 9 * d) / C), cB = Math.floor((l2 + d) / C);
    let cadenceCycle = -1, cadenceShift = 0;
    if (FL != null && lane.reset.policy === 'cadence') {
      const full = Math.floor(FL / C + EPS);
      const rem = FL - full * C;
      if (rem > EPS) {
        cadenceCycle = full;
        let R = 0; for (let s = 0; s < L; s++) if (offs[s] < rem - EPS) R++;
        cadenceShift = L - R; // play the ending of the pattern so it lands on the frame line
      }
    }
    const inWin = x => x >= l1 - 1e-9 && x < l2 - 1e-9 && (FL == null || x < FL - EPS);
    for (let c = cA; c <= cB; c++) {
      for (let s = 0; s < L; s++) {
        const lt = c * C + offs[s];
        if (FL != null && (lt < -EPS || lt >= FL - EPS)) continue;
        if (lt > l2 + d || lt < l1 - 9 * d) continue;
        const idx = patternIndex(lane, s, c, c === cadenceCycle ? cadenceShift : 0);
        const step = lane.pattern[idx];
        const cov = isCovered(lane, idx);
        if (!withSubs) { // one slot per step, at its grid position (for drawing)
          if (inWin(lt)) out.push({ b: inv(lt), lb: lt, s, idx, c, j: 0, n: 1, cycleStart: s === 0, covered: cov });
          continue;
        }
        const on = step && step.v && !cov;
        const hits = on ? stepHits(step, d) : [{ o: 0, j: 0, n: 1 }];
        const nud = on && step.nudge ? step.nudge * d : 0;
        for (const h of hits) {
          const ls = lt + nud + h.o;
          if (!inWin(ls)) continue;
          out.push({ b: inv(ls), lb: ls, s, idx, c, j: h.j, n: h.n, part: h.part, sub: h.sub, cycleStart: s === 0 && h.j === 0, covered: cov });
        }
      }
    }
  };
  if (isFramed(lane)) {
    const FB = lane.reset.frameBars * 4, m = lane.tempo || 1;
    for (let k = Math.floor(b1 / FB); k * FB < b2; k++) {
      const fs = k * FB;
      const lb1 = Math.max(b1, fs) - fs, lb2 = Math.min(b2, fs + FB) - fs;
      if (lb2 <= lb1) continue;
      gen(lb1 * m, lb2 * m, l => fs + l / m, FB * m);
    }
  } else {
    const ck = makeClock(lane);
    gen(ck.fwd(b1), ck.fwd(b2), ck.inv, null);
  }
  out.sort((a, b) => a.b - b.b);
  return out;
}

/** Deterministic 0..1 value for probability, so a project replays the same way. */
function hash01(a, b, c) {
  let h = 2166136261 ^ (a * 374761393) ^ (b * 668265263) ^ (c * 2246822519);
  h = Math.imul(h ^ (h >>> 13), 1274126177);
  h ^= h >>> 16;
  return (h >>> 0) / 4294967296;
}

function laneHasHits(lane) {
  for (let i = 0; i < lane.len; i++) if (lane.pattern[i].v) return true;
  return false;
}

function audibleLanes(lanes) {
  const solo = lanes.some(l => l.solo);
  return lanes.map((l, i) => ({ l, i })).filter(({ l }) => !l.coincidence && laneHasHits(l) && !l.mute && (!solo || l.solo));
}

/** Velocity of a hit: accent level, group/chain starts, tuplet curve. */
function hitVelocity(lane, ev) {
  const step = lane.pattern[ev.idx];
  let v = step.vel != null ? step.vel : (step.v === 2 ? 1 : 0.72);
  if (step.v === 2 && step.vel != null) v = Math.max(v, 0.9);
  const gs = groupStarts(lane.groups || lane.chain);
  if (gs.size && gs.has(ev.idx)) v = Math.min(1, v + 0.25);
  if (ev.n > 1) v *= 1 - 0.25 * (ev.j / ev.n);
  if (ev.sub) v *= 0.85;
  return v;
}

/** Cycles until a rotating lane's pattern is back where it started (1 for a lane that doesn't rotate). */
function superMult(lane) {
  if (!lane.rotate || !lane.rotate.amt || isFramed(lane)) return 1;
  const L = lane.len, a = mod(lane.rotate.amt, L);
  if (!a) return 1;
  return Math.max(1, lane.rotate.every) * L / gcd(a, L);
}

/** Is the lane exactly at a (super-)cycle start at song beat b? */
function isCycleStart(lane, b, bpm) {
  const C = cycleLen(lane, bpm) * superMult(lane);
  let l;
  if (isFramed(lane)) {
    const FB = lane.reset.frameBars * 4, m = lane.tempo || 1;
    const fs = Math.floor((b + EPS) / FB) * FB;
    l = (b - fs) * m;
  } else l = makeClock(lane).fwd(b);
  const f = l / C;
  return Math.abs(f - Math.round(f)) * C < 1e-6;
}

/** Song beats of a lane's cycle starts in [b1, b2). */
function cycleStarts(lane, b1, b2, bpm) {
  const C = cycleLen(lane, bpm) * superMult(lane), out = [];
  if (isFramed(lane)) {
    const FB = lane.reset.frameBars * 4, m = lane.tempo || 1;
    for (let k = Math.floor(b1 / FB); k * FB < b2; k++) {
      const fs = k * FB;
      for (let c = 0; c * C < FB * m - EPS; c++) {
        const b = fs + c * C / m;
        if (b >= b1 - 1e-9 && b < b2) out.push(b);
      }
    }
    return out;
  }
  const ck = makeClock(lane);
  const l1 = ck.fwd(b1), l2 = ck.fwd(b2);
  for (let c = Math.ceil(l1 / C - 1e-9); c * C < l2; c++) out.push(ck.inv(c * C));
  return out;
}

/** Song-beat period of a lane (ignoring tempo maps), used to pick the reference lane. */
function songPeriod(lane, bpm) {
  if (isFramed(lane)) return lane.reset.frameBars * 4;
  return cycleLen(lane, bpm) * superMult(lane) / (lane.tempo || 1);
}

/**
 * Realignment forecast from song beat `now`.
 * full: next beat where every audible lane starts a cycle together (null = not within horizon).
 * partial: next beat where two or more lanes start together, with their indices.
 */
function forecast(lanes, now, bpm, horizonBars) {
  const act = audibleLanes(lanes);
  const res = { lanes: act.map(a => a.i), full: null, partial: null, horizonBars: horizonBars || 10000 };
  if (act.length < 2) return res;
  const H = (horizonBars || 10000) * 4;
  // full: walk the lane with the longest period
  const ref = act.slice().sort((a, b) => songPeriod(b.l, bpm) - songPeriod(a.l, bpm))[0];
  const others = act.filter(a => a !== ref);
  const chunk = Math.max(64, songPeriod(ref.l, bpm) * 64);
  outer: for (let b1 = now + 1e-9; b1 < now + H; b1 += chunk) {
    const starts = cycleStarts(ref.l, b1, Math.min(b1 + chunk, now + H), bpm);
    for (const b of starts) {
      if (b <= now + 1e-9) continue;
      if (others.every(o => isCycleStart(o.l, b, bpm))) { res.full = b; break outer; }
    }
  }
  // partial: earliest coincidence of any two lanes within 64 bars
  const W = Math.min(H, 256);
  const locked = (a, b) => Math.abs(songPeriod(a.l, bpm) - songPeriod(b.l, bpm)) < 1e-9 && cycleStarts(a.l, now, now + songPeriod(a.l, bpm) + 1e-6, bpm).some(t => isCycleStart(b.l, t, bpm));
  const lk = new Map();
  for (const a of act) for (const b of act) if (a !== b && locked(a, b)) lk.set(a.i + ',' + b.i, true);
  const all = [];
  for (const a of act) for (const b of cycleStarts(a.l, now + 1e-9, now + W, bpm)) if (b > now + 1e-9) all.push({ b, i: a.i });
  all.sort((x, y) => x.b - y.b);
  for (let k = 0; k < all.length; k++) {
    const grp = [all[k]];
    while (k + 1 < all.length && Math.abs(all[k + 1].b - all[k].b) < 1e-6) grp.push(all[++k]);
    const ids = [...new Set(grp.map(g => g.i))];
    if (ids.length >= 2 && ids.some(x => ids.some(y => x !== y && !lk.has(x + ',' + y))) && (res.full == null || grp[0].b < res.full - 1e-6)) { res.partial = { b: grp[0].b, lanes: ids }; break; }
  }
  return res;
}

/** Set every lane's offset so all of them start a cycle exactly at bar `bar` (1-based bar numbers). */
function converge(lanes, bar, bpm, which) {
  const B = (bar - 1) * 4;
  lanes.forEach((lane, i) => {
    if (which && !which(lane, i)) return;
    if (isFramed(lane)) return;
    const C = cycleLen(lane, bpm);
    const ck = makeClock(lane);
    const r = mod(ck.fwd(B), C);
    let o = (lane.offsetBeats || 0) - r;
    o = mod(o, C);
    lane.offsetBeats = o;
  });
}

/** Lane concept from its settings: polytempo > polyrhythm > polymeter > base (plain bar-length grid). */
function conceptOf(lane, bpm) {
  if (lane.concept) return lane.concept;
  if ((lane.tempo || 1) !== 1 || lane.tempoMap || lane.spanSec > 0) return 'tempo';
  if (lane.mode === 'span' || (lane.morph && lane.morph.on) || lane.msOffset || lane.pattern.slice(0, lane.len).some(s => s.v && (s.sub > 1 || s.span > 1 || s.nudge))) return 'rhythm';
  const C = cycleLen(lane, bpm || 120);
  if ((lane.rotate && lane.rotate.amt) || lane.chain || lane.reset.policy !== 'free' || Math.abs(C / 4 - Math.round(C / 4)) > 1e-9 || C < 4 - 1e-9) return 'meter';
  return 'base';
}

/** Best rational approximation, for showing ratios like 3:2 or √2:2. */
function ratioLabel(x) {
  const named = [[Math.SQRT2 / 2, '√2:2'], [Math.E / Math.PI, 'e:π'], [Math.PI / Math.E, 'π:e'], [Math.SQRT2, '√2:1']];
  for (const [v, s] of named) if (Math.abs(x - v) < 1e-9) return s;
  let h1 = 1, h0 = 0, k1 = 0, k0 = 1, b = x;
  for (let i = 0; i < 12; i++) {
    const a = Math.floor(b);
    [h1, h0] = [a * h1 + h0, h1]; [k1, k0] = [a * k1 + k0, k1];
    if (Math.abs(x - h1 / k1) < 1e-9 || k1 > 200) break;
    b = 1 / (b - a);
  }
  if (Math.abs(x - h1 / k1) < 1e-9 && k1 <= 200) return h1 + ':' + k1;
  return '×' + x.toFixed(4);
}

function gcd(a, b) { while (b) [a, b] = [b, a % b]; return a; }
function lcm(a, b) { return a / gcd(a, b) * b; }

/**
 * Group builder: the Tool-style grammar of twos and threes, motifs and delays.
 * A motif is a list of groups, separated by spaces or '+'. Each group is a length in units (8ths or 16ths):
 *   3     one hit at the start of the group, accented
 *   3x    a hit on every unit of the group, the first accented
 *   3t    start hit, and the group's last unit split into a triplet
 *   (3)   a silent group (a gap that still takes up time)
 *   >3    the group's hits come a 16th late; >>3 an 8th late (delays never change the length)
 *   |     a bar marker, ignored
 * The sequence lists motifs in order, such as "A A B A"; "A*3" repeats. Empty means "A".
 * Everything is written at 16th resolution (div 4), so 8th units are two steps.
 * Returns { len, steps, starts, groups, err }: steps is an array of { v, pitch?, sub? } with len entries.
 */
function parseMotif(str, unit) {
  const out = [];
  for (const raw of String(str || '').replace(/\|/g, ' ').split(/[\s+,]+/).filter(Boolean)) {
    const m = /^(>*)(\()?(\d+)(\))?([xt]?)$/i.exec(raw);
    if (!m || (!!m[2] !== !!m[4]) || +m[3] < 1) return { err: `"${raw}" is not a group (try 3, 3x, 3t, (3) or >3)` };
    out.push({ n: +m[3], steps: +m[3] * unit, rest: !!m[2], fill: m[5].toLowerCase() === 'x', trip: m[5].toLowerCase() === 't', delay: m[1].length });
  }
  return { groups: out };
}
function buildGroups(b) {
  const unit = b && +b.unit === 1 ? 1 : 2, motifs = {};
  for (const k of ['A', 'B', 'C']) {
    const r = parseMotif(b && b[k], unit);
    if (r.err) return { err: `Motif ${k}: ${r.err}` };
    motifs[k] = r.groups;
  }
  const seqToks = String((b && b.seq) || 'A').trim().split(/\s+/).filter(Boolean);
  const groups = [];
  for (const t of seqToks) {
    const m = /^([ABC])(?:\*(\d+))?$/i.exec(t);
    if (!m) return { err: `Sequence: "${t}" should be A, B or C (A*2 repeats)` };
    const g = motifs[m[1].toUpperCase()];
    if (!g.length) return { err: `Sequence uses motif ${m[1].toUpperCase()}, which is empty` };
    for (let r = 0; r < Math.min(16, +(m[2] || 1)); r++) groups.push(...g);
  }
  const len = groups.reduce((a, g) => a + g.steps, 0);
  if (!len) return { err: 'Write some groups in motif A, such as 3 2 2 2' };
  if (len > MAXLEN) return { err: `That is ${len} sixteenths; a lane holds at most ${MAXLEN} (8 bars)` };
  const steps = Array.from({ length: len }, () => ({ v: 0 })), starts = [];
  const put = (pos, st) => { const p = mod(pos, len); steps[p] = Object.assign({}, steps[p], st, { v: Math.max(steps[p].v, st.v) }); };
  let at = 0;
  for (const g of groups) {
    starts.push(at);
    if (!g.rest) {
      const d = g.delay;
      const up = b && b.octave ? { pitch: 12 } : {};
      put(at + d, Object.assign({ v: 2 }, up));
      if (g.fill) for (let u = 1; u < g.n; u++) put(at + u * unit + d, { v: 1 });
      if (g.trip && g.n > 1) put(at + (g.n - 1) * unit + d, { v: 1, sub: 3 });
      if (g.trip && g.n === 1) steps[mod(at + d, len)].sub = 3;
    }
    at += g.steps;
  }
  const off = Math.round(+(b && b.offset) || 0);
  const rot = off ? steps.map((_, i) => steps[mod(i - off, len)]) : steps;
  return { len, steps: rot, starts: starts.map(s => mod(s + off, len)).sort((x, y) => x - y), groups, unit };
}
/**
 * How a grouping reads against bar lines when its total is written over `bars` equal bars
 * (Tool's "combine two bars, then divide"): each inner bar line moves to the nearest group line,
 * the earlier one on a tie. Returns e.g. { nominal: '2 × 6/8', reads: ['5/8', '7/8'] }.
 */
function renotate(res, bars) {
  if (!res || res.err) return null;
  const n = Math.max(1, Math.round(bars || 1)), len = res.len;
  const den = (len / n) % 2 === 0 && res.starts.every(s => s % 2 === 0) ? 8 : 16, per = den === 8 ? 2 : 1;
  const nominal = (len / n) % 1 === 0 ? `${n} × ${len / n / per}/${den}` : `${n} bars of ${+(len / n / per).toFixed(2)}/${den}`;
  // Each inner bar line moves to a group line: the nearest one (earlier on a tie), or for the other reading the
  // nearest group line on the opposite side. Notation follows the phrase, so both are shown.
  const pick = other => {
    const lines = [0];
    for (let k = 1; k < n; k++) {
      const target = k * len / n, prev = lines[lines.length - 1];
      const cands = res.starts.filter(s => s > prev && s < len);
      const before = cands.filter(s => s <= target).pop(), after = cands.find(s => s > target);
      let best = before == null ? after : after == null ? before : (target - before <= after - target ? before : after);
      if (other) best = best === before ? (after != null ? after : before) : (before != null ? before : after);
      if (best == null) break;
      lines.push(best);
    }
    lines.push(len);
    const out = [];
    for (let i = 1; i < lines.length; i++) out.push(`${(lines[i] - lines[i - 1]) / per}/${den}`);
    return out;
  };
  const reads = pick(false), alt = n > 1 ? pick(true) : null;
  return { nominal, reads, alt: alt && alt.join() !== reads.join() ? alt : null, den };
}

const api = { EPS, MAXLEN, isCovered, buildGroups, parseMotif, renotate, stepHits, mod, parseGroups, groupStarts, newStep, newLane, stepDur, cycleLen, stepOffsets, isFramed, makeClock,
  patternIndex, laneEvents, hash01, laneHasHits, audibleLanes, hitVelocity, isCycleStart, cycleStarts, songPeriod,
  forecast, converge, superMult, conceptOf, ratioLabel, gcd, lcm };
if (typeof module !== 'undefined' && module.exports) module.exports = api; else root.PolyEngine = api;
})(typeof window !== 'undefined' ? window : globalThis);
