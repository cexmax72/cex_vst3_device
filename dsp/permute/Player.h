// L'orologio di Cex Permute: note scelte o tenute, cicli e passi precisi al campione.
#pragma once
#include "Orders.h"
#include <bitset>

namespace cexpm {
struct Clock { double ppq = 0, bpm = 120; bool playing = false, loop = false; double loopStart = 0, loopEnd = 0, block = .5; };      // block = durata del blocco in battiti
struct Settings
{
	bool keys = false, latch = false, sync = true, play = true; int root = 0, scale = 0, octave = 3; std::array<bool, kMax> on {}; Melody melody;
	int rate = 2, rests = 0, velocity = 90, accent = 20; double gate = 60;
};
struct Notes { int n = 0; std::array<int, kMax> pitch {}; bool operator==(const Notes&) const = default; };
inline int degree(int scale, int i) { const auto& s = kScale[scale]; return s.iv[i % s.n] + 12 * (i / s.n); }
inline Notes fromScale(const Settings& s) { Notes r; for (int i = 0; i < kMax; ++i) if (s.on[(size_t) i]) if (const int p = 12 * (s.octave + 2) + s.root + degree(s.scale, i); p < 128) r.pitch[(size_t) r.n++] = p; return r; }
inline int velocityOf(const Settings& s, int step) { return std::clamp(s.velocity + (step == 0 ? s.accent : 0), 1, 127); }

class Player
{
public:
	void prepare(double rate) { sr = rate; live = false; begin = false; own = pos = 0; origin = next = 0; held.reset(); latched.reset(); step = 0; }

	// ---- tasti. Restituisce true se le note che suonano vanno fermate
	bool key(int p, bool down, const Settings& s)
	{
		const bool before = held.any();
		if (down) { if (! before) latched.reset(); held.set((size_t) p); latched.set((size_t) p); if (s.keys && ! before) { begin = true; return true; } return false; }
		held.reset((size_t) p); return s.keys && before && notes(s).n == 0;
	}
	// un clic sulla tastiera della finestra: aggiunge o toglie una nota, senza ricominciare da capo se ce ne sono gia'
	bool toggle(int p, const Settings& s)
	{
		const bool was = (s.latch ? latched : held).test((size_t) p); const int n = notes(s).n;
		if (was) { held.reset((size_t) p); latched.reset((size_t) p); return s.keys && notes(s).n == 0; }
		held.set((size_t) p); latched.set((size_t) p); if (s.keys && n == 0) { begin = true; return true; } return false;
	}
	void latchOn() { latched = held; }
	void restart() { origin = 0; }
	const std::bitset<128>& down() const { return held; }
	Notes notes(const Settings& s) const
	{
		if (! s.keys) return fromScale(s); Notes r; const auto& k = s.latch ? latched : held; for (int p = 0; p < 128 && r.n < kMax; ++p) if (k.test((size_t) p)) r.pitch[(size_t) r.n++] = p; return r;
	}

	// n campioni da c.ppq in poi. note(campione, altezza, velocity, durata in campioni); halt(campione) = ferma tutto
	template <typename Note, typename Halt> void run(Clock c, int n, const Settings& s, Note&& note, Halt&& halt)
	{
		const double sb = kBeats[s.rate], ps = c.bpm / 60 / sr; const bool on = s.play && (! s.sync || c.playing); running = on;
		if (! on || synced != s.sync) { if (live) halt(0); live = false; own = 0; origin = 0; synced = s.sync; if (! on) { begin = false; pos = s.sync ? c.ppq : 0; step = floorStep(pos, sb); rateWas = s.rate; return; } }
		double b = own; const double ll = c.loopEnd - c.loopStart; const bool lp = s.sync && c.loop && ll > 1e-6; bool fresh = ! live;
		if (s.sync) {
			b = c.ppq; if (lp && live && last < c.loopEnd && b >= c.loopEnd - 1e-9 && b < c.loopEnd + c.block) b -= ll;
			if (live) { if (std::abs(b - pos) < .02) b = pos + (b - pos) * .05; else { fresh = true; halt(0); } }                       // l'incertezza dell'host non sposta le note; un salto si'
		}
		if (rateWas != s.rate) { rateWas = s.rate; fresh = true; origin = 0; }
		if (fresh) { next = (int64_t) std::ceil(b / sb - 1e-3); if (s.sync && origin > next) origin = 0; }
		if (begin) { next = origin = (int64_t) std::ceil((b - .06 * c.bpm / 60) / sb - 1e-6); begin = false; }                              // il primo tasto fa partire il ciclo, anche se e' un po' in ritardo
		live = true; last = b; const auto q = notes(s); const int L = q.n + s.rests;
		for (int i = 0; i < n;) {
			const bool in = lp && b < c.loopEnd - 1e-9; const int m = in ? std::clamp((int) std::ceil((c.loopEnd - b) / ps - 1e-6), 1, n - i) : n - i; const double end = b + m * ps;
			for (; (double) next * sb < std::min(end, in ? c.loopEnd : 1e18) - 1e-9; ++next) {
				const int64_t w = next - origin; if (q.n == 0 || w < 0) continue; const int k = (int) (w % L); if (k >= q.n) continue;
				const auto o = unrank(numberAt(s.melody, q.n, changeOf(s.melody, w / L)), q.n);
				note(i + std::clamp((int) std::lround(((double) next * sb - b) / ps), 0, m - 1), q.pitch[(size_t) o[(size_t) k]], velocityOf(s, k), std::max(.01 * sr, sb / ps * s.gate / 100));
			}
			i += m; b = end; if (in && b >= c.loopEnd - 1e-9) { b = c.loopStart + std::max(0.0, b - c.loopEnd); last = b; next = (int64_t) std::ceil(c.loopStart / sb - 1e-3); if (origin > next) origin = 0; }
		}
		pos = b; if (! s.sync) own = b; step = floorStep(b, sb);
	}
	bool running = false; int64_t step = 0;                    // passi dall'inizio del ciclo 0
private:
	int64_t floorStep(double b, double sb) const { return (int64_t) std::floor(b / sb + 1e-6) - origin; }
	double sr = 48000, own = 0, pos = 0, last = 0; int64_t next = 0, origin = 0; bool live = false, begin = false, synced = true; int rateWas = 2; std::bitset<128> held, latched;
};

// Un suono semplice, solo per ascoltare senza collegare uno strumento
class Tone
{
public:
	void prepare(double rate) { sr = rate; for (auto& v : voice) v = {}; }
	void note(int at, int pitch, int vel, double len) { auto* q = &voice[0]; for (auto& v : voice) if (v.age > q->age || ! v.on) { q = &v; if (! v.on) break; } *q = { true, at, len, 0, 440 * std::pow(2.0, (pitch - 69) / 12.0) / sr, .22 * std::pow(vel / 127.0, 1.5), 1, 0, 0 }; }
	void halt(int at) { for (auto& v : voice) if (v.on) v.len = std::min(v.len, (double) std::max(0, at - v.wait)); }
	void add(float* L, float* R, int n)
	{
		const double up = 1 / (.003 * sr), dn = std::exp(-1 / (.5 * sr)), off = std::exp(-1 / (.02 * sr));
		for (auto& v : voice) {
			if (! v.on) continue;
			for (int i = 0; i < n; ++i) {
				if (v.wait > 0) { --v.wait; continue; } v.up = std::min(1.0, v.up + up); v.env *= dn; if (++v.age > v.len) v.env *= off; if (v.env < 1e-4) { v.on = false; break; }
				v.ph += v.inc; if (v.ph >= 1) v.ph -= 1; const double w = 6.283185307179586 * v.ph; double y = std::sin(w); if (v.inc < .15) y -= std::sin(3 * w) / 9; if (v.inc < .09) y += std::sin(5 * w) / 25; const auto x = (float) (y * v.env * v.up * v.amp); L[i] += x; R[i] += x;
			}
		}
	}
private:
	struct V { bool on = false; int wait = 0; double len = 0, ph = 0, inc = 0, amp = 0, env = 0, up = 0; int64_t age = 0; }; std::array<V, 12> voice {}; double sr = 48000;
};
}
