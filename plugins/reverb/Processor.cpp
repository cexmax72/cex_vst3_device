#include "Processor.h"
#include "Editor.h"

namespace {
const juce::StringArray kDivs { "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2" };
constexpr const char* kIds[] { "time", "diffusion", "damping", "lowcut", "input", "modrate", "drywet", "level", "freeze", "duck", "tailmix", "width", "model", "size", "predelay", "sync", "pitch", "modamt", "tone", "prediv" };
}

juce::AudioProcessorValueTreeState::ParameterLayout ReverbProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using S = juce::String; using R = juce::NormalisableRange<float>;
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	const auto bip = FA().withStringFromValueFunction([](float v, int) { return (v > .005f ? "+" : "") + S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	auto unit = [](const char* u) { return FA().withLabel(u).withStringFromValueFunction([u](float v, int) { const S n(v, 1); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + " " + u; }); };
	const auto ms = FA().withLabel("ms").withStringFromValueFunction([](float v, int) { return v < 10 ? S(v, 1) + " ms" : S(juce::roundToInt(v)) + " ms"; })
		.withValueFromStringFunction([](const S& s) { return s.getFloatValue() * (s.trim().endsWithIgnoreCase("s") && ! s.trim().endsWithIgnoreCase("ms") ? 1000.0f : 1.0f); });
	const auto hz = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return S(v, 2) + " Hz"; });
	auto f = [&](const char* id, const char* name, R r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto c = [&](const char* id, const char* name, const juce::StringArray& o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, o, def)); };
	auto b = [&](const char* id, const char* name) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, false)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("time", "Time", { 0, 1.25f }, .55f, pct); f("diffusion", "Diffusion", { 0, 1 }, .62f, pct); f("damping", "Damping", { 0, 1 }, .4f, pct); f("lowcut", "Low Cut", { 0, 1 }, .15f, pct);
	f("input", "Input", { -24, 12 }, 0, unit("dB")); f("modrate", "Mod Rate", R(.05f, 5, 0, .5f), .5f, hz); f("drywet", "Dry/Wet", { 0, 1 }, .35f, pct); f("level", "Level", { -24, 6 }, 0, unit("dB"));
	b("freeze", "Freeze"); c("freezemode", "Freeze Mode", { "Latch", "Momentary" }, 0); f("duck", "Duck", { 0, 1 }, 0, pct); f("tailmix", "Tail Mix", { 0, 1 }, 1, pct); f("width", "Width", { 0, 2 }, 1, pct);
	c("model", "Model", { "Classic", "Space" }, 0); f("size", "Size", { 0, 1 }, .7f, pct); f("predelay", "Pre-Delay", R(0, 500, 0, .5f), 0, ms); b("sync", "Sync"); c("prediv", "Pre Div", kDivs, 2);
	f("pitch", "Pitch", { -12, 12, .1f }, 0, unit("st")); f("modamt", "Mod Amt", { 0, 1 }, .25f, pct); f("tone", "Tone", { -1, 1 }, 0, bip);
	return l;
}

ReverbProcessor::ReverbProcessor()
	: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Reverb", layout()), snapshots(apvts, { "freeze" })
{
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
	engine.seed((juce::uint32) juce::Random::getSystemRandom().nextInt() | 1u);
}

bool ReverbProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto st = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet();
	return l.getMainOutputChannelSet() == st && (in == st || in == juce::AudioChannelSet::mono());
}

cexreverb::Settings ReverbProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); };
	cexreverb::Settings s;
	s.time = v(0); s.diffusion = v(1); s.damping = v(2); s.lowcut = v(3); s.input = v(4); s.rate = v(5); s.mix = v(6); s.level = v(7); s.freeze = v(8) > .5; s.duck = v(9); s.tailMix = v(10); s.width = v(11);
	s.model = v(12) > .5 ? cexreverb::Space : cexreverb::Classic; s.size = v(13); s.pitch = v(16); s.modAmt = v(17); s.tone = v(18);
	s.preMs = v(15) > .5 ? cexreverb::kBeats[juce::jlimit(0, 10, juce::roundToInt(v(19)))] * 60000.0 / juce::jmax(10.0, bpm.load(std::memory_order_relaxed)) : v(14);
	return s;
}

double ReverbProcessor::getTailLengthSeconds() const
{
	const auto s = settings(); double t = 0; for (const double f : { 50.0, 200.0, 1000.0, 5000.0 }) t = juce::jmax(t, cexreverb::fallTime(s, f, rate()));
	return std::isfinite(t) ? t * 1.5 + s.preMs / 1000 + .1 : std::numeric_limits<double>::infinity();
}

void ReverbProcessor::prepareToPlay(double r, int)
{
	sr = r; engine.prepare(r); tapStep = juce::jmax(1, juce::roundToInt(r / 48000)); tapCount = 0; tapSum = 0; tapPos = 0;
	for (auto& v : tap) v.store(0.0f, std::memory_order_relaxed);
	for (auto& m : meter) m = 0.0f;
}

void ReverbProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd;
	midi.clear();
	const int n = buf.getNumSamples();
	if (n == 0 || buf.getNumChannels() < 2) return;
	if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) if (const auto b = p->getBpm(); b.hasValue() && *b > 0) bpm.store(*b, std::memory_order_relaxed);
	engine.set(settings());
	float *L = buf.getWritePointer(0), *R = buf.getWritePointer(1); const bool mono = getMainBusNumInputChannels() < 2;
	float pk[3] {}; auto tp = tapPos.load(std::memory_order_relaxed); const int step = tapStep.load(std::memory_order_relaxed);
	for (int i = 0; i < n; ++i) {
		double l = L[i], r = mono ? l : (double) R[i]; pk[0] = juce::jmax(pk[0], (float) std::abs(l), (float) std::abs(r));
		engine.tick(l, r); L[i] = (float) l; R[i] = (float) r;
		pk[1] = juce::jmax(pk[1], (float) std::abs(engine.tail[0]), (float) std::abs(engine.tail[1])); pk[2] = juce::jmax(pk[2], std::abs(L[i]), std::abs(R[i]));
		tapSum += (engine.tail[0] + engine.tail[1]) * .5; if (++tapCount >= step) { tap[(size_t) (tp & (tapSize - 1))].store((float) (tapSum / step), std::memory_order_relaxed); ++tp; tapCount = 0; tapSum = 0; }
	}
	tapPos.store(tp, std::memory_order_release);
	for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);
	const float fall = std::exp(-(float) n / (float) (.3 * sr.load())); for (size_t i = 0; i < 3; ++i) meter[i].store(juce::jmax(pk[i], meter[i].load() * fall));
}

void ReverbProcessor::copyTap(juce::int64 end, float* d, int n) const
{
	for (int i = 0; i < n; ++i) { const auto k = end - n + i; d[i] = k < 0 ? 0.0f : tap[(size_t) (k & (tapSize - 1))].load(std::memory_order_relaxed); }
}

void ReverbProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr);
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void ReverbProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
}

juce::AudioProcessorEditor* ReverbProcessor::createEditor() { return new ReverbEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverbProcessor(); }
