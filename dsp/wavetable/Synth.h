// Cex Wavetable: le otto voci comuni (dsp/mod/Voices.h) con la mappa di 64 onde di cex_instr_Wavetable.
// Una voce cammina sulla mappa: il punto X, Y, le modulazioni e un percorso (cerchio, linea, quadrato, otto, a caso); una o due copie, a distanza Offset.
#pragma once
#include "../common/Rate.h"
#include "../mod/Voices.h"
#include "Model.h"

namespace cexwt {
enum Dest { dX, dY, dSmooth, dOrbit, dSpeed, dOffset, dSquare, dBit, dPitch, dLevel, kDests };
enum Path { circle, line, square, eight, walk, kPaths };
constexpr int kCopies = 2; constexpr double kDetune = 50, kSlow = .01, kFast = 20, kSpeedSpan = 10.965784;      // 100% su Speed: tutta la corsa, in ottave
struct Settings : cexmod::Play { double x = .35, y = .6, smooth = 0, wave = 1, square = 0, bit = 0, orbit = .28, speed = .15, beats = 4, detune = 8, width = .7, offset = .15, octave = 0; int bank = 0, path = circle, copies = 2; bool snap = false, sync = false; };
struct Point { double x = 0, y = 0; };
struct Walk { Point from, to; };                                               // il tratto di Walk in corso
// un giro, p da 0 a 1, sulla mappa da -1 a 1 (dal gen~ di cex_instr_Wavetable)
inline Point pathAt(int path, double p, const Walk& w)
{
	const double t = p * 6.283185307179586, c = std::cos(t), s = std::sin(t); if (path == circle) return { c, -s }; if (path == line) return { c, .4 * c }; if (path == eight) return { s, .6 * std::sin(2 * t) };
	if (path == square) { const int q = std::min(3, (int) (p * 4)); const double f = p * 4 - q; return q == 0 ? Point { 1 - 2 * f, 1 } : q == 1 ? Point { -1, 1 - 2 * f } : q == 2 ? Point { -1 + 2 * f, -1 } : Point { 1, -1 + 2 * f }; }
	const double e = .5 - .5 * std::cos(p * 3.141592653589793); return { w.from.x + (w.to.x - w.from.x) * e, w.from.y + (w.to.y - w.from.y) * e };
}
// da -1..1 a 0..1, con Snap sull'onda piu' vicina
inline double placeOf(double v, bool snap) { const double u = std::clamp((v + 1) * .5, 0.0, 1.0); return snap ? std::round(u * 7) / 7 : u; }

struct Kit
{
	struct Osc
	{
		std::array<Model, kCopies> copy; std::vector<float> l, r; int pos = 0, fill = 0, wide = 0, bank = 0, want = 0; double at = 0, duck = 1; std::array<double, kCopies> left {}, right {}, toLeft {}, toRight {}, tune {}; std::array<Point, kCopies> place {};
		double x = 0, y = 0, smooth = 0, orbit = 0, sm = 0, base = 60, wave = 1, square = 0, bit = 0, lead = 0, lap = 0, hz = 0; std::array<double, 3> mix {}, toMix {}; long long turn = 0; Walk walk; bool fresh = true;
	};
	struct Shown : cexmod::VoiceView { std::array<Point, kCopies> place {}; double smooth = 0, square = 0, bit = 0, hz = 130.8, lap = 0, speed = .15; Walk walk; };
	struct Extra { double lap = 0, speed = .15; }; using Settings = cexwt::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; cexdsp::Resampler down; double pot = .06, lap = 0, lapHz = .15, beatStep = 0, lapBeats = 4; bool locked = false; uint32_t dice = 1;
public:
	void prepare(double rate) { down.prepare(kRate, rate); pot = 1 - std::exp(-cexmod::kStep / (.005 * rate)); dice = 1; lap = 0; Base::prepare(rate); }
	void process(float* l, float* r, int n, const Settings& s, const cexmod::Clock& c)
	{
		// il giro comune: a tempo segue la posizione della DAW, altrimenti va da solo
		lapBeats = std::max(s.beats, .01); locked = s.sync; lapHz = s.sync ? c.bps / lapBeats : std::clamp(s.speed, kSlow, kFast); if (s.sync) lap = c.beat / lapBeats; beatStep = lapHz / sr;
		const double p = peakL, q = peakR; Base::process(l, r, n, s, c); peakL = p; peakR = q; view.lap = lap; view.speed = lapHz;
		const auto top = [](float x) { return x > .7f ? .7f + .3f * std::tanh((x - .7f) / .3f) : x < -.7f ? -.7f + .3f * std::tanh((x + .7f) / .3f) : x; }; for (int i = 0; i < n; ++i) { l[i] = top(l[i]); r[i] = top(r[i]); peakL = std::max(peakL, (double) std::abs(l[i])); peakR = std::max(peakR, (double) std::abs(r[i])); }      // tante voci forti insieme: tetto morbido
	}
private:
	double random() { dice = dice * 1664525u + 1013904223u; return (dice >> 8) / 16777216.0; }
	Point near(const Point& a) { const double u = random(), v = random(); return { std::clamp(a.x + (u * 2 - 1) * .8, -1.0, 1.0), std::clamp(a.y + (v * 2 - 1) * .8, -1.0, 1.0) }; }
	void each(int n) { lap += beatStep * n; if (! locked && lap > 1e6) lap -= 1e6; }
	void setup(Kit::Osc& o, int, double) { o.l.assign((size_t) (down.taps() + kBlock * 16), 0); o.r = o.l; for (auto& m : o.copy) m.prepare(random()); o.walk.from = near({}); o.walk.to = near(o.walk.from); }      // ognuno parte da un punto diverso del suo ciclo
	void idle(Voice& v, const Settings&) { auto& o = v.osc; std::fill(o.l.begin(), o.l.end(), 0.f); std::fill(o.r.begin(), o.r.end(), 0.f); o.pos = 0; o.fill = down.taps() / 2 - 1; o.at = 0; o.wide = 0; o.lead = 0; o.fresh = true; }
	void ready(Voice&, const Settings&, bool) {}
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; const double k = o.fresh ? 1 : pot; const auto go = [k](double& a, double to) { a += (to - a) * k; }; go(o.x, 2 * s.x - 1); go(o.y, 2 * s.y - 1); go(o.smooth, s.smooth); go(o.orbit, s.orbit); go(o.wave, s.wave); go(o.square, s.square); go(o.bit, s.bit);
		// la voce segue il giro comune; con Speed modulato va avanti o resta indietro
		o.hz = lapHz * std::exp2(kSpeedSpan * m[dSpeed]); if (m[dSpeed] != 0) { o.hz = std::clamp(o.hz, kSlow, kFast); if (! o.fresh) o.lead += (o.hz - lapHz) * cexmod::kStep / sr; } o.lap = lap + o.lead; const double whole = std::floor(o.lap); if ((long long) whole != o.turn) { o.turn = (long long) whole; o.walk.from = o.walk.to; o.walk.to = near(o.walk.from); }
		const auto q = pathAt(s.path, o.lap - whole, o.walk); const double orbit = unit(o.orbit + m[dOrbit]), off = unit(s.offset + m[dOffset]);
		for (size_t i = 0; i < kCopies; ++i) { const double side = s.copies == 2 ? (i ? 1 : -1) : 0; o.place[i] = { placeOf(o.x + 2 * m[dX] + orbit * q.x + side * off, s.snap), placeOf(o.y + 2 * m[dY] + orbit * q.y, s.snap) }; o.tune[i] = side * s.detune / 100; const double g = s.copies == 2 ? .707106781 : i ? 0 : 1; o.toLeft[i] = g * std::sqrt(1 - side * s.width); o.toRight[i] = g * std::sqrt(1 + side * s.width); }
		o.sm = std::clamp(o.smooth + 2 * m[dSmooth], -1.0, 1.0); o.toMix = { o.wave, .5 * unit(o.square + m[dSquare]), .5 * unit(o.bit + m[dBit]) }; o.base = 69 + 12 * std::log2(v.to[0] / 440); o.want = std::clamp(s.bank, 0, kBanks - 1);
		if (o.fresh) { o.left = o.toLeft; o.right = o.toRight; o.mix = o.toMix; o.bank = o.want; o.duck = 1; for (auto& c : o.copy) c.jump(); o.fresh = false; }
	}
	void block(Voice& v)
	{
		auto& o = v.osc; const int T = down.taps(); if (o.fill + kBlock > (int) o.l.size()) { std::copy(o.l.begin() + o.pos, o.l.begin() + o.fill, o.l.begin()); std::copy(o.r.begin() + o.pos, o.r.begin() + o.fill, o.r.begin()); o.fill -= o.pos; o.pos = 0; }
		float* l = o.l.data() + o.fill; float* r = o.r.data() + o.fill; std::fill_n(l, kBlock, 0.f); std::fill_n(r, kBlock, 0.f); if (o.wide > 0) --o.wide;
		// cambiando banco la voce si abbassa per 4 ms, cambia e torna su
		const double d0 = o.duck; if (o.bank != o.want) { o.duck = std::max(0.0, o.duck - 1 / 12.0); if (o.duck == 0) { o.bank = o.want; for (auto& c : o.copy) c.jump(); } } else o.duck = std::min(1.0, o.duck + 1 / 12.0);
		std::array<double, 3> m0 = o.mix, dm; for (size_t j = 0; j < 3; ++j) { o.mix[j] += (o.toMix[j] - m0[j]) * .08; dm[j] = (o.mix[j] - m0[j]) / kBlock; }
		for (size_t i = 0; i < kCopies; ++i) {
			const double a = o.left[i], b = o.right[i]; o.left[i] += (o.toLeft[i] - a) * .08; o.right[i] += (o.toRight[i] - b) * .08; if (o.toLeft[i] == 0 && o.toRight[i] == 0 && a + b < 1e-5) { o.left[i] = o.right[i] = 0; continue; }
			float w[kBlock], q[kBlock], z[kBlock]; Controls c; c.bank = o.bank; c.freq = 440 * std::exp2((o.base + o.tune[i] - 69) / 12) / kRate; c.x = o.place[i].x; c.y = o.place[i].y; c.smooth = o.sm; o.copy[i].render(c, w, q, z);
			const double da = (o.left[i] * o.duck - a * d0) / kBlock, db = (o.right[i] * o.duck - b * d0) / kBlock; double ga = a * d0, gb = b * d0; for (int j = 0; j < kBlock; ++j) { const double y = w[j] * (m0[0] + dm[0] * j) + q[j] * (m0[1] + dm[1] * j) + z[j] * (m0[2] + dm[2] * j); l[j] += (float) (y * (ga += da)); r[j] += (float) (y * (gb += db)); }
			if (i) o.wide = T / kBlock + 3;
		}
		o.fill += kBlock;
	}
	double pitchOf(double p, const Settings& s) const { return s.octave == 0 ? p : 60 + (p - 60) * (1 + s.octave / 1200); }
	void sound(Voice& v, const double*, double, double* out)
	{
		auto& o = v.osc; while (o.pos + down.taps() > o.fill) block(v); out[0] = .5 * down.read(o.l.data() + o.pos, o.at); out[1] = o.wide > 0 ? .5 * down.read(o.r.data() + o.pos, o.at) : out[0]; o.at += down.step; const int k = (int) o.at; o.at -= k; o.pos += k;
	}
	void show(Kit::Shown& w, const Voice& v, const Settings&, const Sums&) { const auto& o = v.osc; w.place = o.place; w.smooth = o.sm; w.square = o.toMix[1] * 2; w.bit = o.toMix[2] * 2; w.hz = v.to[0]; w.lap = o.lap; w.speed = o.hz; w.walk = o.walk; }
};
}
