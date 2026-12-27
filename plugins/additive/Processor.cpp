#include "Processor.h"
#include "Editor.h"
#include "../../dsp/additive/Analysis.h"
using namespace cex::modp;
using cexadd::N;

namespace {
constexpr const char* kIds[] { "morph", "tilt", "oddeven", "stretch", "partials", "damp", "width", "drift", "octave", "attack", "decay", "sustain", "release", "voices", "transp", "fine", "glide", "bend", "velo" };
const juce::StringArray kDests { "Morph", "Tilt", "Odd/Even", "Stretch", "Partials", "Damp", "Width", "Drift", "Pitch", "Level" };
}

juce::AudioProcessorValueTreeState::ParameterLayout AdditiveProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }, w { -1, 1 }; const auto cents = [](int d, bool sign) { return FA().withLabel("ct").withStringFromValueFunction([=](float v, int) { return (sign ? signedText(v, d) : S(v, d)) + " ct"; }).withValueFromStringFunction(number); };
	const auto sg = FA().withStringFromValueFunction([](float v, int) { return signedText(v, 2); }).withValueFromStringFunction(number), db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number);
	const auto oe = FA().withStringFromValueFunction([](float v, int) { const int k = juce::roundToInt(v * 100); return k == 0 ? S("all") : (k > 0 ? "even " : "odd ") + S(std::abs(k)) + "%"; }).withValueFromStringFunction([](const S& s) { return number(s) / (s.containsIgnoreCase("odd") ? -100.0f : 100.0f); });
	const auto st = [](const char* before, const char* unit, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + unit; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("morph", "Morph", u, 0, pct()); p.f("tilt", "Tilt", w, 0, bip()); p.f("oddeven", "Odd/Even", w, 0, oe); p.f("stretch", "Stretch", w, 0, sg); p.i("partials", "Partials", 1, N, N); p.f("damp", "Damp", u, 0, pct()); p.f("width", "Width", u, 0, pct()); p.f("level", "Level", { -48, 6 }, -6, db);
	p.f("drift", "Drift", { 0, 20 }, 0, cents(1, false)); p.f("octave", "Octave", { -20, 20 }, 0, cents(1, true)); p.c("edit", "Edit Spectrum", { "A", "B" }, 0);
	p.f("attack", "Attack", expo(1, 5000), 2, time()); p.f("decay", "Decay", expo(5, 8000), 300, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 400, time()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2);
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.f("velo", "Velo", u, .5f, pct());
	Start s; s.attack = 2; s.decay = 300; s.lfo = .3f; s.lfoDiv = 10; add(l, kDests, {}, s); return l;      // come il device: nessuna modulazione collegata
}

AdditiveProcessor::AdditiveProcessor() : Instrument("Additive", layout(), { "edit" })
{
	for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); shape(0, 0); shape(1, 1);
	snapshots.also = [this](juce::ValueTree& t) { write(t); }; snapshots.back = [this](const juce::ValueTree& t) { read(t); changed(); };      // gli snapshot riprendono anche i due spettri
}
cexadd::Settings AdditiveProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cexadd::Settings s; s.morph = v(0); s.tilt = v(1); s.odd = v(2); s.stretch = v(3); s.partials = k(4); s.damp = v(5); s.width = v(6); s.drift = v(7); s.octave = v(8); s.attack = v(9); s.decay = v(10); s.sustain = v(11); s.release = v(12); s.voices = 1 << k(13); s.transp = k(14); s.fine = k(15); s.glide = v(16); s.bend = k(17); s.velo = v(18); s.level = apvts.getRawParameterValue("level")->load(); mods.read(s.mod); return s;
}
void AdditiveProcessor::prepareToPlay(double r, int) { synth->spectra = spectra(); synth->prepare(r); restart(); }

// ---------------------------------------------------------------- gli spettri
void AdditiveProcessor::shape(int slot, int which)
{
	static constexpr float organ[] { 1, .8f, .6f, .7f, 0, .4f, 0, .5f, 0, .2f, 0, .3f, 0, 0, 0, .25f }, bell[] { 1, .6f, .15f, 0, .5f, 0, .3f, 0, .35f, 0, .1f, 0, .2f, 0, 0, 0, .12f, 0, .08f }; auto& q = juce::Random::getSystemRandom();
	for (int i = 0; i < N; ++i) { const float k = (float) (i + 1); float v = 0; switch (which) { case 0: v = 1 / k; break; case 1: v = i % 2 ? 0 : 1 / k; break; case 2: v = i % 2 ? 0 : 1 / (k * k); break; case 3: v = i < (int) std::size(organ) ? organ[i] : 0; break; case 4: v = i < (int) std::size(bell) ? bell[i] : 0; break; case 5: v = q.nextFloat() < .6f ? q.nextFloat() / std::sqrt(k) : 0; if (i == 0) v = juce::jmax(v, .5f); break; default: break; } setLevel(slot, i, v); }
	setRoot(slot, {}); changed();
}
void AdditiveProcessor::copy(int from) { for (int i = 0; i < N; ++i) setLevel(1 - from, i, level(from, i)); setRoot(1 - from, root(from)); changed(); }
juce::String AdditiveProcessor::load(const juce::File& f, int slot)
{
	juce::AudioFormatManager m; m.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(m.createReaderFor(f)); if (r == nullptr) return "This file cannot be read"; if (r->lengthInSamples < 256 || r->sampleRate <= 0) return "This sound is too short";
	const int n = (int) juce::jmin((double) r->lengthInSamples, std::ceil(20 * r->sampleRate)), c = juce::jlimit(1, 2, (int) r->numChannels); juce::AudioBuffer<float> b(c, n); if (! r->read(&b, 0, n, 0, true, true)) return "This file cannot be read"; std::vector<float> x((size_t) n); for (int k = 0; k < c; ++k) for (int i = 0; i < n; ++i) if (const float v = b.getSample(k, i); std::isfinite(v)) x[(size_t) i] += v;
	const auto a = cexadd::analyse(x, r->sampleRate); if (! a.ok) return "There is no sound in this file"; for (int i = 0; i < N; ++i) setLevel(slot, i, a.level[(size_t) i]);
	setRoot(slot, (a.note.clear < .8 ? "~" : "") + juce::MidiMessage::getMidiNoteName(juce::roundToInt(69 + 12 * std::log2(a.note.f / 440)), true, true, 3)); changed(); return {};
}

// ---------------------------------------------------------------- stato
void AdditiveProcessor::write(juce::ValueTree& t) const { for (int s = 0; s < 2; ++s) { juce::StringArray a; for (int i = 0; i < N; ++i) a.add(S(level(s, i), 6)); t.setProperty(s ? "spectrumB" : "spectrumA", a.joinIntoString(" "), nullptr); t.setProperty(s ? "rootB" : "rootA", root(s), nullptr); } }
void AdditiveProcessor::read(const juce::ValueTree& t) { for (int s = 0; s < 2; ++s) { const auto a = juce::StringArray::fromTokens(t.getProperty(s ? "spectrumB" : "spectrumA").toString(), " ", {}); if (a.size() < N) continue; for (int i = 0; i < N; ++i) { const float v = a[i].getFloatValue(); setLevel(s, i, std::isfinite(v) ? v : 0); } setRoot(s, t.getProperty(s ? "rootB" : "rootA").toString()); } }
void AdditiveProcessor::saveMore(juce::ValueTree& t) { juce::ValueTree c("SPECTRA"); write(c); t.appendChild(c, nullptr); }
void AdditiveProcessor::loadMore(const juce::ValueTree& t) { read(t.getChildWithName("SPECTRA")); }

juce::AudioProcessorEditor* AdditiveProcessor::createEditor() { return new AdditiveEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AdditiveProcessor(); }
