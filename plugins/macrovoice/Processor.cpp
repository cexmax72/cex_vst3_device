#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

const cexmv::Info cexmv::kInfo[] {
	{ "Virtual analog", "VA", "detune", "pulse width", "saw shape" }, { "Waveshaping", "Shape", "waveshaper", "fold", "asymmetry" }, { "2-op FM", "FM", "ratio", "FM index", "feedback" }, { "Formant", "Formant", "formant ratio", "formant freq", "formant width" },
	{ "Harmonic", "Harmonic", "bumps", "main harmonic", "bump shape" }, { "Wavetable", "Wavetab", "bank", "row", "column" }, { "Chord", "Chord", "chord type", "inversion", "waveform" }, { "Speech", "Speech", "synthesis mode", "species", "phoneme / word" },
	{ "Swarm", "Swarm", "pitch spread", "density", "grain size" }, { "Filtered noise", "Noise", "filter type", "clock freq", "resonance" }, { "Particle", "Particle", "freq spread", "density", "filter type" }, { "Inharmonic string", "String", "material", "brightness", "decay" },
	{ "Modal resonator", "Modal", "material", "brightness", "decay" }, { "Bass drum", "Kick", "attack / drive", "brightness", "decay" }, { "Snare drum", "Snare", "tone / noise", "drum modes", "decay" }, { "Hi-hat", "Hi-hat", "metal / noise", "high-pass", "decay" },
	{ "VA + filter", "VA+VCF", "resonance", "cutoff", "wave / sub" }, { "Phase distortion", "PhaseDist", "dist. freq", "dist. amount", "asymmetry" }, { "6-op FM bank 1", "6-op 1", "preset", "mod level", "env stretch" }, { "6-op FM bank 2", "6-op 2", "preset", "mod level", "env stretch" },
	{ "6-op FM bank 3", "6-op 3", "preset", "mod level", "env stretch" }, { "Wave terrain", "Terrain", "terrain", "path radius", "path offset" }, { "String machine", "StrMach", "chord", "chorus / filter", "wave / colour" }, { "Chiptune", "Chiptune", "chord", "arpeggio", "PW / sync" } };

namespace {
constexpr const char* kIds[] { "model", "transp", "harmonics", "timbre", "morph", "fmenv", "timbreenv", "morphenv", "decay", "colour", "aux", "level", "glide", "velo", "voices", "bend", "hold", "fine" };
const juce::StringArray kDests { "Model", "Harmonics", "Timbre", "Morph", "Pitch", "FM Env", "Decay", "Colour", "Out/Aux", "Level" };
}

juce::AudioProcessorValueTreeState::ParameterLayout MacroVoiceProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }, w { -1, 1 }; juce::StringArray models; for (const auto& i : cexmv::kInfo) models.add(i.name);
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number), cross = FA().withStringFromValueFunction([](float v, int) { const int q = juce::roundToInt(v * 100); return q == 0 ? S("out") : q == 100 ? S("aux") : S(q) + "%"; }).withValueFromStringFunction([](const S& s) { return s.trim().startsWithIgnoreCase("o") ? 0.0f : s.trim().startsWithIgnoreCase("a") ? 1.0f : number(s) / 100; });
	const auto st = [](const char* before, const char* t, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + t; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.c("model", "Model", models, 0); p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.f("harmonics", "Harmonics", u, .5f, pct()); p.f("timbre", "Timbre", u, .5f, pct()); p.f("morph", "Morph", u, .5f, pct()); p.f("fmenv", "FM Env", w, 0, bip()); p.f("timbreenv", "Timbre Env", w, .45f, bip()); p.f("morphenv", "Morph Env", w, 0, bip());
	p.f("decay", "Decay", u, .5f, pct()); p.f("colour", "Colour", u, .5f, pct()); p.f("aux", "Out/Aux", u, 0, cross); p.f("level", "Level", { -48, 6 }, -6, db); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.f("velo", "Velo", u, .8f, pct()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false));
	p.c("hold", "Gate", { "Ping", "Hold" }, 0); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true));
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.more = { { cexmod::kA1 + 2, cexmv::dMorph, .2 }, { cexmod::kLfo, cexmv::dTimbre, .1 } }; add(l, kDests, { cexmod::kA1, cexmv::dHarmonics, .15 }, s); return l;
}

MacroVoiceProcessor::MacroVoiceProcessor() : Instrument("MacroVoice", layout()) { for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); }
cexmv::Settings MacroVoiceProcessor::settings() const
{
	int i = 0; auto v = [&] { return (double) src[(size_t) i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); };
	cexmv::Settings s; s.model = k(); s.transp = v(); s.harmonics = v(); s.timbre = v(); s.morph = v(); s.fmEnv = v(); s.timbreEnv = v(); s.morphEnv = v(); s.ring = v(); s.colour = v(); s.aux = v(); s.level = v(); s.glide = v(); s.velo = v(); s.voices = 1 << k(); s.bend = v(); s.hold = k() == 1; s.fine = v(); mods.read(s.mod); return s;
}
void MacroVoiceProcessor::prepareToPlay(double r, int) { synth->prepare(r); restart(); }
juce::AudioProcessorEditor* MacroVoiceProcessor::createEditor() { return new MacroVoiceEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MacroVoiceProcessor(); }
