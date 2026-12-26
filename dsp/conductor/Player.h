// L'orologio di Cex Conductor: compone poco prima di suonare, segue la DAW o va da solo, e tiene in ordine le note. Codice nostro.
#pragma once
#include "Composer.h"
#include "../permute/Player.h"

namespace cexcd {
using Clock = cexpm::Clock;
// quello che il compositore dice: t e' in battiti da quando suona, song la posizione nel brano
struct Event
{
	enum Type : int8_t { NoteOn, Release, NewChord, BreathOn, BreathOff, Bar, Halt }; Type type = NoteOn; int8_t part = 0; int16_t pitch = 0, vel = 0; double t = 0, len = 0, song = 0; int64_t step = 0; ChordInfo chord;
};

// Il compositore con la sua posizione. Copiato, corre avanti e dice che cosa verra'.
struct Core
{
	Composer c; Settings s; List<int, 16> early; bool live = false, loop = false; int64_t next = 0, count = 0; int wraps = 0; double pos = 0, t = 0, ls = 0, le = 0, sb = .5;

	void begin(const Settings& q, double at) { s = q; sb = kSteps[s.step]; c.begin(s); pos = at; wraps = 0; live = true; next = (int64_t) std::floor(at / sb + 1e-6); if ((at - (double) next * sb) / s.bps > .08) ++next; }
	// fermo: pronto a partire da qui, con i tasti premuti intanto
	void ready(const Settings& q, double at) { begin(q, at); for (int a : early) if (a == Composer::NewKey) c.act(a); else c.choose(a == Composer::Next ? c.cur + 1 : a - Composer::Jump0); }
	double ahead() const { return (double) next * sb - pos + wraps * (le - ls); }
	// il brano e' saltato, o la griglia e' cambiata: riparte dal passo che viene dopo `from` battiti
	void align(double from) { wraps = 0; next = (int64_t) std::ceil((pos + from) / sb - 1e-6); wrap(); }
	void setLoop(bool on, double a, double b) { if (on == loop && (! on || (a == ls && b == le))) return; const double d = std::max(0.0, ahead()); const bool cut = wraps > 0 || on; loop = on; ls = a; le = b; if (live && cut) align(d); }
	void setStep() { const double q = kSteps[s.step]; if (q == sb) return; const double d = std::max(0.0, ahead()); sb = q; if (live) align(d); }
	void move(double beats) { pos += beats; t += beats; while (wraps > 0 && pos >= le - 1e-9) { pos -= le - ls; --wraps; } }
	template <typename F> void act(int what, F&& say) { const bool was = c.breathLeft > 0, on = c.act(what); if (! on && was == (c.breathLeft > 0)) return; auto a = make(Event::Halt, 0, 0), b = make(on ? Event::BreathOn : Event::BreathOff, 0, 0); a.step = b.step = count - 1; say(a); say(b); }
	// compone un passo e va avanti
	template <typename F> void one(F&& say)
	{
		const double at = std::max(0.0, ahead()), song = (double) next * sb; const bool was = c.breathLeft > 0; const int before = c.serial;
		c.apply(s, [&](int p) { say(make(Event::Release, p, at)); }); if (fmodp(song, s.bar) < 1e-6) say(make(Event::Bar, 0, at));
		List<Event, 96> notes; c.step(next, sb, [&](int p, int pitch, int vel, double late, double dur) { auto e = make(Event::NoteOn, p, std::max(0.0, at + late * s.bps)); e.pitch = (int16_t) pitch; e.vel = (int16_t) vel; e.len = dur * s.bps; notes.add(e); }, [&](int p) { say(make(Event::Release, p, std::max(0.0, at - .001 * s.bps))); });
		if (was && c.breathLeft <= 0) say(make(Event::BreathOff, 0, at)); if (! was && c.breathLeft > 0) say(make(Event::BreathOn, 0, at)); if (c.serial != before) { auto e = make(Event::NewChord, 0, at); e.chord = c.chord; say(e); }
		for (const auto& e : notes) say(e); ++next; ++count; wrap();
	}
private:
	void wrap() { if (loop && le - ls > sb * .5 && (double) next * sb >= le - 1e-9 && (wraps > 0 || pos < le - 1e-9)) { next = (int64_t) std::ceil(ls / sb - 1e-9); ++wraps; c.jumped(); } }
	Event make(Event::Type y, int p, double in) const { Event e; e.type = y; e.part = (int8_t) p; e.t = t + in; e.song = pos + in; if (loop && pos < le) while (e.song >= le - 1e-9 && wraps > 0) e.song -= le - ls; e.step = count; return e; }
};

// Le note scritte e quelle che suonano, in campioni. Una nota ripetuta chiude quella di prima; release chiude una parte.
class Voices
{
public:
	void clear() { n = 0; }
	void add(int part, int pitch, int vel, int ch, double on, double off)
	{
		for (int i = 0; i < n; ++i) { auto& v = l[(size_t) i]; if (v.part != part || v.pitch != pitch) continue; if (std::abs(v.on - on) < 1 && ! v.started) return; if (v.on < on && v.off > on) v.off = on; if (v.on > on && off > v.on) off = v.on; } if (n < (int) l.size()) l[(size_t) n++] = { on, std::max(on + 1, off), part, pitch, vel, ch, false };
	}
	void release(int part, double at) { for (int i = 0; i < n;) { auto& v = l[(size_t) i]; if ((part < 0 || v.part == part) && v.off > at) { if (! v.started && v.on >= at) { l[(size_t) i] = l[(size_t) --n]; continue; } v.off = std::max(v.on, at); } ++i; } }
	// play(campione, voce) e stop(campione, voce), in ordine di tempo; poi tutto va indietro di `size` campioni
	template <typename P, typename Q> void run(int size, P&& play, Q&& stop)
	{
		for (;;) {
			int k = -1; double best = size - .5; for (int i = 0; i < n; ++i) { const auto& v = l[(size_t) i]; const double t = v.started ? v.off : v.on + 1e-3; if (t < best) { best = t; k = i; } } if (k < 0) break;
			auto& v = l[(size_t) k]; const int at = std::clamp((int) std::floor(best + .5), 0, size - 1); if (v.started) { stop(at, v); l[(size_t) k] = l[(size_t) --n]; } else { v.started = true; play(at, v); }
		}
		for (int i = 0; i < n; ++i) { l[(size_t) i].on -= size; l[(size_t) i].off -= size; }
	}
	struct Voice { double on, off; int part, pitch, vel, ch; bool started; }; int size() const { return n; } const Voice& operator[](int i) const { return l[(size_t) i]; }
private:
	std::array<Voice, 256> l {}; int n = 0;
};

// Suoni semplici per ascoltare le cinque parti senza collegare niente
class Band
{
public:
	void prepare(double rate) { sr = rate; v = {}; k2 = std::exp(-2 / sr); k5 = std::exp(-5 / sr); k50 = std::exp(-50 / sr); }
	void on(int at, int part, int pitch, int vel) { auto* q = &v[0]; for (auto& x : v) { if (! x.on) { q = &x; break; } if (x.env < q->env) q = &x; } *q = {}; q->on = q->held = true; q->wait = at; q->part = part; q->pitch = pitch; q->amp = std::pow(vel / 127.0, 1.5) * (part == Perc ? .35 : .2); q->hz = 440 * std::pow(2, (pitch - 69) / 12.0); }
	void off(int at, int part, int pitch) { for (auto& q : v) if (q.on && q.held && q.part == part && q.pitch == pitch) { q.held = false; q.stop = at; } }
	void halt() { for (auto& q : v) if (q.held) { q.held = false; q.stop = 0; } }
	void add(float* L, float* R, int n)
	{
		static constexpr double attack[] { .006, .01, .12, .02, .001 }, release[] { .25, .12, .5, .4, .05 };
		for (auto& q : v) {
			if (! q.on) continue; const double up = 1 - std::exp(-1 / (attack[q.part] * sr)), down = std::exp(-1 / (release[q.part] * sr)); const int d = mod(q.pitch, 12); const double drum = std::exp(-1 / ((d == 0 ? .1 : d == 2 ? .06 : d == 6 ? .02 : .09) * sr));
			for (int i = 0; i < n; ++i) {
				if (q.wait > 0) { --q.wait; continue; } const bool held = q.held || i < q.stop; double x;
				if (q.part == Perc) { if (q.age == 0) q.env = 1; q.env *= drum; seed = seed * 1664525u + 1013904223u; const double z = seed / 2147483648.0 - 1; q.low += .3 * (z - q.low); q.ph += (d == 0 ? 48 + 150 * (q.d5 *= k50) : 190) / sr; const double w = std::sin(6.283185307179586 * q.ph); x = d == 0 ? w : d == 2 ? .5 * w + .5 * (z - q.low) : .5 * (z - q.low); }
				else { q.env += held ? up * (1 - q.env) : 0; if (! held) q.env *= down; q.ph += q.hz / sr; const double w = 6.283185307179586 * q.ph, a = std::sin(w); x = a + .5 * a * std::cos(w) * (q.d2 *= k2) + .1 * (3 * a - 4 * a * a * a) * (q.d5 *= k5); }
				q.ph -= std::floor(q.ph); q.age += 1 / sr; if (q.env < 1e-4 && (! held || q.part == Perc)) { q.on = false; break; } const auto y = (float) (x * q.env * q.amp * std::min(1.0, q.age * 1000)); L[i] += y; R[i] += y;
			}
			q.stop = 0;
		}
	}
private:
	struct V { bool on = false, held = false; int wait = 0, stop = 0, part = 0, pitch = 0; double env = 0, ph = 0, age = 0, low = 0, amp = 0, hz = 0, d2 = 1, d5 = 1; }; std::array<V, 32> v {}; double sr = 48000, k2 = 1, k5 = 1, k50 = 1; uint32_t seed = 1;
};
}
