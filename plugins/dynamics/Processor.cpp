#include "Processor.h"
#include "Editor.h"

using E = DynamicsEngine;
namespace {
const juce::StringArray kRatios { "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64" };   // impulsi per battito: 1/4 1/2 1 2 3 4 6 8 12 16
const juce::StringArray kFunctions { "Env", "Vactrol", "Follow", "Comp", "Filter", "Lorenz" };
enum Src { sFunc, sAlt, sShape, sMod, sSense, sSource, sTrig, sRatio, sMix, sLevel, sMode, sFunc2, sAlt2, sShape2, sMod2, sChar, sAttack, sHalf };
constexpr const char* kIds[] { "function", "alt", "shape", "mod", "sense", "source", "trig", "ratio", "drywet", "level", "mode", "function2", "alt2", "shape2", "mod2", "character", "attack", "half" };
juce::NormalisableRange<float> logRange(float lo, float hi)
{
	return { lo, hi, [](float a, float b, float t) { return a * std::pow(b / a, t); }, [](float a, float b, float v) { return std::log(v / a) / std::log(b / a); }, [](float a, float b, float v) { return juce::jlimit(a, b, v); } };
}
}

juce::AudioProcessor::BusesProperties DynamicsProcessor::buses()
{
	const auto st = juce::AudioChannelSet::stereo();
	return BusesProperties().withInput("Input", st, true).withInput("Sidechain", st, false).withOutput("Output", st, true);
}

juce::AudioProcessorValueTreeState::ParameterLayout DynamicsProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes;
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const juce::String& s) { return s.getFloatValue() / 100.0f; });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return (v > 0.04f ? "+" : "") + juce::String(v, 1) + " dB"; });
	const auto ms = FA().withLabel("ms").withStringFromValueFunction([](float v, int) { return v < 10 ? juce::String(v, 1) + " ms" : v < 1000 ? juce::String(juce::roundToInt(v)) + " ms" : juce::String(v / 1000, 2) + " s"; })
		.withValueFromStringFunction([](const juce::String& s) { return s.getFloatValue() * (s.trim().endsWithIgnoreCase("s") && ! s.trim().endsWithIgnoreCase("ms") ? 1000.0f : 1.0f); });
	auto f = [&](const char* id, const char* name, juce::NormalisableRange<float> r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto b = [&](const char* id, const char* name) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, false)); };
	auto c = [&](const char* id, const char* name, const juce::StringArray& o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, o, def)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("shape", "Shape", { 0, 1 }, 0.3f, pct); f("mod", "Mod", { 0, 1 }, 0.5f, pct); c("function", "Function", kFunctions, 0); b("alt", "Alt");
	f("sense", "Sense", { -24, 24 }, 0, db); c("source", "Source", { "Input", "Trig", "Sync", "Side" }, 0); f("drywet", "Dry/Wet", { 0, 1 }, 1, pct); f("level", "Level", { -24, 6 }, 0, db);
	b("trig", "Trig"); c("ratio", "Ratio", kRatios, 2); c("character", "Character", { "Streams", "Half-life" }, 0); f("attack", "Attack", logRange(0.5f, 500), 2, ms); f("half", "Half", logRange(5, 5000), 120, ms);
	c("mode", "Mode", { "Single", "Linked", "L/R", "Series" }, 0); c("function2", "Function 2", kFunctions, 3); b("alt2", "Alt 2"); f("shape2", "Shape 2", { 0, 1 }, 0.5f, pct); f("mod2", "Mod 2", { 0, 1 }, 0.5f, pct);
	return l;
}

DynamicsProcessor::DynamicsProcessor() : AudioProcessor(buses()), apvts(*this, nullptr, "Dynamics", layout()), snapshots(apvts, { "trig" })
{
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
}

bool DynamicsProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto st = juce::AudioChannelSet::stereo(), mo = juce::AudioChannelSet::mono(); const auto in = l.getMainInputChannelSet();
	if (l.getMainOutputChannelSet() != st || (in != st && in != mo)) return false;
	if (l.inputBuses.size() < 2) return true;
	const auto sc = l.getChannelSet(true, 1); return sc.isDisabled() || sc == st || sc == mo;
}

void DynamicsProcessor::prepareToPlay(double sr, int)
{
	rate = sr; beat = 0; lastFrac = 0;
	for (auto& e : engine) e.prepare(sr);
	engine[0].set(E::p_role, 0); engine[1].set(E::p_role, 1);
	binLen = juce::jmax(1, (int) (sr * historySeconds / numBins)); binCount = 0; binPeak = {}; histPos = 0;
	for (auto& c : hist) for (auto& q : c) for (auto& v : q) v = 0.0f;
	trigSeen = trigClicks.load(); trigHold = 0; meterIn = 0; meterOut = 0; binIn = 0;
}

void DynamicsProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd;
	midi.clear();
	const int n = buf.getNumSamples();
	if (n == 0) return;
	auto v = [this](Src s) { return (double) src[(size_t) s]->load(std::memory_order_relaxed); };
	auto both = [this](int p, double x) { engine[0].set(p, x); engine[1].set(p, x); };
	auto &a = engine[0], &b = engine[1];
	both(E::p_sense, v(sSense)); both(E::p_ratioi, v(sRatio)); both(E::p_source, v(sSource)); both(E::p_mode, v(sMode));
	a.set(E::p_func, v(sFunc)); a.set(E::p_alt, v(sAlt)); a.set(E::p_shape, v(sShape)); a.set(E::p_modp, v(sMod)); a.set(E::p_sh2, v(sShape2)); a.set(E::p_md2, v(sMod2));
	a.set(E::p_vchar, v(sChar)); a.set(E::p_hatt, v(sAttack)); a.set(E::p_hhalf, v(sHalf));
	b.set(E::p_func, v(sFunc2)); b.set(E::p_alt, v(sAlt2)); b.set(E::p_shape, v(sShape2)); b.set(E::p_modp, v(sMod2));
	b.set(E::p_drywet, v(sMix)); b.set(E::p_level, juce::Decibels::decibelsToGain(v(sLevel)));
	const bool trigDown = v(sTrig) > 0.5;
	if (const int c = trigClicks.load(); c != trigSeen) { trigSeen = c; trigHold = (int) (0.03 * rate); }

	// il battito della DAW: fermo quando la DAW e' ferma, come phasor~ @lock 1
	bool play = false; double inc = 0.0;
	if (auto* ph = getPlayHead())
		if (const auto p = ph->getPosition(); p.hasValue() && p->getIsPlaying())
			if (const auto q = p->getPpqPosition()) { play = true; beat = *q; inc = p->getBpm().orFallback(120.0) / 60.0 / rate; }

	const int inCh = getMainBusNumInputChannels(); auto* sb = getBus(true, 1); const int scCh = sb != nullptr && sb->isEnabled() ? sb->getNumberOfChannels() : 0;
	scOn.store(scCh > 0, std::memory_order_relaxed);
	// i canali della sidechain possono coincidere con quelli di uscita: si legge tutto prima di scrivere
	const float* s0 = scCh > 0 ? buf.getReadPointer(inCh) : nullptr; const float* s1 = scCh > 1 ? buf.getReadPointer(inCh + 1) : s0;
	float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
	double i1[6], i2[6], o1[5] {}, o2[5] {}; float pk = 0, po = 0;
	for (int i = 0; i < n; ++i) {
		const double l = L[i], r = R != nullptr && inCh > 1 ? R[i] : L[i], fl = std::floor(beat), fr = beat - fl, sc = s0 != nullptr ? 0.5 * ((double) s0[i] + s1[i]) : 0.0;
		// il conto dei battiti segue la posizione nel brano: Ratio 1/1 e 1/2 restano agganciati anche dopo un salto
		if (play) { const double k = fr < lastFrac - 0.5 ? fl - 1 : fl; a.m_bcount = k; b.m_bcount = k; beat += inc; }
		lastFrac = fr;
		const double tg = trigDown || trigHold > 0 ? 1.0 : 0.0; if (trigHold > 0) --trigHold;
		both(E::p_trig, tg);
		i1[0] = l; i1[1] = r; i1[2] = fr; i1[3] = sc; i1[4] = 0; i1[5] = 0; a.tick(i1, o1);
		i2[0] = l; i2[1] = r; i2[2] = fr; i2[3] = sc; i2[4] = o1[0]; i2[5] = o1[1]; const double ql = b.m_f2l, qr = b.m_f2r; b.tick(i2, o2);
		L[i] = (float) o2[0]; if (R != nullptr) R[i] = (float) o2[1];
		pk = juce::jmax(pk, (float) std::abs(l), (float) std::abs(r));
		po = juce::jmax(po, (float) std::abs(o2[0]), (float) std::abs(o2[1])); binIn = juce::jmax(binIn, (float) std::abs(l), (float) std::abs(r));
		binPeak[0] = juce::jmax(binPeak[0], (float) std::abs(o1[0]), (float) std::abs(o1[1]));
		binPeak[1] = juce::jmax(binPeak[1], (float) std::abs((ql + b.m_f2l) * 0.5 * o2[2]), (float) std::abs((qr + b.m_f2r) * 0.5 * o2[2]));
		if (++binCount >= binLen) {
			binCount = 0; const int w = (histPos.load(std::memory_order_relaxed) + 1) % numBins;
			for (size_t c = 0; c < 2; ++c) { hist[c][(size_t) w][0].store((float) (c ? o2[3] : o1[3]), std::memory_order_relaxed); hist[c][(size_t) w][1].store(binPeak[c], std::memory_order_relaxed); hist[c][(size_t) w][2].store((float) (c ? o2[2] : o1[2]), std::memory_order_relaxed); hist[c][(size_t) w][3].store(binIn, std::memory_order_relaxed); }
			binPeak = {}; binIn = 0; histPos.store(w, std::memory_order_release);
		}
	}
	for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);
	for (int k = 0; k < 3; ++k) { now[0][(size_t) k].store((float) o1[2 + k], std::memory_order_relaxed); now[1][(size_t) k].store((float) o2[2 + k], std::memory_order_relaxed); }
	for (size_t c = 0; c < 2; ++c) { now[c][3].store((float) engine[c].m_lx, std::memory_order_relaxed); now[c][4].store((float) engine[c].m_lz, std::memory_order_relaxed); }
	meterOut.store(juce::jmax(po, meterOut.load(std::memory_order_relaxed) * std::exp(-(float) n / (float) (0.12 * rate))), std::memory_order_relaxed);
	meterIn.store(juce::jmax(pk, meterIn.load(std::memory_order_relaxed) * std::exp(-(float) n / (float) (0.12 * rate))), std::memory_order_relaxed);
}

DynamicsProcessor::Bin DynamicsProcessor::history(int c, int ago) const
{
	const auto& q = hist[(size_t) c][(size_t) ((histPos.load(std::memory_order_acquire) - ago + 2 * numBins) % numBins)];
	return { q[0].load(std::memory_order_relaxed), q[1].load(std::memory_order_relaxed), q[2].load(std::memory_order_relaxed), q[3].load(std::memory_order_relaxed) };
}

void DynamicsProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr);
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void DynamicsProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	if (auto* tr = apvts.getParameter("trig")) tr->setValueNotifyingHost(0.0f);      // il tasto non resta premuto
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
}

juce::AudioProcessorEditor* DynamicsProcessor::createEditor() { return new DynamicsEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DynamicsProcessor(); }
