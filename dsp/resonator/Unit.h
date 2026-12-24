// Una "voce" del risonatore come la fa il device M4L: ingressi filtrati a blocchi, riconoscimento degli attacchi, risonatore o synth
// ad accordi. Le stesse costanti dell'external cex.rngs~ (lettura delle manopole: Copyright 2015 Emilie Gillet, 2019 Volker Boehm, MIT).
#pragma once
#include "Voices.h"
#include <array>
#include <memory>
#include <new>
#include <vector>

namespace reson {
inline constexpr int kBlock = (int) kMaxBlockSize;
struct Knobs { double structure = .25, brightness = .5, damping = .7, position = .25, pot = .6, fm = 0; };   // pot = altezza da MIDI 12 (0) a 72 (1), fm = semitoni in piu'

class Unit
{
public:
	void prepare(double rate)
	{
		sr = rate; again(*part); again(*synth); again(strummer); part->Init(memory.data(), sr); synth->Init(memory.data(), sr); strummer.Init(.01, sr / kBlock, sr);
		lp = {}; now = before = false; strummed = false; part->set_model((ResonatorModel) model); synth->set_fx((FxType) model); part->set_polyphony(voices); synth->set_polyphony(voices); part->set_material(material);
	}
	// il risonatore si vuota e le manopole partono gia' al loro posto
	void wake(const Knobs& k) { prepare(sr); lp = { k.structure, k.brightness, k.damping, k.position, k.pot }; }
	void choose(int m, bool syn, int poly) { model = m; useSynth = syn; voices = poly; part->set_model((ResonatorModel) m); synth->set_fx((FxType) m); part->set_polyphony(poly); synth->set_polyphony(poly); }
	void setMaterial(const CexMaterial* m) { material = m; part->set_material(m); }
	int active() const { return useSynth ? synth->active_group() : part->active_voice(); }
	bool strummed = false;                        // in questo blocco e' partito un colpo
	void levels(int voice, double* to, int n) const { if (useSynth) { if (voice < voices) to[0] = synth->level(voice); } else part->levels(voice, to, n); }
	Knobs seen() const { return { lp[0], lp[1], lp[2], lp[3], lp[4], 0 }; }

	// trigger = colpo da fuori; listen = si ascoltano gli attacchi dell'ingresso
	void block(const double* in, double* out, double* aux, const Knobs& k, bool trigger, bool listen)
	{
		const double to[] { k.structure, k.brightness, k.damping, k.position, k.pot }, c[] { .01, .01, .01, .01, .5 }; for (size_t i = 0; i < 5; ++i) lp[i] += c[i] * (to[i] - lp[i]);
		Patch p { std::clamp(lp[0], 0.0, .9995), std::clamp(lp[1], 0.0, 1.0), std::clamp(lp[2], 0.0, 1.0), std::clamp(lp[3], 0.0, 1.0) };
		PerformanceState s {}; s.internal_exciter = false; s.internal_note = true; s.internal_strum = listen; s.note = 0; s.fm = k.fm; s.tonic = 12 + 60 * lp[4]; s.chord = (int) std::round(p.structure * (kNumChords - 1));
		s.strum = now && ! before; before = now; now = trigger && ! listen;
		strummer.Process(useSynth ? nullptr : in, kMaxBlockSize, &s);
		if (useSynth) synth->Process(s, p, in, out, aux, kMaxBlockSize); else part->Process(s, p, in, out, aux, kMaxBlockSize);
		strummed = s.strum;
	}
private:
	template <class T> static void again(T& t) { t.~T(); new (&t) T(); }         // tutto a zero, senza passare dalla pila
	std::unique_ptr<Part> part = std::make_unique<Part>(); std::unique_ptr<StringSynthPart> synth = std::make_unique<StringSynthPart>(); Strummer strummer {}; const CexMaterial* material = nullptr; std::vector<uint16_t> memory = std::vector<uint16_t>(65536);
	double sr = 48000; std::array<double, 5> lp {}; int model = 0, voices = 1; bool useSynth = false, now = false, before = false;
};
}
