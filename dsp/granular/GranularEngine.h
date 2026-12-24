// Cex Granular: ingresso, quattro secondi di memoria letti dai grani (o da Stretch, Looping, Spectral), Freeze, grani a tempo, uscita.
// Lo schema e' quello del device M4L cex_audio_Granular. Il nucleo gira a blocchi di 32 campioni fra 44,1 e 48 kHz; il segnale diretto
// resta alla frequenza della DAW e aspetta lo stesso ritardo (latency()).
#pragma once
#include "../common/Rate.h"
#include "Grains.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace cexgran {
enum Mode { Granular, Stretch, Looping, Spectral };
enum State { Recording, Frozen, WaitingHit, Refilling };
struct Settings
{
	double position = .3, size = .55, pitch = 0, density = .78, texture = .5, reverse = 0, rndPos = 0, rndPitch = 0, input = 0, feedback = .25, spread = .6, reverb = .3, mix = .7, level = 0;
	int mode = Granular, sync = 0, scale = 0; bool ramps = false, freeze = false, peak = false, lofi = false;
	bool keepsSound() const { return mode != Spectral && ! lofi; }          // la memoria a 16 bit: si carica, si salva, si conserva
};
struct Clock { double bpm = 120, ppq = 0; bool playing = false; };
inline double dbGain(double d) { return std::pow(10, d / 20); }
inline double syncBeats(int s) { return s ? 1.0 / (1 << (s - 1)) : 0; }
inline constexpr int kScales[6] { 4095, 0b101010110101, 0b010110101101, 0b010010101001, 0b000010000001, 1 };     // Off, Major, Minor, Penta, Fifths, Octave: bit 0 = la nota di partenza

// il suono fermo, dal campione piu' vecchio al piu' nuovo, lungo quanto la memoria
struct Clip { std::vector<int16_t> l, r; };

class Engine
{
public:
	static constexpr int kBlock = 32, kBins = 1024, kGrains = 48, kFrames = 7, kBands = 160; static constexpr double kUnity = 2 / .70710678118654752;
	struct GrainView { float from = 0, to = 0, at = 0, pan = 0, slope = 0, bias = 1, smooth = 0; bool ramps = false, reverse = false, on = false; };      // from, to = secondi fa
	struct View {
		int state = 0, mode = 0, grains = 0, frames = 6; bool lofi = false, tapped = false; float seconds = 4, rate = 0, head = 0;     // rate = grani liberi al secondo
		std::array<GrainView, kGrains> grain; struct { float from = 0, to = 0, at = 0; bool on = false; } window[2];
		float delay = 0, loopLength = 0, loopStart = 0, loopAt = 0;
	};

	View view; unsigned triggers = 0; double peakIn = 0, peakOut[2] {};
	std::array<std::atomic<float>, kBins> bins {}; std::array<std::atomic<float>, kFrames * kBands> bands {};
	std::atomic<unsigned> generation { 0 }; std::atomic<bool> holding { false };      // holding = c'e' un suono fermo da salvare

	int latency() const { return F * (kBlock - 1) + (F > 1 ? 48 * F : 0); }
	int memory() const { return total; }                       // campioni per canale a 16 bit
	double baseRate() const { return base; }

	void prepare(double sampleRate)
	{
		sr = sampleRate; F = cexdsp::factorFor(sr); base = sr / F; for (auto& r : rate) r.prepare(F); late.assign((size_t) latency() * 2, 0); at = 0;
		const int small = (int) (4000 * base * .002) + 128, large = small + 65536; mem[0].assign((size_t) large / 8 + 1, 0); mem[1].assign((size_t) small / 8 + 1, 0); bytes[0] = large; bytes[1] = small; total = (small >> 1) - 8;
		core = std::make_unique<grainlib::GranularProcessor>(); clip.l.assign((size_t) total, 0); clip.r.assign((size_t) total, 0); hasClip = false; install = false; holding = false; generation += 2;
		k10 = 1 - std::exp(-1 / (.01 * sr)); fill = phase = 0; for (auto& a : in) a = {}; for (auto& a : out) a = {}; first = true; fade = 1; hold = 0; grid = -1; gridAge = 0; trig = false; ef = es = 0; rng = 0x21; dice = 0x1234567; begin();
	}
	void set(const Settings& n)
	{
		s = n; tIn = dbGain(s.input); tLevel = dbGain(s.level);
		if (first) { now = s; gi = tIn; lv = tLevel; settle(); restart(); first = false; }
		const auto keep = now; now = s; now.mode = keep.mode; now.lofi = keep.lofi;
	}
	void trigger() { trig = true; }
	// scambia: il chiamante riceve la memoria vecchia e la libera lui. Lo chiama il thread audio, con le misure di memory()
	bool take(Clip& c) { if ((int) c.l.size() != total || (int) c.r.size() != total) return false; busy(1); std::swap(clip, c); busy(-1); hasClip = true; install = true; return true; }
	// dal thread dei messaggi: il suono fermo, se nel frattempo non cambia
	bool copyFrozen(Clip& c) const
	{
		const unsigned g = generation.load(std::memory_order_acquire); if (g & 1 || ! holding.load(std::memory_order_acquire)) return false;
		c.l.resize((size_t) total); c.r.resize((size_t) total); auto* const* b = ring.data(); const int h = ringHead.load();
		if (fromRing.load()) for (int i = 0; i < total; ++i) { const int k = h + i < total ? h + i : h + i - total; c.l[(size_t) i] = b[0][k]; c.r[(size_t) i] = b[1][k]; } else { c.l = clip.l; c.r = clip.r; }
		std::atomic_thread_fence(std::memory_order_acquire); return holding.load() && generation.load() == g;
	}

	void process(float* L, float* R, int n, const Clock& clock) noexcept
	{
		const int D = latency();
		for (int i = 0; i < n; ++i) {
			// un cambio di modo, di Lo-fi o di suono caricato passa dal silenzio
			if (now.mode != s.mode || now.lofi != s.lofi || (install && s.keepsSound() && s.freeze)) { fade -= 1 / (.005 * sr); if (fade <= 0) { fade = 0; change(); hold = D + 1; } }
			else if (hold > 0) --hold; else fade = std::min(1.0, fade + 1 / (.005 * sr));
			gi += (tIn - gi) * k10; lv += (tLevel - lv) * k10; const double x[2] { L[i] * gi, R[i] * gi }; peakIn = std::max({ peakIn, std::abs(x[0]), std::abs(x[1]) });
			if (phase == 0 && fill == 0) beat(clock, i);
			if (F == 1) { in[(size_t) fill] = { (float) x[0], (float) x[1] }; raw = std::max({ raw, std::abs(L[i]), std::abs(R[i]) }); }
			else { rate[0].push((float) x[0]); rate[1].push((float) x[1]); raw = std::max({ raw, std::abs(L[i]), std::abs(R[i]) }); if (phase == 0) in[(size_t) fill] = { rate[0].down(), rate[1].down() }; }
			if (phase == 0) { detect(raw); raw = 0; if (++fill == kBlock) { fill = 0; block(); } if (F > 1) { rate[2].pushBase(out[(size_t) fill].l); rate[3].pushBase(out[(size_t) fill].r); } }
			double* q = late.data() + (size_t) at * 2; const double dry[2] { q[0], q[1] }; q[0] = x[0]; q[1] = x[1]; at = at + 1 == D ? 0 : at + 1;
			const double w[2] { F == 1 ? out[(size_t) fill].l : rate[2].up(phase), F == 1 ? out[(size_t) fill].r : rate[3].up(phase) };
			const float m = mixFrom + (mixTo - mixFrom) * ((float) fill + (float) (phase + 1) / (float) F) / (float) kBlock; const double a = grainlib::Interpolate(grainlib::lut_xfade_in, m, 16.0f) * 1.2 * fade, b = grainlib::Interpolate(grainlib::lut_xfade_out, m, 16.0f);
			phase = phase + 1 == F ? 0 : phase + 1;
			// come nel device, ma 9 dB piu' forte: a Dry/Wet zero il segnale passa al suo livello
			for (int c = 0; c < 2; ++c) { const double y = soft((dry[c] * b + w[c] * a) * .5) * kUnity * lv; (c ? R : L)[i] = (float) y; peakOut[c] = std::max(peakOut[c], std::abs(y)); }
		}
	}
	// grani liberi al secondo, con le regole del nucleo
	static double freeRate(double density, double size, double base, bool lofi) { const double o = std::abs(density - .5) * 2, n = lofi ? 46 : 32; return n * o * o * o / grainSamples(size) * base / (lofi ? 2 : 1); }
	static double grainSamples(double size) { return grainlib::Interpolate(grainlib::lut_grain_size, (float) std::clamp(size, 0.0, 1.0), 256.0f); }
private:
	static double soft(double x) { x = std::clamp(x, -3.0, 3.0); return x * (27 + x * x) / (27 + 9 * x * x); }
	void begin()
	{
		grainlib::Random::state_ = &rng; std::memset((void*) core.get(), 0, sizeof(*core)); std::fill(mem[0].begin(), mem[0].end(), 0.0); std::fill(mem[1].begin(), mem[1].end(), 0.0);
		core->Init(mem[0].data(), (size_t) bytes[0], mem[1].data(), (size_t) bytes[1]); core->set_sample_rate((float) base); core->set_num_channels(2); core->wet_only = true; bin = -1;
	}
	void settle() { sm = { (float) s.pitch, (float) s.position, (float) s.size, (float) s.density, (float) s.texture, (float) s.mix }; mixFrom = mixTo = sm[5]; }
	// la memoria riparte da zero
	void restart()
	{
		core->set_low_fidelity(now.lofi); core->set_playback_mode((grainlib::PlaybackMode) now.mode); core->Prepare(); for (auto& b : bins) b.store(0, std::memory_order_relaxed); for (auto& b : bands) b.store(0, std::memory_order_relaxed); bin = -1;
		gate = false; armed = false; was = s.freeze; refill = 0; ringNow();
		if (s.freeze) { if (hasClip && now.keepsSound()) putClip(); else refill = (int) (now.mode == Spectral ? base : (now.lofi ? 16 : 4) * base); }      // Freeze gia' acceso, ma niente da tenere: prima si registra
	}
	// numero dispari = il suono fermo sta cambiando, chi lo copia deve riprovare
	void busy(int d) { if (d > 0 ? depth++ == 0 : --depth == 0) ++generation; }
	void ringNow() { auto* b = core->GetAudioBuf16(); ring = { b[0].get_buf16(), b[1].get_buf16() }; ringHead = now.keepsSound() ? b[0].head() : 0; }
	void change()
	{
		const bool was16 = now.keepsSound(), loses = (now.mode == Spectral) != (s.mode == Spectral) || now.lofi != s.lofi;
		if (loses && was16 && gate && ! hasClip) {      // il suono fermo si mette da parte, per quando si torna qui
			busy(1); auto* b = core->GetAudioBuf16(); for (int c = 0; c < 2; ++c) { const auto* p = b[c].get_buf16(); auto& to = c ? clip.r : clip.l; const int h = b[0].head(); std::copy(p + h, p + total, to.begin()); std::copy(p, p + h, to.begin() + (total - h)); } hasClip = true; fromRing = false; busy(-1);
		}
		now = s; if (loses) { busy(1); restart(); busy(-1); } else { core->set_playback_mode((grainlib::PlaybackMode) now.mode); core->Prepare(); }
		if (install && now.keepsSound() && s.freeze) putClip();
		for (auto& o : out) o = {};
	}
	void putClip()
	{
		busy(1); auto* b = core->GetAudioBuf16(); for (int c = 0; c < 2; ++c) { auto* p = b[c].get_buf16(); const auto& from = c ? clip.r : clip.l; std::copy(from.begin(), from.end(), p); std::copy(from.begin(), from.begin() + 8, p + total); b[c].Resync(0); }
		std::array<int, kBins> top {}; for (int i = 0; i < total; ++i) { auto& t = top[(size_t) ((int64_t) i * kBins / total)]; t = std::max({ t, std::abs((int) clip.l[(size_t) i]), std::abs((int) clip.r[(size_t) i]) }); } for (size_t i = 0; i < kBins; ++i) bins[i].store((float) top[i] / 32768, std::memory_order_relaxed);
		install = false; gate = true; armed = false; refill = 0; was = true; bin = -1; ringNow(); fromRing = true; holding = true; busy(-1);
	}

	// livello in 5 ms contro livello in 100 ms: l'attacco che Peak aspetta
	void detect(float x)
	{
		ef += (x - ef) * (1 - std::exp(-200 / base)); es += (x - es) * (1 - std::exp(-10 / base));
		if (armed) { ++age; if (hit > 0) ++hit; else if (ef > .01 && ef > 2 * es) hit = 1; }
	}
	void freezing()
	{
		if (! s.freeze) { gate = armed = false; refill = 0; hasClip = install = false; }
		else if (refill > 0) { if ((refill -= kBlock) <= 0) { refill = 0; gate = true; } }
		else if (! gate) { if (! was) { if (s.peak) { armed = true; age = hit = 0; } else gate = true; } if (armed && (! s.peak || hit > .15 * base || (hit == 0 && age > base))) { gate = true; armed = false; } }
		was = s.freeze;
	}
	double noise() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice / 2147483648.0 - 1; }
	// i valori tirati a sorte per un grano a tempo o da tasto; l'altezza scende alla nota piu' vicina della scala, verso lo zero
	double drawPitch()
	{
		int r = (int) std::lround(noise() * (now.rndPitch + .5)); const int top = (int) std::lround(now.rndPitch); r = std::clamp(r, -top, top);
		const int mask = kScales[(size_t) std::clamp(now.scale, 0, 5)]; for (int i = 0; i < 12 && ! (mask >> (((r % 12) + 12) % 12) & 1); ++i) r -= r > 0 ? 1 : -1; return r;
	}
	void beat(const Clock& c, int offset)
	{
		++gridAge; if (! s.sync || ! c.playing) { grid = -1; return; }
		const double step = syncBeats(s.sync), here = (c.ppq + offset / sr * c.bpm / 60) / step, span = kBlock * F / sr * c.bpm / 60 / step, k = std::ceil(here - 1e-6);
		if (k < here + span - 1e-6 && ! (k == grid && gridAge < 4)) { grid = k; gridAge = 0; trig = true; }
	}

	void block()
	{
		grainlib::Random::state_ = &rng; auto* p = core->mutable_parameters(); freezing();
		const float to[] { (float) now.pitch, (float) now.position, (float) now.size, (float) now.density, (float) now.texture, (float) now.mix }; for (size_t i = 0; i < 6; ++i) sm[i] += .1f * (to[i] - sm[i]);
		p->pitch = sm[0]; p->position = std::clamp(sm[1], 0.0f, 1.0f); p->size = std::clamp(sm[2], 0.0f, 1.0f); p->density = std::clamp(sm[3], 0.0f, 1.0f); p->texture = std::clamp(sm[4], 0.0f, 1.0f); p->dry_wet = 1;
		p->granular.reverse = (float) now.reverse; p->granular.ramps = now.ramps; p->stereo_spread = (float) now.spread; p->feedback = (float) now.feedback; p->reverb = (float) now.reverb; p->freeze = gate; p->trigger = trig;
		if (trig && now.mode == Granular) {
			if (now.rndPos > 0) { double q = p->position + noise() * now.rndPos; q = q < 0 ? -q : q > 1 ? 2 - q : q; p->position = (float) std::clamp(q, 0.0, 1.0); }
			if (now.rndPitch >= .5) p->pitch = (float) std::clamp(p->pitch + drawPitch(), -48.0, 48.0);
		}
		if (lastSync && ! now.sync) core->looper().Release(); lastSync = now.sync; triggers += trig; trig = false;
		const int before = headOf(); core->Process(in.data(), out.data(), kBlock); core->Prepare(); p->trigger = false; mixFrom = mixTo; mixTo = std::clamp(sm[5], 0.0f, 1.0f);
		float sum = 0; for (const auto& o : out) sum += o.l + o.r; if (! std::isfinite(sum)) { for (auto& o : out) o = {}; busy(1); begin(); settle(); restart(); busy(-1); }
		if (now.mode != Spectral && ! gate) scan(before); else if (now.mode == Spectral) spectrum(); if (now.keepsSound()) ringHead.store(headOf()); 
		const bool h = (gate && now.keepsSound()) || (hasClip && s.freeze); if (const bool live = gate && now.keepsSound(); h != holding.load() || live != fromRing.load()) { busy(1); fromRing = live; holding = h; busy(-1); }
		look();
	}
	int sizeOf() { return now.lofi ? core->GetAudioBuf8()[0].size() : core->GetAudioBuf16()[0].size(); }
	int headOf() { return now.mode == Spectral ? 0 : now.lofi ? core->GetAudioBuf8()[0].head() : core->GetAudioBuf16()[0].head(); }
	void scan(int from)
	{
		const int n = sizeOf(), end = headOf(); for (int i = from; i != end; i = i + 1 == n ? 0 : i + 1) {
			float v = 0; for (int c = 0; c < 2; ++c) v = std::max(v, std::abs(now.lofi ? (float) grainlib::MuLaw2Lin((uint8_t) core->GetAudioBuf8()[c].get_buf8()[i]) : (float) core->GetAudioBuf16()[c].get_buf16()[i]) / 32768);
			const int b = (int) ((int64_t) i * kBins / n); auto& a = bins[(size_t) b]; if (b != bin) { bin = b; a.store(v, std::memory_order_relaxed); } else if (v > a.load(std::memory_order_relaxed)) a.store(v, std::memory_order_relaxed);
		}
	}
	// una riga alla volta degli spettri in memoria, 20 Hz - 20 kHz
	void spectrum()
	{
		if (++turn % 8) return; const auto& f = core->vocoder().frames(0); const int k = turn / 8 % kFrames; if (k >= f.count()) return; const float* t = f.texture(k); const double hz = base / (now.lofi ? 2 : 1) / 4096;
		for (int b = 0; b < kBands; ++b) { const int lo = std::max(1, (int) (20 * std::pow(1000, (double) b / kBands) / hz)), hi = std::max(lo + 1, (int) (20 * std::pow(1000, (b + 1.0) / kBands) / hz)); float v = 0; for (int i = lo; i < hi && i < f.bins(); ++i) v = std::max(v, std::abs(t[i])); bands[(size_t) (k * kBands + b)].store(v, std::memory_order_relaxed); }
	}
	void look()
	{
		auto& v = view; const double r = base / (now.lofi ? 2 : 1); const int n = now.mode == Spectral ? 1 : sizeOf(), h = headOf(); v.state = armed ? WaitingHit : refill > 0 ? Refilling : gate ? Frozen : Recording; v.mode = now.mode; v.lofi = now.lofi; v.seconds = now.mode == Spectral ? 0 : (float) (n / r); v.head = (float) h / (float) n; v.tapped = now.mode == Looping && core->looper().synchronized();
		auto ago = [&](double i) { double d = std::fmod(h - i, n); return (d < 0 ? d + n : d) / r; };
		for (auto& g : v.grain) g.on = false; v.grains = 0; for (auto& w : v.window) w.on = false; v.rate = (float) freeRate(sm[3], sm[2], base, now.lofi);
		if (now.mode == Spectral) v.frames = std::clamp(core->vocoder().frames(0).count(), 2, (int) kFrames);
		if (now.mode == Granular) core->player().Look([&](int i, const grainlib::Grain::Look& g) { if (i >= kGrains) return; auto& q = v.grain[(size_t) i]; q.on = true; ++v.grains; q.from = (float) ago(g.start); q.to = q.from - (float) (g.span / r); q.at = g.at; q.pan = g.gain_r - g.gain_l; q.slope = g.slope; q.bias = g.bias; q.smooth = g.smooth; q.ramps = g.ramps; q.reverse = g.reverse; });
		if (now.mode == Stretch) for (int i = 0; i < 2; ++i) { const auto& w = core->stretcher().window(i); if (const_cast<grainlib::Window&>(w).done()) continue; auto& q = v.window[i]; q.on = true; q.from = (float) ago(w.start()); q.to = q.from - (float) (w.span() / r); q.at = w.at(); }
		if (now.mode == Looping) { auto& l = core->looper(); v.delay = (float) (l.delay() / r); v.loopLength = (float) (l.loop_length() / r); v.loopStart = (float) (l.loop_point() / r); v.loopAt = (float) (l.loop_phase() / r); }
	}

	Settings s, now; double sr = 48000, base = 48000, k10 = 0, fade = 1, gi = 1, tIn = 1, lv = 1, tLevel = 1, grid = -1, ef = 0, es = 0; float mixFrom = 0, mixTo = 0, raw = 0; bool first = true, trig = false, gate = false, armed = false, was = false, hasClip = false, install = false;
	int F = 1, fill = 0, phase = 0, at = 0, hold = 0, gridAge = 0, total = 0, bytes[2] {}, refill = 0, age = 0, hit = 0, lastSync = 0, bin = -1, turn = 0, depth = 0; uint32_t rng = 0x21, dice = 1;
	std::array<float, 6> sm {}; std::array<grainlib::FloatFrame, kBlock> in {}, out {}; std::array<cexdsp::Rate, 4> rate; std::vector<double> late, mem[2]; std::unique_ptr<grainlib::GranularProcessor> core; Clip clip;
	std::array<int16_t*, 2> ring {}; std::atomic<int> ringHead { 0 }; std::atomic<bool> fromRing { false };
};

// un suono qualsiasi diventa la memoria: ricampionato, tagliato a quattro secondi o ripetuto. La fine del suono e' il campione piu' nuovo
inline bool makeClip(const std::vector<float>& l, const std::vector<float>& r, double from, double to, int size, Clip& c)
{
	const double ratio = from / to; const int n = (int) l.size(), len = (int) std::min<double>(size, std::floor(n / ratio + 1e-6)); if (len < 256) return false;
	const int edge = len < size ? std::min(96, len / 4) : 0, shift = (len - size % len) % len; const bool same = std::abs(ratio - 1) < 1e-9; const double cut = std::min(1.0, 1 / ratio) * .96, reach = 24 / cut;
	for (int k = 0; k < 2; ++k) {
		const auto& s = k ? r : l; std::vector<int16_t> y((size_t) len);
		for (int i = 0; i < len; ++i) {
			double v = 0; if (same) v = s[(size_t) i]; else { const double p = i * ratio; for (int j = std::max(0, (int) std::ceil(p - reach)), e = std::min(n - 1, (int) (p + reach)); j <= e; ++j) { const double d = j - p, a = 3.14159265358979 * d * cut; v += s[(size_t) j] * cut * (std::abs(a) < 1e-9 ? 1 : std::sin(a) / a) * (.5 + .5 * std::cos(3.14159265358979 * d / reach)); } }
			if (const int q = std::min(i, len - 1 - i); q < edge) v *= (double) q / edge; y[(size_t) i] = (int16_t) std::lround(std::clamp(v, -1.0, .9999) * 32768);
		}
		auto& o = k ? c.r : c.l; o.resize((size_t) size); for (int i = 0; i < size; ++i) o[(size_t) i] = y[(size_t) ((i + shift) % len)];
	}
	return true;
}
}
