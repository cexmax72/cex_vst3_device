// Funzioni di base per i motori tradotti da GenExpr con tools/genexpr2cpp.js.
// Scritte da zero, con lo stesso comportamento degli operatori di gen~ usati nei nostri device.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace gen {
enum class Interp { None, Linear, Cubic, Spline };
enum class Bound { Ignore, Wrap, Clamp };

inline double floor(double x) noexcept { return std::floor(x); }
inline double ceil(double x) noexcept { return std::ceil(x); }
inline double trunc(double x) noexcept { return std::trunc(x); }
inline double fract(double x) noexcept { return x - std::trunc(x); }      // come in gen~: di un numero negativo resta negativo
inline double abs(double x) noexcept { return std::fabs(x); }
inline double min(double a, double b) noexcept { return a < b ? a : b; }
inline double max(double a, double b) noexcept { return a > b ? a : b; }
inline double clamp(double x, double lo, double hi) noexcept { return x < lo ? lo : (x > hi ? hi : x); }
inline double sign(double x) noexcept { return x > 0.0 ? 1.0 : (x < 0.0 ? -1.0 : 0.0); }
inline double div(double a, double b) noexcept { return b == 0.0 ? 0.0 : a / b; }
inline double mod(double a, double b) noexcept { return b == 0.0 ? 0.0 : std::fmod(a, b); }
inline double fold(double x, double lo, double hi) noexcept      // va e viene fra i due limiti
{
	const double r = hi - lo; if (! (r > 0)) return lo;
	double u = std::fmod(x - lo, 2 * r); if (u < 0) u += 2 * r;
	return lo + (u > r ? 2 * r - u : u);
}
inline double wrap(double x, double lo, double hi) noexcept
{
	const double r = hi - lo;
	if (r <= 0.0) return lo;
	if (x >= lo && x < hi) return x;
	return x - r * std::floor((x - lo) / r);
}
inline double pow(double a, double b) noexcept { return a < 0.0 && b != std::floor(b) ? 0.0 : std::pow(a, b); }
inline double exp(double x) noexcept { return std::exp(x); }
inline double exp2(double x) noexcept { return std::exp2(x); }
inline double log(double x) noexcept { return x <= 0.0 ? 0.0 : std::log(x); }
inline double log2(double x) noexcept { return x <= 0.0 ? 0.0 : std::log2(x); }
inline double log10(double x) noexcept { return x <= 0.0 ? 0.0 : std::log10(x); }
inline double sqrt(double x) noexcept { return x <= 0.0 ? 0.0 : std::sqrt(x); }
inline double sin(double x) noexcept { return std::sin(x); }
inline double cos(double x) noexcept { return std::cos(x); }
inline double tan(double x) noexcept { return std::tan(x); }
inline double tanh(double x) noexcept { return std::tanh(x); }
inline double asin(double x) noexcept { return std::asin(clamp(x, -1.0, 1.0)); }
inline double atan(double x) noexcept { return std::atan(x); }
inline double atan2(double a, double b) noexcept { return std::atan2(a, b); }
inline double dbtoa(double x) noexcept { return std::pow(10.0, x * 0.05); }
inline double fixdenorm(double x) noexcept { return std::fabs(x) < 1e-30 ? 0.0 : x; }

inline double linear(double f, double b, double c) noexcept { return b + (c - b) * f; }
// i quattro campioni a, b, c, d; f = posizione fra b e c (Lagrange: verificata campione per campione con Max)
inline double cubic(double f, double a, double b, double c, double d) noexcept
{
	const double k0 = (d - a) / 6.0 + 0.5 * (b - c), k1 = 0.5 * (a + c) - b, k2 = c - a / 3.0 - 0.5 * b - d / 6.0;
	return ((k0 * f + k1) * f + k2) * f + b;
}
inline double spline(double f, double a, double b, double c, double d) noexcept
{
	const double k0 = 0.5 * (d - a) + 1.5 * (b - c), k1 = a - 2.5 * b + 2.0 * c - 0.5 * d, k2 = 0.5 * (c - a);
	return ((k0 * f + k1) * f + k2) * f + b;
}

// toglie la componente continua
struct DcBlock { double x1 = 0, y1 = 0; double tick(double x) noexcept { y1 = fixdenorm(x - x1 + y1 * 0.9997); x1 = x; return y1; } };

class Noise
{
public:
	void seed(uint32_t v) noexcept { s = v ? v : 1u; }
	double noise() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (double) s * (2.0 / 4294967295.0) - 1.0; }
private:
	uint32_t s = 0x9E3779B9u;
};

// Lettura comune a Data e Buffer; T e' il tipo dei campioni, un canale dopo l'altro
template <Interp I, Bound B, typename T>
inline double readAt(const T* d, int n, int ch, int chans, double pos, double chan) noexcept
{
	const int c = (int) chan;
	if (n <= 0 || c < 0 || c >= chans) return 0.0;
	(void) ch;
	const T* q = d + (size_t) c * (size_t) n;
	const double fl = std::floor(pos);
	if (! (std::fabs(fl) < 1e9)) return 0.0;
	const auto at = [&](int i) noexcept -> double {
		if (i < 0 || i >= n) {
			if constexpr (B == Bound::Ignore) return 0.0;
			else if constexpr (B == Bound::Clamp) i = i < 0 ? 0 : n - 1;
			else { i %= n; if (i < 0) i += n; }
		}
		return (double) q[i];
	};
	const int i = (int) fl;
	if constexpr (I == Interp::None) return at(i);
	else {
		const double f = pos - fl;
		if constexpr (I == Interp::Linear) return linear(f, at(i), at(i + 1));
		else if constexpr (I == Interp::Cubic) return cubic(f, at(i - 1), at(i), at(i + 1), at(i + 2));
		else return spline(f, at(i - 1), at(i), at(i + 1), at(i + 2));
	}
}

template <int N, int C = 1>
class Data
{
public:
	Data() : d((size_t) N * C, 0.0) {}
	void clear() { std::fill(d.begin(), d.end(), 0.0); }
	double dim() const noexcept { return N; }
	double channels() const noexcept { return C; }
	template <Interp I, Bound B> double peek(double i, double c) const noexcept { return readAt<I, B>(d.data(), N, 0, C, i, c); }
	void poke(double v, double i, double c) noexcept
	{
		const int a = (int) i, b = (int) c;
		if (a >= 0 && a < N && b >= 0 && b < C) d[(size_t) b * N + (size_t) a] = fixdenorm(v);
	}
	double* raw() noexcept { return d.data(); }
private:
	std::vector<double> d;
};

// Un buffer~: la memoria appartiene a chi usa il motore
struct Buffer
{
	float* d = nullptr; int n = 0, chans = 0;
	double dim() const noexcept { return n; }
	double channels() const noexcept { return chans; }
	template <Interp I, Bound B> double peek(double i, double c) const noexcept { return readAt<I, B>(d, n, 0, chans, i, c); }
	void poke(double v, double i, double c) noexcept
	{
		const int a = (int) i, b = (int) c;
		if (a >= 0 && a < n && b >= 0 && b < chans) d[(size_t) b * (size_t) n + (size_t) a] = (float) fixdenorm(v);
	}
};

// Linea di ritardo: step() a inizio campione, poi si scrive una volta. read(t) e' il campione di t campioni fa, prima o dopo la scrittura
template <int N>
class Delay
{
public:
	Delay() : d((size_t) N, 0.0) {}
	void clear() { std::fill(d.begin(), d.end(), 0.0); w = 0; }
	void step() noexcept { w = w + 1 >= N ? 0 : w + 1; }
	void write(double x) noexcept { d[(size_t) w] = fixdenorm(x); }
	template <Interp I> double read(double t) const noexcept
	{
		// in gen~ le letture "spline" e "cubic" di un Delay arrivano un campione prima (misurato in Max): qui si fa lo stesso
		if constexpr (I == Interp::Spline || I == Interp::Cubic) return readAt<I, Bound::Wrap>(d.data(), N, 0, 1, (double) w - clamp(t, 2.0, (double) N - 3) + 1, 0.0);
		const double pos = (double) w - clamp(t, 0.0, (double) N - (I == Interp::None ? 1 : I == Interp::Linear ? 2 : 3));
		return readAt<I, Bound::Wrap>(d.data(), N, 0, 1, pos, 0.0);
	}
private:
	std::vector<double> d; int w = 0;
};
}
