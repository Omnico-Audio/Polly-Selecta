// Writes presets/presets.json, which the plugin embeds, from the prototype's library.
const fs = require('fs'), path = require('path'), src = path.join(__dirname, '../prototype/src/');
const E = require(src + 'engine.js'), P = require(src + 'presets.js'), K = require(src + 'kit.js'), LIB = require(src + 'library.js').library();
const names = K.SOUNDS.map(s => s.name), base = E.newLane(0);
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const presets = LIB.map(p => {
  const lanes = P.build(p, E, names).map(l => {
    const o = { name: l.name, sound: l.sound };
    for (const k of Object.keys(l)) if (!['pattern', 'name', 'sound', 'solo'].includes(k) && l[k] != null && !same(l[k], base[k])) o[k] = l[k];
    o.steps = [];
    l.pattern.forEach((s, i) => {
      const x = {};
      for (const k of ['sub', 'span', 'nest', 'prob', 'vel', 'nudge', 'pitch']) if (s[k] != null && s[k] !== (k === 'sub' || k === 'span' || k === 'prob' ? 1 : 0)) x[k] = s[k];
      if (s.vel === 0) x.vel = 0;
      if (s.v || Object.keys(x).length) o.steps.push(Object.keys(x).length ? [i, s.v, x] : [i, s.v]);
    });
    return o;
  });
  return { name: p.name, bpm: p.bpm, converge: p.converge, startOrder: p.startOrder, tags: p.tags, notes: p.notes, lanes };
});
fs.writeFileSync(path.join(__dirname, '../presets/presets.json'), '{"version":1,"presets":[\n' + presets.map(p => JSON.stringify(p)).join(',\n') + '\n]}\n');
console.log(presets.length + ' presets');
