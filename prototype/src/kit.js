// Polly Selecta — synthesized starter kit. Pure math -> Float32Array, so it needs no sample files.
(function (root) {
'use strict';
const SR = 44100;

function rng(seed) { let s = seed >>> 0; return () => { s = (Math.imul(s, 1664525) + 1013904223) >>> 0; return s / 4294967296 * 2 - 1; }; }

// RBJ biquad, processed in place
function biquad(x, type, f, q) {
  const w = 2 * Math.PI * f / SR, cs = Math.cos(w), al = Math.sin(w) / (2 * q);
  let b0, b1, b2, a0, a1, a2;
  if (type === 'lp') { b0 = (1 - cs) / 2; b1 = 1 - cs; b2 = b0; }
  else if (type === 'hp') { b0 = (1 + cs) / 2; b1 = -(1 + cs); b2 = b0; }
  else { b0 = al; b1 = 0; b2 = -al; } // band-pass
  a0 = 1 + al; a1 = -2 * cs; a2 = 1 - al;
  let x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  for (let i = 0; i < x.length; i++) {
    const y = (b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0;
    x2 = x1; x1 = x[i]; y2 = y1; y1 = y; x[i] = y;
  }
  return x;
}

function buf(sec) { return new Float32Array(Math.round(sec * SR)); }
function env(t, a, d) { return t < a ? t / a : Math.exp(-(t - a) / d); }
function norm(x, peak) { let m = 0; for (const v of x) m = Math.max(m, Math.abs(v)); if (m > 0) for (let i = 0; i < x.length; i++) x[i] *= peak / m; return x; }
function fadeOut(x, ms) { const n = Math.min(x.length, Math.round(ms * SR / 1000)); for (let i = 0; i < n; i++) x[x.length - 1 - i] *= i / n; return x; }

function sweep(sec, f0, f1, tau, dec, shape) {
  const x = buf(sec); let ph = 0;
  for (let i = 0; i < x.length; i++) {
    const t = i / SR, f = f1 + (f0 - f1) * Math.exp(-t / tau);
    ph += 2 * Math.PI * f / SR;
    x[i] = (shape === 'tri' ? (2 / Math.PI) * Math.asin(Math.sin(ph)) : Math.sin(ph)) * env(t, 0.001, dec);
  }
  return x;
}

function noise(sec, seed, a, d) { const r = rng(seed), x = buf(sec); for (let i = 0; i < x.length; i++) x[i] = r() * env(i / SR, a, d); return x; }
function mix(...parts) { const n = Math.max(...parts.map(p => p[0].length)), x = new Float32Array(n); for (const [p, g] of parts) for (let i = 0; i < p.length; i++) x[i] += p[i] * g; return x; }
function partials(sec, f, ratios, decs, amps) {
  const x = buf(sec);
  for (let i = 0; i < x.length; i++) {
    const t = i / SR; let v = 0;
    for (let k = 0; k < ratios.length; k++) v += Math.sin(2 * Math.PI * f * ratios[k] * t) * amps[k] * env(t, 0.0015, decs[k]);
    x[i] = v;
  }
  return x;
}

const SOUNDS = [
  { id: 'kick', name: 'Kick', make: () => norm(mix([sweep(0.7, 160, 46, 0.035, 0.28), 1], [biquad(noise(0.02, 1, 0.0005, 0.003), 'lp', 3000, 0.7), 0.3]), 0.95) },
  { id: 'snare', name: 'Snare', make: () => norm(mix([sweep(0.3, 240, 180, 0.02, 0.06, 'tri'), 0.6], [biquad(noise(0.35, 2, 0.001, 0.09), 'bp', 2400, 0.6), 1]), 0.85) },
  { id: 'clap', name: 'Clap', make: () => { const x = noise(0.4, 3, 0.001, 0.12); for (let i = 0; i < x.length; i++) { const t = i / SR; const b = t < 0.03 ? (Math.exp(-((t % 0.01)) / 0.0025)) : 1; x[i] *= b; } return norm(biquad(x, 'bp', 1300, 0.9), 0.85); } },
  { id: 'chat', name: 'Closed hat', make: () => norm(biquad(biquad(noise(0.12, 4, 0.0005, 0.025), 'hp', 7000, 0.7), 'hp', 7000, 0.7), 0.6) },
  { id: 'ohat', name: 'Open hat', make: () => norm(biquad(biquad(noise(0.6, 5, 0.001, 0.22), 'hp', 6500, 0.7), 'hp', 6500, 0.7), 0.55) },
  { id: 'clave', name: 'Clave', make: () => norm(partials(0.15, 2500, [1, 1.47], [0.03, 0.02], [1, 0.4]), 0.75) },
  { id: 'shaker', name: 'Shaker', make: () => norm(biquad(noise(0.16, 6, 0.018, 0.045), 'bp', 5200, 1.2), 0.5) },
  { id: 'congahi', name: 'Conga high', make: () => norm(mix([sweep(0.4, 380, 330, 0.01, 0.13), 1], [biquad(noise(0.02, 7, 0.0005, 0.004), 'bp', 2000, 1), 0.3]), 0.8) },
  { id: 'congalo', name: 'Conga low', make: () => norm(mix([sweep(0.5, 250, 205, 0.012, 0.18), 1], [biquad(noise(0.02, 8, 0.0005, 0.004), 'bp', 1500, 1), 0.3]), 0.85) },
  { id: 'bell', name: 'Bell (gankogui)', make: () => norm(partials(0.9, 760, [1, 2.4, 3.93, 5.2], [0.35, 0.22, 0.12, 0.08], [1, 0.5, 0.35, 0.15]), 0.7) },
  { id: 'agogo', name: 'Low bell', make: () => norm(partials(0.7, 540, [1, 1.48, 2.7], [0.25, 0.18, 0.1], [1, 0.55, 0.3]), 0.7) },
  { id: 'tom', name: 'Tom', make: () => norm(sweep(0.7, 150, 95, 0.05, 0.22), 0.85) },
  { id: 'belltone', name: 'Bell tone (C5)', make: () => norm(partials(2.5, 523.25, [1, 2.76, 5.4, 8.93], [0.9, 0.45, 0.22, 0.1], [1, 0.4, 0.2, 0.08]), 0.6) },
  { id: 'kalimba', name: 'Kalimba (A4)', make: () => norm(partials(1.4, 440, [1, 5.9, 3.0], [0.55, 0.03, 0.12], [1, 0.35, 0.12]), 0.65) },
  { id: 'click', name: 'Click', make: () => norm(partials(0.05, 1500, [1, 2.2], [0.008, 0.004], [1, 0.5]), 0.6) },
  { id: 'sub', name: 'Sub tone (C2)', make: () => norm(partials(1.2, 65.41, [1, 2], [0.4, 0.15], [1, 0.25]), 0.9) },
  { id: 'ride', name: 'Ride', make: () => norm(mix([biquad(noise(1.2, 9, 0.001, 0.45), 'bp', 5200, 1.4), 1], [partials(1.2, 3150, [1, 1.34], [0.5, 0.3], [0.25, 0.15]), 0.6]), 0.45) },
  { id: 'crash', name: 'Crash', make: () => norm(biquad(noise(1.8, 10, 0.002, 0.7), 'hp', 3200, 0.7), 0.5) },
];

function render() { return SOUNDS.map(s => ({ id: s.id, name: s.name, data: fadeOut(s.make(), 8) })); }

const api = { SR, SOUNDS, render };
if (typeof module !== 'undefined' && module.exports) module.exports = api; else root.PolyKit = api;
})(typeof window !== 'undefined' ? window : globalThis);
