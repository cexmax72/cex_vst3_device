// Cex Pulsar: onde, inviluppi e vocali (gli stessi numeri di pl_tables.js del device M4L).
// Ogni onda ha 17 livelli di 1025 punti: il livello k tiene 256 / 2^(k/2) armoniche, cosi' le formanti acute non fanno aliasing.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace cexpls {
constexpr int N = 1024, M = N + 1, kLevels = 17, kWaves = 8, kEnvs = 6, kUser = 7, kBank = kLevels * M; constexpr double kPi = 3.141592653589793, kTau = 2 * kPi;
using Cycle = std::array<double, N>;
inline const Cycle& noisy() { static const Cycle o = [] { Cycle c {}; long long s = 4711; auto r = [&s] { s = s * 16807 % 2147483647; return (double) s / 2147483647; }; for (int k = 1; k <= 40; ++k) { const double p = r(), a = (.4 + r()) / std::sqrt(k); for (int i = 0; i < N; ++i) c[(size_t) i] += a * std::sin(kTau * ((double) (k * i) / N + p)); } return c; }(); return o; }
inline double waveAt(int k, double t)
{
	switch (k) { case 0: return std::sin(kTau * t); case 1: return 1 - 4 * std::abs(std::fmod(t + .25, 1.0) - .5); case 2: return 1 - 2 * std::fmod(t + .5, 1.0); case 3: return t < .5 ? 1 : -1;
		case 4: { const double x = 8 * kPi * (t - .5); return std::abs(x) < 1e-6 ? 1 : std::sin(x) / x; } case 5: return std::sin(4.2 * std::sin(kTau * t)); case 6: return noisy()[(size_t) (std::lround(t * N) & (N - 1))];
		default: return std::sin(kTau * t) + .5 * std::sin(2 * kTau * t) + .5 * std::sin(3 * kTau * t); }      // User senza un file: ottava e quinta sopra la fondamentale
}
inline double envAt(int e, double t)
{
	switch (e) { case 0: return 1; case 1: return std::exp(-.5 * std::pow((t - .5) / .16, 2)); case 2: return (std::exp(-5 * t) - std::exp(-5.0)) / (1 - std::exp(-5.0)); case 3: return (std::exp(-5 * (1 - t)) - std::exp(-5.0)) / (1 - std::exp(-5.0)); case 4: return 1 - std::abs(2 * t - 1);
		default: return (t < .15 ? .5 - .5 * std::cos(kPi * t / .15) : 1) * std::exp(-3.5 * t) * (t > .8 ? .5 + .5 * std::cos(kPi * (t - .8) / .2) : 1) * 1.6; }
}
inline Cycle cycleOf(int wave) { Cycle c; for (int i = 0; i < N; ++i) c[(size_t) i] = waveAt(wave, (double) i / N); return c; }
// i 17 livelli di un ciclo, con il volume di una sinusoide
inline void render(const Cycle& x, float* out)
{
	static const auto sc = [] { std::array<std::array<double, N>, 2> t; for (int i = 0; i < N; ++i) { t[0][(size_t) i] = std::cos(kTau * i / N); t[1][(size_t) i] = std::sin(kTau * i / N); } return t; }(); const auto& C = sc[0]; const auto& Z = sc[1];
	std::array<double, 257> A {}, B {}; double pw = 0; for (size_t k = 1; k <= 256; ++k) { double a = 0, b = 0; for (size_t i = 0; i < N; ++i) { const size_t q = i * k & (N - 1); a += x[i] * C[q]; b += x[i] * Z[q]; } A[k] = a * 2 / N; B[k] = b * 2 / N; pw += (A[k] * A[k] + B[k] * B[k]) / 2; }
	const double g = .707 / std::sqrt(std::max(pw, 1e-9)); std::vector<double> y(N);
	for (int l = 0; l < kLevels; ++l) {
		const int top = (int) std::floor(256 / std::pow(2, l / 2.0) + .01); std::fill(y.begin(), y.end(), 0.0);
		for (int k = 1; k <= top; ++k) { const double u = k > 1 ? (double) k / (top + 1) : 0, s = g * (u > 0 ? std::sin(kPi * u) / (kPi * u) : 1), a = A[(size_t) k] * s, b = B[(size_t) k] * s; if (std::abs(a) + std::abs(b) < 1e-7) continue; for (size_t i = 0; i < N; ++i) { const size_t q = i * (size_t) k & (N - 1); y[i] += a * C[q] + b * Z[q]; } }
		float* o = out + l * M; for (size_t i = 0; i < N; ++i) o[i] = (float) y[i]; o[N] = o[0];
	}
}
struct Shared { std::vector<float> wave, env; };                          // uguali per tutte le istanze: otto onde (User senza file) e sei inviluppi
inline const Shared& shared()
{
	static const Shared s = [] { Shared t; t.wave.resize((size_t) (kWaves * kBank)); t.env.resize((size_t) (kEnvs * M)); for (int w = 0; w < kWaves; ++w) render(cycleOf(w), t.wave.data() + w * kBank); for (int e = 0; e < kEnvs; ++e) for (int i = 0; i < M; ++i) t.env[(size_t) (e * M + i)] = (float) envAt(e, (double) i / N); return t; }(); return s;
}
// le cinque vocali: tre frequenze (Hz) e tre livelli (dB)
struct Vowel { std::array<double, 3> octave, gain; };
inline const std::array<Vowel, 5>& vowels()
{
	static const auto v = [] { constexpr double t[5][6] { { 650, 1080, 2650, 0, -6, -7 }, { 400, 1700, 2600, 0, -12, -11 }, { 290, 1870, 2800, 0, -13, -15 }, { 400, 800, 2600, 0, -9, -12 }, { 350, 600, 2700, 0, -14, -16 } }; std::array<Vowel, 5> o; for (size_t k = 0; k < 5; ++k) for (size_t i = 0; i < 3; ++i) { o[k].octave[i] = std::log2(t[k][i]); o[k].gain[i] = std::pow(10, t[k][i + 3] / 20); } return o; }(); return v;
}
// un ciclo preso dal suono dove e' piu' forte: la lunghezza viene dall'autocorrelazione (512 campioni se non c'e' un'altezza)
inline bool pick(const std::vector<float>& s, Cycle& out)
{
	const int n = (int) s.size(), F = 2048; if (n < 64) return false; double best = -1; int at = 0;
	for (int i = 0, st = std::max(F, n / 200); i == 0 || i + F <= n; i += st) { double p = 0; for (int j = i; j < std::min(n, i + F); ++j) p += (double) s[(size_t) j] * s[(size_t) j]; if (p > best) { best = p; at = i; } }
	if (! (best > 1e-9)) return false; const int L = std::min(F, n - at), h = L / 2; const float* x = s.data() + at; std::vector<double> ac((size_t) std::max(h, 1)); double top = 0; int per = std::min(512, h);
	for (int d = 24; d < h; ++d) { double q = 0, a = 1e-9, b = 1e-9; for (int i = 0; i < h; ++i) { const double u = x[i], v = x[i + d]; q += u * v; a += u * u; b += v * v; } ac[(size_t) d] = q / std::sqrt(a * b); top = std::max(top, ac[(size_t) d]); }
	if (top > .5) for (int d = 25; d < h - 1; ++d) if (const auto k = (size_t) d; ac[k] > .9 * top && ac[k] >= ac[k - 1] && ac[k] >= ac[k + 1]) { per = d; break; }
	int z = 0; for (int i = 1; i + per < L; ++i) if (x[i - 1] <= 0 && x[i] > 0) { z = i; break; }      // da uno zero che sale: l'impulso comincia piano
	const double jump = x[std::min(L - 1, z + per)] - x[z]; for (int i = 0; i < N; ++i) { const double p = z + (double) i * per / N; const int k = std::min(L - 2, (int) p); const double f = std::min(1.0, p - k); out[(size_t) i] = x[k] + (x[k + 1] - x[k]) * f - jump * i / N; } return true;
}
}
