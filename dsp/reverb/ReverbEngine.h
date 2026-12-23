// Cex Reverb: pre-delay, modelli Classic (Plate.h) e Space (SpaceEngine.h), Width, Duck, Tail Mix. Senza JUCE.
// Stessa struttura del device M4L (cex_audio_Reverb).
#pragma once
#include "Plate.h"
#include "PreDelayEngine.h"
#include "SpaceEngine.h"
#include <complex>
#include <limits>

namespace cexreverb {
enum Model { Classic, Space };
inline constexpr double kBeats[] { .125, 1.0 / 6, .25, .375, 1.0 / 3, .5, .75, 2.0 / 3, 1, 1.5, 2 };   // Pre-Delay a valori di nota, in battiti

struct Settings
{
	double time = .55, diffusion = .62, damping = .4, lowcut = .15, input = 0, rate = .5, width = 1, duck = 0, tailMix = 1, mix = .35, level = 0;
	double size = .7, pitch = 0, tone = 0, preMs = 0, modAmt = .25; int model = Classic; bool freeze = false;
};

// ---- com'e' fatta la coda: le stesse formule dei due motori, per il pannello
// filtro passa-basso y += c (x - y) e passa-alto con polo r, alla frequenza f
inline double lowpassAt(double c, double f, double sr) { return c >= 1 ? 1 : c / std::abs(1.0 - (1 - c) * std::polar(1.0, -2 * 3.14159265358979 * f / sr)); }
inline double highpassAt(double r, double f, double sr) { const auto z = std::polar(1.0, -2 * 3.14159265358979 * f / sr); return std::abs((1.0 - z) / (1.0 - r * z)) * (1 + r) / 2; }
struct Loop { double c, r, rate, gain, k, lines, pass[4]; };   // filtri nell'anello e loro frequenza, guadagno di mezzo giro, coefficiente e secondi dei diffusori, secondi dei due ritardi lunghi
inline Loop loopOf(const Settings& s, double sr)
{
	if (s.model == Classic) { const double at = sr / plate::factorFor(sr); return { std::clamp(1.01 - s.damping, 0.0, 1.0), std::clamp(1 - s.lowcut * s.lowcut, 0.0, 1.0), at, std::clamp(s.time, 0.0, 1.25), std::clamp(s.diffusion, 0.0, 1.0), (6261 + 4501) / at, { 2182 / at, 2690 / at, 2525 / at, 2197 / at } }; }
	const double dp = 1 - (1 - s.damping) * (1 + std::min(s.tone, 0.0)), lw = 1 - (1 - s.lowcut) * (1 - std::max(s.tone, 0.0)), on = std::clamp((std::abs(s.pitch) - .3) / .4, 0.0, 1.0);
	const double z = (.05 + .94 * s.size) / 32000, shifted = .55 * .55 * .75 * on, plain = (1 - .15 * on) * (1 - .15 * on);
	return { 1 - (.07 + .9 * dp), .995 - .2 * lw * lw, 32000, (s.time + .15 * std::abs(s.pitch) / 24) * std::sqrt(plain + shifted), .3 + .5 * s.diffusion, 8193 * z, { 1253 * z, 1738 * z, 1513 * z, 1363 * z } };
}
// secondi per scendere di 60 dB alla frequenza f; infinito se la coda non scende
inline double fallTime(const Settings& s, double f, double sr)
{
	if (s.freeze) return std::numeric_limits<double>::infinity();
	const auto l = loopOf(s, sr); const double g = l.gain * lowpassAt(l.c, std::min(f, l.rate / 2), l.rate) * (s.model == Space ? highpassAt(l.r, f, l.rate) : 1.0);
	if (g >= .9995) return std::numeric_limits<double>::infinity();
	if (g < 1e-6) return 0;
	// si cerca la discesa x (neper al secondo) per cui un giro intero rende la stessa energia. Un diffusore non perde
	// niente, ma trattiene il suono: con Diffusion alta risuona da solo e la coda dura di piu'
	const double k2 = l.k * l.k; double top = 7000; for (const double d : l.pass) if (l.k > 0) top = std::min(top, -std::log(l.k) / d);
	double lo = 0, hi = top;
	if (l.k > .9999) return 6.9078 * l.lines / (-2 * std::log(g));
	for (int i = 0; i < 40; ++i) {
		const double x = (lo + hi) / 2; double e = 4 * std::log(g) + 2 * x * l.lines;
		for (const double d : l.pass) { const double q = std::exp(2 * x * d), den = 1 - k2 * q; e += den > 1e-12 ? std::log(k2 + (1 - k2) * (1 - k2) * q / den) : 100; }
		(e < 0 ? lo : hi) = x;
	}
	return 6.9078 / std::max(lo, 1e-6);
}
// dove i filtri tolgono 3 dB: a ogni passaggio, o solo in uscita per Low Cut nel modello Classic
inline double dampingCorner(const Settings& s, double sr)
{
	const auto l = loopOf(s, sr); double lo = std::log(20.0), hi = std::log(20000.0);
	for (int i = 0; i < 40; ++i) { const double m = (lo + hi) / 2, f = std::exp(m); (f < l.rate / 2 && lowpassAt(l.c, f, l.rate) < .70795 ? hi : lo) = m; }
	return std::exp(lo);
}
inline double lowCutCorner(const Settings& s, double sr)
{
	const auto l = loopOf(s, sr); double lo = std::log(20.0), hi = std::log(20000.0);
	for (int i = 0; i < 40; ++i) { const double m = (lo + hi) / 2, f = std::exp(m); (f > l.rate / 2 || highpassAt(l.r, f, l.rate) > .70795 ? hi : lo) = m; }
	return std::exp(lo);
}

class Engine
{
public:
	double tail[2] {};                                 // la coda prima del Dry/Wet
	void prepare(double sampleRate)
	{
		sr = sampleRate; ramp = std::max(1, (int) (sr * .02)); classic.prepare(sr); space.prepare(sr); pre.prepare(sr); env = 0; first = true; asleep = false;
	}
	void set(const Settings& q)
	{
		s = q; auto db = [](double v) { return std::pow(10.0, v / 20); };
		const double t[] { db(s.input), s.width, s.duck, s.freeze ? s.tailMix : 1, s.mix, db(s.level) };
		for (size_t i = 0; i < r.size(); ++i) r[i].set(t[i], first ? 0 : ramp);
		pre.set(PreDelayEngine::p_pd, s.preMs); classic.set(s.time, s.diffusion, s.damping, s.lowcut, s.rate, s.freeze); if (first) classic.jumpDiffusion();
		using P = SpaceEngine; const std::pair<int, double> v[] { { P::p_model, s.model }, { P::p_size, s.size }, { P::p_pitch, s.pitch }, { P::p_tone, s.tone }, { P::p_modamt, s.modAmt }, { P::p_modrate, s.rate }, { P::p_time, s.time }, { P::p_diff, s.diffusion }, { P::p_damp, s.damping }, { P::p_lowcut, s.lowcut }, { P::p_freeze, s.freeze ? 1 : 0 } };
		for (const auto& [k, x] : v) space.set(k, x);
		if (first) { space.m_sz = .05 + .94 * s.size; space.m_fz = s.freeze ? 1 : 0; }      // si parte gia' dai valori giusti
		first = false;
	}
	void tick(double& L, double& R) noexcept
	{
		double p[6]; for (size_t i = 0; i < 6; ++i) p[i] = r[i].next();
		const double raw = std::abs(L) + std::abs(R); env += (raw - env) / std::max(1.0, sr * (raw > env ? 220.0 : 8820.0) / 44100);
		const double x[] { L * p[0], R * p[0] }; double d[2], in[4] {}, w[2]; pre.tick(x, d); in[0] = d[0]; in[1] = d[1];
		// con Space, finita la dissolvenza, Classic dorme e si sveglia senza la vecchia coda
		if (s.model == Classic || space.m_fade < 1) { if (asleep) { classic.wipe(); asleep = false; } classic.tick(d[0], d[1], in[2], in[3]); } else asleep = true;
		space.tick(in, w);
		const double mid = (w[0] + w[1]) * .5, side = (w[0] - w[1]) * .5 * p[1], g = (1 - std::clamp(env * 4, 0.0, 1.0) * p[2]) * p[3];
		tail[0] = (mid + side) * g; tail[1] = (mid - side) * g;
		L = (L * (1 - p[4]) + tail[0] * p[4]) * p[5]; R = (R * (1 - p[4]) + tail[1] * p[4]) * p[5];
	}
	void seed(uint32_t v) { space.seedNoise(v); }
private:
	struct Ramp { double v = 0, to = 0, inc = 0; int left = 0; void set(double x, int n) { if (n == 0) { v = to = x; left = 0; } else if (x != to) { to = x; left = n; inc = (x - v) / n; } } double next() { if (left > 0) v = --left == 0 ? to : v + inc; return v; } };
	plate::Engine classic; SpaceEngine space; PreDelayEngine pre; std::array<Ramp, 6> r; Settings s; double sr = 48000, env = 0; int ramp = 960; bool first = true, asleep = false;
};
}
