// Records what the prototype's engine plays, for tests/EngineGolden.cpp. Run after an intended change to the engine or presets.
const fs = require('fs'), path = require('path'), src = path.join(__dirname, '../prototype/src/');
const E = require(src + 'engine.js'), P = require(src + 'presets.js'), K = require(src + 'kit.js'), LIB = require(src + 'library.js').library();
const out = [], r = x => Math.round(x * 1e6);
LIB.forEach((p, i) => {
  const lanes = P.build(p, E, K.SOUNDS.map(s => s.name)); if (p.converge) E.converge(lanes, p.converge, p.bpm);
  out.push(`P ${i} ${p.name}`);
  lanes.forEach((l, li) => {
    for (const [a, b] of [[0, 8], [61.3, 65.1], [1000, 1003]]) {
      const ev = E.laneEvents(l, a, b, p.bpm).filter(e => l.pattern[e.idx].v && !e.covered);
      if (ev.length) out.push(`E ${li} ${a} ${b} ` + ev.map(e => `${r(e.b)}:${e.idx}:${e.c}:${Math.round(E.hitVelocity(l, e) * 10000)}:${Math.round(E.hash01(li + 1, e.c, e.s * 16 + e.j) * 1e6)}`).join(' '));
    }
    out.push(`L ${li} ${E.conceptOf(l, p.bpm)}`);
  });
  for (const now of [0, 5.5]) {
    const f = E.forecast(lanes, now, p.bpm, 2000);
    out.push(`F ${now} ${f.full == null ? 'none' : r(f.full)} ${f.partial ? r(f.partial.b) + ':' + f.partial.lanes.slice().sort().join(',') : 'none'}`);
  }
});
const G = [{ A: '3 2 2 2' }, { A: '2 3 2 2 3', bars: 2, octave: true }, { A: '3x 3x 3x 2 3x 2', bars: 2 }, { A: '3 2 2 3', B: '>6 >4', seq: 'A B', unit: 1, bars: 2 }, { A: '3 3 2 2', B: '2 3 2 3', C: '3 (3) 2 2', seq: 'A B C B A C A B', unit: 1, bars: 8 },
  { A: '3x', B: '2x', seq: 'A*4 B*2', bars: 2 }, { A: '3t 2 1t', offset: -3 }, { A: '3 | 2', offset: 5, bars: 3 }, { A: '3 y' }, { A: '3', seq: 'A D' }, { A: '9 9 9 9 9 9 9 9' }, { A: '3', seq: 'B' }, {}, { A: '(3' }];
for (const g of G) {
  const b = E.buildGroups(Object.assign({ seq: 'A', unit: 2 }, g)), q = E.renotate(b, g.bars || 1);
  out.push('G ' + [g.A || '', g.B || '', g.C || '', g.seq || 'A', g.unit || 2, g.offset || 0, g.bars || 1, g.octave ? 1 : 0].join('\t'));
  out.push('R ' + (b.err ? 'err ' + b.err : `${b.len} ${b.steps.map(s => s.v + (s.sub === 3 ? 't' : '') + (s.pitch ? 'o' : '')).join('')} ${b.starts.join(',')} ${q.nominal} = ${q.reads.join(' + ')}${q.alt ? ' or ' + q.alt.join(' + ') : ''}`));
}
for (const x of [1.5, 0.95, Math.SQRT2 / 2, 1.005, Math.E / Math.PI, 0.7, 1.2345678]) out.push(`Q ${x} ${E.ratioLabel(x)}`);
K.render().forEach((s, i) => { let e = 0, z = 0; s.data.forEach((v, k) => { e += v * v; if (k % 97 === 0) z += v * (k % 13 + 1); }); out.push(`K ${i} ${s.data.length} ${e.toFixed(4)} ${z.toFixed(3)}`); });
fs.writeFileSync(path.join(__dirname, '../tests/reference/engine.txt'), out.join('\n') + '\n');
console.log(out.length + ' lines');
