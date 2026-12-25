// Cex HarmOsc: le otto voci comuni (dsp/mod/Voices.h) con i due dossi di cex_instr_HarmOsc.
// Una voce ha una o due copie; Main e Perm stanno ai due lati, Orbit e Walk muovono i dossi, Shuffle rimescola i livelli di Perm.
#pragma once
#include "../common/Rate.h"
#include "../mod/Voices.h"
#include "Model.h"

namespace cexho {
enum Dest { dB1, dB2, dShape, dMain, dPerm, dBit, dSub, dWidth, dPitch, dLevel, kDests };
constexpr int kCopies = 2, kSeeds = 1000; constexpr double kDetune = 50, kSlow = .01, kFast = 20, kShapeSpan = 1 - kShapeMin;
struct Settings : cexmod::Play { double b1 = .25, b2 = .6, shape = -.6, main = .4, perm = 1, bit = 0, sub = 0, orbit = .2, walk = 0, speed = .45, beats = 4, every = 0, detune = 12, width = .6, octave = 0; int mode = cexho::every, quality = 0, seed = 0, copies = 1; bool onNote = true, sync = false; };      // every: battiti fra un rimescolamento e l'altro, 0 = no
struct Kit
{
	struct Osc
	{
		std::array<Model, kCopies> copy; std::vector<float> l, r; int pos = 0, fill = 0, wide = 0, mode = every, want = every, quality = 0; double at = 0, duck = 1, base = 60; std::array<double, 2> bump {}, from {}, to {}; double b1 = 0, b2 = 0, sh = -.6, shape = -.6, orbit = 0, walk = 0, main = 0, perm = 0, bit = 0, sub = 0, width = 0; std::array<double, kCopies> tune {}, gain {}, toGain {};
		std::array<double, 6> mix {}, toMix {}; long long turn = 0; uint32_t draw = 0; Order order {}; bool fresh = true;      // mix: main sinistra e destra, perm sinistra e destra, 1-bit, sub
	};
	struct Shown : cexmod::VoiceView { double b1 = .25, b2 = .6, shape = -.6, main = 0, perm = 0, bit = 0, sub = 0, width = 0, hz = 130.8; Order order {}; };
	struct Extra { double lap = 0, speed = .45; int shuffles = 0; Order order {}; }; using Settings = cexho::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; cexdsp::Resampler down; double pot = .06, lap = 0, lapHz = .45, beatStep = 0, spot = 0, spotStep = 0, every = 0; bool locked = false; uint32_t dice = 1, notes = 0, tick = 0, seen = 0;
public:
	void prepare(double rate) { down.prepare(kRate, rate); pot = 1 - std::exp(-cexmod::kStep / (.005 * rate)); dice = 1; notes = 0; lap = 0; Base::prepare(rate); }
	void process(float* l, float* r, int n, const Settings& s, const cexmod::Clock& c)
	{
		// il giro comune: a tempo segue la posizione della DAW, altrimenti va da solo; Shuffle a tempo dipende solo dalla posizione, quindi si ripete uguale
		const double beats = std::max(s.beats, .01); locked = s.sync; lapHz = s.sync ? c.bps / beats : std::clamp(s.speed, kSlow, kFast); if (s.sync) lap = c.beat / beats; beatStep = lapHz / sr;
		spot = c.beat; spotStep = c.bps / sr; every = s.every; count(); const uint32_t now = numberOf(s, notes); if (now != seen) { seen = now; ++view.shuffles; } view.order = shuffled(s.mode, now);
		const double p = peakL, q = peakR; Base::process(l, r, n, s, c); peakL = p; peakR = q; view.lap = lap; view.speed = lapHz;
		const auto top = [](float x) { return x > .7f ? .7f + .3f * std::tanh((x - .7f) / .3f) : x < -.7f ? -.7f + .3f * std::tanh((x + .7f) / .3f) : x; }; for (int i = 0; i < n; ++i) { l[i] = top(l[i]); r[i] = top(r[i]); peakL = std::max(peakL, (double) std::abs(l[i])); peakR = std::max(peakR, (double) std::abs(r[i])); }      // tante voci forti insieme: tetto morbido
	}
private:
	uint32_t numberOf(const Settings& s, uint32_t draw) const { return (uint32_t) s.seed + (uint32_t) kSeeds * (s.onNote ? draw : tick); }
	double random() { dice = dice * 1664525u + 1013904223u; return (dice >> 8) / 16777216.0; }
	void count() { tick = every > 0 ? (uint32_t) (long long) std::floor(spot / every + 1e-9) + 1 : 0; }
	void each(int n) { spot += spotStep * n; count(); lap += beatStep * n; if (! locked && lap > 1e6) lap -= 1e6; }
	void setup(Kit::Osc& o, int, double) { o.l.assign((size_t) (down.taps() + kBlock * 16), 0); o.r = o.l; for (auto& m : o.copy) m.prepare(); for (auto* w : { &o.from, &o.to }) for (auto& x : *w) x = random() * 2 - 1; }
	void idle(Voice& v, const Settings&) { auto& o = v.osc; std::fill(o.l.begin(), o.l.end(), 0.f); std::fill(o.r.begin(), o.r.end(), 0.f); o.pos = 0; o.fill = down.taps() / 2 - 1; o.at = 0; o.wide = 0; for (auto& c : o.copy) c.restart(); o.fresh = true; }
	void ready(Voice& v, const Settings& s, bool) { auto& o = v.osc; o.draw = ++notes; o.order = shuffled(s.mode, numberOf(s, o.draw)); }
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; const double k = o.fresh ? 1 : pot; const auto go = [k](double& a, double to) { a += (to - a) * k; }; go(o.b1, s.b1); go(o.b2, s.b2); go(o.sh, s.shape); go(o.orbit, s.orbit); go(o.walk, s.walk); go(o.main, s.main); go(o.perm, s.perm); go(o.bit, s.bit); go(o.sub, s.sub); go(o.width, s.width);
		// Orbit: seno sul primo dosso, coseno sul secondo; Walk: a ogni giro un punto nuovo, diverso per ogni voce
		const double whole = std::floor(lap), p = lap - whole, e = .5 - .5 * std::cos(p * 3.141592653589793); if ((long long) whole != o.turn) { o.turn = (long long) whole; o.from = o.to; for (auto& x : o.to) x = random() * 2 - 1; }
		const std::array<double, 2> ring { std::sin(p * 6.283185307179586), std::cos(p * 6.283185307179586) }; for (size_t i = 0; i < 2; ++i) o.bump[i] = unit((i ? o.b2 : o.b1) + m[i ? dB2 : dB1] + .5 * o.orbit * ring[i] + .5 * o.walk * (o.from[i] + (o.to[i] - o.from[i]) * e));
		o.shape = std::clamp(o.sh + kShapeSpan * m[dShape], kShapeMin, 1.0); const double w = unit(o.width + m[dWidth]), a = std::sqrt(1 + w), b = std::sqrt(1 - w), x = unit(o.main + m[dMain]), y = unit(o.perm + m[dPerm]); o.toMix = { x * a, x * b, y * b, y * a, .5 * unit(o.bit + m[dBit]), .5 * unit(o.sub + m[dSub]) };
		for (size_t i = 0; i < kCopies; ++i) { o.tune[i] = s.copies == 2 ? (i ? 1 : -1) * s.detune / 100 : 0; o.toGain[i] = s.copies == 2 ? .707106781 : i ? 0 : 1; }
		o.base = 69 + 12 * std::log2(v.to[0] / 440); o.want = std::clamp(s.mode, 0, 2); o.quality = std::clamp(s.quality, 0, 2); o.order = shuffled(o.want, numberOf(s, o.draw));
		if (o.fresh) { o.draw = notes + 1; o.order = shuffled(o.want, numberOf(s, o.draw)); o.mix = o.toMix; o.gain = o.toGain; o.mode = o.want; o.duck = 1; for (auto& c : o.copy) { c.jump(); c.shuffle(o.order); } o.fresh = false; }
	}
	void block(Voice& v)
	{
		auto& o = v.osc; const int T = down.taps(); if (o.fill + kBlock > (int) o.l.size()) { std::copy(o.l.begin() + o.pos, o.l.begin() + o.fill, o.l.begin()); std::copy(o.r.begin() + o.pos, o.r.begin() + o.fill, o.r.begin()); o.fill -= o.pos; o.pos = 0; }
		float* l = o.l.data() + o.fill; float* r = o.r.data() + o.fill; std::fill_n(l, kBlock, 0.f); std::fill_n(r, kBlock, 0.f); if (o.wide > 0) --o.wide;
		// cambiando armoniche la voce si abbassa per 4 ms, cambia e torna su
		const double d0 = o.duck; if (o.mode != o.want) { o.duck = std::max(0.0, o.duck - 1 / 12.0); if (o.duck == 0) { o.mode = o.want; for (auto& c : o.copy) { c.jump(); c.shuffle(o.order); } } } else o.duck = std::min(1.0, o.duck + 1 / 12.0);
		const auto m0 = o.mix; std::array<double, 6> dm; for (size_t j = 0; j < 6; ++j) { o.mix[j] += (o.toMix[j] - m0[j]) * .08; dm[j] = (o.mix[j] - m0[j]) / kBlock; }
		for (size_t i = 0; i < kCopies; ++i) {
			const double a = o.gain[i]; o.gain[i] += (o.toGain[i] - a) * .08; if (o.toGain[i] == 0 && a < 1e-5) { o.gain[i] = 0; continue; }
			float w[kBlock], q[kBlock], z[kBlock], u[kBlock]; Controls c; c.mode = o.mode; c.quality = o.quality; c.freq = 440 * std::exp2((o.base + o.tune[i] - 69) / 12) / kRate; c.b1 = o.bump[0]; c.b2 = o.bump[1]; c.shape = o.shape; if (o.mode == o.want) o.copy[i].shuffle(o.order); o.copy[i].render(c, w, q, z, u);
			// la seconda copia ha i lati scambiati
			const double d = (o.gain[i] * o.duck - a * d0) / kBlock; double g = a * d0; float* e = i ? r : l; float* f = i ? l : r;
			for (int j = 0; j < kBlock; ++j) { g += d; const double c0 = z[j] * (m0[4] + dm[4] * j) + u[j] * (m0[5] + dm[5] * j); e[j] += (float) (g * (w[j] * (m0[0] + dm[0] * j) + q[j] * (m0[2] + dm[2] * j) + c0)); f[j] += (float) (g * (w[j] * (m0[1] + dm[1] * j) + q[j] * (m0[3] + dm[3] * j) + c0)); }
		}
		if (o.gain[1] > 0 || o.mix[0] != o.mix[1] || o.mix[2] != o.mix[3]) o.wide = T / kBlock + 3; o.fill += kBlock;
	}
	double pitchOf(double p, const Settings& s) const { return s.octave == 0 ? p : 60 + (p - 60) * (1 + s.octave / 1200); }
	void sound(Voice& v, const double*, double, double* out)
	{
		auto& o = v.osc; while (o.pos + down.taps() > o.fill) block(v); out[0] = .5 * down.read(o.l.data() + o.pos, o.at); out[1] = o.wide > 0 ? .5 * down.read(o.r.data() + o.pos, o.at) : out[0]; o.at += down.step; const int k = (int) o.at; o.at -= k; o.pos += k;
	}
	void show(Kit::Shown& w, const Voice& v, const Settings&, const Sums& m) { const auto& o = v.osc; w.b1 = o.bump[0]; w.b2 = o.bump[1]; w.shape = o.shape; w.main = unit(o.main + m[dMain]); w.perm = unit(o.perm + m[dPerm]); w.bit = o.toMix[4] * 2; w.sub = o.toMix[5] * 2; w.width = unit(o.width + m[dWidth]); w.hz = v.to[0]; w.order = o.order; }
};
}
