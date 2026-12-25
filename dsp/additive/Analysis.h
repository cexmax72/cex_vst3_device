// Da un suono ai livelli delle sue 32 armoniche: nota con l'autocorrelazione normalizzata (McLeod e Wyvill), livelli con la FFT.
// Da ad_adwav.js di cex_instr_Additive. Non e' codice da thread audio.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cexadd {
constexpr int kFft = 16384;
using Real = std::vector<double>;
inline void fft(Real& re, Real& im)
{
	struct Tw { Real c, s; Tw() : c((size_t) kFft / 2), s((size_t) kFft / 2) { for (size_t i = 0; i < c.size(); ++i) { const double a = 6.283185307179586 * (double) i / kFft; c[i] = std::cos(a); s[i] = -std::sin(a); } } }; static const Tw w; double* r = re.data(); double* m = im.data();
	for (int i = 1, j = 0; i < kFft; ++i) { int b = kFft >> 1; while (j & b) { j ^= b; b >>= 1; } j |= b; if (i < j) { std::swap(r[i], r[j]); std::swap(m[i], m[j]); } }
	for (int size = 2; size <= kFft; size <<= 1) { const int half = size >> 1, step = kFft / size; for (int s = 0; s < kFft; s += size) for (int k = 0; k < half; ++k) { const double c = w.c[(size_t) (k * step)], n = w.s[(size_t) (k * step)]; const int a = s + k, b = a + half; const double tr = r[b] * c - m[b] * n, ti = r[b] * n + m[b] * c; r[b] = r[a] - tr; m[b] = m[a] - ti; r[a] += tr; m[a] += ti; } }
}
struct Note { double f = 0, clear = 0; };
inline Note findNote(const float* x, int n, double sr)
{
	Real re((size_t) kFft), im((size_t) kFft); for (int i = 0; i < n; ++i) re[(size_t) i] = x[i]; fft(re, im); for (size_t i = 0; i < re.size(); ++i) { re[i] = re[i] * re[i] + im[i] * im[i]; im[i] = 0; } fft(re, im);
	const int top = std::min(n >> 1, (int) std::floor(sr / 25)); Real r((size_t) top + 1); double e = 0; for (int i = 0; i < n; ++i) e += 2.0 * x[i] * x[i]; for (int t = 0; t <= top; ++t) { r[(size_t) t] = e > 1e-12 ? 2 * re[(size_t) t] / kFft / e : 0; e -= (double) x[t] * x[t] + (double) x[n - 1 - t] * x[n - 1 - t]; }
	std::vector<int> pk; int t = 1; double best = 0; const auto R = [&](int i) { return r[(size_t) i]; }; while (t < top && R(t) > 0) ++t;
	while (t < top) { while (t < top && R(t) <= 0) ++t; int m = t; while (t < top && R(t) > 0) { if (R(t) > R(m)) m = t; ++t; } if (m > 1 && m < top - 1) { pk.push_back(m); best = std::max(best, R(m)); } }
	for (const int m : pk) if (R(m) >= .92 * best) { const double a = R(m - 1), b = R(m), c = R(m + 1), d = a - 2 * b + c; return { sr / (m + (d != 0 ? .5 * (a - c) / d : 0)), b }; }
	return {};
}
struct Analysis { bool ok = false; std::array<float, 32> level {}; Note note; };
inline Analysis analyse(const std::vector<float>& x, double sr)
{
	Analysis out; float top = 0; for (const float v : x) top = std::max(top, std::fabs(v)); if (top < 1e-4f) return out; size_t on = 0; while (std::fabs(x[on]) < .1 * top) ++on;
	const int left = (int) (x.size() - on), win = std::min(8192, left); if (win < 256) return out;
	// fino a sei finestre nei primi 0,6 s dopo l'attacco: un po' piu' avanti la nota e' piu' chiara
	const int last = std::min(left - win, (int) std::floor(.6 * sr)), cnt = last > win / 4.0 ? 6 : 1; std::vector<const float*> parts; for (int i = 0; i < cnt; ++i) parts.push_back(x.data() + on + (cnt > 1 ? i * last / (cnt - 1) : 0));
	for (const auto* p : parts) if (const auto q = findNote(p, win, sr); q.clear > out.note.clear + .02) out.note = q;
	Real sum((size_t) kFft / 2); for (const auto* p : parts) { Real re((size_t) kFft), im((size_t) kFft); for (int i = 0; i < win; ++i) re[(size_t) i] = p[i] * (.5 - .5 * std::cos(6.283185307179586 * (i + .5) / win)); fft(re, im); for (size_t i = 0; i < sum.size(); ++i) sum[i] += std::sqrt(re[i] * re[i] + im[i] * im[i]); }
	if (! (out.note.f > 0) || out.note.clear < .5) { size_t b = 1; for (size_t i = 2; i < sum.size(); ++i) if (sum[i] > sum[b]) b = i; out.note.f = (double) b * sr / kFft; }      // nessuna nota chiara: la parziale piu' forte
	const double f = out.note.f, lobe = 2.0 * kFft / win; std::array<double, 32> lv {}; double mx = 0;
	for (int k = 1; k <= 32; ++k) {
		const double bin = k * f * kFft / sr; if (bin >= (double) sum.size() - 2) continue; const double reach = std::max(2.0, std::min(.35 * f * kFft / sr, lobe / 2 + .012 * bin)); double best = 0;      // le parziali di corde e barre vere sono un po' crescenti: per le alte si cerca piu' largo
		for (int i = std::max(1, (int) std::ceil(bin - reach)); i <= std::min((double) sum.size() - 2, bin + reach); ++i) if (const auto z = (size_t) i; sum[z] >= sum[z - 1] && sum[z] >= sum[z + 1]) best = std::max(best, sum[z]); lv[(size_t) (k - 1)] = best; mx = std::max(mx, best);
	}
	if (mx <= 0) return out; for (size_t k = 0; k < 32; ++k) out.level[k] = lv[k] / mx < .003 ? 0.0f : (float) (lv[k] / mx); out.ok = true; return out;
}
}
