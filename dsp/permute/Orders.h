// Gli ordini di Cex Permute: con n note sono n!, e ognuno ha un numero (0 = note che salgono, l'ultimo = note che scendono).
// Stesse regole di pm_engine.js del device M4L cex_midi_Permute, codice nostro.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace cexpm {
constexpr int kMax = 8, kScales = 13, kRates = 13, kWalks = 4, kEverys = 4;
constexpr int kFact[kMax + 1] { 1, 1, 2, 6, 24, 120, 720, 5040, 40320 };
constexpr int kEvery[kEverys] { 1, 2, 4, 8 };
constexpr const char* kWalkNames[kWalks] { "Hold", "Next", "Swap", "Rnd" };
enum { Hold, Next, Swap, Rnd };
constexpr double kBeats[kRates] { 2, 1, .5, .25, .125, 4.0 / 3, 2.0 / 3, 1.0 / 3, 1.0 / 6, 3, 1.5, .75, .375 };
constexpr const char* kRateNames[kRates] { "1/2", "1/4", "1/8", "1/16", "1/32", "1/2T", "1/4T", "1/8T", "1/16T", "1/2D", "1/4D", "1/8D", "1/16D" };
struct Scale { const char* name; int n; int iv[12]; };
constexpr Scale kScale[kScales] { { "Major", 7, { 0, 2, 4, 5, 7, 9, 11 } }, { "Minor", 7, { 0, 2, 3, 5, 7, 8, 10 } }, { "Dorian", 7, { 0, 2, 3, 5, 7, 9, 10 } }, { "Phrygian", 7, { 0, 1, 3, 5, 7, 8, 10 } }, { "Lydian", 7, { 0, 2, 4, 6, 7, 9, 11 } }, { "Mixolydian", 7, { 0, 2, 4, 5, 7, 9, 10 } }, { "Harm Minor", 7, { 0, 2, 3, 5, 7, 8, 11 } },
	{ "Penta Maj", 5, { 0, 2, 4, 7, 9 } }, { "Penta Min", 5, { 0, 3, 5, 7, 10 } }, { "Blues", 6, { 0, 3, 5, 6, 7, 10 } }, { "Hirajoshi", 5, { 0, 2, 3, 7, 8 } }, { "Whole Tone", 6, { 0, 2, 4, 6, 8, 10 } }, { "Chromatic", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } } };
using Order = std::array<int, kMax>;

inline int64_t mod(int64_t a, int64_t n) { return ((a % n) + n) % n; }
inline Order unrank(int q, int n)
{
	Order left {}, o {}; for (int i = 0; i < n; ++i) left[(size_t) i] = i;
	for (int i = n - 1, k = 0; i >= 0; --i, ++k) { const int p = q / kFact[i]; q %= kFact[i]; o[(size_t) k] = left[(size_t) p]; for (int j = p; j < i; ++j) left[(size_t) j] = left[(size_t) j + 1]; }
	return o;
}
inline int rank(const Order& o, int n)
{
	int q = 0; for (int i = 0; i < n; ++i) { int c = 0; for (int j = i + 1; j < n; ++j) c += o[(size_t) j] < o[(size_t) i]; q += c * kFact[n - 1 - i]; } return q;
}
// i "plain changes" delle campane inglesi: ogni ordine differisce dal precedente per due note vicine, anche dall'ultimo al primo
inline Order bellOrder(int r, int n)
{
	Order o {}; for (int j = 1; j <= n; ++j) { const int q = r / (kFact[n] / kFact[j]), p = q % j, at = (q / j) % 2 == 0 ? j - 1 - p : p; for (int i = j - 1; i > at; --i) o[(size_t) i] = o[(size_t) i - 1]; o[(size_t) at] = j - 1; } return o;
}
inline int bellRank(const Order& o, int n)
{
	int r = 0; for (int j = 1; j <= n; ++j) { int p = 0; for (int i = 0; i < n && o[(size_t) i] != j - 1; ++i) p += o[(size_t) i] < j; r = r * j + (r % 2 == 0 ? j - 1 - p : p); } return r;
}
inline double hash(int64_t k)
{
	uint32_t x = ((uint32_t) (k + 1) ^ 0x5bd1e995u) * 0x9e3779b1u; x = (x ^ (x >> 15)) * 0x85ebca6bu; x = (x ^ (x >> 13)) * 0xc2b2ae35u; return (double) (x ^ (x >> 16)) / 4294967296.0;
}
// quanto Rnd si allontana da Index al cambio k: una volta un numero pari, una volta dispari, cosi' non si ripete mai due volte di fila
inline int jump(int64_t k, int b) { return 2 * (int) std::floor(hash(k) * b / 2) + (int) mod(k, 2); }

struct Melody { double index = 30.6; int change = 6, walk = Next, every = 0; };       // change = note alla fine che possono cambiare, meno due
inline int moving(const Melody& m, int n) { return std::min(n, m.change + 2); }
inline int total(int n) { return n > 0 ? kFact[n] : 0; }
inline int64_t changeOf(const Melody& m, int64_t cycle) { return cycle / kEvery[m.every]; }
// il posto q, dentro gli ordini delle ultime K note, dopo k cambi; dir -1 torna indietro
inline int walk(const Melody& m, int q, int64_t k, int K, int dir)
{
	const int b = kFact[K]; if (m.walk == Hold || b < 2) return q;
	if (m.walk == Next) return (int) mod(q + dir * (k % b), b);
	if (m.walk == Swap) return rank(bellOrder((int) mod(bellRank(unrank(q, K), K) + dir * (k % b), b), K), K);
	return (int) mod(q + dir * jump(k, b), b);
}
inline int numberAt(const Melody& m, int n, int64_t k)
{
	const int T = total(n); if (T == 0) return 0; const int K = moving(m, n), b = kFact[K], i = std::clamp((int) std::floor(m.index / 100 * T), 0, T - 1); return i / b * b + walk(m, i % b, k, K, 1);
}
// il valore di Index con cui il cambio k suona il numero t
inline double indexFor(const Melody& m, int n, int t, int64_t k) { const int K = moving(m, n), b = kFact[K]; return (t / b * b + walk(m, t % b, k, K, -1) + .5) / total(n) * 100; }
}
