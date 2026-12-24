#include "Processor.h"
#include "Editor.h"

namespace {
constexpr const char* kIds[] { "algo", "timbre", "mode", "source", "freq", "fine", "carrier", "modulator", "swap", "drywet", "level", "rate", "radius", "space", "noise" };
}

juce::AudioProcessorValueTreeState::ParameterLayout CrossModProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using IA = juce::AudioParameterIntAttributes; using S = juce::String; using R = juce::NormalisableRange<float>;
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { const S n(v, 1); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + " dB"; });
	const auto hz = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return S(v, 2) + " Hz"; });
	const auto ct = IA().withLabel("ct").withStringFromValueFunction([](int v, int) { return (v > 0 ? "+" : "") + S(v) + " ct"; });
	// note come in Live: C3 = 60. Si puo' scrivere il nome o il numero
	const auto note = IA().withStringFromValueFunction([](int v, int) { return juce::MidiMessage::getMidiNoteName(v, true, true, 3); }).withValueFromStringFunction([](const S& t) {
		const auto s = t.trim().toUpperCase(); if (s.isEmpty() || ! juce::CharacterFunctions::isLetter(s[0])) return s.getIntValue();
		const int k = S("C D EF G A B").indexOfChar(s[0]); return k < 0 ? 45 : k + (s.containsChar('#') ? 1 : 0) + 12 * (s.retainCharacters("-0123456789").getIntValue() + 2); });
	auto f = [&](const char* id, const char* name, R r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto n = [&](const char* id, const char* name, int lo, int hi, int def, const IA& a) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, lo, hi, def, a)); };
	auto c = [&](const char* id, const char* name, const juce::StringArray& o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, o, def)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("algo", "Algo", { 0, 1 }, .25f, pct); f("timbre", "Timbre", { 0, 1 }, .5f, pct); c("mode", "Mode", { "X-Mod", "Shift", "Doppler", "Cheby", "Bits" }, 0); c("source", "Source", { "Side", "Sine", "Tri", "Saw" }, 3);
	n("freq", "Freq", 24, 96, 45, note); n("fine", "Fine", -50, 50, 0, ct); f("carrier", "Carrier", { -24, 12 }, 0, db); f("modulator", "Modulator", { -24, 12 }, 0, db);
	l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("swap", 1), "Swap", false)); f("drywet", "Dry/Wet", { 0, 1 }, 1, pct); f("level", "Level", { -24, 6 }, 0, db);
	f("rate", "Rate", R(.02f, 20, 0, 1.0f / 3), .3f, hz); f("radius", "Radius", { 0, 1 }, .4f, pct); c("space", "Space", { "Small", "Mid", "Large" }, 1); f("noise", "Noise", { 0, 1 }, 0, pct);
	return l;
}

CrossModProcessor::CrossModProcessor()
	: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withInput("Sidechain", juce::AudioChannelSet::stereo(), false).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "CrossMod", layout()), snapshots(apvts, {})
{
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
}

bool CrossModProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto st = juce::AudioChannelSet::stereo(), mo = juce::AudioChannelSet::mono(); const auto in = l.getMainInputChannelSet();
	if (l.getMainOutputChannelSet() != st || (in != st && in != mo)) return false;
	if (l.inputBuses.size() < 2) return true;
	const auto sc = l.getChannelSet(true, 1); return sc.isDisabled() || sc == st || sc == mo;
}

cexcross::Settings CrossModProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cexcross::Settings s;
	s.algo = v(0); s.timbre = v(1); s.mode = k(2); s.source = k(3); s.freq = v(4); s.fine = v(5); s.carrier = v(6); s.modulator = v(7);
	s.swap = v(8) > .5; s.mix = v(9); s.level = v(10); s.rate = v(11); s.radius = v(12); s.space = k(13); s.noise = v(14);
	return s;
}

void CrossModProcessor::prepareToPlay(double r, int)
{
	sr = r; engine.prepare(r); setLatencySamples(engine.latency()); tapStep = juce::jmax(1, juce::roundToInt(r / 48000)); tapCount = 0; tapPos = 0;
	for (auto& x : tapSum) x = 0; for (auto& t : tap) for (auto& v : t) v.store(0.0f, std::memory_order_relaxed); for (auto& m : meter) m = 0.0f; for (auto& b : bands) for (auto& v : b) v = 0.0f;
}

void CrossModProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; midi.clear();
	const int n = buf.getNumSamples(); if (n == 0 || buf.getNumChannels() < 2) return;
	engine.set(settings());
	const int inCh = getMainBusNumInputChannels(); auto* sb = getBus(true, 1); const int scCh = sb != nullptr && sb->isEnabled() ? sb->getNumberOfChannels() : 0; scOn.store(scCh > 0, std::memory_order_relaxed);
	float *L = buf.getWritePointer(0), *R = buf.getWritePointer(1); float side[256], t[3][256]; auto tp = tapPos.load(std::memory_order_relaxed); const int step = tapStep.load(std::memory_order_relaxed);
	for (int i = 0; i < n;) {
		const int k = juce::jmin(256, n - i);
		// i canali della sidechain possono coincidere con quelli di uscita: prima si leggono, poi si scrive
		if (scCh > 0) { const float *a = buf.getReadPointer(inCh) + i, *b = scCh > 1 ? buf.getReadPointer(inCh + 1) + i : a; for (int j = 0; j < k; ++j) side[j] = (a[j] + b[j]) * .5f; }
		if (inCh < 2) std::copy_n(L + i, k, R + i);
		for (int q = 0; q < 3; ++q) engine.tap[q] = t[q]; engine.process(L + i, R + i, scCh > 0 ? side : nullptr, k); i += k;
		for (int j = 0; j < k; ++j) { for (int q = 0; q < 3; ++q) tapSum[q] += t[q][j]; if (++tapCount >= step) { for (size_t q = 0; q < 3; ++q) { tap[q][(size_t) (tp & (tapSize - 1))].store((float) (tapSum[q] / step), std::memory_order_relaxed); tapSum[q] = 0; } ++tp; tapCount = 0; } }
	}
	tapPos.store(tp, std::memory_order_release); for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);

	const float pk[] { (float) engine.peakMod, (float) engine.peakCar, (float) engine.peakOut[0], (float) engine.peakOut[1] }; engine.peakMod = engine.peakCar = engine.peakOut[0] = engine.peakOut[1] = 0;
	const float fall = std::exp(-(float) n / (float) (.3 * rate())); for (size_t i = 0; i < 4; ++i) meter[i].store(juce::jmax(pk[i], meter[i].load() * fall));
	for (size_t i = 0; i < 2; ++i) place[i].store((float) engine.pos[i], std::memory_order_relaxed);
	const auto& v = engine.vocoder(); const bool on = engine.vocoderRuns(); for (size_t i = 0; i < xmod::kBands; ++i) { bands[modBand][i].store(on ? v.peak[i] : 0, std::memory_order_relaxed); bands[gainBand][i].store(on ? v.gc[i] + v.gv[i] * v.peak[i] : 0, std::memory_order_relaxed); bands[outBand][i].store(on ? v.bandOut[i] : 0, std::memory_order_relaxed); }
}

void CrossModProcessor::copyTap(int which, float* d, int n, juce::int64 end) const { for (int i = 0; i < n; ++i) { const auto k = end - n + i; d[i] = k < 0 ? 0.0f : tap[(size_t) which][(size_t) (k & (tapSize - 1))].load(std::memory_order_relaxed); } }

void CrossModProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr);
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void CrossModProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
}

juce::AudioProcessorEditor* CrossModProcessor::createEditor() { return new CrossModEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CrossModProcessor(); }
