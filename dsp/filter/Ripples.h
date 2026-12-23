// Modello analogico del filtro a quattro celle 2164 (uscite BP2, LP2, LP4), riscritto senza le librerie di VCV Rack.
// Da "ripples.hpp", "aafilter.hpp" e "sos.hpp": Copyright (C) 2020 Tyler Coy (Alright Devices), GNU GPL v3 o successiva;
// scala dei livelli dal port per Max di Volker Boehm (2020), GNU GPL v3 o successiva.
// Versione modificata, 2026: solo le uscite che servono, un vettore SSE minimo, tabelle generate dal sorgente originale.
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
// version. It comes WITHOUT ANY WARRANTY. See <https://www.gnu.org/licenses/>.
#pragma once
#include <algorithm>
#include <cmath>
#if defined(__SSE2__) || defined(_M_X64)
 #include <emmintrin.h>
 #define CEX_SSE 1
#endif

namespace ripples {
#if CEX_SSE
struct F4 { __m128 v; F4() : v(_mm_setzero_ps()) {} F4(__m128 x) : v(x) {} F4(float x) : v(_mm_set1_ps(x)) {} F4(float a, float b, float c, float d) : v(_mm_setr_ps(a, b, c, d)) {}
	float get(int i) const { alignas(16) float q[4]; _mm_store_ps(q, v); return q[i]; } };
inline F4 operator+(F4 a, F4 b) { return _mm_add_ps(a.v, b.v); }
inline F4 operator-(F4 a, F4 b) { return _mm_sub_ps(a.v, b.v); }
inline F4 operator*(F4 a, F4 b) { return _mm_mul_ps(a.v, b.v); }
inline F4 operator/(F4 a, F4 b) { return _mm_div_ps(a.v, b.v); }
inline F4 clamp(F4 x, float a, float b) { return _mm_min_ps(_mm_max_ps(x.v, _mm_set1_ps(a)), _mm_set1_ps(b)); }
inline F4 shiftIn(F4 x, float first) { return _mm_move_ss(_mm_shuffle_ps(x.v, x.v, _MM_SHUFFLE(2, 1, 0, 3)), _mm_set_ss(first)); }   // (first, x0, x1, x2)
#else
struct F4 { float v[4]; F4(float x = 0) : v { x, x, x, x } {} F4(float a, float b, float c, float d) : v { a, b, c, d } {} float get(int i) const { return v[i]; } };
template <typename Op> F4 each(F4 a, F4 b, Op f) { return { f(a.v[0], b.v[0]), f(a.v[1], b.v[1]), f(a.v[2], b.v[2]), f(a.v[3], b.v[3]) }; }
inline F4 operator+(F4 a, F4 b) { return each(a, b, [](float x, float y) { return x + y; }); }
inline F4 operator-(F4 a, F4 b) { return each(a, b, [](float x, float y) { return x - y; }); }
inline F4 operator*(F4 a, F4 b) { return each(a, b, [](float x, float y) { return x * y; }); }
inline F4 operator/(F4 a, F4 b) { return each(a, b, [](float x, float y) { return x / y; }); }
inline F4 clamp(F4 x, float a, float b) { return each(x, 0, [=](float q, float) { return std::min(std::max(q, a), b); }); }
inline F4 shiftIn(F4 x, float first) { return { first, x.v[0], x.v[1], x.v[2] }; }
#endif

struct Cascade { float rate; int factor, sections; float c[7][5]; };      // b0 b1 b2 a1 a2
inline constexpr Cascade kCascades[] {
	{ 768000.0f, 1, 1, { { 1.83197956e-02f, 3.66063440e-02f, 1.83197956e-02f, -1.60702602e+00f, 6.80271956e-01f } } },
	{ 705600.0f, 1, 1, { { 2.13438638e-02f, 4.26550556e-02f, 2.13438638e-02f, -1.57253460e+00f, 6.57877382e-01f } } },
	{ 384000.0f, 1, 1, { { 6.09620331e-02f, 1.21896769e-01f, 6.09620331e-02f, -1.22760212e+00f, 4.71422957e-01f } } },
	{ 352800.0f, 1, 1, { { 6.99874107e-02f, 1.39948456e-01f, 6.99874107e-02f, -1.16347041e+00f, 4.43393682e-01f } } },
	{ 192000.0f, 1, 1, { { 1.74603587e-01f, 3.49188678e-01f, 1.74603587e-01f, -5.65216145e-01f, 2.63611998e-01f } } },
	{ 176400.0f, 1, 1, { { 1.95938020e-01f, 3.91858763e-01f, 1.95938020e-01f, -4.62313019e-01f, 2.46047822e-01f } } },
	{ 96000.0f, 2, 4, { { 1.61637850e-04f, 2.48564833e-04f, 1.61637850e-04f, -1.55379599e+00f, 6.19242969e-01f },
		{ 1.00000000e+00f, -3.56106191e-03f, 1.00000000e+00f, -1.52397985e+00f, 7.01779035e-01f },
		{ 1.00000000e+00f, -7.04269454e-01f, 1.00000000e+00f, -1.49925562e+00f, 8.20191196e-01f },
		{ 1.00000000e+00f, -9.36222412e-01f, 1.00000000e+00f, -1.51854586e+00f, 9.39911675e-01f } } },
	{ 88200.0f, 2, 4, { { 2.14361684e-04f, 3.44618768e-04f, 2.14361684e-04f, -1.51452462e+00f, 5.91486912e-01f },
		{ 1.00000000e+00f, 1.79381294e-01f, 1.00000000e+00f, -1.47183116e+00f, 6.80568376e-01f },
		{ 1.00000000e+00f, -5.38705333e-01f, 1.00000000e+00f, -1.43146550e+00f, 8.07687680e-01f },
		{ 1.00000000e+00f, -7.87002288e-01f, 1.00000000e+00f, -1.44140131e+00f, 9.35689662e-01f } } },
	{ 48000.0f, 3, 6, { { 1.96007199e-04f, 3.15285921e-04f, 1.96007199e-04f, -1.49750952e+00f, 5.79487424e-01f },
		{ 1.00000000e+00f, 1.64502383e-01f, 1.00000000e+00f, -1.43900370e+00f, 6.63196513e-01f },
		{ 1.00000000e+00f, -5.92180251e-01f, 1.00000000e+00f, -1.36241892e+00f, 7.75058824e-01f },
		{ 1.00000000e+00f, -9.07488127e-01f, 1.00000000e+00f, -1.30223398e+00f, 8.69165582e-01f },
		{ 1.00000000e+00f, -1.04177534e+00f, 1.00000000e+00f, -1.26951947e+00f, 9.34679234e-01f },
		{ 1.00000000e+00f, -1.09276235e+00f, 1.00000000e+00f, -1.26454687e+00f, 9.80322986e-01f } } },
	{ 44100.0f, 3, 7, { { 2.33467524e-04f, 3.85146244e-04f, 2.33467524e-04f, -1.46779940e+00f, 5.59300587e-01f },
		{ 1.00000000e+00f, 2.84344987e-01f, 1.00000000e+00f, -1.39743012e+00f, 6.47280334e-01f },
		{ 1.00000000e+00f, -4.81735913e-01f, 1.00000000e+00f, -1.30466696e+00f, 7.63828718e-01f },
		{ 1.00000000e+00f, -8.14458422e-01f, 1.00000000e+00f, -1.22921466e+00f, 8.60153843e-01f },
		{ 1.00000000e+00f, -9.63424410e-01f, 1.00000000e+00f, -1.18164620e+00f, 9.24279595e-01f },
		{ 1.00000000e+00f, -1.03102512e+00f, 1.00000000e+00f, -1.15782377e+00f, 9.63657309e-01f },
		{ 1.00000000e+00f, -1.05757483e+00f, 1.00000000e+00f, -1.15253824e+00f, 9.89272846e-01f } } },
	{ 24000.0f, 5, 4, { { 9.93374792e-04f, 1.81504524e-03f, 9.93374792e-04f, -1.28123502e+00f, 4.43830055e-01f },
		{ 1.00000000e+00f, 9.69736619e-01f, 1.00000000e+00f, -1.14056361e+00f, 5.73274737e-01f },
		{ 1.00000000e+00f, 3.23593812e-01f, 1.00000000e+00f, -9.84074266e-01f, 7.48267989e-01f },
		{ 1.00000000e+00f, 4.69137219e-02f, 1.00000000e+00f, -9.17508757e-01f, 9.16260523e-01f } } },
	{ 22050.0f, 6, 4, { { 6.47358611e-04f, 1.15520581e-03f, 6.47358611e-04f, -1.35050917e+00f, 4.84676642e-01f },
		{ 1.00000000e+00f, 7.82770646e-01f, 1.00000000e+00f, -1.24212580e+00f, 6.01760550e-01f },
		{ 1.00000000e+00f, 9.46030879e-02f, 1.00000000e+00f, -1.12297856e+00f, 7.63193697e-01f },
		{ 1.00000000e+00f, -1.84341946e-01f, 1.00000000e+00f, -1.08165394e+00f, 9.20980215e-01f } } },
	{ 12000.0f, 10, 3, { { 3.42306291e-03f, 6.53522273e-03f, 3.42306291e-03f, -1.13209947e+00f, 3.65774415e-01f },
		{ 1.00000000e+00f, 1.42136933e+00f, 1.00000000e+00f, -9.55595652e-01f, 5.55195466e-01f },
		{ 1.00000000e+00f, 1.05842861e+00f, 1.00000000e+00f, -8.35474882e-01f, 8.34840828e-01f } } },
	{ 11025.0f, 11, 3, { { 3.26702718e-03f, 6.22983576e-03f, 3.26702718e-03f, -1.14130758e+00f, 3.70354990e-01f },
		{ 1.00000000e+00f, 1.40863044e+00f, 1.00000000e+00f, -9.69538649e-01f, 5.57917370e-01f },
		{ 1.00000000e+00f, 1.03994151e+00f, 1.00000000e+00f, -8.54328717e-01f, 8.35728285e-01f } } },
	{ 8000.0f, 15, 3, { { 3.42306291e-03f, 6.53522273e-03f, 3.42306291e-03f, -1.13209947e+00f, 3.65774415e-01f },
		{ 1.00000000e+00f, 1.42136933e+00f, 1.00000000e+00f, -9.55595652e-01f, 5.55195466e-01f },
		{ 1.00000000e+00f, 1.05842861e+00f, 1.00000000e+00f, -8.35474882e-01f, 8.34840828e-01f } } },
};

struct Sos
{
	void init(const Cascade& c) { n = c.sections; k = c.c; for (auto& r : x) for (auto& q : r) q = F4(); }
	F4 process(F4 in)
	{
		for (int i = 0; i < n; ++i) {
			x[i][2] = x[i][1]; x[i][1] = x[i][0]; x[i][0] = in; const float* c = k[i];
			in = F4(c[0]) * x[i][0] + F4(c[1]) * x[i][1] + F4(c[2]) * x[i][2] - F4(c[3]) * x[i + 1][0] - F4(c[4]) * x[i + 1][1];
		}
		x[n][2] = x[n][1]; x[n][1] = x[n][0]; x[n][0] = in;
		return in;
	}
	int n = 0; const float (*k)[5] = nullptr; F4 x[8][3];
};

// costanti del circuito, usate anche per disegnare la risposta
inline constexpr double kPi = 3.14159265358979323846;
inline const float kFreqVolts = std::log2(20000.0f / 20.0f);
inline constexpr float kCellR = 33e3f, kCellRC = (float) (1.0 / (2.0 * kPi * 20000.0)), kInputGain = 33e3f / 100e3f, kSelfMod = 0.01f;
inline constexpr float kFeedback = 1e3f / 23e3f, kFeedforward = 1e3f / 301e3f, kFeedforwardR = 301e3f, kFeedforwardC = 220e-9f;
inline constexpr float kResAmpR = 47e3f, kResAmpC = 560e-12f, kOutLP2 = -100e3f / 39e3f * 0.1f, kOutLP4 = -100e3f / 33e3f * 0.1f, kOutBP2 = kOutLP2;
inline constexpr float kThermal = 8.617333262145e-5f * (40.0f + 273.15f);

// corrente di controllo della risonanza: manopola 0..1 e modulazione in volt
inline float resonanceCurrent(float knob, float volts)
{
	constexpr float rfb = kResAmpR, rc = 22e3f, rp = 62e3f; const float vp = knob * 12.0f;
	const float vout = std::max(-(volts * rfb / rc + vp * rfb / rp), -10.0f);
	constexpr float nrc = rp * rfb, nrp = rc * rfb, nrfb = rc * rp;
	const float vneg = (volts * nrc + vp * nrp + vout * nrfb) / (nrc + nrp + nrfb);
	return std::max((vneg - vout) / rfb, 0.0f);
}

class Engine
{
public:
	void prepare(double sampleRate)
	{
		const float sr = (float) sampleRate; const Cascade* c = kCascades; while (c->rate > sr && c->rate > 8000.0f) ++c;
		table = c; factor = c->factor; step = 1.0f / sr / (float) factor;
		const float over = sr * (float) factor, ampR = 33e-3f * (20.0f * std::log10(2.0f)) * 100e3f;
		auto cut = [](float r, float cap) { return (float) (1.0 / (2.0 * kPi * r * cap)); };
		const F4 f(cut(kFeedforwardR, kFeedforwardC), cut(ampR, 560e-12f), cut(kResAmpR, kResAmpC), cut(47e3f, 560e-12f));
		rc = F4(2.0f) / (F4((float) (2.0 * kPi)) * (f / F4(over)));
		reset();
	}
	void reset() { up.init(*table); down.init(*table); cell = F4(); rx = F4(); ry = F4(); }
	// in: audio (1 = 10 volt), pitch: ottave rispetto a 20 kHz, res: manopola 0..1, resVolts: modulazione
	void tick(float in, float pitch, float res, float resVolts, float& bp2, float& lp2, float& lp4)
	{
		F4 q = F4(in, std::min(pitch, 0.0f), resonanceCurrent(res, resVolts), 0.0f) * F4((float) factor), out;
		for (int i = 0; i < factor; ++i) out = down.process(core(up.process(i == 0 ? q : F4())));
		bp2 = out.get(0); lp2 = out.get(1); lp4 = out.get(2);
	}
private:
	static float ota(float vi, float current)              // coppia differenziale: tangente iperbolica approssimata
	{
		const float lim = 2.0f * std::sqrt(3.0f), z = std::clamp(vi / (2 * kThermal), -lim, lim), z2 = z * z, q = 12.0f + z2;
		return current * (12.0f * z * q / (36.0f * z2 + q * q));
	}
	F4 core(F4 in)
	{
		const F4 y = (in + rx - ry * (F4(1.0f) - rc)) / (F4(1.0f) + rc); rx = in; ry = y;
		alignas(16) float ctl[4]; for (int i = 0; i < 4; ++i) ctl[i] = 0; store(ry, ctl); const float hp = (rx - ry).get(0), audio = in.get(0) * kInputGain;
		const F4 speed(-std::exp2(ctl[1]) / kCellRC);
		auto slope = [&](F4 v) {
			const F4 sum = shiftIn(v, audio + kCellR * ota(hp * kFeedforward - v.get(3) * kFeedback, ctl[2])) + v;
			return speed * sum * (F4(1.0f) + sum * F4(kSelfMod));
		};
		const F4 k1 = slope(cell), k2 = slope(cell + k1 * F4(step) / F4(2.0f));
		cell = clamp(cell + F4(step) * k2, -10.6f, 10.6f);
		alignas(16) float c[4]; store(cell, c);
		return { (c[0] + c[1]) * kOutBP2, c[1] * kOutLP2, c[3] * kOutLP4, 0.0f };
	}
	static void store(F4 x, float* q)
	{
#if CEX_SSE
		_mm_storeu_ps(q, x.v);
#else
		for (int i = 0; i < 4; ++i) q[i] = x.v[i];
#endif
	}
	const Cascade* table = kCascades; Sos up, down; int factor = 1; float step = 1.0f / 48000.0f; F4 cell, rc, rx, ry;
};
}
