// Prepara il motore di Cex Shatter partendo da quello del device: node make_shatter.js <shatter.genexpr del device>
// Scrive dsp/shatter/shatter.genexpr e lo traduce in ShatterEngine.h. L'algoritmo degli effetti non cambia:
//   - la posizione arriva gia' esatta a ogni campione (bt), loop compreso, invece che da un messaggio piu' una fase
//   - ofs sposta il passo 1 (tasto Reset)
//   - uscite in piu' per lo schermo: 3-12 = il suono dopo ogni effetto, 13 = posizione, 14 = effetto scelto da Random, 15 = giro
const fs = require('fs'), path = require('path'), { execFileSync } = require('child_process');
const dst = path.join(__dirname, '../dsp/shatter/'); let g = fs.readFileSync(process.argv[2], 'utf8');
const sub = (a, b) => { if (g.split(a).length !== 2) throw new Error('testo non trovato, o non unico: ' + a); g = g.replace(a, () => b); };
g = g.replace(/; Param /g, ';\nParam ').replace(/^\/\/.*\n/, '// Motore di Cex Shatter. SCRITTO DA tools/make_shatter.js: non modificare questo file.\n');
for (const p of ['lon(0)', 'ls(0)', 'll0(4)']) sub(`Param ${p};`, '');
sub('ph = in3;', ''); sub('beats = floor(bt - ph + 0.5) + ph;', 'beats = bt;'); sub('if (lon > 0.5 && beats >= ls + ll0 - 0.0000001 && bt < ls + ll0) { beats = beats - ll0; }', '');
sub('Param rev(0);', 'Param rev(0);\nParam ofs(0);'); sub('org = 0; if (loop < 0.5)', 'org = ofs; if (loop < 0.5)');
const fx = ['Shuffle', 'Stretch', 'Reverse', 'Tape', 'Gate', 'Delay', 'Drive', 'Crush', 'Ring', 'output: filter'];
fx.forEach((n, i) => sub('// ---------- ' + n, `out${i + 3} = max(abs(xl), abs(xr));\n// ---------- ${n}`));
g = g.trimEnd() + '\nout13 = pos; out14 = rsel; out15 = cyc;\n';
fs.writeFileSync(dst + 'shatter.genexpr', g.replace(/\n\n\n+/g, '\n\n'));
execFileSync(process.execPath, [path.join(__dirname, 'genexpr2cpp.js'), dst + 'shatter.genexpr', 'ShatterEngine', dst + 'ShatterEngine.h'], { stdio: 'inherit' });
