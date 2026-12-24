// Scrive dsp/crossmod/Tables.h dai dati di warps/resources.cc (MIT, Copyright 2014 Emilie Gillet).
// node crossmod_tables.js resources.cc Tables.h     Le tabelle che hanno una formula semplice (seno, dissolvenza, onde) le calcola Xmod.h: qui si controllano.
const fs = require('fs'); const [, , src, out] = process.argv; const s = fs.readFileSync(src, 'utf8');
const get = n => { const i = s.indexOf('const float ' + n + '[]'); if (i < 0) throw new Error(n); return s.slice(s.indexOf('{', i), s.indexOf('};', i)).match(/-?\d\.\d+e[-+]\d+/g).map(Number); };
const near = (n, f) => { const a = get(n); let w = 0; a.forEach((v, i) => w = Math.max(w, Math.abs(v - f(i)))); console.log(n.padEnd(18), a.length, 'scarto', w.toExponential(1)); };
near('lut_sin', i => Math.sin(2 * Math.PI * i / 1024));
const xf = i => Math.min(1, Math.max(0, 1.04 * i / 257 - .02)) * Math.PI / 2; near('lut_xfade_in', i => Math.sin(xf(i)) * Math.SQRT1_2); near('lut_xfade_out', i => Math.cos(xf(i)) * Math.SQRT1_2);
const waves = { sine: [[1, -1, 0]], harmonics: [[1, -1, 0], [2, -.5, 0], [5, .5, 0]], buzzy: Array.from({ length: 7 }, (_, i) => [i + 1, Math.sin(1.123 * i), 1.012 * i]) };
for (const [n, h] of Object.entries(waves)) { const v = (i, q) => h.reduce((a, [k, g, p]) => a + g * Math.sin(k * 2 * Math.PI * i / 1024 + p + q * Math.PI / 2), 0); let m = 0; for (let i = 0; i < 1024; i++) m = Math.max(m, Math.abs(v(i, 0)), Math.abs(v(i, 1))); near('wav_' + n + '_i', i => v(i, 0) / m); near('wav_' + n + '_q', i => v(i, 1) / m); }
const names = s.slice(s.indexOf('filter_bank_table[]')).match(/fb_+\d+_\d+/g).slice(0, 20), rows = (a, n, f) => { let t = ''; for (let i = 0; i < a.length; i += n) t += '\t' + a.slice(i, i + n).map(f).join(', ') + ',\n'; return t; }, lit = v => { const q = String(+v.toPrecision(9)); return (/[.e]/.test(q) ? q : q + '.0') + 'f'; };
fs.writeFileSync(out, `// Generato da tools/crossmod_tables.js: tabelle di warps/resources.cc, Copyright 2014 Emilie Gillet, licenza MIT (testo in Xmod.h).
#pragma once
namespace xmod {
// banco di filtri del vocoder, dal grave all'acuto: decimazione, ritardo, guadagno, f e fq dei due filtri
inline constexpr float kBank[20][7] = {
${names.map(n => '\t{ ' + get(n).map(lit).join(', ') + ' },').join('\n')}
};
// poli dei passa-tutto che danno due copie del suono sfasate di 90 gradi
inline constexpr float kPoles[17] = {
${rows(get('lut_ap_poles'), 6, lit)}};
// piega dell'algoritmo Fold, da -1 a 1
inline constexpr float kFold[4097] = {
${rows(get('lut_bipolar_fold'), 12, v => lit(+v.toPrecision(7)))}};
}
`);
