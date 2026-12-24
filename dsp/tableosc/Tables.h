// I banchi di Cex TableOsc: 64 fotogrammi, ognuno a 11 livelli con sempre meno armoniche (FFT), piu' Stretch e Smear.
// Da to_tables.js di cex_instr_TableOsc. Non e' codice da thread audio.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cextab {
constexpr int N = 2048, kLevels = 11, kFrames = 64, kFrameRow = kFrames * N, kSet = kLevels * kFrameRow, kTotal = 2 * kSet, kView = 256;
struct Spectrum { std::vector<double> re = std::vector<double>(N), im = std::vector<double>(N); };
struct Recipe { int bank = 0; double stretch = 0, smear = 0; bool operator==(const Recipe&) const = default; };
struct View { int frames = 1; std::vector<float> v = std::vector<float>((size_t) (kFrames * kView)); };      // per lo schermo

inline void fft(std::vector<double>& re, std::vector<double>& im)
{
	struct Tw { std::array<double, N / 2> c, s; Tw() { for (int i = 0; i < N / 2; ++i) { const double a = 6.283185307179586 * i / N; c[(size_t) i] = std::cos(a); s[(size_t) i] = -std::sin(a); } } }; static const Tw w; double* r = re.data(); double* m = im.data();
	for (int i = 0, j = 0; i < N; ++i) { if (j > i) { std::swap(r[i], r[j]); std::swap(m[i], m[j]); } int b = N >> 1; while (j & b) { j ^= b; b >>= 1; } j |= b; }
	for (int size = 2; size <= N; size <<= 1) { const int half = size >> 1, step = N / size; for (int s = 0; s < N; s += size) for (int k = 0; k < half; ++k) { const double c = w.c[(size_t) (k * step)], n = w.s[(size_t) (k * step)]; const int a = s + k, b = a + half; const double tr = r[b] * c - m[b] * n, ti = r[b] * n + m[b] * c; r[b] = r[a] - tr; m[b] = m[a] - ti; r[a] += tr; m[a] += ti; } }
}
inline void harm(Spectrum& s, int n, double a, double b) { if (n < 1 || n > 1023) return; s.re[(size_t) n] = N / 2 * a; s.im[(size_t) n] = -N / 2 * b; s.re[(size_t) (N - n)] = N / 2 * a; s.im[(size_t) (N - n)] = N / 2 * b; }
inline Spectrum fromTime(const float* x) { Spectrum s; for (int i = 0; i < N; ++i) s.re[(size_t) i] = x[i]; fft(s.re, s.im); return s; }

inline std::vector<Spectrum> builtIn(int bank)
{
	constexpr double pi = 3.141592653589793; std::vector<Spectrum> out((size_t) kFrames);
	const auto shape = [](int k, int n) { const bool odd = n % 2 != 0; return k == 0 ? (n == 1 ? 1.0 : 0.0) : k == 1 ? (odd ? 8 / (pi * pi) * ((n - 1) / 2 % 2 ? -1 : 1) / ((double) n * n) : 0) : k == 2 ? 2 / (pi * n) : odd ? 4 / (pi * n) : 0; };
	for (int k = 0; k < kFrames; ++k) {
		auto& s = out[(size_t) k]; const double u = (double) k / (kFrames - 1);
		if (bank == 0) { const double p = u * 3; const int i = std::min((int) p, 2); const double f = p - i; for (int n = 1; n < 1024; ++n) harm(s, n, 0, shape(i, n) * (1 - f) + shape(i + 1, n) * f); }
		else if (bank == 1) for (int n = 1; n <= k + 1; ++n) harm(s, n, 0, 1 / std::sqrt((double) n));
		else if (bank == 2) { const double c = 2 * std::pow(30, u), w = 1 + c * .15; for (int n = 1; n < 400; ++n) harm(s, n, 0, std::exp(-std::pow((n - c) / w, 2)) + .25 / n); }
		else { const double d = .5 - .48 * u; for (int n = 1; n < 1024; ++n) { const double g = 2 / (n * pi), a = 2 * pi * n * d; harm(s, n, g * std::sin(a), g * (1 - std::cos(a))); } }
	}
	return out;
}
// un file: un ciclo solo di qualunque lunghezza, oppure fotogrammi di 2048 campioni (al massimo 64, distribuiti)
inline std::vector<float> framesOf(const std::vector<float>& x)
{
	const int n = (int) x.size(); std::vector<float> f; if (n < 2) return f;
	if (n < 2 * N) { f.resize(N); for (int i = 0; i < N; ++i) { const double p = (double) i * n / N; const int a = (int) p; const double r = p - a; f[(size_t) i] = (float) (x[(size_t) (a % n)] * (1 - r) + x[(size_t) ((a + 1) % n)] * r); } return f; }
	const int cnt = n / N, use = std::min(cnt, kFrames); f.resize((size_t) (use * N)); for (int k = 0; k < use; ++k) std::copy_n(x.begin() + (std::ptrdiff_t) ((long long) k * cnt / use) * N, N, f.begin() + k * N); return f;
}
// Stretch allontana (o avvicina) le armoniche, Smear sparge ognuna sulle vicine
inline Spectrum shaped(const Spectrum& s, const Recipe& q)
{
	if (q.stretch == 0 && q.smear == 0) return s;
	Spectrum t; const double k = std::pow(4, q.stretch);
	if (q.stretch == 0) t = s; else for (int n = 1; n < 1024; ++n) { const double p = 1 + (n - 1) * k; const int i = (int) p; const double f = p - i; if (i > 1023) break; const auto a = (size_t) i, b = (size_t) n; t.re[a] += s.re[b] * (1 - f); t.im[a] += s.im[b] * (1 - f); if (f > 0 && i < 1023) { t.re[a + 1] += s.re[b] * f; t.im[a + 1] += s.im[b] * f; } }
	if (q.smear > 0) {
		const double d = .97 * std::sqrt(q.smear), g = (1 - d) / (1 + d); std::vector<double> m(1024), y(1024); double a = 0;
		for (size_t n = 1; n < 1024; ++n) { m[n] = std::hypot(t.re[n], t.im[n]); a = a * d + m[n]; y[n] = a; } a = 0; for (size_t n = 1023; n > 0; --n) { y[n] = (y[n] + a) * g; a = (a + m[n]) * d; }
		for (size_t n = 1; n < 1024; ++n) { if (m[n] > 1e-6) { t.re[n] *= y[n] / m[n]; t.im[n] *= y[n] / m[n]; } else { t.re[n] = 0; t.im[n] = -y[n]; } }
	}
	for (size_t n = 1; n < 1024; ++n) { t.re[N - n] = t.re[n]; t.im[N - n] = -t.im[n]; } t.re[0] = t.im[0] = t.re[N / 2] = t.im[N / 2] = 0; return t;
}
inline void level(const Spectrum& s, int l, std::vector<double>& re, std::vector<double>& im)
{
	const int k = std::min(1023, 1024 >> l); std::fill(re.begin(), re.end(), 0.0); std::fill(im.begin(), im.end(), 0.0);
	for (int n = 1; n <= k; ++n) { const auto a = (size_t) n, b = (size_t) (N - n); re[a] = s.re[a]; im[a] = -s.im[a]; re[b] = s.re[b]; im[b] = -s.im[b]; } fft(re, im); for (auto& v : re) v /= N;
}
// scrive un banco in dst (kSet campioni) e nella vista
inline void write(const std::vector<Spectrum>& frames, const Recipe& q, float* dst, View& view)
{
	view.frames = (int) std::min<size_t>(frames.size(), kFrames); std::vector<double> re(N), im(N);
	for (int k = 0; k < view.frames; ++k) {
		const auto s = shaped(frames[(size_t) k], q); double g = 0;
		for (int l = 0; l < kLevels; ++l) { level(s, l, re, im); if (l == 0) { double pk = 0; for (const double v : re) pk = std::max(pk, std::fabs(v)); g = pk > 1e-9 ? .9 / pk : 0; } float* d = dst + l * kFrameRow + k * N; for (int i = 0; i < N; ++i) d[i] = (float) (re[(size_t) i] * g); if (l == 3) for (int i = 0; i < kView; ++i) view.v[(size_t) (k * kView + i)] = d[i * (N / kView)]; }
	}
}
}
