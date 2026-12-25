// Cex Pulsar: le otto voci comuni (dsp/mod/Voices.h) con i treni di impulsi di cex_instr_Pulsar, da Curtis Roads, Microsound, cap. 4.
// Ogni voce ha tre treni, uno per formante. La velocita' del treno e' l'altezza (Tone) o un ritmo (Rhythm); ogni impulso e' un
// pulsaret: Cycles periodi di un'onda alla frequenza della formante, sotto un inviluppo. I comandi del timbro si leggono quando
// un impulso comincia: non fanno mai clic. Le regole sono quelle di pulsar.genexpr, con cui tests/pulsar_test fa il confronto.
#pragma once
#include "../common/genrt.h"
#include "../mod/Voices.h"
#include "Tables.h"

namespace cexpls {
enum Dest { dShift, dSpread, dVowel, dCycles, dOverlap, dBend, dRate, dRandom, dPitch, dLevel, kDests };
constexpr int kLog = 40; constexpr double kShiftSpan = 96, kRateLow = .1, kRateHigh = 60, divBeats[] { .0625, .125, 1 / 6.0, .25, 1 / 3.0, .5, 2 / 3.0, 1, 2, 4 };
struct Settings : cexmod::Play
{
	int wave = 0, env = 2; double cycles = 2, skew = 0, warp = 0, overlap = .5, vowel = 0, tone = 0; std::array<double, 3> freq { 420, 1100, 2600 }, gain { 1, .6, .35 }, pan { 0, -.3, .3 }; double shift = 0, spread = 1, track = .25, detune = .05;
	bool rhythm = false, sync = false, freeze = false; double rate = 8; int div = 5; double sweep = 0, time = 1000, jitter = 0; int burst = 4, rest = 0; double random = 0, channel = 0;
};
// un impulso gia' partito, per lo schermo: inizio e lunghezza in campioni, periodi dell'onda
struct Pulse { double at = 0, len = 0, cycles = 0; float gain = 0, l = 0, r = 0; long long n = -1; bool on = false; };
struct Train { std::array<std::array<Pulse, kLog>, 3> log; std::array<double, 3> hz {}; double now = 0, rate = 0, warp = 0, skew = 0, sr = 48000; long long n = 0; int cell = 0; };
// quello che un impulso legge quando parte
struct Shape { int wave = 0, env = 2; double cycles = 2, skew = 0, warp = 0, overlap = .5, vowel = 0, spread = 1, shift = 0, detune = 0, jitter = 0, random = 0, channel = 0; std::array<double, 3> octave { 8.7, 10.1, 11.3 }, gain {}, left {}, right {}; int burst = 4, rest = 0; bool freeze = false; };

struct Osc
{
	Shape c; Train view; std::array<const float*, kWaves> bank {}; gen::Noise noise;
	void prepare(double rate) { sr = view.sr = rate; edge = 6 * rate / 48000; for (int w = 0; w < kWaves; ++w) bank[(size_t) w] = shared().wave.data() + w * kBank; clear(); }
	void clear() { for (auto& f : grain) for (auto& g : f) g = {}; }      // una voce ferma non ha impulsi in corso
	void start() { for (auto& t : train) t = {}; for (auto& l : view.log) for (auto& p : l) p.n = -1; view.now = 0; view.n = 0; view.hz = {}; }
	// Rhythm con Sync: gli impulsi vanno verso la griglia della DAW
	void nudge(double beat, double div) { for (auto& t : train) { const double e = beat / div - t.ph; t.ph += .2 * (e - std::floor(e + .15)); } }
	void swap(const float* old, const float* now) { for (auto& f : grain) for (auto& g : f) if (g.len > 0 && g.w >= old && g.w < old + kBank) g.w = now + (g.w - old); }
	void tick(double rate, double* out) noexcept
	{
		view.rate = std::min(rate, .2 * sr); const double inc = view.rate / sr;
		for (int i = 0; i < 3; ++i) { auto& t = train[(size_t) i]; const double r = step(i, inc); t.ph += r; if (t.ph >= 1) { t.ph = std::min(1.0, t.ph - 1); fire(i, t.ph, r); } }
		const double pk = .5 + .45 * c.skew, bd = .95 * c.warp; double a = 0, b = 0;
		for (auto& f : grain) for (auto& g : f) if (g.len > 0) {
			if (g.age >= g.len) { g.len = 0; continue; }
			const double t = g.age / g.len, y = look(g.w, wrapped(g.cycles * (t + bd * t * (1 - t)))) * look(g.e, t < pk ? .5 * t / pk : .5 + .5 * (t - pk) / (1 - pk)), v = std::min(g.age, g.len - g.age) / edge, z = v < 1 ? y * v * v * (3 - 2 * v) : y;
			a += z * g.l; b += z * g.r; g.age += 1;
		}
		out[0] = a; out[1] = b; view.now += 1;
	}
	// gli impulsi che suonerebbero, senza suonarli
	void sketch(double rate, int count) { start(); view.rate = std::min(rate, .2 * sr); for (int k = 0; k < count; ++k) for (int i = 0; i < 3; ++i) { auto& t = train[(size_t) i]; view.now = t.when; const double r = step(i, view.rate / sr); fire(i, 0, r); t.when += 1 / step(i, view.rate / sr); } }
private:
	struct Run { double ph = 1, len = 1, when = 0; long long n = 0; }; struct Grain { double age = 0, len = 0, cycles = 0, l = 0, r = 0; const float *w = nullptr, *e = nullptr; };
	std::array<Run, 3> train; std::array<std::array<Grain, 4>, 3> grain; std::array<std::array<double, 2>, 16> dice {}; double sr = 48000, edge = 6;
	static double wrapped(double x) { return x - std::floor(x); }
	static double look(const float* t, double x) { x *= N; const int k = std::min(N - 1, (int) x); return t[k] + (t[k + 1] - t[k]) * (x - k); }
	double step(int i, double inc) const { return inc * (1 + (i - 1) * c.detune * .029) * train[(size_t) i].len; }
	void fire(int i, double ph, double r)
	{
		const auto k = (size_t) i; auto& t = train[k]; const long long n = t.n++; const auto m = (size_t) (n & 15); if (i == 0) { if (! c.freeze) { dice[m][0] = noise.noise(); dice[m][1] = .5 + .5 * noise.noise(); } } if (i == 1) view.n = n;
		t.len = 1 / (1 + .8 * c.jitter * dice[m][0]); auto& p = view.log[k][(size_t) (n % kLog)]; p = {}; p.n = n; p.at = view.now - ph / r; p.on = n % (c.burst + c.rest) < c.burst && dice[m][1] >= c.random; if (i == 1) view.cell = (int) (n % (c.burst + c.rest));
		double x = (c.octave[0] + c.octave[1] + c.octave[2]) / 3, g = c.gain[k]; x += (c.octave[k] - x) * c.spread;
		if (c.vowel > .001) { const double q = std::max(0.0, c.vowel - 1); const int j = std::min(3, (int) q); const double f = q - j, w = std::min(1.0, c.vowel); const auto &a = vowels()[(size_t) j], &b = vowels()[(size_t) (j + 1)]; x += (a.octave[k] + (b.octave[k] - a.octave[k]) * f - x) * w; g *= 1 + (a.gain[k] + (b.gain[k] - a.gain[k]) * f - 1) * w; }
		const double fd = std::clamp(std::exp2(x + c.shift), 20.0, .4 * sr) / sr, len = std::max(std::min(c.cycles / fd, (1 + 2.5 * c.overlap) / r), 2 * edge); view.hz[k] = fd * sr; p.len = len; p.cycles = len * fd; p.gain = (float) g; if (! p.on || ! (g > 0)) { p.on = false; return; }      // l'inviluppo si accorcia se il treno lascia meno posto
		g *= std::clamp(1 / std::sqrt(len * r), .5, 3.5); const bool odd = n & 1; const double l = c.left[k] * (odd ? 1 - c.channel : 1), rr = c.right[k] * (odd ? 1 : 1 - c.channel); p.l = (float) l; p.r = (float) rr;
		Grain* s = nullptr; double most = -1; for (auto& q : grain[k]) if (const double u = q.len > 0 ? q.age / q.len : 2; u > most) { most = u; s = &q; }      // un posto libero, o il piu' vicino alla fine
		const int level = std::clamp((int) std::ceil(2 * std::log2(256 * fd * (1 + std::abs(.95 * c.warp)) / .42)), 0, kLevels - 1); *s = { std::min(ph / r, 1.0), len, len * fd, g * l, g * rr, bank[(size_t) c.wave] + level * M, shared().env.data() + c.env * M };
	}
};
// uscita comune a tutte le voci: senza continua, Tone (piu' scuro o piu' chiaro intorno a 900 Hz), tetto morbido
struct Output
{
	void prepare(double rate) { *this = {}; dc = 1 - kTau * 12 / rate; lp = 1 - std::exp(-kTau * 900 / rate); }
	void tick(double& l, double& r, double tone) noexcept { smooth += (tone - smooth) * .002; if (std::abs(smooth - held) > 1e-7) { held = smooth; lo = std::pow(10, -9 * smooth / 20) * .6; hi = std::pow(10, 9 * smooth / 20) * .6; } l = side(0, l); r = side(1, r); }
private:
	double side(size_t i, double x) noexcept { const double y = gen::fixdenorm(x - x1[i] + dc * y1[i]); x1[i] = x; y1[i] = y; z[i] = gen::fixdenorm(z[i] + (y - z[i]) * lp); const double o = z[i] * lo + (y - z[i]) * hi; return o > .7 ? .7 + .3 * std::tanh((o - .7) / .3) : o < -.7 ? -.7 + .3 * std::tanh((o + .7) / .3) : o; }
	double dc = 1, lp = .1, smooth = 0, held = 0, lo = .6, hi = .6; std::array<double, 2> x1 {}, y1 {}, z {};
};
struct Kit { struct Osc : cexpls::Osc { double from = 0, to = 0; }; struct Shown : cexmod::VoiceView {}; struct Extra { Train now; }; using Settings = cexpls::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel; };
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; Output post; double beat = 0; const float* user = nullptr;
public:
	void prepare(double rate) { Base::prepare(rate); post.prepare(rate); setUser(user); }
	void setUser(const float* w) { const float* plain = shared().wave.data() + kUser * kBank; const float* now = w ? w : plain; for (auto& v : voice) { v.osc.swap(v.osc.bank[kUser], now); v.osc.bank[kUser] = now; } user = w; }
	void process(float* l, float* r, int n, const Settings& s, const cexmod::Clock& c)
	{
		const double a = peakL, b = peakR; beat = c.beat; perSample = c.bps / sr; Base::process(l, r, n, s, c); peakL = a; peakR = b;
		for (int i = 0; i < n; ++i) { double x = l[i], y = r[i]; post.tick(x, y, s.tone); l[i] = (float) x; r[i] = (float) y; peakL = std::max(peakL, std::abs(x)); peakR = std::max(peakR, std::abs(y)); }
	}
	static double rateOf(const Settings& s, double hz, double mod, double bps, double sweep) { return (s.rhythm ? s.sync ? bps / divBeats[s.div] : std::clamp(s.rate * std::pow(kRateHigh / kRateLow, mod), kRateLow, kRateHigh) : hz) * std::exp2(s.sweep * sweep); }
	// pitch: la nota, per Track; full: con Transp, bend e Pitch, che in Rhythm muovono le formanti
	static Shape shapeOf(const Settings& s, const Sums& m, double pitch, double full)
	{
		Shape c; c.wave = s.wave; c.env = s.env; c.cycles = std::clamp(s.cycles * std::pow(128, m[dCycles]), .5, 64.0); c.skew = s.skew; c.warp = std::clamp(s.warp + 2 * m[dBend], -1.0, 1.0); c.overlap = unit(s.overlap + m[dOverlap]); c.vowel = std::clamp(s.vowel + 5 * m[dVowel], 0.0, 5.0); c.spread = std::clamp(s.spread + 2 * m[dSpread], 0.0, 2.0);
		c.shift = (s.shift + kShiftSpan * m[dShift] + (s.rhythm ? full - 60 : s.track * (pitch - 60))) / 12; c.detune = s.detune; c.jitter = s.jitter; c.random = unit(s.random + m[dRandom]); c.channel = s.channel; c.burst = s.burst; c.rest = s.rest; c.freeze = s.freeze;
		for (size_t i = 0; i < 3; ++i) { c.octave[i] = std::log2(s.freq[i]); c.gain[i] = s.gain[i]; const double a = .25 * kPi * (1 + s.pan[i]); c.left[i] = std::cos(a); c.right[i] = std::sin(a); } return c;
	}
	// lo schermo prima della prima nota, o a voci ferme
	static Train sketch(const Settings& s, int note, double rate, double bps) { auto o = std::make_unique<Osc>(); o->prepare(rate); const double p = note + s.transp + s.fine / 100; o->c = shapeOf(s, {}, note, p); o->sketch(rateOf(s, 440 * std::exp2((p - 69) / 12), 0, bps, 0), kLog - 1); o->view.skew = s.skew; o->view.warp = s.warp; return o->view; }
private:
	double perSample = 0;
	void setup(Kit::Osc& o, int k, double rate) { o.noise.seed(0x9E3779B9u * (uint32_t) (2 * k + 1)); o.prepare(rate); }
	void idle(Voice& v, const Settings&) { v.osc.clear(); }
	void ready(Voice& v, const Settings&, bool) { v.osc.start(); }
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		const double se = std::max(0.0, 1 - v.ticks * cexmod::kStep / (std::max(s.time, 10.0) * .001 * sr)); v.to[1] = rateOf(s, v.to[0], m[dRate], perSample * sr, se); v.osc.c = shapeOf(s, m, v.pitch, 69 + 12 * std::log2(v.to[0] / 440));
		if (s.rhythm && s.sync && (s.sweep == 0 || se <= 0) && v.ticks > 0) v.osc.nudge(beat, divBeats[s.div]);
	}
	void sound(Voice& v, const double* x, double, double* o) { v.osc.tick(x[1], o); }
	void show(Kit::Shown&, const Voice&, const Settings&, const Sums&) {}
	void each(int n) { beat += perSample * n; }
	void watch() { const auto& v = voice[(size_t) mods.newest]; if (! v.live) return; view.now = v.osc.view; view.now.skew = v.osc.c.skew; view.now.warp = v.osc.c.warp; }
};
}
