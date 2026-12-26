// Il compositore di Cex Conductor: melodia, basso, accordi, note fantasma e percussioni su accordi che si muovono.
// Stesse regole di cd_engine.js del device M4L cex_midi_Conductor, codice nostro. L'idea di un "direttore" per musica ambient viene da AMBIENTWS: il suo codice non e' stato ne' letto ne' usato.
// Tutto lo stato sta qui dentro e i numeri a caso dipendono da Take: copiando l'oggetto e facendolo correre avanti si sa che cosa suonera'.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace cexcd {
constexpr int kParts = 5, kScales = 15;
enum Part { Melody, Bass, Chords, Ghost, Perc };
enum Progression { Classic, Pedal, Falling, Rising, Wander };
enum ChordType { Color, Triad, Seventh, Sus, Quartal, Fifths, Cluster, Drone };
enum Mode { Free, Up, Down, UpDown, Converge, Random, PedalNote, Wave, Motif, Answer, Long, Canon };
constexpr double kChordBars[6] { .5, 1, 2, 4, 8, 16 }, kSteps[3] { 1, .5, .25 };
constexpr int kDrums[4] { 36, 38, 42, 46 };      // cassa, rullante, charleston chiuso e aperto

template <typename T, int N> struct List
{
	std::array<T, N> v {}; int n = 0;
	List() = default; List(std::initializer_list<T> l) { for (const auto& x : l) add(x); }
	void add(const T& x) { if (n < N) v[(size_t) n++] = x; } void clear() { n = 0; } bool empty() const { return n == 0; }
	T& operator[](int i) { return v[(size_t) i]; } const T& operator[](int i) const { return v[(size_t) i]; } T* begin() { return v.data(); } T* end() { return v.data() + n; } const T* begin() const { return v.data(); } const T* end() const { return v.data() + n; }
	bool has(const T& x) const { return std::find(begin(), end(), x) != end(); } int find(const T& x) const { const auto i = (int) (std::find(begin(), end(), x) - begin()); return i < n ? i : -1; }
	void drop(int i) { for (int k = i; k < n - 1; ++k) v[(size_t) k] = v[(size_t) k + 1]; --n; }
};
using Notes = List<int, 32>;
struct Shape { int r = 0; List<int, 4> b; List<int, 2> x; };
struct Scale { List<int, 7> iv; bool own = true; std::array<Shape, 4> ch {}; std::array<int, 4> deg {}; };
// quattro accordi per scala: r fondamentale, b note sempre suonate, x note aggiunte da Color; per i modi, terze su quattro gradi
inline const Scale kScale[kScales] {
	{ { 0, 2, 3, 7, 8 }, true, { { { 0, { 0, 3, 7 }, { 12, 14 } }, { 8, { 8, 12, 15 }, { 19, 24 } }, { 7, { 7, 12, 14 }, { 19, 24 } }, { 0, { 3, 7, 12 }, { 14, 20 } } } }, {} },
	{ { 0, 1, 5, 7, 8 }, true, { { { 0, { 0, 5, 7 }, { 12, 13 } }, { 5, { 5, 8, 12 }, { 17, 19 } }, { 1, { 1, 5, 8 }, { 12, 19 } }, { 5, { 8, 12, 17 }, { 19, 24 } } } }, {} },
	{ { 0, 4, 5, 7, 11 }, true, { { { 0, { 0, 4, 7 }, { 11, 16 } }, { 5, { 5, 7, 12 }, { 17, 16 } }, { 4, { 4, 7, 11 }, { 16, 12 } }, { 7, { 7, 11, 17 }, { 19, 24 } } } }, {} },
	{ { 0, 2, 4, 5, 7, 9, 11 }, true, { { { 0, { 0, 4, 7, 11 }, { 12, 14 } }, { 9, { 9, 12, 16 }, { 19, 23 } }, { 5, { 5, 9, 12, 16 }, { 17, 19 } }, { 7, { 7, 11, 14 }, { 19, 21 } } } }, {} },
	{ { 0, 1, 5, 6, 10 }, true, { { { 0, { 0, 5, 10 }, { 13, 18 } }, { 6, { 6, 10, 13 }, { 17, 24 } }, { 10, { 10, 13, 17 }, { 24, 18 } }, { 5, { 5, 10, 12 }, { 18, 25 } } } }, {} },
	{ { 0, 1, 5, 7, 10 }, true, { { { 0, { 0, 5, 7 }, { 10, 13 } }, { 1, { 1, 5, 10 }, { 12, 19 } }, { 10, { 10, 13, 17 }, { 24, 19 } }, { 5, { 5, 10, 12 }, { 19, 25 } } } }, {} },
	{ { 0, 2, 5, 7, 9 }, true, { { { 0, { 0, 5, 7 }, { 14, 21 } }, { 5, { 5, 9, 12 }, { 14, 19 } }, { 2, { 2, 5, 9 }, { 12, 19 } }, { 7, { 7, 12, 14 }, { 17, 21 } } } }, {} },
	{ { 0, 1, 3, 7, 8 }, true, { { { 0, { 0, 3, 7 }, { 13, 20 } }, { 8, { 8, 12, 15 }, { 19, 25 } }, { 1, { 1, 8, 12 }, { 15, 19 } }, { 3, { 3, 7, 12 }, { 13, 20 } } } }, {} },
	{ { 0, 2, 3, 5, 7, 9, 10 }, false, {}, { 0, 3, 6, 4 } }, { { 0, 1, 3, 5, 7, 8, 10 }, false, {}, { 0, 1, 6, 5 } }, { { 0, 2, 4, 6, 7, 9, 11 }, false, {}, { 0, 1, 4, 2 } }, { { 0, 2, 4, 5, 7, 9, 10 }, false, {}, { 0, 6, 3, 4 } },
	{ { 0, 2, 3, 5, 7, 8, 10 }, false, {}, { 0, 5, 2, 6 } }, { { 0, 2, 3, 5, 7, 8, 11 }, false, {}, { 0, 5, 3, 4 } }, { { 0, 2, 4, 6, 8, 10 }, false, {}, { 0, 1, 3, 4 } }
};
constexpr int kGroup[4] { 0, 4, 8, kScales };      // Auto Key resta nel gruppo della scala scelta

struct PartSettings { bool on = true; double density = .5; int velocity = 90, octave = 0; bool operator==(const PartSettings&) const = default; };
struct Settings
{
	int scale = 0, root = 0, progression = Classic, type = Color, time = 3; double color = .5; bool autoKey = true;
	std::array<PartSettings, kParts> part { { { true, .5, 90, 1 }, { true, .35, 95, -2 }, { true, .6, 65, 0 }, { true, .25, 40, 2 }, { true, .4, 80, 0 } } };
	double density = .7, evolve = .3, breath = .4, drift = .2, length = 1, human = 12; int melody = Free, step = 1, take = 1;
	double bar = 4, bps = 2; bool sync = true, play = true; double tempo = 90; bool operator==(const Settings&) const = default;
};
// l'accordo che suona, con quello che serve a scriverne il nome
struct ChordInfo { int cur = 0, root = 0, key = 0, scale = 0, type = 0, shown = 0; bool wide = false, pedal = false; Shape shape; List<int, 6> notes; };

inline int mod(int64_t a, int64_t n) { return (int) (((a % n) + n) % n); }
inline double fmodp(double a, double n) { return std::fmod(std::fmod(a, n) + n, n); }
inline int near(double v) { return (int) std::floor(v + .5); }

class Composer
{
public:
	enum Act { Next, NewKey, Breathe, Jump0 };      // Jump0 + i: all'accordo i
	Settings s; int key = 0, scl = 0, cur = 0; double rootIn = 0, scaleIn = 0, breathIn = 40, breathLeft = 0; bool keyDirty = false, hasChord = false; ChordInfo chord; int serial = 0;

	void begin(const Settings& q)
	{
		*this = Composer(); s = q; seed = (uint32_t) (s.take * 7919 + 17); slowSeed = (uint32_t) (s.take * 104729 + 5); key = s.root; scl = s.scale; resetKey(); breathIn = nextBreath();
	}
	// i comandi cambiati dall'ultimo passo. off(parte) = parte spenta
	template <typename F> void apply(const Settings& q, F&& off)
	{
		const auto o = s; s = q; for (int p = 0; p < kParts; ++p) if (o.part[(size_t) p].on && ! s.part[(size_t) p].on) off(p);
		if (o.take != s.take) { seed = (uint32_t) (s.take * 7919 + 17); forget(); perc.clear(); }
		if (o.root != s.root || o.scale != s.scale) { key = s.root; scl = s.scale; keyDirty = false; resetKey(); again = true; }
		if (o.type != s.type) again = true; if (o.melody != s.melody) { forget(); melFree = 0; }
		if (o.autoKey != s.autoKey) { if (s.autoKey) resetKey(); else keyDirty = key != s.root || scl != s.scale; } if (o.time != s.time) hasBlock = false;
		if (o.breath != s.breath) breathIn *= (75 - 60 * s.breath) / (75 - 60 * o.breath);
	}
	// vero = comincia un silenzio: chi suona chiude tutto
	bool act(int what)
	{
		if (what == Next) { ++offset; again = true; } else if (what >= Jump0) { offset += mod(what - Jump0 - cur, 4); again = true; }
		else if (what == NewKey) { newRoot(); newScale(); again = true; }
		else if (breathLeft > 0) { breathLeft = 0; breathIn = nextBreath(); again = true; } else { breathLeft = 5 + 3 * rnd(); return true; }
		return false;
	}
	void choose(int i) { cur = mod(i, 4); chosen = true; }      // prima di partire
	void jumped() { melFree = bassFree = 0; canon.clear(); }
	double slow() const { return std::clamp(slowV * s.evolve * 2, -1.0, 1.0); }

	// un passo della griglia. play(parte, nota, velocity, ritardo in s, durata in s); release(parte)
	template <typename P, typename R> void step(int64_t n, double sb, P&& play, R&& release)
	{
		const double beat = (double) n * sb, dt = sb / s.bps, cb = kChordBars[s.time] * s.bar; walkAll(dt); if (s.autoKey) { rootIn -= dt; scaleIn -= dt; }
		const auto b = (int64_t) std::floor(beat / cb + 1e-6); bool change = false;
		if (! hasBlock || b != block) {
			if (! hasBlock) offset = chosen || hasChord ? mod(cur - b, 4) : 0; hasBlock = true; chosen = false; block = b; change = true; if (keyDirty) { key = s.root; scl = s.scale; keyDirty = false; }
			if (s.autoKey && rootIn <= 0) newRoot(); if (s.autoKey && scaleIn <= 0) newScale(); if (rnd() < s.evolve * .4) newPerc();
		}
		if (breathLeft > 0) { if ((breathLeft -= dt) > 0) { cur = mod(block + offset, 4); if (change) again = true; return; } breathLeft = 0; breathIn = nextBreath(); again = true; }
		else if (s.breath > 0 && (breathIn -= dt) <= 0) { breathLeft = 5 + 3 * rnd(); release(Bass); release(Chords); return; }
		if (change || again) { again = false; change = true; cur = mod(block + offset, 4); if (cur == 0 && s.progression == Wander) newWander(); chord = chordAt(cur, &walks); hasChord = true; ++serial; }
		if (perc.empty()) newPerc();
		Ctx c { beat, sb, dt, (cb - fmodp(beat, cb)) / s.bps, change, fmodp(beat, 1) < 1e-6, fmodp(beat, s.bar) < 1e-6, n };
		auto out = [&](int p, int pitch, double acc, double dur, double sec, bool tight = false) {
			const auto& q = s.part[(size_t) p]; if (! q.on || pitch < 0 || pitch > 127) return; const double h = s.human / 1000, late = sec + (tight ? rnd() * h : (2 * rnd() - 1) * h / 2), a = .88 + .24 * rnd(), e = 1 + ev(wVel, .3);
			const int vel = std::clamp(near(q.velocity * acc * a * e), 1, 127); if (s.breath > 0) dur = std::min(dur, std::max(.1, breathIn)); play(p, pitch, vel, late, std::max(.02, dur));
		};
		playChords(c, out, release); playBass(c, out, release); playMelody(c, out); playGhost(c, out); playPerc(c, out);
	}
	// uno dei quattro accordi, come si chiamera': senza toccare niente
	ChordInfo peek(int i) const { return const_cast<Composer*>(this)->chordAt(i, nullptr); }
	Notes scaleNotes() const { Notes l; for (int v : kScale[scl].iv) l.add(mod(v + key, 12)); return l; }
	double density(int p) const { const auto& q = s.part[(size_t) p]; if (q.density <= 0 || ! q.on || breathLeft > 0) return 0; const auto& w = walks[(size_t) (wPart + p)]; return std::clamp(q.density + w.v * s.evolve * .5, .02, 1.0) * s.density / .7; }
private:
	struct Ctx { double beat, sb, dt, toNext; bool change, strong, down; int64_t n; };
	struct Walk { bool on = false; double v = 0, to = 0, t = 0; }; enum { wColor, wPart, wLen = wPart + kParts, wVel, wWave, wCount };
	struct Phrase { int at, degree, len; bool operator==(const Phrase&) const = default; }; struct Echo { double beat; int p; double len; }; struct Drum { int which, steps, hits, turn; double accent; };
	uint32_t seed = 0, slowSeed = 0; bool again = true, hasBlock = false, chosen = false; int64_t block = 0, offset = 0; std::array<Walk, wCount> walks {}; List<int, wCount> order; double slowV = 0, slowTo = 0, slowT = 0;
	double melFree = 0, bassFree = 0; int melPitch = 0, arpI = 0, arpDir = 1, waveI = -1; Notes voicing; List<Drum, 4> perc; std::array<int, 4> wander { 0, 2, 4, 3 }; List<Phrase, 64> motif, phrase; List<Echo, 33> canon;

	static double draw(uint32_t& a) { a += 0x6D2B79F5u; uint32_t x = (a ^ (a >> 15)) * (1u | a); x = (x + (x ^ (x >> 7)) * (61u | x)) ^ x; return (x ^ (x >> 14)) / 4294967296.0; }
	double rnd() { return draw(seed); }
	template <typename T> T pick(std::initializer_list<T> l) { return l.begin()[(int) (rnd() * (double) l.size())]; }
	template <int N> int pick(const List<int, N>& l) { const double r = rnd(); return l.empty() ? 0 : l[(int) (r * l.n)]; }
	void forget() { motif.clear(); phrase.clear(); canon.clear(); waveI = -1; }
	void resetKey() { rootIn = 20 + 20 * rnd(); scaleIn = 80 + 40 * rnd(); }
	double nextBreath() { return (75 - 60 * s.breath) * (.7 + .6 * rnd()); }
	void newRoot() { key = mod(key + pick({ 5, 7, 5, 7, 3, 9, 2, 10, 4, 8 }), 12); rootIn = 20 + 20 * rnd(); }
	void newScale() { int g = 0; while (scl >= kGroup[g + 1]) ++g; Notes l; for (int i = kGroup[g]; i < kGroup[g + 1]; ++i) if (i != scl) l.add(i); scl = pick(l); scaleIn = 80 + 40 * rnd(); newPerc(); }
	void newWander() { Notes l; for (int k = 1; k < kScale[scl].iv.n; ++k) l.add(k); wander[0] = 0; for (size_t k = 1; k < 4; ++k) { const int i = (int) (rnd() * l.n); wander[k] = l[i]; l.drop(i); } }
	void newPerc()
	{
		perc.clear(); const int a = pick({ 16, 16, 12 }), b = pick({ 4, 5 }); perc.add({ 0, a, b, 0, 1 }); const int c = pick({ 16, 12, 10 }), d = pick({ 2, 3 }), e = pick({ 4, 5, 6 }); perc.add({ 1, c, d, e, .9 });
		const int f = pick({ 7, 9, 11, 13 }), g = pick({ 5, 6 }); perc.add({ 2, f, g, 0, .65 }); const int h = pick({ 15, 14 }), i = pick({ 3, 7, 11 }); perc.add({ 3, h, 1, i, .6 });
	}

	// ---- movimenti lenti: ogni valore va verso una meta nuova ogni 8-20 s
	double ev(int i, double amount) { auto& w = walks[(size_t) i]; if (! w.on) { w.on = true; w.to = 2 * rnd() - 1; w.t = 8 + 12 * rnd(); order.add(i); } return w.v * s.evolve * amount; }
	void walkAll(double dt)
	{
		const double k = 1 - std::exp(-dt / 4); for (int i : order) { auto& w = walks[(size_t) i]; w.v += (w.to - w.v) * k; if ((w.t -= dt) <= 0) { w.to = 2 * rnd() - 1; w.t = 8 + 12 * rnd(); } }
		slowV += (slowTo - slowV) * k; if ((slowT -= dt) <= 0) { slowTo = 2 * draw(slowSeed) - 1; slowT = 8 + 12 * draw(slowSeed); }
	}
	double dens(int p) { const auto& q = s.part[(size_t) p]; return q.density <= 0 || ! q.on ? 0 : std::clamp(q.density + ev(wPart + p, .5), .02, 1.0) * s.density / .7; }
	double length() { return s.length * std::pow(2, ev(wLen, 1)); }

	// ---- armonia
	int degreeNote(int k) const { const auto& iv = kScale[scl].iv; const int n = iv.n; return iv[mod(k, n)] + 12 * (int) std::floor((double) k / n); }
	Shape thirds(int d) const { return { degreeNote(d), { degreeNote(d), degreeNote(d + 2), degreeNote(d + 4) }, { degreeNote(d + 6), degreeNote(d + 8) } }; }
	List<int, 4> nearest(int r, std::initializer_list<int> l) const { const auto& iv = kScale[scl].iv; List<int, 4> o; for (int t : l) for (int k = 0; k < 7; ++k) { int f = -1000; for (int v : { r + t - k, r + t + k }) if (f == -1000 && iv.has(mod(v, 12)) && ! o.has(v)) f = v; if (f != -1000) { o.add(f); break; } } return o; }
	ChordInfo chordAt(int i, const std::array<Walk, wCount>* live)
	{
		const auto& sc = kScale[scl]; const int n = sc.iv.n; ChordInfo o; auto& c = o.shape; const int pr = s.progression;
		c = pr == Falling ? thirds(std::array<int, 4> { 0, n - 1, n - 2, n - 3 }[(size_t) i]) : pr == Rising ? thirds(i) : pr == Wander ? thirds(wander[(size_t) i] % n) : sc.own ? sc.ch[(size_t) i] : thirds(sc.deg[(size_t) i]);
		const double e = live ? ev(wColor, .4) : 0; int played = std::min(2, (int) std::floor(std::clamp(s.color + e, 0.0, 1.0) * 3)); o.shown = std::min(2, (int) std::floor(s.color * 3));
		if (s.type == Triad) o.shown = played = 0; else if (s.type == Seventh) o.shown = played = 1;
		else if (s.type != Color) {
			o.shown = played = 0; if (s.type == Sus) c.b = nearest(c.r, { 0, 5, 7 }); else if (s.type == Quartal) { c.b = nearest(c.r, { 0, 5, 10, 15 }); o.wide = true; } else if (s.type == Fifths) { c.b = nearest(c.r, { 0, 7, 12, 19 }); o.wide = true; }
			else if (s.type == Cluster) { const int d = sc.iv.find(mod(c.r, 12)); c.b = { degreeNote(d), degreeNote(d + 1), degreeNote(d + 2) }; } else { c.r = 0; c.b = nearest(0, { 0, 7, 12, 19 }); o.wide = true; }
		}
		for (int v : c.b) o.notes.add(v + key); for (int k = 0; k < played; ++k) o.notes.add(c.x[k] + key);
		o.pedal = pr == Pedal; o.root = mod((o.pedal ? 0 : c.r) + key, 12); o.cur = i; o.key = key; o.scale = scl; o.type = s.type; return o;
	}
	uint32_t chordMask() const { uint32_t m = 0; for (int v : chord.notes) m |= 1u << mod(v, 12); return m; }
	uint32_t scaleMask() const { uint32_t m = 0; for (int v : kScale[scl].iv) m |= 1u << mod(v + key, 12); return m; }
	static Notes pool(uint32_t m, int lo, int hi) { Notes l; for (int p = lo; p <= hi; ++p) if (m >> mod(p, 12) & 1) l.add(p); return l; }
	int centre(int p) const { return 60 + 12 * s.part[(size_t) p].octave; }

	// ---- le cinque parti
	template <typename O, typename R> void playChords(const Ctx& c, O& out, R& release)
	{
		const double d = dens(Chords);
		if (c.change) {
			release(Chords); if (d <= 0) { voicing.clear(); return; } const int mid = centre(Chords) + 3; Notes best;
			if (chord.wide) { double m = 0; for (int x : chord.notes) m += x; m /= chord.notes.n; for (int x : chord.notes) best.add(x + 12 * near((mid + 3 - m) / 12)); }
			else { double cost = 1e9; for (int lo = mid - 9; lo <= mid + 2; ++lo) { const auto v = pool(chordMask(), lo, lo + 11); double m = 0; for (int x : v) m += x; m /= v.n; double q = std::abs(m - mid) * 1.2; if (! voicing.empty()) for (int x : v) { int w = 999; for (int y : voicing) w = std::min(w, std::abs(x - y)); q += w; } if (q < cost) { cost = q; best = v; } } }
			voicing = best; const double dur = std::min(c.toNext, c.toNext * (.55 + .45 * std::min(1.0, d)) * length()); int i = 0; for (int p : best) { out(Chords, p, 1 - .04 * i, dur, i * s.human / 2000, true); ++i; }
		} else if (c.strong && ! voicing.empty() && rnd() < d * .22) for (int i = std::max(0, voicing.n - 2); i < voicing.n; ++i) { const double r = 1 + rnd(); out(Chords, voicing[i] + 12, .7, std::min(c.toNext, r / s.bps * length()), 0); }
	}
	template <typename O, typename R> void playBass(const Ctx& c, O& out, R& release)
	{
		const double d = dens(Bass); if (c.change) release(Bass); if (d <= 0 || ! (c.change || (c.strong && c.beat >= bassFree - 1e-6 && rnd() < d * .7))) return;
		const int lo = centre(Bass) - 5, root = pool(1u << chord.root, lo, lo + 11)[0]; const auto tones = pool(chordMask(), lo, lo + 14); const int p = c.change || rnd() < .5 ? root : pick(tones);
		const int q = pick({ 1, 2, 2, 3, 4 }); const double beats = q * length(); bassFree = c.beat + std::max(1.0, beats); out(Bass, p, c.change ? 1 : .85, std::min(beats / s.bps, c.toNext), 0, true);
	}
	static int nearIndex(const Notes& l, int p) { int a = 0; for (int k = 0; k < l.n; ++k) if (std::abs(l[k] - p) < std::abs(l[a] - p)) a = k; return a; }
	int chordIndex(const Notes& l, int i) { const auto m = chordMask(); for (int k = 0; k < l.n; ++k) { List<int, 2> q; for (int a : { i + k, i - k }) if (a >= 0 && a < l.n && m >> mod(l[a], 12) & 1) q.add(a); if (! q.empty()) return pick(q); } return i; }
	int rootIndex(const Notes& l, int p) const { const auto t = pool(1u << chord.root, p - 6, p + 6); return nearIndex(l, t.empty() ? p : t[0]); }
	template <typename O> void playMelody(const Ctx& c, O& out)
	{
		const double d = dens(Melody); const int mode = s.melody; if (d <= 0) { canon.clear(); return; } const int lo = centre(Melody) - 5, hi = lo + 21;
		if (mode == Canon && ! canon.empty() && canon[0].beat <= c.beat + 1e-6) { const auto q = canon[0]; canon.drop(0); const auto all = pool(scaleMask(), lo - 12, hi - 12); if (c.beat - q.beat < 1) out(Melody, all[nearIndex(all, q.p - 12)], .7, q.len * c.dt * length(), 0); }
		if (c.beat < melFree - 1e-6) return;
		if (mode == Free || mode == Canon) {
			if (rnd() > std::min(.95, d * (c.strong ? 1.15 : .7))) return; const auto all = pool(scaleMask(), lo, hi); if (melPitch < lo || melPitch > hi) melPitch = lo + 10;
			int i = nearIndex(all, melPitch); const int jump = rnd() < .2 ? 3 : rnd() < .5 ? 2 : 1; const bool up = rnd() < .5 + .4 * (.5 - (double) i / std::max(1, all.n - 1)); i = std::clamp(i + (up ? jump : -jump), 0, all.n - 1); melPitch = all[c.strong ? chordIndex(all, i) : i];
			const int st = pick({ 1, 1, 2, 2, 3, 4, 6 }); melFree = c.beat + st * c.sb; if (mode == Canon) { canon.add({ c.beat + 2, melPitch, st * .95 }); if (canon.n > 32) canon.drop(0); } out(Melody, melPitch, c.strong ? 1 : .85, st * c.dt * .95 * length(), 0); return;
		}
		if (mode == Wave) {
			const auto all = pool(scaleMask(), lo, hi); const double ph = fmodp(c.beat, 2 * s.bar) / (2 * s.bar), m = (all.n - 1) / 2.0; int i = std::clamp(near(m - m * std::cos(2 * 3.141592653589793 * ph) * (.75 + ev(wWave, .5))), 0, all.n - 1);
			if (c.strong) i = chordIndex(all, i); if (i == waveI || rnd() > std::min(1.0, d * 1.6)) return; waveI = i; melPitch = all[i]; out(Melody, melPitch, c.strong ? 1 : .8, c.dt * 1.1 * length(), 0); return;
		}
		const int at = near(fmodp(c.beat, s.bar) / c.sb);
		if (mode == Motif) {
			if (motif.empty() || (at == 0 && c.change && cur == 0 && rnd() < .35 + .4 * s.evolve)) newPhrase(motif, c, d);
			else if (at == 0 && motif.n > 1 && rnd() < .2 + .5 * s.evolve) { const int k = 1 + (int) (rnd() * (motif.n - 1)); motif[k].degree += pick({ -2, -1, 1, 2 }); }
			phraseNote(c, out, motif, at, false, lo, hi, lo + 8); return;
		}
		if (mode == Answer) { const bool second = mod((int64_t) std::floor(c.beat / s.bar + 1e-6), 2) == 1; if (phrase.empty() || (! second && at == 0)) newPhrase(phrase, c, d); phraseNote(c, out, phrase, at, second, lo, hi, lo + 9); return; }
		if (mode == Long) {
			if (! c.strong || rnd() > .25 + .75 * std::min(1.0, d * 1.5)) return; const auto all = pool(chordMask(), lo, hi); const int k = nearIndex(all, melPitch ? melPitch : lo + 10); Notes l; for (int q : { -2, -1, -1, 1, 1, 2 }) if (k + q >= 0 && k + q < all.n) l.add(all[k + q]); if (all.n < 2) for (int v : all) l.add(v);
			melPitch = pick(l); const int beats = pick({ 2, 4, 4, 6, 8 }); melFree = c.beat + beats; out(Melody, melPitch, .9, std::min(beats * .95 * length(), beats + 1.0) / s.bps, 0); return;
		}
		if (rnd() > std::min(1.0, d * 1.7)) return; const auto a = pool(chordMask(), lo, lo + 23); const int n = a.n;      // arpeggi: l'accordo su due ottave
		if (mode == Down) arpI = mod(arpI - 1, n); else if (mode == UpDown) { if (arpI + arpDir < 0 || arpI + arpDir >= n) arpDir = -arpDir; arpI = std::clamp(arpI + arpDir, 0, n - 1); }
		else if (mode == Random) { if (n > 1) arpI = mod(arpI + 1 + (int) (rnd() * (n - 1)), n); } else arpI = mod(arpI + 1, mode == PedalNote ? 2 * std::max(1, n - 1) : n);
		const int k = mode == Converge ? (arpI % 2 ? n - 1 - (arpI >> 1) : arpI >> 1) : mode == PedalNote ? (arpI % 2 ? 1 + (arpI >> 1) : 0) : arpI; melPitch = a[std::clamp(k, 0, n - 1)]; melFree = c.beat + c.sb; out(Melody, melPitch, c.strong ? 1 : .82, c.dt * .9 * length(), 0);
	}
	void newPhrase(List<Phrase, 64>& l, const Ctx& c, double d)
	{
		const int n = std::max(2, near(s.bar / c.sb)); l.clear(); int g = 0, at = rnd() < .7 ? 0 : 1;
		while (at < n) { const int len = pick({ 1, 1, 2, 2, 3, 4 }); l.add({ at, g, std::min(len, n - at) }); g = std::clamp(g + pick({ -2, -1, -1, 1, 1, 2, 3 }), -5, 6); at += len; if (rnd() < .6 - .5 * std::min(1.0, d)) at += pick({ 1, 2 }); }
	}
	template <typename O> void phraseNote(const Ctx& c, O& out, const List<Phrase, 64>& l, int at, bool flip, int lo, int hi, int base)
	{
		for (int k = 0; k < l.n; ++k) if (l[k].at == at) { const auto all = pool(scaleMask(), lo, hi); int i = std::clamp(rootIndex(all, base) + (flip ? -l[k].degree : l[k].degree), 0, all.n - 1); if (c.strong || (flip && k == l.n - 1)) i = chordIndex(all, i); melPitch = all[i]; out(Melody, melPitch, c.strong ? 1 : .85, l[k].len * c.dt * .95 * length(), 0); return; }
	}
	template <typename O> void playGhost(const Ctx& c, O& out)
	{
		const double d = dens(Ghost); if (d <= 0 || rnd() > d * .5) return; const int lo = centre(Ghost) - 5; int p = pick(pool(chordMask(), lo, lo + 17));
		if (melPitch && rnd() < .3 && scaleMask() >> mod(melPitch, 12) & 1) { p = melPitch + 12; while (p > lo + 17) p -= 12; } const double a = .8 + .3 * rnd(), l = .4 + rnd(), dur = c.dt * l * length(), late = rnd() < .5 ? c.dt / 2 : 0; out(Ghost, p, a, dur, late);
	}
	template <typename O> void playPerc(const Ctx& c, O& out)
	{
		const double d = dens(Perc), dr = s.drift; if (d <= 0) return;
		for (const auto& v : perc) {
			const int k = near(v.hits * std::min(1.6, d * 1.6)), p = kDrums[v.which] + 12 * s.part[Perc].octave; const bool hit = k > 0 && mod((c.n + v.turn) * std::min(k, v.steps), v.steps) < k;
			if (! hit) { if (v.which > 0 && rnd() < dr * d * .18) { const double late = rnd() < .5 ? c.dt / 2 : 0; out(Perc, p, v.accent * .4, .1, late); } continue; }
			if (rnd() < dr * (v.which == 0 && c.down ? .1 : .35)) continue; double late = 0; if (rnd() < dr) late = rnd() * dr * .3 * c.dt;
			if (v.which > 0 && rnd() < dr * .12) { const int m = pick({ 2, 3, 4 }); for (int i = 0; i < m; ++i) out(Perc, p, v.accent * (.5 + .5 * (i + 1) / m), .06, i * c.dt / m); } else out(Perc, p, v.accent * (c.strong ? 1 : .85), .1, late);
		}
	}
};
}
