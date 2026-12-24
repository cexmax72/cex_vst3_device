// I motori gen~ di Segments, Keyframer ed Euclid portati alla frequenza di controllo (un passo ogni 16 campioni) e tradotti in C++.
// Cambiano solo i tempi scritti in campioni. Uso: node tools/mod_engines.js
const fs = require('fs'), path = require('path'), os = require('os'), { execFileSync } = require('child_process');
const dir = path.join(__dirname, '../dsp/mod'), tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'cexmod'));
for (const [name, cls, from, to] of [['segments', 'SegmentsEngine', '\tctl = 32;', '\tctl = 2;'], ['keyframer', 'KeyframerEngine', ' + 0.002 * (', ' + 0.032 * ('], ['euclid', 'EuclidEngine', 'ct >= 31 ?', 'ct >= 1 ?']]) {
	const src = fs.readFileSync(path.join(dir, name + '.genexpr'), 'utf8'); if (!src.includes(from)) throw new Error(name);
	const f = path.join(tmp, name + '.genexpr'); fs.writeFileSync(f, src.split(from).join(to));
	console.log(execFileSync(process.execPath, [path.join(__dirname, 'genexpr2cpp.js'), f, cls, path.join(dir, cls + '.h')]).toString().trim());
}
fs.rmSync(tmp, { recursive: true });
