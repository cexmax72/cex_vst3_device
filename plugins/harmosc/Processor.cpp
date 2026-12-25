#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "b1", "b2", "shape", "harm", "quality", "main", "perm", "bit", "sub", "orbit", "walk", "speed", "div", "sync", "auto", "seed", "copies", "detune", "width", "attack", "decay", "sustain", "release", "octave", "velo", "level", "voices", "transp", "fine", "glide", "bend" };
const juce::StringArray kDests { "Bump 1", "Bump 2", "Shape", "Main", "Perm", "1-bit", "Sub", "Width", "Pitch", "Level" };
constexpr double kAuto[] { 0, 0, 4, 2, 1, .5, .25 };                       // battiti fra due rimescolamenti
}

juce::AudioProcessorValueTreeState::ParameterLayout HarmOscProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 };
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number), cents = FA().withLabel("ct").withStringFromValueFunction([](float v, int) { return S(v, 1) + " ct"; }).withValueFromStringFunction(number);
	const auto st = [](const char* before, const char* t, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + t; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("b1", "Bump 1", u, .25f, pct()); p.f("b2", "Bump 2", u, .6f, pct()); p.f("shape", "Shape", { (float) cexho::kShapeMin, 1 }, -.6f, bip()); p.c("harm", "Harmonics", { "Odd", "All", "Octaves" }, 1); p.f("main", "Main", u, .4f, pct()); p.f("perm", "Perm", u, 1, pct()); p.f("bit", "1-bit", u, 0, pct()); p.f("sub", "Sub", u, 0, pct());
	p.c("quality", "Quality", { "Hi", "Mid", "Lo" }, 0); p.i("seed", "Shuffle", 0, cexho::kSeeds - 1, 0, st("", "", false)); p.c("auto", "Auto Shuffle", { "Off", "Note", "1/1", "1/2", "1/4", "1/8", "1/16" }, 1); p.f("orbit", "Orbit", u, .2f, pct()); p.f("walk", "Walk", u, 0, pct()); p.f("speed", "Speed", expo((float) cexho::kSlow, (float) cexho::kFast), .45f, hertz()); p.b("sync", "Sync"); p.c("div", "Speed Division", divNames, 2);
	p.f("attack", "Attack", expo(1, 5000), 9, time()); p.f("decay", "Decay", expo(5, 8000), 370, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 344, time()); p.f("level", "Level", { -48, 6 }, -6, db);
	p.c("copies", "Copies", { "1", "2" }, 0); p.f("detune", "Detune", { 0, (float) cexho::kDetune }, 12, cents); p.f("width", "Width", u, .6f, pct());
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.i("octave", "Octave", -20, 20, 0, st("", " ct", true)); p.f("velo", "Velo", u, .5f, pct()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2);
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.more = { { cexmod::kA1, cexho::dB1, .15 }, { cexmod::kA1 + 2, cexho::dShape, .1 } }; add(l, kDests, { cexmod::kEnv, cexho::dB2, .25 }, s); return l;
}

HarmOscProcessor::HarmOscProcessor() : Instrument("HarmOsc", layout()) { static_assert(std::size(kIds) <= 32); for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); }
cexho::Settings HarmOscProcessor::settings() const
{
	int i = 0; auto v = [&] { return (double) src[(size_t) i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); };
	cexho::Settings s; s.b1 = v(); s.b2 = v(); s.shape = v(); s.mode = k(); s.quality = k(); s.main = v(); s.perm = v(); s.bit = v(); s.sub = v(); s.orbit = v(); s.walk = v(); s.speed = v(); s.beats = divBeats[k()]; s.sync = k() != 0; { const int a = k(); s.onNote = a == 1; s.every = kAuto[a]; } s.seed = k(); s.copies = 1 + k(); s.detune = v(); s.width = v(); s.attack = v(); s.decay = v(); s.sustain = v(); s.release = v(); s.octave = v(); s.velo = v(); s.level = v(); s.voices = 1 << k(); s.transp = v(); s.fine = v(); s.glide = v(); s.bend = v(); mods.read(s.mod); return s;
}
void HarmOscProcessor::prepareToPlay(double r, int) { synth->prepare(r); restart(); }
juce::AudioProcessorEditor* HarmOscProcessor::createEditor() { return new HarmOscEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HarmOscProcessor(); }
