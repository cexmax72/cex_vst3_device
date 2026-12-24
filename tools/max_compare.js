// Confronto campione per campione fra il gen~ di Max e il C++ tradotto.
// node max_compare.js make casi.json cartella [da-a]   (Max compila bene fino a 6-8 casi per volta)
// Un caso puo' avere motore, ingressi e uscite suoi (engine, inputs, outs, replace); una tabella puo' venire da un file (buffers[].file, wav float32).
//     -> cmp_<giro>.maxpat (nome in patch.txt), cmp.cpp, src.wav
// node max_compare.js check cartella            -> confronta m<N>.wav (Max) con c<N>.f32 (C++)
const fs = require('fs'), path = require('path'), { execFileSync } = require('child_process');
const [, , cmd, a1, a2, a3] = process.argv;
const fwd = p => path.resolve(p).replace(/\\/g, '/');
function wav(file, ch, sr) {
	const n = ch[0].length, c = ch.length, b = Buffer.alloc(44 + n * c * 4);
	b.write('RIFF', 0); b.writeUInt32LE(36 + n * c * 4, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(3, 20); b.writeUInt16LE(c, 22);
	b.writeUInt32LE(sr, 24); b.writeUInt32LE(sr * c * 4, 28); b.writeUInt16LE(c * 4, 32); b.writeUInt16LE(32, 34); b.write('data', 36); b.writeUInt32LE(n * c * 4, 40);
	for (let i = 0; i < n; i++) for (let k = 0; k < c; k++) b.writeFloatLE(ch[k][i], 44 + (i * c + k) * 4);
	fs.writeFileSync(file, b);
}
function readWav(file) {
	const b = fs.readFileSync(file); let p = 12, f, d;
	while (p < b.length - 8) { const id = b.toString('latin1', p, p + 4), n = b.readUInt32LE(p + 4); if (id === 'fmt ') f = p + 8; if (id === 'data') { d = [p + 8, n]; break; } p += 8 + n + (n & 1); }
	const c = b.readUInt16LE(f + 2), bits = b.readUInt16LE(f + 14), n = Math.floor(Math.min(d[1], b.length - d[0]) / (c * bits / 8));
	return Array.from({ length: c }, (_, k) => Float32Array.from({ length: n }, (_, i) => { const o = d[0] + (i * c + k) * bits / 8; return bits === 32 ? b.readFloatLE(o) : bits === 24 ? b.readIntLE(o, 3) / 8388608 : b.readInt16LE(o) / 32768; }));
}
if (cmd === 'make') {
	const cfg = JSON.parse(fs.readFileSync(a1, 'utf8'));
	if (a3) { const [x, y] = a3.split('-').map(Number); cfg.cases = cfg.cases.slice(x, y + 1); }
	const dir = fwd(a2), sr = cfg.sr, len = Math.round(cfg.seconds * sr), base = fs.readFileSync(path.resolve(path.dirname(a1), cfg.engine), 'utf8');
	// ingresso: note pizzicate e un po' di rumore, sempre uguale
	let s = 12345; const rnd = () => ((s = (s * 1103515245 + 12345) >>> 0) / 4294967296) * 2 - 1;
	const L = new Float32Array(len), R = new Float32Array(len);
	for (let i = 0; i < len; i++) { const q = i / sr, k = Math.floor(q / 0.37), t = q - k * 0.37, f = 110 * Math.pow(2, (k * 5 % 17) / 12), e = Math.exp(-t * 7); L[i] = 0.5 * e * Math.sin(2 * Math.PI * f * t) + 0.1 * e * e * rnd(); R[i] = 0.45 * e * Math.sin(2 * Math.PI * f * 1.5 * t); }
	wav(dir + '/src.wav', [L, R], sr);
	const tag = Date.now().toString(36);        // nomi dei buffer~ nuovi a ogni giro: Max puo' avere ancora aperta la patch di prima
	const boxes = [], lines = []; let id = 0;
	const add = (text, x, y, o = {}) => { const b = { id: 'obj-' + (++id), maxclass: 'newobj', text, numinlets: 1, numoutlets: 1, outlettype: [''], patching_rect: [x, y, 200, 22], ...o }; boxes.push({ box: b }); return b.id; };
	const link = (a, ao, b, bi) => lines.push({ patchline: { source: [a, ao], destination: [b, bi] } });
	add(`buffer~ src${tag} ${dir}/src.wav`, 20, 20, { numoutlets: 2 });
	const lb = add('loadbang', 20, 500), d1 = add('delay 2500', 20, 530), on = add('startwindow', 20, 560, { maxclass: 'message', numinlets: 2 });
	const dac = add('dac~', 20, 590, { numinlets: 2, numoutlets: 0 }), d2 = add('delay ' + Math.round(cfg.seconds * 1000 + 14000), 200, 560), trg = add('t ' + cfg.cases.map(() => 'b').join(' '), 200, 590, { numoutlets: cfg.cases.length });
	link(lb, 0, d1, 0); link(d1, 0, on, 0); link(on, 0, dac, 0); link(d1, 0, d2, 0); link(d2, 0, trg, 0);
	let cpp = '#include <cstdio>\n#include <memory>\n#include <vector>\n';
	cfg.cases.forEach((c, i) => {
		let g = c.engine ? fs.readFileSync(path.resolve(path.dirname(a1), c.engine), 'utf8') : base; const outs = c.outs || cfg.outs;
		for (const [k, v] of Object.entries(c.set || {})) { const re = new RegExp(`^(\\s*Param ${k}\\()[^,)]+`, 'm'); if (!re.test(g)) throw new Error('parametro ' + k); g = g.replace(re, `$1${v}`); }
		for (const [x, y] of c.replace || []) { if (!g.includes(x)) throw new Error('testo ' + x); g = g.replace(x, y); }
		for (const [x, y] of cfg.replace || []) { if (!g.includes(x)) throw new Error('testo ' + x); g = g.split(x).join(y); }
		(cfg.buffers || []).forEach(b => { if (!new RegExp(`Buffer ${b.name}\\(`).test(g)) return; g = g.replace(new RegExp(`Buffer ${b.name}\\([^)]*\\);`), `Buffer ${b.name}("${b.name}${i}${tag}");`); add(b.file ? `buffer~ ${b.name}${i}${tag} ${fwd(path.resolve(path.dirname(a1), b.file))}` : `buffer~ ${b.name}${i}${tag} @samps ${b.samps} ${b.chans}`, 260 + 220 * i, 20, { numoutlets: 2 }); });
		g = g.replace(/^Param /m, `Buffer cmpsrc("src${tag}");\nBuffer cmprec("rec${i}${tag}");\nHistory cmpn(0);\nParam `);
		Object.entries(c.inputs || cfg.inputs).forEach(([k, v]) => { g = g.replace(new RegExp(`\\b${k}\\b`, 'g'), '(' + v + ')'); });
		g += `\npoke(cmprec, out1, cmpn, 0);\npoke(cmprec, out2, cmpn, 1);\ncmpn = cmpn + 1;\nif (cmpn >= ${len}) { poke(cmprec, samplerate, ${len}, 0); }\n`;
		fs.writeFileSync(`${dir}/case${i}.genexpr`, g);
		execFileSync(process.execPath, [path.join(__dirname, 'genexpr2cpp.js'), `${dir}/case${i}.genexpr`, 'Case' + i, `${dir}/Case${i}.h`]);
		fs.writeFileSync(`${dir}/Case${i}.h`, fs.readFileSync(`${dir}/Case${i}.h`, 'utf8').replace('"../common/genrt.h"', `"${fwd(path.join(__dirname, '../dsp/common/genrt.h'))}"`));
		cpp += `#include "Case${i}.h"\n`;
		add(`buffer~ rec${i}${tag} @samps ${len + 1} 2`, 260 + 220 * i, 50, { numoutlets: 2 });
		const w = add(`; rec${i}${tag} samptype float32; rec${i}${tag} writewave ${dir}/m${i}.wav`, 200, 640 + 40 * i, { maxclass: 'message', numinlets: 2 }); link(trg, i, w, 0);
		const o1 = { fileversion: 1, appversion: { major: 9, minor: 0, revision: 0, architecture: 'x64', modernui: 1 }, classnamespace: 'dsp.gen', rect: [100, 100, 760, 640], boxes: [
			{ box: { id: 'obj-1', maxclass: 'codebox', code: g, fontface: 0, fontname: '<Monospaced>', fontsize: 12, numinlets: 1, numoutlets: outs, outlettype: Array(outs).fill(''), patching_rect: [20, 60, 600, 400] } },
			{ box: { id: 'obj-2', maxclass: 'newobj', text: 'out 1', numinlets: 1, numoutlets: 0, patching_rect: [20, 500, 40, 22] } }], lines: [{ patchline: { source: ['obj-1', 0], destination: ['obj-2', 0] } }] };
		const gen = add('gen~', 260 + 220 * i, 100, { outlettype: ['signal'], patcher: o1 }), mul = add('*~ 0.', 260 + 220 * i, 140, { numinlets: 2, outlettype: ['signal'] }); link(gen, 0, mul, 0); link(mul, 0, dac, 0);
	});
	fs.writeFileSync(dir + '/patch.txt', 'cmp_' + tag + '.maxpat');
	fs.writeFileSync(dir + '/cmp_' + tag + '.maxpat', JSON.stringify({ patcher: { fileversion: 1, appversion: { major: 9, minor: 0, revision: 0, architecture: 'x64', modernui: 1 }, classnamespace: 'box', rect: [60, 90, 1000, 800], boxes, lines } }));
	cpp += `static void load(const char* p, std::vector<float>& d, int c)\n{\n\tstd::FILE* f = std::fopen(p, "rb"); std::vector<float> t(d.size()); std::fseek(f, 44, SEEK_SET); if (std::fread(t.data(), 4, t.size(), f) != t.size()) std::printf("file corto\\n"); std::fclose(f); const size_t n = d.size() / (size_t) c;\n\tfor (size_t i = 0; i < n; ++i) for (size_t k = 0; k < (size_t) c; ++k) d[k * n + i] = t[i * (size_t) c + k];\n}\n`;
	cpp += `template <class E> void run(int id, std::vector<float>& src, int n, double sr, const char* dir)\n{\n\tauto e = std::make_unique<E>(); e->prepare(sr); std::vector<float> rec((size_t) (n + 1) * 2, 0.0f);\n\te->bind_cmpsrc({ src.data(), n, 2 }); e->bind_cmprec({ rec.data(), n + 1, 2 });\n`;
	(cfg.buffers || []).forEach(b => { cpp += `\tstd::vector<float> b_${b.name}((size_t) ${b.samps} * ${b.chans}, 0.0f);${b.file ? ` load("${fwd(path.resolve(path.dirname(a1), b.file))}", b_${b.name}, ${b.chans});` : ''} if constexpr (requires { e->bind_${b.name}({}); }) e->bind_${b.name}({ b_${b.name}.data(), ${b.samps}, ${b.chans} });\n`; });
	cpp += `\tdouble in[8] {}, out[16] {}; for (int i = 0; i < n; ++i) e->tick(in, out);\n\tchar f[600]; std::snprintf(f, sizeof f, "%s/c%d.f32", dir, id); if (FILE* o = std::fopen(f, "wb")) { std::fwrite(rec.data(), 4, rec.size(), o); std::fclose(o); }\n}\n`;
	cpp += `int main()\n{\n\tconst int n = ${len}; std::vector<float> src((size_t) n * 2); FILE* f = std::fopen("${dir}/src.wav", "rb"); std::fseek(f, 44, SEEK_SET); std::vector<float> t((size_t) n * 2); if (std::fread(t.data(), 4, t.size(), f) != t.size()) return 1; std::fclose(f);\n\tfor (int i = 0; i < n; ++i) { src[(size_t) i] = t[(size_t) i * 2]; src[(size_t) (n + i)] = t[(size_t) i * 2 + 1]; }\n${cfg.cases.map((_, i) => `\trun<Case${i}>(${i}, src, n, ${sr}.0, "${dir}");\n`).join('')}}\n`;
	fs.writeFileSync(dir + '/cmp.cpp', cpp); fs.writeFileSync(dir + '/cases.json', JSON.stringify(cfg));
	console.log(cfg.cases.length + ' casi in ' + dir);
} else {
	const dir = fwd(a1), cfg = JSON.parse(fs.readFileSync(dir + '/cases.json', 'utf8')), n = Math.round(cfg.seconds * cfg.sr); let bad = 0;
	cfg.cases.forEach((c, i) => {
		const m = readWav(`${dir}/m${i}.wav`), r = fs.readFileSync(`${dir}/c${i}.f32`), x = new Float32Array(r.buffer, r.byteOffset, r.length / 4), end = c.until ? Math.round(c.until * cfg.sr) : n;
		if (m[0][n] !== cfg.sr) console.log(`  frequenza di Max: ${m[0][n]}`);
		let pk = 0, worst = 0, at = -1, first = -1, se = 0, ss = 0;
		for (let k = 0; k < 2; k++) for (let j = 0; j < end; j++) { const q = m[k][j], e = Math.abs(q - x[k * (n + 1) + j]); pk = Math.max(pk, Math.abs(q)); se += e * e; ss += q * q; if (e > worst) { worst = e; at = j; } if (e > 1e-4 && (first < 0 || j < first)) first = j; }
		const db = ss ? 10 * Math.log10(se / ss + 1e-30) : 0, ok = pk > 1e-3 && db < (c.tol || -60); if (!ok) bad++;
		console.log(`${ok ? 'ok  ' : 'NO  '}${c.name.padEnd(34)} picco ${pk.toFixed(3)}  scarto max ${worst.toExponential(1)} a ${(at / cfg.sr).toFixed(3)} s  errore ${db.toFixed(0)} dB${first >= 0 ? '  primo >1e-4 a ' + (first / cfg.sr).toFixed(3) + ' s' : ''}`);
	});
	process.exitCode = bad ? 1 : 0;
}
