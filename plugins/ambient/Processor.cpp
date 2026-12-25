#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "grains", "bank", "wave", "size", "density", "spray", "detune", "tone", "glide", "attack", "release", "freeze", "strings", "modal", "decay", "bright", "position", "soft", "body", "bodysize", "spread", "rhythm", "notes", "step", "drift", "tune", "drumdecay",
	"hits1", "hits2", "hits3", "hits4", "steps1", "steps2", "steps3", "steps4", "left", "right", "sync", "feedback", "cross", "damp", "mix", "glevel", "slevel", "rlevel", "width", "level", "transp", "fine", "bend", "voices", "chg", "chs", "chr" };
const juce::StringArray kDests { "Wave", "Size", "Density", "Tone", "Pitch", "Bright", "Position", "Soft", "Drums", "Delay" };
}

juce::AudioProcessorValueTreeState::ParameterLayout AmbientProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }; const auto skewed = [](float a, float b, float e) { return Range(a, b, 0, 1 / e); }; const auto unit = [](const char* t, int d) { const S q(t); return FA().withStringFromValueFunction([q, d](float v, int) { return (d ? S(v, d) : S(juce::roundToInt(v))) + q; }).withValueFromStringFunction(number); };
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return v < -59.95f ? S("off") : signedText(v, 1) + " dB"; }).withValueFromStringFunction([](const S& s) { return s.trim().startsWithIgnoreCase("off") ? -60.0f : number(s); }), times = FA().withStringFromValueFunction([](float v, int) { return "x" + S(v, 2); }).withValueFromStringFunction(number), hz = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return v < 999.5f ? S(juce::roundToInt(v)) + " Hz" : S(v / 1000, 2) + " kHz"; }).withValueFromStringFunction([](const S& s) { return number(s) * (s.containsIgnoreCase("k") ? 1000.0f : 1.0f); });
	const auto st = [](const char* before, const char* t, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + t; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	const auto ch = IA().withStringFromValueFunction([](int v, int) { return v ? S(v) : S("all"); }).withValueFromStringFunction([](const S& s) { return juce::roundToInt(number(s)); }); const auto level = [&](const char* id, const char* n, float d) { p.f(id, n, skewed(-60, 6, 1), d, db); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("wave", "Wave", u, .35f, pct()); p.f("size", "Size", skewed(50, 8000, 2.5f), 1800, time()); p.f("density", "Density", skewed(1, 40, 2), 12, unit(" /s", 1)); p.f("spray", "Spray", u, .3f, pct()); p.f("glide", "Glide", skewed(0, 4000, 3), 150, time()); p.f("attack", "Attack", skewed(5, 10000, 3), 600, time()); p.f("release", "Release", skewed(20, 20000, 3), 4000, time()); level("glevel", "Grains Level", -6);
	p.f("decay", "String Decay", skewed(100, 30000, 3), 6000, time()); p.f("bright", "Bright", u, .45f, pct()); p.f("position", "Position", { .02f, .5f }, .22f, pct()); p.f("soft", "Soft", u, .6f, pct()); p.f("body", "Body", u, .5f, pct()); p.f("bodysize", "Body Size", expo(.5f, 2), 1, times); p.f("spread", "Spread", u, .4f, pct()); level("slevel", "Strings Level", -8);
	p.c("step", "Step", cexam::stepNames, 3); p.f("drift", "Drift", u, .25f, pct()); p.i("tune", "Drums Tune", -24, 24, 0, st("", " st", true)); p.f("drumdecay", "Drums Decay", u, .4f, pct()); level("rlevel", "Rhythm Level", -10); p.b("rhythm", "Rhythm", true); p.c("notes", "Rhythm Mode", { "Euclid", "Notes" }, 0);
	{ static constexpr int k[] { 5, 7, 9, 3 }, n[] { 16, 12, 14, 10 }; int i = 0; for (const char* d : { "Low", "Mid", "Tick", "Air" }) { p.i("hits" + S(i + 1), S(d) + " Hits", 0, 16, k[i]); p.i("steps" + S(i + 1), S(d) + " Steps", 2, 16, n[i]); ++i; } }
	p.c("left", "Delay Left", cexam::timeNames, 6); p.c("right", "Delay Right", cexam::timeNames, 7); p.f("feedback", "Feedback", u, .55f, pct()); p.f("cross", "Cross", u, .7f, pct()); p.f("damp", "Damp", u, .4f, pct()); p.f("mix", "Delay Mix", u, .3f, pct()); p.f("width", "Width", { 0, 1.5f }, 1, pct()); level("level", "Level", 0); p.b("sync", "Delay Sync", true);
	p.b("grains", "Grains", true); p.b("strings", "Strings", true); p.b("freeze", "Freeze"); p.c("modal", "Strings Mode", { "Pluck", "Modal" }, 0); p.c("bank", "Wave Bank", { "Glass", "Choir", "Organ", "Soft", "Air" }, 0); p.f("tone", "Tone", skewed(100, 18000, 4), 2400, hz); p.f("detune", "Detune", skewed(0, 100, 2), 7, unit(" ct", 0));
	p.c("voices", "Voices", { "2", "4", "6", "8" }, 3); p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.i("chg", "Grains Channel", 0, 16, 0, ch); p.i("chs", "Strings Channel", 0, 16, 0, ch); p.i("chr", "Rhythm Channel", 0, 16, 0, ch);
	// Evolve del device: movimenti lenti su Wave, Tone, Bright, Soft e sull'altezza delle percussioni
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.rate[0] = .08f; s.attack = 20; s.decay = 1200; s.more = { { cexmod::kA1 + 1, cexam::dTone, .04 }, { cexmod::kA1 + 2, cexam::dBright, .08 }, { cexmod::kA1 + 3, cexam::dSoft, -.06 }, { cexmod::kA1, cexam::dDrums, .02 } }; add(l, kDests, { cexmod::kA1, cexam::dWave, .09 }, s); return l;
}

AmbientProcessor::AmbientProcessor() : Instrument("Ambient", layout(), { "level", "chg", "chs", "chr" }) { for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); cexam::shared(); }
cexam::Settings AmbientProcessor::settings() const
{
	int i = 0; auto v = [&] { return (double) src[(size_t) i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); }; auto on = [&] { return v() > .5; };
	cexam::Settings s; s.grains = on(); s.bank = k(); s.wave = v(); s.size = v() * .001; s.density = v(); s.spray = v(); s.detune = v(); s.tone = v(); s.glide = v() * .001; s.attack = v() * .001; s.release = v() * .001; s.freeze = on(); s.strings = on(); s.modal = on(); s.decay = v() * .001; s.bright = v(); s.position = v(); s.soft = v(); s.body = v(); s.bodySize = v(); s.spread = v();
	s.rhythm = on(); s.notes = on(); s.step = cexam::stepRates[k()]; s.drift = v(); s.tune = v(); s.drumDecay = v(); for (auto& h : s.hits) h = k(); for (auto& h : s.steps) h = k(); s.left = cexam::timeBeats[k()]; s.right = cexam::timeBeats[k()]; s.sync = on(); s.feedback = v(); s.cross = v(); s.damp = v(); s.mix = v(); s.grainLevel = v(); s.stringLevel = v(); s.rhythmLevel = v(); s.width = v(); s.level = v();
	s.transp = v(); s.fine = v(); s.bend = v(); s.voices = 2 * k() + 2; for (auto& c : s.channel) c = k(); mods.read(s.mod); return s;
}
void AmbientProcessor::prepareToPlay(double r, int) { synth->prepare(r); restart(); }
juce::AudioProcessorEditor* AmbientProcessor::createEditor() { return new AmbientEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AmbientProcessor(); }
