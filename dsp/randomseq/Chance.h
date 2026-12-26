// Il caso e la memoria di Cex RandomSeq: monete, divisioni, pattern a 8 passi, note con distribuzione e scala.
// Regole di marbles (random_sequence, t_generator, x_y_generator, output_channel, quantizer), Copyright 2015 Emilie Gillet, licenza MIT
// (testo in docs/CREDITI.md). Versione modificata nel 2026: un passo alla volta invece che un campione alla volta.
#pragma once
#include "Patterns.h"
#include "Tables.h"
#include "../permute/Orders.h"

namespace cexrq {
constexpr int kVoices = 3, kCells = 16, kScales = cexpm::kScales + 3, kDrums[kVoices] { 36, 38, 42 };
constexpr const char* kExtraScales[3] { "Gamelan", "Bhairav", "Shree" };
inline const char* scaleName(int i) { return i < cexpm::kScales ? cexpm::kScale[i].name : kExtraScales[i - cexpm::kScales]; }
enum From : uint8_t { New, Loop, Jump };
enum { Ident, Bump, Tilt };

struct Degree { float v; int weight; };
struct ScaleOf { int n = 0; std::array<Degree, 12> d {}; };
inline ScaleOf scaleOf(int i)
{
	constexpr int W[2][12] { { 255, 16, 96, 24, 128, 64, 8, 192, 16, 96, 24, 128 }, { 255, 16, 96, 128, 8, 64, 4, 192, 96, 16, 128, 16 } };
	constexpr Degree G[7] { { 0, 255 }, { .1275f, 128 }, { .2625f, 32 }, { .46f, 8 }, { .5883f, 192 }, { .7067f, 64 }, { .8817f, 16 } };
	constexpr float R[12] { 0, .0752f, .1699f, .2630f, .3219f, .4150f, .4918f, .5850f, .6601f, .7549f, .8479f, .9069f }; constexpr int RW[2][12] { { 255, 128, 4, 4, 128, 64, 4, 192, 64, 4, 4, 64 }, { 255, 4, 128, 64, 4, 128, 4, 192, 4, 64, 128, 4 } };
	ScaleOf s; const int x = i - cexpm::kScales;
	if (i < 2) { s.n = 12; for (int k = 0; k < 12; ++k) s.d[(size_t) k] = { (float) k / 12, W[i][k] }; }
	else if (x == 0) { s.n = 7; for (int k = 0; k < 7; ++k) s.d[(size_t) k] = G[k]; }
	else if (x > 0) { s.n = 12; for (int k = 0; k < 12; ++k) s.d[(size_t) k] = { R[k], RW[x - 1][k] }; }
	else { const auto& q = cexpm::kScale[i]; s.n = q.n; for (int k = 0; k < q.n; ++k) { const int t = q.iv[k]; s.d[(size_t) k] = { (float) t / 12, t == 0 ? 255 : t == 7 ? 192 : t == 3 || t == 4 ? 128 : t == 5 || t == 10 ? 96 : 64 }; } }
	return s;
}

struct Settings
{
	Recipe recipe; bool sync = true, play = true, dejaT = true, dejaX = true, drums = false; int range = 1, clock = 2; double rate = 120; float bias = .5f, jitter = 0; double gate = 50;
	float amount = .42f; int length = 8; int root = 0, scale = 0, wide = 0, mode = Ident; float spread = .5f, xbias = .5f, fit = .7f; int octave = 3; float yvel = .3f; std::array<bool, kVoices> on { true, true, true };
	bool pattern() const { return recipe.model > Drum; }
	// vicino a meta' la memoria e' ferma, come nel modulo
	float deja(bool active) const { if (! active) return 0; if (recipe.lock) return .5f; return amount < .47f ? amount * 1.06382978723f : amount > .53f ? .5f + (amount - .53f) * 1.06382978723f : .5f; }
	float shape(float v, int voice) const { return .5f + (v - .5f) * (mode == Bump ? (voice == 1 ? 1.0f : -1.0f) : mode == Tilt ? (float) voice - 1 : 1.0f); }
	int fitLevel(int voice) const { return std::clamp((int) ((2 * shape(fit, voice) - 1) * 7 + .5f), 0, 7); }
};

inline float distribution(float u, float spread, float bias)
{
	const bool flip = bias > .5f; if (flip) { u = 1 - u; bias = 1 - bias; } bias *= 8; spread *= 8; const int b = (int) bias, s = (int) spread; const float fb = bias - (float) b, fs = spread - (float) s; int off = 0;
	if (u <= .05f) { off = 129; u *= 20; } else if (u >= .95f) { off = 258; u = (u - .95f) * 20; }
	u = std::clamp(u, 0.0f, 1.0f) * 128; const int i = std::min(127, (int) u); const float f = u - (float) i;
	auto at = [&](int y, int x) { const auto* t = kDist[std::min(y, 4)][std::min(x, 8)] + off; return t[i] + (t[i + 1] - t[i]) * f; };
	const float y1 = at(b, s) + (at(b, s + 1) - at(b, s)) * fs, y2 = at(b + 1, s) + (at(b + 1, s + 1) - at(b + 1, s)) * fs, y = y1 + (y2 - y1) * fb; return flip ? 1 - y : y;
}
// da un numero della memoria ai volt (1 volt = 1 ottava), prima della scala
inline float volts(const Settings& s, float u, int voice)
{
	const float sp = s.shape(s.spread, voice), bi = s.shape(s.xbias, voice), dg = std::clamp(1.25f - sp * 25, 0.0f, 1.0f), be = std::clamp(sp * 25 - 23.75f, 0.0f, 1.0f);
	float v = distribution(u, sp, bi); v += dg * (bi - v); v += be * ((u >= 1 - bi ? .999999f : 0.0f) - v); return v * (s.wide ? 5.0f : 2.0f);
}
constexpr int kWeights[7] { 0, 16, 32, 64, 128, 192, 255 };
inline float quantize(const ScaleOf& q, float v, int level)
{
	if (level == 0) return v; const int least = kWeights[level - 1]; const float o = std::floor(v), f = v - o; float first = 0, last = 0; bool any = false; for (int i = 0; i < q.n; ++i) if (q.d[(size_t) i].weight >= least) { if (! any) first = q.d[(size_t) i].v; any = true; last = q.d[(size_t) i].v; }
	float a = last - 1, b = first + 1; for (int i = 0; i < q.n; ++i) if (q.d[(size_t) i].weight >= least) { if (f > q.d[(size_t) i].v) a = q.d[(size_t) i].v; else { b = q.d[(size_t) i].v; break; } } return o + (f < (a + b) * .5f ? a : b);
}

struct Memory { std::array<float, kCells> loop {}; int write = 0, step = 0, at = 0; };
struct Hit { float at = 0; uint8_t voice = 0, vel = 0; int16_t pitch = 0; From from = New; };       // at: frazione del passo
struct Step
{
	int64_t s = 0; float late = 0, speed = 1; From from = New; int n = 0; std::array<Hit, 24> hit {}; float u = 0;     // late: quanto e' spostato, in passi
	double beat = 0, length = .25;                                                                                    // quando e' stato suonato, per le clip
};

// Tutto quello che decide i passi che verranno: copiandolo si vede il futuro
struct Brain
{
	uint32_t seed = 1; Memory t; std::array<Memory, kVoices> x; float y0 = 0, y1 = 0; int yc = 0; double late = 0; int64_t next = 0, cycle = 0;
	int left = 0, div = 0, drum = 0; bool swap = false;
	bool behind = false; int before = -1;                 // solo per le prove: nel modulo un colpo di Coin e Pattern suona al passo dopo

	void init(uint32_t s) { *this = {}; seed = s; for (auto* m : { &t, &x[0], &x[1], &x[2] }) refill(*m); for (int i = 0; i < kCells; ++i) random(); }
	void again() { for (auto* m : { &t, &x[0], &x[1], &x[2] }) refill(*m); }
	void jump(int64_t s) { next = s; late = 0; left = 0; drum = 0; }

	Step tick(const Settings& s, Builder& builder)
	{
		Step r; r.s = next++; r.late = (float) late; float u[6]; const float seedOf = value(t, s.length, s.deja(s.dejaT), r.from); auto w = (uint32_t) (float) (seedOf * 4294967296.0f); for (auto& q : u) { q = (float) w / 4294967296.0f; w = w * 1664525u + 1013904223u; } r.u = u[2];
		const float j = s.pattern() ? 0 : s.jitter; const double pd = late; double m = std::pow(2.0, (distribution43(u[5]) * 2 - 1) * j * j * j * j * 36 / 12); m *= pd > 0 ? 1 + pd : 1 / (1 - pd); r.speed = (float) m; late = std::clamp(late + 1 / m - 1, -8.0, 8.0);
		auto hit = [&](int v, float at) { if (r.n < (int) r.hit.size()) r.hit[(size_t) r.n++] = { at, (uint8_t) v }; };
		switch (s.recipe.model) {
			case Coin: hit(u[2] > s.bias ? 0 : 2, 0); break;
			case Divide: {
				if (--left <= 0) { const float k = std::abs(s.bias - .5f) * 2; float q = u[2]; q *= q + k * k * (1 - q); q *= k; div = std::min(16, (int) (q * 17)); swap = s.bias < .5f; left = kDivide[div][4]; }
				const auto* d = kDivide[div]; const int k = d[4] - left; for (int v = 0; v < 2; ++v) { const int o = (v == 0) != swap ? 0 : 2; const double per = (double) d[o + 1] / d[o]; for (auto i = (int) std::ceil(k / per - 1e-6); i * per < k + 1 - 1e-6; ++i) hit(v * 2, (float) std::max(k > 0 ? 1e-5 : 0.0, i * per - k)); }
				break; }
			case Drum: { const auto k = (int) mod(r.s, 8); if (k == 0) { const float q = u[2] * 2 * std::abs(s.bias - .5f); drum = std::min(17, (int) (18 * q)); if (s.bias <= .5f) drum -= drum % 2; } const char c = kDrum[drum][k]; if (c != '0') hit(c == '1' ? 0 : 2, 0); break; }
			default: { const int L = std::clamp(s.recipe.length, 2, kMaxLen); if (! s.recipe.lock) cycle = floorDiv(r.s, L); hit(builder.get(s.recipe, cycle).hit((int) mod(r.s, L)) ? 0 : 2, 0); break; }
		}
		if (behind && (s.recipe.model == Coin || s.recipe.model == Drum)) { const int v = r.n ? r.hit[0].voice : -1; r.n = 0; if (before >= 0) hit(before, 0); before = v; }
		hit(1, 0); std::sort(r.hit.begin(), r.hit.begin() + r.n, [](const Hit& a, const Hit& b) { return a.at != b.at ? a.at < b.at : a.voice < b.voice; });
		const float dx = s.deja(s.dejaX); float one = 0; From from = New; if (s.pattern()) one = value(x[0], s.length, dx, from);        // con i pattern una sola memoria per le tre voci
		const auto scale = scaleOf(s.scale); bool drawn = false;
		for (int i = 0; i <= r.n; ++i) {
			if (! drawn && (i == r.n || r.hit[(size_t) i].at > 0)) { drawn = true; if (yc == 0) { y0 = y1; From q; Memory none; y1 = distribution(value(none, 1, 0, q), .5f, .5f); } }
			if (i == r.n) break; auto& h = r.hit[(size_t) i]; float q;
			if (s.pattern()) { constexpr uint32_t hash[3] { 0, 0xbeca55e5u, 0xf0cacc1au }; h.from = from; q = h.voice == 0 ? one : (float) ((((uint32_t) (float) (one * 4294967296.0f)) ^ hash[h.voice]) * 1664525u + 1013904223u) / 4294967296.0f; }
			else q = value(x[h.voice], s.length, dx, h.from);
			level(s, scale, h, q);
		}
		for (int i = 0; i < r.n; ++i) { auto& h = r.hit[(size_t) i]; if (! s.drums) { const double ph = (yc + h.at) / 8.0, y = y0 + (y1 - y0) * (.5 - .5 * std::cos(ph * 3.141592653589793)); h.vel = vel(100 * (1 - s.yvel) + s.yvel * (20 + 107 * y)); } }
		yc = (yc + 1) % 8; return r;
	}
	static int pitch(const Settings& s, const ScaleOf& scale, float u, int voice) { return s.drums ? kDrums[voice] : 60 + (s.octave - 3) * 12 + s.root + (int) std::floor(quantize(scale, volts(s, u, voice), s.fitLevel(voice)) * 12 + .5f); }
private:
	static constexpr int kDivide[17][5] { { 1, 1, 1, 1, 1 }, { 1, 1, 2, 1, 1 }, { 1, 2, 1, 1, 2 }, { 1, 1, 4, 1, 1 }, { 1, 2, 2, 1, 2 }, { 1, 1, 3, 2, 2 }, { 1, 4, 4, 1, 4 }, { 1, 4, 2, 1, 4 }, { 1, 2, 3, 2, 2 }, { 1, 1, 8, 1, 1 }, { 1, 1, 3, 1, 1 }, { 1, 3, 1, 1, 3 }, { 1, 1, 5, 4, 4 }, { 1, 2, 5, 4, 4 }, { 1, 1, 6, 1, 1 }, { 1, 3, 2, 1, 3 }, { 1, 1, 16, 1, 1 } };
	static constexpr const char* kDrum[18] { "10002000", "00102000", "10102000", "00102002", "10102010", "02102002", "10002010", "02102012", "10012000", "02112012", "10012010", "02112212", "10012012", "02012012", "10112012", "20120120", "12112012", "20120122" };
	static uint8_t vel(double v) { return (uint8_t) std::clamp((int) std::floor(v + .5), 1, 127); }
	static float distribution43(float u) { u = std::clamp(u, 0.0f, 1.0f) * 128; const int i = std::min(127, (int) u); return kDist[4][3][i] + (kDist[4][3][i + 1] - kDist[4][3][i]) * (u - (float) i); }
	float random() { seed = seed * 1664525u + 1013904223u; return (float) seed / 4294967296.0f; }
	void refill(Memory& m) { for (auto& v : m.loop) v = random(); }
	float value(Memory& m, int length, float deja, From& from)
	{
		length = std::clamp(length, 1, kCells); m.step %= length; const float q = 2 * deja - 1, p = q * q;
		if (random() <= p && deja <= .5f) { m.loop[(size_t) m.write] = random(); m.write = (m.write + 1) % kCells; m.step = length - 1; from = New; }
		else if (random() <= p) { m.step = std::min(length - 1, (int) (random() * (float) length)); from = Jump; } else { m.step = (m.step + 1) % length; from = Loop; }
		m.at = (m.write + kCells - length + m.step) % kCells; return m.loop[(size_t) m.at];
	}
	static void level(const Settings& s, const ScaleOf& scale, Hit& h, float u) { h.pitch = (int16_t) pitch(s, scale, u, h.voice); if (s.drums) h.vel = vel(30 + 97 * std::clamp(quantize(scale, volts(s, u, h.voice), s.fitLevel(h.voice)) / (s.wide ? 5.0f : 2.0f), 0.0f, 1.0f)); }
};
}
