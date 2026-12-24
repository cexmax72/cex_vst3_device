// Cex TableOsc: otto voci del motore a tabelle (TableOscEngine.h, generato dal gen~ del device M4L) con le modulazioni interne
#pragma once
#include "../mod/Modulators.h"
#include "TableOscEngine.h"
#include "Tables.h"
#include <array>
#include <atomic>

namespace cextab {
enum Dest { dPosition, dAmount, dRatio, dDetune, dWidth, dPitch, dWave, dSub, dLevel, kDests };
constexpr int kVoices = 8, kStep = cexmod::kStep; constexpr double kPitchSpan = 24, kLevelSpan = 54;      // quanto vale il 100% su Pitch (semitoni) e Level (dB)
struct Settings {
	double pos = .35, fade = 50, amount = 0, ratio = 2, detune = 10, width = .7, offset = 0, attack = 2, decay = 300, sustain = .7, release = 400, transp = 0, fine = 0, glide = 0, bend = 2, wave = 1, sub = 0, velo = .5, level = -6; int warp = 0, unison = 1, voices = 4; cexmod::Settings mod;
};
// attacco lineare, discesa e rilascio esponenziali che arrivano a destinazione nel tempo scritto
class Env
{
public:
	double v = 0; bool on = false;
	void start(double top) { peak = top; on = up = true; }
	void stop() { on = up = false; }
	double tick(const Settings& s, double kA, double cD, double cR) noexcept
	{
		if (up) { v += kA * peak; if (v >= peak) { v = peak; up = false; } } else if (on) v += (peak * s.sustain - v) * cD; else { v -= (v + .0068 * peak) * cR; if (v < 0) v = 0; } return v;
	}
private:
	double peak = 1; bool up = false;
};

class Synth
{
public:
	struct VoiceView { bool on = false; int note = 60; double age = 0, amp = 0, pos = 0, amount = 0, ratio = 1; };
	struct ModView { double pos = 0; int active = 0; std::array<int, 4> step { -1, -1, -1, -1 }; std::array<double, 4> raw {}; };
	struct View { std::array<VoiceView, kVoices> voice; std::array<double, cexmod::kSources> source {}; std::array<double, kDests> sum {}; std::array<ModView, cexmod::kMods> mod; int newest = 0; bool sounding = false; } view;
	static constexpr int kHist = 2048;                                     // quello che e' uscito dalle sorgenti, un valore ogni 1/histRate secondi
	std::array<std::array<std::atomic<float>, kHist>, cexmod::kSources> hist; std::atomic<int> histHead { 0 }; double histRate() const { return ctl / every; }
	double peakL = 0, peakR = 0; std::array<cexmod::Keys, cexmod::kMods>& keys() { return mods.keys; }

	void prepare(double rate, float* tables)
	{
		sr = rate; ctl = rate / kStep; every = std::max(1, (int) (ctl / 300)); mods.prepare(rate); at = 0; bend = 0; tune = 0; tuned = false; gain = -1; hold = false;
		for (auto& h : hist) for (auto& x : h) x = 0; histHead = 0; histLeft = 0; int k = 0; for (auto& v : voice) { v = {}; v.osc.bind_tab({ tables, kTotal, 1 }); v.osc.prepare(rate); v.osc.m_ph2 = std::fmod(.137 * k, 1.0); v.start = std::fmod(.618 * k++, 1.0); } nHeld = 0; view = {}; swapped = 1e9; warm();
	}
	// il banco appena scritto comincia a suonare; si puo' riscrivere l'altro solo quando la dissolvenza e' finita
	void choose(int set, int frames) { if (set != sel) { sel = set; swapped = 0; } nf = frames; }
	bool settled() const { return swapped > faded; }
	void setWheel(double w) { mods.wheel = w; }
	void setBend(double b) { bend = b; }

	void note(int n, double velocity, const Settings& s, const cexmod::Clock& c)
	{
		if (velocity <= 0) { release(n, s, c); return; }
		if (s.voices == 1) {
			const bool legato = nHeld > 0; drop(n); if (nHeld < 128) held[(size_t) nHeld++] = n; auto& v = voice[0]; if (legato && v.env.on) { v.note = n; v.held = true; v.age = ++clock; slide(v, s, true); return; } begin(0, n, velocity, s, c); return;
		}
		int k = -1; for (int i = 0; i < s.voices; ++i) if (voice[(size_t) i].env.on && voice[(size_t) i].note == n) k = i;
		if (k < 0) for (int i = 0; i < s.voices; ++i) if (! voice[(size_t) i].env.on && (k < 0 || better(i, k))) k = i;
		if (k < 0) for (int i = 0; i < s.voices; ++i) if (k < 0 || voice[(size_t) i].age < voice[(size_t) k].age) k = i;
		begin(k, n, velocity, s, c);
	}
	void pedal(bool down) { hold = down; if (! down) for (int i = 0; i < kVoices; ++i) if (voice[(size_t) i].env.on && ! voice[(size_t) i].held) end(i); }
	void allOff(bool now) { nHeld = 0; hold = false; for (int i = 0; i < kVoices; ++i) { if (voice[(size_t) i].env.on) end(i); if (now) { voice[(size_t) i].live = false; voice[(size_t) i].env.v = 0; } } }

	// clock e' la posizione al primo campione; add: somma in uscita
	void process(float* l, float* r, int n, const Settings& s, cexmod::Clock c)
	{
		const double perSample = c.bps / sr; if (s.voices != count) { for (int i = s.voices; i < kVoices; ++i) if (voice[(size_t) i].env.on) end(i); count = s.voices; }
		const double kA = 1000 / (std::max(s.attack, .5) * sr), cD = 1 - std::exp(-5000 / (std::max(s.decay, 1.0) * sr)), cR = 1 - std::exp(-5000 / (std::max(s.release, 2.0) * sr)); faded = (s.fade * .001 + .02) * sr;
		for (int d = 0; d < n;) {
			if (at == 0) step(s, c); const int m = std::min(n - d, kStep - at);
			for (int i = 0; i < m; ++i) l[d + i] = r[d + i] = 0;
			for (auto& v : voice) if (v.live) {
				const double k = 1.0 / kStep; for (int i = 0; i < m; ++i) { const double u = (at + i + 1) * k; const auto x = [&](int j) { return v.from[(size_t) j] + (v.to[(size_t) j] - v.from[(size_t) j]) * u; }; const double e = v.env.tick(s, kA, cD, cR), in[] { x(0), x(1), x(2), e }; double o[2]; v.osc.tick(in, o); const double g = e * x(3); l[d + i] += (float) (o[0] * g); r[d + i] += (float) (o[1] * g); }
				if (! v.env.on && v.env.v <= 0) v.live = false;
			}
			for (int i = 0; i < m; ++i) { peakL = std::max(peakL, (double) std::fabs(l[d + i])); peakR = std::max(peakR, (double) std::fabs(r[d + i])); }
			swapped += m; at += m; if (at >= kStep) at = 0; d += m; c.beat += perSample * m;
		}
	}
private:
	using Sums = cexmod::System<kVoices, kDests>::Sums;
	struct Voice { TableOscEngine osc; Env env; int note = 60; bool live = false, held = false; long long age = 0; double pitch = 60, target = 60, glideStep = 0, start = 0; int ticks = 0; Sums sum {}, was {}, slip {}; std::array<double, 4> from {}, to {}; };
	bool better(int a, int b) const { const auto& x = voice[(size_t) a]; const auto& y = voice[(size_t) b]; return x.live != y.live ? ! x.live : x.age < y.age; }
	void drop(int n) { int k = 0; for (int i = 0; i < nHeld; ++i) if (held[(size_t) i] != n) held[(size_t) k++] = held[(size_t) i]; nHeld = k; }
	void end(int i) { voice[(size_t) i].env.stop(); mods.noteOff(i); }
	void slide(Voice& v, const Settings& s, bool on) { v.target = v.note; if (on && s.glide >= 1) v.glideStep = std::fabs(v.target - v.pitch) / (s.glide * .001 * ctl); else if (on) v.glideStep = std::fabs(v.target - v.pitch) / 4; else { v.pitch = v.target; v.glideStep = 0; } }
	void release(int n, const Settings& s, const cexmod::Clock&)
	{
		if (s.voices == 1) { const bool top = nHeld > 0 && held[(size_t) (nHeld - 1)] == n; drop(n); auto& v = voice[0]; if (! top) return; if (nHeld > 0) { v.note = held[(size_t) (nHeld - 1)]; slide(v, s, true); return; } v.held = false; if (! hold && v.env.on) end(0); return; }
		for (int i = 0; i < kVoices; ++i) if (auto& v = voice[(size_t) i]; v.env.on && v.held && v.note == n) { v.held = false; if (! hold) end(i); }
	}
	void begin(int i, int n, double velocity, const Settings& s, const cexmod::Clock& c)
	{
		auto& v = voice[(size_t) i]; const bool was = v.live, gate = v.env.on; v.note = n; v.held = true; v.age = ++clock; v.ticks = 0; slide(v, s, gate && s.glide >= 1); v.env.start(1 - s.velo + s.velo * velocity); mods.noteOn(i, velocity, c); const auto old = v.was;
		if (! was) { auto& o = v.osc; o.m_lastsel = o.m_cur = o.m_old = sel; o.m_xf = 1; o.m_quiet = 0; o.m_slept = 1; o.m_dcl = o.m_dcr = 0; o.m_wm = s.warp; o.m_wg = s.warp > 0; if (o.m_ini > 0) o.m_cp.poke(v.start, 0, 0); v.start = std::fmod(v.start + .618, 1.0); }
		v.live = true; v.slip.fill(0); mods.tick(i, s.mod, c, v.sum); if (was) for (size_t d = 0; d < kDests; ++d) v.slip[d] = old[d] - v.sum[d];
		aim(v, s); v.from = v.to; if (! was) { auto& o = v.osc; o.m_spos = s.pos; o.m_swa = s.amount; o.m_swave = o.m_wlev; o.m_ssub = o.m_slev; }
	}
	// dalle somme ai comandi della voce
	void aim(Voice& v, const Settings& s)
	{
		Sums m; for (size_t d = 0; d < kDests; ++d) { m[d] = v.sum[d] + v.slip[d]; v.slip[d] *= .85; if (std::fabs(v.slip[d]) < 1e-5) v.slip[d] = 0; } v.was = m;
		if (v.pitch != v.target) { const double d = v.target - v.pitch; v.pitch = std::fabs(d) <= v.glideStep || v.glideStep == 0 ? v.target : v.pitch + (d > 0 ? v.glideStep : -v.glideStep); }
		const auto unit = [](double x) { return std::clamp(x, 0.0, 1.0); }; auto& o = v.osc; using E = TableOscEngine;
		o.set(E::p_pos, s.pos); o.set(E::p_nf, nf); o.set(E::p_sel, sel); o.set(E::p_fade, s.fade); o.set(E::p_wlev, unit(s.wave + m[dWave])); o.set(E::p_slev, unit(s.sub + m[dSub])); o.set(E::p_uni, s.unison); o.set(E::p_det, std::clamp(s.detune + 50 * m[dDetune], 0.0, 50.0)); o.set(E::p_wid, unit(s.width + m[dWidth])); o.set(E::p_uoff, s.offset); o.set(E::p_wmod, s.warp); o.set(E::p_wamt, s.amount); const double ratio = std::round(std::clamp(s.ratio + 7 * m[dRatio], 1.0, 8.0)); o.set(E::p_wrat, ratio);
		v.from = v.to; const double p = v.pitch + tune + kPitchSpan * m[dPitch]; v.to = { std::min(440 * std::exp2((std::clamp(p, -24.0, 160.0) - 69) / 12), sr * .45), m[dPosition], m[dAmount], m[dLevel] == 0 ? gain : gain * std::pow(10, std::clamp(kLevelSpan * m[dLevel], -80.0, std::max(0.0, 6 - s.level)) / 20) };
		if (&v == &voice[(size_t) mods.newest]) view.sum = m; auto& w = view.voice[(size_t) (&v - voice.data())]; w = { v.env.on, v.note, v.ticks++ / ctl, v.env.v, unit(s.pos + m[dPosition]), unit(s.amount + m[dAmount]), ratio };
	}
	void step(const Settings& s, const cexmod::Clock& c)
	{
		const double t = s.transp + s.fine / 100 + s.bend * bend, g = std::pow(10, s.level / 20); tune = tuned ? tune + (t - tune) * .1 : t; gain = gain < 0 ? g : gain + (g - gain) * .05; tuned = true;
		mods.tick(s.mod, c); view.sounding = false; for (int i = 0; i < kVoices; ++i) if (auto& v = voice[(size_t) i]; v.live) { mods.tick(i, s.mod, c, v.sum); aim(v, s); view.sounding = true; } else view.voice[(size_t) i].amp = 0, view.voice[(size_t) i].on = false;
		if (! voice[(size_t) mods.newest].live) mods.rest(s.mod, c); view.source = mods.shown; view.newest = mods.newest;
		for (int m = 0; m < cexmod::kMods; ++m) { const auto& u = mods.watched(m, s.mod.mod[(size_t) m].note); auto& w = view.mod[(size_t) m]; w.pos = u.pos; w.active = u.active; w.step = u.step; w.raw = u.raw; }
		if (--histLeft <= 0) { histLeft = every; const int h = (histHead.load(std::memory_order_relaxed) + 1) % kHist; for (size_t i = 0; i < cexmod::kSources; ++i) hist[i][(size_t) h].store((float) mods.shown[i], std::memory_order_relaxed); histHead.store(h, std::memory_order_release); }
	}
	// il primo campione del motore prepara le sue tabelline
	void warm() { for (auto& v : voice) { const double in[] { 100, 0, 0, 0 }; double o[2]; v.osc.tick(in, o); } }
	double sr = 48000, ctl = 3000, bend = 0, tune = 0, gain = -1, swapped = 1e9, faded = 0; int at = 0, sel = 0, nf = 64, count = 0, every = 10, histLeft = 0, nHeld = 0; bool tuned = false, hold = false; long long clock = 0;
	std::array<int, 128> held {}; std::array<Voice, kVoices> voice; cexmod::System<kVoices, kDests> mods;
};
}
