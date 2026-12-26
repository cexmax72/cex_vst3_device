// I dati di Cex OrbitDrum: 16 pattern (ognuno con la versione Fill) di 8 anelli fino a 64 passi.
// Ogni passo e' un solo numero atomico: la finestra scrive mentre il suono legge, senza attese.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cexod {
constexpr int kPatterns = 16, kTracks = 8, kSteps = 64, kConds = 22;
inline constexpr const char* kTrackNames[kTracks] { "Kick", "Snare", "Hat", "Open", "Clap", "Tom", "Rim", "Perc" };
// 1st e !1st: primo giro dopo Play. Pre: l'ultimo passo della traccia con una condizione ha suonato. a:b conta i giri
inline constexpr const char* kCondNames[kConds] { "-", "1st", "!1st", "Pre", "!Pre", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "1:8", "2:8", "3:8", "4:8", "5:8", "6:8", "7:8", "8:8" };
inline constexpr double kRates[9] { .25, 1.0 / 3, .5, 2.0 / 3, 1, 1.5, 2, 3, 4 };

enum Lane { Vel, Prob, Time, Ratchet, Pitch, Cut, Pan, Cond, kLanes };
struct Range { float lo, hi, def; };
inline constexpr Range kLane[kLanes] { { 0, 1, .8f }, { 0, 1, 1 }, { -.5f, .5f, 0 }, { 1, 8, 1 }, { -24, 24, 0 }, { -1, 1, 0 }, { -1, 1, 0 }, { 0, 21, 0 } };

struct Step
{
	bool on = false; std::array<float, kLanes> v { .8f, 1, 0, 1, 0, 0, 0, 0 };
	float operator[](int l) const { return v[(size_t) l]; }
	void set(int l, float x) { v[(size_t) l] = std::clamp(x, kLane[l].lo, kLane[l].hi); }
	uint64_t pack() const
	{
		uint64_t r = on ? 1 : 0; int at = 1;
		for (int l = 0; l < kLanes; ++l) { r |= (uint64_t) std::lround((v[(size_t) l] - kLane[l].lo) / (kLane[l].hi - kLane[l].lo) * (float) levels(l)) << at; at += 8; if (l == Ratchet) at -= 5; if (l == Pitch) at -= 2; if (l == Cond) at -= 3; }
		return r;
	}
	static Step unpack(uint64_t r)
	{
		Step s; s.on = r & 1; int at = 1;
		for (int l = 0; l < kLanes; ++l) { const int bits = l == Ratchet ? 3 : l == Pitch ? 6 : l == Cond ? 5 : 8; s.v[(size_t) l] = kLane[l].lo + (kLane[l].hi - kLane[l].lo) * (float) std::min((int) (r >> at & ((1u << bits) - 1)), levels(l)) / (float) levels(l); at += bits; }
		return s;
	}
	// quanti valori: 200 per quelli continui, cosi' anche zero e i centesimi sono esatti
	static constexpr int levels(int l) { return l == Ratchet ? 7 : l == Pitch ? 48 : l == Cond ? 21 : 200; }
};

struct Ring { int steps = 16, rate = 4, rotate = 0, autoRot = 0; float swing = 0; };

class Bank
{
public:
	Bank() { clearAll(); }
	void clearAll() { const auto e = Step().pack(); for (auto& a : cell) a.store(e, std::memory_order_relaxed); for (auto& f : fills) f = false; for (int p = 0; p < kPatterns; ++p) for (int t = 0; t < kTracks; ++t) setRing(p, t, {}); }
	Step get(int p, bool fill, int t, int i) const { return Step::unpack(raw(p, fill, t, i)); }
	uint64_t raw(int p, bool fill, int t, int i) const { return cell[index(p, fill && fills[(size_t) p].load(std::memory_order_acquire), t, i)].load(std::memory_order_relaxed); }
	// scrivendo la prima volta nel Fill, prima si copia il pattern: finche' nessuno lo tocca, Fill suona come il pattern
	void put(int p, bool fill, int t, int i, const Step& s) { if (fill) needFill(p); cell[index(p, fill, t, i)].store(s.pack(), std::memory_order_relaxed); }
	void putRaw(int p, bool fill, int t, int i, uint64_t v) { cell[index(p, fill, t, i)].store(v, std::memory_order_relaxed); }
	bool hasFill(int p) const { return fills[(size_t) p]; }
	void setFill(int p, bool b) { fills[(size_t) p].store(b, std::memory_order_release); }
	void needFill(int p) { if (hasFill(p)) return; for (int t = 0; t < kTracks; ++t) for (int i = 0; i < kSteps; ++i) cell[index(p, true, t, i)].store(cell[index(p, false, t, i)].load(std::memory_order_relaxed), std::memory_order_relaxed); setFill(p, true); }
	bool used(int p) const { for (int t = 0; t < kTracks; ++t) for (int i = 0; i < kSteps; ++i) if (raw(p, false, t, i) & 1) return true; return false; }

	Ring ring(int p, int t) const { const auto& r = rings[(size_t) (p * kTracks + t)]; Ring q; const int v = r.a.load(std::memory_order_relaxed); q.steps = (v & 127) + 1; q.rate = v >> 7 & 15; q.rotate = (v >> 11 & 127) - 64; q.autoRot = (v >> 18 & 127) - 64; q.swing = r.sw.load(std::memory_order_relaxed); return q; }
	void setRing(int p, int t, const Ring& q)
	{
		auto& r = rings[(size_t) (p * kTracks + t)];
		r.a.store((std::clamp(q.steps, 1, kSteps) - 1) | std::clamp(q.rate, 0, 8) << 7 | (std::clamp(q.rotate, -32, 32) + 64) << 11 | (std::clamp(q.autoRot, -16, 16) + 64) << 18, std::memory_order_relaxed); r.sw.store(std::clamp(q.swing, 0.0f, .5f), std::memory_order_relaxed);
	}
private:
	static size_t index(int p, bool fill, int t, int i) { return (size_t) (((p * 2 + (fill ? 1 : 0)) * kTracks + t) * kSteps + i); }
	struct Cell { std::atomic<int> a { 0 }; std::atomic<float> sw { 0 }; };
	std::array<std::atomic<uint64_t>, (size_t) kPatterns * 2 * kTracks * kSteps> cell;
	std::array<Cell, (size_t) kPatterns * kTracks> rings; std::array<std::atomic<bool>, kPatterns> fills {};
};

inline int wrap(int a, int n) { const int r = a % n; return r < 0 ? r + n : r; }
inline double stepsPerBeat(const Ring& r, bool divide, double bar) { return (divide ? r.steps / bar : 4.0) * kRates[r.rate]; }
inline int turnOffset(const Ring& r, int extra, int64_t cycle) { return (int) ((r.rotate + extra + (int64_t) r.autoRot * cycle) % r.steps); }
// la condizione c nel giro cycle; first = primo giro dopo Play, prev = esito dell'ultimo passo condizionato
inline bool meets(int c, int64_t cycle, int64_t first, bool prev)
{
	if (c < 1) return true;
	if (c == 1) return cycle == first; if (c == 2) return cycle != first; if (c == 3) return prev; if (c == 4) return ! prev;
	const int n = c < 7 ? 2 : c < 10 ? 3 : c < 14 ? 4 : 8, a = c - (c < 7 ? 5 : c < 10 ? 7 : c < 14 ? 10 : 14);
	return ((cycle % n) + n) % n == a;
}
inline double stepOffset(double time, int64_t k, double swing) { return std::clamp(time + ((k % 2) != 0 ? swing : 0.0), -.5, .95); }
}
