// Le onde di Grains, con le formule di am_tables.js del device: cinque banchi di 8 onde, ognuna in 9 versioni con 256, 128 ... 1 armoniche
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cexam {
constexpr int kWave = 1024, kFrames = 8, kMips = 9, kBanks = 5, kBank = kMips * kFrames * (kWave + 1);
inline double hump(double x, double c, double w) { return std::exp(-((x - c) * (x - c)) / (w * w)); }
// volume dell'armonica h nel banco b, al punto t (0-1)
inline double loudness(int b, int h, double t)
{
	switch (b) {
		case 0: return hump(h, 1, .8) + t * .5 * (h == 2) + .6 * hump(h, 3 + 9 * t, .8 + 1.5 * t) * (.3 + .7 * t) + .25 * t * hump(h, 11 + 12 * t, 3);
		case 1: { static constexpr double a[] { 600, 420, 300, 500, 750 }, c[] { 1040, 1900, 870, 2300, 1300 }; const double f = h * 160, p = t * 4; const int i = std::min(3, (int) p); const double k = p - i; return (.15 + hump(f, a[i] + (a[i + 1] - a[i]) * k, 190) + .6 * hump(f, c[i] + (c[i + 1] - c[i]) * k, 260) + .25 * hump(f, 2800, 350)) / std::pow(h, .7); }
		case 2: { static constexpr int d[] { 1, 2, 3, 4, 6, 8, 10, 12, 16 }; for (int i = 0; i < 9; ++i) if (d[i] == h) return i == 0 ? 1 : .75 * std::clamp(t * 9 - i + 1.6, 0.0, 1.0); return 0; }
		case 3: return (h % 2 ? 1 : .12 + .6 * t) / std::pow(h, 2.6 - 1.2 * t);
		default: return (h < 48) * std::pow(std::abs(std::sin(h * (1.7 + t * 2.3))), 2) / std::pow(h, 1.15) * (h == 1 ? 2 : 1);
	}
}
// tutti i banchi, uno dopo l'altro; si calcolano una volta sola
inline std::vector<float>& shared()
{
	static std::vector<float> all = [] {
		std::vector<float> out((size_t) (kBanks * kBank)); std::vector<double> sn((size_t) kWave); for (int i = 0; i < kWave; ++i) sn[(size_t) i] = std::sin(6.283185307179586 * i / kWave);
		for (int b = 0; b < kBanks; ++b) for (int f = 0; f < kFrames; ++f) {
			std::array<double, 257> amp {}; double s = 0; for (int h = 1; h <= 256; ++h) { amp[(size_t) h] = loudness(b, h, f / (kFrames - 1.0)); s += amp[(size_t) h] * amp[(size_t) h]; }
			const double k = .5 / std::sqrt(s / 2) * .7; std::vector<double> y((size_t) kWave); int done = 0;
			for (int m = kMips - 1; m >= 0; --m) {      // dalla piu' scura alla piu' chiara: ognuna aggiunge armoniche a quella di prima
				const int top = 256 >> m; for (int h = done + 1; h <= top; ++h) { const double a = amp[(size_t) h] * k; if (amp[(size_t) h] < 1e-5) continue; const int p = h == 1 ? 0 : (h * h * 37) % kWave; for (int i = 0; i < kWave; ++i) y[(size_t) i] += a * sn[(size_t) ((h * i + p) % kWave)]; }
				done = top; float* o = &out[(size_t) (b * kBank + (m * kFrames + f) * (kWave + 1))]; for (int i = 0; i <= kWave; ++i) o[i] = (float) y[(size_t) (i % kWave)];
			}
		}
		return out;
	}();
	return all;
}
}
