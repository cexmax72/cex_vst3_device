// Cex Gendy: le otto voci comuni (dsp/mod/Voices.h) con il poligono di Xenakis (GendyEngine.h, generato dal gen~ del device M4L)
#pragma once
#include "../mod/Voices.h"
#include "GendyEngine.h"

namespace cexgendy {
constexpr int N = 32, kLaws = 7;                                          // punti al massimo, leggi casuali
enum Dest { dAmp, dDur, dSpread, dMirror, dLine, dCurve, dStep, dSaw, dPitch, dLevel, kDests };
constexpr double kSpreadSpan = 24, kMirrorLow = .1;
struct Settings : cexmod::Play { int points = 12, alaw = 1, dlaw = 0; double astep = .15, dstep = .1, spread = 2, mirror = 1, line = 1, curve = 0, step = 0, saw = 0, sub = 0; bool second = true, low = false, sawsync = true; int renew = 0; };      // dlaw: 0 come le altezze; renew: quante volte si e' chiesto un poligono nuovo
struct Polygon { int n = 0; std::array<float, N> height {}, semi {}; };   // semi: durata di ogni lato, in semitoni rispetto alla nota
struct Kit
{
	struct Osc : GendyEngine { double turn = 0; std::array<double, 5> mix {}, want {}; }; struct Shown : cexmod::VoiceView { double drift = 0; }; struct Extra { Polygon now; }; using Settings = cexgendy::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;      // drift: di quanto la voce e' lontana dalla nota
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	friend class cexmod::Poly<Synth, Kit>; using E = GendyEngine; double smooth = .01;
	void setup(Kit::Osc& o, int k, double rate) { o.seedNoise(0x9E3779B9u * (uint32_t) (2 * k + 1)); o.prepare(rate); smooth = 1 - std::exp(-1 / (.004 * rate)); }
	void warm(Kit::Osc& o) { const double in[] { 261.6, 0, 0, 0 }; double q[5]; o.tick(in, q); }      // un poligono da mostrare anche prima della prima nota
	void idle(Voice&, const Settings&) {}
	void ready(Voice& v, const Settings&, bool fresh) { v.osc.turn += 1; if (fresh) { v.osc.mix = v.osc.want; for (auto& d : v.osc.dc) d = {}; } }      // ogni nota comincia da un poligono suo; il legato lo tiene
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; o.set(E::p_points, s.points); o.set(E::p_dist, s.alaw); o.set(E::p_ddist, s.dlaw); o.set(E::p_order, s.second); o.set(E::p_low, s.low); o.set(E::p_sawsync, s.sawsync);
		o.set(E::p_astep, s.astep + m[dAmp]); o.set(E::p_dstep, s.dstep + m[dDur]); o.set(E::p_spread, std::clamp(s.spread + kSpreadSpan * m[dSpread], 0.0, kSpreadSpan)); o.set(E::p_wall, s.mirror + (1 - kMirrorLow) * m[dMirror]);
		o.want = { unit(s.line + m[dLine]), unit(s.curve + m[dCurve]), unit(s.step + m[dStep]), s.sub, unit(s.saw + m[dSaw]) }; asked = s.renew;
	}
	void sound(Voice& v, const double* x, double, double* o)
	{
		auto& e = v.osc; const double in[] { x[0], e.turn + asked, 0, 0 }; double q[5]; e.tick(in, q); double y = 0; for (size_t i = 0; i < 5; ++i) { e.mix[i] += (e.want[i] - e.mix[i]) * smooth; y += q[i] * e.mix[i]; } o[0] = o[1] = y;
	}
	void show(Kit::Shown&, const Voice&, const Settings&, const Sums&) {}
	void watch()
	{
		for (size_t i = 0; i < (size_t) cexmod::kVoices; ++i) {
			auto& v = voice[i]; const bool main = (int) i == mods.newest; if (! v.live && ! main) continue;
			auto& o = v.osc; const int n = (int) o.m_points; const double f = std::clamp(v.live ? v.to[0] : 261.6, 1.0, sr * .25), even = sr / f / n; double sum = 0;
			for (int k = 0; k < n; ++k) { const double du = o.m_dur.peek<gen::Interp::None, gen::Bound::Ignore>(k, 0) * o.m_wall, st = o.m_low > .5 && du > 0 ? 12 * du * std::max(std::log2(f / 3), 0.0) : du * o.m_spread; sum += std::max(even * std::exp2(st / 12), 1.0); if (main) { view.now.semi[(size_t) k] = (float) st; view.now.height[(size_t) k] = (float) o.m_amp.peek<gen::Interp::None, gen::Bound::Ignore>(k, 0); } }
			view.voice[i].drift = -12 * std::log2(sum / (even * n)); if (main) view.now.n = n;
		}
	}
	int asked = 0;
};
// la stessa legge del motore, da un numero fra 0 e 1: serve ai grafici dei tasti
inline double law(int d, double u)
{
	u = std::clamp(u, .0001, .9999); const double pi = 3.141592653589793; double r;
	switch (d) { case 0: r = u * 2 - 1; break; case 1: r = .1 * std::tan(pi * (u - .5)); break; case 2: r = .25 * std::log(u / (1 - u)); break; case 3: r = .4 * std::log(std::tan(pi * u / 2)); break; case 4: r = std::sin(pi * (u - .5)); break; case 5: r = u < .5 ? .3 * std::log(u * 2) : -.3 * std::log(2 - u * 2); break;
		default: r = (u > .1353) + (u > .4060) + (u > .6767) + (u > .8571) + (u > .9473) + (u > .9834); r = (r - 2) * .25; }
	return std::clamp(r, -1.0, 1.0);
}
}
