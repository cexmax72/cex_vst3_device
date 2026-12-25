// Cex Strings: le otto voci comuni (dsp/mod/Voices.h), ognuna con il suo eccitatore, la sua corda e la sua cassa (Core.h).
// Strum: con un valore diverso da zero le note di un accordo si raccolgono per 8 ms e partono una dopo l'altra, dal grave o dall'acuto.
#pragma once
#include "../common/Rate.h"
#include "../mod/Voices.h"
#include "Core.h"

namespace cexstr {
enum Dest { dStructure, dBrightness, dDamping, dPosition, dTone, dTime, dNoise, dBody, dPitch, dLevel, kDests };
struct Settings : cexmod::Play { int model = 0, exciter = 0, body = 0; bool synth = false; double structure = .25, brightness = .5, damping = .7, position = .25, tone = .5, time = .5, noise = 0, amount = .5, width = .7, strum = 0; };

struct Kit
{
	struct Osc { Core core; Controls c; std::array<double, kBlock> out {}, aux {}; std::array<cexdsp::Rate, 2> up; int at = kBlock, part = 0, quiet = 0, left = 0; double structure = 0, brightness = 0, damping = 0, position = 0, tone = 0, time = 0, amount = 0, width = 0, amp = 0, ampTo = 0, ampStep = 0, loud = 0, free = 0, tail = 1, slip[2] {}, last[2] {}; bool fresh = true, fire = false; };
	struct Shown : cexmod::VoiceView { double structure = .25, brightness = .5, damping = .7, position = .25, tone = .5, time = .5, amount = .5; int model = 0, exciter = 0; bool synth = false; };
	struct Extra { double base = 48000; }; using Settings = cexstr::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; int F = 1; double base = 48000, pot = .012;
	struct Wait { int note = 0; double velocity = 0; bool off = false; }; std::array<Wait, 64> wait {}; int waiting = 0; double until = 0; bool gathering = false, stepping = false;
public:
	static constexpr int kTrace = 4096; struct Trace { std::array<std::atomic<float>, kTrace> y; std::atomic<int> head { 0 }; } trace;      // l'ultima voce, prima del volume
	void prepare(double rate) { F = cexdsp::factorFor(rate); base = rate / F; pot = 1 - std::pow(1 - .012, 1.0 / F); for (auto& x : trace.y) x = 0; trace.head = 0; waiting = 0; gathering = stepping = false; Base::prepare(rate); view.base = base; }
	void allOff(bool now) { waiting = 0; gathering = stepping = false; Base::allOff(now); }
	void note(int n, double velocity, const Settings& s, const cexmod::Clock& c)
	{
		if (velocity <= 0) { for (int i = waiting; --i >= 0;) if (auto& w = wait[(size_t) i]; w.note == n && ! w.off) { w.off = true; return; } Base::note(n, 0, s, c); return; }
		if (std::abs(s.strum) < .5 && waiting == 0) { Base::note(n, velocity, s, c); return; }
		if (waiting < (int) wait.size()) wait[(size_t) waiting++] = { n, velocity, false }; if (! gathering && ! stepping) { gathering = true; until = .008 * sr; }
	}
	void process(float* l, float* r, int n, const Settings& s, cexmod::Clock c)
	{
		const double p = peakL, q = peakR; for (int d = 0; d < n;) {
			if ((gathering || stepping) && until <= 0) next(s, c); const int m = gathering || stepping ? std::min(n - d, std::max(1, (int) std::ceil(until))) : n - d; Base::process(l + d, r + d, m, s, c); if (gathering || stepping) until -= m; c.beat += c.bps / sr * m; d += m;
		}
		peakL = p; peakR = q; const auto top = [](float x) { return x > .7f ? .7f + .3f * std::tanh((x - .7f) / .3f) : x < -.7f ? -.7f + .3f * std::tanh((x + .7f) / .3f) : x; }; for (int i = 0; i < n; ++i) { l[i] = top(l[i]); r[i] = top(r[i]); peakL = std::max(peakL, (double) std::abs(l[i])); peakR = std::max(peakR, (double) std::abs(r[i])); }      // tante voci forti insieme: tetto morbido
	}
private:
	// la prossima nota dell'accordo
	void next(const Settings& s, const cexmod::Clock& c)
	{
		if (gathering) { gathering = false; stepping = true; const bool up = s.strum >= 0; for (int i = 1; i < waiting; ++i) for (int j = i; j > 0 && (up ? wait[(size_t) j].note < wait[(size_t) (j - 1)].note : wait[(size_t) j].note > wait[(size_t) (j - 1)].note); --j) std::swap(wait[(size_t) j], wait[(size_t) (j - 1)]); }
		if (waiting == 0) { stepping = false; return; } const Wait w = wait[0]; for (int i = 1; i < waiting; ++i) wait[(size_t) (i - 1)] = wait[(size_t) i]; --waiting; Base::note(w.note, w.velocity, s, c); if (w.off) Base::note(w.note, 0, s, c);
		until += std::max(s.voices == 1 ? 12.0 : 1.0, std::abs(s.strum)) * .001 * sr; if (waiting == 0) stepping = false;
	}
	void setup(Kit::Osc& o, int i, double) { for (auto& u : o.up) u.prepare(F); o.core.prepare(base, (uint32_t) i + 1); }
	void idle(Voice& v, const Settings&) { auto& o = v.osc; if (o.loud > 1e-4) o.core.clear(); o.loud = 0; o.fresh = true; o.at = kBlock; o.part = o.quiet = 0; for (int c = 0; c < 2; ++c) { o.slip[c] = o.last[c] = 0; if (F > 1) for (int i = 0; i < 49; ++i) o.up[(size_t) c].pushBase(0); } }
	void ready(Voice& v, const Settings&, bool) { v.osc.fire = true; v.osc.free = 0; v.osc.tail = 1; }
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; auto& c = o.c; const double k = o.fresh ? 1 : pot; const auto ease = [k](double& x, double to) { x += (to - x) * k; }; ease(o.structure, s.structure); ease(o.brightness, s.brightness); ease(o.damping, s.damping); ease(o.position, s.position); ease(o.tone, s.tone); ease(o.time, s.time); ease(o.amount, s.amount); ease(o.width, s.width);
		if (v.ticks == 0) { c.model = std::clamp(s.model, 0, kModels - 1); c.synth = s.synth; c.exciter = s.exciter; }      // un altro modello o eccitatore arriva con la prossima nota: quello che suona finisce da solo
		c.body = s.body; c.note = v.note; c.fm = 69 + 12 * std::log2(v.to[0] / 440) - v.note; c.structure = unit(o.structure + m[dStructure]); c.brightness = unit(o.brightness + m[dBrightness]); c.damping = unit(o.damping + m[dDamping]); c.position = unit(o.position + m[dPosition]);
		c.tone = unit(o.tone + m[dTone]); c.time = unit(o.time + m[dTime]); c.noise = unit(s.noise + m[dNoise]); c.amount = unit(o.amount + m[dBody]); v.to[1] = o.width; const bool inside = c.synth || c.exciter == pluck; c.force = inside ? 1 : v.env.top();      // il colpo interno ha una forza sola: li' la velocity regola il volume
		const double to = inside ? v.env.top() : 1; if (o.fresh) { o.amp = o.ampTo = to; o.left = 0; } else if (to != o.ampTo) { o.ampTo = to; o.left = std::max(1, (int) (.005 * sr)); o.ampStep = (to - o.amp) / o.left; }
		if (o.fresh) o.fresh = false;
	}
	void block(Voice& v)
	{
		auto& o = v.osc; auto& c = o.c; c.key = v.env.on; if (o.fire) { if (o.core.strike(c, o.loud == 0)) for (int k = 0; k < 2; ++k) o.slip[k] = o.last[k]; o.fire = false; } o.core.render(c, o.out.data(), o.aux.data()); o.at = 0;
		// chi non si spegne mai da solo: Synth con Damping quasi al massimo, o venti secondi dopo il tasto
		const double dt = kBlock / base; if (v.env.on) { o.free = 0; o.tail = std::min(1.0, o.tail + dt / .05); } else if (o.free += dt; o.free > 20 || (o.core.synthesizer() && c.damping > .975)) o.tail = std::max(0.0, o.tail - dt);
		double p = 0; for (size_t i = 0; i < kBlock; ++i) { double* y[] { &o.out[i], &o.aux[i] }; for (int k = 0; k < 2; ++k) { *y[k] = *y[k] * o.tail + o.slip[k]; o.slip[k] *= .97; p = std::max(p, std::abs(*y[k])); } } o.last[0] = o.out.back(); o.last[1] = o.aux.back(); o.loud = p; o.quiet = v.env.on || p > 1e-4 ? 0 : o.quiet + 1;
		if (&v == &voice[(size_t) mods.newest]) { int h = trace.head.load(std::memory_order_relaxed); for (size_t i = 0; i < kBlock; ++i) { trace.y[(size_t) h].store((float) (.5 * (o.out[i] + o.aux[i])), std::memory_order_relaxed); h = (h + 1) % kTrace; } trace.head.store(h, std::memory_order_release); }
	}
	double envelope(Voice& v, const Settings&, double, double, double) { auto& o = v.osc; if (o.left > 0) o.amp = --o.left ? o.amp + o.ampStep : o.ampTo; v.env.v = std::max(std::min(1.0, 2.5 * o.loud), v.env.v * .9995); return o.amp; }
	bool joins() const { return false; }
	bool over(const Voice& v) const { return ! v.env.on && v.osc.quiet * kBlock > .5 * base; }
	void sound(Voice& v, const double* x, double, double* out)
	{
		auto& o = v.osc; double y[2] {}; if (o.part == 0) { if (o.at >= kBlock) block(v); const auto i = (size_t) o.at++; const double a = (1 + x[1]) / 2, b = (1 - x[1]) / 2; y[0] = o.out[i] * a + o.aux[i] * b; y[1] = o.aux[i] * a + o.out[i] * b; if (F > 1) for (size_t k = 0; k < 2; ++k) o.up[k].pushBase((float) y[k]); }
		if (F > 1) { for (size_t k = 0; k < 2; ++k) y[k] = o.up[k].up(o.part); o.part = (o.part + 1) % F; } out[0] = y[0]; out[1] = y[1];
	}
	void show(Kit::Shown& w, const Voice& v, const Settings&, const Sums&) { const auto& c = v.osc.c; w.structure = c.structure; w.brightness = c.brightness; w.damping = c.damping; w.position = c.position; w.tone = c.tone; w.time = c.time; w.amount = c.amount; w.model = c.model; w.synth = c.synth; w.exciter = c.exciter; }
};
}
