// Cex ShapeOsc: le otto voci comuni (dsp/mod/Voices.h) con i 48 modelli di cex_instr_ShapeOsc, tutti con due comandi, Timbre e Color.
// Una voce suona una nota o un accordo di 2, 3 o 4 oscillatori. Ogni oscillatore lavora a 96 kHz e passa alla frequenza della DAW.
#pragma once
#include "../common/Rate.h"
#include "../mod/Voices.h"
#include "Model.h"

namespace cexso {
enum Dest { dModel, dTimbre, dColor, dPitch, dDecay, dRate, dBits, dDetune, dWidth, dLevel, kDests };
enum Mode { adsr, strike, drone };
constexpr int kCopies = 4, kChords = 14; constexpr double kRateLow = 500, kRateHigh = 48000, kDecayLow = 5, kDecayHigh = 8000, kDetune = 50;
struct Settings : cexmod::Play { int model = 0, scale = 0, root = 0, type = 4, size = 1, mode = adsr; double timbre = .4, color = .35, drift = 0, octave = 0, detune = 8, width = .6, rate = kRateHigh, bits = 16; };      // size 1: niente accordo

// semitoni, e gradi della scala quando ce n'e' una (90 e oltre: ottave)
struct Chord { const char* name; int semi[kCopies], degree[kCopies]; };
inline constexpr Chord kChord[kChords] {
	{ "Unison", { 0, 0, 0, 0 }, { 0, 0, 0, 0 } }, { "Octaves", { 0, 12, -12, 24 }, { 0, 101, 99, 102 } }, { "4ths", { 0, 5, 10, 15 }, { 0, 3, 6, 9 } }, { "5ths", { 0, 7, 14, 21 }, { 0, 4, 8, 12 } }, { "Major", { 0, 4, 7, 12 }, { 0, 2, 4, 101 } }, { "Minor", { 0, 3, 7, 12 }, { 0, 2, 4, 101 } }, { "Sus4", { 0, 5, 7, 12 }, { 0, 3, 4, 101 } },
	{ "Maj7", { 0, 4, 7, 11 }, { 0, 2, 4, 6 } }, { "Min7", { 0, 3, 7, 10 }, { 0, 2, 4, 6 } }, { "Dom7", { 0, 4, 7, 10 }, { 0, 2, 4, 6 } }, { "Maj9", { 0, 4, 11, 14 }, { 0, 2, 6, 8 } }, { "Min9", { 0, 3, 10, 14 }, { 0, 2, 6, 8 } }, { "6/9", { 0, 4, 9, 14 }, { 0, 2, 5, 8 } }, { "Min11", { 0, 3, 10, 17 }, { 0, 2, 6, 10 } } };
inline constexpr double kPan[kCopies + 1][kCopies] { {}, {}, { -1, 1 }, { 0, -1, 1 }, { -1 / 3., 1 / 3., -1, 1 } }, kSpread[kCopies + 1][kCopies] { {}, {}, { -1, 1 }, { 0, -1, 1 }, { 1 / 3., -1 / 3., -1, 1 } };
// quanti semitoni sopra la nota suona ogni oscillatore. Con una scala le note dell'accordo sono i suoi gradi
inline std::array<double, kCopies> chordOf(const Settings& s, int note)
{
	std::array<double, kCopies> o {}; if (s.size < 2) return o; const auto& c = kChord[std::clamp(s.type, 0, kChords - 1)]; const auto sc = scaleOf(s.scale);
	if (sc.size == 0 || s.type == 0) { for (size_t i = 0; i < kCopies; ++i) o[i] = c.semi[i] * (s.scale ? 1 : 1 + s.octave / 1200); return o; }
	const auto value = [&](int k) { const int q = (int) std::floor((double) k / sc.size); return 60 + s.root + q * 12 + sc.degree[k - q * sc.size] / 128.0; };
	const double p = note + s.transp; const int k0 = (int) std::floor((p - 60 - s.root) / 12) * sc.size; int best = k0 - 1; for (int k = k0; k <= k0 + sc.size; ++k) if (std::fabs(value(k) - p) < std::fabs(value(best) - p) - 1e-9) best = k;      // a pari distanza la nota piu' bassa
	for (size_t i = 0; i < kCopies; ++i) { const int d = c.degree[i]; o[i] = value(best + (d > 90 ? (d - 100) * sc.size : d)) - p; } return o;
}
inline double rateOf(double u) { return kRateLow * std::pow(kRateHigh / kRateLow, u); }
inline double placeOf(double hz) { return std::log(std::max(hz, kRateLow) / kRateLow) / std::log(kRateHigh / kRateLow); }
// meno campioni e meno bit: Rate tiene fermo un campione, Bits lo arrotonda. In cima alla corsa non fanno niente
struct Crush
{
	double phase = 1, l = 0, r = 0;
	void run(double& a, double& b, double hz, double bits, double sr) noexcept
	{
		const bool slow = hz < kRateHigh * .999, coarse = bits < 15.99; if (! slow && ! coarse) return; if (slow && hz < sr) { phase += hz / sr; if (phase < 1) { a = l; b = r; return; } phase -= std::floor(phase); }
		if (coarse) { const double q = std::exp2(bits - 1); a = std::round(a * q) / q; b = std::round(b * q) / q; } l = a; r = b;
	}
};

struct Kit
{
	struct Osc
	{
		std::array<Model, kCopies> copy; std::vector<float> l, r; int pos = 0, fill = 0, wide = 0, n = 1, scaleOn = 0, root = 0, model = 0; double at = 0; std::array<double, kCopies> left {}, right {}, toLeft {}, toRight {}, rel {}, relTo {}, relStep {}, tune {}, heat {}, goal {};
		double timbre = .4, color = .35, t = .4, c = .35, base = 60, drift = 0, cD = 0, hz = kRateHigh, bits = 16; bool fresh = true, fire = false; Crush crush;
	};
	struct Shown : cexmod::VoiceView { int model = 0; double timbre = .4, color = .35, hz = kRateHigh, bits = 16; };
	struct Extra { double base = 48000; }; using Settings = cexso::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; cexdsp::Resampler down; int F = 1, skip = 0, heatLeft = 0, mode = adsr; double pot = .06; uint32_t dice = 1;
public:
	// l'ultima voce, dopo Rate e Bits e prima del volume: per lo schermo
	static constexpr int kTrace = 8192; struct Trace { std::array<std::atomic<float>, kTrace> y; std::atomic<int> head { 0 }; } trace;
	void prepare(double rate) { F = cexdsp::factorFor(rate); down.prepare(kRate, rate); pot = 1 - std::exp(-cexmod::kStep / (.005 * rate)); dice = 1; skip = 0; heatLeft = 0; for (auto& x : trace.y) x = 0; trace.head = 0; Base::prepare(rate); view.base = rate / F; }
	void note(int n, double velocity, const Settings& s, const cexmod::Clock& c) { follow(s); if (s.mode != drone || velocity > 0) Base::note(n, velocity, s, c); }      // in Drone il tasto lasciato non ferma niente
	void process(float* l, float* r, int n, const Settings& s, const cexmod::Clock& c)
	{
		follow(s); const double p = peakL, q = peakR; Base::process(l, r, n, s, c); peakL = p; peakR = q;
		const auto top = [](float x) { return x > .7f ? .7f + .3f * std::tanh((x - .7f) / .3f) : x < -.7f ? -.7f + .3f * std::tanh((x + .7f) / .3f) : x; }; for (int i = 0; i < n; ++i) { l[i] = top(l[i]); r[i] = top(r[i]); peakL = std::max(peakL, (double) std::abs(l[i])); peakR = std::max(peakR, (double) std::abs(r[i])); }      // tante voci forti insieme: tetto morbido
	}
private:
	void follow(const Settings& s) { if (mode == drone && s.mode != drone) allOff(false); mode = s.mode; }
	double random() { dice = dice * 1664525u + 1013904223u; return (dice >> 8) / 16777216.0; }
	void setup(Kit::Osc& o, int v, double) { o.l.assign((size_t) down.taps() + 32 * 8, 0); o.r = o.l; for (int i = 0; i < kCopies; ++i) { o.copy[(size_t) i].prepare((uint32_t) (v * kCopies + i + 1) * 7919u); o.goal[(size_t) i] = o.heat[(size_t) i] = std::sin(6.283185307 * random()); } }
	void warm(Kit::Osc& o) { float x[kBlock]; Controls c; for (auto& m : o.copy) { c.note = 48 + 24 * random(); for (int k = 0; k < 12; ++k) m.render(c, x); } }      // ognuno parte da un punto diverso del suo ciclo
	void idle(Voice& v, const Settings&) { auto& o = v.osc; std::fill(o.l.begin(), o.l.end(), 0.f); std::fill(o.r.begin(), o.r.end(), 0.f); o.pos = 0; o.fill = down.taps() / 2 - 1; o.at = 0; o.wide = 0; o.crush = {}; o.fresh = true; }
	void ready(Voice& v, const Settings&, bool) { v.osc.fire = true; }
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; const double k = o.fresh ? 1 : pot; o.timbre += (s.timbre - o.timbre) * k; o.color += (s.color - o.color) * k; o.t = unit(o.timbre + m[dTimbre]); o.c = unit(o.color + m[dColor]); o.model = std::clamp((int) std::lround(s.model + (kModels - 1) * m[dModel]), 0, kModels - 1);
		o.base = 69 + 12 * std::log2(v.to[0] / 440); o.scaleOn = s.scale; o.root = s.root; o.drift = s.drift; o.n = std::clamp(s.size, 1, kCopies); const auto n = (size_t) o.n; const double ct = kDetune * unit(s.detune / kDetune + m[dDetune]) / 100, w = unit(s.width + m[dWidth]), g = 1 / std::sqrt((double) n);
		const auto rel = chordOf(s, v.note); for (size_t i = 0; i < kCopies; ++i) { if (rel[i] != o.relTo[i]) { o.relTo[i] = rel[i]; o.relStep[i] = std::fabs(rel[i] - o.rel[i]) * kStepTime() / std::max(.001, s.glide * .001); } const double d = o.relTo[i] - o.rel[i]; o.rel[i] = o.fresh || s.glide < 1 || std::fabs(d) <= o.relStep[i] ? o.relTo[i] : o.rel[i] + (d > 0 ? o.relStep[i] : -o.relStep[i]); o.tune[i] = kSpread[n][i] * ct; const double a = i < n ? kPan[n][i] * w : 0; o.toLeft[i] = i < n ? g * std::sqrt(1 - a) : 0; o.toRight[i] = i < n ? g * std::sqrt(1 + a) : 0; }
		if (o.fresh) { o.left = o.toLeft; o.right = o.toRight; o.fresh = false; }
		const double dm = m[dDecay] == 0 ? s.decay : kDecayLow * std::pow(kDecayHigh / kDecayLow, unit(std::log(std::max(s.decay, kDecayLow) / kDecayLow) / std::log(kDecayHigh / kDecayLow) + m[dDecay])); o.cD = 1 - std::exp(-5000 / (std::max(dm, 1.0) * sr));
		o.hz = m[dRate] == 0 ? s.rate : rateOf(unit(placeOf(s.rate) + m[dRate])); o.bits = 2 + 14 * unit((s.bits - 2) / 14 + m[dBits]);
	}
	double kStepTime() const { return cexmod::kStep / sr; }
	void block(Voice& v)
	{
		auto& o = v.osc; const int T = down.taps(); if (o.fill + kBlock > (int) o.l.size()) { std::copy(o.l.begin() + o.pos, o.l.begin() + o.fill, o.l.begin()); std::copy(o.r.begin() + o.pos, o.r.begin() + o.fill, o.r.begin()); o.fill -= o.pos; o.pos = 0; }
		float* l = o.l.data() + o.fill; float* r = o.r.data() + o.fill; std::fill_n(l, kBlock, 0.f); std::fill_n(r, kBlock, 0.f); if (o.wide > 0) --o.wide;
		for (size_t i = 0; i < kCopies; ++i) {
			const bool on = (int) i < o.n, silent = o.left[i] + o.right[i] < 1e-4; if (! on && silent) { o.left[i] = o.right[i] = 0; continue; }
			Controls c; c.model = o.model; c.scale = o.scaleOn; c.root = o.root; c.note = o.base + o.rel[i] + o.tune[i]; c.timbre = o.t; c.color = o.c; c.drift = .125 * o.drift * o.heat[i]; c.strike = o.fire || (on && silent); float x[kBlock]; o.copy[i].render(c, x);
			const double a = o.left[i], b = o.right[i]; o.left[i] += (o.toLeft[i] - a) * .1; o.right[i] += (o.toRight[i] - b) * .1; const auto da = (float) ((o.left[i] - a) / kBlock), db = (float) ((o.right[i] - b) / kBlock); auto ga = (float) a, gb = (float) b; for (int j = 0; j < kBlock; ++j) { l[j] += x[j] * (ga += da); r[j] += x[j] * (gb += db); } if (a != b || o.left[i] != o.right[i]) o.wide = T / kBlock + 3;
		}
		o.fire = false; o.fill += kBlock;
	}
	double envelope(Voice& v, const Settings& s, double kA, double, double cR)
	{
		if (s.mode == adsr || ! v.env.on) return v.env.tick(s, kA, v.osc.cD, cR); const double to = s.mode == drone ? 1 : v.env.top(), st = 1 / ((s.mode == drone ? .02 : .002) * sr); return v.env.v += std::clamp(to - v.env.v, -st, st);
	}
	bool joins() const { return mode != drone; }
	double pitchOf(double p, const Settings& s) const { return s.scale || s.octave == 0 ? p : 60 + (p - 60) * (1 + s.octave / 1200); }      // con una scala il motore riporta ogni altezza sui suoi gradi
	void sound(Voice& v, const double*, double e, double* out)
	{
		auto& o = v.osc; while (o.pos + down.taps() > o.fill) block(v); double a = .5 * down.read(o.l.data() + o.pos, o.at), b = o.wide > 0 ? .5 * down.read(o.r.data() + o.pos, o.at) : a; o.at += down.step; const int k = (int) o.at; o.at -= k; o.pos += k;
		a *= e; b *= e; o.crush.run(a, b, o.hz, o.bits, sr); const double g = e > 1e-7 ? 1 / e : 0; out[0] = a * g; out[1] = b * g;      // Rate e Bits lavorano dopo l'inviluppo, come nel device
		if (&v == &voice[(size_t) mods.newest] && --skip < 0) { skip = F - 1; const int h = trace.head.load(std::memory_order_relaxed); trace.y[(size_t) h].store((float) out[0], std::memory_order_relaxed); trace.head.store((h + 1) % kTrace, std::memory_order_release); }
	}
	// Drift: ogni oscillatore ha una sua temperatura, che cambia meta ogni 44 secondi circa e ci arriva altrettanto piano
	void each(int n) { for (heatLeft -= n; heatLeft <= 0; heatLeft += std::max(1, (int) (sr / 100))) for (auto& v : voice) for (size_t i = 0; i < kCopies; ++i) { if (random() < .01 / 43.7) v.osc.goal[i] = std::sin(6.283185307 * random()); v.osc.heat[i] += (v.osc.goal[i] - v.osc.heat[i]) * .01 / 43.7; } }
	void show(Kit::Shown& w, const Voice& v, const Settings&, const Sums&) { const auto& o = v.osc; w.model = o.model; w.timbre = o.t; w.color = o.c; w.hz = o.hz; w.bits = o.bits; }
};
}
