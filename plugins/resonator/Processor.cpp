#include "Processor.h"
#include "Editor.h"

namespace {
constexpr const char* kIds[] { "structure", "bright", "damping", "position", "freq", "fine", "drywet", "width", "model", "synth", "poly", "input", "strum", "level", "midi", "gate", "transp", "scatter", "harm", "drive", "stereo", "freeze", "material", "inharm", "buzz" };
juce::StringArray materialNames() { juce::StringArray a; for (const auto& m : cexres::materials()) a.add(m.name); return a; }
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonatorProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using IA = juce::AudioParameterIntAttributes; using S = juce::String; using R = juce::NormalisableRange<float>;
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	const auto bip = FA().withStringFromValueFunction([](float v, int) { return (v > .005f ? "+" : "") + S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { const S n(v, 1); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + " dB"; });
	// Harm sposta un terzo dell'eco di Comb su un'altra altezza: si legge come rapporto
	const auto times = FA().withStringFromValueFunction([](float v, int) { return "x" + S(std::exp2(v), 2); }).withValueFromStringFunction([](const S& s) { return std::log2(juce::jlimit(.5f, 2.0f, s.retainCharacters("0123456789.").getFloatValue())); });
	auto steps = [](const char* u) { return IA().withLabel(u).withStringFromValueFunction([u](int v, int) { return (v > 0 ? "+" : "") + S(v) + " " + u; }); };
	// note come in Live: C3 = 60. Si puo' scrivere il nome o il numero
	const auto note = IA().withStringFromValueFunction([](int v, int) { return juce::MidiMessage::getMidiNoteName(v, true, true, 3); }).withValueFromStringFunction([](const S& t) {
		const auto s = t.trim().toUpperCase(); if (s.isEmpty() || ! juce::CharacterFunctions::isLetter(s[0])) return s.getIntValue();
		const int k = S("C D EF G A B").indexOfChar(s[0]); return k < 0 ? 48 : k + (s.containsChar('#') ? 1 : 0) + 12 * (s.retainCharacters("-0123456789").getIntValue() + 2); });
	auto f = [&](const char* id, const char* name, R r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto n = [&](const char* id, const char* name, int lo, int hi, int def, const IA& a) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, lo, hi, def, a)); };
	auto c = [&](const char* id, const char* name, const juce::StringArray& o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, o, def)); };
	auto b = [&](const char* id, const char* name) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, false)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("structure", "Structure", { 0, 1 }, .25f, pct); f("bright", "Brightness", { 0, 1 }, .5f, pct); f("damping", "Damping", { 0, 1 }, .7f, pct); f("position", "Position", { 0, 1 }, .25f, pct); n("freq", "Freq", 24, 96, 48, note); n("fine", "Fine", -50, 50, 0, steps("ct")); f("drywet", "Dry/Wet", { 0, 1 }, 1, pct); f("width", "Width", { 0, 1 }, .7f, pct);
	c("model", "Model", { "Modal", "Sympa", "Inharm", "FM", "Chords", "Verb", "Comb" }, 0); b("synth", "Synth"); c("poly", "Voices", { "1", "2", "4" }, 0); f("input", "In", { -18, 18 }, 0, db); c("strum", "Strum", { "Auto", "1/4", "1/8", "1/16", "Off" }, 0); f("level", "Level", { -24, 6 }, 0, db);
	b("midi", "MIDI Notes"); b("gate", "Gate"); n("transp", "Transp", -24, 24, 0, steps("st"));
	f("scatter", "Scatter", { 0, 1 }, .35f, pct); f("harm", "Harm", { -1, 1 }, 0, times); f("drive", "Drive", { 0, 1 }, .1f, pct); f("stereo", "Stereo", { 0, 1 }, .75f, pct); b("freeze", "Freeze");
	c("material", "Material", materialNames(), 0); f("inharm", "Inharm", { -1, 1 }, 0, bip); f("buzz", "Buzz", { 0, 1 }, .5f, pct);
	return l;
}

ResonatorProcessor::ResonatorProcessor()
	: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Resonator", layout()), snapshots(apvts, { "freeze" })
{
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); for (auto& n : notes) n = -1; open[0] = true;
}

bool ResonatorProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto st = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet();
	return l.getMainOutputChannelSet() == st && (in == st || in == juce::AudioChannelSet::mono());
}

cexres::Settings ResonatorProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cexres::Settings s;
	s.structure = v(0); s.bright = v(1); s.damping = v(2); s.position = v(3); s.freq = v(4); s.fine = v(5); s.mix = v(6); s.width = v(7);
	s.model = juce::jlimit(0, 6, k(8)); s.synth = v(9) > .5; s.poly = juce::jlimit(0, 2, k(10)); s.input = v(11); s.strum = juce::jlimit(0, 4, k(12)); s.level = v(13); s.midi = v(14) > .5; s.gate = v(15) > .5; s.transp = v(16);
	s.scatter = v(17); s.harm = v(18); s.drive = v(19); s.stereo = v(20); s.freeze = v(21) > .5; s.material = juce::jlimit(0, (int) cexres::materials().size() - 1, k(22)); s.inharm = v(23); s.buzz = v(24);
	return s;
}

double ResonatorProcessor::getTailLengthSeconds() const
{
	const auto s = settings(); double r = s.model == cexres::Verb || (s.usesSynth() && s.model != cexres::Fm) ? 4 : 0;
	for (const auto& p : cexres::partialsOf(s, cexres::hzOf(s.freq), s.model == cexres::Comb ? rate() : baseRate(), 8)) r = juce::jmax(r, (double) p.seconds);
	return juce::jmin(60.0, r * 1.3 + .1);
}

void ResonatorProcessor::prepareToPlay(double r, int)
{
	sr = r; engine.prepare(r); engine.set(settings()); setLatencySamples(engine.latency());
	for (auto& m : meter) m = 0.0f; for (auto& x : ring) x = 0.0f; for (auto& n : notes) n = -1; for (size_t i = 0; i < voices; ++i) open[i] = engine.voice[i].on; last = 0;
}

void ResonatorProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd;
	const int n = buf.getNumSamples();
	if (n == 0 || buf.getNumChannels() < 2) { midi.clear(); return; }
	cexres::Clock clock; if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) { if (const auto b = p->getBpm(); b.hasValue() && *b > 0) clock.bpm = *b; if (const auto q = p->getPpqPosition(); q.hasValue()) { clock.ppq = *q; clock.playing = p->getIsPlaying(); } }
	engine.set(settings());
	if (getMainBusNumInputChannels() < 2) buf.copyFrom(1, 0, buf, 0, 0, n);

	float *L = buf.getWritePointer(0), *R = buf.getWritePointer(1); int at = 0;
	auto run = [&](int to) { if (to <= at) return; auto c = clock; c.ppq += at / rate() * c.bpm / 60; engine.process(L + at, R + at, to - at, c); at = to; };
	for (const auto m : midi) {
		const auto& e = m.getMessage(); run(juce::jlimit(at, n, m.samplePosition));
		if (e.isNoteOn()) engine.noteOn(e.getNoteNumber()); else if (e.isNoteOff()) engine.noteOff(e.getNoteNumber()); else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff();
	}
	run(n); midi.clear();
	for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);

	const float pk[] { (float) engine.peakIn, (float) engine.peakOut[0], (float) engine.peakOut[1] }; engine.peakIn = engine.peakOut[0] = engine.peakOut[1] = 0;
	const float fall = std::exp(-(float) n / (float) (.3 * rate())); for (size_t i = 0; i < 3; ++i) meter[i].store(juce::jmax(pk[i], meter[i].load() * fall));
	for (size_t v = 0; v < voices; ++v) { notes[v].store(engine.voice[v].note, std::memory_order_relaxed); open[v].store(engine.voice[v].on, std::memory_order_relaxed); for (size_t i = 0; i < levels; ++i) ring[v * levels + i].store(engine.levels[v][i], std::memory_order_relaxed); }
	last.store(engine.activeVoice, std::memory_order_relaxed); hits.store(engine.strums, std::memory_order_relaxed);
}

void ResonatorProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr);
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void ResonatorProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
}

juce::AudioProcessorEditor* ResonatorProcessor::createEditor() { return new ResonatorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonatorProcessor(); }
