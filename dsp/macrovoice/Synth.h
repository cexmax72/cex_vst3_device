// Cex MacroVoice: le otto voci comuni (dsp/mod/Voices.h) con i 24 modelli di cex_instr_MacroVoice. Ogni modello ha gli stessi tre comandi,
// Harmonics, Timbre e Morph, un inviluppo interno e un "low pass gate": in Ping la nota suona da sola, in Hold dura quanto il tasto.
#pragma once
#include "../common/Rate.h"
#include "../mod/Voices.h"
#include "Model.h"

namespace cexmv {
enum Dest { dModel, dHarmonics, dTimbre, dMorph, dPitch, dFm, dDecay, dColour, dAux, dLevel, kDests };
struct Settings : cexmod::Play { int model = 0; double harmonics = .5, timbre = .5, morph = .5, fmEnv = 0, timbreEnv = 0, morphEnv = 0, ring = .5, colour = .5, aux = 0; bool hold = false; Settings() { velo = .8; } };
// quello che resta dell'inviluppo interno dopo t secondi; il volume scende in releaseOf secondi quando si lascia il tasto in Hold
inline double innerEnv(double ring, double t) { return std::pow(1 - 2 * 200.0 * kBlock / 48000 * std::exp2(-8 * ring), t * 48000 / kBlock); }
inline double releaseOf(double ring) { return .02 + 4 * ring * ring; }

struct Kit
{
	struct Osc
	{
		Model model; Controls c; std::array<double, kBlock> out {}, aux {}; cexdsp::Rate up; int at = kBlock, part = 0, quiet = 0, left = 0, seen = -1; double tail = 1, free = 0; double harmonics = .5, timbre = .5, morph = .5, cross = 0, amp = 0, ampTo = 0, ampStep = 0, level = 0, fall = 0, shift = 0, loud = 0; bool fresh = true, fire = false, down = false, gate = false;
	};
	struct Shown : cexmod::VoiceView { int model = 0; double harmonics = .5, timbre = .5, morph = .5, aux = 0, ring = .5; };
	struct Extra { double base = 48000; }; using Settings = cexmv::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; int F = 1; double base = 48000, pot = .012; uint32_t seeds = 1; bool holding = false;
public:
	// l'ultima voce, prima di Out/Aux e del volume: per lo schermo
	static constexpr int kTrace = 8192; struct Trace { std::array<std::array<std::atomic<float>, kTrace>, 2> y; std::atomic<int> head { 0 }; } trace;
	void prepare(double rate) { F = cexdsp::factorFor(rate); base = rate / F; pot = 1 - std::pow(1 - .012, 1.0 / F); seeds = 1; for (auto& t : trace.y) for (auto& x : t) x = 0; trace.head = 0; Base::prepare(rate); view.base = base; }
	void process(float* l, float* r, int n, const Settings& s, const cexmod::Clock& c)
	{
		holding = s.hold; const double p = peakL, q = peakR; Base::process(l, r, n, s, c); peakL = p; peakR = q;
		const auto top = [](float x) { return x > .7f ? .7f + .3f * std::tanh((x - .7f) / .3f) : x < -.7f ? -.7f + .3f * std::tanh((x + .7f) / .3f) : x; }; for (int i = 0; i < n; ++i) { l[i] = top(l[i]); r[i] = top(r[i]); peakL = std::max(peakL, (double) std::abs(l[i])); peakR = std::max(peakR, (double) std::abs(r[i])); }      // tante voci forti insieme: tetto morbido
	}
private:
	void setup(Kit::Osc& o, int, double) { o.up.prepare(F); clean(o); }
	void clean(Kit::Osc& o) { o.model.prepare(base, seeds++ * 7919u); o.loud = 0; o.down = false; }
	void idle(Voice& v, const Settings&) { auto& o = v.osc; if (o.loud > 1e-4 || o.down) clean(o); o.fresh = true; o.at = kBlock; o.part = o.quiet = 0; o.level = 0; if (F > 1) for (int i = 0; i < 49; ++i) o.up.pushBase(0); }
	void ready(Voice& v, const Settings&, bool) { v.osc.fire = v.osc.gate = true; }
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; auto& c = o.c; const double k = o.fresh ? 1 : pot; o.harmonics += (s.harmonics - o.harmonics) * k; o.timbre += (s.timbre - o.timbre) * k; o.morph += (s.morph - o.morph) * k; o.cross += (s.aux - o.cross) * k;
		if (v.ticks == 0) o.shift = v.sum[dModel];                          // il modello scelto da una modulazione cambia solo con una nota nuova
		c.model = std::clamp((int) std::lround(s.model + (kModels - 1) * o.shift), 0, kModels - 1); c.note = 69 + 12 * std::log2(v.to[0] / 440); c.harmonics = unit(o.harmonics + m[dHarmonics]); c.timbre = unit(o.timbre + m[dTimbre]); c.morph = unit(o.morph + m[dMorph]);
		c.fmEnv = std::clamp(s.fmEnv + m[dFm], -1.0, 1.0); c.timbreEnv = s.timbreEnv; c.morphEnv = s.morphEnv; c.decay = unit(s.ring + m[dDecay]); c.colour = unit(s.colour + m[dColour]); c.hold = s.hold; v.to[1] = unit(o.cross + m[dAux]);
		const double to = s.hold ? 1 : v.env.top(); if (o.fresh) { o.amp = o.ampTo = to; o.left = 0; o.fresh = false; } else if (to != o.ampTo) { o.ampTo = to; o.left = std::max(1, (int) (.005 * sr)); o.ampStep = (to - o.amp) / o.left; }
	}
	void block(Voice& v)
	{
		auto& o = v.osc; auto& c = o.c; if (o.fire && c.model != o.seen && ! o.down) { c.trigger = false; c.level = 0; o.model.render(c, o.out.data(), o.aux.data()); } o.seen = c.model; c.level = o.level;      // un modello nuovo parte da fermo: il suo primo scatto non si sente
		const bool again = o.fire && o.down; c.trigger = o.fire ? ! again : v.env.on; if (! again) o.fire = false;      // una nota nuova su una voce tenuta: prima un blocco con il tasto su
		o.down = c.trigger; o.model.render(c, o.out.data(), o.aux.data()); o.at = 0; const double step = kBlock / base; if (v.env.on) { o.tail = 1; o.free = 0; } else if (o.free += step; c.model == kModels - 1 || o.free > 20) o.tail = std::max(0.0, o.tail - step / releaseOf(c.decay));      // Chiptune da solo non si spegne mai: scende quando si lascia il tasto
		if (o.tail < 1) for (size_t i = 0; i < kBlock; ++i) { o.out[i] *= o.tail; o.aux[i] *= o.tail; }
		double p = 0; for (int i = 0; i < kBlock; ++i) p = std::max(p, std::max(std::abs(o.out[(size_t) i]), std::abs(o.aux[(size_t) i]))); o.loud = p; o.quiet = v.env.on || p > 1e-4 ? 0 : o.quiet + 1;
		if (o.gate != v.env.on) { o.gate = v.env.on; o.fall = o.level / releaseOf(c.decay); } const double dt = step, top = v.env.top(); if (! v.env.on) o.level = std::max(0.0, o.level - o.fall * dt); else o.level = o.level < top ? std::min(top, o.level + top / .003 * dt) : std::max(top, o.level - dt / .003);
		if (&v == &voice[(size_t) mods.newest]) { int h = trace.head.load(std::memory_order_relaxed); for (size_t i = 0; i < kBlock; ++i) { trace.y[0][(size_t) h].store((float) o.out[i], std::memory_order_relaxed); trace.y[1][(size_t) h].store((float) o.aux[i], std::memory_order_relaxed); h = (h + 1) % kTrace; } trace.head.store(h, std::memory_order_release); }
	}
	double envelope(Voice& v, const Settings&, double, double, double) { auto& o = v.osc; if (o.left > 0) o.amp = --o.left ? o.amp + o.ampStep : o.ampTo; v.env.v = std::max(std::min(1.0, 2.5 * o.loud), v.env.v * .9995); return o.amp; }
	bool joins() const { return false; }
	bool over(const Voice& v) const { return ! v.env.on && v.osc.quiet * kBlock > .5 * base; }
	void sound(Voice& v, const double* x, double, double* out)
	{
		auto& o = v.osc; double y = 0; if (o.part == 0) { if (o.at >= kBlock) block(v); const auto i = (size_t) o.at++; y = .5 * (o.out[i] + x[1] * (o.aux[i] - o.out[i])); if (F > 1) o.up.pushBase((float) y); } if (F > 1) { y = o.up.up(o.part); o.part = (o.part + 1) % F; } out[0] = out[1] = y;
	}
	void show(Kit::Shown& w, const Voice& v, const Settings&, const Sums&) { const auto& c = v.osc.c; w.model = c.model; w.harmonics = c.harmonics; w.timbre = c.timbre; w.morph = c.morph; w.aux = v.to[1]; w.ring = c.decay; }
};
}
