#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "points", "astep", "dstep", "spread", "alaw", "line", "curve", "step", "dlaw", "mirror", "low", "saw", "sawsync", "sub", "order", "attack", "decay", "sustain", "release", "voices", "transp", "fine", "glide", "bend", "velo", "level", "renew" };
const juce::StringArray kDests { "Amp Step", "Dur Step", "Spread", "Mirror", "Line", "Curve", "Step", "Saw", "Pitch", "Level" }, kLaw { "Uniform", "Cauchy", "Logistic", "Hyperbolic", "Arcsine", "Exponential", "Poisson" };
}

juce::AudioProcessorValueTreeState::ParameterLayout GendyProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }; auto same = kLaw; same.insert(0, "Same as height");
	const auto semi = FA().withLabel("st").withStringFromValueFunction([](float v, int) { return S(v, 1) + " st"; }).withValueFromStringFunction(number), db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number);
	const auto st = [](const char* before, const char* unit, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + unit; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.i("points", "Points", 2, cexgendy::N, 12); p.f("astep", "Amp Step", u, .15f, pct()); p.f("dstep", "Dur Step", u, .1f, pct()); p.f("spread", "Spread", { 0, (float) cexgendy::kSpreadSpan }, 2, semi); p.c("alaw", "Height Law", kLaw, 1); p.f("line", "Line", u, 1, pct()); p.f("curve", "Curve", u, 0, pct()); p.f("step", "Step", u, 0, pct());
	p.c("dlaw", "Time Law", same, 0); p.f("mirror", "Mirror", { (float) cexgendy::kMirrorLow, 1 }, 1, pct()); p.b("low", "Low 3 Hz"); p.f("saw", "Saw", u, 0, pct()); p.b("sawsync", "Restart Saw", true); p.f("sub", "Sub", u, 0, pct()); p.c("order", "Order", { "1st", "2nd" }, 1); p.b("renew", "New Polygon");
	p.f("attack", "Attack", expo(1, 5000), 2, time()); p.f("decay", "Decay", expo(5, 8000), 300, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 400, time()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2);
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.f("velo", "Velo", u, .5f, pct()); p.f("level", "Level", { -48, 6 }, -6, db);
	Start s; s.attack = 2; s.decay = 300; s.lfo = .3f; s.lfoDiv = 10; add(l, kDests, {}, s); return l;      // come il device: nessuna modulazione collegata
}

GendyProcessor::GendyProcessor() : Instrument("Gendy", layout(), { "renew" }) { for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); }
cexgendy::Settings GendyProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cexgendy::Settings s; s.points = k(0); s.astep = v(1); s.dstep = v(2); s.spread = v(3); s.alaw = k(4); s.line = v(5); s.curve = v(6); s.step = v(7); s.dlaw = k(8); s.mirror = v(9); s.low = v(10) > .5; s.saw = v(11); s.sawsync = v(12) > .5; s.sub = v(13); s.second = k(14) == 1; s.renew = asked.load(std::memory_order_relaxed);
	s.attack = v(15); s.decay = v(16); s.sustain = v(17); s.release = v(18); s.voices = 1 << k(19); s.transp = k(20); s.fine = k(21); s.glide = v(22); s.bend = k(23); s.velo = v(24); s.level = v(25); mods.read(s.mod); return s;
}
void GendyProcessor::take() { const bool up = src[26]->load(std::memory_order_relaxed) > .5f; if (up && ! wasUp) ++asked; wasUp = up; }      // il parametro New Polygon agisce quando si alza
void GendyProcessor::prepareToPlay(double r, int) { synth->prepare(r); restart(); }

juce::AudioProcessorEditor* GendyProcessor::createEditor() { return new GendyEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GendyProcessor(); }
