// Un oscillatore di Cex Wavetable: 64 onde su una mappa 8 x 8, miscelate fra le quattro piu' vicine, poi filtro o pieghe.
// Da ProcessWavetable di tides/generator.cc, Copyright 2014 Emilie Gillet, licenza MIT (testo in Waves.cpp e docs/CREDITI.md); riscritto in virgola mobile nel 2026.
// Lavora a 48 kHz, a blocchi di 16 campioni, come l'originale.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cexwt {
constexpr int kBlock = 16, kPoints = 257, kStored = 178, kBanks = 3; constexpr double kRate = 48000;
extern const int16_t kWaves[kStored * kPoints], kFold[1025];
// Il terzo banco comincia dall'ultima fila del secondo. Nella tabella originale mancano le sue ultime sei onde, e il motore legge oltre la fine: qui si ripete l'ultima valida.
inline const int16_t* wave(int bank, int column, int row) { return kWaves + kPoints * std::min(kStored - 1, (bank == 0 ? 0 : bank == 1 ? 64 : 120) + row * 8 + column); }
inline double foldOf(double v) { const double u = std::clamp((v + 1) * 512, 0.0, 1023.999); const int i = (int) u; return (kFold[i] + (kFold[i + 1] - kFold[i]) * (u - i)) / 32768; }
// quanto passa a ogni campione nei due filtri in fila; note: altezza MIDI, smooth fra -1 e 1, rate: campioni al secondo
inline double cutOf(double note, double smooth, double rate = kRate)
{
	const double n = smooth > 0 ? 256 : smooth > -.5 ? note + 36 + (220 - note) * (smooth + .5) * 2 : note - 36 + 144 * (smooth + 1); return 1 - std::exp(-std::acosh(2 - std::cos(6.283185307179586 * std::min(.5, 440 * std::exp2((n - 69) / 12) / rate))));
}
struct Controls { int bank = 0; double freq = .002, x = .35, y = .6, smooth = 0; };      // freq: cicli per campione; x e y da 0 a 1; smooth da -1 (filtro) a 1 (pieghe)
class Model
{
public:
	void prepare(double at = 0) { *this = {}; phase = at; }
	void jump() { slide = false; }                                              // i prossimi comandi arrivano subito
	// onda, quadra (mezza frequenza dell'onda) e segno dell'onda; quadra e segno hanno gli scatti addolciti, tutto esce con un campione di ritardo
	void render(const Controls& c, float* wav, float* sqr, float* bit)
	{
		const double tx = std::clamp(c.x, 0.0, 1.0) * 6.9999, ty = std::clamp(c.y, 0.0, 1.0) * 6.9999, s = std::clamp(c.smooth, -1.0, 1.0), tg = s > 0 ? s * s : 0, tc = cutOf(69 + 12 * std::log2(std::max(c.freq, 1e-7) * kRate / 440), s); if (! slide) { x = tx; y = ty; gain = tg; cut = tc; slide = true; }
		const double dx = (tx - x) / kBlock, dy = (ty - y) / kBlock, dg = (tg - gain) / kBlock, dc = (tc - cut) / kBlock, inc = std::min(c.freq, .45) * .5, sub = inc * .25;
		for (int i = 0; i < kBlock; ++i) {
			x += dx; y += dy; gain += dg; cut += dc; const int ix = std::clamp((int) x, 0, 6), iy = std::clamp((int) y, 0, 6); const auto fx = (float) (x - ix), fy = (float) (y - iy); const int16_t *a = wave(c.bank, ix, iy), *b = wave(c.bank, ix + 1, iy), *d = wave(c.bank, ix, iy + 1), *e = wave(c.bank, ix + 1, iy + 1);
			double sum = 0; static constexpr double k[] { 17162 / 65536., 19069 / 65536., 17162 / 65536., 12140 / 65536. };
			for (int j = 0; j < 4; ++j) {
				double p = phase * 2; p = (p - std::floor(p)) * 256; const int n = std::min(255, (int) p); const auto f = (float) (p - n); const auto at = [n, f](const int16_t* w) { return (float) w[n] + (float) (w[n + 1] - w[n]) * f; };
				const float q = at(a), r = at(d), lo = q + (at(b) - q) * fx, hi = r + (at(e) - r) * fx; double v = (lo + (hi - lo) * fy) / 32768; if (gain > 0) v += (foldOf(v) - v) * gain; sum += v * k[j]; phase += sub;
			}
			lp0 += cut * (sum - lp0); lp1 += cut * (lp0 - lp1); const double old = last[0]; double now[3] { lp1, 0, 0 };
			// gli scatti: quanto tempo fa, in campioni, e' cambiato il segno
			if (phase >= 1) phase -= 1; const bool up = phase >= .5; const double h = up ? 1 : -1; if (up != high) { high = up; now[1] = h; edge(1, 2 * h, std::clamp((phase - (up ? .5 : 0)) / std::max(inc, 1e-9), 0.0, 1.0), now); } else now[1] = h;
			const bool plus = lp1 >= 0; const double z = plus ? 1 : -1; now[2] = z; if (plus != above) { above = plus; edge(2, 2 * z, std::clamp(lp1 / (lp1 - old + (plus ? 1e-12 : -1e-12)), 0.0, 1.0), now); }
			wav[i] = (float) last[0]; sqr[i] = (float) last[1]; bit[i] = (float) last[2]; for (int j = 0; j < 3; ++j) last[j] = now[j];
		}
		if (! std::isfinite(lp0 + lp1)) prepare();
	}
private:
	void edge(int j, double height, double ago, double* now) { last[j] += height * ago * ago / 2; now[j] -= height * (1 - ago) * (1 - ago) / 2; }
	double phase = 0, x = 0, y = 0, gain = 0, cut = 1, lp0 = 0, lp1 = 0, last[3] {}; bool slide = false, high = false, above = true;
};
}
