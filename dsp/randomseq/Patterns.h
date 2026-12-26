// I ritmi a pattern di Cex RandomSeq: Euclid, Sieve, Necklace, De Bruijn, Partition, Markov, Composition.
// Stesse regole di rq_engine.js del device M4L cex_midi_RandomSeq, codice nostro (idee da Hollos, Creating Rhythms). Niente memoria allocata.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace cexrq {
enum Model { Coin, Divide, Drum, Euclid, Sieve, Necklace, DeBruijn, Partition, Markov, Composition, kModels };
constexpr const char* kModelNames[kModels] { "Coin", "Divide", "Pattern", "Euclid", "Sieve", "Necklace", "De Bruijn", "Partition", "Markov", "Composition" };
constexpr int kMaxLen = 32, kParts = 8;
enum { Hold, Next, Rnd };
inline int64_t mod(int64_t a, int64_t n) { return ((a % n) + n) % n; }
inline int64_t floorDiv(int64_t a, int64_t n) { return (a - mod(a, n)) / n; }

struct Recipe
{
	int model = 0, length = 12, rotate = 0, seed = 3, parts = 6, hits = 0, walk = Next; bool lock = false; double fill = .4;      // parts: bit 0 = durata 1; hits 0 = Fill, 1 = Free
	bool operator==(const Recipe&) const = default;
};
struct Pattern
{
	int n = 0; uint32_t bits = 0; bool hit(int i) const { return bits >> i & 1; }
	std::array<uint8_t, kMaxLen> durations {}; int count = 0;      // Partition e Composition
	int m1 = 0, s1 = 0, m2 = 0, s2 = 0, order = 0, hits = 0; bool both = false;      // Sieve, De Bruijn, Euclid e Necklace
	int64_t at = 0, total = 0; int cut = 0, wanted = -1; bool none = false;          // Composition: numero, quanti sono, ultima durata accorciata, colpi chiesti e non possibili
};

// mulberry32, con l'arrotondamento di JavaScript sul seme
struct Dice
{
	uint32_t a; explicit Dice(double seed) : a((uint32_t) (uint64_t) std::fmod(seed * 2654435761.0, 4294967296.0)) {}
	double operator()() { a += 0x6D2B79F5u; uint32_t t = (a ^ (a >> 15)) * (1u | a); t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t; return (t ^ (t >> 14)) / 4294967296.0; }
};

class Builder
{
public:
	const Pattern& get(const Recipe& r, int64_t cycle)
	{
		const int64_t c = r.model >= Markov ? cycle : 0; if (! made || ! (r == last) || c != lastCycle) { made = true; last = r; lastCycle = c; done = build(r, c); } return done;
	}
	// il primo ordine di Composition per questo Seed: serve a New per trovarne uno diverso
	static int64_t first(int seed, int64_t total) { return total <= 1000 ? seed % std::max<int64_t>(1, total) : (int64_t) std::floor(Dice(seed + 1)() * (double) total); }
private:
	using Bits = std::array<uint8_t, 64>;
	static uint32_t pack(const Bits& b, int n) { uint32_t r = 0; for (int i = 0; i < n; ++i) r |= (uint32_t) b[(size_t) i] << i; return r; }
	// la rotazione che viene prima mettendo i colpi davanti alle pause
	static Bits canonical(const Bits& b, int n)
	{
		int best = 0; for (int r = 1; r < n; ++r) for (int i = 0; i < n; ++i) { const int x = b[(size_t) ((r + i) % n)], y = b[(size_t) ((best + i) % n)]; if (x != y) { if (x > y) best = r; break; } }
		Bits o {}; for (int i = 0; i < n; ++i) o[(size_t) i] = b[(size_t) ((best + i) % n)]; return o;
	}
	static Bits euclid(int k, int n)
	{
		struct W { uint32_t b = 0; int n = 0; }; std::array<W, kMaxLen> a {}, b {}, c {}; int na = 0, nb = 0; for (int i = 0; i < n; ++i) if (i < k) a[(size_t) na++] = { 1, 1 }; else b[(size_t) nb++] = { 0, 1 };
		while (na && nb) {
			const int m = std::min(na, nb); for (int i = 0; i < m; ++i) c[(size_t) i] = { a[(size_t) i].b | b[(size_t) i].b << a[(size_t) i].n, a[(size_t) i].n + b[(size_t) i].n };
			auto& rest = na > m ? a : b; const int nr = std::max(na, nb) - m; for (int i = 0; i < nr; ++i) b[(size_t) i] = rest[(size_t) (i + m)]; nb = nr; a = c; na = m;
		}
		Bits o {}; int at = 0; for (auto* l : { &a, &b }) for (int i = 0; i < (l == &a ? na : nb); ++i) for (int j = 0; j < (*l)[(size_t) i].n; ++j) o[(size_t) at++] = (*l)[(size_t) i].b >> j & 1; return o;
	}
	static void sieve(Pattern& p, double fill, int n, Dice& rnd)
	{
		double err = 9; const int w = std::max(1, std::min(n, 13) - 2); bool found = false;
		for (int i = 0; i < 60; ++i) {
			const int m1 = 2 + (int) (rnd() * w), m2 = 2 + (int) (rnd() * w), s1 = (int) (rnd() * m1), s2 = (int) (rnd() * m2); const bool both = rnd() < .3; uint32_t q = 0; int k = 0;
			for (int s = 0; s < n; ++s) { const bool a = s % m1 == s1, b = s % m2 == s2; if (both ? a && b : a || b) { q |= 1u << s; ++k; } }
			const double e = std::abs((double) k / n - fill); if (m1 != m2 && k && e < err - .02) { err = e; found = true; p.bits = q; p.m1 = m1; p.m2 = m2; p.s1 = s1; p.s2 = s2; p.both = both; }
		}
		if (! found) p.bits = pack(euclid((int) std::floor(fill * n + .5), n), n);
	}
	// un giro che contiene una volta ogni parola di "order" bit: circuito di Eulero a caso
	static Bits deBruijn(int order, Dice& rnd)
	{
		const int N = 1 << (order - 1); std::array<std::array<uint8_t, 2>, 16> out {}; std::array<uint8_t, 16> left {}; for (int i = 0; i < N; ++i) { out[(size_t) i] = rnd() < .5 ? std::array<uint8_t, 2> { 0, 1 } : std::array<uint8_t, 2> { 1, 0 }; left[(size_t) i] = 2; }
		struct Q { uint8_t v; int8_t b; }; std::array<Q, 40> st {}; std::array<int8_t, 40> path {}; int ns = 1, np = 0; st[0] = { 0, -1 };
		while (ns) { const int v = st[(size_t) ns - 1].v; if (left[(size_t) v]) { const int b = out[(size_t) v][--left[(size_t) v]]; st[(size_t) ns++] = { (uint8_t) (((v << 1) | b) & (N - 1)), (int8_t) b }; } else path[(size_t) np++] = st[(size_t) --ns].b; }
		Bits o {}; for (int i = 0; i < np - 1; ++i) o[(size_t) i] = (uint8_t) path[(size_t) (np - 2 - i)]; return canonical(o, np - 1);
	}
	// quanti modi di scrivere n come somma di k parti, dalla piu' lunga, nessuna oltre m
	struct Sums
	{
		std::array<std::array<std::array<int, kMaxLen + 1>, kMaxLen + 1>, kMaxLen + 1> c {};
		Sums() { for (int m = 0; m <= kMaxLen; ++m) c[0][0][(size_t) m] = 1; for (int k = 1; k <= kMaxLen; ++k) for (int n = 1; n <= kMaxLen; ++n) for (int m = 1; m <= kMaxLen; ++m) c[(size_t) k][(size_t) n][(size_t) m] = c[(size_t) k][(size_t) n][(size_t) m - 1] + (n >= m ? c[(size_t) k - 1][(size_t) (n - m)][(size_t) m] : 0); }
	};
	static inline const Sums sums;
	static void partition(Pattern& p, int n, int k, int seed)
	{
		if (k == 0) return; int i = seed % sums.c[(size_t) k][(size_t) n][(size_t) n], max = n;
		for (; k > 0; --k) for (int d = std::min(max, n - k + 1); d > 0; --d) { const int c = sums.c[(size_t) k - 1][(size_t) (n - d)][(size_t) d]; if (i < c) { p.durations[(size_t) p.count++] = (uint8_t) d; n -= d; max = d; break; } i -= c; }
	}
	// ---- Composition: quanti ordini danno l con k durate (riga 0: con un numero qualsiasi)
	std::array<std::array<int64_t, kMaxLen + 1>, kMaxLen + 1> any {}; std::array<int64_t, kMaxLen + 1> freely {};
	void count(int parts) { any = {}; freely = {}; any[0][0] = freely[0] = 1; for (int l = 1; l <= kMaxLen; ++l) for (int d = 1; d <= kParts && d <= l; ++d) if (parts >> (d - 1) & 1) { freely[(size_t) l] += freely[(size_t) (l - d)]; for (int k = 1; k <= l; ++k) any[(size_t) k][(size_t) l] += any[(size_t) k - 1][(size_t) (l - d)]; } }
	int64_t ways(int l, int k) const { return l < 0 || k > kMaxLen ? 0 : k < 0 ? freely[(size_t) l] : any[(size_t) k][(size_t) l]; }
	void composition(Pattern& p, const Recipe& r, int n, int hits, int64_t c)
	{
		int parts = r.parts & 255; if (parts == 0) { parts = 255; p.none = true; } count(parts); int len = n, tail = 0;
		for (int d = 1; ways(n, -1) == 0 && tail == 0 && d < 8; ++d) for (int j = 8; j > 0 && tail == 0; --j) if ((parts >> (j - 1) & 1) && j > d && n >= j - d && ways(n - j + d, -1)) { tail = j - d; len = n - tail; p.cut = tail; }
		int k = -1; if (r.hits == 0) { const int want = hits - (tail ? 1 : 0); for (int d = 0; d <= n && k < 0; ++d) { if (want - d >= 0 && ways(len, want - d)) k = want - d; else if (want + d >= 0 && ways(len, want + d)) k = want + d; } if (k != want) p.wanted = hits; }
		p.total = ways(len, k); const auto f = first(r.seed, p.total); p.at = r.walk == Hold ? f : r.walk == Next ? mod(f + c, p.total) : (int64_t) std::floor(Dice((double) r.seed + 1 + (double) c * 1009)() * (double) p.total);
		int64_t i = p.at; for (int l = len; l > 0;) for (int j = 8; j > 0; --j) if (parts >> (j - 1) & 1) { const auto w = ways(l - j, k < 0 ? -1 : k - 1); if (i < w) { p.durations[(size_t) p.count++] = (uint8_t) j; l -= j; if (k > 0) --k; break; } i -= w; }
		if (tail) p.durations[(size_t) p.count++] = (uint8_t) tail;
	}
	Pattern build(const Recipe& r, int64_t c)
	{
		Pattern p; const int n = p.n = std::clamp(r.length, 2, kMaxLen), k = std::clamp((int) std::floor(r.fill * n + .5), 0, n); Dice rnd((double) r.seed + 1 + (r.model == Markov ? (double) c * 1009 : 0)); p.hits = k;
		switch (r.model) {
			case Euclid: p.bits = pack(euclid(k, n), n); break;
			case Sieve: sieve(p, r.fill, n, rnd); break;
			case Necklace: { Bits b {}; for (int left = k, i = 0; i < n; ++i) if (rnd() * (n - i) < left) { b[(size_t) i] = 1; --left; } p.bits = pack(canonical(b, n), n); break; }
			case DeBruijn: { int o = 1; while (1 << o < n) ++o; p.order = o; p.bits = pack(deBruijn(o, rnd), n); break; }
			case Partition: partition(p, n, k, r.seed); break;
			case Markov: { bool s = rnd() < r.fill; for (int i = 0; i < n; ++i) { p.bits |= (uint32_t) s << i; s = rnd() < (s ? r.fill + .4 * (1 - r.fill) : .6 * r.fill); } break; }
			case Composition: composition(p, r, n, k, c); break;
			default: break;
		}
		for (int i = 0, at = 0; i < p.count; at += p.durations[(size_t) i++]) p.bits |= 1u << at;
		uint32_t q = 0; for (int i = 0; i < n; ++i) if (p.bits >> mod(i - r.rotate, n) & 1) q |= 1u << i; p.bits = q; return p;
	}
	Recipe last; int64_t lastCycle = 0; Pattern done; bool made = false;
};
}
