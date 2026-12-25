// Cex Ambient: i quattro motori di cex_instr_Ambient (nuvola di grani, corde o barre, quattro ritmi, delay incrociato), tradotti dai gen~ del device,
// con le modulazioni interne per ogni nota. Le note vanno a Grains e Strings insieme, e a Rhythm in modo Notes; ogni parte puo' ascoltare un canale MIDI.
#pragma once
#include "../mod/Voices.h"
#include "GrainsEngine.h"
#include "RhythmEngine.h"
#include "SpaceEngine.h"
#include "StringsEngine.h"
#include "Tables.h"

namespace cexam {
enum Dest { dWave, dSize, dDensity, dTone, dPitch, dBright, dPosition, dSoft, dDrums, dDelay, kDests };
enum Part { kGrains = 1, kStrings = 2, kRhythm = 4 };
constexpr int kSlots = 8, kGrainMax = 64, kDrums = 4;
struct Settings
{
	bool grains = true, strings = true, rhythm = true; int bank = 0, voices = 8; std::array<int, 3> channel {};      // 0: tutti i canali
	double wave = .35, size = 1.8, density = 12, spray = .3, detune = 7, tone = 2400, glide = .15, attack = .6, release = 4; bool freeze = false;      // secondi
	bool modal = false; double decay = 6, bright = .45, position = .22, soft = .6, body = .5, bodySize = 1, spread = .4;
	bool notes = false; double step = 2, drift = .25, tune = 0, drumDecay = .4; std::array<int, kDrums> hits { 5, 7, 9, 3 }, steps { 16, 12, 14, 10 };
	double left = 1.5, right = 2; bool sync = true; double feedback = .55, cross = .7, damp = .4, mix = .3;               // battiti
	double grainLevel = -6, stringLevel = -8, rhythmLevel = -10, width = 1, level = 0, transp = 0, fine = 0, bend = 2;
	cexmod::Settings mod;
};
// un comando con la curva del device, spostato di m (1 = tutta la corsa)
inline double bent(double v, double lo, double hi, double e, double m) { if (m == 0) return v; return lo + (hi - lo) * std::pow(std::clamp(std::pow(std::clamp((v - lo) / (hi - lo), 0.0, 1.0), 1 / e) + m, 0.0, 1.0), e); }
inline double sizeWith(double v, double m) { return bent(v, .05, 8, 2.5, m); }

struct GrainView { bool on = false; double wave = 0, size = 1, level = 0, pan = 0; };
struct StringView { double level = 0, pan = 0, position = .22, bright = .45; int note = 60; };
struct Extra { std::array<GrainView, kGrainMax> grain; std::array<StringView, kSlots> string; std::array<int, kDrums> step { -1, -1, -1, -1 }; std::array<double, kDrums> drum {}; int grains = 0, strings = 0; double bps = 2, mix = .3; bool playing = false; };

class Synth
{
public:
	using Settings = cexam::Settings; struct View : cexmod::Watch, Extra {} view; cexmod::Scope scope; double peakL = 0, peakR = 0; std::array<cexmod::Keys, cexmod::kMods>& keys() { return mods.keys; }
	void prepare(double rate)
	{
		sr = rate; ctl = rate / cexmod::kStep; every = std::max(1, (int) (ctl / 300)); scope.rate = ctl / every; mods.prepare(rate); for (auto& h : scope.hist) for (auto& x : h) x = 0; scope.head = 0; histLeft = 0; at = 0; fresh = true; bend = 0; tune = 0; head = tail = 0; down = false; later.fill(0); owner.fill({}); gMod.fill(0); sMod.fill(0); fade = 1; bank = -1; quietG = quietS = quietR = quietF = 1 << 28; view = {}; clock = 0;
		g.prepare(rate); s.prepare(rate); r.prepare(rate); f.prepare(rate); f.m_age = 1000000; f.m_ta = f.m_tb = 0; g.seedNoise(0x9E3779B9u); s.seedNoise(0x51F15EEDu); r.seedNoise(0x2545F491u);
	}
	void setWheel(double w) { mods.wheel = w; }
	void setBend(double b) { bend = b; }
	void setChannel(int c) { channel = c; }
	void note(int n, double velocity, const Settings& q, const cexmod::Clock&)
	{
		int to = 0; for (int i = 0; i < 3; ++i) if (q.channel[(size_t) i] == 0 || q.channel[(size_t) i] == channel) to |= 1 << i; if (! q.notes) to &= ~kRhythm; auto& w = later[(size_t) (n & 127)];
		if (velocity > 0) { w = 0; push({ n, velocity, to }); } else if (down) w = 1; else push({ n, 0, kGrains | kStrings });
	}
	void pedal(bool d) { down = d; if (! d) for (int n = 0; n < 128; ++n) if (later[(size_t) n]) { later[(size_t) n] = 0; push({ n, 0, kGrains | kStrings }); } }
	void allOff(bool now)
	{
		down = false; later.fill(0); head = tail; for (int i = 0; i < kSlots; ++i) { gv(i, 2) = 0; sv(i, 1) = 0; if (now) { gv(i, 3) = 0; sv(i, 15) = 0; } } for (int m = 0; m < kPool; ++m) if (owner[(size_t) m].held) { owner[(size_t) m].held = false; mods.noteOff(m); }
		if (now) { for (int i = 0; i < kGrainMax; ++i) gr(i, 1) = 0; for (int j = 0; j < kDrums; ++j) for (int c : { 1, 2, 5, 6 }) rv(j, c) = 0; s.m_r1 = s.m_r2 = s.m_r3 = s.m_s1 = s.m_s2 = s.m_s3 = 0; f.m_age = 0; }
	}
	void process(float* l, float* rr, int n, const Settings& q, cexmod::Clock c)
	{
		const double per = c.bps / sr;
		for (int i = 0; i < n; ++i) {
			if (at == 0) control(q, c); if (++at >= cexmod::kStep) at = 0; Event e; const bool some = head != tail; if (some) { e = queue[head]; head = (head + 1) % kQueue; take(e, q, c); }
			double a = 0, b = 0, o[6]; const double v = e.velocity > 0 ? std::max(1.0, e.velocity * 127) : 0;
			if (some) { if (e.to & kGrains) quietG = 0; if (e.to & kStrings) quietS = 0; if (e.to & kRhythm) quietR = 0; }
			if (quietG < 2) { const double in[] { some && (e.to & kGrains) ? 1.0 : 0, (double) e.note, v }; g.tick(in, o); a += o[0] * fade; b += o[1] * fade; }
			if (quietS < holdS) { const double in[] { some && (e.to & kStrings) ? 1.0 : 0, (double) e.note, v }; s.tick(in, o); a += o[0]; b += o[1]; }
			if (quietR < holdR) { const double in[] { c.beat, some && (e.to & kRhythm) && v > 0 ? 1.0 : 0, (double) e.note, v }; r.tick(in, o); a += o[0]; b += o[1]; }
			if (std::abs(a) + std::abs(b) > 1e-7) quietF = 0; if (quietF < holdF) { const double in[] { a, b }; f.tick(in, o); a = o[0]; b = o[1]; ++quietF; if (std::abs(f.m_la) + std::abs(f.m_lb) > 1e-6) quietF = 0; }
			l[i] = (float) a; rr[i] = (float) b; peakL = std::max(peakL, std::abs(a)); peakR = std::max(peakR, std::abs(b)); c.beat += per;
		}
	}
	// per le prove
	AmbientGrainsEngine& grainEngine() { return g; } AmbientStringsEngine& stringEngine() { return s; } AmbientRhythmEngine& rhythmEngine() { return r; } AmbientSpaceEngine& spaceEngine() { return f; }
private:
	static constexpr int kPool = 16, kQueue = 1024; struct Event { int note = 0; double velocity = 0; int to = 0; }; struct Owner { int note = -1; bool held = false; long long age = 0; };
	double& gv(int v, int c) { return g.m_vo.raw()[c * 8 + v]; } double& sv(int v, int c) { return s.m_vo.raw()[c * 8 + v]; } double& gr(int i, int c) { return g.m_gr.raw()[c * 64 + i]; } double& rv(int j, int c) { return r.m_vo.raw()[c * 4 + j]; }
	void push(Event e) { const size_t t = (tail + 1) % kQueue; if (t == head) return; queue[tail] = e; tail = t; }
	// la voce che il motore scegliera' per questa nota: le stesse regole dei gen~
	int pickGrain(int n, int voices) { int best = 0; double low = 1e9; for (int j = 0; j < voices; ++j) { double x = gv(j, 2) > .5 ? 10 + gv(j, 6) : gv(j, 3); if (gv(j, 5) == n && gv(j, 3) > .0001) x = -1; if (x < low) { low = x; best = j; } } return best; }
	int pickString(int n, int voices) { int best = 0; double low = 1e9; for (int j = 0; j < voices; ++j) { double x = sv(j, 1) > .5 ? 10 + sv(j, 3) : sv(j, 15); if (sv(j, 0) == n) x = -1; if (x < low) { low = x; best = j; } } return best; }
	bool liveGrain(int j) { return gv(j, 2) > .5 || gv(j, 3) > 1e-4; }
	bool liveString(int j) { return sv(j, 15) > 1e-5; }
	void take(const Event& e, const Settings& q, const cexmod::Clock& c)
	{
		if (e.velocity <= 0) { for (int m = 0; m < kPool; ++m) if (auto& o = owner[(size_t) m]; o.held && o.note == e.note) { o.held = false; mods.noteOff(m); } return; }
		const int a = e.to & kGrains ? pickGrain(e.note, q.voices) : -1, b = e.to & kStrings ? pickString(e.note, q.voices) : -1; if (a < 0 && b < 0) return;
		// un modulatore libero: nessuna voce lo usa piu'
		int m = -1; for (int i = 0; i < kPool; ++i) { bool used = false; for (int j = 0; j < kSlots; ++j) used = used || (j != a && gMod[(size_t) j] == i && liveGrain(j)) || (j != b && sMod[(size_t) j] == i && liveString(j)); if (! used && (m < 0 || owner[(size_t) i].age < owner[(size_t) m].age)) m = i; } if (m < 0) m = 0;
		owner[(size_t) m] = { e.note, true, ++clock }; mods.noteOn(m, e.velocity, c); Sums x; mods.tick(m, q.mod, c, x); if (a >= 0) { gMod[(size_t) a] = m; aimGrain(a, x, q); } if (b >= 0) { sMod[(size_t) b] = m; aimString(b, x); } aim(q, c);
	}
	using Sums = cexmod::System<16, kDests>::Sums;
	void aimGrain(int v, const Sums& x, const Settings& q) { double* d = g.m_mv.raw(); d[v] = cexmod::kPitchSpan * x[dPitch]; d[8 + v] = x[dWave]; d[16 + v] = x[dSize] == 0 ? 0 : std::log2(sizeWith(q.size, x[dSize]) / q.size); }
	void aimString(int v, const Sums& x) { double* d = s.m_mv.raw(); d[v] = cexmod::kPitchSpan * x[dPitch]; d[8 + v] = x[dBright]; d[16 + v] = .48 * x[dPosition]; d[24 + v] = x[dSoft]; }
	// quello che non appartiene a una voce segue l'ultima nota: si calcola a ogni passo e di nuovo quando arriva una nota
	void aim(const Settings& q, const cexmod::Clock& c)
	{
		Sums all {}; for (const auto& k : q.mod.link) if (k.src >= 0 && k.src < cexmod::kSources && k.dst >= 0 && k.dst < kDests) all[(size_t) k.dst] += k.amount * mods.shown[(size_t) k.src];
		const double bd = q.bend * bend, mix = std::clamp(q.mix + all[dDelay], 0.0, 1.0); heard = all; wet = mix;
		{ using E = AmbientGrainsEngine; const double v[E::numParams] { (double) q.grains, tune, q.wave, q.size, bent(q.density, 1, 40, 2, all[dDensity]), q.spray, q.glide, q.attack, q.release, q.detune, bent(q.tone, 100, 18000, 4, all[dTone]), q.grainLevel, (double) q.freeze, (double) q.voices, bd, sizeWith(q.size, all[dSize]) }; for (int i = 0; i < E::numParams; ++i) g.set(i, v[i]); }
		{ using E = AmbientStringsEngine; s.set(E::p_on, q.strings); s.set(E::p_tune, tune); s.set(E::p_mdl, q.modal); s.set(E::p_dec, q.decay); s.set(E::p_bri, q.bright); s.set(E::p_pos, q.position); s.set(E::p_sof, q.soft); s.set(E::p_bam, q.body); s.set(E::p_bsz, q.bodySize); s.set(E::p_spd, q.spread); s.set(E::p_lev, q.stringLevel); s.set(E::p_nv, q.voices); s.set(E::p_bend, bd); }
		{ using E = AmbientRhythmEngine; r.set(E::p_on, q.rhythm); r.set(E::p_nm, q.notes); r.set(E::p_stp, q.step); r.set(E::p_dri, q.drift); r.set(E::p_dec, q.drumDecay); r.set(E::p_lev, q.rhythmLevel); r.set(E::p_tune, q.tune + 24 * all[dDrums]); r.set(E::p_play, c.playing); for (int j = 0; j < kDrums; ++j) { r.set(E::p_k1 + j, q.hits[(size_t) j]); r.set(E::p_n1 + j, q.steps[(size_t) j]); } }
		{ using E = AmbientSpaceEngine; const double bps = q.sync ? c.bps : 2; f.set(E::p_tl, q.left); f.set(E::p_tr, q.right); f.set(E::p_bps, bps); f.set(E::p_fbk, q.feedback); f.set(E::p_crs, q.cross); f.set(E::p_dmp, q.damp); f.set(E::p_mxx, mix); f.set(E::p_wid, q.width); f.set(E::p_lev, q.level); holdF = (int) ((std::max(q.left, q.right) / std::max(.25, bps) + 1) * sr);
			if (fresh) { f.m_ta = q.left / std::max(.25, bps) * sr; f.m_tb = q.right / std::max(.25, bps) * sr; f.m_fs = std::min(.97, q.feedback); f.m_ms = mix; f.m_ws = q.width; f.m_gn = gen::dbtoa(q.level); } }
	}
	void control(const Settings& q, const cexmod::Clock& c)
	{
		mods.tick(q.mod, c); std::array<bool, kPool> use {}; for (int j = 0; j < kSlots; ++j) { if (liveGrain(j)) use[(size_t) gMod[(size_t) j]] = true; if (liveString(j)) use[(size_t) sMod[(size_t) j]] = true; }
		std::array<Sums, kPool> x; for (int m = 0; m < kPool; ++m) if (use[(size_t) m]) mods.tick(m, q.mod, c, x[(size_t) m]); if (! use[(size_t) mods.newest]) mods.rest(q.mod, c);
		for (int j = 0; j < kSlots; ++j) { if (liveGrain(j)) aimGrain(j, x[(size_t) gMod[(size_t) j]], q); if (liveString(j)) aimString(j, x[(size_t) sMod[(size_t) j]]); }
		tune = fresh ? q.transp + q.fine / 100 : tune + (q.transp + q.fine / 100 - tune) * .1; aim(q, c);
		if (fresh) { g.m_ons = q.grains; s.m_ons = q.strings; r.m_ons = q.rhythm; g.m_gn = gen::dbtoa(q.grainLevel); s.m_gn = gen::dbtoa(q.stringLevel); r.m_gn = gen::dbtoa(q.rhythmLevel); g.m_wvs = q.wave; s.m_xs = q.modal; s.m_bas = q.body; }
		// un altro banco: la nuvola scende e risale in 10 ms
		const double dip = 200 * cexmod::kStep / sr; if (bank != q.bank) { if (bank < 0 || fade <= 0 || quietG >= 2) { bank = q.bank; g.bind_tab({ shared().data() + bank * kBank, kBank, 1 }); fade = quietG >= 2 ? 1 : 0; } else fade = std::max(0.0, fade - dip); } else fade = std::min(1.0, fade + dip); fresh = false;
		// i motori che non suonano si fermano
		int grains = 0, strings = 0; for (int i = 0; i < kGrainMax; ++i) grains += gr(i, 1) > 0; bool lg = grains > 0, ls = false, lr = c.playing && ! q.notes; for (int j = 0; j < kSlots; ++j) { lg = lg || liveGrain(j); const bool a = liveString(j); ls = ls || a; strings += sv(j, 15) > .001; } for (int j = 0; j < kDrums; ++j) lr = lr || rv(j, 1) * rv(j, 2) > 1e-5 || rv(j, 6) > 1e-5; if (! c.playing && view.step[0] >= 0) lr = true;
		if (! q.grains && g.m_ons < .001) lg = false; if (! q.strings && s.m_ons < .001) ls = false; quietG = lg ? 0 : std::min(1 << 28, quietG + 1); holdS = holdR = (int) (.5 * ctl); quietS = ls ? 0 : std::min(1 << 28, quietS + 1); quietR = lr ? 0 : std::min(1 << 28, quietR + 1);
		view.sounding = lg || ls;
		if (--histLeft <= 0) {
			histLeft = every; const int h = (scope.head.load(std::memory_order_relaxed) + 1) % cexmod::Scope::size; for (size_t i = 0; i < cexmod::kSources; ++i) scope.hist[i][(size_t) h].store((float) mods.shown[i], std::memory_order_relaxed); scope.head.store(h, std::memory_order_release);
			view.source = mods.shown; std::copy(heard.begin(), heard.end(), view.sum.begin()); view.newest = mods.newest; for (int m = 0; m < cexmod::kMods; ++m) { const auto& u = mods.watched(m, q.mod.mod[(size_t) m].note); auto& w = view.mod[(size_t) m]; w.pos = u.pos; w.active = u.active; w.step = u.step; w.raw = u.raw; }
			for (int i = 0; i < kGrainMax; ++i) { auto& w = view.grain[(size_t) i]; w.on = lg && gr(i, 1) > 0; if (! w.on) continue; const double u = gr(i, 0), p = gr(i, 11), y = u < p ? u / p : (1 - u) / (1 - p); w.level = y * y * (3 - 2 * y) * gr(i, 5); w.wave = std::clamp(g.m_wvs + gr(i, 8) + gr(i, 14), 0.0, 1.0); w.size = 1 / (gr(i, 1) * sr); w.pan = gr(i, 10) - gr(i, 9); }
			for (int j = 0; j < kSlots; ++j) { auto& w = view.string[(size_t) j]; w.level = ls ? sv(j, 15) * sv(j, 2) : 0; w.note = (int) sv(j, 0); w.pan = sv(j, 14) - sv(j, 13); const double* d = s.m_mv.raw(); w.position = std::clamp(q.position + d[16 + j], .02, .5); w.bright = std::clamp(q.bright + d[8 + j], 0.0, 1.0); }
			for (int j = 0; j < kDrums; ++j) { view.step[(size_t) j] = quietR < holdR ? (int) r.m_cur.raw()[j] : -1; view.drum[(size_t) j] = std::max(rv(j, 1) * rv(j, 2), rv(j, 6)); } view.grains = grains; view.strings = strings; view.bps = q.sync ? c.bps : 2; view.mix = wet; view.playing = c.playing;
		}
	}
	AmbientGrainsEngine g; AmbientStringsEngine s; AmbientRhythmEngine r; AmbientSpaceEngine f; cexmod::System<16, kDests> mods; std::array<Event, kQueue> queue; size_t head = 0, tail = 0; std::array<Owner, kPool> owner; std::array<int, kSlots> gMod {}, sMod {}; std::array<char, 128> later {}; long long clock = 0;
	double sr = 48000, ctl = 3000, bend = 0, tune = 0, fade = 1, wet = 0; Sums heard {}; int at = 0, every = 10, histLeft = 0, channel = 1, bank = -1, quietG = 0, quietS = 0, quietR = 0, quietF = 0, holdS = 1500, holdR = 1500, holdF = 96000; bool fresh = true, down = false;
};
}
