// Cex ModalVoice: le otto voci comuni (dsp/mod/Voices.h), ognuna con i suoi eccitatori, il suo corpo e il suo riverbero (Model.h).
// Il motore lavora sempre a 48 kHz: cosi' la stessa nota dura uguale a ogni frequenza della DAW.
#pragma once
#include "../common/Rate.h"
#include "../mod/Voices.h"
#include "Model.h"

namespace cexmo {
enum Dest { dBow, dBlow, dStrike, dStrikeT, dGeometry, dBright, dDamping, dPosition, dPitch, dLevel, kDests };
struct Settings : cexmod::Play { int model = 0, material = 0; bool freeze = false; double wav = .8, geometry = .4, inharm = 0, buzz = .5; std::array<double, kPots> pot { 0, 0, .8, .2, .5, .5, .5, .5, .5, .4, .6, .5, .3, .6 }; };      // pot[pGeometry] e pot[pSpace] li riempie il motore
struct Wav { const float* data = nullptr; int n = 0; };      // un suono a 48 kHz che colpisce il corpo

struct Kit
{
	struct Osc { Model model; Controls c; std::vector<float> l, r; int pos = 0, fill = 0, body = 0, material = 0, quiet = 0, wav = -1; double at = 0, loud = 0, free = 0, tail = 1, wavLevel = 0, slip[2] {}, last[2] {}; std::array<double, kPots> mod {}; bool rest = true, fire = false, freeze = false; };
	struct Shown : cexmod::VoiceView { int model = 0, material = 0; double geometry = .4, bright = .6, damping = .5, position = .3, timbre = .5, hz = 261.6; };
	struct Extra {}; using Settings = cexmo::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; cexdsp::Resampler down; Wav wav;
public:
	static constexpr int kTrace = 8192; struct Trace { std::array<std::atomic<float>, kTrace> y; std::atomic<int> head { 0 }; } trace;      // l'ultima voce, a 48 kHz e prima del volume
	void setWav(Wav w) { wav = w; for (auto& v : voice) v.osc.wav = -1; }
	void prepare(double rate) { down.prepare(kRate, rate); for (auto& x : trace.y) x = 0; trace.head = 0; Base::prepare(rate); }
	void process(float* l, float* r, int n, const Settings& s, const cexmod::Clock& c)
	{
		const double p = peakL, q = peakR; Base::process(l, r, n, s, c); peakL = p; peakR = q;
		const auto top = [](float x) { return x > .7f ? .7f + .3f * std::tanh((x - .7f) / .3f) : x < -.7f ? -.7f + .3f * std::tanh((x + .7f) / .3f) : x; }; for (int i = 0; i < n; ++i) { l[i] = top(l[i]); r[i] = top(r[i]); peakL = std::max(peakL, (double) std::abs(l[i])); peakR = std::max(peakR, (double) std::abs(r[i])); }      // tante voci forti insieme: tetto morbido
	}
private:
	void setup(Kit::Osc& o, int i, double) { o.l.assign((size_t) down.taps() + kBlock * 8, 0); o.r = o.l; o.model.prepare((uint32_t) i + 1); o.body = o.material = 0; }
	void idle(Voice& v, const Settings&) { auto& o = v.osc; if (o.loud > 1e-4) { o.model.prepare((uint32_t) (&v - voice.data()) + 1); o.model.load(o.body, o.material); } std::fill(o.l.begin(), o.l.end(), 0.f); std::fill(o.r.begin(), o.r.end(), 0.f); o.pos = o.quiet = 0; o.fill = down.taps() / 2 - 1; o.at = o.loud = 0; o.rest = true; o.model.snap(); for (int c = 0; c < 2; ++c) o.slip[c] = o.last[c] = 0; }
	void ready(Voice& v, const Settings&, bool) { auto& o = v.osc; o.fire = true; o.free = 0; o.tail = 1; }
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; auto& c = o.c; c.pot = s.pot; if (v.ticks == 0) { const int b = std::clamp(s.model, 0, kModels - 1), t = b == modal ? std::clamp(s.material, 0, kMaterials - 1) : 0; if (b != o.body || t != o.material) { o.body = b; o.material = t; if (! o.rest) for (int k = 0; k < 2; ++k) o.slip[k] = o.last[k]; o.model.load(b, t); } }      // un altro corpo arriva con la prossima nota: quello che suona finisce da solo
		c.note = 69 + 12 * std::log2(v.to[0] / 440); c.strength = v.env.top(); c.pot[pGeometry] = o.material ? (s.inharm + 1) / 2 : s.geometry; o.freeze = s.freeze; c.pot[pSpace] = s.freeze ? kFrozen : s.pot[pSpace] * .98 * kFrozen; c.buzz = o.material == 8 ? s.buzz : 0; o.wavLevel = s.wav;
		o.mod[pBow] = m[dBow]; o.mod[pBlow] = m[dBlow]; o.mod[pStrike] = m[dStrike]; o.mod[pStrikeT] = m[dStrikeT]; o.mod[pGeometry] = m[dGeometry]; o.mod[pBright] = m[dBright]; o.mod[pDamping] = m[dDamping]; o.mod[pPosition] = m[dPosition];
	}
	void block(Voice& v)
	{
		auto& o = v.osc; auto& c = o.c; double y[2][kBlock]; float hit[kBlock];
		const bool low = o.fire && ! o.rest && c.gate; if (o.fire && o.rest) { c.gate = false; c.strike = nullptr; c.mod = o.mod; o.model.render(c, y[0], y[1]); }      // fra due note il tasto si alza: da ferma non si sente, se la voce suonava dura un terzo di millisecondo
		c.gate = ! low && (v.env.on || o.fire); if (o.fire && ! low) { if (wav.data) o.wav = 0; o.fire = false; } o.rest = false;
		for (size_t i = 0; i < kPots; ++i) c.mod[i] += (o.mod[i] - c.mod[i]) * .3;
		c.strike = nullptr; if (o.wav >= 0 && wav.data) { const auto g = (float) (o.wavLevel * c.strength * c.strength); for (int i = 0; i < kBlock; ++i) hit[i] = o.wav + i < wav.n ? wav.data[o.wav + i] * g : 0; o.wav += kBlock; if (o.wav >= wav.n) o.wav = -1; c.strike = hit; }
		o.model.render(c, y[0], y[1]); const double dt = kBlock / kRate; if (v.env.on || o.freeze) { o.free = 0; o.tail = std::min(1.0, o.tail + dt / .05); } else if ((o.free += dt) > 60) o.tail = std::max(0.0, o.tail - dt);      // un minuto dopo il tasto si spegne tutto
		if (o.fill + kBlock > (int) o.l.size()) { std::copy(o.l.begin() + o.pos, o.l.begin() + o.fill, o.l.begin()); std::copy(o.r.begin() + o.pos, o.r.begin() + o.fill, o.r.begin()); o.fill -= o.pos; o.pos = 0; }
		double p = 0; for (int k = 0; k < 2; ++k) { float* z = (k ? o.r : o.l).data() + o.fill; for (int i = 0; i < kBlock; ++i) { double& x = y[k][i]; x = x * o.tail + o.slip[k]; o.slip[k] *= .97; p = std::max(p, std::abs(x)); z[i] = (float) x; } o.last[k] = y[k][kBlock - 1]; } o.fill += kBlock; o.loud = p; o.quiet = v.env.on || p > 1e-4 ? 0 : o.quiet + 1;
		if (&v == &voice[(size_t) mods.newest]) { int h = trace.head.load(std::memory_order_relaxed); for (int i = 0; i < kBlock; ++i) { trace.y[(size_t) h].store((float) (.5 * (y[0][i] + y[1][i])), std::memory_order_relaxed); h = (h + 1) % kTrace; } trace.head.store(h, std::memory_order_release); }
	}
	double envelope(Voice& v, const Settings&, double, double, double) { auto& o = v.osc; v.env.v = std::max(std::min(1.0, 2 * o.loud), v.env.v * .9995); return 1; }      // la forza della nota va all'eccitatore, non al volume
	bool joins() const { return false; }
	bool over(const Voice& v) const { return ! v.env.on && v.osc.quiet * kBlock > .5 * kRate; }
	void sound(Voice& v, const double*, double, double* out)
	{
		auto& o = v.osc; while (o.pos + down.taps() > o.fill) block(v); out[0] = .5 * down.read(o.l.data() + o.pos, o.at); out[1] = .5 * down.read(o.r.data() + o.pos, o.at); o.at += down.step; const int k = (int) o.at; o.at -= k; o.pos += k;
	}
	void show(Kit::Shown& w, const Voice& v, const Settings&, const Sums&) { const auto& o = v.osc; w.model = o.body; w.material = o.material; w.geometry = o.model.value(pGeometry); w.bright = o.model.value(pBright); w.damping = o.model.value(pDamping); w.position = o.model.value(pPosition); w.timbre = o.model.value(pStrikeT); w.hz = v.to[0]; }
};
}
