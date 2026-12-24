// Cex Spectral: Scrub, livello d'ingresso, vocoder di fase con due spettri in memoria, uscita.
// Lo schema e' quello del device M4L cex_audio_Spectral. Il nucleo gira fra 44,1 e 48 kHz; il segnale diretto aspetta lo stesso ritardo (latency()).
#pragma once
#include "../common/Rate.h"
#include "../granular/Grains.h"
#include "Reel.h"
#include <atomic>
#include <memory>

namespace cexspec {
struct Settings
{
	double position = 0, warp = .5, pitch = 0, refresh = .5, quant = .5, input = 0, mix = 1, level = 0, speed = 1, scan = 1; bool freeze = false, glitch = false, scrub = false;
};
inline double dbGain(double d) { return std::pow(10, d / 20); }
// quanto agisce il caso sulle fasi, da 0 a 1; e il gradino piu' basso di Quant, rispetto a un seno a fondo scala
inline double blurOf(double refresh) { const double x = refresh - .5; return std::clamp(x * x * 4.2 - .05, 0.0, 1.0); }
inline double stepOf(double quant) { return std::pow(2, 9 * (1 - 4 * quant * quant)) / 5215; }

// quello che Freeze e Scrub tengono fermo: si salva con il progetto
struct Spectra { std::array<std::vector<float>, 4> mag; std::array<std::vector<uint16_t>, 2> turn; double rate = 0; bool empty() const { return mag[0].empty(); } };

class Engine
{
public:
	static constexpr int kSize = 4096, kLag = 5120, kRows = 2032, kBands = 200; static constexpr float kFull = 32768 * 4096 / 3.14159265f;
	struct View { int state = 0, head = 0, filled = 0, glitch[2] {}; double pos = 1; bool glitching = false, scrubbing = false, refilling = false, frozen = false, waiting = false; };
	View view; double peakIn = 0, peakOut[2] {};
	std::array<std::atomic<float>, kBands * 3> bands {};                                     // A, B e il suono ricostruito
	std::array<std::atomic<uint8_t>, Tape::kFrames * Tape::kBands> heat {};
	std::atomic<unsigned> heatTurn { 0 };                                                    // cambia quando la registrazione e' sostituita

	int latency() const { return F * kLag + (F > 1 ? 48 * F : 0); }
	double baseRate() const { return base; }

	void prepare(double sampleRate)
	{
		sr = sampleRate; F = cexdsp::factorFor(sr); base = sr / F; for (auto& r : rate) r.prepare(F); late.assign((size_t) latency() * 2, 0); at = phase = 0; for (auto& v : out) v = 0;
		reel = std::make_unique<Reel>(base); rows = std::make_unique<Bands>(kBands, kRows, base / kSize); wide = std::make_unique<Bands>(kBands, kSize / 2, base / kSize); spectra.set(false); sound.set(false); for (auto& h : heat) h.store(0, std::memory_order_relaxed); ++heatTurn; for (auto& b : bands) b.store(0, std::memory_order_relaxed);
		k10 = 1 - std::exp(-1 / (.01 * sr)); first = true; rng = 0x21; gain = 0; refill = wait = 0; turn = 0; ring.fill({}); begin();
	}
	void set(const Settings& n)
	{
		tIn = dbGain(n.input); tLevel = dbGain(n.level); tMix = n.mix;
		if (first) { gi = tIn; lv = tLevel; mx = tMix; first = false; gain = n.scrub ? 1 : 0; if (n.scrub && ! sound.on) { refill = (int) (Tape::kFrames * Tape::kHop); gain = 0; } if (n.freeze && ! spectra.on) wait = (int) base; }      // acceso ma niente da tenere: prima si registra
		s = n;
	}
	// dal thread audio, prima di set(): i dati arrivano pronti, il chiamante libera quelli vecchi
	void take(Spectra& q)
	{
		if (q.mag[0].size() != kRows) return; spectra.set(false); grainlib::Random::state_ = &rng; auto word = [] { return (uint16_t) grainlib::Random::GetSample(); };
		for (int c = 0; c < 2; ++c) { auto& f = core->frames(c); for (int k = 0; k < 2; ++k) std::copy(q.mag[(size_t) (2 * c + k)].begin(), q.mag[(size_t) (2 * c + k)].end(), f.texture(k)); std::copy(q.turn[(size_t) c].begin(), q.turn[(size_t) c].end(), f.turns()); for (int i = 0; i < kRows; ++i) f.phases()[i] = word(); }
		wait = 0; spectra.set(true); for (int w = 0; w < 2; ++w) look(w);
	}
	void take(std::unique_ptr<Reel>& r) { if (! r) return; sound.set(false); std::swap(reel, r); reel->restart(); refill = 0; for (size_t i = 0; i < heat.size(); ++i) heat[i].store(reel->tape.heat[i], std::memory_order_relaxed); ++heatTurn; sound.set(true); }
	// dal thread dei messaggi
	bool copy(Spectra& q) const
	{
		const auto g = spectra.turn.load(); if (! spectra.on) return false; q.rate = base;
		for (int c = 0; c < 2; ++c) { const auto& f = std::as_const(*core).frames(c); for (int k = 0; k < 2; ++k) q.mag[(size_t) (2 * c + k)].assign(f.texture(k), f.texture(k) + kRows); q.turn[(size_t) c].assign(f.turns(), f.turns() + kRows); }
		std::atomic_thread_fence(std::memory_order_acquire); return spectra.on && spectra.turn.load() == g;
	}
	bool copy(std::vector<float>& l, std::vector<float>& r) const { const auto g = sound.turn.load(); if (! sound.on) return false; reel->sound(l, r); std::atomic_thread_fence(std::memory_order_acquire); return sound.on && sound.turn.load() == g; }
	bool holdsSpectra() const { return spectra.on; }
	bool holdsSound() const { return sound.on; }

	void process(float* L, float* R, int n) noexcept
	{
		grainlib::Random::state_ = &rng; const int D = latency();
		for (int i = 0; i < n; ++i) {
			gi += (tIn - gi) * k10; lv += (tLevel - lv) * k10; mx += (tMix - mx) * k10; const float x[2] { std::isfinite(L[i]) ? L[i] : 0, std::isfinite(R[i]) ? R[i] : 0 };
			if (F == 1) { float a = x[0], b = x[1]; tick(a, b); out = { a, b }; }
			else { rate[0].push(x[0]); rate[1].push(x[1]); if (phase == 0) { float a = rate[0].down(), b = rate[1].down(); tick(a, b); rate[2].pushBase(a); rate[3].pushBase(b); } out = { rate[2].up(phase), rate[3].up(phase) }; phase = phase + 1 == F ? 0 : phase + 1; }
			float* q = late.data() + (size_t) at * 2; const float dry[2] { q[0], q[1] }; q[0] = x[0]; q[1] = x[1]; at = at + 1 == D ? 0 : at + 1;
			for (int c = 0; c < 2; ++c) { const double y = (dry[c] + (out[(size_t) c] - dry[c]) * mx) * lv; (c ? R : L)[i] = (float) y; peakOut[c] = std::max(peakOut[c], std::abs(y)); }
		}
	}
private:
	struct Hold { std::atomic<bool> on { false }; std::atomic<unsigned> turn { 0 }; void set(bool v) { if (v != on.load()) { ++turn; on = v; } } };
	void begin()
	{
		core = std::make_unique<grainlib::PhaseVocoder>(); std::memset((void*) core.get(), 0, sizeof(*core)); for (auto& m : mem) m.assign(8192, 0); void* b[] { mem[0].data(), mem[1].data() }; size_t z[] { 65408, 65408 };
		core->Init(b, z, grainlib::lut_sine_window_4096, kSize, 2, 16, (float) base); std::memset((void*) &p, 0, sizeof(p)); hop = 0;
	}
	void tick(float& l, float& r) noexcept
	{
		const bool reading = s.scrub && refill == 0; if (refill > 0) { if (s.scrub) --refill; else refill = 0; }
		if (! reading) sound.set(false);
		float a = l, b = r; reel->tick(a, b, { reading, s.speed, s.scan }); if (const int w = reel->written; w >= 0) { for (int i = 0; i < Tape::kBands; ++i) heat[(size_t) (w * Tape::kBands + i)].store(reel->tape.heat[(size_t) (w * Tape::kBands + i)], std::memory_order_relaxed); reel->written = -1; }
		if (reading) sound.set(true);
		// 50 ms fra il suono in arrivo e quello di Scrub
		gain = std::clamp(gain + (reading ? 1 : -1) / (.05 * base), 0.0, 1.0); grainlib::FloatFrame x { (float) ((l + (a - l) * gain) * gi), (float) ((r + (b - r) * gain) * gi) }, y; peakIn = std::max({ peakIn, (double) std::abs(x.l), (double) std::abs(x.r) });
		if (++hop == 1024) { hop = 0; aim(); }
		core->Process(p, &x, &y, 1); core->Buffer(); l = y.l * kUnity; r = y.r * kUnity;
		ring[(size_t) (turn & (kSize - 1))] = { l, r }; ++turn; if (const int t = turn & 2047; t == 700) look(0); else if (t == 1200) look(1); else if (t == 1700) look(2);
	}
	// i comandi valgono da un fotogramma all'altro
	void aim() noexcept
	{
		if (wait > 0) { wait = s.freeze ? std::max(0, wait - 1024) : 0; } const bool hold = s.freeze && wait == 0; if (! hold) spectra.set(false);
		p.position = (float) std::clamp(s.position, 0.0, 1.0); p.pitch = (float) s.pitch; p.freeze = hold; p.gate = s.glitch; const float w = (float) s.warp - .5f; p.spectral.warp = 4 * w * w * w + .5f; p.spectral.quantization = (float) s.quant; p.spectral.refresh_rate = .01f + .99f * (float) s.refresh; p.spectral.phase_randomization = (float) blurOf(s.refresh);
		held = hold; auto& v = view; v.frozen = hold; v.waiting = wait > 0; v.glitching = s.glitch; for (int c = 0; c < 2; ++c) v.glitch[c] = core->frames(c).glitch(); v.scrubbing = s.scrub && refill == 0; v.refilling = refill > 0; v.pos = reel->pos; v.head = reel->tape.head; v.filled = reel->tape.filled;
	}
	void look(int which) noexcept
	{
		if (held) spectra.set(true);        // questo fotogramma e' gia' stato letto con Freeze acceso
		auto put = [&](int b, float v) { bands[(size_t) (which * kBands + b)].store(v, std::memory_order_relaxed); };
		if (which < 2) { const float* a = core->frames(0).texture(which); const float* b = core->frames(1).texture(which); for (int i = 0; i < kBands; ++i) put(i, (*rows)(i, [&](int k) { return std::max(std::abs(a[k]), std::abs(b[k])); }) / kFull); return; }
		for (int i = 0; i < kSize; ++i) { const auto& f = ring[(size_t) ((turn + i) & (kSize - 1))]; const double w = std::sin(kTwoPi * .5 * i / kSize); z[(size_t) i] = { f.l * w, f.r * w }; } fft.run(z.data());
		for (int i = 0; i < kBands; ++i) put(i, (*wide)(i, [&](int k) { const auto a = z[(size_t) k], b = std::conj(z[(size_t) ((kSize - k) % kSize)]); return (float) std::sqrt(std::max(std::norm(a + b), std::norm(a - b)) * .25); }) / (kSize / 3.14159265f));
	}

public:
	static constexpr float kUnity = .5f;                // il nucleo raddoppia: cosi' a comandi fermi il suono esce al suo livello
private:
	Settings s; double sr = 48000, base = 48000, k10 = 0, gi = 1, tIn = 1, lv = 1, tLevel = 1, mx = 1, tMix = 1, gain = 0; bool first = true, held = false; int F = 1, at = 0, phase = 0, refill = 0, wait = 0, hop = 0, turn = 0; uint32_t rng = 0x21;
	std::array<cexdsp::Rate, 4> rate; std::vector<float> late; std::array<float, 2> out {}; std::array<std::vector<double>, 2> mem; std::unique_ptr<grainlib::PhaseVocoder> core; grainlib::Parameters p; std::unique_ptr<Reel> reel; std::unique_ptr<Bands> rows, wide;
	std::array<grainlib::FloatFrame, kSize> ring {}; std::array<std::complex<double>, kSize> z {}; Fourier fft { kSize }; Hold spectra, sound;
};

// gli spettri salvati a un'altra frequenza di campionamento: ogni riga torna sulla sua frequenza
inline void retune(Spectra& q, double to)
{
	if (q.empty() || std::abs(q.rate - to) < .5) return; const double k = to / q.rate; const int n = (int) q.mag[0].size(); const auto old = q;
	for (int i = 0; i < n; ++i) {
		const double x = i * k; const int j = (int) x; const float f = (float) (x - j); for (size_t m = 0; m < 4; ++m) q.mag[m][(size_t) i] = j + 1 < n ? old.mag[m][(size_t) j] + (old.mag[m][(size_t) j + 1] - old.mag[m][(size_t) j]) * f : 0;
		const int near = std::min(n - 1, (int) std::lround(x)); for (size_t c = 0; c < 2; ++c) { double off = old.turn[c][(size_t) near] / 65536.0 - near / 4.0; off -= std::round(off); const double y = (near / 4.0 + off) / k; q.turn[c][(size_t) i] = (uint16_t) (int64_t) std::floor((y - std::floor(y)) * 65536); }
	}
	q.rate = to;
}
inline std::vector<float> resample(const std::vector<float>& s, double from, double to)
{
	if (std::abs(from - to) < .5) return s; const double ratio = from / to, cut = std::min(1.0, 1 / ratio) * .96, reach = 16 / cut; const int n = (int) s.size(); std::vector<float> y((size_t) (n / ratio));
	for (size_t i = 0; i < y.size(); ++i) { double v = 0; const double x = (double) i * ratio; for (int j = std::max(0, (int) std::ceil(x - reach)), e = std::min(n - 1, (int) (x + reach)); j <= e; ++j) { const double d = j - x, a = .5 * kTwoPi * d * cut; v += s[(size_t) j] * cut * (std::abs(a) < 1e-9 ? 1 : std::sin(a) / a) * (.5 + .5 * std::cos(.5 * kTwoPi * d / reach)); } y[i] = (float) v; }
	return y;
}
}
