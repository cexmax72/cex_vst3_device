// Drunk: due passeggiate a caso con i loro clock. E' il modo "Two Drunks" dei Parasites per Tides di Matthias Puech
// (tides/generator.cc, su codice di Emilie Gillet, licenza MIT), riscritto alla frequenza di controllo.
// Evolve (i comandi vagano da soli) e Breath (i silenzi) sono nostri, da cex_mod_RandomMod.
#pragma once
#include "ModTables.h"
#include <algorithm>
#include <cmath>

namespace cexmod {
class Drunk
{
public:
	struct Set { double hz = 1, interp = .6, random = .4, step = .6, evolve = 0, width = .5, breath = 0; bool freeze = false; };
	void seed(uint32_t s) noexcept { rng = s * 2654435761u + 12345u; }
	// phase: fase della DAW con Sync, altrimenti -1. Uscite: passo 1, clock 1, passo 2, clock 2
	void tick(const Set& s, double rate, double phaseOf, double* out) noexcept
	{
		// ---- Evolve: ogni comando scivola verso mete casuali, un viaggio dura 8 s x 0.6-1.4
		for (auto& t : trip) { t.at += 1 / (rate * t.len); if (t.at >= 1) { t.at = 0; t.from = t.to; t.to = unit() * 2 - 1; t.len = 8 * (.6 + .8 * unit()); } const double w = t.at * t.at * (3 - 2 * t.at); t.now = (t.from + (t.to - t.from) * w) * s.evolve; }
		const auto moved = [&](double v, int i) { return std::clamp(v + trip[i].now, 0.0, 1.0); }; const double hz = phaseOf >= 0 ? s.hz : std::clamp(s.hz * std::exp2(3 * trip[0].now), .02, 40.0);
		const int shape = (int) ((moved(s.interp, 1) * 2 - 1) * 32767), slope = (int) ((moved(s.random, 2) * 2 - 1) * 32767), smooth = (int) ((moved(s.step, 3) * 2 - 1) * 32767), pw = (int) (moved(s.width, 4) * 32767);
		inc = (uint32_t) std::min(std::max(hz / rate, 1e-7) * 4294967296.0, 1073741824.0); if (dinc == 0) dinc = inc; const int pitch = (int) (1536 * std::log2(hz));
		if (delayLeft) { if (delayLeft == 1) { dph = 0; wrapOn = true; } --delayLeft; }
		if (ph < inc && (std::abs(slope - oldSlope) > 4096 || std::abs(pitch - oldPitch) > 512)) { oldSlope = slope; oldPitch = pitch; pickDelay(slope); pickDivider(slope); }
		if (dph < dinc) {
			pickDelay(slope); const int a = std::clamp(pw - (slope + 32768) / 2, 0, 65535), b = std::clamp(pw + (slope + 32768) / 2, 0, 65535); const uint32_t lo = dinc / 3000, hi = 65535 - std::min(dinc / 3000, 32000u); const uint64_t t = (uint64_t) (word() >> 16) * (uint64_t) (b - a) / 32767 + (uint64_t) a; thresh = (uint32_t) std::clamp<uint64_t>(t, std::min(lo, hi), hi);
			walk(0, 65536u - (uint32_t) (smooth + 32768));
		}
		if (vph < inc / divider) { pickDivider(slope); walk(1, (uint32_t) (smooth + 32768)); }
		const auto go = [&](int i, uint16_t sh, uint32_t p) { const int c = cur[i], n = next[i]; val[i] = (uint16_t) std::clamp((n - c) * (int) bent(sh, n > c, p) / 32768 + c, 0, 65535); };
		go(0, (uint16_t) (shape + 32768), dph); go(1, (uint16_t) (65535 - (shape + 32768)), vph);
		const uint32_t lo = inc / divider / 3000, hi = 65535 - std::min(inc / 3000, 32000u), w = std::clamp((uint32_t) pw, std::min(lo, hi), hi);
		const double o[] { val[0] / 32767.5 - 1, (dph >> 16) < thresh ? 1.0 : 0.0, val[1] / 32767.5 - 1, count == 0 && (ph >> 16) < w ? 1.0 : 0.0 };
		if (running && ph > 0xffffffffu - inc) { count = (count + 1) % divider; if (count == 0 && s.freeze) running = false; }
		if (wrapOn && dph > 0xffffffffu - dinc && s.freeze) wrapOn = false;
		if (! s.freeze) running = wrapOn = true;
		if (wrapOn) dph += dinc;
		if (running) {
			const uint32_t was = ph;
			if (phaseOf >= 0) { const double e = phaseOf - (double) ph / 4294967296.0, d = e - std::floor(e + .5); if (std::fabs(d) > .08) ph = (uint32_t) (int64_t) (phaseOf * 4294967295.0); else ph += inc + (uint32_t) (int32_t) (d * .1 * inc); } else ph += inc;
			if (ph < was && ph >= inc) ph = inc - 1;                      // il giro si riconosce dalla fase piu' piccola di un passo
			vph = ph / divider + 0xffffffffu / divider * count;
		}
		// ---- Breath: fra un silenzio e l'altro 75 - 60 x Breath secondi, +-30 %; il silenzio dura 4 s, con 1 s per lato
		if (s.breath < .005) { until = 0; resting = false; } else { if (until <= 0) { if (armed) resting = ! resting; armed = true; until = resting ? 4 * rate : (75 - 60 * s.breath) * (.7 + .6 * unit()) * rate; } --until; }
		rest = std::clamp(rest + (resting ? 1 : -1) / rate, 0.0, 1.0); const double g = 1 - rest * rest * (3 - 2 * rest); for (int i = 0; i < 4; ++i) out[i] = o[i] * g;
	}
private:
	struct Trip { double at = 1, len = 8, from = 0, to = 0, now = 0; };
	uint32_t word() noexcept { return rng = rng * 1664525u + 1013904223u; }
	double unit() noexcept { return word() / 4294967296.0; }
	static uint16_t at(const int16_t* t, uint32_t p) noexcept { const uint32_t i = p >> 5; return (uint16_t) (t[i] + ((t[i + 1] - t[i]) * (int) (p & 31) >> 5)); }
	static int mix(int a, int b, uint16_t f) noexcept { return a + (int) (((int64_t) (b - a) * f) >> 16); }
	static uint16_t bent(uint16_t sh, bool up, uint32_t phase) noexcept
	{
		sh = (uint16_t) ((sh >> 2) * 3); const int i = sh >> 13; const uint16_t f = (uint16_t) (sh << 3); const uint32_t p = phase >> 17; const auto* e1 = up ? tab::spikyExp : tab::bumpExp; const auto* e2 = up ? tab::bumpExp : tab::spikyExp;
		switch (i) { case 0: return (uint16_t) mix(32767, at(e1, p), f); case 1: return (uint16_t) mix(at(e1, p), at(tab::spiky, p), f); case 2: return (uint16_t) mix(at(tab::spiky, p), at(tab::linear, p), f); case 3: return (uint16_t) mix(at(tab::linear, p), at(tab::bump, p), f); case 4: return (uint16_t) mix(at(tab::bump, p), at(e2, p), f); default: return (uint16_t) mix(at(e2, p), ((int16_t) at(tab::walkFold, p) + 32768) >> 1, f); }
	}
	// passo casuale, alternando verso l'alto e verso il basso, ripiegato ai bordi
	void walk(int i, uint32_t most) noexcept { cur[i] = val[i]; int n = next[i] + (int16_t) ((up[i] ? 1 : -1) * (int) (((uint64_t) (word() >> 16) * most) >> 16)); if (n > 65535) n = 131070 - n; if (n < 0) n = -n; next[i] = (uint16_t) n; up[i] = ! up[i]; }
	void pickDelay(int slope) noexcept { const uint64_t period = 0xffffffffu / inc; uint64_t r = (uint64_t) (slope + 32768); r = (r * r) >> 16; const uint64_t most = (period * r) >> 16; const uint64_t d = ((word() >> 16) * most) >> 11; dinc = (uint32_t) std::max<uint64_t>(1, 0xffffffffu / (period + d)); }
	void pickDivider(int slope) noexcept { const uint32_t p = (uint32_t) (slope + 32768); if (p > 65535 - 256) { divider = 1; return; } const double u = ((word() >> 16) + 1) / 65537.0; divider = p == 0 ? 1u : (uint32_t) std::clamp(std::floor(std::log(u) / std::log(p / 65536.0)) + 1, 1.0, 512.0); }
	uint32_t rng = 1, inc = 0, dinc = 0, ph = 0, dph = 0, vph = 0, delayLeft = 0, divider = 1, count = 0, thresh = 0; int oldSlope = 99999, oldPitch = 99999; uint16_t val[2] { 32768, 32768 }, cur[2] { 32768, 32768 }, next[2] { 32768, 32768 }; bool up[2] { true, true }, running = true, wrapOn = true, armed = false, resting = false; double until = 0, rest = 0; Trip trip[5];
};
}
