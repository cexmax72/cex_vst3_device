// I suoni di Cex Resonator calcolati dalle formule del motore: frequenza, livello e durata di ogni parziale. Serve al pannello e
// alla durata della coda che si dice alla DAW.
#pragma once
#include "ResonatorEngine.h"

namespace cexres {
struct Partial { float hz, level, seconds; int string, number; };          // number conta da 1
inline constexpr double kTwoPi = 6.283185307179586, kHalfTurn = kTwoPi / 2;
inline const char* const kModelNames[] { "Modal", "Sympathetic strings", "Inharmonic string", "FM voice", "Chords", "String + reverb", "Comb" };
inline const char* const kSynthNames[] { "Formant", "Chorus", "Reverb", "Formant 2", "Ensemble", "Reverb 2" };

inline bool manyStrings(const Settings& s) { return s.model == Comb || s.usesSynth() || s.model == Sympa || s.model == Chords; }
inline int stringCount(const Settings& s) { return s.model == Comb ? 4 : s.usesSynth() ? std::min(12 / s.inside(), 8) : s.model == Sympa || s.model == Chords ? 8 / s.inside() : 1; }
inline int chordOf(const Settings& s) { return (int) std::round(std::clamp(s.structure, 0.0, .9995) * (reson::kNumChords - 1)); }
// il nome dell'accordo: con due corde per voce e' un intervallo
inline const char* chordName(const Settings& s)
{
	static const char* const chords[] { "Oct", "5", "sus4", "m", "m7", "m9", "m11", "69", "M9", "M7", "M" }; static const char* const steps[] { "-Oct", "M2", "m3", "M3", "4", "5", "M6", "m7", "M7", "Oct", "2 Oct" };
	return (stringCount(s) == 2 ? steps : chords)[chordOf(s)];
}
inline double fmRatio(double structure) { return std::exp2(reson::Interpolate(reson::lut_fm_frequency_quantizer, std::clamp(structure, 0.0, .9995), 128.0) / 12); }
inline double combSeconds(double damping) { return .05 * std::pow(400, damping); }
inline double squash(double x) { const bool up = x >= .5; x = up ? 2 - 2 * x : 2 * x; x = std::pow(x, 16) * .5; return up ? 1 - x : x; }
// semitoni delle corde rispetto alla nota
inline std::vector<double> tuningOf(const Settings& s)
{
	std::vector<double> o; const int n = stringCount(s), poly = s.inside() - 1; const auto c = (size_t) chordOf(s);
	if (s.model == Comb) for (int i = 0; i < 4; ++i) o.push_back(combChord(i, s.structure));
	else if (s.usesSynth()) for (int i = 0; i < n; ++i) o.push_back(reson::synthChords[poly][c][i]);
	else if (s.model == Chords) for (int i = 0; i < n; ++i) o.push_back(reson::stringChords[poly][c][i]);
	else if (s.model == Sympa) {
		const double steps[] { 0, -12, -7.01955, 0, 7.01955, 12, 19.01955, 24, 24 }, off[] { .013, .011, .007, .017 }; double p = std::clamp(s.structure, 0.0, .9995); const int twins = (n - 1) >> 1, first = n - twins; o.assign((size_t) n, 0);
		for (int i = 0; i < first; ++i) { double x = 3; if (i) { x = p * 7; p += (1 - p) * .2; } const int k = (int) x; const double a = steps[k] + (steps[k + 1] - steps[k]) * squash(x - k); o[(size_t) i] = a; if (i + first < n) o[(size_t) (i + first)] = a + off[i & 3]; }
	} else o.push_back(0);
	return o;
}

// hz = nota; base = frequenza a cui girano i risonatori; most = parziali per corda
inline std::vector<Partial> partialsOf(const Settings& s, double hz, double base, int most = 64)
{
	std::vector<Partial> out; const double bright = std::clamp(s.bright, 0.0, 1.0), damp = std::clamp(s.damping, 0.0, 1.0), pos = std::clamp(s.position, 0.0, 1.0);
	auto add = [&](double f, double g, double t, int string, int number) { if (f > 5 && f < 20000 && std::isfinite(g)) out.push_back({ (float) f, (float) std::abs(g), (float) std::min(t, 999.0), string, number }); };
	auto sixty = [](double gain, double period) { return gain >= .999999 ? 999.0 : -3 / std::log10(std::max(gain, 1e-9)) * period; };   // da guadagno per giro a -60 dB
	const auto tune = tuningOf(s);
	if (s.model == Comb) {
		const double wide = bright < .5 ? .001 : .001 + .6 * std::pow((bright - .5) / .5 * 1.35, 8), dark = bright < .5 ? bright / .5 * .92 + .08 : 1;
		for (size_t j = 0; j < tune.size(); ++j) {
			const double f = hz * std::exp2(tune[j] / 12), w0 = std::tan(kHalfTurn * std::min(.49, f / base)), wl = std::tan(kHalfTurn * std::min(.49, (2 * f + 32000) * (bright < .5 ? dark * dark : 1) / base)), fb = s.freeze ? 1 : std::pow(10, -3 / (f * combSeconds(damp)));
			for (int n = 1; n <= most && f * n < std::min(20000.0, base * .49); ++n) { const double w = std::tan(kHalfTurn * f * n / base), x = w / wl, y = w / w0; const double lp = 1 / std::sqrt((1 - x * x) * (1 - x * x) + x * x / .16), bp = 1 / std::sqrt(1 + std::pow(wide * (y - 1 / y), 2)); add(f * n, std::pow(lp * bp, 3) / n, s.freeze ? 999 : sixty(fb * lp * bp, 1 / f), (int) j, n); }
		}
		return out;
	}
	if (s.usesSynth()) {
		const double r = bright * (reson::kRegistrationTableSize - 1.001), t = .18 * std::exp2(damp * 7); const int k = (int) r;
		for (size_t j = 0; j < tune.size(); ++j) for (int o = 0; o < 3; ++o) { double g = 0; for (int q = 0; q < 2; ++q) g += reson::registrations[k][o * 2 + q] + (reson::registrations[k + 1][o * 2 + q] - reson::registrations[k][o * 2 + q]) * (r - k); if (g > .01 && o < most) add(hz * std::exp2(tune[j] / 12 + o), g, damp >= .98 ? 999 : t, (int) j, o + 1); }
		return out;
	}
	if (s.model == Modal) {
		const double f0 = std::min(.49, hz / base), b2 = bright * bright; double q = 500 * reson::Interpolate(reson::tables().lut_4_decades, damp, 256.0); auto rings = [&](double f, double qq) { return 6.9078 * (1 + f * qq) / (kHalfTurn * f * base); };
		const auto& mat = materials()[(size_t) s.usesMaterial()].modes; const int room = std::min(most, 64 / s.inside() - 4); auto comb = [&](int i) { return std::abs(std::cos(kTwoPi * pos * i)); };
		if (! mat.empty()) {
			double loss = b2 * (2 - b2) * .85 + .15; const double e = 1 + .15 * s.inharm;
			for (int i = 0; i < std::min((int) mat.size(), room); ++i) { const auto& m = mat[(size_t) i]; const double r = std::pow(m.ratio, e), f = f0 * r; if (f >= .45) break; add(f * base, m.level / r * comb(i), rings(f, std::min(q * m.length, 3e6)), 0, i + 1); loss += .075 * (1 - loss); q *= loss; }
			return out;
		}
		const double st = std::clamp(s.structure, 0.0, .9995); double stiff = reson::Interpolate(reson::lut_stiffness, st, 256.0), stretch = 1, h = f0; const double c = std::pow(1 - st, 8), b = b2 * (1 - .2 * c); double loss = b * (2 - b) * .85 + .15; const double rate = st * (2 - st) * .1;
		for (int i = 0; i < room; ++i) { const double f = h * stretch; if (f < .49) add(f * base, comb(i), rings(f, q), 0, i + 1); stretch += stiff; stiff *= stiff < 0 ? .93 : .9; loss += rate * (1 - loss); h += f0; q *= loss; }
		return out;
	}
	if (s.model == Fm) {
		const double fm = std::min(hz * fmRatio(s.structure), base / 2), b2 = bright * bright, index = kTwoPi * 2 * ((b2 < .5 ? 0 : b2 * 2 - 1) + (b2 < .5 ? 2 * b2 : 1) * .5), t = damp >= .98 ? 999 : .1 * std::exp2(damp * 8);
		for (int k = 0; k <= std::min(most, 16); ++k) {
			double j = 0; for (int i = 0; i < 64; ++i) { const double a = (i + .5) / 64 * kHalfTurn; j += std::cos(k * a - index * std::sin(a)) / 64; }
			add(hz + k * fm, j, t, 0, k + 1); if (k) add(std::abs(hz - k * fm), j, t, 1, k + 1);
		}
		return out;
	}
	// corde: i filtri dentro l'anello dicono quanto si perde a ogni giro, l'allpass quanto si allontanano i parziali
	const double st = std::clamp(s.structure, 0.0, .9995), disp = s.model == Inharm || s.model == Verb ? (st < .24 ? (st - .24) * 4.166 : st > .26 ? (st - .26) * 1.35135 : 0) : 0; const double d0 = s.model == Verb ? damp * (2 - damp) : damp; const int n = (int) tune.size();
	for (int j = 0; j < n; ++j) {
		const double f = hz * std::exp2(tune[(size_t) j] / 12), f0 = f / base, D = std::clamp(1 / f0, 4.0, reson::kDelayLineSize - 4.0), d = d0 + (double) j / n * (.95 - d0); if (f0 > .25) continue;
		double coef = std::exp2(std::max(-120 * D / (.07 * std::exp2(d * (2 - d) * 8) * base), -127.0) / 12), b = bright * bright, cut = std::min(24 + d * d * 48 + bright * bright * 24, 84.0), fc = std::min(f0 * std::exp2(cut / 12), .499);
		if (d >= .95) { const double z = 20 * (d - .95); coef += z * (1 - coef); b += z * (1 - b); fc += z * (.4999 - fc); }
		const double tc = std::tan(kHalfTurn * fc), g = -.618 * disp / (.15 + std::abs(disp)), M = disp > 0 ? std::floor(D * disp * (2 - disp) * .475) : 0, far = M >= 4 ? M : 0; double w = kTwoPi * f0;
		auto lag = [&](double x) { return x * (D - far) + (far > 0 ? x * far + 2 * std::atan2(g * std::sin(x * far), 1 - g * std::cos(x * far)) : 0); };
		for (int k = 1; k <= most; ++k) {
			double lo = k == 1 ? 0 : w, hi = lo; while (hi < 3.1 && lag(hi) < kTwoPi * k) hi += kTwoPi * f0 * .5; if (hi >= 3.1) break; for (int i = 0; i < 30; ++i) { const double m = (lo + hi) / 2; (lag(m) < kTwoPi * k ? lo : hi) = m; } w = lo;
			const double x = std::tan(w / 2) / tc, gain = coef * ((1 + b) / 2 + (1 - b) / 2 * std::cos(w)) / (1 + x * x), t = sixty(gain, (lag(w + 1e-4) - lag(w - 1e-4)) / 2e-4 / base);
			add(w / kTwoPi * base, std::sqrt(std::min(t, 30.0)) * (.15 + .85 * std::abs(std::sin(kHalfTurn * k * (.5 - .98 * std::abs(pos - .5))))), t, j, k);
		}
	}
	return out;
}
}
