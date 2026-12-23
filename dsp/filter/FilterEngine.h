// Cex Filter: due canali con i modelli Ripples (BP2, LP2, LP4) e Moog, LFO, inviluppo, Drive. Senza JUCE.
// Stessa struttura del device M4L (cex_audio_Filter); in piu' le manopole e i cambi di modo sono smussati.
#pragma once
#include "MoogEngine.h"
#include "Ripples.h"
#include <array>
#include <complex>

namespace cexfilter {
enum Mode { BP2, LP2, LP4, Moog, numModes };
enum Shape { Sine, Tri, SampleHold };
inline constexpr double kBeats[] { 4, 2, 1, .5, .25, .125, 4.0 / 3, 2.0 / 3, 1.0 / 3, 1.0 / 6, 3, 1.5, .75 };   // durata di Div in battiti

// rampa lineare, come line~
struct Ramp
{
	double v = 0, to = 0, inc = 0; int left = 0;
	void jump(double x) { v = to = x; left = 0; }
	void set(double x, int n) { if (x == to) return; to = x; left = n; inc = (x - v) / n; }
	double next() { if (left > 0) { v = --left == 0 ? to : v + inc; } return v; }
};

struct Settings
{
	double cutoff = 1200, res = .3, drive = 0, spread = 0, rate = 1, phase = 0, lfoCut = 0, attack = 5, release = 150, envCut = 0, envRes = 0, mix = 1, level = 0;
	int mode = LP4, shape = Sine, div = 2; bool sync = false;
};

// guadagno dell'anello di risonanza: da 4 in su il filtro oscilla da solo. res 0..1 gia' modulata
inline double loopGain(int mode, double res)
{
	if (mode == Moog) return std::clamp(res, 0.0, 1.05) * 4.2;
	return ripples::kCellR * (double) ripples::resonanceCurrent((float) std::clamp(res, 0.0, 1.0), 0) / (2 * ripples::kThermal) * (double) ripples::kFeedback;
}
// guadagno per segnali piccoli, in frequenza: lo stesso circuito senza saturazione. cut e f in Hz.
// Quando oscilla la formula non vale piu': la curva si ferma appena prima della soglia
inline double response(int mode, double f, double cut, double res)
{
	using Z = std::complex<double>; const Z h = 1.0 / Z(1.0, f / cut), h2 = h * h, h4 = h2 * h2;
	if (mode == Moog) { const double k = loopGain(mode, res); return .8 * std::abs((1 + .35 * k) * h4 / (1.0 + std::min(k, 3.96) * h4)); }
	const double loop = loopGain(mode, res), k = loop / (double) ripples::kFeedback;
	const Z ff = Z(0, f) / Z(1 / (2 * ripples::kPi * ripples::kFeedforwardR * ripples::kFeedforwardC), f) * (double) ripples::kFeedforward;
	const Z in = ((double) ripples::kInputGain + k * ff) / (1.0 + std::min(loop, 3.96) * h4);
	return 10 * std::abs(mode == LP4 ? in * h4 * (double) ripples::kOutLP4 : mode == LP2 ? in * h2 * (double) ripples::kOutLP2 : in * (h2 - h) * (double) ripples::kOutBP2);
}

class Engine
{
public:
	// valori di adesso, per il pannello
	struct Now { double cut[2] {}, res = 0, env = 0, lfo[2] {}; } now;

	void prepare(double sampleRate)
	{
		sr = sampleRate; fade = std::max(1, (int) (sr * .02));
		for (auto& c : ch) { c.rip.prepare(sr); c.moog.prepare(sr); c.held = 0; }
		phase = 0; env = 0; first = true; last = { 2, 2 };
	}
	void set(const Settings& q)
	{
		s = q;
		const double g = std::pow(10.0, s.drive / 20), t[] { std::log(std::clamp(s.cutoff, 20.0, 20000.0) / 20) / std::log(1000.0), s.res, g, 1 / std::sqrt(g), s.spread / 24, s.lfoCut, s.envCut, s.envRes * 4.3, s.mix, std::pow(10.0, s.level / 20) };
		for (size_t i = 0; i < r.size(); ++i) first ? r[i].jump(t[i]) : r[i].set(t[i], fade);
		for (int m = 0; m < numModes; ++m) { const double w = m == s.mode ? 1.0 : 0.0; first ? weight[(size_t) m].jump(w) : weight[(size_t) m].set(w, fade / 2 + 1); }
		for (auto& c : ch) { c.moog.set(MoogEngine::p_freq, s.cutoff); c.moog.set(MoogEngine::p_res, s.res); if (first) { c.moog.m_fsm = s.cutoff; c.moog.m_rsm = s.res; } }
		slew[0] = 1 / std::max(1.0, s.attack * sr / 1000); slew[1] = 1 / std::max(1.0, s.release * sr / 1000); first = false;
	}
	// beat: posizione nel brano in battiti (usata con Sync)
	void tick(double& L, double& R, double beat)
	{
		double p[10]; for (size_t i = 0; i < r.size(); ++i) p[i] = r[i].next();
		double w[numModes]; for (int m = 0; m < numModes; ++m) w[m] = weight[(size_t) m].next();
		if (s.sync) { const double b = beat / kBeats[s.div]; phase = b - std::floor(b); }
		const double x = std::abs(L) + std::abs(R); env += (x - env) * slew[x > env ? 0 : 1];
		const bool useRip = w[0] + w[1] + w[2] > 0, useMoog = w[3] > 0; double* io[] { &L, &R };
		for (int c = 0; c < 2; ++c) {
			auto& q = ch[(size_t) c]; double ph = phase + (c ? s.phase / 360 : 0); ph -= std::floor(ph);
			const double n1 = noise.noise(); if (last[(size_t) c] <= .5 && ph > .5) q.held = n1; last[(size_t) c] = ph;
			const double lfo = s.shape == Sine ? std::cos(2 * ripples::kPi * ph) : s.shape == Tri ? 1 - 4 * std::abs(ph - .5) : q.held;
			const double oct = lfo * p[5] + env * p[6] + (c ? p[4] : -p[4]), volts = env * p[7], dry = *io[c], in = dry * p[2] + noise.noise() * 3e-5; double wet = 0;
			if (useRip) {
				if (! ripOn) q.rip.reset();
				float o[3]; q.rip.tick((float) (in * 10), (float) ((p[0] - 1) * ripples::kFreqVolts + oct), (float) p[1], (float) volts, o[0], o[1], o[2]); wet += o[0] * w[0] + o[1] * w[1] + o[2] * w[2];
			}
			if (useMoog) { if (! moogOn) q.moog.m_s1 = q.moog.m_s2 = q.moog.m_s3 = q.moog.m_s4 = 0; const double i3[] { in, oct, volts }; double o; q.moog.tick(i3, &o); wet += o * w[3]; }
			*io[c] = (wet * p[3] * p[8] + dry * (1 - p[8])) * p[9];
			now.cut[c] = p[0] + oct / ripples::kFreqVolts; now.lfo[c] = lfo;
		}
		ripOn = useRip; moogOn = useMoog; now.env = env; now.res = p[1] + env * p[7] / 4.3;
		if (! s.sync) { phase += s.rate / sr; phase -= std::floor(phase); }
	}
	void seed(uint32_t v) { noise.seed(v); }
private:
	struct Channel { ripples::Engine rip; MoogEngine moog; double held = 0; };
	std::array<Channel, 2> ch; Settings s; std::array<Ramp, 10> r; std::array<Ramp, numModes> weight; std::array<double, 2> last { 2, 2 };
	gen::Noise noise; double sr = 48000, phase = 0, env = 0, slew[2] { 1, 1 }; int fade = 960; bool first = true, ripOn = false, moogOn = false;
};
}
