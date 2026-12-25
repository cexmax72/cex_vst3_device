// Suoni di prova e risultati dell'analisi WAV del device M4L (ad_adwav.js), da confrontare con dsp/additive/Analysis.h.
// Uso: node tools/additive_analysis.js <ad_adwav.js> <cartella>, poi additive_test ref <cartella>
const fs = require('fs'), vm = require('vm'), [, , script, dir] = process.argv;
class Task { schedule() {} cancel() {} }
const ctx = { Task, outlet() {}, post() {} }; vm.createContext(ctx); vm.runInContext(fs.readFileSync(script, 'utf8') + '\nthis.run = analyse;', ctx);
let seed = 1; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
for (let t = 0; t < 24; t++) {
	const n = t % 8 === 7 ? 900 + Math.floor(rnd() * 4000) : 20000 + Math.floor(rnd() * 50000), f = 40 * Math.pow(30, rnd()), inharm = t % 3 ? 0 : rnd() * 2e-4, noise = t === 23 ? 5 : t % 4 === 1 ? .2 : .001, decay = rnd() * 8;
	const level = Array.from({ length: 1 + Math.floor(rnd() * 32) }, rnd), phase = level.map(() => rnd() * 6.28), x = new Float32Array(n);
	for (let i = 800; i < n; i++) { let y = 0; level.forEach((a, k) => { const h = f * (k + 1) * Math.sqrt(1 + inharm * (k + 1) ** 2); if (h < 20000) y += a * Math.sin(2 * Math.PI * h * i / 44100 + phase[k]); }); x[i] = (y + noise * (rnd() - .5)) * Math.exp(-decay * i / 44100) * .05; }
	const r = ctx.run(x, 44100), out = Float32Array.from(r ? [1, r.f, r.clear, ...r.levels] : new Array(35).fill(0));
	fs.writeFileSync(`${dir}/s${t}.f32`, Buffer.concat([Buffer.from(out.buffer), Buffer.from(x.buffer)]));
}
