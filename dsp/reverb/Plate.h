// Modello "Classic" di Cex Reverb: quattro diffusori all-pass, poi un anello di 2 x (2 all-pass + 1 ritardo),
// topologia di Griesinger descritta da Dattorro. Riscritto da reverb.h, fx_engine.h e cosine_oscillator.h:
// Copyright 2014 Emilie Gillet; versione per Max (vb.mi.verb~): Copyright 2019 Volker Boehm. Licenza MIT:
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
// A 44,1 e 48 kHz e' campione per campione l'originale. Differenze: sopra i 70 kHz i ritardi si allungano, cosi' la
// stanza resta la stessa; le manopole sono smussate; cambiare la velocita' degli LFO non fa piu' ripartire la fase.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace plate {
inline constexpr int kLengths[] { 150, 214, 319, 527, 2182, 2690, 4501, 2525, 2197, 6312 };
inline int factorFor(double sr) { return sr > 140000 ? 4 : sr > 70000 ? 2 : 1; }

// coseno 0..1 ricorsivo, un valore ogni 32 campioni
struct Osc
{
	double y1 = 0, y0 = .5, c = 2;
	static double coeff(double f)
	{
		double sign = 16.0; f -= .25;
		if (f < 0) f = -f; else if (f > .5) f -= .5; else sign = -16.0;
		return sign * f * (1.0 - 2.0 * f);
	}
	void start(double f) { c = coeff(f); y1 = c * .25; y0 = .5; }
	// velocita' nuova, stessa fase
	void change(double f)
	{
		const double n = coeff(f); if (n == c) return;
		const double w = std::acos(std::clamp(c * .5, -1.0, 1.0)), v = std::acos(std::clamp(n * .5, -1.0, 1.0)), co = 2 * y0, si = w > 1e-9 ? (2 * y1 - co * std::cos(w)) / std::sin(w) : 0.0, a = std::max(1e-9, std::hypot(co, si));
		y0 = .5 * co / a; y1 = .5 * (co * std::cos(v) + si * std::sin(v)) / a; c = n;
	}
	double value() const { return y1 + .5; }
	void next() { const double t = y0; y0 = c * y0 - y1; y1 = t; }
};

class Engine
{
public:
	void prepare(double sampleRate)
	{
		sr = sampleRate; F = factorFor(sr); buf.assign((size_t) (32768 * F), 0); mask = 32768 * F - 1; wp = 0;
		for (int i = 0, b = 0; i < 10; ++i) { len[i] = kLengths[i] * F; base[i] = b; b += len[i] + 1; }
		lp1 = lp2 = a1 = a2 = b1 = b2 = 0; dif = .625; first = true; sm = 1 - std::exp(-1 / (.01 * sr));
	}
	// time 0..1.25, diffusion e damp 0..1, cut 0..1, velocita' in Hz
	void set(double time, double diffusion, double damp, double cut, double rate, bool freeze)
	{
		const double lp = std::clamp(1.01 - damp, 0.0, 1.0), hp = std::clamp(1 - cut * cut, 0.0, 1.0);
		to = { freeze ? 1.0 : std::clamp(time, 0.0, 1.25), freeze ? 1.0 : adapt(lp), F == 1 ? hp : std::pow(hp, 1.0 / F), freeze ? 0.0 : .2 }; difTo = std::clamp(diffusion, 0.0, 1.0);
		const double f1 = rate / sr * 32.0, f2 = .6 * rate / sr * 32.0;
		if (first) { now = to; osc[0].start(f1); osc[1].start(f2); first = false; } else { osc[0].change(f1); osc[1].change(f2); }
	}
	void jumpDiffusion() { dif = difTo; }
	void wipe() noexcept { std::fill(buf.begin(), buf.end(), (int16_t) 0); lp1 = lp2 = a1 = a2 = b1 = b2 = 0; }
	void tick(double inL, double inR, double& outL, double& outR) noexcept
	{
		for (size_t i = 0; i < 4; ++i) if (now[i] != to[i]) { now[i] += (to[i] - now[i]) * sm; if (std::abs(now[i] - to[i]) < 1e-7) now[i] = to[i]; }
		dif += .005 / F * (difTo - dif); const double k = dif, rt = now[0], lp = now[1], hp = now[2];
		if (--wp < 0) wp += 32768 * F;
		if ((wp & 31) == 0) { osc[0].next(); osc[1].next(); }
		const double l1 = osc[0].value(), l2 = osc[1].value();
		double x = glide(0, 10.0 * F + 80.0 * F * l1); put(0, 100 * F, x);
		x = (inL + inR) * now[3];
		for (int i = 0; i < 4; ++i) x = pass(i, x, k);
		const double ap = x;
		x += glide(9, 6211.0 * F + 100.0 * F * l2) * rt; lp1 += lp * (x - lp1); x = pass(4, lp1, -k); x = pass(5, x, k); put(6, 0, x); outL = cut(2 * x, a1, a2, hp);
		x = ap + get(6, len[6] - 1) * rt; lp2 += lp * (x - lp2); x = pass(7, lp2, k); x = pass(8, x, -k); put(9, 0, x); outR = cut(2 * x, b1, b2, hp);
		outL = soft(outL); outR = soft(outR);
	}
private:
	double adapt(double c) const { return F == 1 ? c : 1 - std::pow(1 - c, 1.0 / F); }
	static double soft(double x) { const double q = x * x; return x * ((27.0 + q) / (27.0 + 9.0 * q)); }
	static double cut(double x, double& s1, double& s2, double c) { s2 = s2 * c + x - s1; s1 = x; if (std::abs(s2) < 1e-30) s2 = 0; return s2; }
	double get(int d, int o) const noexcept { return (double) buf[(size_t) ((wp + base[d] + o) & mask)] / 32768.0; }
	void put(int d, int o, double v) noexcept { buf[(size_t) ((wp + base[d] + o) & mask)] = (int16_t) std::clamp((int32_t) std::clamp(v * 32768.0, -2.0e9, 2.0e9), -32768, 32767); }
	double glide(int d, double o) const noexcept { const int i = (int) o; const double a = get(d, i), b = get(d, i + 1); return a + (b - a) * (o - i); }
	double pass(int d, double x, double k) noexcept { const double r = get(d, len[d] - 1); x += r * k; put(d, 0, x); return x * -k + r; }
	std::vector<int16_t> buf; int F = 1, wp = 0, mask = 32767, len[10] {}, base[10] {};
	Osc osc[2]; double sr = 48000, sm = .002, lp1 = 0, lp2 = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, dif = .625, difTo = .625; std::array<double, 4> now {}, to {}; bool first = true;
};
}
