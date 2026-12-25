#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "shape", "slope", "smooth", "out", "shift", "detune", "width", "attack", "decay", "sustain", "release", "octave", "velo", "level", "voices", "transp", "fine", "glide", "bend" };
const juce::StringArray kDests { "Shape", "Slope", "Smooth", "Shift", "Detune", "Width", "Attack", "Decay", "Pitch", "Level" };
}

juce::AudioProcessorValueTreeState::ParameterLayout TideOscProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 };
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number), cents = FA().withLabel("ct").withStringFromValueFunction([](float v, int) { return S(v, 1) + " ct"; }).withValueFromStringFunction(number);
	const auto st = [](const char* before, const char* t, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + t; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("shape", "Shape", u, .5f, pct()); p.f("slope", "Slope", u, .35f, pct()); p.f("smooth", "Smooth", u, .6f, pct()); p.f("attack", "Attack", expo((float) cexto::kAttackLow, (float) cexto::kAttackHigh), 9, time()); p.f("decay", "Decay", expo((float) cexto::kDecayLow, (float) cexto::kDecayHigh), 370, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 344, time()); p.f("level", "Level", { -48, 6 }, -6, db);
	p.c("out", "Output", { "Off", "Chord", "Phase" }, 2); p.i("shift", "Shift", -10, 10, 4, st("", "", true)); p.f("detune", "Detune", { 0, (float) cexto::kDetune }, 6, cents); p.f("width", "Width", u, .6f, pct());
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.i("octave", "Octave", -20, 20, 0, st("", " ct", true)); p.f("velo", "Velo", u, .5f, pct()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2);
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.more = { { cexmod::kA1, cexto::dSlope, .15 }, { cexmod::kA1 + 2, cexto::dShape, .1 } }; add(l, kDests, { cexmod::kEnv, cexto::dSmooth, .2 }, s); return l;
}

TideOscProcessor::TideOscProcessor() : Instrument("TideOsc", layout()) { for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); }
cexto::Settings TideOscProcessor::settings() const
{
	int i = 0; auto v = [&] { return (double) src[(size_t) i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); };
	cexto::Settings s; s.shape = v(); s.slope = v(); s.smooth = v(); s.out = k(); s.shift = v(); s.detune = v(); s.width = v(); s.attack = v(); s.decay = v(); s.sustain = v(); s.release = v(); s.octave = v(); s.velo = v(); s.level = v(); s.voices = 1 << k(); s.transp = v(); s.fine = v(); s.glide = v(); s.bend = v(); mods.read(s.mod); return s;
}
void TideOscProcessor::prepareToPlay(double r, int) { synth->prepare(r); restart(); }
juce::AudioProcessorEditor* TideOscProcessor::createEditor() { return new TideOscEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TideOscProcessor(); }
