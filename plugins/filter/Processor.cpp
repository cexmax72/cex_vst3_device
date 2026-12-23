#include "Processor.h"
#include "Editor.h"

namespace {
const juce::StringArray kDivs { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/2T", "1/4T", "1/8T", "1/16T", "1/2D", "1/4D", "1/8D" };
constexpr const char* kIds[] { "cutoff", "res", "mode", "drive", "spread", "envcut", "drywet", "level", "rate", "div", "lfocut", "shape", "phase", "attack", "release", "envres", "sync" };
juce::NormalisableRange<float> logRange(float lo, float hi)
{
	return { lo, hi, [](float a, float b, float t) { return a * std::pow(b / a, t); }, [](float a, float b, float v) { return std::log(v / a) / std::log(b / a); }, [](float a, float b, float v) { return juce::jlimit(a, b, v); } };
}
}

juce::AudioProcessorValueTreeState::ParameterLayout FilterProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using S = juce::String;
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	const auto bip = FA().withStringFromValueFunction([](float v, int) { return (v > .005f ? "+" : "") + S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	auto unit = [](const char* u, int dec) { return FA().withLabel(u).withStringFromValueFunction([u, dec](float v, int) { const S n(dec ? S(v, dec) : S(juce::roundToInt(v))); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + " " + u; }); };
	const auto ms = FA().withLabel("ms").withStringFromValueFunction([](float v, int) { return v < 10 ? S(v, 1) + " ms" : v < 1000 ? S(juce::roundToInt(v)) + " ms" : S(v / 1000, 2) + " s"; })
		.withValueFromStringFunction([](const S& s) { return s.getFloatValue() * (s.trim().endsWithIgnoreCase("s") && ! s.trim().endsWithIgnoreCase("ms") ? 1000.0f : 1.0f); });
	const auto hz = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return v >= 9995 ? S(v / 1000, 1) + " kHz" : v >= 1000 ? S(v / 1000, 2) + " kHz" : v >= 100 ? S(juce::roundToInt(v)) + " Hz" : v >= 20 ? S(v, 1) + " Hz" : S(v, 2) + " Hz"; })
		.withValueFromStringFunction([](const S& s) { return s.getFloatValue() * (s.containsIgnoreCase("k") ? 1000.0f : 1.0f); });
	const auto deg = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v)) + juce::String::fromUTF8("\xc2\xb0"); });
	auto f = [&](const char* id, const char* name, juce::NormalisableRange<float> r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto c = [&](const char* id, const char* name, const juce::StringArray& o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, o, def)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("cutoff", "Cutoff", logRange(20, 20000), 1200, hz); f("res", "Res", { 0, 1 }, .3f, pct); c("mode", "Mode", { "BP2", "LP2", "LP4", "Moog" }, 2); f("drive", "Drive", { 0, 24 }, 0, unit("dB", 1));
	f("spread", "Spread", { -24, 24, 1 }, 0, unit("st", 0)); f("envcut", "Env > Cut", { -5, 5 }, 0, unit("oct", 1)); f("drywet", "Dry/Wet", { 0, 1 }, 1, pct); f("level", "Level", { -24, 6 }, 0, unit("dB", 1));
	f("rate", "Rate", logRange(.02f, 20), 1, hz); c("div", "Div", kDivs, 2); f("lfocut", "LFO > Cut", { -5, 5 }, 0, unit("oct", 1)); c("shape", "Shape", { "Sine", "Tri", "S&H" }, 0);
	f("phase", "Phase", { 0, 360, 1 }, 0, deg); f("attack", "Attack", logRange(.5f, 500), 5, ms); f("release", "Release", logRange(5, 3000), 150, ms); f("envres", "Env > Res", { -1, 1 }, 0, bip);
	l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("sync", 1), "Sync", false));
	return l;
}

FilterProcessor::FilterProcessor()
	: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Filter", layout()), snapshots(apvts, {})
{
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
	engine.seed((juce::uint32) juce::Random::getSystemRandom().nextInt());
}

bool FilterProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto st = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet();
	return l.getMainOutputChannelSet() == st && (in == st || in == juce::AudioChannelSet::mono());
}

cexfilter::Settings FilterProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); };
	cexfilter::Settings s;
	s.cutoff = v(0); s.res = v(1); s.mode = juce::roundToInt(v(2)); s.drive = v(3); s.spread = v(4); s.envCut = v(5); s.mix = v(6); s.level = v(7);
	s.rate = v(8); s.div = juce::jlimit(0, 12, juce::roundToInt(v(9))); s.lfoCut = v(10); s.shape = juce::roundToInt(v(11)); s.phase = v(12); s.attack = v(13); s.release = v(14); s.envRes = v(15); s.sync = v(16) > .5;
	return s;
}

void FilterProcessor::prepareToPlay(double rate, int)
{
	sr = rate; beat = 0; engine.prepare(rate); binLen = juce::jmax(1, (int) (rate * .01)); binCount = 0; histPos = 0;
	for (auto& b : hist) for (auto& v : b) v = 0.0f;
	for (auto& t : tap) for (auto& v : t) v = 0.0f;
	for (auto& m : meter) m = 0.0f;
}

void FilterProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd;
	midi.clear();
	const int n = buf.getNumSamples();
	if (n == 0 || buf.getNumChannels() < 2) return;
	engine.set(settings());
	// con Sync l'LFO segue la posizione nel brano; a DAW ferma resta fermo
	double inc = 0;
	if (auto* ph = getPlayHead())
		if (const auto p = ph->getPosition(); p.hasValue() && p->getIsPlaying())
			if (const auto q = p->getPpqPosition()) { beat = *q; inc = p->getBpm().orFallback(120.0) / 60.0 / sr.load(); }
	float *L = buf.getWritePointer(0), *R = buf.getWritePointer(1); const bool mono = getMainBusNumInputChannels() < 2;
	float pi = 0, po = 0; int tp = tapPos.load(std::memory_order_relaxed);
	for (int i = 0; i < n; ++i) {
		double l = L[i], r = mono ? l : (double) R[i]; pi = juce::jmax(pi, (float) std::abs(l), (float) std::abs(r));
		tap[0][(size_t) tp].store((float) (l + r) * .5f, std::memory_order_relaxed);
		engine.tick(l, r, beat); beat += inc; L[i] = (float) l; R[i] = (float) r; po = juce::jmax(po, std::abs(L[i]), std::abs(R[i]));
		tap[1][(size_t) tp].store((L[i] + R[i]) * .5f, std::memory_order_relaxed); tp = (tp + 1) % tapSize;
		if (++binCount >= binLen) {
			binCount = 0; const int w = (histPos.load(std::memory_order_relaxed) + 1) % numBins; auto& b = hist[(size_t) w];
			b[0].store((float) engine.now.env, std::memory_order_relaxed); b[1].store((float) engine.now.lfo[0], std::memory_order_relaxed); b[2].store((float) engine.now.lfo[1], std::memory_order_relaxed); histPos.store(w, std::memory_order_release);
		}
	}
	tapPos.store(tp, std::memory_order_release);
	for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);
	for (size_t c = 0; c < 2; ++c) nowCut[c].store((float) engine.now.cut[c], std::memory_order_relaxed);
	nowRes.store((float) engine.now.res, std::memory_order_relaxed);
	const float fall = std::exp(-(float) n / (float) (.3 * sr.load())); meter[0].store(juce::jmax(pi, meter[0].load() * fall)); meter[1].store(juce::jmax(po, meter[1].load() * fall));
}

FilterProcessor::Bin FilterProcessor::history(int ago) const
{
	const auto& q = hist[(size_t) ((histPos.load(std::memory_order_acquire) - ago + 2 * numBins) % numBins)];
	return { q[0].load(std::memory_order_relaxed), { q[1].load(std::memory_order_relaxed), q[2].load(std::memory_order_relaxed) } };
}
void FilterProcessor::copyTap(int which, float* d, int n) const
{
	const int e = tapPos.load(std::memory_order_acquire);
	for (int i = 0; i < n; ++i) d[i] = tap[(size_t) which][(size_t) ((e - n + i + tapSize) % tapSize)].load(std::memory_order_relaxed);
}

void FilterProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr);
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void FilterProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
}

juce::AudioProcessorEditor* FilterProcessor::createEditor() { return new FilterEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FilterProcessor(); }
