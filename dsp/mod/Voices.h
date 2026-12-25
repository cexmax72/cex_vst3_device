// Quello che gli instrument hanno in comune: otto voci con inviluppo, glide, legato e pedale, le modulazioni interne
// e i dati per lo schermo. Ogni strumento aggiunge il suo motore e dice dove vanno le modulazioni.
#pragma once
#include "Modulators.h"
#include <atomic>

namespace cexmod {
constexpr int kVoices = 8, kMaxDests = 16; constexpr double kPitchSpan = 24, kLevelSpan = 54;      // quanto vale il 100% su Pitch (semitoni) e Level (dB)
// i comandi comuni; ogni strumento aggiunge i suoi
struct Play { double attack = 2, decay = 300, sustain = .7, release = 400, transp = 0, fine = 0, glide = 0, bend = 2, velo = .5, level = -6; int voices = 4; Settings mod; };
// attacco lineare, discesa e rilascio esponenziali che arrivano a destinazione nel tempo scritto
class Env
{
public:
	double v = 0; bool on = false;
	void start(double top) { peak = top; on = up = true; }
	void stop() { on = up = false; }
	double top() const { return peak; }
	double tick(const Play& s, double kA, double cD, double cR) noexcept
	{
		if (up) { v += kA * peak; if (v >= peak) { v = peak; up = false; } } else if (on) v += (peak * s.sustain - v) * cD; else { v -= (v + .0068 * peak) * cR; if (v < 0) v = 0; } return v;
	}
private:
	double peak = 1; bool up = false;
};
struct VoiceView { bool on = false; int note = 60; double age = 0, amp = 0; };
struct ModView { double pos = 0; int active = 0; std::array<int, 4> step { -1, -1, -1, -1 }; std::array<double, 4> raw {}; };
// quello che serve al pannello delle modulazioni, uguale per tutti
struct Watch { std::array<double, kSources> source {}; std::array<double, kMaxDests> sum {}; std::array<ModView, kMods> mod; int newest = 0; bool sounding = false; };
// quello che e' uscito dalle sorgenti, un valore ogni 1/rate secondi
struct Scope { static constexpr int size = 2048; std::array<std::array<std::atomic<float>, size>, kSources> hist; std::atomic<int> head { 0 }; double rate = 300; };

// Kit: Osc (il motore, con quello che serve a una voce), Shown (VoiceView piu' i valori da mostrare), Extra (altri dati per lo schermo), dests, pitch, level, Settings (Play piu' i comandi dello strumento).
// Self: setup(Osc&, voce, sr); idle(voce, s): prima di una nota su una voce ferma; ready(voce, s): subito dopo; aim(voce, s, somme, to): comandi del motore, e to[1], to[2] che scorrono campione per campione;
//       sound(voce, x, inviluppo, out); show(Shown&, voce, s, somme); watch(): 300 volte al secondo; each(n): dopo ogni pezzetto di n campioni; warm(Osc&)
template <class Self, class Kit>
class Poly
{
public:
	using Settings = typename Kit::Settings; static constexpr int kDests = Kit::dests; static_assert(kDests <= kMaxDests);
	struct View : Watch, Kit::Extra { std::array<typename Kit::Shown, kVoices> voice; } view;
	Scope scope; double peakL = 0, peakR = 0; std::array<Keys, kMods>& keys() { return mods.keys; }

	void prepare(double rate)
	{
		sr = rate; ctl = rate / kStep; every = std::max(1, (int) (ctl / 300)); scope.rate = ctl / every; mods.prepare(rate); at = 0; bend = 0; tune = 0; tuned = false; gain = -1; hold = false;
		for (auto& h : scope.hist) for (auto& x : h) x = 0; scope.head = 0; histLeft = 0; int k = 0; for (auto& v : voice) { v = {}; self().setup(v.osc, k++, rate); } nHeld = 0; view = {}; for (auto& v : voice) self().warm(v.osc);
	}
	void setWheel(double w) { mods.wheel = w; }
	void setBend(double b) { bend = b; }
	void setChannel(int) {}                                                // solo gli strumenti con piu' parti distinguono i canali

	void note(int n, double velocity, const Settings& s, const Clock& c)
	{
		if (velocity <= 0) { release(n, s); return; }
		if (s.voices == 1) {
			const bool legato = nHeld > 0; drop(n); if (nHeld < 128) held[(size_t) nHeld++] = n; auto& v = voice[0]; if (legato && v.env.on && self().joins()) { v.note = n; v.held = true; v.age = ++clock; slide(v, s, true); return; } begin(0, n, velocity, s, c); return;
		}
		int k = -1; for (int i = 0; i < s.voices; ++i) if (voice[(size_t) i].env.on && voice[(size_t) i].note == n) k = i;
		if (k < 0) for (int i = 0; i < s.voices; ++i) if (! voice[(size_t) i].env.on && (k < 0 || better(i, k))) k = i;
		if (k < 0) for (int i = 0; i < s.voices; ++i) if (k < 0 || voice[(size_t) i].age < voice[(size_t) k].age) k = i;
		begin(k, n, velocity, s, c);
	}
	void pedal(bool down) { hold = down; if (! down) for (int i = 0; i < kVoices; ++i) if (voice[(size_t) i].env.on && ! voice[(size_t) i].held) end(i); }
	void allOff(bool now) { nHeld = 0; hold = false; for (int i = 0; i < kVoices; ++i) { if (voice[(size_t) i].env.on) end(i); if (now) { voice[(size_t) i].live = false; voice[(size_t) i].env.v = 0; } } }

	// clock e' la posizione al primo campione
	void process(float* l, float* r, int n, const Settings& s, Clock c)
	{
		const double perSample = c.bps / sr; if (s.voices != count) { for (int i = s.voices; i < kVoices; ++i) if (voice[(size_t) i].env.on) end(i); count = s.voices; }
		const double kA = 1000 / (std::max(s.attack, .5) * sr), cD = 1 - std::exp(-5000 / (std::max(s.decay, 1.0) * sr)), cR = 1 - std::exp(-5000 / (std::max(s.release, 2.0) * sr));
		for (int d = 0; d < n;) {
			if (at == 0) step(s, c); const int m = std::min(n - d, kStep - at);
			for (int i = 0; i < m; ++i) l[d + i] = r[d + i] = 0;
			for (auto& v : voice) if (v.live) {
				const double k = 1.0 / kStep; for (int i = 0; i < m; ++i) { const double u = (at + i + 1) * k; double x[4]; for (size_t j = 0; j < 4; ++j) x[j] = v.from[j] + (v.to[j] - v.from[j]) * u; const double e = self().envelope(v, s, kA, cD, cR); double o[2]; self().sound(v, x, e, o); const double g = e * x[3]; l[d + i] += (float) (o[0] * g); r[d + i] += (float) (o[1] * g); }
				if (self().over(v)) v.live = false;
			}
			for (int i = 0; i < m; ++i) { peakL = std::max(peakL, (double) std::fabs(l[d + i])); peakR = std::max(peakR, (double) std::fabs(r[d + i])); }
			self().each(m); at += m; if (at >= kStep) at = 0; d += m; c.beat += perSample * m;
		}
	}
	static double unit(double x) { return std::clamp(x, 0.0, 1.0); }
protected:
	using Sums = typename System<kVoices, kDests>::Sums;
	struct Voice { typename Kit::Osc osc; Env env; int note = 60; bool live = false, held = false; long long age = 0; double pitch = 60, target = 60, glideStep = 0; int ticks = 0; Sums sum {}, was {}, slip {}; std::array<double, 4> from {}, to {}; };      // to: frequenza, due valori dello strumento, volume
	// quello che uno strumento puo' non dire
	void warm(typename Kit::Osc&) {} void each(int) {} void watch() {} double pitchOf(double p, const Settings&) const { return p; }
	bool joins() const { return true; }                                    // in mono, una nota legata non fa ripartire il suono
	double envelope(Voice& v, const Settings& s, double kA, double cD, double cR) { return v.env.tick(s, kA, cD, cR); } bool over(const Voice& v) const { return ! v.env.on && v.env.v <= 0; }      // chi ha un inviluppo suo
	std::array<Voice, kVoices> voice; System<kVoices, kDests> mods; double sr = 48000;
private:
	Self& self() { return static_cast<Self&>(*this); }
	bool better(int a, int b) const { const auto& x = voice[(size_t) a]; const auto& y = voice[(size_t) b]; return x.live != y.live ? ! x.live : x.age < y.age; }
	void drop(int n) { int k = 0; for (int i = 0; i < nHeld; ++i) if (held[(size_t) i] != n) held[(size_t) k++] = held[(size_t) i]; nHeld = k; }
	void end(int i) { voice[(size_t) i].env.stop(); mods.noteOff(i); }
	void slide(Voice& v, const Settings& s, bool on) { v.target = v.note; if (on && s.glide >= 1) v.glideStep = std::fabs(v.target - v.pitch) / (s.glide * .001 * ctl); else if (on) v.glideStep = std::fabs(v.target - v.pitch) / 4; else { v.pitch = v.target; v.glideStep = 0; } }
	void release(int n, const Settings& s)
	{
		if (s.voices == 1) { const bool top = nHeld > 0 && held[(size_t) (nHeld - 1)] == n; drop(n); auto& v = voice[0]; if (! top) return; if (nHeld > 0) { v.note = held[(size_t) (nHeld - 1)]; slide(v, s, true); return; } v.held = false; if (! hold && v.env.on) end(0); return; }
		for (int i = 0; i < kVoices; ++i) if (auto& v = voice[(size_t) i]; v.env.on && v.held && v.note == n) { v.held = false; if (! hold) end(i); }
	}
	void begin(int i, int n, double velocity, const Settings& s, const Clock& c)
	{
		if (! tuned) settle(s); auto& v = voice[(size_t) i]; const bool was = v.live, gate = v.env.on; v.note = n; v.held = true; v.age = ++clock; v.ticks = 0; slide(v, s, gate && s.glide >= 1); v.env.start(1 - s.velo + s.velo * velocity); mods.noteOn(i, velocity, c); const auto old = v.was;
		if (! was) self().idle(v, s);
		v.live = true; v.slip.fill(0); mods.tick(i, s.mod, c, v.sum); if (was) for (size_t d = 0; d < (size_t) kDests; ++d) v.slip[d] = old[d] - v.sum[d];
		aimAll(v, s); v.from = v.to; self().ready(v, s, ! was);
	}
	// volume e altezza generali: li segue step(); la primissima nota, che arriva prima, li trova gia' al loro posto
	void settle(const Settings& s) { const double t = s.transp + s.fine / 100 + s.bend * bend, g = std::pow(10, s.level / 20); tune = tuned ? tune + (t - tune) * .1 : t; gain = tuned ? gain + (g - gain) * .05 : g; tuned = true; }
	// dalle somme ai comandi della voce
	void aimAll(Voice& v, const Settings& s)
	{
		Sums m; for (size_t d = 0; d < (size_t) kDests; ++d) { m[d] = v.sum[d] + v.slip[d]; v.slip[d] *= .85; if (std::fabs(v.slip[d]) < 1e-5) v.slip[d] = 0; } v.was = m;
		if (v.pitch != v.target) { const double d = v.target - v.pitch; v.pitch = std::fabs(d) <= v.glideStep || v.glideStep == 0 ? v.target : v.pitch + (d > 0 ? v.glideStep : -v.glideStep); }
		v.from = v.to; const double p = self().pitchOf(v.pitch, s) + tune + kPitchSpan * m[Kit::pitch], g = m[Kit::level]; v.to[0] = std::min(440 * std::exp2((std::clamp(p, -24.0, 160.0) - 69) / 12), sr * .45); v.to[3] = g == 0 ? gain : gain * std::pow(10, std::clamp(kLevelSpan * g, -80.0, std::max(0.0, 6 - s.level)) / 20); self().aim(v, s, m);
		if (&v == &voice[(size_t) mods.newest]) std::copy(m.begin(), m.end(), view.sum.begin()); auto& w = view.voice[(size_t) (&v - voice.data())]; w.on = v.env.on; w.note = v.note; w.age = v.ticks++ / ctl; w.amp = v.env.v; self().show(w, v, s, m);
	}
	void step(const Settings& s, const Clock& c)
	{
		settle(s); mods.tick(s.mod, c); view.sounding = false; for (int i = 0; i < kVoices; ++i) if (auto& v = voice[(size_t) i]; v.live) { mods.tick(i, s.mod, c, v.sum); aimAll(v, s); view.sounding = true; } else view.voice[(size_t) i].amp = 0, view.voice[(size_t) i].on = false;
		if (! voice[(size_t) mods.newest].live) mods.rest(s.mod, c); view.source = mods.shown; view.newest = mods.newest;
		for (int m = 0; m < kMods; ++m) { const auto& u = mods.watched(m, s.mod.mod[(size_t) m].note); auto& w = view.mod[(size_t) m]; w.pos = u.pos; w.active = u.active; w.step = u.step; w.raw = u.raw; }
		if (--histLeft <= 0) { histLeft = every; const int h = (scope.head.load(std::memory_order_relaxed) + 1) % Scope::size; for (size_t i = 0; i < kSources; ++i) scope.hist[i][(size_t) h].store((float) mods.shown[i], std::memory_order_relaxed); scope.head.store(h, std::memory_order_release); self().watch(); }
	}
	double ctl = 3000, bend = 0, tune = 0, gain = -1; int at = 0, count = 0, every = 10, histLeft = 0, nHeld = 0; bool tuned = false, hold = false; long long clock = 0; std::array<int, 128> held {};
};
}
