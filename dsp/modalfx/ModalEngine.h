// Cex ModalFx: ingresso mono, risonatore, note MIDI con Glide, LFO su Position, inviluppo su Damping, uscita.
// Lo schema e' quello del device M4L cex_audio_ModalFx.
#pragma once
#include "Resonator.h"

namespace cexmodal {
enum Mode { Both, Modal, Bowed };
inline constexpr double kBeats[] { 4, 2, 1, .5, .25, .125, 4.0 / 3, 2.0 / 3, 1.0 / 3, 1.0 / 6, 3, 1.5, .75 };
struct Settings
{
	double geometry = .4, bright = .55, damping = .6, position = .3, freq = 36, fine = 0, blend = .5, width = .5, rate = .3, lfoAmt = 0, input = 0, envDamp = 0, mix = .5, level = 0, transp = 0, glide = 20, inharm = 0;
	int mode = Modal, material = modal::Morph, division = 2; bool sync = false, midi = false;
};
struct Clock { double bpm = 120, ppq = 0; bool playing = false; };
inline double hzOf(double semis) { return 440 * std::pow(2, (std::clamp(semis, 0.0, 127.0) - 69) / 12); }
inline double dbGain(double d) { return std::pow(10, d / 20); }

class Engine
{
public:
	// quello che il pannello disegna
	double pitch = 36, wet[2] {}, inNow = 0, env = 0;
	double position() const { return res.positionNow; }
	double dampingNow() const { return bankOf.damping; }
	int note() const { return last; }

	void prepare(double sampleRate)
	{
		sr = sampleRate; res.prepare(sr); at = 0; phase = 0; env = 0; first = true; held.fill(0); heldN = 0; last = -1; fade = 1; pending = false; made = false; custom.reserve(modal::kModes); modal::tableOf(modal::Bar);
		k10 = 1 - std::exp(-1 / (.01 * sr)); up = 220 * sr / 44100; down = 6600 * sr / 44100; const auto n = (size_t) res.block(); x.assign(n, 0); ce.assign(n, 0); si.assign(n, 0); gu.assign(n, 0);
	}
	void setCustom(const modal::Table& t) { custom = t; custom.resize(std::min(custom.size(), (size_t) modal::kModes)); if (s.material == modal::Custom) pending = true; }
	void set(const Settings& n)
	{
		if (n.midi != s.midi) { heldN = 0; last = -1; }
		if (first) { s = n; now = n.material; pending = false; } else { if (n.material != s.material) pending = true; s = n; }
		tGain[0] = s.mode == Bowed ? 0 : s.mode == Modal ? .5 : .5 + .5 * std::cos(s.blend * 3.14159265358979); tGain[1] = s.mode == Modal ? 0 : s.mode == Bowed ? .5 : .5 - .5 * std::cos(s.blend * 3.14159265358979);
		tIn = dbGain(s.input) * .5; tMix = s.mix; tLevel = dbGain(s.level); tWidth = s.width;
		aim(target(), 10);
	}
	void noteOn(int n) { if (! s.midi) return; drop(n); if (heldN < 128) held[(size_t) heldN++] = n; play(); }
	void noteOff(int n) { if (! s.midi) return; drop(n); play(); }
	void allOff() { heldN = 0; }

	// n campioni; clock = posizione della DAW al primo
	void process(float* L, float* R, int n, const Clock& clock)
	{
		for (int done = 0; done < n;) {
			if (at == 0) block(clock, done);
			const int k = std::min(n - done, res.block() - at); segment(L + done, R + done, k); at += k; done += k; if (at >= res.block()) at = 0;
		}
	}
	double peakTail[2] {}, peakIn = 0;      // massimi dall'ultima lettura
	float* tapWet = nullptr; float* tapIn = nullptr;   // se ci sono, qui vanno coda e ingresso (mono)
private:
	void drop(int n) { int j = 0; for (int i = 0; i < heldN; ++i) if (held[(size_t) i] != n) held[(size_t) j++] = held[(size_t) i]; heldN = j; }
	void play() { if (heldN > 0 && held[(size_t) heldN - 1] != last) { last = held[(size_t) heldN - 1]; aim(target(), std::max(1.0, s.glide)); } }
	double target() const { return std::clamp((s.midi && last >= 0 ? last + s.transp : s.freq) + s.fine / 100, 0.0, 127.0); }
	// verso t in ms millisecondi, in linea retta sui semitoni; una regolazione non accorcia il Glide in corso verso la stessa nota
	void aim(double t, double ms) { if (first) { pitch = goal = t; left = 0; return; } if (t == goal) return; goal = t; left = std::max(1, (int) std::ceil(ms * .001 * sr / res.block())); }

	void block(const Clock& c, int offset)
	{
		const int B = res.block();
		if (left > 0) { pitch += (goal - pitch) / left; if (--left == 0) pitch = goal; }
		// LFO: con Sync segue la posizione nel brano, e sta fermo a trasporto fermo
		if (s.sync) { if (c.playing) { const double p = (c.ppq + offset / sr * c.bpm / 60) / kBeats[std::clamp(s.division, 0, 12)]; phase = p - std::floor(p); } } else { phase += s.rate * B / sr; phase -= std::floor(phase); }
		const double pos = std::clamp(s.position + .5 * s.lfoAmt * std::cos(6.283185307179586 * phase), 0.0, 1.0);
		const double a = first ? 1 : 1 - std::exp(-B / (.015 * sr)); auto go = [a](double& v, double t) { v += (t - v) * a; if (std::abs(t - v) < 1e-6) v = t; };
		go(kn[0], s.geometry); go(kn[1], s.bright); go(kn[2], s.damping); go(kn[3], s.inharm); go(bankOf.damping, std::clamp(s.damping + s.envDamp * std::min(1.0, env * 4), 0.0, 1.0));
		if (pending && fade <= 1e-4) { now = s.material; pending = false; made = false; make = 0; }
		const std::array<double, 7> key { pitch, kn[0], kn[1], kn[2], kn[3], bankOf.damping, (double) now };
		if (! made || key != seen) { bankOf.hz = hzOf(pitch); bankOf.geometry = kn[0]; bankOf.bright = kn[1]; bankOf.baseDamping = kn[2]; bankOf.inharm = kn[3]; bankOf.material = now; bankOf.custom = &custom; const auto b = modal::tune(bankOf, res.baseRate()); res.set(b); tMake = b.makeup; if (make == 0 || first) make = tMake; seen = key; made = true; }
		if (first) { res.positionNow = pos; gm[0] = tGain[0]; gm[1] = tGain[1]; gi = tIn; mx = tMix; lv = tLevel; wd = tWidth; first = false; }
		res.begin(pos);
	}
	void segment(float* L, float* R, int n)
	{
		std::fill_n(ce.begin(), n, 0.0); std::fill_n(si.begin(), n, 0.0); std::fill_n(gu.begin(), n, 0.0);
		for (int i = 0; i < n; ++i) { gi += (tIn - gi) * k10; const double e = std::abs((double) L[i]) + std::abs((double) R[i]); env += (e - env) / (e > env ? up : down); x[(size_t) i] = ((double) L[i] + R[i]) * gi; }
		// una parte spenta, finita la dissolvenza, si ferma e si svuota
		const bool m = tGain[0] > 0 || gm[0] > 1e-5, g = tGain[1] > 0 || gm[1] > 1e-5;
		if (m) res.modes(x.data(), ce.data(), si.data(), n); else if (onM) res.clearModes(); if (g) res.guides(x.data(), gu.data(), n); else if (onG) res.clearGuides(); onM = m; onG = g;
		const double kMake = k10 * .3, kFade = 1 / (.006 * sr);
		for (int i = 0; i < n; ++i) {
			gm[0] += (tGain[0] - gm[0]) * k10; gm[1] += (tGain[1] - gm[1]) * k10; mx += (tMix - mx) * k10; lv += (tLevel - lv) * k10; wd += (tWidth - wd) * k10; make += (tMake - make) * kMake;
			fade = pending ? std::max(0.0, fade - kFade) : std::min(1.0, fade + kFade);
			const auto j = (size_t) i; const double c = ce[j] * gm[0] + gu[j] * gm[1], w = si[j] * gm[0] * wd, v = make * fade; wet[0] = modal::Resonator::limit(c + w) * v; wet[1] = modal::Resonator::limit(c - w) * v;
			if (tapWet != nullptr) { *tapWet++ = (float) ((wet[0] + wet[1]) * .5); *tapIn++ = (float) x[j]; }
			peakIn = std::max(peakIn, std::abs(x[j])); peakTail[0] = std::max(peakTail[0], std::abs(wet[0])); peakTail[1] = std::max(peakTail[1], std::abs(wet[1]));
			L[i] = (float) ((L[i] * (1 - mx) + wet[0] * mx) * lv); R[i] = (float) ((R[i] * (1 - mx) + wet[1] * mx) * lv);
		}
	}

	double sr = 48000, k10 = 0, up = 220, down = 6600, phase = 0, goal = 36, fade = 1, make = 1, tMake = 1, gi = .5, tIn = .5, mx = .5, tMix = .5, lv = 1, tLevel = 1, wd = .5, tWidth = .5; double gm[2] { .5, 0 }, tGain[2] { .5, 0 }, kn[4] {};
	int at = 0, left = 0, heldN = 0, last = -1, now = 0; bool first = true, pending = false, made = false, onM = false, onG = false; std::array<int, 128> held {}; std::array<double, 7> seen {};
	Settings s; modal::Resonator res; modal::Tuning bankOf; modal::Table custom; std::vector<double> x, ce, si, gu;
};
}
