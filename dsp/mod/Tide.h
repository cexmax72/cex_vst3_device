// Tide: onde di marea a quattro uscite. Riscrittura, alla frequenza di controllo, del generatore di Tides 2:
// tides2/poly_slope_generator, ramp_generator, ramp_shaper (licenza MIT, (c) Emilie Gillet). Solo il campo lento.
#pragma once
#include "ModTables.h"
#include <algorithm>
#include <cmath>

namespace cexmod {
class Tide
{
public:
	struct Set { double hz = 1, shape = .5, slope = .5, smooth = .5, shift = .5; int cycle = 1, outs = 2; };      // cycle: AD, Loop, AR. outs: Gates, Ampl, Phase, Freq
	// un campione. rate = frequenza di controllo, ratio = quanti campioni audio dura. ramp: fase della DAW con Sync, altrimenti -1
	void tick(const Set& s, double rate, int ratio, bool gate, bool rising, double ramp, double* out) noexcept
	{
		const auto slide = [this](float& a, double t) { a = first ? (float) t : a + .1f * ((float) t - a); };
		slide(shape, s.shape); slide(slope, s.slope); slide(smooth, s.smooth); slide(shift, s.shift); first = false;
		const float f0 = (float) std::min(s.hz / rate, .25), fa = f0 / (float) ratio; float pw = slope; if (pw < .5f) pw = .5f + .6f * (pw - .5f) / (std::fabs(pw - .5f) + .1f); pw = std::clamp(pw, 0.0f, 1.0f);
		const float hs = 3 + std::fabs(pw - .5f) * 5, amt = std::fabs(shape - .5f) * 2, att = tame(fa, hs, 16), sh = (.5f + (shape - .5f) * att) * 5.9999f + 5, sf = 2 * shift - 1; float sm = smooth; if (sm > .5f) sm = .5f + (sm - .5f) * tame(fa, hs * (3 + amt * att * 5), 12);
		const float fold = std::max(2 * (sm - .5f), 0.0f); const int row = (int) sh; const float rf = sh - (float) row; const int16_t* t = tab::slopes + row * 1025; const bool loop = s.cycle == 1, freq = s.outs == 3, multi = freq || (s.outs == 2 && s.cycle == 2);
		if (freq) { const float v = shift * 21 - .5f; q = std::clamp((int) (v + (v > (float) q ? -.05f : .05f) + .5f), 0, 20); }
		float cpw[4]; for (int j = 0; j < 4; ++j) cpw[j] = pw + (sf > 0 ? 1 - pw : pw) * sf / 3 * (float) j;
		step(s, f0, multi ? 4 : 1, multi && ! freq ? cpw : nullptr, pw, gate, rising, ramp, freq);
		const float g = loop ? .2f : .125f; float o[4];
		if (s.outs == 0) {
			const float raw = slopeOf(s.cycle, ph[0], 0, fr[0], pw); o[0] = foldIt(loop, shaper[0].shape(s.cycle, raw, t, rf), fold) * sf * g; o[1] = shaper[1].shape(s.cycle, raw, tab::slopes + 8200, 0); if (loop) o[1] = 2 * o[1] - 1;
			o[2] = s.cycle == 2 ? ph[0] >= .5f : ph[0] >= pw; o[3] = loop ? ph[0] < std::min(.5f, 96.0f * fr[0] / (float) ratio) : ph[0] >= 1;
		} else if (s.outs == 1) {
			const float v = foldIt(loop, shaper[0].shape(s.cycle, slopeOf(s.cycle, ph[0], 0, fr[0], pw), t, rf), fold) * (sf < 0 ? -1.0f : 1.0f) * g, at = std::fabs(sf * 5.1f); for (int j = 0; j < 4; ++j) o[j] = v * std::max(1 - std::fabs((float) (j + 1) - at), 0.0f);
		} else {
			float shiftBy = 0; for (int j = 0; j < 4; ++j) { const int k = multi ? j : 0; o[j] = foldIt(loop, shaper[j].shape(s.cycle, slopeOf(s.cycle, ph[k], freq ? 0 : shiftBy, fr[k], s.cycle == 0 && ! freq ? cpw[j] : pw), t, rf), fold) * g; shiftBy -= sf * .25f; }
		}
		if (sm < .5f) { float r = sm * 2; r *= r; r *= r; const int n = s.outs == 0 ? 1 : 4; for (int j = 0; j < n; ++j) { const float a = fr[freq ? j : 0] / (float) ratio * .5f, c = 1 - std::pow(1 - (a + (1 - a) * r), (float) ratio); lp[j][0] += c * (o[j] - lp[j][0]); lp[j][1] += c * (lp[j][0] - lp[j][1]); o[j] = lp[j][1]; } }
		else for (int j = 0; j < 4; ++j) lp[j][0] = lp[j][1] = o[j];
		for (int j = 0; j < 4; ++j) out[j] = std::clamp((double) o[j], -1.0, 1.0);
	}
private:
	struct Ratio { float r; int q; };
	static const Ratio* ratios(int i) noexcept
	{
		static constexpr Ratio t[21][4] {
			{ { 1, 1 }, { .5f, 2 }, { .25f, 4 }, { .125f, 8 } }, { { 1, 1 }, { .5f, 2 }, { 1 / 3.0f, 3 }, { .2f, 5 } }, { { 1, 1 }, { .5f, 2 }, { 1 / 3.0f, 3 }, { .25f, 4 } }, { { 1, 1 }, { 2 / 3.0f, 3 }, { .5f, 2 }, { .25f, 4 } }, { { 1, 1 }, { 2 / 3.0f, 3 }, { .5f, 2 }, { 1 / 3.0f, 3 } },
			{ { 1, 1 }, { .75f, 4 }, { 2 / 3.0f, 3 }, { .5f, 2 } }, { { 1, 1 }, { .8f, 5 }, { 2 / 3.0f, 3 }, { .5f, 2 } }, { { 1, 1 }, { .8f, 5 }, { .75f, 4 }, { .5f, 2 } }, { { 1, 1 }, { .8f, 5 }, { .75f, 4 }, { 2 / 3.0f, 3 } }, { { 1, 1 }, { 10 / 11.0f, 11 }, { 6 / 7.0f, 7 }, { .8f, 5 } }, { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 } }, { { 1, 1 }, { 12 / 11.0f, 11 }, { 8 / 7.0f, 7 }, { 1.2f, 5 } },
			{ { 1, 1 }, { 1.25f, 4 }, { 4 / 3.0f, 3 }, { 1.5f, 2 } }, { { 1, 1 }, { 1.25f, 4 }, { 4 / 3.0f, 3 }, { 2, 1 } }, { { 1, 1 }, { 1.25f, 4 }, { 1.5f, 2 }, { 2, 1 } }, { { 1, 1 }, { 4 / 3.0f, 3 }, { 1.5f, 2 }, { 2, 1 } }, { { 1, 1 }, { 1.5f, 2 }, { 2, 1 }, { 3, 1 } }, { { 1, 1 }, { 1.5f, 2 }, { 2, 1 }, { 4, 1 } }, { { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 } }, { { 1, 1 }, { 2, 1 }, { 3, 1 }, { 5, 1 } }, { { 1, 1 }, { 2, 1 }, { 4, 1 }, { 8, 1 } } };
		return t[i];
	}
	static float tame(float f, float harmonics, float order) noexcept { f *= harmonics; const float m = .5f / order, a = std::clamp(1 - (f - m) / (.5f - m), 0.0f, 1.0f); return a * a * a; }
	static float read(const float* t, float i) noexcept { i = std::clamp(i, 0.0f, 1.0f) * 1024; const int k = (int) i; return t[k] + (t[k + 1] - t[k]) * (i - (float) k); }
	static float foldIt(bool loop, float u, float a) noexcept { if (loop) { const float b = 2 * u - 1; return 5 * (a > 0 ? b + (read(tab::bipolarFold, .5f + b * (.03f + .46f * a)) - b) * a : b); } return 8 * (a > 0 ? u + (read(tab::unipolarFold, u * a) - u) * a : u); }
	static float slopeOf(int cycle, float p, float shiftBy, float f, float pw) noexcept
	{
		if (cycle == 2) return p; p += shiftBy; if (p >= 1 && shiftBy != 0) p -= 1; else if (p < 0) p += 1;
		pw = std::clamp(pw, std::min(2 * f, .5f), std::max(1 - 2 * f, .5f)); return p < pw ? p * .5f / pw : (p - pw) * .5f / (1 - pw) + .5f;
	}
	struct Shaper {
		float lastIn = 0, lastOut = 0, brk = 0;
		float shape(int cycle, float in, const int16_t* t, float f) noexcept
		{
			const float w = 1024 * in; int i = (int) w; const float fr = w - (float) i; i &= 1023; const auto at = [&](int k) { return ((float) t[k] + (float) (t[k + 1] - t[k]) * fr) / 32768.0f; }; const float x = at(i); float o = x + (at(i + 1025) - x) * f;
			if (cycle != 2) return o;
			if ((lastIn <= .5f && in > .5f) || (lastIn > .5f && in < .5f)) brk = lastOut; else if (in == 1) brk = 1; else if (in == .5f) brk = 0;
			o = in <= .5f ? brk + (1 - brk) * o : brk * o; lastIn = in; lastOut = o; return o;
		}
	};
	void step(const Set& s, float f0, int n, const float* pws, float pw, bool gate, bool rising, double ramp, bool freq) noexcept
	{
		const Ratio* nx = ratios(freq ? q : 10);
		if (s.cycle == 0) { if (rising) for (auto& p : ph) p = 0; for (int i = 0; i < n; ++i) { fr[i] = std::min(f0 * nx[i].r, .25f); ph[i] = std::min(ph[i] + fr[i], 1.0f); } return; }
		if (s.cycle == 2) {
			for (int i = 0; i < n; ++i) { fr[i] = pws ? f0 : std::min(f0 * nx[i].r, .25f); if (ph[i] < .5f && ! gate) ph[i] = .5f; else if (ph[i] > .5f && gate) ph[i] = 0; const float w = pws ? pws[i] : pw; ph[i] = std::min(ph[i] + fr[i] * (ph[i] < .5f ? .5f / (1e-6f + w) : .5f / (1 + 1e-6f - w)), gate ? .5f : 1.0f); }
			return;
		}
		bool turned = false; if (! have) { for (int i = 0; i < 4; ++i) now[i] = nx[i]; have = true; }
		if (rising) { master = 0; for (int i = 0; i < 4; ++i) { now[i] = nx[i]; wraps[i] = 0; } }
		else if (ramp >= 0) { turned = ramp < master; master = ramp; } else { master += f0; if (master >= 1) { master -= 1; turned = true; } }
		for (int i = 0; i < 4; ++i) { if (turned && ++wraps[i] >= now[i].q) { now[i] = nx[i]; wraps[i] = 0; } fr[i] = std::min(f0 * now[i].r, .25f); const double p = (master + wraps[i]) * now[i].r; ph[i] = (float) (p - std::floor(p)); }
	}
	float shape = .5f, slope = .5f, smooth = .5f, shift = .5f, ph[4] {}, fr[4] {}, lp[4][2] {}; double master = 0; int q = 10, wraps[4] {}; Ratio now[4] {}; Shaper shaper[4]; bool first = true, have = false;
};
}
