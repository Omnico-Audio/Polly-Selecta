const E = require('../src/engine.js');
const assert = require('assert');
let n = 0;
function t(name, fn) { fn(); n++; console.log('ok', name); }
const bpm = 120;

function lane(opts) { return Object.assign(E.newLane(0), opts); }
function on(l, idxs, extra) { idxs.forEach(i => Object.assign(l.pattern[i], { v: 1 }, extra || {})); return l; }

t('16-step grid lane: 16 slots per bar, at 16th positions', () => {
  const l = lane({});
  const ev = E.laneEvents(l, 0, 4, bpm);
  assert.strictEqual(ev.length, 16);
  ev.forEach((e, i) => assert(Math.abs(e.b - i / 4) < 1e-9));
});

t('windows split anywhere give the same events (no doubles, no gaps)', () => {
  const l = lane({ len: 7, tempo: 1.37 });
  const whole = E.laneEvents(l, 0, 40, bpm).map(e => e.b);
  const parts = [];
  for (let b = 0; b < 40; b += 0.123) parts.push(...E.laneEvents(l, b, Math.min(40, b + 0.123), bpm).map(e => e.b));
  assert.strictEqual(parts.length, whole.length);
  parts.forEach((b, i) => assert(Math.abs(b - whole[i]) < 1e-9));
});

t('span mode: 3 steps over 4 beats (polyrhythm 3:4)', () => {
  const l = lane({ mode: 'span', len: 3, spanBeats: 4 });
  const ev = E.laneEvents(l, 0, 8, bpm);
  assert.deepStrictEqual(ev.map(e => +e.b.toFixed(6)), [0, 1.333333, 2.666667, 4, 5.333333, 6.666667]);
});

t('tuplets inside a step', () => {
  const l = on(lane({ len: 4 }), [0], { sub: 3 });
  const ev = E.laneEvents(l, 0, 1, bpm);
  assert.deepStrictEqual(ev.map(e => +e.b.toFixed(6)), [0, 0.083333, 0.166667, 0.25, 0.5, 0.75]);
});

t('rotate on wrap: Clapping Music shift every 8 cycles', () => {
  const l = lane({ len: 12, div: 3, rotate: { amt: 1, every: 8 } });
  const ev = E.laneEvents(l, 0, 4 * 9, bpm);
  const c8 = ev.find(e => e.c === 8 && e.s === 0);
  assert.strictEqual(c8.idx, 1);
  assert.strictEqual(ev.find(e => e.c === 7 && e.s === 0).idx, 0);
});

t('polymeter forecast: 16, 12, 7, 5 realign after LCM 1680 steps (420 beats)', () => {
  const lanes = [16, 12, 7, 5].map(L => on(lane({ len: L }), [0]));
  const f = E.forecast(lanes, 0, bpm);
  assert(Math.abs(f.full - 420) < 1e-6, f.full);
});

t('partial forecast finds the first pair', () => {
  const lanes = [16, 12, 7].map(L => on(lane({ len: L }), [0]));
  const f = E.forecast(lanes, 0.5, bpm);
  assert(Math.abs(f.full - 84) < 1e-6, f.full);
  assert(Math.abs(f.partial.b - 12) < 1e-6, JSON.stringify(f.partial));
});

t('truncate reset: 3-step cell restarts every 4-bar frame', () => {
  const l = on(lane({ len: 3, reset: { policy: 'truncate', frameBars: 4 } }), [0, 1]);
  const ev = E.laneEvents(l, 15, 17, bpm).filter(e => l.pattern[e.idx].v);
  // frame ends at 16: 64 steps -> last cycle 63 is s=0 (63 = 21*3), next frame restarts at 16
  const at16 = ev.find(e => Math.abs(e.b - 16) < 1e-9);
  assert(at16 && at16.s === 0 && at16.c === 0);
  assert(ev.some(e => Math.abs(e.b - 15.75) < 1e-9 && e.s === 0));
});

t('cadence-fix plays the pattern ending into the frame line', () => {
  const l = lane({ len: 3, reset: { policy: 'cadence', frameBars: 1 } });
  // 16 steps per bar, 3-step cycles: 5 full + 1 remaining step -> that step plays idx 2 (the ending)
  const ev = E.laneEvents(l, 0, 4, bpm);
  const last = ev[ev.length - 1];
  assert.strictEqual(last.s, 0); assert.strictEqual(last.idx, 2);
});

t('polytempo: ratio lane fwd/inv round-trip and staircase', () => {
  const l = lane({ tempoMap: [{ bar: 0, m: 1 }, { bar: 2, m: 1.5 }, { bar: 4, m: 2 }] });
  const ck = E.makeClock(l);
  for (const b of [0, 3, 8, 9.5, 17, 30]) assert(Math.abs(ck.inv(ck.fwd(b)) - b) < 1e-9);
  assert(Math.abs(ck.fwd(16) - (8 + 8 * 1.5)) < 1e-9);
});

t('convergence flag: irrational lanes all start together at bar 9', () => {
  const lanes = [1, Math.SQRT2 / 2, Math.E / Math.PI, 19 / 20].map(m => on(lane({ len: 16, tempo: m }), [0]));
  E.converge(lanes, 9, bpm);
  lanes.forEach(l => assert(E.isCycleStart(l, 32, bpm), 'lane not aligned'));
  const f = E.forecast(lanes, 0, bpm, 200);
  assert(Math.abs(f.full - 32) < 1e-6, f.full);
  const f2 = E.forecast(lanes, 33, bpm, 2000);
  assert.strictEqual(f2.full, null);
});

t('seconds lane: 23.5 s loop at 120 bpm = 47 beats', () => {
  const l = lane({ len: 8, spanSec: 23.5 });
  assert(Math.abs(E.cycleLen(l, 120) - 47) < 1e-9);
});

t('morph: 12/8 son clave maps to 4/4 son clave at amount 1', () => {
  const l = lane({ mode: 'span', len: 12, spanBeats: 4, morph: { on: true, amt: 1 } });
  const offs = E.stepOffsets(l, bpm);
  const clave12 = [0, 2, 4, 7, 9];
  assert.deepStrictEqual(clave12.map(s => +(offs[s] * 4).toFixed(6)), [0, 3, 6, 10, 12]);
  l.morph.amt = 0;
  assert(Math.abs(E.stepOffsets(l, bpm)[4] - 4 / 3) < 1e-9);
});

t('ratio labels', () => {
  assert.strictEqual(E.ratioLabel(1.5), '3:2');
  assert.strictEqual(E.ratioLabel(0.95), '19:20');
  assert.strictEqual(E.ratioLabel(Math.SQRT2 / 2), '√2:2');
  assert.strictEqual(E.ratioLabel(1.005), '201:200');
});

t('determinism: same window twice gives identical events', () => {
  const l = on(lane({ len: 5, tempo: 1.005, rotate: { amt: 2, every: 3 } }), [0, 2], { prob: 0.5 });
  const a = JSON.stringify(E.laneEvents(l, 100, 110, bpm));
  const b = JSON.stringify(E.laneEvents(l, 100, 110, bpm));
  assert.strictEqual(a, b);
});

console.log(n + ' tests passed');
t('rotation: Clapping Music forecast waits for all 12 shifts (96 bars)', () => {
  const a = on(lane({ len: 12, div: 3 }), [0, 1, 2, 4, 5, 7, 9, 10]);
  const b = on(lane({ len: 12, div: 3, rotate: { amt: 1, every: 8 } }), [0, 1, 2, 4, 5, 7, 9, 10]);
  const f = E.forecast([a, b], 0, 60);
  assert(Math.abs(f.full - 96 * 4) < 1e-6, f.full);
});
t('phase twin at +0.5% realigns after 200 bars', () => {
  const a = on(lane({ len: 8, div: 2 }), [0]);
  const b = on(lane({ len: 8, div: 2, tempo: 1.005 }), [0]);
  const f = E.forecast([a, b], 0, 100);
  assert(Math.abs(f.full - 800) < 1e-6, f.full);
});
console.log('extra tests passed');
t('nested tuplet: quarter-note triplet over 4 steps, middle part split in 5', () => {
  const l = lane({ len: 16 });
  Object.assign(l.pattern[0], { v: 2, sub: 3, span: 8, nest: [1, 5, 1] });
  l.pattern[4].v = 1; // covered by the span: must stay silent
  const ev = E.laneEvents(l, 0, 4, bpm).filter(e => l.pattern[e.idx].v && !e.covered);
  const bs = ev.map(e => +e.b.toFixed(4));
  // span 8 steps = 2 beats; parts at 0, 2/3, 4/3; middle part split in 5
  assert.deepStrictEqual(bs, [0, 0.6667, 0.8, 0.9333, 1.0667, 1.2, 1.3333]);
});
t('nudge moves a hit late or early by a fraction of a step', () => {
  const l = lane({ len: 4 });
  Object.assign(l.pattern[1], { v: 1, nudge: -0.5 });
  Object.assign(l.pattern[3], { v: 1, nudge: 0.25 });
  const ev = E.laneEvents(l, 0, 1, bpm).filter(e => l.pattern[e.idx].v);
  assert.deepStrictEqual(ev.map(e => +e.b.toFixed(4)), [0.125, 0.8125]);
  // windowing still exact with nudges
  const parts = []; for (let b = 0; b < 4; b += 0.07) parts.push(...E.laneEvents(l, b, Math.min(4, b + 0.07), bpm).filter(e => l.pattern[e.idx].v));
  assert.strictEqual(parts.length, 8);
});
t('128-step lane spans 8 bars', () => {
  const l = lane({ len: 128 });
  assert.strictEqual(E.cycleLen(l, bpm), 32);
  assert.strictEqual(E.laneEvents(l, 0, 32, bpm).length, 128);
});
t('group builder: twos and threes at 8th and 16th scale', () => {
  const r = E.buildGroups({ A: '3 2 2 2' });
  assert.strictEqual(r.len, 18);
  assert.strictEqual(r.steps.map(s => s.v === 2 ? 'X' : s.v ? 'x' : '.').join(''), 'X.....X...X...X...');
  assert.strictEqual(E.buildGroups({ A: '3 2', unit: 1 }).len, 5);
  assert.strictEqual(E.buildGroups({ A: '3x' }).steps.map(s => s.v).join(''), '201010');
  const t3 = E.buildGroups({ A: '3t' }); assert.strictEqual(t3.steps[4].sub, 3);
  assert.strictEqual(E.buildGroups({ A: '(3) 2' }).steps.filter(s => s.v).length, 1);
  assert.strictEqual(E.buildGroups({ A: '3', octave: true }).steps[0].pitch, 12);
});
t('group builder: delays, offsets, motifs and errors', () => {
  const d = E.buildGroups({ A: '>2 >>2' });
  assert.deepStrictEqual(d.steps.map((s, i) => s.v ? i : -1).filter(i => i >= 0), [1, 6]);
  assert.strictEqual(E.buildGroups({ A: '>>>2' }).steps[3].v, 2); // three 16ths late
  const o = E.buildGroups({ A: '2 2', offset: 2 });
  assert.deepStrictEqual(o.steps.map((s, i) => s.v ? i : -1).filter(i => i >= 0), [2, 6]);
  const m = E.buildGroups({ A: '3', B: '2', seq: 'A*2 B' });
  assert.strictEqual(m.len, 16); assert.deepStrictEqual(m.starts, [0, 6, 12]);
  assert.ok(E.buildGroups({ A: '3 q' }).err); assert.ok(E.buildGroups({ A: '3', seq: 'A D' }).err);
  assert.ok(E.buildGroups({ A: '', seq: 'A' }).err); assert.ok(E.buildGroups({ A: '3', seq: 'B' }).err);
  assert.ok(E.buildGroups({ A: '8', seq: 'A*9' }).err); // 144 sixteenths is over the 128 limit
  const w = E.buildGroups({ A: '>2' }); assert.strictEqual(w.steps[1].v, 2);
});
t('renotation: combining bars moves the bar line to a group line', () => {
  const rd = (A, n) => { const q = E.renotate(E.buildGroups({ A }), n); return [q.nominal, q.reads.join('+'), q.alt ? q.alt.join('+') : '']; };
  assert.deepStrictEqual(rd('2 3 2 2 3', 2), ['2 × 6/8', '5/8+7/8', '7/8+5/8']); // Schism
  assert.deepStrictEqual(rd('3 2 3 3 3x', 2), ['2 × 7/8', '8/8+6/8', '5/8+9/8']); // notated 5/8 + 9/8
  assert.deepStrictEqual(rd('3x 3x 3x 2 3x 2', 2), ['2 × 8/8', '9/8+7/8', '6/8+10/8']); // The Pot
  assert.deepStrictEqual(rd('3 3 2 2', 2), ['2 × 5/8', '6/8+4/8', '3/8+7/8']); // The Grudge: 6/8 + 2/4
  assert.deepStrictEqual(rd('3 3 3', 1), ['1 × 9/8', '9/8', '']);
  assert.strictEqual(E.renotate(E.buildGroups({ A: '3 2', unit: 1 }), 1).den, 16);
});
console.log('nested tests passed');
