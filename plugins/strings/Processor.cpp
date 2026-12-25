#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

const cexstr::Info cexstr::kInfo[] {
	{ "Modal resonator", "Modal", "material", "exciter", "strike" }, { "Sympathetic strings", "Sympa", "tuning", "exciter", "pluck" }, { "Inharmonic string", "Inharm", "dispersion", "exciter", "pluck" },
	{ "FM voice", "FM", "FM ratio", "FM index", "feedback" }, { "Chords", "Chords", "chord", "exciter", "pluck" }, { "String + reverb", "Verb", "dispersion", "reverb", "stereo" } };
const char* const cexstr::kSynths[] { "Formant", "Chorus", "Reverb", "Formant 2", "Ensemble", "Reverb 2" };
juce::String cexstr::timeText(double t, int e, bool synth) { const double v = synth || e == pluck ? burstOf(t) : e == mallet ? contactOf(t) : attackOf(t); return v < 10 ? S(v, 1) + " ms" : v < 1000 ? S(juce::roundToInt(v)) + " ms" : S(v / 1000, 2) + " s"; }

namespace {
constexpr const char* kIds[] { "structure", "brightness", "damping", "position", "transp", "fine", "velo", "width", "model", "synth", "voices", "noise", "bend", "level", "glide", "exciter", "exctone", "exctime", "bodytype", "body", "strum" };
const juce::StringArray kDests { "Structure", "Brightness", "Damping", "Position", "Tone", "Time", "Noise", "Body", "Pitch", "Level" };
}

juce::AudioProcessorValueTreeState::ParameterLayout StringsProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }; juce::StringArray models; for (const auto& i : cexstr::kInfo) models.add(i.name); const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number);
	const auto st = [](const char* before, const char* t, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + t; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("structure", "Structure", u, .35f, pct()); p.f("brightness", "Brightness", u, .5f, pct()); p.f("damping", "Damping", u, .6f, pct()); p.f("position", "Position", u, .25f, pct()); p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("velo", "Velo", u, .5f, pct()); p.f("width", "Width", u, .7f, pct());
	p.c("model", "Model", models, 1); p.c("synth", "Synth", { "Off", "On" }, 0); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2); p.f("noise", "Noise", u, 0, pct()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.f("level", "Level", { -48, 6 }, -6, db); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time());
	p.c("exciter", "Exciter", { "Pluck", "Mallet", "Bow", "Blow" }, 0); p.f("exctone", "Exc Tone", u, .5f, pct()); p.f("exctime", "Exc Time", u, .5f, pct()); p.c("bodytype", "Body Type", { "Off", "Guitar", "Violin", "Box" }, 0); p.f("body", "Body", u, .5f, pct()); p.i("strum", "Strum", -120, 120, 0, st("", " ms", true));
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.more = { { cexmod::kA1 + 2, cexstr::dPosition, .15 }, { cexmod::kVel, cexstr::dBrightness, .2 } }; add(l, kDests, { cexmod::kA1, cexstr::dBrightness, .12 }, s); return l;
}

StringsProcessor::StringsProcessor() : Instrument("Strings", layout()) { for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); }
cexstr::Settings StringsProcessor::settings() const
{
	int i = 0; auto v = [&] { return (double) src[(size_t) i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); };
	cexstr::Settings s; s.structure = v(); s.brightness = v(); s.damping = v(); s.position = v(); s.transp = v(); s.fine = v(); s.velo = v(); s.width = v(); s.model = k(); s.synth = k() == 1; s.voices = 1 << k(); s.noise = v(); s.bend = v(); s.level = v(); s.glide = v(); s.exciter = k(); s.tone = v(); s.time = v(); s.body = k(); s.amount = v(); s.strum = v(); mods.read(s.mod); return s;
}
void StringsProcessor::prepareToPlay(double r, int) { synth->prepare(r); restart(); }
juce::AudioProcessorEditor* StringsProcessor::createEditor() { return new StringsEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StringsProcessor(); }
