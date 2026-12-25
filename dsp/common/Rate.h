// Passaggio da e verso una frequenza di base F volte piu' bassa, per i nuclei che vogliono 44,1-48 kHz
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace cexdsp {
inline int factorFor(double sr) { return sr > 140000 ? 4 : sr > 70000 ? 2 : 1; }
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
// da una frequenza fissa a quella della DAW, in un rapporto qualsiasi: una tabella di filtri per tutti, una Line per canale
class Resampler
{
public:
	static constexpr int phases = 256;
	void prepare(double from, double to)
	{
		step = from / to; const double cut = .91 * std::min(1.0, to / from); half = (int) std::ceil(16 / std::min(1.0, to / from)); T = 2 * half; h.assign((size_t) (T * (phases + 1)), 0);
		auto bessel = [](double v) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= v / (2 * k) * v / (2 * k); s += t; } return s; };
		for (int p = 0; p <= phases; ++p) { double sum = 0; auto* q = &h[(size_t) (p * T)]; for (int i = 0; i < T; ++i) { const double d = half - 1 - i + (double) p / phases, a = 3.14159265358979 * cut * d, r = d / half; q[i] = (float) ((std::abs(a) < 1e-9 ? 1 : std::sin(a) / a) * bessel(7.5 * std::sqrt(std::max(0.0, 1 - r * r)))); sum += q[i]; } for (int i = 0; i < T; ++i) q[i] = (float) (q[i] / sum); }
	}
	int taps() const noexcept { return T; }
	// i campioni da x a x + taps(), dal piu' vecchio; at: fra 0 e 1, dove cade il campione nuovo fra i due centrali
	float read(const float* x, double at) const noexcept
	{
		const double u = at * phases; const int p = (int) u; const auto f = (float) (u - p); const float* a = &h[(size_t) (p * T)]; float s = 0; if (f < 1e-6f) { for (int i = 0; i < T; ++i) s += x[i] * a[i]; return s; }
		const float* b = a + T; float z = 0; for (int i = 0; i < T; ++i) { s += x[i] * a[i]; z += x[i] * b[i]; } return s + (z - s) * f;
	}
	double step = 1;
private:
	int half = 16, T = 32; std::vector<float> h;
};
}
