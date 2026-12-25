// Cex TableOsc: le otto voci comuni (dsp/mod/Voices.h) con il motore a tabelle (TableOscEngine.h, generato dal gen~ del device M4L)
#pragma once
#include "../mod/Voices.h"
#include "TableOscEngine.h"
#include "Tables.h"

namespace cextab {
enum Dest { dPosition, dAmount, dRatio, dDetune, dWidth, dPitch, dWave, dSub, dLevel, kDests };
struct Settings : cexmod::Play { double pos = .35, fade = 50, amount = 0, ratio = 2, detune = 10, width = .7, offset = 0, wave = 1, sub = 0; int warp = 0, unison = 1; };
struct Kit
{
	struct Osc : TableOscEngine { double start = 0; }; struct Shown : cexmod::VoiceView { double pos = 0, amount = 0, ratio = 1; }; struct Extra {}; using Settings = cextab::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
public:
	void prepare(double rate, float* t) { tables = t; swapped = 1e9; Poly::prepare(rate); }
	// il banco appena scritto comincia a suonare; si puo' riscrivere l'altro solo quando la dissolvenza e' finita
	void choose(int set, int frames) { if (set != sel) { sel = set; swapped = 0; } nf = frames; }
	bool settled() const { return swapped > faded; }
	void process(float* l, float* r, int n, const Settings& s, cexmod::Clock c) { faded = (s.fade * .001 + .02) * sr; Poly::process(l, r, n, s, c); }
private:
	friend class cexmod::Poly<Synth, Kit>; using E = TableOscEngine;
	void setup(Kit::Osc& o, int k, double rate) { o.bind_tab({ tables, kTotal, 1 }); o.prepare(rate); o.m_ph2 = std::fmod(.137 * k, 1.0); o.start = std::fmod(.618 * k, 1.0); }
	void warm(Kit::Osc& o) { const double in[] { 100, 0, 0, 0 }; double q[2]; o.tick(in, q); }      // il primo campione del motore prepara le sue tabelline
	void idle(Voice& v, const Settings& s) { auto& o = v.osc; o.m_lastsel = o.m_cur = o.m_old = sel; o.m_xf = 1; o.m_quiet = 0; o.m_slept = 1; o.m_dcl = o.m_dcr = 0; o.m_wm = s.warp; o.m_wg = s.warp > 0; if (o.m_ini > 0) o.m_cp.poke(o.start, 0, 0); o.start = std::fmod(o.start + .618, 1.0); }
	void ready(Voice& v, const Settings& s, bool fresh) { if (! fresh) return; auto& o = v.osc; o.m_spos = s.pos; o.m_swa = s.amount; o.m_swave = o.m_wlev; o.m_ssub = o.m_slev; }
	static double ratioOf(const Settings& s, const Sums& m) { return std::round(std::clamp(s.ratio + 7 * m[dRatio], 1.0, 8.0)); }
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; o.set(E::p_pos, s.pos); o.set(E::p_nf, nf); o.set(E::p_sel, sel); o.set(E::p_fade, s.fade); o.set(E::p_wlev, unit(s.wave + m[dWave])); o.set(E::p_slev, unit(s.sub + m[dSub])); o.set(E::p_uni, s.unison); o.set(E::p_det, std::clamp(s.detune + 50 * m[dDetune], 0.0, 50.0)); o.set(E::p_wid, unit(s.width + m[dWidth])); o.set(E::p_uoff, s.offset); o.set(E::p_wmod, s.warp); o.set(E::p_wamt, s.amount); o.set(E::p_wrat, ratioOf(s, m)); v.to[1] = m[dPosition]; v.to[2] = m[dAmount];
	}
	void sound(Voice& v, const double* x, double e, double* o) { const double in[] { x[0], x[1], x[2], e }; v.osc.tick(in, o); }
	void show(Kit::Shown& w, const Voice&, const Settings& s, const Sums& m) { w.pos = unit(s.pos + m[dPosition]); w.amount = unit(s.amount + m[dAmount]); w.ratio = ratioOf(s, m); }
	void each(int m) { swapped += m; }
	float* tables = nullptr; double swapped = 1e9, faded = 0; int sel = 0, nf = 64;
};
}
