// I ritmi di Cex DrumMap: mappa, Euclid, Sieve e le irregolarita' di Drift. Stesse regole di dm_engine.js del device M4L cex_midi_DrumMap, codice nostro.
// Ogni passo si calcola dalla sua posizione, senza niente da ricordare: per questo si possono vedere le battute che verranno.
#pragma once
#include "Map.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace cexdm {
constexpr int kParts = 3, kBar = 32;
enum Mode { Map, Euclid, Sieve };
enum Kind : int8_t { None = -1, Written, Dropped, Ghost, Late, Roll };
inline int64_t mod(int64_t a, int64_t n) { return ((a % n) + n) % n; }
inline int64_t floorDiv(int64_t a, int64_t n) { return (a - mod(a, n)) / n; }
inline int byteOf(double v) { return (int) (std::clamp(v, 0.0, 1.0) * 255.0); }
inline int near(double v) { return (int) std::floor(v + .5); }

struct Part { bool on = true, drift = true; double density = .5; int length = 16, rotate = 0, note = 36; int m1 = 3, s1 = 0, m2 = 8, s2 = 6; bool both = false; };
struct Settings
{
	int mode = Map; double x = .5, y = .5, chaos = 0; std::array<Part, kParts> part;
	double drift = 0, drop = .5, ghost = .5, late = .5, roll = .3; int repeat = 0, take = 1;      // repeat: 0, 1, 2 o 4 battute
	bool sync = true, play = true, accents = true; int div = 0; double rate = 120, swing = 0; int vel = 90, acc = 127;
};
// t: ritardo in passi; n: note del rullo
struct Hit { Kind kind = None; bool accent = false; int n = 1; double vel = 0, t = 0; };

class Rhythm
{
public:
	explicit Rhythm(const Settings& q, int64_t run = 0) : s(q), shift(run) {}
	static uint32_t euclid(int k, int n)
	{
		struct W { uint32_t b = 0; int n = 0; }; std::array<W, 32> a {}, b {}, c {}; int na = 0, nb = 0; for (int i = 0; i < n; ++i) if (i < k) a[(size_t) na++] = { 1, 1 }; else b[(size_t) nb++] = { 0, 1 };
		while (na && nb) {
			const int m = std::min(na, nb); for (int i = 0; i < m; ++i) c[(size_t) i] = { a[(size_t) i].b | b[(size_t) i].b << a[(size_t) i].n, a[(size_t) i].n + b[(size_t) i].n };
			auto& rest = na > m ? a : b; const int nr = std::max(na, nb) - m; for (int i = 0; i < nr; ++i) b[(size_t) i] = rest[(size_t) (i + m)]; nb = nr; a = c; na = m;
		}
		uint32_t o = 0; int at = 0; for (auto* l : { &a, &b }) for (int i = 0; i < (l == &a ? na : nb); ++i) { o |= (*l)[(size_t) i].b << at; at += (*l)[(size_t) i].n; if (at > 31) return o; } return o;
	}
	// i colpi di Euclid, arrotondati come nel modulo: a 8 bit, poi a 32 livelli
	int hits(int p) const { const auto& q = s.part[(size_t) p]; return near(((int) std::floor((double) near(q.density * q.length) / q.length * 255) >> 3) * q.length / 31.0); }
	bool inGrids(int p, int i) const { const auto& q = s.part[(size_t) p]; const bool a = mod(i - q.s1, q.m1) == 0, b = mod(i - q.s2, q.m2) == 0; return q.both ? a && b : a || b; }
	// un passo del ciclo di Euclid o Sieve: 0 niente, 1 colpo, 2 accento
	int cycle(int p, int i) const
	{
		const auto& q = s.part[(size_t) p]; if (s.mode == Euclid) return euclid(hits(p), q.length) >> i & 1 ? (i == 0 ? 2 : 1) : 0;
		const bool hit = inGrids(p, i); const double rank = std::fmod((i + 1) * .6180339887 + p * .37, 1.0); if (rank >= (hit ? 2 * q.density : 2 * q.density - 1)) return 0; if (! hit) return 1;
		if (! q.both) return mod(i - q.s1, q.m1) == 0 && mod(i - q.s2, q.m2) == 0 ? 2 : 1; for (int k = 0; k < i; ++k) if (inGrids(p, k)) return 1; return 2;
	}
	int place(int p, int64_t k) const { const auto& q = s.part[(size_t) p]; return (int) mod(floorDiv(k, 2) - q.rotate, q.length); }
	// Chaos alza i livelli di una parte, una volta per battuta
	int push(int p, int64_t k) const { return (int) (chance(k - mod(k, kBar), p, 9) * 256) * (byteOf(s.chaos) >> 2) >> 8; }
	int written(int p, int64_t k) const
	{
		if (s.mode != Map) return mod(k, 2) ? 0 : cycle(p, place(p, k));
		const int v = std::min(255, levelAt((int) mod(k, kBar), p, byteOf(s.x), byteOf(s.y)) + (s.chaos > 0 ? push(p, k) : 0)); return v > 255 - byteOf(s.part[(size_t) p].density) ? (v > 192 ? 2 : 1) : 0;
	}
	// che cosa suona davvero una parte al passo k
	Hit at(int p, int64_t k) const
	{
		Hit h; const auto& q = s.part[(size_t) p]; const int w = written(p, k); const double d = q.drift ? s.drift : 0;
		if (w == 0) { if (d > 0 && mod(k, 2) == 0 && chance(k, p, 5) < d * s.ghost * .4) { h.kind = Ghost; h.vel = s.vel * (.3 + .2 * chance(k, p, 6)); } return h; }
		h.kind = Written; h.accent = w == 2 && s.accents; h.vel = h.accent ? s.acc : s.vel; if (d <= 0) return h;
		if (chance(k, p, 0) < d * s.drop * (h.accent ? .5 : 1)) h.kind = Dropped;
		else if (chance(k, p, 1) < d * s.roll * .4) { h.kind = Roll; h.n = 2 + (int) (chance(k, p, 2) * 3); }
		else if (chance(k, p, 3) < d * s.late) { h.kind = Late; h.t = .2 + .8 * chance(k, p, 4); }
		return h;
	}
	// le note di un colpo: f(ritardo in passi, velocity, durata massima in passi)
	template <typename F> static void notes(const Hit& h, F&& f)
	{
		auto v = [](double x) { return std::clamp(near(x), 1, 127); }; if (h.kind == None || h.kind == Dropped) return; if (h.kind != Roll) { f(h.t, v(h.vel), 1e9); return; }
		const double gap = 2.0 / h.n; for (int i = 0; i < h.n; ++i) f(i * gap, v(h.vel * (1 - .5 * i / (h.n - 1))), gap * .8);
	}
private:
	// un numero 0-1 che dipende solo da Take, posizione, parte ed effetto
	double chance(int64_t k, int p, int kind) const
	{
		const auto w = (uint32_t) (s.repeat ? mod(k, s.repeat * kBar) : k + shift); uint32_t h = ((uint32_t) (s.take + 1) * 0x9E3779B1u) ^ ((w + 1) * 0x85EBCA6Bu) ^ ((uint32_t) (p * 16 + kind + 1) * 0xC2B2AE35u);
		h = (h ^ (h >> 15)) * 0x2C1B3C6Du; h = (h ^ (h >> 12)) * 0x297A2D39u; return (h ^ (h >> 15)) / 4294967296.0;
	}
	const Settings& s; int64_t shift;
};
}
