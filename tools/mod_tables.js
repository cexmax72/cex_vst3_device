// Estrae dalle sorgenti (MIT, (c) Emilie Gillet; parasites (c) Matthias Puech) le tabelle dei modulatori Tide e Drunk.
// Uso: node mod_tables.js <tides2/resources.cc> <parasites/tides/resources.cc> <uscita.h>
const fs = require('fs'), [, , a, b, out] = process.argv;
const nums = (f, n) => { const s = fs.readFileSync(f, 'utf8'), i = s.search(new RegExp('\\b' + n + '\\[\\] = \\{')); if (i < 0) throw n; const p = s.indexOf('{', i); return s.slice(p + 1, s.indexOf('}', p)).split(',').map(x => x.trim()).filter(x => x); };
const wrap = v => { let r = '', l = '\t'; for (const x of v) { if (l.length > 170) { r += l + '\n'; l = '\t'; } l += x + ','; } return r + l; };
let h = '// Generato da tools/mod_tables.js: non modificare a mano. Tabelle di Emilie Gillet (licenza MIT, vedi docs/CREDITI.md)\n#pragma once\n#include <cstdint>\n\nnamespace cexmod::tab {\n';
const put = (t, n, v) => { h += `inline constexpr ${t} ${n}[] {\n${wrap(v)}\n};\n`; console.log(n, v.length); };
put('int16_t', 'slopes', nums(a, 'lut_wavetable')); const flt = v => v.map(x => (+x).toPrecision(8) * 1).map(x => (Number.isInteger(x) ? x + '.0' : x) + 'f');
put('float', 'bipolarFold', flt(nums(a, 'lut_bipolar_fold'))); put('float', 'unipolarFold', flt(nums(a, 'lut_unipolar_fold')));
for (const [n, m] of [['spikyExp', 'wav_spiky_exp_control'], ['spiky', 'wav_spiky_control'], ['linear', 'wav_linear_control'], ['bump', 'wav_bump_control'], ['bumpExp', 'wav_bump_exp_control'], ['walkFold', 'wav_bipolar_fold']]) put('int16_t', n, nums(b, m));
fs.writeFileSync(out, h + '}\n');
