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
}
