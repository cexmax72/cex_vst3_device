// Cex Resonator: ingresso, fino a quattro risonatori (o uno con piu' voci), colpi a tempo e da MIDI, modello Comb, uscita.
// Lo schema e' quello del device M4L cex_audio_Resonator. I risonatori girano a blocchi di 32 campioni fra 44,1 e 48 kHz; Comb gira
// alla frequenza della DAW. Tutto aspetta il ritardo dei blocchi (latency()), cosi' il segnale diretto resta allineato.
#pragma once
#include "../common/Rate.h"
#include "CombEngine.h"
#include "Materials.h"
#include "Unit.h"

namespace cexres {
enum Model { Modal, Sympa, Inharm, Fm, Chords, Verb, Comb };
enum Strum { Auto, Quarter, Eighth, Sixteenth, Never };
struct Settings
{
	double structure = .25, bright = .5, damping = .7, position = .25, freq = 48, fine = 0, transp = 0, input = 0, mix = 1, width = .7, level = 0, inharm = 0, buzz = .5, scatter = .35, harm = 0, drive = .1, stereo = .75;
	int model = Modal, poly = 0, strum = Auto, material = 0; bool synth = false, midi = false, gate = false, freeze = false;
	bool usesSynth() const { return synth && model != Comb; }
	int usesMaterial() const { return model == Modal && ! synth ? material : 0; }
	int voices() const { return model == Comb ? 1 : 1 << poly; }
	// voci dentro un risonatore: con le note MIDI ogni nota ha un risonatore suo
	int inside() const { return midi ? 1 : voices(); }
};
struct Clock { double bpm = 120, ppq = 0; bool playing = false; };
inline double hzOf(double semis) { return 440 * std::pow(2, (semis - 69) / 12); }
inline double dbGain(double d) { return std::pow(10, d / 20); }

// i 17 accordi di Comb: semitoni delle corde 2, 3 e 4 sopra la prima
inline constexpr double kCombChords[3][18] {
	{ 0, 4 / 128.0, 16 / 128.0, 4 / 128.0, 4 / 128.0, 12, 12, 4, 4, 3, 3, 2, 4, 3, 4, 3, 4, 4 },
	{ 0, 8 / 128.0, 32 / 128.0, 7, 12, 24, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 },
	{ 0, 12 / 128.0, 48 / 128.0, 7 + 4 / 128.0, 12 + 4 / 128.0, 36, 19, 12, 11, 10, 12, 12, 12, 14, 14, 16, 16, 16 } };
inline double combChord(int string, double c)      // un breve scivolo, poi l'accordo
{
	if (string == 0) return 0;
	const double x = std::clamp(c, 0.0, 1.0) * 16; const int i = std::min(16, (int) x); const double f = x - i, *t = kCombChords[string - 1]; return f < .5 ? t[i] + (t[i + 1] - t[i]) * f * 2 : t[i + 1];
}

class Engine
{
public:
	static constexpr int kUnits = 4, kLevels = 64;
	struct Voice { int note = -1; bool on = false; unsigned stamp = 0; };
	// quello che il pannello disegna
	std::array<Voice, kUnits> voice {}; int lastNote = -1, activeVoice = 0; unsigned strums = 0; double peakIn = 0, peakOut[2] {};
	std::array<std::array<float, kLevels>, kUnits> levels {};      // ampiezza dei modi o delle corde di ogni voce
	const Settings& playing() const { return now; }

	int latency() const { return F * (reson::kBlock - 1) + (F > 1 ? 48 * F : 0); }      // un blocco esce mentre entra il suo ultimo campione
	void prepare(double sampleRate)
	{
		sr = sampleRate; F = cexdsp::factorFor(sr); base = sr / F; for (auto& r : rate) r.prepare(F); for (auto& u : unit) u.prepare(base); comb.prepare(sr); late.assign((size_t) latency() * 2, 0); at = 0;
		k10 = 1 - std::exp(-1 / (.01 * sr)); kGate = 1 - std::exp(-1 / (.005 * base)); fill = phase = 0; for (auto& a : in) a = 0; for (auto& a : out) for (auto& x : a) x = 0; reson::tables();
		first = true; fade = 1; hold = 0; heldN = 0; lastNote = -1; clockN = 0; activeVoice = 0; voice = {}; strike = {}; grid = -1; gridAge = 0; levels = {}; combTrig = 0;
	}
	void set(const Settings& n)
	{
		s = n; if (first) { now = n; rebuild(); }
		tIn = dbGain(s.input); tMix = s.mix; tLevel = dbGain(s.level); tWidth = s.width;
		now.gate = s.gate; if (! same()) { const auto keep = now; now = s; now.model = keep.model; now.synth = keep.synth; now.material = keep.material; now.poly = keep.poly; now.midi = keep.midi; } else now = s;
		if (first) { gi = tIn; mx = tMix; lv = tLevel; wd = tWidth; for (int i = 0; i < kUnits; ++i) unit[(size_t) i].wake(knobs(i)); first = false; }
		table.buzz = now.usesMaterial() && materials()[(size_t) now.material].buzz ? now.buzz : 0; tuneComb();
	}
	void noteOn(int p) { if (now.midi) key(p, true); else if (s.midi) hold1(p); }
	void noteOff(int p) { if (now.midi) key(p, false); else drop(p); }
	void allOff() { while (heldN > 0) noteOff(held[(size_t) heldN - 1]); }

	void process(float* L, float* R, int n, const Clock& clock) noexcept
	{
		const int D = latency();
		for (int i = 0; i < n; ++i) {
			// un cambio di modello, voci, materiale o MIDI passa dal silenzio: si chiude, si cambia, si aspetta il ritardo, si riapre
			if (! same()) { fade -= 1 / (.005 * sr); if (fade <= 0) { fade = 0; now = s; rebuild(); for (int u = 0; u < kUnits; ++u) unit[(size_t) u].wake(knobs(u)); comb.prepare(sr); combTrig = 0; comb.set(CombEngine::p_trig, 0); set(Settings(s)); hold = D + 1; } }
			else if (hold > 0) --hold; else fade = std::min(1.0, fade + 1 / (.005 * sr));
			gi += (tIn - gi) * k10; mx += (tMix - mx) * k10; lv += (tLevel - lv) * k10; wd += (tWidth - wd) * k10;
			const double mono = ((double) L[i] + R[i]) * .5 * gi; peakIn = std::max(peakIn, std::abs(mono)); double w[2] {};
			if (phase == 0 && fill == 0) beat(clock, i);
			if (F == 1) in[(size_t) fill] = mono; else { rate[0].push((float) mono); if (phase == 0) in[(size_t) fill] = rate[0].down(); }
			if (phase == 0) { if (++fill == reson::kBlock) { fill = 0; block(); } if (F > 1) for (int c = 0; c < 2; ++c) rate[1 + c].pushBase((float) out[(size_t) c][(size_t) fill]); }
			double* q = late.data() + (size_t) at * 2; const double dry[2] { q[0], q[1] }; q[0] = L[i]; q[1] = R[i]; at = at + 1 == D ? 0 : at + 1;
			if (now.model == Comb) { const double x[2] { dry[0] * gi, dry[1] * gi }; comb.tick(x, w); }
			else { const double o = F == 1 ? out[0][(size_t) fill] : rate[1].up(phase), a = F == 1 ? out[1][(size_t) fill] : rate[2].up(phase), p = (1 + wd) / 2, m = (1 - wd) / 2; w[0] = o * p + a * m; w[1] = a * p + o * m; }
			phase = phase + 1 == F ? 0 : phase + 1;
			L[i] = (float) ((dry[0] * (1 - mx) + w[0] * fade * mx) * lv); R[i] = (float) ((dry[1] * (1 - mx) + w[1] * fade * mx) * lv);
			peakOut[0] = std::max(peakOut[0], (double) std::abs(L[i])); peakOut[1] = std::max(peakOut[1], (double) std::abs(R[i]));
		}
	}
private:
	bool same() const { return s.model == now.model && s.usesSynth() == now.usesSynth() && s.usesMaterial() == now.usesMaterial() && s.voices() == now.voices() && s.midi == now.midi; }
	int count() const { return now.midi ? 1 << now.poly : 1; }          // risonatori in uso (con Comb: note tenute)

	// ---- note: una voce per nota. Gate: l'ingresso passa solo mentre la nota e' tenuta; senza, le ultime note restano
	void drop(int p) { int j = 0; for (int i = 0; i < heldN; ++i) if (held[(size_t) i] != p) held[(size_t) j++] = held[(size_t) i]; heldN = j; }
	void hold1(int p) { drop(p); if (heldN < 128) held[(size_t) heldN++] = p; }
	bool isHeld(int p) const { return std::find(held.begin(), held.begin() + heldN, p) != held.begin() + heldN; }
	void start(int i, int p, bool hit)
	{
		auto& v = voice[(size_t) i]; v.note = p; v.on = true; v.stamp = ++clockN; lastNote = p; activeVoice = i;
		if (now.model == Comb) { tuneComb(); if (hit) pluckComb(); } else if (hit) strike[(size_t) i] = true;
	}
	void key(int p, bool down)
	{
		const int n = count(); int i = -1; drop(p); for (int k = 0; k < n; ++k) if (voice[(size_t) k].on && voice[(size_t) k].note == p) i = k;
		if (down) {
			hold1(p);
			if (i < 0) { auto age = [this](int k) { const auto& v = voice[(size_t) k]; return (v.on && isHeld(v.note) ? 1e12 : 0.0) + v.stamp; }; i = 0; for (int k = 1; k < n; ++k) if (age(k) < age(i)) i = k; }   // una voce lasciata, o la piu' vecchia
			for (int k = 0; k < n; ++k) if (k != i && ! isHeld(voice[(size_t) k].note)) voice[(size_t) k].on = false;
			start(i, p, true);
		} else if (i >= 0) {
			int wait = -1; for (int k = 0; k < heldN; ++k) { bool sounds = false; for (int u = 0; u < n; ++u) sounds = sounds || (voice[(size_t) u].on && voice[(size_t) u].note == held[(size_t) k]); if (! sounds) wait = held[(size_t) k]; }   // tenuta, ma senza voce
			if (wait >= 0) start(i, wait, false); else if (s.gate) voice[(size_t) i].on = false;
		}
	}
	void rebuild()
	{
		voice = {}; activeVoice = 0; strike = {}; lastNote = -1; gains = {};
		if (! now.midi) { heldN = 0; voice[0].on = true; }
		else { const int n = std::min(count(), heldN), from = heldN - n; for (int k = 0; k < n; ++k) start(k, held[(size_t) (from + k)], false); if (n == 0 && ! now.gate) voice[0].on = true; }
		table.m.n = 0; for (const auto& m : materials()[(size_t) now.usesMaterial()].modes) { const int k = table.m.n++; table.m.ratio[k] = m.ratio; table.m.gain[k] = m.level; table.m.decay[k] = m.length; } ++table.version;
		for (auto& u : unit) { u.setMaterial(&table); if (now.model != Comb) u.choose(now.model, now.usesSynth(), now.inside()); }
	}
	double pitchOf(int i) const { const int p = voice[(size_t) i].note; return (now.midi && p >= 0 ? p + now.transp : now.freq) + now.fine / 100; }
	reson::Knobs knobs(int i) const
	{
		const double n = pitchOf(i), pot = std::clamp((n - 12) / 60, 0.0, 1.0);
		return { now.usesMaterial() ? (now.inharm + 1) / 2 : now.structure, now.bright, now.damping, now.position, pot, std::clamp(n - 12 - 60 * pot, -48.0, 48.0) };
	}

	// ---- colpi
	void pluckComb() { comb.set(CombEngine::p_trig, ++combTrig); ++strums; }
	void hitAll()
	{
		if (now.model == Comb) { pluckComb(); return; }
		if (now.midi) { for (int i = 0; i < count(); ++i) if (voice[(size_t) i].on) strike[(size_t) i] = true; } else strike[0] = true;
	}
	// 1/4, 1/8, 1/16 seguono la griglia del brano, a trasporto in moto
	void beat(const Clock& c, int offset)
	{
		++gridAge; if (s.strum == Auto || s.strum == Never || ! c.playing) { grid = -1; return; }
		const double step = 1.0 / (1 << (s.strum - 1)), here = (c.ppq + offset / sr * c.bpm / 60) / step, span = reson::kBlock * F / sr * c.bpm / 60 / step, k = std::ceil(here - 1e-6);
		if (k < here + span - 1e-6 && ! (k == grid && gridAge < 4)) { grid = k; gridAge = 0; hitAll(); }
	}
	void tuneComb()
	{
		using E = CombEngine; const double n = (now.midi && lastNote >= 0 ? lastNote + now.transp : now.freq) + now.fine / 100; comb.set(E::p_hz, hzOf(n)); comb.set(E::p_s1, combChord(1, now.structure)); comb.set(E::p_s2, combChord(2, now.structure)); comb.set(E::p_s3, combChord(3, now.structure));
		comb.set(E::p_auto, now.strum == Auto && ! now.midi); comb.set(E::p_decay, now.damping); comb.set(E::p_tone, now.bright); comb.set(E::p_burst, now.position); comb.set(E::p_scatter, now.scatter); comb.set(E::p_harm, now.harm); comb.set(E::p_drive, now.drive); comb.set(E::p_stereo, now.stereo); comb.set(E::p_freeze, now.freeze);
	}

	void block()
	{
		if (now.model == Comb) {
			const double* s0[] { &comb.m_lb00, &comb.m_lb10, &comb.m_lb20, &comb.m_lb30 }; const double* s1[] { &comb.m_lb01, &comb.m_lb11, &comb.m_lb21, &comb.m_lb31 };
			for (size_t i = 0; i < 4; ++i) follow(levels[0][i], std::max(std::abs(*s0[i]), std::abs(*s1[i])));
			if (comb.m_av != combSide) { combSide = comb.m_av; if (now.strum == Auto && ! now.midi) ++strums; }
			return;
		}
		int active = 0; for (int i = 0; i < count(); ++i) active += voice[(size_t) i].on; const double share = 1 / std::sqrt(std::max(1, active));
		double x[reson::kBlock], o[2][reson::kBlock]; for (auto& a : out) a.fill(0);
		for (int i = 0; i < count(); ++i) {
			const auto j = (size_t) i; const double to = voice[j].on ? share : 0; for (int k = 0; k < reson::kBlock; ++k) { gains[j] += (to - gains[j]) * kGate; x[k] = in[(size_t) k] * gains[j]; }
			unit[j].block(x, o[0], o[1], knobs(i), strike[j], now.strum == Auto && ! now.midi); strike[j] = false; if (unit[j].strummed) ++strums;
			for (size_t c = 0; c < 2; ++c) for (size_t k = 0; k < reson::kBlock; ++k) out[c][k] += o[c][k];
			for (int v = 0; v < now.inside(); ++v) { double e[kLevels] {}; unit[j].levels(v, e, kLevels); auto& to2 = levels[(size_t) (i + v)]; for (size_t k = 0; k < kLevels; ++k) follow(to2[k], e[k]); }
		}
		// difesa: se un nucleo dovesse uscire dai numeri validi riparte da zero, invece di restare muto
		double sum = 0; for (const auto& a : out) for (const double y : a) sum += y; if (! std::isfinite(sum)) { for (auto& a : out) a.fill(0); for (int i = 0; i < kUnits; ++i) unit[(size_t) i].wake(knobs(i)); levels = {}; }
		if (! now.midi) activeVoice = unit[0].active();
	}
	static void follow(float& v, double x) { v = std::max((float) x, v * .985f); }

	Settings s, now; double sr = 48000, base = 48000, k10 = 0, kGate = 0, fade = 1, gi = 1, tIn = 1, mx = 1, tMix = 1, lv = 1, tLevel = 1, wd = .7, tWidth = .7, grid = -1, combTrig = 0, combSide = 0; bool first = true;
	int F = 1, fill = 0, phase = 0, at = 0, hold = 0, heldN = 0, gridAge = 0; unsigned clockN = 0; std::array<int, 128> held {}; std::array<bool, kUnits> strike {}; std::array<double, kUnits> gains {};
	std::array<reson::Unit, kUnits> unit; reson::CexMaterial table; CombEngine comb; std::array<cexdsp::Rate, 3> rate;
	std::array<double, reson::kBlock> in {}; std::array<std::array<double, reson::kBlock>, 2> out {}; std::vector<double> late;
};
}
