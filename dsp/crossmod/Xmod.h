// Modulatore incrociato di Cex CrossMod: sei algoritmi a 6x, vocoder a 20 bande, spostatore di frequenza, oscillatori.
// Riscritto da warps/dsp (modulator, oscillator, vocoder, filter_bank...) e stmlib: Copyright 2014 Emilie Gillet; versione per
// Max (vb.mi.wrps~): Copyright 2019 Volker Boehm. Licenza MIT:
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
// persons to whom the Software is furnished to do so, subject to the following conditions: The above copyright notice
// and this permission notice shall be included in all copies or substantial portions of the Software.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
// WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
// COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//
// Il nucleo lavora a blocchi di 60 campioni, come l'originale. Le bande del vocoder seguono la frequenza di campionamento:
// CrossModEngine.h lo fa girare sempre fra 44,1 e 48 kHz.
#pragma once
#include "Tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace xmod {
inline constexpr int kBlock = 60, kOver = 6, kBands = 20;
inline float clampf(float x, float a, float b) noexcept { return x < a ? a : (x > b ? b : x); }
inline float softLimit(float x) noexcept { return x * (27.0f + x * x) / (27.0f + 9.0f * x * x); }
inline float softClip(float x) noexcept { return x < -3.0f ? -1.0f : x > 3.0f ? 1.0f : softLimit(x); }
inline float lerp(const float* t, float index) noexcept { const int i = (int) index; const float f = index - (float) i; return t[i] + (t[i + 1] - t[i]) * f; }
inline float semitones(float s) noexcept { return (float) std::exp2((std::floor((s + 128.0f) * 256.0f) / 256.0 - 128.0) / 12.0); }   // a passi di 1/256, come l'originale
struct Ramp { float v, inc; Ramp(float from, float to, int n) noexcept : v(from), inc((to - from) / (float) n) {} float next() noexcept { return v += inc; } };

// tabelle con una formula (controllate con tools/crossmod_tables.js)
struct Waves
{
	std::array<float, 1282> sin {}; std::array<float, 258> in {}, out {}; std::array<std::array<float, 1026>, 6> iq {};
	Waves()
	{
		constexpr double tau = 6.283185307179586;
		for (int i = 0; i < 1282; ++i) sin[(size_t) i] = (float) std::sin(tau * i / 1024);
		for (int i = 0; i < 258; ++i) { const double t = std::clamp(1.04 * i / 257 - .02, 0.0, 1.0) * tau / 4; in[(size_t) i] = (float) (std::sin(t) * std::sqrt(.5)); out[(size_t) i] = (float) (std::cos(t) * std::sqrt(.5)); }
		for (int w = 0; w < 3; ++w) {
			auto val = [&](int i, int q) { double s = 0; const double t = tau * i / 1024; auto add = [&](int k, double g, double p) { s += g * std::sin(k * t + p + q * tau / 4); };
				if (w < 2) add(1, -1, 0); if (w == 1) { add(2, -.5, 0); add(5, .5, 0); } if (w == 2) for (int k = 0; k < 7; ++k) add(k + 1, std::sin(1.123 * k), 1.012 * k); return s; };
			double m = 0; for (int i = 0; i < 1024; ++i) m = std::max({ m, std::abs(val(i, 0)), std::abs(val(i, 1)) });
			for (int q = 0; q < 2; ++q) for (int i = 0; i < 1026; ++i) iq[(size_t) (w * 2 + q)][(size_t) i] = (float) (val(i, q) / m);
		}
	}
};
inline const Waves& waves() { static const Waves w; return w; }

// ---- i sei algoritmi: m modulatore, c portante, p Timbre
inline float diode(float x) noexcept { float d = std::fabs(x) - 0.667f; d += std::fabs(d); d *= d; return 0.04324765822726063f * d * (x > 0.0f ? 1.0f : -1.0f); }
template <int A> inline float algorithm(float m, float c, float p, const Waves& w) noexcept
{
	if constexpr (A == 0) return m * lerp(w.in.data(), p * 256.0f) + c * lerp(w.out.data(), p * 256.0f);
	else if constexpr (A == 1) { const float s = (m + c + m * c * 0.25f) * (0.02f + p); const float x = clampf(s * (2048.0f / (2.25f * 1.02f)), -2048.0f, 2047.99f); const int i = (int) x; const float* t = kFold + 2048 + i; return t[0] + (t[1] - t[0]) * (x - (float) i); }
	else if constexpr (A == 2) { c *= 2.0f; return softLimit((diode(m + c) + diode(m - c)) * (4.0f + p * 24.0f)); }
	else if constexpr (A == 3) { const float r = 4.0f * m * c * (1.0f + p * 8.0f); return r / (1.0f + std::fabs(r)); }
	else if constexpr (A == 4) { auto s = [](float x) { return (int32_t) clampf(x * 32768.0f, -32768.0f, 32767.0f); }; const float x = (float) (int16_t) (s(m) ^ s(c)) / 32768.0f, sum = (m + c) * 0.7f; return sum + (x - sum) * p; }
	else if constexpr (A == 5) {
		const float x = p * 2.995f, am = std::fabs(m), ac = std::fabs(c); const int i = (int) x;
		const float seq[4] { m < c ? m : c, c > 0.05f ? c : m, am > ac ? m : c, am > ac ? am : -ac }; return seq[i] + (seq[i + 1] - seq[i]) * (x - (float) i);
	}
	else return m;
}
template <int A> void pair(float b0, float b1, float p0, float p1, const float* m, const float* c, float* out, int n) noexcept
{
	const auto& w = waves(); const float db = (b1 - b0) / (float) n, dp = (p1 - p0) / (float) n;
	for (int i = 0; i < n; ++i) { const float x = m[i], y = c[i], a = algorithm<A>(x, y, p0, w); out[i] = a + (algorithm<A + 1>(x, y, p0, w) - a) * b0; b0 += db; p0 += dp; }
}
inline void crossmod(int zone, float b0, float b1, float p0, float p1, const float* m, const float* c, float* out, int n) noexcept
{
	using F = void (*)(float, float, float, float, const float*, const float*, float*, int) noexcept;
	static constexpr F table[6] { pair<0>, pair<1>, pair<2>, pair<3>, pair<4>, pair<5> }; table[zone](b0, b1, p0, p1, m, c, out, n);
}
inline float skew(float algo, float p) noexcept { return p * (1.0f + algo * (p - 1.0f)); }
// 0: algoritmi, 1: vocoder; da 0.675 a 0.725 si passa dal modulatore
inline float vocoderAmount(float algo) noexcept { return clampf((algo - 0.7f) * 20.0f + 0.5f, 0.0f, 1.0f); }
// una riga della mappa del pannello: uscita per n coppie di valori
inline void curve(float algo, float timbre, const float* m, const float* c, float* out, int n) noexcept
{
	const float a = std::min(algo * 8.0f, 5.999f), p = skew(algo, timbre), t = vocoderAmount(algo); const int z = (int) a;
	crossmod(z, a - (float) z, a - (float) z, p, p, m, c, out, n); if (t > 0) for (int i = 0; i < n; ++i) out[i] += std::min(2.0f * t, 1.0f) * (m[i] - out[i]);
}

// guadagno con cancello del rumore e saturazione
struct Amp
{
	float level = 0, pre = 0, post = 0;
	static void gains(float drive, float& pr, float& po) noexcept { const float d2 = drive * drive, a = drive * 0.5f, b = d2 * d2 * drive * 24.0f; pr = a + (b - a) * d2; po = 1.0f / softClip(0.33f + drive * (2.0f - drive) * (pr - 0.33f)); }
	void process(float drive, float limit, const float* in, float* out, int n) noexcept
	{
		float pr, po; gains(drive, pr, po); Ramp a(pre, pr, n), b(post, po, n);
		for (int i = 0; i < n; ++i) {
			float s = in[i]; const float e = s * s - level; level += e * (e > 0.0f ? 0.1f : 0.0001f); if (level <= 0.0001f) s *= 10000.0f * level;
			const float x = a.next() * s, y = softClip(x) * b.next(); out[i] = x + (y - x) * limit;
		}
		pre = pr; post = po;
	}
};

// ---- cambi di frequenza: filtri simmetrici di T coefficienti
inline constexpr float kFir6[24] { 7.262130960e-05f, -3.828382434e-04f, -7.839684337e-04f, -1.462434121e-03f, -2.389831909e-03f, -3.521322331e-03f, -4.755181337e-03f, -5.921446989e-03f, -6.783104885e-03f, -7.048302188e-03f, -6.394199409e-03f, -4.501301159e-03f, -1.094835684e-03f, 4.011816173e-03f, 1.087742085e-02f, 1.940276171e-02f, 2.931554935e-02f, 4.017472062e-02f, 5.139574163e-02f, 6.229495212e-02f, 7.214872804e-02f, 8.026214006e-02f, 8.603926526e-02f, 8.904304957e-02f };
inline constexpr float kFir4[24] { -1.503592982e-04f, -2.790068700e-04f, -3.868924795e-04f, -3.221520211e-04f, 6.967215575e-05f, 8.823357070e-04f, 2.050789096e-03f, 3.272426536e-03f, 4.000499774e-03f, 3.547686724e-03f, 1.307759718e-03f, -2.944789209e-03f, -8.766846381e-03f, -1.488313045e-02f, -1.924983354e-02f, -1.939475592e-02f, -1.299624218e-02f, 1.425929210e-03f, 2.389899647e-02f, 5.266651541e-02f, 8.428276207e-02f, 1.141650922e-01f, 1.375021946e-01f, 1.503013486e-01f };
inline constexpr float kFir3[18] { 7.037258286e-05f, 3.133045342e-04f, 8.387856444e-04f, 1.615835717e-03f, 2.304029008e-03f, 2.174858731e-03f, 2.859951820e-04f, -4.011553507e-03f, -1.034565505e-02f, -1.671165010e-02f, -1.942380877e-02f, -1.394603230e-02f, 3.461304086e-03f, 3.381848881e-02f, 7.408431457e-02f, 1.171808754e-01f, 1.536691742e-01f, 1.746213612e-01f };
template <int K, int T> struct Up
{
	static constexpr int N = T / K; float h[K][N] {}, x[N + 512] {};
	explicit Up(const float* half) { for (int k = 0; k < K; ++k) for (int i = 0; i < N; ++i) { const int j = k + i * K; h[k][N - 1 - i] = (float) K * half[j < T / 2 ? j : T - 1 - j]; } }
	void process(const float* in, float* out, int n) noexcept
	{
		std::copy(in, in + n, x + N - 1);
		for (int j = 0; j < n; ++j) for (int k = 0; k < K; ++k) { float s = 0; for (int i = 0; i < N; ++i) s += x[j + i] * h[k][i]; *out++ = s; }
		std::copy(x + n, x + n + N - 1, x);
	}
};
template <int K, int T> struct Down
{
	float h[T] {}, x[T + 512] {};
	explicit Down(const float* half) { for (int i = 0; i < T; ++i) h[i] = half[i < T / 2 ? i : T - 1 - i]; }
	void process(const float* in, float* out, int n) noexcept
	{
		std::copy(in, in + n, x + T - 1);
		for (int j = 0; j < n; j += K) { const float* q = x + j + K - 1; float a = 0, b = 0, c = 0, d = 0; for (int i = 0; i < T; i += 4) { a += q[i] * h[i]; b += q[i + 1] * h[i + 1]; c += q[i + 2] * h[i + 2]; d += q[i + 3] * h[i + 3]; } *out++ = a + b + c + d; }
		std::copy(x + n, x + n + T - 1, x);
	}
};

// ---- oscillatori interni: seno, triangolo, dente di sega, impulso, rumore
struct Osc
{
	float phase = 0, inc, next = 0, lp = 0, hp = 0, triPhase = 0, triNext = 0, triLp = 0, ext = 0, s1 = 0, s2 = 0, hz; bool high = false; uint32_t seed = 0x21;
	explicit Osc(double sr) : inc(100.0f / (float) sr), hz(1.0f / (float) sr) {}
	float render(int shape, float freq, const float* mod, float* out, int n) noexcept
	{
		if (shape == 4) {
			for (int i = 0; i < n; ++i) { seed = seed * 1664525u + 1013904223u; const float e = mod[i] * mod[i] - ext; ext += (e > 0.0f ? 0.01f : 0.0001f) * e; const float g = std::max(1.0f - 32.0f * ext, 0.0f), r = 2.0f * ((float) seed / 4294967296.0f) - 1.0f; out[i] = mod[i] + g * (r - mod[i]); }
			const float g = std::tan(3.14159265f * std::min(freq * hz * 4.0f, 0.49f)), h = 1.0f / (1.0f + g + g * g);
			for (int i = 0; i < n; ++i) { const float y = (out[i] - s1 - g * s1 - s2) * h, bp = g * y + s1; s1 = g * y + bp; const float l = g * bp + s2; s2 = g * bp + l; out[i] = l; }
			return clampf(1000.0f / std::max(freq, 1.0f), 1.0f, 20.0f);
		}
		Ramp r(inc, freq * hz, n);
		if (shape == 0) {
			const auto& t = waves().sin; for (int i = 0; i < n; ++i) { phase += r.next(); if (phase >= 1.0f) phase -= 1.0f; const uint32_t q = (uint32_t) (int64_t) (phase * 4294967296.0f) + (uint32_t) (int64_t) (mod[i] * 0.5f * 4294967296.0f), k = q >> 22; out[i] = t[k] + (t[k + 1] - t[k]) * ((float) (q << 10) / 4294967296.0f); }
			inc = r.v; return 1.0f;
		}
		auto before = [](float t) { return 0.5f * t * t; }; auto after = [](float t) { t = 1.0f - t; return -0.5f * t * t; };
		for (int i = 0; i < n; ++i) {
			float& nx = shape == 1 ? triNext : next; float& ph = shape == 1 ? triPhase : phase; float now = nx; nx = 0.0f; float d = r.next() * (1.0f + mod[i]); if (d <= 0.0f) d = 1.0e-7f; ph += d;
			if (shape == 1 && ! high && ph >= 0.5f) { const float t = (ph - 0.5f) / d; now += before(t); nx += after(t); high = true; }
			if (ph >= 1.0f) { ph -= 1.0f; const float t = ph / d; now -= before(t); nx -= after(t); high = false; }
			if (shape == 1) { nx += ph < 0.5f ? 0.0f : 1.0f; triLp += d * 0.0625f * (128.0f * (now - 0.5f) - triLp); out[i] = triLp; }
			else { nx += ph; if (shape == 2) { lp += 0.3f * (now * 2.0f - 1.0f - lp); out[i] = lp; } else { lp += 0.25f * (hp - now - lp); out[i] = 4.0f * lp; hp = now; } }
		}
		inc = r.v; return shape == 3 ? 0.025f / (0.0002f + inc) : 1.0f;
	}
};

// ---- vocoder
struct Svf2
{
	float f = 0, q = 0, x[2] {}, lp[2] {}, bp[2] {};
	// tipo 0 passa-basso, 1 passa-banda, 2 passa-alto
	template <int M> void process(const float* in, float* out, int n) noexcept
	{
		for (int i = 0; i < n; ++i) { float v = in[i]; for (int k = 0; k < 2; ++k) { lp[k] += f * bp[k]; bp[k] += -q * bp[k] - f * lp[k] + v; if constexpr (M == 1) bp[k] += x[k]; x[k] = v; v = M == 0 ? lp[k] * f : M == 1 ? bp[k] * q : v - lp[k] * f - bp[k] * q; } out[i] = v; }
	}
};
struct Bank
{
	struct Band { Svf2 svf[2]; int dec = 1, group = 0, len = 1, head = 0; float gain = 1, samples[kBlock] {}, delay[260] {}; } band[kBands];
	Down<3, 36> midDown { kFir3 }; Up<3, 36> midUp { kFir3 }; Down<4, 48> lowDown { kFir4 }; Up<4, 48> lowUp { kFir4 }; float tmp[2][kBlock] {};
	Bank()
	{
		for (int i = 0; i < kBands; ++i) {
			auto& b = band[i]; const float* c = kBank[i]; b.dec = (int) c[0]; b.group = b.dec == 12 ? 0 : b.dec == 3 ? 1 : 2; b.gain = c[2]; for (int k = 0; k < 2; ++k) { b.svf[k].f = c[3 + 2 * k]; b.svf[k].q = c[4 + 2 * k]; }
			const int comp = 256 - (int) c[1] * b.dec - (b.group == 0 ? 144 : b.group == 1 ? 24 : 0) - b.dec / 2; b.len = std::max(comp, 0) / b.dec + 1;
		}
	}
	void analyze(const float* in, int n) noexcept
	{
		midDown.process(in, tmp[0], n); lowDown.process(tmp[0], tmp[1], n / 3); const float* src[3] { tmp[1], tmp[0], in };
		for (int i = 0; i < kBands; ++i) { auto& b = band[i]; const int m = n / b.dec; for (int k = 0; k < 2; ++k) { const float* s = k ? b.samples : src[b.group]; if (i == 0) b.svf[k].process<0>(s, b.samples, m); else if (i == kBands - 1) b.svf[k].process<2>(s, b.samples, m); else b.svf[k].process<1>(s, b.samples, m); } for (int j = 0; j < m; ++j) b.samples[j] *= b.gain; }
	}
	void synthesize(float* out, int n) noexcept
	{
		float* buf[3] { tmp[1], tmp[0], out }; std::fill_n(tmp[1], n / 12, 0.0f);
		for (int i = 0; i < kBands; ++i) {
			auto& b = band[i]; const int m = n / b.dec; float* s = buf[b.group]; for (int j = 0; j < m; ++j) { b.delay[b.head] = b.samples[j]; b.head = (b.head + 1) % b.len; s[j] += b.delay[b.head]; }
			if (i + 1 < kBands && band[i + 1].group != b.group) { if (b.group == 0) lowUp.process(tmp[1], tmp[0], m); else midUp.process(tmp[0], out, m); }
		}
	}
};
// la banda del modulatore (con la virgola) che apre la banda i dell'uscita, con Formant
inline float sourceBand(int i, float formant) noexcept { return (float) i * 4.0f * semitones(-48.0f * formant); }
struct Vocoder
{
	Bank mod, car; float sr, env[kBands] {}, peak[kBands] {}, gc[kBands] {}, gv[kBands] {}, limit = 0.5f, bandOut[kBands] {};
	explicit Vocoder(double s) : sr((float) s) {}
	void process(const float* m, const float* c, float* out, float release, float formant, int n) noexcept
	{
		mod.analyze(m, n); car.analyze(c, n);
		float shift = 2.0f * std::fabs(formant - 0.5f); shift *= 2.0f - shift; shift *= 2.0f - shift;
		const float last = kBands - 1.0001f, step = 4.0f * semitones(-48.0f * formant); float f = 80.0f * semitones(-72.0f * release), pos = 0; float g[kBands];
		for (int i = 0; i < kBands; ++i) { const float s = clampf(pos, 0.0f, last); const int k = (int) s; g[i] = peak[k] + (peak[k + 1] - peak[k]) * (s - (float) k); if (pos >= last) g[i] /= 1.0f + pos - last; pos += step; }
		for (int i = 0; i < kBands; ++i) {
			auto& b = car.band[i]; const int k = n / b.dec; const float decay = f / (sr / (float) b.dec); f *= 1.2599f; const bool hold = release > 0.995f; const float up = hold ? 0.0f : decay * 2.0f, down = hold ? 0.0f : decay * 0.5f;
			const float tc = g[i] * shift, tv = 1.0f - shift, dc = (tc - gc[i]) / (float) k, dv = (tv - gv[i]) / (float) k; float a = gc[i], v = gv[i], top = 0, o = 0; const float* x = mod.band[i].samples;
			for (int j = 0; j < k; ++j) { const float e = std::fabs(x[j] * 4.47213595f) - env[i]; env[i] += (e > 0.0f ? up : down) * e; top = std::max(top, env[i]); b.samples[j] *= a + v * env[i]; o = std::max(o, std::fabs(b.samples[j])); v += dv; a += dc; }
			const float e = top - peak[i]; peak[i] += (e > 0.0f ? 0.5f : 0.1f) * e; gc[i] = tc; gv[i] = tv; bandOut[i] += (o - bandOut[i]) * (o > bandOut[i] ? 0.5f : 0.05f);
		}
		car.synthesize(out, n);
		for (int i = 0; i < n; ++i) { const float s = out[i] * 1.96f, e = std::fabs(s) - limit; limit += (e > 0.0f ? 0.05f : 0.001f) * e; out[i] = softLimit(s * (limit <= 1.0f ? 1.0f : 1.0f / limit) * 0.8f); }
	}
};

// ---- spostatore di frequenza
struct Hilbert
{
	float x[17] {}, y[17] {};
	void process(float in, float& i, float& q) noexcept { float v[2] { in, in }; for (int k = 0; k < 17; ++k) { float& s = v[k & 1]; const float o = -kPoles[k] * (s - y[k]) + x[k]; x[k] = s; y[k] = o; s = o; } i = v[0]; q = v[1]; }
};
// Hz dello spostamento per Algo da 0 a 1, con l'oscillatore interno
inline float shiftHz(float a) noexcept { const float f = 2.0f * std::fabs(a - 0.5f); return (a >= 0.5f ? 1.0f : -1.0f) * (f <= 0.4f ? f * f * f * 62.5f : 4.0f * semitones(180.0f * (f - 0.4f))); }

struct Params { float drive[2] { 0, 0 }, algo = 0, timbre = 0, freq = 110; int source = 0; };   // drive = guadagni; in Shift feedback e quantita'. source: 0 esterna, poi seno, triangolo, dente

class Core
{
public:
	explicit Core(double sr) : xosc(sr), vosc(sr), voc(sr), hz(1.0f / (float) sr) {}
	void seed(uint32_t s) noexcept { vosc.seed = s; }
	const Vocoder& vocoder() const noexcept { return voc; }
	// segnali che entrano nell'algoritmo, dell'ultimo blocco
	float tapMod[kBlock] {}, tapCar[kBlock] {};
	void process(const float* carIn, const float* modIn, float* out, const Params& p, bool shift) noexcept { if (shift) shifter(carIn, modIn, out, p); else cross(carIn, modIn, out, p); prev = p; }

private:
	void cross(const float* carIn, const float* modIn, float* out, const Params& p) noexcept
	{
		constexpr int n = kBlock; const float amount = vocoderAmount(p.algo); float car[n], mod[n], pm[n], tmp[n];
		amp[0].process(p.drive[0], 1.0f - amount, carIn, car, n); amp[1].process(p.drive[1], 1.0f - amount, modIn, mod, n);
		if (p.source) {
			std::copy_n(car, n, pm); const bool x = amount < 0.5f, v = amount > 0.0f; const float bal = std::min(amount * 2.0f, 1.0f);
			if (x) { xosc.render(p.source - 1, p.freq, pm, car, n); for (auto& s : car) s *= 0.5f; }
			if (v) { const float g = vosc.render(p.source + 1, p.freq, pm, tmp, n); for (int i = 0; i < n; ++i) car[i] = x ? car[i] + (tmp[i] * g - car[i]) * bal : tmp[i] * g; }
		}
		std::copy_n(car, n, tapCar); std::copy_n(mod, n, tapMod);
		if (amount < 0.5f) {
			float a[n * kOver], b[n * kOver]; upC.process(car, a, n); upM.process(mod, b, n);
			const float now = std::min(p.algo * 8.0f, 5.999f), was = std::min(prev.algo * 8.0f, 5.999f); const int z = (int) now; const float f = now - (float) z;
			crossmod(z, z == (int) was ? was - (float) z : f, f, skew(prev.algo, prev.timbre), skew(p.algo, p.timbre), b, a, a, n * kOver); down.process(a, out, n * kOver);
		} else { const float r = clampf(4.0f * (p.algo - 0.75f), 0.0f, 1.0f); voc.process(mod, car, out, r * (2.0f - r), p.timbre, n); }
		if (const float t = 2.0f * (amount < 0.5f ? amount : 1.0f - amount); t != 0.0f) for (int i = 0; i < n; ++i) out[i] += t * (mod[i] - out[i]);
	}
	void shifter(const float* carIn, const float* modIn, float* out, const Params& p) noexcept
	{
		constexpr int n = kBlock; const auto& w = waves(); float ci[n], cq[n];
		if (p.source) {
			const float f = clampf(shiftHz(p.algo) * hz, -0.25f, 0.25f), sh = (float) (p.source - 1) * 0.5f; Ramp fr(qFreq, f, n), sr(qShape, sh, n); qFreq = f; qShape = sh;
			for (int i = 0; i < n; ++i) { qPhase += fr.next(); if (qPhase <= 0.0f) qPhase += 1.0f; else if (qPhase >= 1.0f) qPhase -= 1.0f; const float s = sr.next() * 1.9999f; const int k = (int) s; const float x = qPhase * 1024.0f; auto at = [&](int c) { const float a = lerp(w.iq[(size_t) (2 * k + c)].data(), x); return a + (lerp(w.iq[(size_t) (2 * k + 2 + c)].data(), x) - a) * (s - (float) k); }; ci[i] = at(0); cq[i] = at(1); }
		} else {
			Ramp ph(prev.algo, p.algo, n);
			for (int i = 0; i < n; ++i) { float a, b; hc.process(carIn[i], a, b); const float g = clampf(ph.next(), 0.0f, 1.0f) * 1024.0f, s = lerp(w.sin.data(), g), c = lerp(w.sin.data() + 256, g); ci[i] = s * a + c * b; cq[i] = s * b - c * a; }
		}
		Ramp mix(prev.timbre, p.timbre, n), fb(prev.drive[0], p.drive[0], n), wet(prev.drive[1], p.drive[1], n);
		for (int i = 0; i < n; ++i) {
			const float t = clampf(mix.next(), 0.0f, 1.0f), in = modIn[i] + (p.source ? carIn[i] : 0.0f); float a = fb.next(); a *= 2.0f - a; a *= 2.0f - a;
			const float lim = 1.0f + 2.0f * (t - 0.5f) * (t - 0.5f), m = in + a * (softClip(in + lim * feedback * a) - in); float mi, mq; hm.process(m, mi, mq);
			const float x = ci[i] * mi, y = cq[i] * mq; float o = (x - y) * lerp(w.in.data(), t * 256.0f) + (x + y) * lerp(w.out.data(), t * 256.0f);
			feedback += 0.2f * (o - feedback); o += (1.0f - wet.next()) * (in - o); out[i] = clampf(o, -1.0f, 1.0f); tapMod[i] = in; tapCar[i] = ci[i];
		}
	}
	Params prev; Amp amp[2]; Osc xosc, vosc; Vocoder voc; Hilbert hc, hm; Up<6, 48> upC { kFir6 }, upM { kFir6 }; Down<6, 48> down { kFir6 };
	float hz, qPhase = 0, qFreq = 0, qShape = 0, feedback = 0;
};
}
