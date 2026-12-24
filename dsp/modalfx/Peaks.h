// I modi di un suono: i 32 picchi piu' forti dello spettro nel primo secondo dopo l'attacco (materiale Custom).
// Tradotto da mf_material.js del device M4L.
#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <utility>
#include <vector>

namespace modal {
inline void fft(std::vector<std::complex<double>>& a)
{
	const size_t n = a.size();
	for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j |= b; if (i < j) std::swap(a[i], a[j]); }
	for (size_t s = 2; s <= n; s <<= 1) for (size_t k = 0; k < s / 2; ++k) { const auto w = std::polar(1.0, -6.283185307179586 * (double) k / (double) s); for (size_t i = k; i < n; i += s) { const auto t = a[i + s / 2] * w; a[i + s / 2] = a[i] - t; a[i] += t; } }
}
// coppie (rapporto con il picco forte piu' basso, volume 0..1); vuoto = nessun suono o file troppo corto
inline std::vector<std::pair<double, double>> findModes(const std::vector<float>& x, double sr)
{
	constexpr int N = 16384; float top = 0; for (const float v : x) top = std::max(top, std::abs(v));
	if (top < 1e-4f) return {};
	size_t on = 0; while (std::abs(x[on]) < .1f * top) ++on;
	const int left = (int) (x.size() - on), win = std::min(N, left); if (win < 1024) return {};
	const int last = std::min(left - win, (int) sr), count = last > win / 4 ? 6 : 1; std::vector<double> m(N / 2);
	for (int p = 0; p < count; ++p) {
		const size_t a = on + (size_t) (count > 1 ? (long long) p * last / (count - 1) : 0); std::vector<std::complex<double>> z((size_t) N);
		for (int i = 0; i < win; ++i) z[(size_t) i] = x[a + (size_t) i] * (.5 - .5 * std::cos(6.283185307179586 * (i + .5) / win));
		fft(z); for (size_t i = 0; i < m.size(); ++i) m[i] += std::abs(z[i]);
	}
	const double hz = sr / N; std::vector<std::pair<double, double>> all, pick;
	for (int i = (int) std::ceil(40 / hz), hi = std::min(N / 2 - 2, (int) (16000 / hz)); i <= hi; ++i) {
		const double a = m[(size_t) i - 1], b = m[(size_t) i], c = m[(size_t) i + 1], d = a - 2 * b + c; if (b > a && b >= c) all.push_back({ (i + (d != 0 ? .5 * (a - c) / d : 0)) * hz, b });
	}
	if (all.empty()) return {};
	std::sort(all.begin(), all.end(), [](auto& p, auto& q) { return p.second > q.second; }); const double mx = all[0].second;
	for (const auto& p : all) { if (p.second < .003 * mx || pick.size() >= 32) break; if (std::all_of(pick.begin(), pick.end(), [&](auto& q) { return std::abs(p.first / q.first - 1) > .03; })) pick.push_back(p); }
	double base = 1e9; for (const auto& p : pick) if (p.second >= .1 * mx) base = std::min(base, p.first);
	std::vector<std::pair<double, double>> o; for (const auto& p : pick) if (p.first / base >= .25) o.push_back({ p.first / base, p.second / mx });
	std::sort(o.begin(), o.end()); return o;
}
}
