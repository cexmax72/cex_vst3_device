// Un oscillatore di Cex HarmOsc: 16 armoniche (12 nel modo Octaves) sotto due dossi, e le stesse con i livelli rimescolati.
// Da FillBufferHarmonic di tides/generator.cc (firmware "Parasites" di Matthias Puech, dal codice di Emilie Gillet), Copyright 2014 Emilie Gillet, licenza MIT
// (testo in docs/CREDITI.md); riscritto in virgola mobile nel 2026. Lavora a 48 kHz, a blocchi di 16 campioni, come l'originale.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>

namespace cexho {
constexpr int kBlock = 16, kMost = 16, kPowers = 12; constexpr double kRate = 48000, kShapeMin = -.9;
enum Mode { odd, every, octaves };
using Levels = std::array<double, kMost>; using Order = std::array<uint8_t, kMost>;
inline int countOf(int mode) { return mode == octaves ? kPowers : kMost; }
// quante volte la fondamentale; nel modo Octaves le prime due sono uguali, come nell'originale
inline int ratioOf(int mode, int h) { return mode == odd ? 2 * h + 1 : mode == every ? h + 1 : h ? 1 << (h - 1) : 1; }
// larghezza del secondo dosso (il primo e' la meta'), e quanto si e' dalla parte dei dossi (1) o delle buche (0)
inline double widthOf(double shape) { const double q = shape < 0 ? 1 + shape : shape; return q * q; }
inline double sideOf(double shape) { return std::clamp(.5 - 4 * shape, 0.0, 1.0); }
inline double peakAt(double centre, double width, double x) { const double d = std::abs(x - centre); return d < width ? 1 - d / width : 0; }
inline Levels levels(int mode, double b1, double b2, double shape)
{
	Levels o {}; const int n = countOf(mode); const double w = widthOf(shape), r = sideOf(shape);
	for (int h = 0; h < n; ++h) { const double x = (double) h / n, a = std::max(peakAt(b1, w / 2, x), peakAt(b2, w, x) / 2), b = (1 - a) * (1 - a) / 2 * (kMost - h) / kMost; o[(size_t) h] = b + (a - b) * r; } return o;
}
inline double volume(const Levels& l) { double s = 0; for (double v : l) s += v; return 1 / (std::max(2.0, s) + 1 / 64.); }
// il rimescolamento numero `seed`: l'armonica h di Perm prende il livello dell'armonica order[h]
inline Order shuffled(int mode, uint32_t seed)
{
	Order o {}; for (int i = 0; i < kMost; ++i) o[(size_t) i] = (uint8_t) i; uint32_t z = seed * 2654435761u + 0x9e3779b9u;
	for (int i = countOf(mode) - 1; i > 0; --i) { z += 0x9e3779b9u; uint32_t q = z; q = (q ^ (q >> 16)) * 0x85ebca6bu; q = (q ^ (q >> 13)) * 0xc2b2ae35u; q ^= q >> 16; std::swap(o[(size_t) i], o[(size_t) (q % (uint32_t) (i + 1))]); } return o;
}
// il seno a 1024, 64 o 16 punti: meno punti, piu' armoniche in piu'
inline float sineOf(int quality, double p)
{
	static const auto t = [] { std::array<std::array<float, 1025>, 3> r {}; const int n[] { 1024, 64, 16 }; for (size_t q = 0; q < 3; ++q) for (int i = 0; i <= n[q]; ++i) r[q][(size_t) i] = (float) std::sin(6.283185307179586 * i / n[q]); return r; }();
	static constexpr int n[] { 1024, 64, 16 }; const double u = (p - std::floor(p)) * n[quality]; const int i = std::min(n[quality] - 1, (int) u); const auto& a = t[(size_t) quality]; return a[(size_t) i] + (a[(size_t) i + 1] - a[(size_t) i]) * (float) (u - i);
}
// tutte le armoniche in un punto del ciclo, ognuna dalle precedenti
inline void harmonics(int mode, int quality, double p, float* out)
{
	const float s = sineOf(quality, p); float a = 1, b = s;
	if (mode == octaves) { for (int h = 0; h < kPowers; ++h) { out[h] = b; b = h % 4 == 0 ? sineOf(0, p * (1 << h)) : 2 * b * b - 1; } return; }
	for (int h = 0; h < kMost; ++h) { out[h] = b; float c = 2 * s * b - a; a = b; b = c; if (mode == odd) { c = 2 * s * b - a; a = b; b = c; } }
}
struct Controls { int mode = every, quality = 0; double freq = .002, b1 = .25, b2 = .6, shape = -.6; };
class Model
{
public:
	Order order {};
	void prepare() { *this = {}; order = shuffled(every, 0); }
	void restart() { phase = 0; slide = half = high = above = false; blend = 0; for (auto& v : last) v = 0; }                       // ogni nota nuova riparte dall'inizio del ciclo
	void jump() { slide = false; blend = 0; }
	void shuffle(const Order& o) { if (o != order) { order = o; blend = slide ? 20 : 0; } }      // i livelli scorrono ai posti nuovi in pochi millisecondi
	// main, rimescolato, segno di main, quadra un'ottava sotto (gli scatti sono addolciti); tutto esce con un campione di ritardo
	void render(const Controls& c, float* mainOut, float* permOut, float* bitOut, float* subOut)
	{
		const int n = countOf(c.mode); const Levels l = levels(c.mode, c.b1, c.b2, c.shape); const double g = volume(l), inc = std::min(c.freq, .45); std::array<float, kMost> da {}, db {};
		for (int h = 0; h < kMost; ++h) {
			// vicino a meta' della frequenza di campionamento le armoniche si spengono; nel modo Octaves un'ottava prima, come nell'originale
			const double f = inc * (c.mode == octaves ? 1 << h : ratioOf(c.mode, h)), k = h < n ? g * std::clamp((.5 - f) * 16, 0.0, 1.0) : 0; const auto i = (size_t) h; const auto ta = (float) (l[i] * k); float tb = (float) (l[order[i]] * k); if (blend > 0) tb = now[1][i] + (tb - now[1][i]) * .22f;
			if (! slide) { now[0][i] = ta; now[1][i] = tb; } da[i] = (ta - now[0][i]) / kBlock; db[i] = (tb - now[1][i]) / kBlock;
		}
		if (blend > 0) --blend; if (! slide) { step = inc; slide = true; } const double ds = (inc - step) / kBlock; float t[kMost];
		for (int i = 0; i < kBlock; ++i) {
			harmonics(c.mode, c.quality, phase, t); float y = 0, z = 0; for (size_t h = 0; h < (size_t) n; ++h) { y += t[h] * (now[0][h] += da[h]); z += t[h] * (now[1][h] += db[h]); }
			const double old = last[0]; double v[4] { y, z, 0, 0 }; const bool up = half;
			const bool plus = y > 0; v[2] = plus ? 1 : -1; if (plus != above) { above = plus; edge(2, 2 * v[2], std::clamp(y / (y - old + (plus ? 1e-12 : -1e-12)), 0.0, 1.0), v); }
			v[3] = up ? 1 : -1; if (up != high) { high = up; edge(3, 2 * v[3], std::clamp(phase / std::max(step, 1e-9), 0.0, 1.0), v); }
			mainOut[i] = (float) last[0]; permOut[i] = (float) last[1]; bitOut[i] = (float) last[2]; subOut[i] = (float) last[3]; for (int j = 0; j < 4; ++j) last[j] = v[j];
			phase += step; step += ds; if (phase >= 1) { phase -= 1; half = ! half; }
		}
		if (n < kMost) for (size_t h = (size_t) n; h < kMost; ++h) now[0][h] = now[1][h] = 0;
	}
private:
	void edge(int j, double height, double ago, double* v) { last[j] += height * ago * ago / 2; v[j] -= height * (1 - ago) * (1 - ago) / 2; }
	double phase = 0, step = 0, last[4] {}; std::array<std::array<float, kMost>, 2> now {}; int blend = 0; bool slide = false, half = false, high = false, above = false;
};
}
