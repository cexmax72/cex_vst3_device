// La voce di una traccia: campione, Tune, Start, Decay, Drive, filtro a 12 dB, Pan, Level, e le quattro sorgenti di modulazione.
// Stesso calcolo di voice.genexpr del device M4L; le parti lente si aggiornano ogni 16 campioni.
#pragma once
#include "Sound.h"

namespace cexod {
constexpr int kSources = 4, kTargets = 8;               // LFO 1, LFO 2, Random, Velocity > Tune, Start, Decay, Cutoff, Reso, Drive, Pan, Level
inline constexpr const char* kSourceNames[kSources] { "LFO 1", "LFO 2", "Random", "Velocity" };
inline constexpr const char* kTargetNames[kTargets] { "Tune", "Start", "Decay", "Cutoff", "Reso", "Drive", "Pan", "Level" };
inline constexpr const char* kShapes[6] { "Sine", "Tri", "Saw", "Ramp", "Square", "S&H" };
inline constexpr const char* kLfoRates[11] { "1/32", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars" };
inline double lfoBeats(int r, double bar) { constexpr double b[] { .125, .25, 1.0 / 3, .5, 2.0 / 3, 1, 2 }; return r < 7 ? b[r] : bar * std::exp2(r - 7); }
struct VoiceSet
{
	double tune = 0, start = 0, decay = 2000, cutoff = 20000, reso = 0, drive = 0, pan = 0, level = 0, send = 0, macroCut = 0, macroDecay = 0;      // decay in ms, level in dB
	std::array<double, 2> cycles { 1, .25 }; std::array<int, 2> shape {}; std::array<std::array<float, kTargets>, kSources> amount {};                 // cycles = giri per battito
};

class Voice
{
public:
	void prepare(double rate, uint32_t seed)
	{
		sr = rate; const double q = 44100 / rate; rnd.s = seed; gGain = 1 - std::pow(.99, q); gCut = std::pow(.995, q); fade = std::exp(-1 / (.0015 * sr)); ph = pho = far; env = go = a1 = a2 = b1 = b2 = sl = sr_ = ss = 0; cn = 16; moved = false;
	}
	void use(const Sound* s) { if (s != snd) { snd = s; ph = pho = far; go = 0; } }
	double source(int s) const { return src[(size_t) s]; }
	double heard() const { return ph < far ? ph : -1; }        // punto del campione che suona adesso
	bool resting() const { return rest; }

	void hit(float vel, float pitch, float cut, float pan, const VoiceSet& v, double beat)
	{
		if (snd == nullptr || snd->size() < 2) return;
		src[2] = rnd.next() * 2 - 1; src[3] = std::min(1.0f, vel); const double old = inc; modulate(v, beat); cn = 0;
		pho = ph; inco = old; go = env * g; lcut = cut; lpan = pan;
		base = std::exp2((std::clamp(v.tune, -48.0, 48.0) + pitch) / 12) * snd->rate / sr; inc = base * std::exp2(2 * md[0]);
		const double st = std::clamp(v.start + md[1], 0.0, 1.0); ph = std::floor(st * snd->size()); sc = md[3]; env = 1; g = vel * vel; fin = st > 0 ? 0 : 1; w = freqOf(v); moved = true;
	}
	// aggiunge n campioni al bus asciutto e alla mandata; beat = posizione del primo
	void render(double* L, double* R, double* sL, double* sR, int n, const VoiceSet& v, double beat, double perSample)
	{
		for (int i = 0; i < n;) {
			if (cn >= 16) { cn = 0; modulate(v, beat + i * perSample); inc = base * std::exp2(2 * md[0]); }
			const int m = std::min(n - i, 16 - cn); block(L + i, R + i, sL + i, sR + i, m, v); cn += m; i += m;
		}
	}
	double peak = 0;
private:
	static constexpr double far = 1e9;
	void modulate(const VoiceSet& v, double beat)
	{
		for (size_t j = 0; j < 2; ++j) {
			const double x = beat * v.cycles[j], c = std::floor(x), f = x - c; if (c != cycle[j]) { cycle[j] = c; held[j] = rnd.next() * 2 - 1; }
			switch (v.shape[j]) { case 0: src[j] = std::sin(6.283185307179586 * f); break; case 1: src[j] = f < .25 ? 4 * f : f < .75 ? 2 - 4 * f : 4 * f - 4; break; case 2: src[j] = 1 - 2 * f; break; case 3: src[j] = 2 * f - 1; break; case 4: src[j] = f < .5 ? 1 : -1; break; default: src[j] = held[j]; }
		}
		for (size_t d = 0; d < kTargets; ++d) { double s = 0; for (size_t j = 0; j < kSources; ++j) s += src[j] * v.amount[j][d]; md[d] = s; }
	}
	double freqOf(const VoiceSet& v) const { const double f = std::clamp(v.cutoff * std::exp2(4 * (lcut + v.macroCut + sc)), 20.0, std::min(20000.0, sr * .45)); return std::tan(3.141592653589793 * f / sr); }
	static double lin(const std::vector<float>& d, double p) { const auto i = (int64_t) p; const auto n = (int64_t) d.size(); if (i < 0 || i >= n) return 0; const double a = d[(size_t) i], b = i + 1 < n ? d[(size_t) i + 1] : 0.0f; return a + (b - a) * (p - (double) i); }
	static double cub(const std::vector<float>& x, double p)
	{
		const auto i = (int64_t) p; const auto n = (int64_t) x.size(); if (i < 0 || i >= n) return 0; auto at = [&](int64_t k) { return k < 0 || k >= n ? 0.0 : (double) x[(size_t) k]; }; const double f = p - (double) i, a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
		const double k0 = (d - a) / 6 + .5 * (b - c), k1 = .5 * (a + c) - b, k2 = c - a / 3 - .5 * b - d / 6; return ((k0 * f + k1) * f + k2) * f + b;
	}
	void block(double* L, double* R, double* sL, double* sR, int n, const VoiceSet& v)
	{
		const double pp = std::clamp(v.pan + lpan + md[6], -1.0, 1.0), gg = v.level <= -59.9 ? 0 : std::pow(10, std::min(6.0, v.level + 24 * md[7]) / 20), tl = gg * std::min(1.0, 1 - pp), trr = gg * std::min(1.0, 1 + pp);
		const double len = snd ? snd->size() - 1 : 0;
		rest = snd == nullptr || ! ((ph < len && env * g > 1e-7) || (pho < len && go > 1e-5) || std::max(std::max(std::abs(a1), std::abs(a2)), std::max(std::abs(b1), std::abs(b2))) > 1e-7);
		if (rest) { ph = pho = far; const double k = 1 - std::pow(1 - gGain, n); sl += (tl - sl) * k; sr_ += (trr - sr_) * k; ss += (v.send - ss) * k; return; }
		const bool st = snd->stereo; const auto &c0 = snd->ch[0], &c1 = snd->ch[st ? 1 : 0]; const double ec = std::exp(-6.9 / (std::max(5.0, v.decay * std::exp2(2 * (v.macroDecay + md[2]))) * .001 * sr)), dv = std::clamp(v.drive + md[5], 0.0, 1.0), d = 1 + dv * 15, td = 1 / std::tanh(d), mx = std::min(1.0, dv * 4), kk = 2 - 1.8 * std::clamp(v.reso + md[4], 0.0, 1.0);
		sc = md[3] + (sc - md[3]) * std::pow(gCut, n); const double w1 = freqOf(v), dw = moved ? (w1 - w) / n : 0; if (! moved) { w = w1; moved = true; }
		// da quale copia si legge, secondo la velocita'
		int q0 = 0, q1 = 0; double wm = 0; if (snd->levels > 0 && inc > 1.14) { const double oc = std::log2(inc), fl = std::floor(oc); wm = std::clamp((oc - fl - .2) / .3, 0.0, 1.0); q1 = (int) std::min(fl + 1, (double) snd->levels); q0 = (int) std::min(fl, (double) snd->levels); }
		const double finUp = 1 / (.0005 * sr);
		for (int i = 0; i < n; ++i) {
			double x0 = 0, x1 = 0;
			if (ph < len) {
				const double am = env * g * fin; auto read = [&](int q, size_t c) { return q == 0 ? lin(c ? c1 : c0, ph) : cub(snd->dark[(size_t) q - 1][st ? c : 0], std::ldexp(ph, -q)); };
				x0 = read(q0, 0); if (wm > 0) x0 += (read(q1, 0) - x0) * wm; if (st) { x1 = read(q0, 1); if (wm > 0) x1 += (read(q1, 1) - x1) * wm; } else x1 = x0; x0 *= am; x1 *= am;
			}
			if (pho < len && go > 1e-5) { x0 += lin(c0, pho) * go; x1 += lin(c1, pho) * go; }
			ph = std::min(ph + inc, far); pho = std::min(pho + inco, far); env *= ec; go *= fade; fin = std::min(1.0, fin + finUp);
			if (mx > 0) { x0 += (std::tanh(x0 * d) * td - x0) * mx; x1 += (std::tanh(x1 * d) * td - x1) * mx; }
			w += dw; const double q = 1 / (1 + w * (w + kk)), q2 = w * q, q3 = w * q2, u3 = x0 - a2, u1 = q * a1 + q2 * u3, u2 = a2 + q2 * a1 + q3 * u3; a1 = 2 * u1 - a1; a2 = 2 * u2 - a2;
			double y1; { const double v3 = x1 - b2, v1 = q * b1 + q2 * v3, v2 = b2 + q2 * b1 + q3 * v3; b1 = 2 * v1 - b1; b2 = 2 * v2 - b2; y1 = v2; }
			sl += (tl - sl) * gGain; sr_ += (trr - sr_) * gGain; ss += (v.send - ss) * gGain; const double y0 = u2 * sl; y1 *= sr_; L[i] += y0; R[i] += y1; sL[i] += y0 * ss; sR[i] += y1 * ss; peak = std::max(peak, std::max(std::abs(y0), std::abs(y1)));
		}
		if (! (std::abs(a1) + std::abs(a2) + std::abs(b1) + std::abs(b2) < 1e6)) a1 = a2 = b1 = b2 = 0;
	}
	const Sound* snd = nullptr; double sr = 48000, gGain = .01, gCut = .995, fade = .98; Rand rnd; int cn = 16; bool moved = false, rest = true;
	double ph = far, pho = far, inc = 1, inco = 1, base = 1, env = 0, go = 0, g = 0, fin = 1, lcut = 0, lpan = 0, sc = 0, w = .1, a1 = 0, a2 = 0, b1 = 0, b2 = 0, sl = 0, sr_ = 0, ss = 0;
	std::array<double, kSources> src {}; std::array<double, kTargets> md {}; std::array<double, 2> cycle { 1e18, 1e18 }, held {};
};
}
