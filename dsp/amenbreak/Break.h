// Cex AmenBreak: gli otto pattern, i ritmi di partenza e le variazioni (Chop, Ghost, Roll, Drop, Feel).
// Stesse regole e stessi numeri "a caso" di am_engine.js del device M4L: lo stesso punto del brano suona sempre uguale.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace cexam {
constexpr int kPatterns = 8, kRows = 4, kSteps = 64, kSounds = 5, kVariations = 16, kFill = 16, kPlain = 17;      // kPlain = il pattern come e' scritto
constexpr int kEmpty = 6, kEdited = 7;
enum { Kick, Snare, Ghost, Ride, Crash };
inline constexpr const char* kRowNames[kRows] { "Crash", "Ride", "Snare", "Kick" };
inline constexpr const char* kSoundNames[kSounds] { "Kick", "Snare", "Ghost", "Ride", "Crash" };
inline constexpr const char* kBreakNames[8] { "Amen", "Table", "Jungle", "Half-time", "Drum & Bass", "Two-step", "Empty", "Edited" };
inline constexpr int kSliceSteps[3] { 2, 4, 8 }, kRepeatBars[5] { 1, 2, 4, 8, 0 }, kStepsPerBeat[3] { 2, 4, 8 };
// righe Crash Ride Snare Kick, quattro battute di sedicesimi: x colpo, g leggero. Il primo e' "Amen, Brother" (1969) nella trascrizione di Wikipedia
#define CEXAM_S "x.x.x.x.x.x.x.x."
#define CEXAM_O "................"
#define CEXAM_E "x...x...x...x..."
#define CEXAM_T ".x.x.x.x.x.x.x.x"
#define CEXAM_C "x..............." CEXAM_O CEXAM_O CEXAM_O
#define CEXAM_N CEXAM_O CEXAM_O CEXAM_O CEXAM_O
inline constexpr const char* kBreaks[7][kRows] {
	{ CEXAM_O CEXAM_O CEXAM_O "..........x.....", CEXAM_S CEXAM_S CEXAM_S "x.x.x.x.x...x.x.", "....x..g.g..x..g" "....x..g.g..x..g" "....x..g.g....x." ".g..x..g.g....x.", "x.x.......xx...." "x.x.......xx...." "x.x.......x....." "..xx......x....." },
	{ CEXAM_N, CEXAM_T CEXAM_T CEXAM_T CEXAM_T, "..x....x..x....." "x......x..x....." ".x.....x..x....." "x......x..x.....", "x...x.x..x...x.x" "....x.x..x...x.." "....x.x..x...x.x" "....x.x..x...x.." },
	{ CEXAM_C, CEXAM_S CEXAM_S CEXAM_S "x.x.x.x.x.x.....", "....x..g.g..x..g" ".g..x..g.g..x.g." "....x..x.g..x..g" ".g..x..g.gx.x.xx", "x.x.......xx...." "x.x...x...x....." "x.x.......xx...." "..x...x...x....." },
	{ CEXAM_C, CEXAM_S CEXAM_S CEXAM_S CEXAM_S, ".......gx......g" ".......gx....g.." ".......gx......g" "...g...gx...g.gx", "x.........x....." "x..x......x....." "x.........xx...." "x..x......x....." },
	{ CEXAM_C, CEXAM_S CEXAM_S CEXAM_S CEXAM_S, "....x..g.g..x..." "....x..g.g..x..g" "....x..g.g..x..." "....x..g.g..x.gx", "x.........x....." "x.........x....." "x.........x....." "x..x......x....." },
	{ CEXAM_N, CEXAM_E CEXAM_S CEXAM_E CEXAM_S, "....x.......x..." "....x.......x..g" "....x.......x..." "....x..g....x..g", "x.........x....." "x.....x...x....." "x.........x....." "x..x......x....." },
	{ CEXAM_N, CEXAM_N, CEXAM_N, CEXAM_N } };
// di quanto il batterista e' in ritardo su ogni sedicesimo, in parti di passo. Valori scelti da noi, non misurati
inline constexpr double kFeel[16] { 0, .08, .02, .1, 0, .08, .02, .14, .03, .1, .04, .08, 0, .09, .02, .11 };

// 0 niente, 1 leggero, 2 colpo. Ogni casella e' atomica: la finestra scrive mentre il suono legge
class Bank
{
public:
	Bank() { for (int p = 0; p < kPatterns; ++p) load(p, kStart[p]); }
	static constexpr int kStart[kPatterns] { 0, 2, 4, 5, 3, 1, 6, 6 };
	int get(int p, int r, int s) const { return cell[at(p, r, s)].load(std::memory_order_relaxed); }
	void put(int p, int r, int s, int v) { cell[at(p, r, s)].store((uint8_t) std::clamp(v, 0, 2), std::memory_order_relaxed); id[(size_t) p] = kEdited; ++edits; }
	void load(int p, int b) { for (int r = 0; r < kRows; ++r) for (int s = 0; s < kSteps; ++s) { const char c = kBreaks[b][r][s]; cell[at(p, r, s)].store(c == 'x' ? 2 : c == 'g' ? 1 : 0, std::memory_order_relaxed); } id[(size_t) p] = b; ++edits; }
	int which(int p) const { return id[(size_t) p]; }
	void setWhich(int p, int b) { id[(size_t) p] = std::clamp(b, 0, 7); }
	bool empty(int p) const { for (int r = 0; r < kRows; ++r) for (int s = 0; s < kSteps; ++s) if (get(p, r, s)) return false; return true; }
	std::atomic<int> edits { 0 };                       // cambia a ogni modifica: la finestra sa quando rifare i disegni
private:
	static size_t at(int p, int r, int s) { return (size_t) ((p * kRows + r) * kSteps + s); }
	std::array<std::atomic<uint8_t>, (size_t) kPatterns * kRows * kSteps> cell {}; std::array<std::atomic<int>, kPatterns> id {};
};

struct Chop
{
	bool on = true; double chop = .35, ghost = .2, roll = .15, drop = 0, feel = 1, swing = 50; int slice = 1, seed = 1;
	bool operator==(const Chop&) const = default;
};
struct Row { double vel = 0; int hits = 1, sound = 0, cell = 0; bool added = false, dropped = false; };      // vel 0 = niente; added/dropped = fatto da Ghost/Drop
struct Cooked { int src = 0; double late = 0; std::array<Row, kRows> row; };

inline double chance(int seed, int kind, int v, int i, int r = 0)       // sempre lo stesso numero per gli stessi argomenti
{
	uint32_t h = (uint32_t) (seed + 1) * 0x9e3779b1u ^ (uint32_t) (kind + 1) * 0x85ebca6bu ^ (uint32_t) (v + 1) * 0xc2b2ae35u ^ (uint32_t) (i + 1) * 0x27d4eb2fu ^ (uint32_t) (r + 1) * 0x165667b1u;
	h = (h ^ h >> 15) * 0x2c1b3c6du; h = (h ^ h >> 12) * 0x297a2d39u; return (h ^ h >> 15) / 4294967296.0;
}
inline int sliceSteps(const Chop& c, int v) { return v == kFill ? 2 : kSliceSteps[c.slice]; }
// il passo s della variazione v
inline Cooked cook(const Bank& bank, int pat, const Chop& c, int v, int s)
{
	const bool on = c.on && v < kPlain, fill = v == kFill; const double chop = fill ? std::max(.9, c.chop) : on ? c.chop : 0, ghost = on ? c.ghost : 0, roll = fill ? std::max(.5, c.roll) : on ? c.roll : 0, drop = on ? c.drop : 0;
	const int L = sliceSteps(c, v), j = s / L; const bool move = chance(c.seed, 1, v, j) < chop * (s < L && ! fill ? .5 : 1); Cooked q;
	q.src = (move ? (int) (chance(c.seed, 2, v, j) * kSteps / L) : j) * L + s % L; q.late = std::min(.9, kFeel[q.src & 15] * c.feel + (s & 1 ? c.swing / 50 - 1 : 0));
	for (int r = 0; r < kRows; ++r) {
		auto& w = q.row[(size_t) r]; int k = bank.get(pat, r, q.src);
		if (r == 2 && ! k && chance(c.seed, 3, v, s) < ghost * (s & 1 ? .6 : .12)) { k = 1; w.added = true; }
		w.sound = r == 3 ? Kick : r == 2 ? (k == 1 ? Ghost : Snare) : r == 1 ? Ride : Crash;
		if (k && chance(c.seed, 4, v, s, r) < drop) { k = 0; w.dropped = ! w.added; w.added = false; }
		w.cell = k; if (! k) continue;
		w.hits = r > 0 && chance(c.seed, 5, v, s, r) < roll * (r == 1 ? .12 : .6) ? 2 + (int) (chance(c.seed, 6, v, s, r) * 3) : 1;
		w.vel = k == 1 ? (r == 2 ? .8 : .5) : r == 1 ? (q.src % 4 == 0 ? .85 : .72) : r == 0 ? .9 : q.src % 4 == 0 ? 1 : .94;
	}
	return q;
}
inline int64_t floorDiv(int64_t a, int64_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
inline int mod(int64_t a, int b) { const int r = (int) (a % b); return r < 0 ? r + b : r; }
}
