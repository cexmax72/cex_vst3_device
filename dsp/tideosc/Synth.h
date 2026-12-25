// Cex TideOsc: le otto voci comuni (dsp/mod/Voices.h) con l'onda a due pendenze di cex_instr_TideOsc.
// Una voce e' un'onda sola (Off), un accordo di quattro oscillatori in rapporti giusti (Chord) o quattro copie sfasate della stessa onda (Phase).
#pragma once
#include "../common/Rate.h"
#include "../mod/Voices.h"
#include "Model.h"

namespace cexto {
enum Dest { dShape, dSlope, dSmooth, dShift, dDetune, dWidth, dAttack, dDecay, dPitch, dLevel, kDests };
enum Out { single, chord, phase };
constexpr int kLanes = 4, kSets = 21; constexpr double kDetune = 50, kShift = 10, kAttackLow = 1, kAttackHigh = 5000, kDecayLow = 5, kDecayHigh = 8000;
struct Settings : cexmod::Play { double shape = .5, slope = .35, smooth = .6, shift = 4, detune = 6, width = .6, octave = 0; int out = phase; };

// tides2/poly_slope_generator.cc, audio_ratio_table_ (Copyright 2017 Emilie Gillet, licenza MIT): gli accordi di Shift, da -10 a +10
struct Set { const char* name; double ratio[kLanes]; };
inline constexpr Set kSet[kSets] {
	{ "C-C-C-C", { 1, 1 / 2., 1 / 4., 1 / 8. } }, { "C-C-F-Ab", { 1, 1 / 2., 1 / 3., 1 / 5. } }, { "C-C-F-C", { 1, 1 / 2., 1 / 3., 1 / 4. } }, { "C-F-Bb-Eb", { 1, 2 / 3., 4 / 9., 8 / 27. } }, { "C-F-C-F", { 1, 2 / 3., 1 / 2., 1 / 3. } }, { "C-G-F-C", { 1, 3 / 4., 2 / 3., 1 / 2. } }, { "C-Ab-F-C", { 1, 64 / 81., 2 / 3., 1 / 2. } },
	{ "C-Ab-G-F", { 1, 64 / 81., 3 / 4., 2 / 3. } }, { "C-Bb-Ab-F", { 1, 8 / 9., 64 / 81., 2 / 3. } }, { "Unison flat", { 1, 108 / 109., 78 / 79., 52 / 53. } }, { "Unison", { 1, 1, 1, 1 } }, { "Unison sharp", { 1, 110 / 109., 80 / 79., 54 / 53. } }, { "C-D-E-G", { 1, 9 / 8., 81 / 64., 3 / 2. } }, { "C-E-F-G", { 1, 81 / 64., 4 / 3., 3 / 2. } },
	{ "C-E-G-C", { 1, 81 / 64., 3 / 2., 2 } }, { "C-F-G-C", { 1, 4 / 3., 3 / 2., 2 } }, { "C-G-C-G", { 1, 3 / 2., 2, 3 } }, { "C-G-D-A", { 1, 3 / 2., 9 / 4., 27 / 8. } }, { "C-C-G-C", { 1, 2, 3, 4 } }, { "C-C-G-E", { 1, 2, 3, 5 } }, { "C-C-C-C", { 1, 2, 4, 8 } } };
inline constexpr double kSpread[kLanes] { 1 / 3., -1 / 3., -1, 1 }, kFan[kLanes] { -1, -1 / 3., 1 / 3., 1 };      // Chord: posto in stereo -1/3, 1/3, -1, 1; Phase: a ventaglio
inline constexpr double kPan[kLanes] { -1 / 3., 1 / 3., -1, 1 };
inline double turnOf(double shift, int lane) { return -lane * shift / 60; }      // Phase: 6 gradi fra le copie per ogni passo di Shift
inline double logPlace(double v, double lo, double hi) { return std::log(std::clamp(v, lo, hi) / lo) / std::log(hi / lo); }

struct Kit
{
	struct Osc
	{
		std::array<Model, kLanes> copy; std::vector<float> l, r; int pos = 0, fill = 0, wide = 0, set = 10, out = phase, want = phase; double at = 0, duck = 1; std::array<double, kLanes> left {}, right {}, toLeft {}, toRight {}, rel {}, relTo {}, relStep {}, tune {};
		double shape = .5, slope = .5, smooth = .5, shift = 0, sh = .5, sl = .5, sm = .5, base = 60, kA = 0, cD = 0, w = .6, ct = 0; bool fresh = true;
	};
	struct Shown : cexmod::VoiceView { double shape = .5, slope = .5, smooth = .5, shift = 0, hz = 130.8, detune = 0; int set = 10; };
	struct Extra {}; using Settings = cexto::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; cexdsp::Resampler down; double pot = .06; uint32_t dice = 1;
public:
	void prepare(double rate) { down.prepare(kRate, rate); pot = 1 - std::exp(-cexmod::kStep / (.005 * rate)); dice = 1; Base::prepare(rate); }
	void process(float* l, float* r, int n, const Settings& s, const cexmod::Clock& c)
	{
		const double p = peakL, q = peakR; Base::process(l, r, n, s, c); peakL = p; peakR = q;
		const auto top = [](float x) { return x > .7f ? .7f + .3f * std::tanh((x - .7f) / .3f) : x < -.7f ? -.7f + .3f * std::tanh((x + .7f) / .3f) : x; }; for (int i = 0; i < n; ++i) { l[i] = top(l[i]); r[i] = top(r[i]); peakL = std::max(peakL, (double) std::abs(l[i])); peakR = std::max(peakR, (double) std::abs(r[i])); }      // tante voci forti insieme: tetto morbido
	}
private:
	double random() { dice = dice * 1664525u + 1013904223u; return (dice >> 8) / 16777216.0; }
	void setup(Kit::Osc& o, int, double) { o.l.assign((size_t) (down.taps() + kBlock * 32), 0); o.r = o.l; for (auto& m : o.copy) m.prepare(); }
	void warm(Kit::Osc& o) { float x[kOuts][kBlock]; Controls c; c.outs = kOuts; for (auto& m : o.copy) { c.freq = .2 * random(); for (int k = 0; k < 5; ++k) m.render(c, x); } }      // ognuno parte da un punto diverso del suo ciclo
	void idle(Voice& v, const Settings&) { auto& o = v.osc; std::fill(o.l.begin(), o.l.end(), 0.f); std::fill(o.r.begin(), o.r.end(), 0.f); o.pos = 0; o.fill = down.taps() / 2 - 1; o.at = 0; o.wide = 0; o.fresh = true; }
	void ready(Voice&, const Settings&, bool) {}
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; const double k = o.fresh ? 1 : pot; o.shape += (s.shape - o.shape) * k; o.slope += (s.slope - o.slope) * k; o.smooth += (s.smooth - o.smooth) * k; o.sh = unit(o.shape + m[dShape]); o.sl = unit(o.slope + m[dSlope]); o.sm = unit(o.smooth + m[dSmooth]);
		const double sh = std::clamp(s.shift + 2 * kShift * m[dShift], -kShift, kShift); o.shift += (sh - o.shift) * k; if (o.fresh || m[dShift] == 0 || std::fabs(sh + 10 - o.set) > .6) o.set = std::clamp((int) std::lround(sh + 10), 0, kSets - 1);
		o.base = 69 + 12 * std::log2(v.to[0] / 440); o.w = unit(s.width + m[dWidth]); o.ct = kDetune * unit(s.detune / kDetune + m[dDetune]); o.want = std::clamp(s.out, 0, 2); if (o.fresh) { o.out = o.want; o.duck = 1; }
		for (size_t i = 0; i < kLanes; ++i) {
			const double rel = o.out == chord ? 12 * std::log2(kSet[o.set].ratio[i]) * (1 + s.octave / 1200) : 0; if (rel != o.relTo[i]) { o.relTo[i] = rel; o.relStep[i] = std::fabs(rel - o.rel[i]) * cexmod::kStep / sr / std::max(.001, s.glide * .001); } const double d = o.relTo[i] - o.rel[i]; o.rel[i] = o.fresh || s.glide < 1 || std::fabs(d) <= o.relStep[i] ? o.relTo[i] : o.rel[i] + (d > 0 ? o.relStep[i] : -o.relStep[i]); o.tune[i] = o.out == chord ? kSpread[i] * o.ct / 100 : 0;
			if (o.out == single) o.toLeft[i] = o.toRight[i] = i == 0 ? 1 : 0; else if (o.out == chord) { o.toLeft[i] = .5 * std::sqrt(1 - kPan[i] * o.w); o.toRight[i] = .5 * std::sqrt(1 + kPan[i] * o.w); } else { const double a = (1 + kFan[i] * o.w) * .785398163; o.toLeft[i] = .353553391 * std::cos(a); o.toRight[i] = .353553391 * std::sin(a); }
		}
		if (o.fresh) { o.left = o.toLeft; o.right = o.toRight; for (auto& c : o.copy) c.jump(); o.fresh = false; }
		const auto time = [](double ms, double sum, double lo, double hi) { return sum == 0 ? ms : lo * std::pow(hi / lo, unit(logPlace(ms, lo, hi) + sum)); }; o.kA = 1000 / (std::max(time(s.attack, m[dAttack], kAttackLow, kAttackHigh), .5) * sr); o.cD = 1 - std::exp(-5000 / (std::max(time(s.decay, m[dDecay], kDecayLow, kDecayHigh), 1.0) * sr));
	}
	void block(Voice& v)
	{
		auto& o = v.osc; const int T = down.taps(); if (o.fill + kBlock > (int) o.l.size()) { std::copy(o.l.begin() + o.pos, o.l.begin() + o.fill, o.l.begin()); std::copy(o.r.begin() + o.pos, o.r.begin() + o.fill, o.r.begin()); o.fill -= o.pos; o.pos = 0; }
		float* l = o.l.data() + o.fill; float* r = o.r.data() + o.fill; std::fill_n(l, kBlock, 0.f); std::fill_n(r, kBlock, 0.f); if (o.wide > 0) --o.wide;
		// cambiando uscita la voce si abbassa per 4 ms, cambia e torna su
		const double d0 = o.duck; if (o.out != o.want) { o.duck = std::max(0.0, o.duck - 1 / 24.0); if (o.duck == 0) swap(o); } else o.duck = std::min(1.0, o.duck + 1 / 24.0);
		float x[kLanes][kOuts][kBlock]; Controls c; c.shape = o.sh; c.slope = o.sl; c.smooth = o.sm;
		for (size_t i = 0; i < (o.out == chord ? kLanes : 1); ++i) { c.freq = 440 * std::exp2((o.base + o.rel[i] + o.tune[i] - 69) / 12) / kRate; c.outs = o.out == phase ? kOuts : 1; c.shift = o.out == phase ? .5 + o.shift * .025 : .5; o.copy[i].render(c, x[i]); }
		for (size_t i = 0; i < (o.out == single ? 1 : kLanes); ++i) {
			const float* y = o.out == phase ? x[0][i] : x[i][0]; const double a = o.left[i], b = o.right[i]; o.left[i] += (o.toLeft[i] - a) * .04; o.right[i] += (o.toRight[i] - b) * .04;
			const auto da = (float) ((o.left[i] * o.duck - a * d0) / kBlock), db = (float) ((o.right[i] * o.duck - b * d0) / kBlock); auto ga = (float) (a * d0), gb = (float) (b * d0); for (int j = 0; j < kBlock; ++j) { l[j] += y[j] * (ga += da); r[j] += y[j] * (gb += db); } if (o.out != single) o.wide = T / kBlock + 3;
		}
		o.fill += kBlock;
	}
	// il primo oscillatore continua; gli altri riprendono i comandi di adesso
	void swap(Kit::Osc& o)
	{
		o.out = o.want; for (size_t i = 1; i < kLanes; ++i) o.copy[i].jump();
		for (size_t i = 0; i < kLanes; ++i) { o.rel[i] = o.relTo[i] = o.out == chord ? 12 * std::log2(kSet[o.set].ratio[i]) : 0; o.tune[i] = 0; o.left[i] = o.right[i] = o.out == single ? (i == 0 ? 1 : 0) : o.out == chord ? .5 : .25; }
	}
	double envelope(Voice& v, const Settings& s, double, double, double cR) { return v.env.tick(s, v.osc.kA, v.osc.cD, cR); }
	double pitchOf(double p, const Settings& s) const { return s.octave == 0 ? p : 60 + (p - 60) * (1 + s.octave / 1200); }
	void sound(Voice& v, const double*, double, double* out)
	{
		auto& o = v.osc; while (o.pos + down.taps() > o.fill) block(v); out[0] = .5 * down.read(o.l.data() + o.pos, o.at); out[1] = o.wide > 0 ? .5 * down.read(o.r.data() + o.pos, o.at) : out[0]; o.at += down.step; const int k = (int) o.at; o.at -= k; o.pos += k;
	}
	void show(Kit::Shown& w, const Voice& v, const Settings&, const Sums&) { const auto& o = v.osc; w.shape = o.sh; w.slope = o.sl; w.smooth = o.sm; w.shift = o.shift; w.set = o.set; w.hz = v.to[0]; w.detune = o.ct; }
};
}
