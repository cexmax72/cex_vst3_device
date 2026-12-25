#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

const cexso::Info cexso::kInfo[] {
	{ "CSAW", "CSAW", "notch width", "wave shape" }, { "Morph", "Morph", "tri \xe2\x80\xba saw \xe2\x80\xba square", "filter / drive" }, { "Saw / Square", "Saw/Sq", "pulse width", "saw \xe2\x80\xba square" }, { "Sine / Tri", "Sine/Tri", "wavefolding", "sine \xe2\x80\xba triangle" },
	{ "Buzz", "Buzz", "harmonics", "detune" }, { "Square Sub", "Sq Sub", "pulse width", "sub octave" }, { "Saw Sub", "Saw Sub", "saw shape", "sub octave" }, { "Square Sync", "Sq Sync", "slave ratio", "master \xe2\x80\xba slave" },
	{ "Saw Sync", "Saw Sync", "slave ratio", "master \xe2\x80\xba slave" }, { "Triple Saw", "3 Saw", "osc 2 interval", "osc 3 interval" }, { "Triple Square", "3 Square", "osc 2 interval", "osc 3 interval" }, { "Triple Tri", "3 Tri", "osc 2 interval", "osc 3 interval" },
	{ "Triple Sine", "3 Sine", "osc 2 interval", "osc 3 interval" }, { "Triple Ring", "3 Ring", "osc 2 freq", "osc 3 freq" }, { "Saw Swarm", "Swarm", "detune", "high-pass" }, { "Saw Comb", "Comb", "comb delay", "feedback" },
	{ "Toy", "Toy", "decimation", "bit pattern" }, { "Filter LP", "LP", "cutoff", "resonance" }, { "Filter Peak", "Peak", "cutoff", "resonance" }, { "Filter BP", "BP", "cutoff", "resonance" },
	{ "Filter HP", "HP", "cutoff", "resonance" }, { "VOSIM", "VOSIM", "formant 1", "formant 2" }, { "Vowel", "Vowel", "vowel", "voice type" }, { "Vowel FOF", "FOF", "vowel", "voice type" },
	{ "Harmonics", "Harmonics", "spectral centre", "harmonics" }, { "FM", "FM", "mod index", "ratio" }, { "Feedback FM", "Fdbk FM", "mod index", "ratio" }, { "Chaotic FM", "Chaos FM", "mod index", "ratio" },
	{ "Plucked", "Plucked", "damping", "pluck position" }, { "Bowed", "Bowed", "friction", "bow position" }, { "Blown", "Blown", "breath noise", "tone" }, { "Fluted", "Fluted", "breath pressure", "tone" },
	{ "Bell", "Bell", "damping", "inharmonicity" }, { "Drum", "Drum", "damping", "brightness" }, { "Kick", "Kick", "decay", "tone" }, { "Cymbal", "Cymbal", "metal / noise", "filter" },
	{ "Snare", "Snare", "tone / noise", "decay" }, { "Wavetables", "Tables", "position", "bank" }, { "Wave Map", "Map", "X", "Y" }, { "Wave Line", "Line", "position", "smoothing" },
	{ "Paraphonic", "Paraphon", "position", "chord" }, { "Filtered Noise", "Filt Noise", "filter freq", "resonance" }, { "Twin Peaks", "Twin Peaks", "peak 1 freq", "peak 2 freq" }, { "Clocked Noise", "Clocked", "clock rate", "pattern" },
	{ "Granular", "Granular", "density", "freq spread" }, { "Particles", "Particles", "density", "freq spread" }, { "Digital Mod", "Dig Mod", "data rate", "data pattern" }, { "Question Mark", "?", "?", "?" } };
const char* const cexso::kScaleName[] { "Off", "Semitones", "Ionian", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Aeolian", "Locrian", "Blues major", "Blues minor", "Pent. major", "Pent. minor", "Folk", "Japanese", "Gamelan", "Gypsy", "Arabian", "Flamenco", "Whole tone", "Pythagorean", "1/4 Eb", "1/4 E", "1/4 Ea", "Bhairav", "Gunakri", "Marwa", "Shree", "Purvi", "Bilawal", "Yaman", "Kafi", "Bhimpalasree", "Darbari", "Rageshree", "Khamaj", "Mimal", "Parameshwari", "Rangeshwari", "Gangeshwari", "Kameshwari", "Pa. Kafi", "Natbhairav", "M. Kauns", "Bairagi", "B. Todi", "Chandradeep", "Kaushik Todi", "Jogeshwari" };

namespace {
constexpr const char* kIds[] { "model", "timbre", "color", "drift", "scale", "root", "octave", "chord", "type", "size", "detune", "width", "attack", "decay", "sustain", "release", "mode", "rate", "bits", "velo", "level", "voices", "transp", "fine", "glide", "bend" };
const juce::StringArray kDests { "Model", "Timbre", "Color", "Pitch", "Decay", "Rate", "Bits", "Detune", "Width", "Level" };
}

juce::AudioProcessorValueTreeState::ParameterLayout ShapeOscProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }; juce::StringArray models, scales, chords; for (const auto& i : cexso::kInfo) models.add(S::fromUTF8(i.name)); for (const auto* s : cexso::kScaleName) scales.add(s); for (const auto& c : cexso::kChord) chords.add(c.name);
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number), cents = FA().withLabel("ct").withStringFromValueFunction([](float v, int) { return S(v, 1) + " ct"; }).withValueFromStringFunction(number);
	const auto hz = FA().withStringFromValueFunction([](float v, int) { return v > 47900 ? S("full") : v < 999.5f ? S(juce::roundToInt(v)) + " Hz" : S(v / 1000, 2) + " kHz"; }).withValueFromStringFunction([](const S& s) { return s.trim().startsWithIgnoreCase("f") ? 48000.0f : number(s) * (s.containsIgnoreCase("k") ? 1000.0f : 1.0f); });
	const auto drift = FA().withStringFromValueFunction([](float v, int) { return v < .05f ? S("off") : S(v, 1); }).withValueFromStringFunction(number);
	const auto st = [](const char* before, const char* t, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + t; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("timbre", "Timbre", u, .4f, pct()); p.f("color", "Color", u, .35f, pct()); p.c("model", "Model", models, 1); p.f("drift", "Drift", { 0, 15 }, 0, drift); p.f("attack", "Attack", expo(1, 5000), 9, time()); p.f("decay", "Decay", expo((float) cexso::kDecayLow, (float) cexso::kDecayHigh), 370, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 344, time());
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.c("scale", "Scale", scales, 0); p.c("root", "Root", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0); p.i("octave", "Octave", -20, 20, 0, st("", " ct", true));
	p.f("rate", "Rate", expo((float) cexso::kRateLow, (float) cexso::kRateHigh), 48000, hz); p.i("bits", "Bits", 2, 16, 16, st("", " bit", false)); p.f("velo", "Velo", u, .5f, pct()); p.f("level", "Level", { -48, 6 }, -6, db); p.c("mode", "Mode", { "ADSR", "Strike", "Drone" }, 0); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false));
	p.b("chord", "Chord"); p.c("type", "Chord Type", chords, 4); p.c("size", "Chord Notes", { "2", "3", "4" }, 1); p.f("detune", "Detune", { 0, (float) cexso::kDetune }, 8, cents); p.f("width", "Width", u, .6f, pct());
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.more = { { cexmod::kA1, cexso::dTimbre, .15 }, { cexmod::kA1 + 2, cexso::dColor, .15 } }; add(l, kDests, { cexmod::kEnv, cexso::dTimbre, .2 }, s); return l;
}

ShapeOscProcessor::ShapeOscProcessor() : Instrument("ShapeOsc", layout()) { for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); }
cexso::Settings ShapeOscProcessor::settings() const
{
	int i = 0; auto v = [&] { return (double) src[(size_t) i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); };
	cexso::Settings s; s.model = k(); s.timbre = v(); s.color = v(); s.drift = v(); s.scale = k(); s.root = k(); s.octave = v(); const bool chord = v() > .5; s.type = k(); s.size = k() + 2; if (! chord) s.size = 1; s.detune = v(); s.width = v(); s.attack = v(); s.decay = v(); s.sustain = v(); s.release = v(); s.mode = k(); s.rate = v(); s.bits = v(); s.velo = v(); s.level = v(); s.voices = 1 << k(); s.transp = v(); s.fine = v(); s.glide = v(); s.bend = v(); mods.read(s.mod); return s;
}
void ShapeOscProcessor::prepareToPlay(double r, int) { synth->prepare(r); restart(); }
juce::AudioProcessorEditor* ShapeOscProcessor::createEditor() { return new ShapeOscEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ShapeOscProcessor(); }
