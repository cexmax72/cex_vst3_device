// Le modulazioni interne, comuni a tutti gli instrument: inviluppo, LFO, due modulatori (cinque motori a scelta),
// velocity e rotella verso le destinazioni dello strumento, con al massimo otto collegamenti.
// Tutto gira alla frequenza di controllo (un campione ogni kStep); lo strumento interpola.
#pragma once
#include "Drunk.h"
#include "EuclidEngine.h"
#include "KeyframerEngine.h"
#include "SegmentsEngine.h"
#include "Tide.h"
#include <array>

namespace cexmod {
constexpr int kStep = 16, kMods = 2, kLinks = 8, kSources = 12, kKeys = 64;
enum Engine { kTide, kDrunk, kSegment, kKeyframe, kEuclid };
enum Source { kEnv, kLfo, kA1, kB1 = kA1 + 4, kVel = kB1 + 4, kWheel };
struct Clock { double beat = 0, bps = 2, bar = 0, perBar = 4; bool playing = false; };         // la DAW, o il nostro contatore quando e' ferma
// i punti di Keyframe: prima le posizioni, poi i quattro valori, 64 per fila
struct Keys { int n = 0; std::array<float, kKeys * 5> v {}; };

struct ModSet
{
	int engine = kTide; bool sync = false, note = false; double hz = 1, beats = 1;
	Tide::Set tide; Drunk::Set drunk;
	struct Seg { int type = 0; bool loop = false; double main = .5, aux = .5; }; std::array<Seg, 6> seg; int length = 4;
	bool poly = false; int drive = 1; double frame = 0, pShape = .3, pShapeSpread = .4, pPhaseSpread = .4, pCouple = .4; std::array<int, 4> ease { 4, 1, 1, 2 }; std::array<double, 4> resp {};
	struct Rhythm { double beats = .25, chance = 1, attack = 0, length = 60; int steps = 16, fill = 5, rotate = 0, shape = 1; }; std::array<Rhythm, 4> rhythm;
};
struct Link { int src = -1, dst = 0; double amount = 0; };
struct Settings { double attack = 10, decay = 500, lfoHz = 1, lfoBeats = 1; bool lfoSync = false, still = false; std::array<ModSet, kMods> mod; std::array<Link, kLinks> link; };      // still: i modulatori A e B restano dove sono

// quattro uscite di un modulatore; ce n'e' uno per voce e uno comune
class Unit
{
public:
	std::array<double, 4> out {}, raw {}; double pos = 0; int active = 0; std::array<int, 4> step { -1, -1, -1, -1 };     // raw, pos e step: per lo schermo
	void prepare(double ctl, uint32_t seed, float* keys, float* waves)
	{
		rate = ctl; id = seed; for (auto* s : { &seg, &segNew }) { s->prepare(ctl); s->seedNoise(seed); } for (auto* k : { &key, &keyNew }) { k->prepare(ctl); k->bind_kf({ keys, kKeys, 5 }); k->bind_wt({ waves, 17 * 257, 1 }); } for (auto* e : { &euc, &eucNew }) { e->prepare(ctl); e->seedNoise(seed * 7 + 1); }
		tide = {}; drunk = {}; drunk.seed(seed); counted = 0; fired = false; last = -1; out = raw = {};
	}
	// dall'inizio, senza allocare: per Note a ogni nota
	void restart(double beat, int keyStep)
	{
		seg = segNew; key = keyNew; euc = eucNew; key.m_sidx = keyStep; seg.seedNoise(id + ++turn * 7919); euc.seedNoise(id * 7 + ++turn * 104729); tide = {}; drunk = {}; drunk.seed(id + turn); org = beat; begun = true; counted = 0; last = -1; step = { -1, -1, -1, -1 };
	}
	void hit() { fired = true; }
	void tick(const ModSet& s, const Clock& c, bool gate, int nKeys)
	{
		if (s.engine != last) { last = s.engine; begun = true; } bool rise = fired; fired = false; const bool shared = ! s.note; const double b = c.beat - (shared ? 0 : org), cyc = s.beats > 0 ? b / s.beats : 0, frac = cyc - std::floor(cyc), hz = s.sync ? c.bps / s.beats : s.hz;
		if (s.sync && s.engine <= kSegment && ! (s.engine == kTide && s.tide.cycle == 1) && s.engine != kDrunk) { const long long n = (long long) std::floor(cyc); rise = n != beatNo || begun; beatNo = n; gate = frac < .5; }
		switch (s.engine) {
			case kTide: { auto t = s.tide; t.hz = hz; const bool loop = t.cycle == 1; tide.tick(t, rate, kStep, gate, rise && (! loop || (s.note && ! s.sync)), s.sync && loop ? frac : -1.0, raw.data()); out = raw; break; }
			case kDrunk: { auto d = s.drunk; d.hz = hz; drunk.tick(d, rate, s.sync ? frac : -1.0, raw.data()); out = raw; break; }
			case kSegment: {
				using E = SegmentsEngine; if (rise && gate) seg.m_lastgate = 0; if (counted-- <= 0) { counted = 7; seg.set(E::p_len, s.length); for (int i = 0; i < 6; ++i) { const auto& q = s.seg[(size_t) i]; seg.set(E::p_t1 + i, q.type); seg.set(E::p_l1 + i, q.loop); seg.set(E::p_m1 + i, q.main); seg.set(E::p_a1 + i, q.aux); } }
				const double in[] { gate ? 1.0 : 0.0, 0, 0 }; double o[4]; seg.tick(in, o); raw = { o[0], o[1], o[2], o[3] }; out = { o[0], -o[0], o[1], o[2] }; active = std::min((int) o[3], s.length - 1); pos = o[1]; break;
			}
			case kKeyframe: {
				using E = KeyframerEngine; if (begun) { key.m_sfr = s.frame; key.m_z1 = s.pShape; key.m_z2 = s.pShapeSpread; key.m_z3 = s.pPhaseSpread; key.m_z4 = s.pCouple; }
				if (rise && gate) key.m_lastgate = 0; key.set(E::p_nk, nKeys); key.set(E::p_frame, s.frame); key.set(E::p_drive, s.drive); key.set(E::p_lrate, s.hz); key.set(E::p_sync, s.sync); key.set(E::p_ratio, 1 / s.beats); key.set(E::p_mode, s.poly); key.set(E::p_shape, s.pShape); key.set(E::p_shspr, s.pShapeSpread); key.set(E::p_phspr, s.pPhaseSpread); key.set(E::p_cpl, s.pCouple);
				for (int i = 0; i < 4; ++i) { key.set(E::p_e1 + i, s.ease[(size_t) i]); key.set(E::p_rs1 + i, s.resp[(size_t) i] * 100); }
				const double whole = std::floor(b), f = b - whole; key.m_bcount = whole; key.m_lastb = f - c.bps / rate;      // la posizione vera, non i giri contati
				const double in[] { gate && ! s.sync ? 1.0 : 0.0, f }; double o[8]; key.tick(in, o); for (size_t i = 0; i < 4; ++i) { raw[i] = o[i]; out[i] = 2 * o[i] - 1; } pos = o[4]; active = (int) o[5]; break;
			}
			default: {
				using E = EuclidEngine; if (counted-- <= 0) { counted = 7; for (int i = 0; i < 4; ++i) { const auto& r = s.rhythm[(size_t) i]; euc.set(E::p_d1 + i, r.beats); euc.set(E::p_n1 + i, r.steps); euc.set(E::p_k1 + i, r.fill); euc.set(E::p_r1 + i, r.rotate); euc.set(E::p_c1 + i, r.chance * 100); euc.set(E::p_s1 + i, r.shape); euc.set(E::p_a1 + i, r.attack); euc.set(E::p_l1 + i, r.length); euc.set(E::p_m1 + i, 1); } euc.set(E::p_rst, s.note); euc.set(E::p_bps, c.bps); euc.set(E::p_bpb, c.perBar); euc.set(E::p_play, 1); euc.set(E::p_bs, c.bar); euc.set(E::p_bt, c.beat); }
				const double in[] { s.note && gate ? 1.0 : 0.0 }; double o[8]; euc.tick(in, o); for (size_t i = 0; i < 4; ++i) { raw[i] = out[i] = o[i]; step[i] = (int) o[i + 4]; }
			}
		}
		begun = false;
	}
private:
	double rate = 3000, org = 0; uint32_t id = 1, turn = 0; int counted = 0, last = -1; long long beatNo = -1; bool begun = true, fired = false;
	Tide tide; Drunk drunk; SegmentsEngine seg, segNew; KeyframerEngine key, keyNew; EuclidEngine euc, eucNew;
};

// attacco lineare e discesa esponenziale fino a zero; parte da dove si trova
class Decay
{
public:
	double v = 0;
	void on() { up = true; }
	void off() { if (up) { up = false; } }
	double tick(double attack, double decay, double rate)
	{
		if (up) { v += 1000 / (std::max(attack, .1) * rate); if (v >= 1) { v = 1; up = false; } } else if (v > 0) { v -= (v + .0068) * (1 - std::exp(-5000 / (std::max(decay, 1.0) * rate))); if (v < 1e-5) v = 0; }
		return v;
	}
private:
	bool up = false;
};

template <int Voices, int Dests>
class System
{
public:
	using Sums = std::array<double, Dests>;
	std::array<Keys, kMods> keys; std::array<double, kSources> shown {}; double wheel = 0; int newest = 0;
	void prepare(double sr)
	{
		rate = sr / kStep; makeWaves(); phase = 0; count = 0; for (auto& g : gates) g = false;
		for (int m = 0; m < kMods; ++m) { shared[(size_t) m].prepare(rate, 11u + (uint32_t) m, keys[(size_t) m].v.data(), waves.data()); for (int v = 0; v < Voices; ++v) voice[(size_t) v][(size_t) m].prepare(rate, 101u + (uint32_t) (m * 50 + v), keys[(size_t) m].v.data(), waves.data()); }
		for (auto& e : env) e = {}; vel.fill(0);
	}
	void noteOn(int v, double velocity, const Clock& c)
	{
		env[(size_t) v].on(); vel[(size_t) v] = velocity; gates[(size_t) v] = true; newest = v; ++count;
		for (int m = 0; m < kMods; ++m) { auto& u = voice[(size_t) v][(size_t) m]; const int n = std::max(1, keys[(size_t) m].n); u.restart(c.beat, (count + n - 2) % n); u.hit(); shared[(size_t) m].hit(); once[(size_t) v][(size_t) m] = true; }
	}
	void noteOff(int v) { gates[(size_t) v] = false; env[(size_t) v].off(); }
	// una volta per passo, prima delle voci
	void tick(const Settings& s, const Clock& c)
	{
		if (s.lfoSync) phase = c.beat / s.lfoBeats; else phase += s.lfoHz / rate; phase -= std::floor(phase); lfo = std::sin(6.283185307179586 * phase); bool any = false; for (const bool g : gates) any = any || g;
		for (int m = 0; m < kMods; ++m) if (! s.mod[(size_t) m].note && ! s.still) shared[(size_t) m].tick(s.mod[(size_t) m], c, any, keys[(size_t) m].n);
	}
	// le somme per una voce; quando la nota comincia si chiama due volte senza avanzare il resto
	void tick(int v, const Settings& s, const Clock& c, Sums& sums)
	{
		std::array<double, kSources> x; x[kEnv] = env[(size_t) v].tick(s.attack, s.decay, rate); x[kLfo] = lfo; x[kVel] = vel[(size_t) v]; x[kWheel] = wheel;
		for (int m = 0; m < kMods; ++m) { const auto& q = s.mod[(size_t) m]; auto& u = q.note ? voice[(size_t) v][(size_t) m] : shared[(size_t) m]; if (q.note && moves(v, m, s)) u.tick(q, c, gates[(size_t) v], keys[(size_t) m].n); for (int i = 0; i < 4; ++i) x[(size_t) (kA1 + m * 4 + i)] = u.out[(size_t) i]; }
		sums.fill(0); for (const auto& l : s.link) if (l.src >= 0 && l.src < kSources && l.dst >= 0 && l.dst < Dests) sums[(size_t) l.dst] += l.amount * x[(size_t) l.src];
		if (v == newest) shown = x;
	}
	// senza voci le sorgenti comuni si muovono lo stesso sullo schermo
	void rest(const Settings& s, const Clock& c) { shown[kEnv] = env[(size_t) newest].tick(s.attack, s.decay, rate); shown[kLfo] = lfo; shown[kWheel] = wheel; for (int m = 0; m < kMods; ++m) { const auto& q = s.mod[(size_t) m]; auto& u = q.note ? voice[(size_t) newest][(size_t) m] : shared[(size_t) m]; if (q.note && moves(newest, m, s)) u.tick(q, c, gates[(size_t) newest], keys[(size_t) m].n); for (int i = 0; i < 4; ++i) shown[(size_t) (kA1 + m * 4 + i)] = u.out[(size_t) i]; } }
	const Unit& watched(int m, bool note) const { return note ? voice[(size_t) newest][(size_t) m] : shared[(size_t) m]; }
	double controlRate() const { return rate; }
private:
	bool moves(int v, int m, const Settings& s) { auto& o = once[(size_t) v][(size_t) m]; const bool y = ! s.still || o; o = false; return y; }      // fermi, danno un solo valore per nota
	// le 17 onde del Poly LFO di Frames, ricostruite dalle formule (frames/resources/waveforms.py, licenza MIT, (c) Emilie Gillet)
	void makeWaves()
	{
		static constexpr uint8_t random[256] { 205,134,30,163,23,84,109,141,160,178,202,33,87,51,180,8,232,103,194,121,73,192,24,105,72,99,222,20,142,140,84,248,73,130,37,50,215,1,200,213,239,248,212,16,103,95,129,250,209,48,178,174,255,123,186,203,66,41,178,230,234,79,244,185,5,185,148,244,189,50,242,219,114,210,255,144,150,108,229,113,147,168,77,5,214,81,96,46,212,47,247,178,154,126,181,66,166,159,213,91,244,16,221,141,227,191,53,124,151,222,204,244,44,27,160,95,166,175,121,170,243,46,179,114,134,23,171,233,84,247,44,14,15,199,144,34,123,168,238,138,72,55,189,127,42,245,91,102,175,238,98,89,95,43,45,164,249,18,33,209,199,250,53,239,31,178,233,133,102,197,210,243,17,49,200,172,69,0,151,209,117,168,132,244,210,102,228,68,138,64,135,124,250,131,77,56,142,98,218,15,22,128,93,190,26,245,174,10,21,162,198,73,76,69,71,19,138,1,189,215,27,68,41,143,244,48,239,131,66,198,87,82,212,57,37,61,46,68,89,209,80,214,9,148,151,151,166,228,51,10,86,144,186,209,212,28 };
		const auto sn = [](double x) { return std::sin(6.283185307179586 * x); }; const auto tri = [](double t) { return t < .5 ? 2 * t : 2 - 2 * t; }; const auto s3 = [&](double t) { return sn(t) + .7 * sn(3 * t); };
		const auto fold = [&](double t, double a) { double v = (1 + a) * (2 * tri(std::fmod(t + .5, 1.0)) - 1); if (v > 1) v = 2 - v; if (v < -1) v = -2 - v; return -v; };
		for (int k = 0; k < 17; ++k) {
			std::array<double, 256> w; double run = 0;
			for (int i = 0; i < 256; ++i) {
				const double t = i / 256.0; double v = 0;
				switch (k) { case 0: v = t * t * t * t; break; case 1: v = t; break; case 2: v = tri(t); break; case 3: v = (255 - i) / 256.0; break; case 4: { const double u = (255 - i) / 256.0; v = u * u * u * u; break; } case 5: v = std::max(sn(t), 0.0) * (1 - std::cos(12.566370614359172 * t)) / 2; break; case 6: v = t < .5; break; case 7: v = std::pow(sn(t), 3); break; case 8: v = sn(t); break; case 9: v = sn(t) + .7 * sn(2 * t); break; case 10: v = s3(t); break; case 11: v = sn(t) + .7 * sn(5 * t); break;
					case 12: if (i > 0) { const double d = s3(t) - s3((i - 1) / 256.0); run += d > 0 ? 1 : d < 0 ? -1 : 0; } v = run; break; case 13: v = fold(t, 1); break; case 14: v = fold(t, .5); break; case 15: v = std::pow(2, 4 * tri(t)) - 1; break; default: v = random[i]; }
				w[(size_t) i] = v;
			}
			const auto [lo, hi] = std::minmax_element(w.begin(), w.end()); for (int i = 0; i <= 256; ++i) waves[(size_t) (k * 257 + i)] = (float) ((w[(size_t) (i % 256)] - *lo) / (*hi - *lo));
		}
	}
	double rate = 3000, phase = 0, lfo = 0; int count = 0; std::array<Unit, kMods> shared; std::array<std::array<Unit, kMods>, Voices> voice; std::array<Decay, Voices> env; std::array<double, Voices> vel {}; std::array<bool, Voices> gates {}; std::array<std::array<bool, kMods>, Voices> once {}; std::array<float, 17 * 257> waves {};
};
}
