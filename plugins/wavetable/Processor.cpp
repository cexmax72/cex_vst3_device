#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "bank", "x", "y", "smooth", "wave", "square", "bit", "path", "orbit", "speed", "div", "sync", "snap", "copies", "detune", "width", "offset", "attack", "decay", "sustain", "release", "octave", "velo", "level", "voices", "transp", "fine", "glide", "bend" };
const juce::StringArray kDests { "X", "Y", "Smooth", "Orbit", "Speed", "Offset", "Square", "1-bit", "Pitch", "Level" };
}

juce::AudioProcessorValueTreeState::ParameterLayout WavetableProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 };
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number), cents = FA().withLabel("ct").withStringFromValueFunction([](float v, int) { return S(v, 1) + " ct"; }).withValueFromStringFunction(number);
	const auto st = [](const char* before, const char* t, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + t; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("x", "X", u, .35f, pct()); p.f("y", "Y", u, .6f, pct()); p.f("smooth", "Smooth", { -1, 1 }, 0, bip()); p.c("bank", "Bank", { "Harmonic", "PWM", "Map" }, 0); p.f("wave", "Wave", u, 1, pct()); p.f("square", "Square", u, 0, pct()); p.f("bit", "1-bit", u, 0, pct()); p.f("orbit", "Orbit", u, .28f, pct());
	p.c("path", "Path", { "Circle", "Line", "Square", "Eight", "Walk" }, 0); p.b("snap", "Snap"); p.f("speed", "Speed", expo((float) cexwt::kSlow, (float) cexwt::kFast), .15f, hertz()); p.b("sync", "Sync"); p.c("div", "Speed Division", divNames, 2);
	p.f("attack", "Attack", expo(1, 5000), 9, time()); p.f("decay", "Decay", expo(5, 8000), 370, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 344, time()); p.f("level", "Level", { -48, 6 }, -6, db);
	p.c("copies", "Copies", { "1", "2" }, 1); p.f("detune", "Detune", { 0, (float) cexwt::kDetune }, 8, cents); p.f("width", "Width", u, .7f, pct()); p.f("offset", "Offset", u, .15f, pct());
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.i("octave", "Octave", -20, 20, 0, st("", " ct", true)); p.f("velo", "Velo", u, .5f, pct()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2);
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.more = { { cexmod::kA1, cexwt::dX, .15 }, { cexmod::kA1 + 2, cexwt::dSmooth, .1 } }; add(l, kDests, { cexmod::kEnv, cexwt::dY, .2 }, s); return l;
}

WavetableProcessor::WavetableProcessor() : Instrument("Wavetable", layout()) { static_assert(std::size(kIds) <= 30); for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); }
cexwt::Settings WavetableProcessor::settings() const
{
	int i = 0; auto v = [&] { return (double) src[(size_t) i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); };
	cexwt::Settings s; s.bank = k(); s.x = v(); s.y = v(); s.smooth = v(); s.wave = v(); s.square = v(); s.bit = v(); s.path = k(); s.orbit = v(); s.speed = v(); s.beats = divBeats[k()]; s.sync = k() != 0; s.snap = k() != 0; s.copies = 1 + k(); s.detune = v(); s.width = v(); s.offset = v(); s.attack = v(); s.decay = v(); s.sustain = v(); s.release = v(); s.octave = v(); s.velo = v(); s.level = v(); s.voices = 1 << k(); s.transp = v(); s.fine = v(); s.glide = v(); s.bend = v(); mods.read(s.mod); return s;
}
void WavetableProcessor::prepareToPlay(double r, int) { synth->prepare(r); restart(); }
juce::AudioProcessorEditor* WavetableProcessor::createEditor() { return new WavetableEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WavetableProcessor(); }
