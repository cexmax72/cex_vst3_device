// Una voce di Cex Strings: eccitatore, risonatore o synth ad accordi, cassa. Il risonatore e' quello di Cex Resonator (dsp/resonator/Voices.h,
// codice MIT di Emilie Gillet nella versione di Volker Boehm); eccitatore e cassa sono i gen~ di cex_instr_Strings (exciter.genexpr, body.genexpr).
// Gira alla frequenza di base, 44,1 o 48 kHz, a blocchi di 32 campioni.
#pragma once
#include "../resonator/Voices.h"
#include <array>
#include <memory>
#include <new>
#include <vector>

namespace cexstr {
constexpr int kBlock = (int) reson::kMaxBlockSize, kModels = 6, kChords = reson::kNumChords; enum { pluck, mallet, bow, blow };
struct Controls { int model = 0, exciter = pluck, body = 0; bool synth = false, key = false; double structure = .25, brightness = .5, damping = .7, position = .25, tone = .5, time = .5, noise = 0, amount = .5, note = 60, fm = 0, force = 1; };      // note = il tasto, fm = semitoni in piu'
// contatto di Mallet, attacco di Bow e Blow, durata del rumore: millisecondi
inline double contactOf(double t) { return .2 * std::pow(30, t); } inline double attackOf(double t) { return 3 * std::pow(500, t); } inline double burstOf(double t) { return 5 * std::pow(64, t); }

// livelli misurati sul device, perche' ogni eccitatore sia forte in media come Pluck
constexpr double kGain[3][kModels] { { .99, .365, .338, 9.01, .107, .437 }, { .03, .03, .03, 2.2, .05, .04 }, { .196, .265, .225, 4.71, .106, .16 } }, kSlope[] { -.3, -4.1, -2.7, -3.1, -2.4, -1.7 }, kTrim[] { .581, .703, .473, 1, .328, .274 };
inline double gainOf(int exciter, int model, double note) { return exciter == pluck ? 0 : kGain[exciter - 1][model] * (exciter == mallet ? std::pow(10, kSlope[model] * (note - 60) / 240) : 1); }

class Exciter
{
public:
	void prepare(double rate, uint32_t s) { *this = {}; sr = rate; rng.state = s * 2654435761u + 77u; }
	void strike(const Controls& c)
	{
		if (c.exciter != type) { env = lp1 = lp2 = ic1 = ic2 = 0; fresh = true; } type = c.exciter; pos = type == mallet ? 0.0 : 1.0; hold = .03 * sr; vel = c.force; if (fresh) { f = hz(c); g = -1; fresh = false; }
		left = total = std::max(1.0, burstOf(c.time) * .001 * sr); burst = c.noise * c.force;
	}
	// quello che entra nel risonatore; con Pluck solo il rumore, il colpo lo fa lui
	void render(const Controls& c, double gain, double* out)
	{
		constexpr double pi = 3.14159265358979323846; const double tone = c.tone, freq = hz(c), nyq = sr * .45, kA = 1 - std::exp(-4000 / (attackOf(c.time) * sr)), kR = std::exp(-1 / (.035 * sr)), len = std::max(contactOf(c.time) * .001 * sr, 4.0), va0 = .15 + .85 * vel, va = type == bow ? va0 * va0 : va0; if (g < 0) g = gain;
		const double cM = 1 - std::exp(-2 * pi * std::min(250 * std::pow(80, tone), nyq) / sr), d = std::abs(tone - .5) * 2, nc = tone < .5 ? 18000 * std::pow(.012, d) : 30 * std::pow(150, d), cN = 1 - std::exp(-2 * pi * std::min(nc, nyq) / sr), mixN = d > .001 ? std::min(d * 10, 1.0) : 0;
		for (int i = 0; i < kBlock; ++i) {
			const bool on = c.key || hold > 0; hold = std::max(hold - 1, 0.0); env = std::clamp(on ? env + (1.02 - env) * kA : env * kR, 0.0, 1.0); g += (gain - g) * .002; f += (freq - f) * .004; double x = 0;
			if (type == mallet) {
				const double n = noise(); if (pos < 1) { x = (.5 - .5 * std::cos(2 * pi * pos)) * (1 + n * .9 * std::max(0.0, tone - .35)) * std::sqrt(96 / len); pos = std::min(pos + 1 / len, 1.0); }
				lp1 += (x - lp1) * cM; lp2 += (lp1 - lp2) * cM; x = lp2 * (1 + 1.5 * std::pow(1 - tone, 3));
			}
			else if (type == bow || type == blow) {
				const double n = noise(); jt += (n - jt) * .0008; drift += (noise() - drift) * .00005;
				if (type == bow) {
					const double inc = std::clamp(f * (1 + jt * .25) / sr, .00001, .4); ph += inc; ph -= std::floor(ph); double saw = 2 * ph - 1; if (ph < inc) { const double t = ph / inc; saw -= t + t - t * t - 1; } else if (ph > 1 - inc) { const double t = (ph - 1) / inc; saw -= t * t + t + t + 1; }
					x = saw * .5 + n * (.04 + .9 * tone * tone) * (.35 + .65 * ph); lp1 += (x - lp1) * (1 - std::exp(-2 * pi * std::min(f * (.5 + 40 * tone * tone), nyq) / sr)); x = lp1;
				} else {
					const double fc = std::min(f * (1 + 11 * tone * tone), sr * .4), t = std::tan(pi * fc / sr), k = .22 + .5 * tone, a1 = 1 / (1 + t * (t + k)), v3 = n - ic2, v1 = a1 * (ic1 + t * v3), v2 = ic2 + t * v1; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
					lp1 += (n - lp1) * .15; x = (v1 * std::sqrt(k) * std::sqrt(2000 / (fc + 200)) + lp1 * .12 * tone) * .7 * std::pow(4.2, tone * tone * 1.1);
				}
				x *= env * (1 + std::clamp(drift * 60, -.35, .35));
			}
			double nb = 0; if (left > 0) { nb = noise() * burst * left / total; --left; } nl += (nb - nl) * cN; const double nf = tone < .5 ? nl : nb - nl; out[i] = x * g * va + nb + (nf - nb) * mixN;
		}
	}
	bool sounding() const { return (type == bow || type == blow) && env > 1e-4; }
private:
	static double hz(const Controls& c) { return std::clamp(440 * std::exp2((c.note + c.fm - 69) / 12), 8.0, 12000.0); } double noise() { return 2 * rng.GetDouble() - 1; }
	reson::Random rng; double sr = 48000, env = 0, hold = 0, ph = 0, pos = 1, lp1 = 0, lp2 = 0, f = 220, jt = 0, drift = 0, ic1 = 0, ic2 = 0, nl = 0, g = -1, vel = 1, left = 0, total = 1, burst = 0; int type = pluck; bool fresh = true;
};

// tre risonanze fisse: aria, tavola, fondo
struct Peak { double hz, q, gain; }; constexpr Peak kBody[4][3] { {}, { { 104, 7, 1.5 }, { 208, 9, 1.7 }, { 415, 6, 1.4 } }, { { 278, 10, .9 }, { 475, 9, 1.1 }, { 2600, 1.6, 1 } }, { { 160, 4, .9 }, { 590, 8, 1.2 }, { 1270, 8, .9 } } };
class Body
{
public:
	void prepare(double rate) { *this = {}; sr = rate; set(0); }
	void settle(const Controls& c, double t) { if (cur != c.body) set(c.body); mx = c.body ? c.amount : 0; trim = t; }      // voce ferma: subito al suo posto
	void render(const Controls& c, double t, double* l, double* r)
	{
		for (int i = 0; i < kBlock; ++i) {
			if (c.body != cur && mx < .001) set(c.body); const double to = c.body != cur || cur == 0 ? 0 : c.amount; mx += (to - mx) * .0015; if (to == 0 && mx < .0005) mx = 0; trim += (t - trim) * .0007;
			const double x[] { l[i] * trim, r[i] * trim }; double w[2] {}; if (cur) for (size_t k = 0; k < 3; ++k) for (size_t j = 0; j < 2; ++j) { auto* z = s[k][j]; const double v1 = a1[k] * (z[0] + g[k] * (x[j] - z[1])), v2 = z[1] + g[k] * v1; z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1]; w[j] += v1 * out[k]; }
			l[i] = x[0] + (w[0] - x[0] * .8) * mx; r[i] = x[1] + (w[1] - x[1] * .8) * mx;
		}
	}
	// guadagno in dB a una frequenza, per lo schermo
	static double response(int type, double amount, double f) { double re = 0, im = 0; if (type) for (const auto& p : kBody[type]) { const double u = p.q * (f / p.hz - p.hz / f), d = 1 + u * u; re += 2.2 * p.gain / d; im -= 2.2 * p.gain * u / d; } else amount = 0; re = 1 + (re - .8) * amount; im *= amount; return 10 * std::log10(re * re + im * im + 1e-6); }
private:
	void set(int type) { cur = type; for (size_t k = 0; k < 3; ++k) { for (auto& z : s[k]) z[0] = z[1] = 0; if (type) { const auto& p = kBody[type][k]; g[k] = std::tan(3.14159265358979 * std::min(p.hz / sr, .45)); a1[k] = 1 / (1 + g[k] * (g[k] + 1 / p.q)); out[k] = 2.2 * p.gain / p.q; } } }
	double sr = 48000, mx = 0, trim = 1, g[3] {}, a1[3] {}, out[3] {}, s[3][2][2] {}; int cur = 0;
};

class Core
{
public:
	std::array<double, kBlock> force {};                                   // l'ultimo blocco dell'eccitatore
	void prepare(double rate, uint32_t s) { sr = rate; seed = s; exciter.prepare(rate, s); body.prepare(rate); clear(); }
	// il risonatore si vuota, senza memoria nuova
	void clear() { again(*part); again(*synth); part->Init(memory.data(), sr); part->scramble(seed * 0x9e3779b9u); synth->Init(memory.data(), sr); part->set_polyphony(1); synth->set_polyphony(1); std::fill(memory.begin(), memory.end(), (uint16_t) 0); model = -1; }
	// un colpo: modello, eccitatore e Synth cambiano solo qui. true: quello che suonava si e' interrotto
	bool strike(const Controls& c, bool still) { const bool other = choose(c); now = true; auto k = c; k.exciter = type; if (c.synth) k.noise = 0; exciter.strike(k); if (still) body.settle(c, trim()); return other && ! still; }
	bool choose(const Controls& c)
	{
		const bool other = model >= 0 && (model != c.model || useSynth != c.synth); if (other || model < 0) { model = c.model; useSynth = c.synth; part->set_model((reson::ResonatorModel) model); synth->set_fx((reson::FxType) model); if (other) part->Clear(); } type = c.synth ? (int) pluck : c.exciter; return other;
	}
	void render(const Controls& c, double* out, double* aux)
	{
		auto k = c; k.exciter = type; exciter.render(k, gainOf(type, model, c.note), force.data()); std::array<double, kBlock> in = force; if (useSynth) in.fill(0);
		const reson::Patch p { std::clamp(c.structure, 0.0, .9995), std::clamp(c.brightness, 0.0, 1.0), std::clamp(c.damping, 0.0, 1.0), std::clamp(c.position, 0.0, 1.0) }; reson::PerformanceState s {}; s.internal_exciter = type == pluck; s.tonic = 12; s.note = c.note - 12; s.fm = c.fm; s.chord = (int) std::round(p.structure * (kChords - 1)); s.strum = now; now = false;
		if (useSynth) synth->Process(s, p, in.data(), out, aux, kBlock); else part->Process(s, p, in.data(), out, aux, kBlock);
		body.render(c, trim(), out, aux);
	}
	bool driven() const { return exciter.sounding(); } int playing() const { return model; } bool synthesizer() const { return useSynth; } int source() const { return type; }
private:
	template <class T> static void again(T& t) { t.~T(); new (&t) T(); }
	double trim() const { return type == bow ? kTrim[model] : 1; }
	std::unique_ptr<reson::Part> part = std::make_unique<reson::Part>(); std::unique_ptr<reson::StringSynthPart> synth = std::make_unique<reson::StringSynthPart>(); std::vector<uint16_t> memory = std::vector<uint16_t>(65536);
	Exciter exciter; Body body; double sr = 48000; uint32_t seed = 1; int model = -1, type = pluck; bool useSynth = false, now = false;
};
}
