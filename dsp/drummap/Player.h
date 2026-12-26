// L'orologio di Cex DrumMap: passi con swing agganciati alla DAW o liberi, note precise al campione, e tre suoni semplici per ascoltare.
#pragma once
#include "Pattern.h"
#include "../permute/Player.h"

namespace cexdm {
using Clock = cexpm::Clock;
constexpr double kDiv[3] { .125, .25, .5 }, kNoteTime = .06;
inline double stepBeats(const Settings& s) { return s.sync ? kDiv[s.div] : .125; }
// lo swing ritarda il secondo sedicesimo di ogni ottavo, al massimo del 16% dell'ottavo
inline double swung(const Settings& s, int64_t k) { return mod(k, 4) >= 2 ? s.swing * .64 : 0; }

class Player
{
public:
	void prepare(double rate) { sr = rate; live = false; own = pos = 0; origin = next = shift = 0; queued = 0; }
	void restart() { again = true; }                           // dal passo 1, al prossimo passo
	bool running = false; double pos = 0; int64_t origin = 0, shift = 0;      // pos: passi dall'inizio del brano; shift: quanto la conta dei passi e' avanti sulla posizione

	// n campioni da c.ppq in poi. note(campione, parte, velocity, durata), halt() = ferma tutto subito
	template <typename Note, typename Halt> void run(Clock c, int n, const Settings& s, Note&& note, Halt&& halt)
	{
		if (! s.sync) c.bpm = s.rate; const double sb = stepBeats(s), ps = c.bpm / 60 / sr; const bool on = s.play && (! s.sync || c.playing); running = on;
		if (! on || synced != s.sync) { if (live) halt(); live = false; queued = 0; own = 0; synced = s.sync; origin = shift = 0; again = false; if (! on) { pos = (s.sync ? c.ppq : 0) / sb; return; } }
		double b = own; const double ll = c.loopEnd - c.loopStart; const bool lp = s.sync && c.loop && ll > 1e-6; bool fresh = ! live;
		if (s.sync) {
			b = c.ppq; if (lp && live && last < c.loopEnd && b >= c.loopEnd - 1e-9 && b < c.loopEnd + c.block) b -= ll;
			if (live) { const double p = pos * was; if (std::abs(b - p) < .02) b = p + (b - p) * .05; else { fresh = true; queued = 0; halt(); } }
		}
		if (std::abs(sb - was) > 1e-9) { fresh = true; was = sb; }
		if (fresh) jump((int64_t) std::ceil(b / sb - 1e-3), live); live = true; last = b; if (again) { again = false; origin = next; }
		int guard = 0;
		for (int i = 0; i < n;) {
			const bool in = lp && b < c.loopEnd - 1e-9; const int m = in ? std::clamp((int) std::ceil((c.loopEnd - b) / ps - 1e-6), 1, n - i) : n - i; const double end = std::min(b + m * ps, in ? c.loopEnd : 1e18);
			for (double t; (t = ((double) next + swung(s, next)) * sb) < end - 1e-9 && guard < 512; ++next, ++guard) {
				const double at = i + std::max(0.0, (t - b) / ps), per = sb / ps; const Rhythm y(s, shift);
				for (int p = 0; p < kParts; ++p) if (s.part[(size_t) p].on) Rhythm::notes(y.at(p, next - origin), [&](double d, int v, double len) { if (queued < (int) queue.size()) queue[(size_t) queued++] = { at + d * per, std::max(.005 * sr, std::min(kNoteTime * sr, len * per)), p, v }; });
			}
			i += m; b += m * ps; if (in && b >= c.loopEnd - 1e-9) { b = c.loopStart + std::max(0.0, b - c.loopEnd); last = b; jump((int64_t) std::ceil(c.loopStart / sb - 1e-3), true); }
		}
		for (;;) { int k = -1; for (int i = 0; i < queued; ++i) if (std::floor(queue[(size_t) i].at + .5) < n && (k < 0 || queue[(size_t) i].at < queue[(size_t) k].at)) k = i; if (k < 0) break; const auto q = queue[(size_t) k]; note(std::clamp((int) std::floor(q.at + .5), 0, n - 1), q.part, q.vel, q.len); for (int i = k; i < queued - 1; ++i) queue[(size_t) i] = queue[(size_t) i + 1]; --queued; }
		for (int i = 0; i < queued; ++i) queue[(size_t) i].at -= n; pos = b / sb; if (! s.sync) own = b;
	}
private:
	// saltando, le irregolarita' senza Repeat vanno avanti e non ricominciano
	void jump(int64_t k, bool goOn) { if (goOn) shift += next - k; next = k; }
	struct Q { double at, len; int part, vel; }; std::array<Q, 256> queue {}; int queued = 0; int64_t next = 0; double sr = 48000, own = 0, last = 0, was = .125; bool live = false, synced = true, again = false;
};

// cassa, rullante e charleston essenziali, solo per ascoltare senza collegare niente
class Kit
{
public:
	void prepare(double rate) { sr = rate; v = {}; }
	void hit(int at, int part, int vel) { v[(size_t) part] = { true, at, 0, 0, 1, 0, .5 * std::pow(vel / 127.0, 1.5) }; }
	void halt() { for (auto& q : v) q.on = false; }
	void add(float* L, float* R, int n)
	{
		static constexpr double len[kParts] { .11, .06, .02 };
		for (int p = 0; p < kParts; ++p) {
			auto& q = v[(size_t) p]; if (! q.on) continue; const double dn = std::exp(-1 / (len[p] * sr)), lp = 1 - std::exp(-2 * 3.141592653589793 * (p == 1 ? 1500 : 7000) / sr);
			for (int i = 0; i < n; ++i) {
				if (q.wait > 0) { --q.wait; continue; } q.env *= dn; if (q.env < 1e-4) { q.on = false; break; } q.age += 1 / sr; seed = seed * 1664525u + 1013904223u; const double z = seed / 2147483648.0 - 1; q.low += lp * (z - q.low);
				q.ph += (p == 0 ? 48 + 150 * std::exp(-q.age / .02) : 190) / sr; q.ph -= std::floor(q.ph); const double w = std::sin(6.283185307179586 * q.ph), y = p == 0 ? w : p == 1 ? .5 * w + .5 * (z - q.low) : .5 * (z - q.low); const auto x = (float) (y * q.env * q.amp * std::min(1.0, q.age * 1500)); L[i] += x; R[i] += x;
			}
		}
	}
private:
	struct V { bool on = false; int wait = 0; double ph = 0, age = 0, env = 1, low = 0, amp = 0; }; std::array<V, kParts> v {}; double sr = 48000; uint32_t seed = 1;
};
}
