// Cex Additive: le otto voci comuni (dsp/mod/Voices.h) con il motore a 32 armoniche (AdditiveEngine.h, generato dal gen~ del device M4L)
#pragma once
#include "../mod/Voices.h"
#include "AdditiveEngine.h"

namespace cexadd {
constexpr int N = 32;                                                     // armoniche
enum Dest { dMorph, dTilt, dOdd, dStretch, dPartials, dDamp, dWidth, dDrift, dPitch, dLevel, kDests };
struct Settings : cexmod::Play { double morph = 0, tilt = 0, odd = 0, stretch = 0, partials = N, damp = 0, width = 0, drift = 0, octave = 0; };
using Spectra = std::array<float, 2 * N>;                                 // 0-31 A, 32-63 B
struct Partials { std::array<float, N> level {}, freq {}; };
struct Kit
{
	struct Osc : AdditiveEngine { double turn = 0; }; struct Shown : cexmod::VoiceView { double morph = 0; }; struct Extra { Partials now; }; using Settings = cexadd::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;      // now: le armoniche della nota piu' nuova
};
class Synth : public cexmod::Poly<Synth, Kit>
{
public:
	Spectra spectra {};
private:
	friend class cexmod::Poly<Synth, Kit>; using E = AdditiveEngine;
	void setup(Kit::Osc& o, int k, double rate) { o.bind_w({ spectra.data(), 2 * N, 1 }); o.prepare(rate); o.m_seed = .05 + .11 * k; }      // ogni voce ha il suo Drift
	void idle(Voice&, const Settings&) {}
	// una voce ferma: un passo a riposo porta i livelli dove devono stare, poi la nota parte dalle fasi a zero. Una voce che suona ancora non azzera le fasi, cosi' non fa clic
	void ready(Voice& v, const Settings&, bool fresh)
	{
		auto& o = v.osc; if (fresh) { o.m_quiet = 100000; o.m_slept = 1; o.m_cnt = 0; const double in[] { v.to[0], 0, v.to[1], v.to[2], o.turn, 0 }; double q[2]; o.tick(in, q); } o.turn += 1;
	}
	static double pitchOf(double p, const Settings& s) { return 60 + (p - 60) * (1 + s.octave / 1200); }
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; o.set(E::p_morph, s.morph); o.set(E::p_tilt, s.tilt); o.set(E::p_oe, s.odd + 2 * m[dOdd]); o.set(E::p_stretch, s.stretch + 2 * m[dStretch]); o.set(E::p_partials, s.partials + (N - 1) * m[dPartials]); o.set(E::p_damp, s.damp + m[dDamp]); o.set(E::p_width, s.width + m[dWidth]); o.set(E::p_drift, std::clamp(s.drift + 20 * m[dDrift], 0.0, 20.0)); v.to[1] = m[dMorph]; v.to[2] = 2 * m[dTilt];
	}
	void sound(Voice& v, const double* x, double e, double* o) { const double in[] { x[0], 1, x[1], x[2], v.osc.turn, e }; v.osc.tick(in, o); }
	void show(Kit::Shown& w, const Voice&, const Settings& s, const Sums& m) { w.morph = unit(s.morph + m[dMorph]); }
	void watch() { const auto& v = voice[(size_t) mods.newest]; if (! v.live) return; auto& p = view.now; for (int k = 0; k < N; ++k) { p.level[(size_t) k] = (float) v.osc.m_gn.peek<gen::Interp::None, gen::Bound::Ignore>(k, 0); p.freq[(size_t) k] = (float) (v.osc.m_inc.peek<gen::Interp::None, gen::Bound::Ignore>(k, 0) * sr); } }
};
// le armoniche a riposo, senza modulazioni: per lo schermo quando non suona niente
inline Partials still(const Spectra& w, const Settings& s, double f, double sr)
{
	Partials p; for (int i = 0; i < N; ++i) { const double k = i + 1, a = w[(size_t) i], b = w[(size_t) (i + N)]; double v = (a + (b - a) * s.morph) * std::pow(k, 1.5 * s.tilt); if (i > 0) v *= i % 2 == 0 ? 1 - std::max(0.0, s.odd) : 1 - std::max(0.0, -s.odd); const double h = f * std::pow(k, 1 + .12 * s.stretch); v *= std::clamp(s.partials - i, 0.0, 1.0) * std::clamp((.45 * sr - h) / (.05 * sr), 0.0, 1.0); p.level[(size_t) i] = (float) v; p.freq[(size_t) i] = (float) h; } return p;
}
}
