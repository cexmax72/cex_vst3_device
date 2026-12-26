// I suoni di Cex OrbitDrum: campioni con le copie piu' scure (niente aliasing quando si suonano veloci) e il kit interno.
// Dai modelli di od_engine.js del device M4L.
#pragma once
#include "Sequencer.h"

namespace cexod {
constexpr int kLevels = 5;
struct Sound
{
	std::vector<float> ch[2]; double rate = 48000; bool stereo = false, builtin = true;
	std::array<std::array<std::vector<float>, 2>, kLevels> dark; int levels = 0;                // dark[q] = il suono a 1/2^(q+1) della frequenza
	int size() const { return (int) ch[0].size(); }
	double seconds() const { return size() / rate; }

	void finish()                                      // dopo aver riempito ch
	{
		if (stereo && ch[1].size() != ch[0].size()) ch[1].resize(ch[0].size());
		levels = 0; if (size() < 64 || seconds() > 30) return;
		for (size_t c = 0; c < (stereo ? 2u : 1u); ++c) { const auto* x = &ch[c]; for (auto& l : dark) { l[c] = halve(*x); x = &l[c]; } }
		levels = kLevels;
	}
	static std::vector<float> halve(const std::vector<float>& x)      // passa-basso a meta' banda, 63 coefficienti
	{
		static const auto h = [] { std::array<double, 17> a {}; double s = .5; for (int j = 0; j < 16; ++j) { const double k = 2 * j + 1, pi = 3.14159265358979; a[(size_t) j] = std::sin(pi * k / 2) / (pi * k) * (.42 + .5 * std::cos(pi * k / 32) + .08 * std::cos(2 * pi * k / 32)); s += 2 * a[(size_t) j]; } a[16] = .5; for (auto& v : a) v /= s; return a; }();
		const int n = (int) x.size(), m = (n + 1) / 2; std::vector<float> y((size_t) m);
		for (int i = 0; i < m; ++i) { double s = x[(size_t) (2 * i)] * h[16]; for (int j = 0; j < 16; ++j) { const int a = 2 * i - 2 * j - 1, b = 2 * i + 2 * j + 1; s += h[(size_t) j] * ((a >= 0 ? x[(size_t) a] : 0.0f) + (b < n ? x[(size_t) b] : 0.0f)); } y[(size_t) i] = (float) s; }
		return y;
	}
	static Sound kit(int t)
	{
		Sound s; constexpr double R = 48000, TP = 6.283185307179586; constexpr double dur[] { .5, .3, .07, .45, .3, .5, .06, .4 }, metal[] { 2768, 4145, 4982, 6102, 7331, 10814 };
		const int n = (int) (R * dur[t]); std::vector<double> x((size_t) n); Rand r; r.s += (uint32_t) t * 7919u; double ph = 0, l1 = 0, l2 = 0, l3 = 0, pk = 0;
		for (int i = 0; i < n; ++i) {
			const double q = i / R, w = r.next() * 2 - 1; l1 += (w - l1) * .35; const double hi = w - l1; double y = 0;
			switch (t) {
				case 0: ph += (46 + 170 * std::exp(-q * 38)) / R; y = std::sin(TP * ph) * std::exp(-q * 8) + hi * .15 * std::exp(-q * 400); break;
				case 1: ph += (182 + 60 * std::exp(-q * 60)) / R; y = std::sin(TP * ph) * .6 * std::exp(-q * 24) + hi * .7 * std::exp(-q * 17); break;
				case 2: case 3: { double m = 0; for (double f : metal) m += std::sin(TP * f * q); const double v = m / 6 * .6 + hi * .6; l3 += (v - l3) * .6; y = (v - l3) * std::exp(-q * (t == 2 ? 75 : 9)); break; }
				case 4: l2 += (w - l2) * .22; l3 += (l2 - l3) * .08; y = (l2 - l3) * (q < .03 ? std::exp(-std::fmod(q, .01) * 260) : std::exp(-(q - .03) * 22)); break;
				case 5: ph += (98 + 70 * std::exp(-q * 22)) / R; y = std::sin(TP * ph) * std::exp(-q * 8.5); break;
				case 6: y = (std::sin(TP * 1720 * q) + .6 * std::sin(TP * 2560 * q)) * std::exp(-q * 110) + hi * .3 * std::exp(-q * 500); break;
				default: y = std::sin(TP * 640 * q + 2.4 * std::exp(-q * 16) * std::sin(TP * 1474 * q)) * std::exp(-q * 13);
			}
			x[(size_t) i] = y * std::min(1.0, (n - i) / 400.0); pk = std::max(pk, std::abs(x[(size_t) i]));
		}
		s.ch[0].resize((size_t) n); for (int i = 0; i < n; ++i) s.ch[0][(size_t) i] = (float) (x[(size_t) i] * .85 / pk); s.rate = R; s.finish(); return s;
	}
};
}
