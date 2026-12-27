// Cex Shatter: le sedici scene. Ogni scena ha undici corsie (dieci effetti piu' Random), sedici passi e dieci valori per corsia.
// La finestra scrive, il suono legge: celle e valori sono atomici, il motore ne tiene una copia e la rifa' quando cambia il numero di versione.
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <functional>

namespace cexsh {
constexpr int kScenes = 16, kLanes = 11, kSteps = 16, kValues = 10, kEffects = 10, kRandom = 10, kDivs = 14;
constexpr const char* kLaneNames[kLanes] { "Retrig", "Shuffle", "Stretch", "Reverse", "Tape", "Gate", "Delay", "Drive", "Crush", "Ring", "Random" };
constexpr const char* kValueNames[kEffects][4] { { "Division", "Decay", "Pitch", "Accel" }, { "Slice", "Amount", "Range", "Reverse" }, { "Speed", "Grain", "Jitter", "Pitch" }, { "Length", "Chance", "Fade", "Pitch" }, { "Time", "Curve", "Mode", "Wow" },
	{ "Division", "Width", "Shape", "Swing" }, { "Time", "Feedback", "Width", "Tail" }, { "Amount", "Type", "Tone", "Bias" }, { "Rate", "Bits", "Jitter", "Smooth" }, { "Freq", "Depth", "Sweep", "Stereo" } };
constexpr const char* kDivNames[kDivs] { "1/2", "1/4D", "1/4", "1/8D", "1/4T", "1/8", "1/16D", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64", "1/128" };
constexpr double kDivBeats[kDivs] { 2, 1.5, 1, .75, 2.0 / 3, .5, .375, 1.0 / 3, .25, 1.0 / 6, .125, 1.0 / 12, .0625, .03125 };
constexpr float d13(int i) { return (float) i / 13.0f; }
constexpr float kStart[kEffects][4] { { d13(8), .2f, .5f, .5f }, { d13(8), .7f, .2f, .2f }, { .3f, .5f, .15f, .5f }, { d13(5), 1, .4f, .5f }, { 1, .6f, 0, 0 }, { d13(10), .5f, .2f, 0 }, { d13(6), .5f, .6f, .5f }, { .5f, 0, .75f, 0 }, { .55f, .45f, 0, 0 }, { .6f, 1, .5f, 0 } };
constexpr float startValue(int lane, int i) { return lane == kRandom ? .5f : i < 4 ? kStart[lane][i] : i == 6 ? 2.0f / 3 : i == 7 ? 1.0f : i > 7 ? 0.0f : .5f; }

struct Scene
{
	std::array<std::array<uint8_t, kSteps>, kLanes> cell {};                    // 0 vuoto, 1 comincia un blocco, 2 il blocco continua
	std::array<std::array<float, kValues>, kLanes> value {};
	bool operator==(const Scene&) const = default;
};

class Bank
{
public:
	Bank() { for (int s = 0; s < kScenes; ++s) for (int l = 0; l < kLanes; ++l) for (int i = 0; i < kValues; ++i) v[at(s, l, i)] = startValue(l, i); }
	int cell(int s, int l, int i) const { return c[cat(s, l, i)].load(std::memory_order_relaxed); }
	float value(int s, int l, int i) const { return v[at(s, l, i)].load(std::memory_order_relaxed); }
	void setCell(int s, int l, int i, int x) { c[cat(s, l, i)].store((uint8_t) x, std::memory_order_relaxed); fix(s, l); cells.fetch_add(1, std::memory_order_release); }
	void setValue(int s, int l, int i, float x) { v[at(s, l, i)].store(std::isfinite(x) ? x < 0 ? 0 : x > 1 ? 1 : x : 0, std::memory_order_relaxed); values.fetch_add(1, std::memory_order_release); }
	void block(int s, int l, int a, int n) { for (int i = 0; i < n && a + i < kSteps; ++i) c[cat(s, l, a + i)].store(i ? 2 : 1, std::memory_order_relaxed); fix(s, l); cells.fetch_add(1, std::memory_order_release); }
	Scene get(int s) const { Scene r; for (int l = 0; l < kLanes; ++l) { for (int i = 0; i < kSteps; ++i) r.cell[(size_t) l][(size_t) i] = (uint8_t) cell(s, l, i); for (int i = 0; i < kValues; ++i) r.value[(size_t) l][(size_t) i] = value(s, l, i); } return r; }
	void put(int s, const Scene& q) { for (int l = 0; l < kLanes; ++l) { for (int i = 0; i < kSteps; ++i) c[cat(s, l, i)].store(q.cell[(size_t) l][(size_t) i], std::memory_order_relaxed); fix(s, l); for (int i = 0; i < kValues; ++i) setValue(s, l, i, q.value[(size_t) l][(size_t) i]); } cells.fetch_add(1, std::memory_order_release); }
	bool used(int s) const { for (int l = 0; l < kLanes; ++l) for (int i = 0; i < kSteps; ++i) if (cell(s, l, i)) return true; return false; }
	// il blocco che contiene il passo i: inizio e lunghezza, 0 = passo vuoto
	int span(int s, int l, int i, int& from) const { from = i; if (! cell(s, l, i)) return 0; while (from > 0 && cell(s, l, from) == 2) --from; int to = i; while (to + 1 < kSteps && cell(s, l, to + 1) == 2) ++to; return to - from + 1; }
	std::atomic<uint32_t> cells { 1 }, values { 1 };

	// ---- caso: u() da' un numero fra 0 e 1
	using Dice = std::function<float()>;
	void randomValues(int s, int l, const Dice& u)
	{
		if (l == kRandom) { for (int i = 0; i < kValues; ++i) { const float x = u(); setValue(s, l, i, u() < .25f ? 0 : x); } return; }
		for (int i = 0; i < 4; ++i) setValue(s, l, i, u()); for (int i = 4; i < 6; ++i) { const float x = .2f + .6f * u(); setValue(s, l, i, u() < .3f ? x : .5f); }
		setValue(s, l, 6, startValue(l, 6)); { const float x = .4f + .6f * u(); setValue(s, l, 7, u() < .7f ? 1 : x); } if (l == 7) setValue(s, l, 0, .2f + .6f * value(s, l, 0));
	}
	void nudgeValues(int s, int l, const Dice& u) { for (int i = 0; i < (l == kRandom ? kValues : 4); ++i) setValue(s, l, i, value(s, l, i) + (u() - .5f) * .25f); }
	void clear(int s) { for (int l = 0; l < kLanes; ++l) for (int i = 0; i < kSteps; ++i) c[cat(s, l, i)].store(0, std::memory_order_relaxed); cells.fetch_add(1, std::memory_order_release); }
	void random(int s, const Dice& u)
	{
		clear(s); for (int k = 0; k < 10; ++k) { const int l = pick(u, kLanes), a = pick(u, kSteps), n = 1 + (int) (u() * 3.5f); block(s, l, a, n); }
		for (int l = 0; l < kLanes; ++l) randomValues(s, l, u);
	}
	void mutate(int s, const Dice& u)
	{
		for (int k = 0; k < 3; ++k) { const int l = pick(u, kLanes), i = pick(u, kSteps); if (cell(s, l, i)) setCell(s, l, i, 0); else block(s, l, i, 1 + pick(u, 2)); }
		for (int l = 0; l < kLanes; ++l) nudgeValues(s, l, u);
	}
	void demo() { static constexpr int b[][3] { { 0, 4, 2 }, { 0, 12, 3 }, { 1, 8, 2 }, { 2, 2, 1 }, { 3, 6, 1 }, { 4, 14, 2 }, { 5, 10, 2 }, { 6, 6, 2 }, { 7, 0, 2 }, { 8, 9, 2 }, { 10, 3, 1 } }; for (const auto& q : b) block(0, q[0], q[1], q[2]); }

	// ---- le due tabelle del motore, vedi shatter.genexpr
	static constexpr int kCellSize = kScenes * kLanes * kSteps * 4, kParSize = 1800;
	void writeCells(float* d) const { for (int s = 0; s < kScenes; ++s) for (int l = 0; l < kLanes; ++l) for (int i = 0; i < kSteps; ++i) { int from; const int n = span(s, l, i, from); float* q = d + ((s * kLanes + l) * kSteps + i) * 4; q[0] = n ? 1.0f : 0.0f; q[1] = (float) (i - from); q[2] = (float) (n ? n : 1); q[3] = 0; } }
	void writeValues(float* p) const { for (int s = 0; s < kScenes; ++s) for (int l = 0; l < kLanes; ++l) for (int i = 0; i < kValues; ++i) p[(s * kLanes + l) * kValues + i] = value(s, l, i); for (int i = 0; i < kDivs; ++i) p[1760 + i] = (float) kDivBeats[i]; }
private:
	static size_t at(int s, int l, int i) { return (size_t) ((s * kLanes + l) * kValues + i); }
	static size_t cat(int s, int l, int i) { return (size_t) ((s * kLanes + l) * kSteps + i); }
	static int pick(const Dice& u, int n) { const int i = (int) (u() * (float) n); return i < 0 ? 0 : i >= n ? n - 1 : i; }
	void fix(int s, int l) { for (int i = 0; i < kSteps; ++i) if (cell(s, l, i) == 2 && (i == 0 || ! cell(s, l, i - 1))) c[cat(s, l, i)].store(1, std::memory_order_relaxed); }
	std::array<std::atomic<uint8_t>, (size_t) (kScenes * kLanes * kSteps)> c {}; std::array<std::atomic<float>, (size_t) (kScenes * kLanes * kValues)> v {};
};

// Il caso del motore, rifatto per lo schermo: che cosa succede al blocco che comincia al passo a, nel giro cyc
inline double hash(double x) { const double h = std::sin(x * 12.9898 + 78.233) * 43758.5453; return h - std::floor(h); }
inline bool plays(int lane, double cyc, int a, double seed, double chance) { return hash((cyc * 16 + a) * .917 + seed * .311 + (lane == kRandom ? 235 : 5 + 23 * lane)) < chance; }
inline int chosen(const Bank& b, int s, double cyc, int a, double seed)                      // l'effetto scelto da Random, -1 = nessuno
{
	double sum = 0; for (int i = 0; i < kEffects; ++i) sum += b.value(s, kRandom, i); const double h = hash((cyc * 16 + a) * .613 + seed * .177 + 99) * sum; double to = 0; int r = -1;
	for (int i = 0; i < kEffects; ++i) { const double from = to, w = b.value(s, kRandom, i); to += w; if (w > 0 && h >= from && h < to) r = i; } return r;
}
}
