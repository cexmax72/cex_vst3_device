// I movimenti di Cex Conductor che escono come controller MIDI: LFO, caso, inviluppi e quello che fa il compositore. Codice nostro.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace cexcd {
constexpr int kSlots = 8; constexpr double kCycle[9] { .25, .5, 1, 2, 4, 8, 16, 32, 64 };      // battiti
enum Source { Off, Lfo, Chance, Envelope, Velocity, Pitch, Evolving, Breathing, ChordNumber };
struct MoverSettings
{
	int wave = 0, chance = 0, trigger = 0; bool lfoSync = true, chanceSync = false, loop = false; double lfoRate = .35, phase = 0, chanceRate = .3, smooth = .5, attack = .066, decay = .4;
	struct Slot { int source = Off, cc = 1, channel = 1; double depth = 1; }; std::array<Slot, kSlots> slot {};
};
inline double freeRate(double v) { return .02 * std::pow(500, v); }
inline double cycleBeats(double v) { return kCycle[std::clamp((int) std::floor(v * 8 + .5), 0, 8)]; }
inline double wave(int w, double p) { p -= std::floor(p); return w == 0 ? .5 + .5 * std::sin(6.283185307179586 * p) : w == 1 ? 1 - std::abs(2 * p - 1) : w == 2 ? p : w == 3 ? 1 - p : p < .5 ? 1 : 0; }
inline double dice(int64_t i) { auto h = (uint32_t) i * 0x9E3779B1u + 0x7F4A7C15u; h = (h ^ (h >> 15)) * 0x2C1B3C6Du; h = (h ^ (h >> 12)) * 0x297A2D39u; return (h ^ (h >> 15)) / 4294967296.0; }
// Walk: due onde a caso, una lenta e una svelta. Steps: un valore a ogni ciclo, da gradini a curva con Smooth
inline double chanceAt(int kind, double r, double smooth)
{
	auto glide = [smooth](double x, int64_t salt) { const auto i = (int64_t) std::floor(x); const double f = std::min(1.0, (x - (double) i) / std::max(.001, smooth)), a = dice(i - 1 + salt), b = dice(i + salt); return a + (b - a) * f * f * (3 - 2 * f); };
	return kind == 1 ? glide(r, 0) : .6 * glide(r / 4, 5000) + .4 * glide(r, 9000);
}

class Movers
{
public:
	void prepare(double rate) { sr = rate; lfoAt = chanceAt_ = 0; x = 1; y = 1; z = 20; sent.fill(-1); env = {}; vel = pitch = {}; }
	void forget() { sent.fill(-1); }
	void note(int ch, int p, int v) { const auto i = (size_t) (ch - 1); vel[i] = v / 127.0; pitch[i] = std::clamp((p - 24) / 72.0, 0.0, 1.0); if (trigger != 2) start(i); held[i] = p; }
	void noteOff(int ch, int p) { if (held[(size_t) (ch - 1)] == p) held[(size_t) (ch - 1)] = -1; }
	void newChord() { if (trigger == 2) for (size_t i = 0; i < 16; ++i) start(i); }
	double lfo = 0, chance = 0, lfoPos = 0, chancePos = 0; std::array<double, 16> envelope {}; std::array<double, kSlots> out {};      // per lo schermo

	// n campioni; send(slot, valore 0-127) quando un controller cambia. song = posizione nel brano in battiti
	template <typename F> void run(const MoverSettings& s, int n, double song, double evolve, bool breath, double chord, F&& send)
	{
		trigger = s.trigger; const double dt = n / sr; if (! s.lfoSync) lfoAt += dt * freeRate(s.lfoRate); if (! s.chanceSync) chanceAt_ += dt * freeRate(s.chanceRate) * 2;
		lfoPos = (s.lfoSync ? song / cycleBeats(s.lfoRate) : lfoAt) + s.phase / 360; lfo = wave(s.wave, lfoPos); const double r = chancePos = s.chanceSync ? song / cycleBeats(s.chanceRate) : chanceAt_;
		if (s.chance < 2) chance = chanceAt(s.chance, r, s.smooth); else {
			double h = std::min(.5, (s.chanceSync ? std::abs(song - was) / cycleBeats(s.chanceRate) : dt * freeRate(s.chanceRate)) * 1.5); while (h > 0) { const double q = std::min(h, .005), dx = 10 * (y - x), dy = x * (28 - z) - y, dz = x * y - 8 * z / 3; x += q * dx; y += q * dy; z += q * dz; h -= q; }
			const double to = std::clamp(.5 + x / 40, 0.0, 1.0); chance += (to - chance) * (1 - std::exp(-dt / (.001 + .5 * s.smooth * s.smooth)));
		} was = song;
		for (size_t i = 0; i < 16; ++i) {
			auto& e = env[i]; if (! e.on) { if (s.loop) e = { true, 0 }; else { envelope[i] = 0; continue; } } if (s.loop && e.t > s.attack + s.decay) e.t = std::fmod(e.t, s.attack + s.decay); const bool hold = s.trigger == 1 && ! s.loop && held[i] >= 0;
			envelope[i] = e.t < s.attack ? e.t / s.attack : hold ? 1 : std::exp(-(e.t - s.attack) * 3 / s.decay); if (! hold || e.t < s.attack) e.t += dt; if (! hold && ! s.loop && e.t > s.attack + 3 * s.decay) e.on = false;
		}
		for (size_t i = 0; i < kSlots; ++i) {
			const auto& q = s.slot[i]; const auto c = (size_t) (q.channel - 1); double v = 0;
			switch (q.source) { case Off: sent[i] = -1; out[i] = 0; continue; case Lfo: v = lfo; break; case Chance: v = chance; break; case Envelope: v = envelope[c]; break; case Velocity: v = vel[c]; break; case Pitch: v = pitch[c]; break; case Evolving: v = .5 + .5 * evolve; break; case Breathing: v = breath; break; default: v = chord; }
			out[i] = v = std::clamp(q.depth >= 0 ? v * q.depth : 1 + v * q.depth, 0.0, 1.0); const int k = (int) std::floor(v * 127 + .5) + 256 * (q.cc + 128 * q.channel); if (k != sent[i]) { sent[i] = k; send((int) i, k & 255); }
		}
	}
private:
	struct Env { bool on = false; double t = 0; }; void start(size_t i) { env[i] = { true, 0 }; }
	std::array<Env, 16> env {}; std::array<double, 16> vel {}, pitch {}; std::array<int, 16> held { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; std::array<int, kSlots> sent {}; int trigger = 0; double sr = 48000, lfoAt = 0, chanceAt_ = 0, x = 1, y = 1, z = 20, was = 0;
};
}
