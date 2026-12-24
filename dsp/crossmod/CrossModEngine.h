// Cex CrossMod: traccia e sidechain, guadagni, Noise, nucleo (Xmod.h) o modi Doppler / Cheby / Bits (modes.genexpr), uscita. Senza JUCE.
// Lo schema e' quello del device M4L cex_audio_CrossMod. Il nucleo gira sempre fra 44,1 e 48 kHz; tutto il resto, segnale
// diretto compreso, aspetta il suo ritardo (latency()), cosi' Dry/Wet non fa da filtro a pettine.
#pragma once
#include "ModesEngine.h"
#include "SibilEngine.h"
#include "Xmod.h"
#include <memory>

namespace cexcross {
enum Mode { XMod, Shift, Doppler, Cheby, Bits };
enum Source { Side, Sine, Tri, Saw };
struct Settings
{
	double algo = .25, timbre = .5, freq = 45, fine = 0, carrier = 0, modulator = 0, mix = 1, level = 0, rate = .3, radius = .4, noise = 0;
	int mode = XMod, source = Saw, space = 1; bool swap = false;
	bool vocoder() const { return mode == XMod && algo >= .675; }       // da qui in su il vocoder suona, da 0.725 da solo
};
inline double hzOf(double semis) { return 440 * std::pow(2, (semis - 69) / 12); }
inline double dbGain(double d) { return std::pow(10, d / 20); }
inline double potOf(double dB) { return std::clamp((dB + 24) / 36, 0.0, 1.0); }      // in Shift le manopole dei livelli sono Feedback e quantita'
inline int factorFor(double sr) { return sr > 140000 ? 4 : sr > 70000 ? 2 : 1; }
inline constexpr double kPot = .85;                                      // manopole di livello del modulo in X-Mod, fisse come nel device

// uscita per una coppia modulatore / portante, per la mappa del pannello (X-Mod sotto il vocoder: xmod::curve)
inline double transfer(const Settings& s, double m, double c)
{
	if (s.mode == Cheby) { const double x = std::acos(std::clamp((m + c) * std::pow(4, s.timbre * 2 - 1), -1.0, 1.0)), n = 1 + 15 * s.algo, i = std::floor(n), a = std::cos(i * x); return a + (std::cos((i + 1) * x) - a) * (n - i); }
	const double st = std::pow(2, 15 * s.algo), l = s.timbre * 2; auto q = [st](double v) { return (int) std::floor(std::clamp(std::floor(v * 32768 / st + .5) * st, -32768.0, 32767.0)); };
	const int a = q(m), b = q(c), an = a & b, xo = a ^ b; return (a + (an - a) * std::min(l, 1.0) + (xo - an) * std::max(l - 1, 0.0)) / 32768;
}

// da e verso la frequenza del nucleo: 48 F + 1 coefficienti, ritardo 24 F campioni per verso
class Rate
{
public:
	void prepare(int f)
	{
		F = f; T = 48 * F + 1; h.assign((size_t) T, 0); x.assign((size_t) T * 2, 0); y.assign(49 * 2, 0); xp = yp = 0; double sum = 0;
		auto bessel = [](double v) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= v / (2 * k) * v / (2 * k); s += t; } return s; };
		for (int i = 0; i < T; ++i) { const double d = i - 24.0 * F, a = 3.14159265358979 * .9 / F * d, r = d / (24.0 * F); h[(size_t) i] = (float) ((d == 0 ? 1 : std::sin(a) / a) * bessel(8 * std::sqrt(std::max(0.0, 1 - r * r)))); sum += h[(size_t) i]; }
		for (auto& v : h) v = (float) (v / sum);
	}
	void push(float v) noexcept { xp = xp == 0 ? T - 1 : xp - 1; x[(size_t) xp] = x[(size_t) (xp + T)] = v; }
	float down() const noexcept { float s = 0; const float* p = x.data() + xp; for (int i = 0; i < T; ++i) s += p[i] * h[(size_t) i]; return s; }
	void pushBase(float v) noexcept { yp = yp == 0 ? 48 : yp - 1; y[(size_t) yp] = y[(size_t) (yp + 49)] = v; }
	float up(int phase) const noexcept { float s = 0; const float* p = y.data() + yp; for (int j = 0, k = phase; k < T; ++j, k += F) s += p[j] * h[(size_t) k]; return s * (float) F; }
private:
	int F = 1, T = 49, xp = 0, yp = 0; std::vector<float> h, x, y;
};

class Engine
{
public:
	enum Tap { Mod, Car, Out };
	double pos[2] {}, peakMod = 0, peakCar = 0, peakOut[2] {};          // posizione in Doppler; massimi dall'ultima lettura
	float* tap[3] {};                                                    // se ci sono, qui vanno modulatore, portante e uscita (canale sinistro)
	const xmod::Vocoder& vocoder() const { return core[0]->vocoder(); }
	bool vocoderRuns() const { return now.mode == XMod && par.algo >= .675f; }
	int latency() const { return F * 66 + (F > 1 ? 48 * F : 0); }

	void prepare(double sampleRate)
	{
		sr = sampleRate; F = factorFor(sr); xmod::waves(); const double base = sr / F; fresh = std::make_unique<xmod::Core>(base); for (int c = 0; c < 2; ++c) core[(size_t) c] = std::make_unique<xmod::Core>(base);
		for (auto& r : rate) r.prepare(F); modes.prepare(sr); sibil.prepare(sr); line.assign((size_t) latency() * 6, 0); at = 0; clear();
		k10 = 1 - std::exp(-1 / (.01 * sr)); kPotStep = (float) (1 - std::pow(1 - .33 * .08, 60 * 44100.0 / base / 64)); first = true; gate = 1; hold = 0;
	}
	void set(const Settings& n)
	{
		s = n; if (first) { now = n; aim(); }
		const bool shift = now.mode == Shift; tC = shift ? 1 : dbGain(s.carrier); tM = shift ? 1 : dbGain(s.modulator); tSwap = s.swap && now.source == Side ? 1 : 0; tMix = s.mix; tLevel = dbGain(s.level);
		if (first) { gC = tC; gM = tM; sw = tSwap; mx = tMix; lv = tLevel; }
		const double hz = hzOf(s.freq + s.fine / 100); par.freq = (float) hz; using E = ModesEngine;
		modes.set(E::p_p1, s.algo); modes.set(E::p_p2, s.timbre); modes.set(E::p_freq, hz); modes.set(E::p_rate, s.rate); modes.set(E::p_radius, s.radius);
		sibil.set(SibilEngine::p_algo, s.algo); sibil.set(SibilEngine::p_amt, s.noise); target[0] = (float) (shift ? potOf(s.carrier) : kPot); target[1] = (float) (shift ? potOf(s.modulator) : kPot);
		if (first) { choose(); first = false; }
	}
	// n campioni; side = sidechain mono, o nullptr
	void process(float* L, float* R, const float* side, int n) noexcept
	{
		const int D = latency(); const double fade = 1 / (.004 * sr);
		for (int i = 0; i < n; ++i) {
			// un cambio di Mode, Source o Space passa dal silenzio: si chiude, si cambia, si aspetta il ritardo, si riapre
			if (s.mode != now.mode || s.source != now.source || s.space != now.space) { gate -= fade; if (gate <= 0) { gate = 0; const bool was = now.mode < Doppler; now = s; aim(); if (! was && now.mode < Doppler) clear(); choose(); set(Settings(s)); hold = std::max(D, (int) (.009 * sr)); } }
			else if (hold > 0) --hold; else gate = std::min(1.0, gate + fade);
			gC += (tC - gC) * k10; gM += (tM - gM) * k10; sw += (tSwap - sw) * k10; mx += (tMix - mx) * k10; lv += (tLevel - lv) * k10;
			const double in[2] { L[i], R[i] }, sd = side != nullptr ? side[i] : 0; double car[2], mod[2]; for (int c = 0; c < 2; ++c) { car[c] = (in[c] * sw + sd * (1 - sw)) * gC; mod[c] = (in[c] * (1 - sw) + sd * sw) * gM; }
			double wet[2] {}, noise[2] {}, tm = 0, tc = 0;
			if (now.mode < Doppler) {
				sibil.tick(mod, noise);
				if (F == 1) for (int c = 0; c < 2; ++c) { inC[c][fill] = (float) (car[c] + noise[c]); inM[c][fill] = (float) mod[c]; }
				else { for (int c = 0; c < 2; ++c) { rate[c].push((float) (car[c] + noise[c])); rate[2 + c].push((float) mod[c]); if (phase == 0) { inC[c][fill] = rate[c].down(); inM[c][fill] = rate[2 + c].down(); } } }
				if (phase == 0) {
					if (++fill == xmod::kBlock) { fill = 0; block(); }
					if (F > 1) for (int c = 0; c < 2; ++c) rate[c].pushBase(out[c][fill]);
				}
				for (int c = 0; c < 2; ++c) wet[c] = F == 1 ? out[c][fill] : rate[c].up(phase); tm = core[0]->tapMod[fill]; tc = core[0]->tapCar[fill];
				phase = phase + 1 == F ? 0 : phase + 1;
			}
			// il resto aspetta il nucleo
			double* q = line.data() + (size_t) at * 6; const double late[6] { q[0], q[1], q[2], q[3], q[4], q[5] }; q[0] = in[0]; q[1] = in[1]; q[2] = car[0]; q[3] = car[1]; q[4] = mod[0]; q[5] = mod[1]; at = at + 1 == D ? 0 : at + 1;
			const double e[7] { wet[0], wet[1], late[2], late[3], late[4], late[5], gC }; double o[6]; modes.tick(e, o); pos[0] = o[2]; pos[1] = o[3];
			if (now.mode >= Doppler) { tm = now.mode == Doppler ? (late[4] + late[5]) * .5 : late[4]; tc = now.mode == Doppler ? (now.source == Side ? late[2] : 0) : o[4]; }
			L[i] = (float) ((late[0] * (1 - mx) + o[0] * gate * mx) * lv); R[i] = (float) ((late[1] * (1 - mx) + o[1] * gate * mx) * lv);
			if (tap[0] != nullptr) { *tap[Mod]++ = (float) tm; *tap[Car]++ = (float) tc; *tap[Out]++ = L[i]; }
			peakMod = std::max(peakMod, std::abs(tm)); peakCar = std::max(peakCar, std::abs(tc)); peakOut[0] = std::max(peakOut[0], (double) std::abs(L[i])); peakOut[1] = std::max(peakOut[1], (double) std::abs(R[i]));
		}
	}

private:
	void clear() { for (int c = 0; c < 2; ++c) { *core[(size_t) c] = *fresh; core[(size_t) c]->seed(c ? 0x9e3779b9u : 0x21u); std::fill_n(inC[c], xmod::kBlock, 0.0f); std::fill_n(inM[c], xmod::kBlock, 0.0f); std::fill_n(out[c], xmod::kBlock, 0.0f); } fill = phase = 0; }
	// dopo un cambio le manopole del nucleo partono gia' al loro posto
	void aim() { const bool sh = now.mode == Shift; pot[0] = (float) (sh ? potOf(s.carrier) : kPot); pot[1] = (float) (sh ? potOf(s.modulator) : kPot); pot[2] = (float) s.algo; pot[3] = (float) s.timbre; }
	void choose() { modes.set(ModesEngine::p_mode, now.mode); modes.set(ModesEngine::p_src, now.source); modes.set(ModesEngine::p_space, now.space); sibil.set(SibilEngine::p_mode, now.mode); }
	void block() noexcept
	{
		const float to[4] { target[0], target[1], (float) s.algo, (float) s.timbre }; for (int i = 0; i < 4; ++i) { pot[i] += (to[i] - pot[i]) * kPotStep; if (std::abs(to[i] - pot[i]) < 1e-6f) pot[i] = to[i]; }
		par.drive[0] = pot[0] * pot[0]; par.drive[1] = pot[1] * pot[1]; par.algo = pot[2]; par.timbre = pot[3]; par.source = now.source;
		for (int c = 0; c < 2; ++c) core[(size_t) c]->process(inC[c], inM[c], out[c], par, now.mode == Shift);
	}

	Settings s, now; double sr = 48000, k10 = 0, gate = 1, gC = 1, gM = 1, sw = 0, mx = 1, lv = 1, tC = 1, tM = 1, tSwap = 0, tMix = 1, tLevel = 1; float kPotStep = .025f, pot[4] {}, target[2] {}; bool first = true;
	int F = 1, hold = 0, fill = 0, phase = 0, at = 0; xmod::Params par; std::array<std::unique_ptr<xmod::Core>, 2> core; std::unique_ptr<xmod::Core> fresh; ModesEngine modes; SibilEngine sibil; Rate rate[4];
	float inC[2][xmod::kBlock] {}, inM[2][xmod::kBlock] {}, out[2][xmod::kBlock] {}; std::vector<double> line;
};
}
