// Cex Terrain: le superfici (gli stessi numeri di tr_tables.js del device M4L).
// Ogni superficie ha 6 livelli di 257 x 257 altezze: il livello k tiene circa 24 / 2^k onde per lato, cosi' le note acute non fanno aliasing.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cexter {
constexpr int N = 256, M = N + 1, kLevels = 6, kSurfaces = 8, kUser = 7, kSheet = M * M, kBank = kLevels * kSheet, kRows = 64; constexpr double kPi = 3.141592653589793, kTau = 2 * kPi;
using Field = std::vector<double>;                                        // N x N
struct Fft
{
	std::array<double, N / 2> c, s; std::array<int, N> rev;
	Fft() { for (int i = 0; i < N / 2; ++i) { c[(size_t) i] = std::cos(kTau * i / N); s[(size_t) i] = -std::sin(kTau * i / N); } for (int i = 0; i < N; ++i) { int r = 0; for (int b = 0; b < 8; ++b) if (i & (1 << b)) r |= 128 >> b; rev[(size_t) i] = r; } }
	void line(double* re, double* im, int st) const
	{
		std::array<double, N> x, y; for (size_t i = 0; i < N; ++i) { x[i] = re[rev[i] * st]; y[i] = im[rev[i] * st]; }
		for (int z = 2; z <= N; z <<= 1) { const int h = z >> 1, w = N / z; for (int o = 0; o < N; o += z) for (int k = 0; k < h; ++k) { const double cc = c[(size_t) (k * w)], ss = s[(size_t) (k * w)]; const auto a = (size_t) (o + k), b = (size_t) (o + k + h); const double u = x[b] * cc - y[b] * ss, v = x[b] * ss + y[b] * cc; x[b] = x[a] - u; y[b] = y[a] - v; x[a] += u; y[a] += v; } }
		for (size_t i = 0; i < N; ++i) { re[i * (size_t) st] = x[i]; im[i * (size_t) st] = y[i]; }
	}
	void both(Field& re, Field& im) const { for (int i = 0; i < N; ++i) line(&re[(size_t) (i * N)], &im[(size_t) (i * N)], 1); for (int i = 0; i < N; ++i) line(&re[(size_t) i], &im[(size_t) i], N); }
};
struct Dice { long long s; double operator()() { s = s * 16807 % 2147483647; return (double) s / 2147483647; } };
inline double near(double a) { return a - std::floor(a + .5); }           // la strada piu' corta sulla mappa senza bordi
inline double tri(double x) { return 4 * std::abs(near(x)) - 1; }
template <int K> std::array<std::array<double, 3>, K> points(long long seed) { Dice r { seed }; std::array<std::array<double, 3>, K> o; for (auto& p : o) for (auto& v : p) v = r(); return o; }
struct Noise { std::array<std::array<double, 4>, 8> w; Noise(long long seed) { Dice r { seed }; double a = 1; for (int o = 1; o <= 8; ++o) { const double i = std::floor((r() * 2 - 1) * o + .5), j = std::floor((r() * 2 - 1) * o + .5); w[(size_t) (o - 1)] = { i, j == 0 ? 1 : j, r(), a }; a *= .8; } } double operator()(double u, double v) const { double y = 0; for (const auto& q : w) y += q[3] * std::sin(kTau * (q[0] * u + q[1] * v + q[2])); return y; } };
inline double waves(double u, double v) { return .5 * std::sin(kTau * 2 * u + 1.3 * std::sin(kTau * v)) + .35 * std::cos(kTau * (3 * v - u)) + .3 * std::sin(kTau * (u + v) + std::sin(kTau * 2 * u)); }
inline double heightAt(int k, double u, double v)
{
	static const auto hills = points<16>(17); static const auto cells = points<14>(91); static const Noise n5(5), n23(23), n41(41);
	switch (k) {
		case 0: return waves(u, v);
		case 1: { const double a = std::hypot(std::sin(kPi * (u - .35)), std::sin(kPi * (v - .4))), b = std::hypot(std::sin(kPi * (u - .8)), std::sin(kPi * (v - .75))); return std::cos(22 * a) * std::exp(-1.6 * a) + .7 * std::cos(17 * b) * std::exp(-1.6 * b); }
		case 2: { double s = 0; for (const auto& p : hills) { const double d = std::hypot(near(u - p[0]), near(v - p[1])), w = .05 + .09 * p[2]; s += (p[2] > .35 ? 1 : -.8) * std::exp(-d * d / (w * w)); } return s; }
		case 3: { double a = 9, b = 9; for (const auto& p : cells) { const double d = std::hypot(near(u - p[0]), near(v - p[1])); if (d < a) { b = a; a = d; } else if (d < b) b = d; } return std::min(1.0, 5 * (b - a)) - 1.5 * a; }
		case 4: return 1 - 2 * std::abs(n5(u, v)) * .6 + .3 * (1 - 2 * std::abs(n23(v, u)));
		case 5: return std::max({ tri(2 * u + v), tri(u - 2 * v + .3), tri(3 * v + .1) * .8 }) - .6 * std::max(tri(2 * u + .4), tri(v - u));
		case 6: return std::sin(3.4 * waves(u, v) + 1.2 * n41(u, v) * .5);
		default: return std::sin(kTau * u);                               // User senza un file: una valle
	}
}
// i 6 livelli di una superficie, tutte con la stessa altezza media
inline void render(const Field& f, float* out)
{
	static const Fft fft; Field re = f, im((size_t) (N * N)); fft.both(re, im); re[0] = im[0] = 0; const auto lp = [](int x, int y, double fc) { const double a = x < N / 2 ? x : x - N, b = y < N / 2 ? y : y - N; return std::exp(-.35 * (a * a + b * b) / (fc * fc)); };
	double pw = 0; for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) { const auto i = (size_t) (y * N + x); const double g = lp(x, y, 24); pw += (re[i] * re[i] + im[i] * im[i]) * g * g; } const double k = .4 / std::sqrt(std::max(pw, 1e-9)); Field a((size_t) (N * N)), b((size_t) (N * N));
	for (int l = 0; l < kLevels; ++l) {
		for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) { const auto i = (size_t) (y * N + x); const double g = lp(x, y, 24 / std::exp2(l)) * k; a[i] = re[i] * g; b[i] = -im[i] * g; }
		fft.both(a, b); float* o = out + l * kSheet; for (int y = 0; y < M; ++y) for (int x = 0; x < M; ++x) o[y * M + x] = (float) std::clamp(a[(size_t) ((y % N) * N + x % N)], -1.6, 1.6);
	}
}
inline const std::vector<float>& shared()                                 // uguale per tutte le istanze: le otto superfici (User senza file)
{
	static const std::vector<float> o = [] { std::vector<float> t((size_t) (kSurfaces * kBank)); Field f((size_t) (N * N)); for (int k = 0; k < kSurfaces; ++k) { for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) f[(size_t) (y * N + x)] = heightAt(k, (double) x / N, (double) y / N); render(f, t.data() + k * kBank); } return t; }(); return o;
}
// da un suono alle righe della mappa: un pezzo di suono per riga, con le due estremita' che si toccano; vuoto se e' muto
inline std::vector<float> rowsOf(const std::vector<float>& s)
{
	constexpr int F = 2048; const int n = (int) s.size(); if (n < 1) return {}; const int pieces = n / F, rows = std::clamp(pieces, 1, kRows), len = std::min(n, F); std::vector<float> o((size_t) (rows * N)); double all = 0;
	for (int r = 0; r < rows; ++r) {
		const int from = (int) ((double) r * pieces / rows) * F; std::array<double, N> q; for (int i = 0; i < N; ++i) { const int a = (int) ((long long) i * len / N), b = std::max(a + 1, (int) ((long long) (i + 1) * len / N)); double x = 0; for (int j = a; j < b; ++j) x += s[(size_t) (from + j)]; q[(size_t) i] = x / (b - a); }
		const double j = q[N - 1] - q[0]; double p = 0; for (int i = 0; i < N; ++i) { q[(size_t) i] -= j * ((double) i / (N - 1) - .5); p += q[(size_t) i] * q[(size_t) i]; } all += p; const double g = std::min(1 / std::sqrt(p / N + 1e-6), 30.0); for (int i = 0; i < N; ++i) o[(size_t) (r * N + i)] = (float) (q[(size_t) i] * g);
	}
	return all / (rows * N) > 1e-9 ? o : std::vector<float>();
}
// dall'inizio del suono (in alto) alla fine (a meta') e ritorno
inline Field gridOf(const std::vector<float>& rows) { const int R = (int) rows.size() / N; Field f((size_t) (N * N)); for (int y = 0; y < N; ++y) { const double t = (1 - std::abs(2.0 * y / N - 1)) * (R - 1); const int a = (int) t, b = std::min(R - 1, a + 1); for (int x = 0; x < N; ++x) f[(size_t) (y * N + x)] = rows[(size_t) (a * N + x)] * (1 - (t - a)) + rows[(size_t) (b * N + x)] * (t - a); } return f; }
}
