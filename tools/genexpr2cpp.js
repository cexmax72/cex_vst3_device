// Traduce un motore GenExpr (il codice dei gen~ dei device M4L) in una classe C++ che usa dsp/common/genrt.h.
// Uso: node genexpr2cpp.js motore.genexpr NomeClasse uscita.h
// Il file generato non si modifica a mano: si cambia il .genexpr e si rilancia.
const fs = require('fs');
const [, , inFile, cls, outFile] = process.argv;
const src = fs.readFileSync(inFile, 'utf8');

// ---- lexer
const toks = [];
{
	const re = /\/\/[^\n]*|\/\*[\s\S]*?\*\/|\s+|(\d+\.?\d*(?:[eE][-+]?\d+)?|\.\d+)|([A-Za-z_]\w*)|"([^"]*)"|(\+=|-=|\*=|\/=|==|!=|<=|>=|&&|\|\||\+\+|--|[-+*\/%<>=!?:;,(){}.^])/y;
	let line = 1;
	while (re.lastIndex < src.length) {
		const at = re.lastIndex, m = re.exec(src);
		if (!m) throw new Error(`${inFile}:${line}: carattere inatteso ${JSON.stringify(src.slice(at, at + 20))}`);
		if (m[1] !== undefined) toks.push({ k: 'num', v: m[1], line });
		else if (m[2] !== undefined) toks.push({ k: 'id', v: m[2], line });
		else if (m[3] !== undefined) toks.push({ k: 'str', v: m[3], line });
		else if (m[4] !== undefined) toks.push({ k: m[4], v: m[4], line });
		line += (m[0].match(/\n/g) || []).length;
	}
	toks.push({ k: 'eof', v: 'eof', line });
}
let p = 0;
const la = (n = 0) => toks[Math.min(p + n, toks.length - 1)];
const fail = m => { throw new Error(`${inFile}:${la().line}: ${m} (trovato "${la().v}")`); };
const eat = k => (la().k === k ? toks[p++] : fail('atteso ' + k));
const opt = k => (la().k === k ? toks[p++] : null);

// ---- parser
const LV = [['||'], ['&&'], ['==', '!='], ['<', '>', '<=', '>='], ['+', '-'], ['*', '/', '%']];
function expr() {
	const c = bin(0);
	if (!opt('?')) return c;
	const a = expr(); eat(':');
	return { t: 'tern', c, a, b: expr() };
}
function bin(l) {
	if (l === LV.length) return unary();
	let a = bin(l + 1);
	while (LV[l].includes(la().k)) { const op = toks[p++].k; a = { t: 'bin', op, a, b: bin(l + 1) }; }
	return a;
}
function unary() {
	if (opt('-')) return { t: 'neg', a: unary() };
	if (opt('!')) return { t: 'not', a: unary() };
	if (opt('+')) return unary();
	return primary();
}
function args() {
	eat('(');
	const a = [], named = {};
	while (la().k !== ')') {
		if (la().k === 'id' && la(1).k === '=') { const n = eat('id').v; eat('='); named[n] = la().k === 'str' ? eat('str').v : expr(); }
		else if (la().k === 'str') a.push({ t: 'str', v: eat('str').v });
		else a.push(expr());
		if (!opt(',')) break;
	}
	eat(')');
	return { a, named };
}
function primary() {
	if (la().k === 'num') return { t: 'num', v: eat('num').v };
	if (opt('(')) { const e = expr(); eat(')'); return e; }
	const n = eat('id').v;
	if (opt('.')) { const m = eat('id').v; return { t: 'meth', o: n, m, ...args() }; }
	if (la().k === '(') return { t: 'call', f: n, ...args() };
	return { t: 'var', v: n };
}
function block() {
	if (!opt('{')) return [stmt()];
	const b = [];
	while (!opt('}')) b.push(stmt());
	return b;
}
function simple() {
	if (la().k === 'id' && (la(1).k === '=' || la(1).k === ',')) {
		const l = [eat('id').v];
		while (opt(',')) l.push(eat('id').v);
		eat('=');
		const r = [expr()];
		while (opt(',')) r.push(expr());
		return { t: 'set', l, r };
	}
	if (la().k === 'id' && ['+=', '-=', '*=', '/='].includes(la(1).k)) {
		const n = eat('id').v, op = toks[p++].k[0];
		return { t: 'set', l: [n], r: [{ t: 'bin', op, a: { t: 'var', v: n }, b: expr() }] };
	}
	return { t: 'expr', e: expr() };
}
function stmt() {
	if (la().k === 'id') switch (la().v) {
		case 'if': {
			p++; eat('('); const c = expr(); eat(')');
			const a = block(); let b = null;
			if (la().v === 'else') { p++; b = block(); }
			return { t: 'if', c, a, b };
		}
		case 'for': {
			p++; eat('('); const i = simple(); eat(';'); const c = expr(); eat(';'); const s = simple(); eat(')');
			return { t: 'for', i, c, s, b: block() };
		}
		case 'while': { p++; eat('('); const c = expr(); eat(')'); return { t: 'while', c, b: block() }; }
		case 'return': { p++; const r = [expr()]; while (opt(',')) r.push(expr()); eat(';'); return { t: 'ret', r }; }
		case 'break': p++; eat(';'); return { t: 'break' };
	}
	const s = simple(); eat(';');
	return s;
}
const decl = { Param: [], History: [], Data: [], Buffer: [], Delay: [] }, funcs = {}, body = [];
while (la().k !== 'eof') {
	if (la().k === 'id' && decl[la().v]) {
		const kind = eat('id').v;
		do { const n = eat('id').v; decl[kind].push({ n, ...(la().k === '(' ? args() : { a: [], named: {} }) }); } while (opt(','));
		eat(';');
		continue;
	}
	// funzione: nome(a, b) {
	if (la().k === 'id' && !['if', 'for', 'while'].includes(la().v) && la(1).k === '(') {
		let q = p + 2, d = 1;
		while (d) { if (toks[q].k === '(') d++; if (toks[q].k === ')') d--; q++; }
		if (toks[q].k === '{') {
			const n = eat('id').v; eat('('); const a = [];
			while (la().k !== ')') { a.push(eat('id').v); if (!opt(',')) break; }
			eat(')'); funcs[n] = { n, a, b: block() };
			continue;
		}
	}
	body.push(stmt());
}

// argomenti di funzione che sono tabelle: li legge peek, dim o channels, anche attraverso un'altra funzione
const isBuf = (f, i) => funcs[f].buf && funcs[f].buf.has(funcs[f].a[i]);
for (let again = true; again;) {
	again = false;
	Object.values(funcs).forEach(f => {
		f.buf = f.buf || new Set();
		const w = e => {
			if (!e || typeof e !== 'object') return;
			if (Array.isArray(e)) return e.forEach(w);
			if (e.t === 'call') e.a.forEach((x, i) => { if (x.t === 'var' && f.a.includes(x.v) && !f.buf.has(x.v) && ((i === 0 && ['peek', 'dim', 'channels'].includes(e.f)) || (funcs[e.f] && isBuf(e.f, i)))) { f.buf.add(x.v); again = true; } });
			Object.values(e).forEach(w);
		};
		w(f.b);
	});
}

// ---- C++
const CONST = { samplerate: 'sr', TWOPI: '6.283185307179586', twopi: '6.283185307179586', PI: '3.141592653589793', pi: '3.141592653589793', HALFPI: '1.5707963267948966', E: '2.718281828459045' };
const members = new Set(Object.values(decl).flat().map(d => d.n));
const objs = new Set([...decl.Data, ...decl.Buffer, ...decl.Delay].map(d => d.n));
let scope = new Set();          // argomenti della funzione in corso: coprono i nomi esterni
const ID = n => (scope.has(n) ? 'v_' + n : CONST[n] ? CONST[n] : members.has(n) ? 'm_' + n : 'v_' + n);
const num = v => (/[.eE]/.test(v) ? (v.endsWith('.') ? v + '0' : v.startsWith('.') ? '0' + v : v) : v + '.0');
const enumOf = (v, d) => { v = v || d; return v[0].toUpperCase() + v.slice(1); };
const LIB = new Set('floor ceil abs min max clamp wrap fold pow exp exp2 log log2 log10 sqrt sin cos tan tanh sinh cosh atan atan2 asin acos sign round trunc fract dbtoa atodb mtof ftom noise fixdenorm fixnan mix scale mod step smoothstep delta'.split(' '));
const cmp = new Set(['==', '!=', '<', '>', '<=', '>=', '&&', '||']);
let nIn = 0, nOut = 0, nDc = 0;       // nDc: ogni dcblock ha la sua memoria
function B(e) {          // condizione
	if (e.t === 'bin' && (e.op === '&&' || e.op === '||')) return `(${B(e.a)} ${e.op} ${B(e.b)})`;
	if (e.t === 'bin' && cmp.has(e.op)) return `(${X(e.a)} ${e.op} ${X(e.b)})`;
	if (e.t === 'not') return `(!${B(e.a)})`;
	return `(${X(e)} != 0.0)`;
}
function X(e) {          // valore
	switch (e.t) {
		case 'num': return num(e.v);
		case 'var': return ID(e.v);
		case 'neg': return `(-${X(e.a)})`;
		case 'not': return `(${B(e)} ? 1.0 : 0.0)`;
		case 'tern': return `(${B(e.c)} ? ${X(e.a)} : ${X(e.b)})`;
		case 'bin':
			if (cmp.has(e.op)) return `(${B(e)} ? 1.0 : 0.0)`;
			if (e.op === '%') return `gen::mod(${X(e.a)}, ${X(e.b)})`;
			if (e.op === '/' && !(e.b.t === 'num' && +e.b.v !== 0)) return `gen::div(${X(e.a)}, ${X(e.b)})`;
			return `(${X(e.a)} ${e.op} ${X(e.b)})`;
		case 'meth':
			if (e.m === 'write') return `${ID(e.o)}.write(${X(e.a[0])})`;
			if (e.m === 'read') return `${ID(e.o)}.read<gen::Interp::${enumOf(e.named.interp, 'linear')}>(${X(e.a[0])})`;
			throw new Error('metodo ' + e.m);
		case 'call': {
			const a = e.a;
			if (e.f === 'peek') return `${ID(a[0].v)}.peek<gen::Interp::${enumOf(e.named.interp, 'none')}, gen::Bound::${enumOf(e.named.boundmode, 'ignore')}>(${X(a[1])}, ${a[2] ? X(a[2]) : '0.0'})`;
			if (e.f === 'poke') return `${ID(a[0].v)}.poke(${X(a[1])}, ${X(a[2])}, ${a[3] ? X(a[3]) : '0.0'})`;
			if (e.f === 'dim') return `${ID(a[0].v)}.dim()`;
			if (e.f === 'channels') return `${ID(a[0].v)}.channels()`;
			if (e.f === 'noise') return 'rng.noise()';
			if (e.f === 'dcblock') return `dc[${nDc++}].tick(${X(a[0])})`;
			if (funcs[e.f]) return `f_${e.f}(${a.map(X).join(', ')})`;
			if (LIB.has(e.f)) return `gen::${e.f}(${a.map(X).join(', ')})`;
			throw new Error('funzione sconosciuta: ' + e.f);
		}
	}
	throw new Error('espressione ' + e.t);
}
function S(s, ind, fn) {
	const T = '\t'.repeat(ind), BL = b => ` {\n${b.map(x => S(x, ind + 1, fn)).join('')}${T}}`;
	switch (s.t) {
		case 'set':
			if (s.l.length === 1) return `${T}${ID(s.l[0])} = ${X(s.r[0])};\n`;
			if (s.r.length === 1) return `${T}{ const auto r_ = ${X(s.r[0])}; ${s.l.map((n, i) => `${ID(n)} = r_[${i}];`).join(' ')} }\n`;
			return `${T}{ const double r_[] { ${s.r.map(X).join(', ')} }; ${s.l.map((n, i) => `${ID(n)} = r_[${i}];`).join(' ')} }\n`;
		case 'expr': return `${T}${X(s.e)};\n`;
		case 'if': return `${T}if ${B(s.c)}${BL(s.a)}${s.b ? (s.b.length === 1 && s.b[0].t === 'if' ? ' else ' + S(s.b[0], ind, fn).trimStart().replace(/\n$/, '') : ' else' + BL(s.b)) : ''}\n`;
		case 'for': return `${T}for (${S(s.i, 0).trim()} ${B(s.c)}; ${S(s.s, 0).trim().replace(/;$/, '')})${BL(s.b)}\n`;
		case 'while': return `${T}while ${B(s.c)}${BL(s.b)}\n`;
		case 'ret': return s.r.length === 1 ? `${T}return ${X(s.r[0])};\n` : `${T}return { ${s.r.map(X).join(', ')} };\n`;
		case 'break': return `${T}break;\n`;
	}
}
function locals(b, out = new Set()) {
	const w = s => { if (!s) return; if (s.t === 'set') s.l.forEach(n => { if (!members.has(n) && !CONST[n]) out.add(n); }); [s.i, s.s].forEach(x => x && w(x)); [s.a, s.b].forEach(x => Array.isArray(x) && x.forEach(w)); };
	b.forEach(w);
	return out;
}
const nret = b => { let n = 1; const w = s => { if (s.t === 'ret') n = s.r.length; [s.a, s.b].forEach(x => Array.isArray(x) && x.forEach(w)); }; b.forEach(w); return n; };
toks.forEach(t => { let m; if (t.k === 'id' && (m = t.v.match(/^in(\d+)$/))) nIn = Math.max(nIn, +m[1]); if (t.k === 'id' && (m = t.v.match(/^out(\d+)$/))) nOut = Math.max(nOut, +m[1]); });
const L = [...locals(body)].filter(n => !/^out\d+$/.test(n));
const val = e => (e ? X(e) : '0.0');
const P = decl.Param.map(d => ({ n: d.n, def: val(d.a[0] || d.named.default), lo: d.named.min ? X(d.named.min) : '-1e30', hi: d.named.max ? X(d.named.max) : '1e30' }));
let o = `// Generato da tools/genexpr2cpp.js a partire da ${inFile.replace(/.*[\\/]/, '')}: non modificare a mano.\n#pragma once\n#include "../common/genrt.h"\n\nclass ${cls}\n{\npublic:\n`;
o += `\tenum Param { ${P.map(q => 'p_' + q.n).join(', ')}, numParams };\n\tstatic constexpr int numIns = ${nIn}, numOuts = ${nOut};\n`;
o += `\tvoid set(int id, double v) noexcept\n\t{\n\t\tswitch (id) {\n${P.map(q => `\t\t\tcase p_${q.n}: m_${q.n} = gen::clamp(v, ${q.lo}, ${q.hi}); break;\n`).join('')}\t\t\tdefault: break;\n\t\t}\n\t}\n`;
decl.Buffer.forEach(d => { o += `\tvoid bind_${d.n}(const gen::Buffer& b) noexcept { m_${d.n} = b; }\n`; });
o += `\t// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio\n\tvoid prepare(double sampleRate)\n\t{\n\t\tsr = sampleRate;\n${decl.History.map(d => `\t\tm_${d.n} = ${val(d.a[0])};\n`).join('')}${[...decl.Data, ...decl.Delay].map(d => `\t\tm_${d.n}.clear();\n`).join('')}\t}\n`;
o += `\tvoid seedNoise(uint32_t s) noexcept { rng.seed(s); }\n`;
o += `\tvoid tick(const double* in, double* out) noexcept\n\t{\n\t\t[[maybe_unused]] const double ${Array.from({ length: Math.max(1, nIn) }, (_, i) => `v_in${i + 1} = ${i < nIn ? `in[${i}]` : '0.0'}`).join(', ')};\n\t\tdouble ${Array.from({ length: nOut }, (_, i) => `v_out${i + 1} = 0.0`).join(', ')};\n`;
for (let i = 0; i < L.length; i += 10) o += `\t\tdouble ${L.slice(i, i + 10).map(n => ID(n) + ' = 0.0').join(', ')};\n`;
o += decl.Delay.map(d => `\t\tm_${d.n}.step();\n`).join('') + body.map(s => S(s, 2)).join('') + `\t\t${Array.from({ length: nOut }, (_, i) => `out[${i}] = v_out${i + 1};`).join(' ')}\n\t}\n\n\t// Stato interno: pubblico perche' il pannello ne mostra una copia\n`;
for (const f of Object.values(funcs)) {
	scope = new Set(f.a);
	const n = nret(f.b), lo = [...locals(f.b)].filter(x => !f.a.includes(x));
	o += `\t${n > 1 ? `std::array<double, ${n}>` : 'double'} f_${f.n}(${f.a.map(a => (f.buf.has(a) ? 'const gen::Buffer& v_' : 'double v_') + a).join(', ')}) noexcept\n\t{\n${lo.length ? `\t\tdouble ${lo.map(x => 'v_' + x + ' = 0.0').join(', ')};\n` : ''}${f.b.map(s => S(s, 2)).join('')}\t}\n`;
}
o += `\tdouble sr = 48000.0;\n\tgen::Noise rng;\n`;
P.forEach(q => { o += `\tdouble m_${q.n} = ${q.def};\n`; });
decl.History.forEach(d => { o += `\tdouble m_${d.n} = ${val(d.a[0])};\n`; });
decl.Data.forEach(d => { o += `\tgen::Data<${parseInt(d.a[0].v)}, ${d.a[1] ? parseInt(d.a[1].v) : 1}> m_${d.n};\n`; });
decl.Delay.forEach(d => { o += `\tgen::Delay<${parseInt(d.a[0].v)}> m_${d.n};\n`; });
decl.Buffer.forEach(d => { o += `\tgen::Buffer m_${d.n};\n`; });
if (nDc) o = o.replace('\t\tsr = sampleRate;\n', x => x + '\t\tfor (auto& x : dc) x = {};\n') + `\tstd::array<gen::DcBlock, ${nDc}> dc;\n`;
o += '};\n';
fs.writeFileSync(outFile, o);
console.log(`${cls}: ${P.length} parametri, ${decl.History.length} History, ${nIn} ingressi, ${nOut} uscite, ${o.split('\n').length} righe`);
