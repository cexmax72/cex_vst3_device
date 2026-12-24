#include "Processor.h"
#include "Editor.h"
#include "../../dsp/modalfx/Peaks.h"

namespace {
const juce::StringArray kDivs { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/2T", "1/4T", "1/8T", "1/16T", "1/2D", "1/4D", "1/8D" };
constexpr const char* kIds[] { "geometry", "bright", "damping", "position", "freq", "fine", "mode", "blend", "rate", "division", "lfoamt", "input", "envdamp", "width", "drywet", "level", "midi", "transp", "glide", "material", "inharm", "sync" };
}

juce::AudioProcessorValueTreeState::ParameterLayout ModalFxProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using IA = juce::AudioParameterIntAttributes; using S = juce::String; using R = juce::NormalisableRange<float>;
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	const auto bip = FA().withStringFromValueFunction([](float v, int) { return (v > .005f ? "+" : "") + S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { const S n(v, 1); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + " dB"; });
	const auto ms = FA().withLabel("ms").withStringFromValueFunction([](float v, int) { return v < 10 ? S(v, 1) + " ms" : v < 1000 ? S(juce::roundToInt(v)) + " ms" : S(v / 1000, 2) + " s"; })
		.withValueFromStringFunction([](const S& s) { return s.getFloatValue() * (s.trim().endsWithIgnoreCase("s") && ! s.trim().endsWithIgnoreCase("ms") ? 1000.0f : 1.0f); });
	const auto hz = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return S(v, 2) + " Hz"; });
	auto steps = [](const char* u) { return IA().withLabel(u).withStringFromValueFunction([u](int v, int) { return (v > 0 ? "+" : "") + S(v) + " " + u; }); };
	// note come in Live: C3 = 60. Si puo' scrivere il nome o il numero
	const auto note = IA().withStringFromValueFunction([](int v, int) { return juce::MidiMessage::getMidiNoteName(v, true, true, 3); }).withValueFromStringFunction([](const S& t) {
		const auto s = t.trim().toUpperCase(); if (s.isEmpty() || ! juce::CharacterFunctions::isLetter(s[0])) return s.getIntValue();
		const int k = S("C D EF G A B").indexOfChar(s[0]); return k < 0 ? 36 : k + (s.containsChar('#') ? 1 : 0) + 12 * (s.retainCharacters("-0123456789").getIntValue() + 2); });
	auto f = [&](const char* id, const char* name, R r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto n = [&](const char* id, const char* name, int lo, int hi, int def, const IA& a) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, lo, hi, def, a)); };
	auto c = [&](const char* id, const char* name, const juce::StringArray& o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, o, def)); };
	auto b = [&](const char* id, const char* name) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, false)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("geometry", "Geometry", { 0, 1 }, .4f, pct); f("bright", "Bright", { 0, 1 }, .55f, pct); f("damping", "Damping", { 0, 1 }, .6f, pct); f("position", "Position", { 0, 1 }, .3f, pct); n("freq", "Freq", 24, 96, 36, note); n("fine", "Fine", -50, 50, 0, steps("ct")); c("mode", "Mode", { "Both", "Modal", "Bowed" }, 1); f("blend", "Blend", { 0, 1 }, .5f, pct);
	f("rate", "Rate", R(.02f, 10, 0, 1.0f / 3), .3f, hz); c("division", "Division", kDivs, 2); f("lfoamt", "Amount", { 0, 1 }, 0, pct); f("input", "Input", { -24, 12 }, 0, db); f("envdamp", "Env > Damp", { -1, 1 }, 0, bip); f("width", "Width", { 0, 1 }, .5f, pct); f("drywet", "Dry/Wet", { 0, 1 }, .5f, pct); f("level", "Level", { -24, 6 }, 0, db);
	b("midi", "MIDI Notes"); n("transp", "Transp", -24, 24, 0, steps("st")); f("glide", "Glide", R(0, 2000, 0, 1.0f / 3), 20, ms); c("material", "Material", { "Morph", "Bar", "Plate", "Membrane", "Bell", "Tube", "Custom" }, 0); f("inharm", "Inharm", { -1, 1 }, 0, bip); b("sync", "Sync");
	return l;
}

ModalFxProcessor::ModalFxProcessor()
	: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "ModalFx", layout()), snapshots(apvts, {})
{
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
	modes.reserve(modal::kModes); handed.reserve(modal::kModes);
}

bool ModalFxProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto st = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet();
	return l.getMainOutputChannelSet() == st && (in == st || in == juce::AudioChannelSet::mono());
}

cexmodal::Settings ModalFxProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cexmodal::Settings s;
	s.geometry = v(0); s.bright = v(1); s.damping = v(2); s.position = v(3); s.freq = v(4); s.fine = v(5); s.mode = k(6); s.blend = v(7);
	s.rate = v(8); s.division = k(9); s.lfoAmt = v(10); s.input = v(11); s.envDamp = v(12); s.width = v(13); s.mix = v(14); s.level = v(15);
	s.midi = v(16) > .5; s.transp = v(17); s.glide = v(18); s.material = juce::jlimit(0, (int) modal::Custom, k(19)); s.inharm = v(20); s.sync = v(21) > .5;
	return s;
}

double ModalFxProcessor::getTailLengthSeconds() const
{
	const auto s = settings(); const int F = modal::factorFor(rate()); const double base = rate() / F;
	modal::Tuning t; t.hz = cexmodal::hzOf(s.freq); t.geometry = s.geometry; t.bright = s.bright; t.baseDamping = s.damping; t.damping = juce::jlimit(0.0, 1.0, s.damping + juce::jmax(0.0, s.envDamp)); t.inharm = s.inharm; t.material = s.material;
	const auto b = modal::tune(t, base); double r = 0;
	for (size_t i = 0; i < (size_t) b.n; ++i) { if (s.mode != cexmodal::Bowed) r = juce::jmax(r, modal::ringTime(b.f[i], b.q[i], base, F)); if (s.mode != cexmodal::Modal && i < modal::kBowed) r = juce::jmax(r, modal::guideTime(b.f[i], base, F)); }
	return juce::jmin(60.0, r * 1.3 + .1);
}

void ModalFxProcessor::prepareToPlay(double r, int)
{
	sr = r; engine.prepare(r); tapStep = juce::jmax(1, juce::roundToInt(r / 48000)); tapCount = 0; tapSum[0] = tapSum[1] = 0; tapPos = 0;
	for (auto& t : tap) for (auto& v : t) v.store(0.0f, std::memory_order_relaxed);
	for (auto& m : meter) m = 0.0f; noteNow = -1; { const juce::SpinLock::ScopedLockType lk(handLock); engine.setCustom(handed); fresh = false; }
}

void ModalFxProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd;
	const int n = buf.getNumSamples();
	if (n == 0 || buf.getNumChannels() < 2) { midi.clear(); return; }
	cexmodal::Clock clock; if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) { if (const auto b = p->getBpm(); b.hasValue() && *b > 0) clock.bpm = *b; if (const auto q = p->getPpqPosition(); q.hasValue()) { clock.ppq = *q; clock.playing = p->getIsPlaying(); } }
	if (fresh.load(std::memory_order_acquire)) if (const juce::SpinLock::ScopedTryLockType lk(handLock); lk.isLocked()) { engine.setCustom(handed); fresh = false; }
	engine.set(settings());
	if (getMainBusNumInputChannels() < 2) buf.copyFrom(1, 0, buf, 0, 0, n);

	float *L = buf.getWritePointer(0), *R = buf.getWritePointer(1); float wet[256], in[256]; auto tp = tapPos.load(std::memory_order_relaxed); const int step = tapStep.load(std::memory_order_relaxed);
	auto run = [&](int from, int to) {
		for (int i = from; i < to;) {
			const int k = juce::jmin(256, to - i); auto c = clock; c.ppq += i / rate() * c.bpm / 60; engine.tapWet = wet; engine.tapIn = in; engine.process(L + i, R + i, k, c); i += k;
			for (int j = 0; j < k; ++j) { tapSum[0] += wet[j]; tapSum[1] += in[j]; if (++tapCount >= step) { for (size_t q = 0; q < 2; ++q) { tap[q][(size_t) (tp & (tapSize - 1))].store((float) (tapSum[q] / step), std::memory_order_relaxed); tapSum[q] = 0; } ++tp; tapCount = 0; } }
		}
	};
	int at = 0;
	for (const auto m : midi) {
		const auto& e = m.getMessage(); const int p = juce::jlimit(at, n, m.samplePosition); run(at, p); at = p;
		if (e.isNoteOn()) engine.noteOn(e.getNoteNumber()); else if (e.isNoteOff()) engine.noteOff(e.getNoteNumber()); else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff();
	}
	run(at, n); midi.clear(); tapPos.store(tp, std::memory_order_release);
	for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);

	const float pk[] { (float) engine.peakIn, (float) juce::jmax(engine.peakTail[0], engine.peakTail[1]), buf.getMagnitude(0, n) }; engine.peakIn = engine.peakTail[0] = engine.peakTail[1] = 0;
	const float fall = std::exp(-(float) n / (float) (.3 * rate())); for (size_t i = 0; i < 3; ++i) meter[i].store(juce::jmax(pk[i], meter[i].load() * fall));
	now[pitch] = (float) engine.pitch; now[position] = (float) engine.position(); now[damping] = (float) engine.dampingNow(); now[inputLevel] = (float) juce::jmin(1.0, engine.env * 4); noteNow = engine.note();
}

void ModalFxProcessor::copyTap(int which, float* d, int n) const
{
	const auto end = tapPos.load(std::memory_order_acquire); for (int i = 0; i < n; ++i) { const auto k = end - n + i; d[i] = k < 0 ? 0.0f : tap[(size_t) which][(size_t) (k & (tapSize - 1))].load(std::memory_order_relaxed); }
}

void ModalFxProcessor::useCustom(const juce::String& name, const modal::Table& t)
{
	modes = t; modesName = name; const juce::SpinLock::ScopedLockType lk(handLock); handed.assign(t.begin(), t.end()); fresh.store(true, std::memory_order_release);
}
juce::String ModalFxProcessor::loadSound(const juce::File& file)
{
	juce::AudioFormatManager fm; fm.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(file));
	if (r == nullptr || r->sampleRate <= 0) return "Cannot read";
	const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) (20 * r->sampleRate)); if (n < 1024) return "Too short";
	juce::AudioBuffer<float> b(juce::jlimit(1, 2, (int) r->numChannels), n); if (! r->read(&b, 0, n, 0, true, true)) return "Cannot read";
	std::vector<float> x((size_t) n); for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < n; ++i) x[(size_t) i] += b.getSample(c, i);
	const auto t = modal::findModes(x, r->sampleRate); if (t.empty()) return "No sound";
	useCustom(file.getFileNameWithoutExtension(), t); return {};
}

void ModalFxProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr);
	if (! modes.empty()) { juce::StringArray a; for (const auto& [r, g] : modes) { a.add(juce::String(r, 8)); a.add(juce::String(g, 8)); } juce::ValueTree c("CUSTOM"); c.setProperty("name", modesName, nullptr); c.setProperty("modes", a.joinIntoString(" "), nullptr); t.appendChild(c, nullptr); }
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void ModalFxProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
	const auto c = t.getChildWithName("CUSTOM"); const auto a = juce::StringArray::fromTokens(c.getProperty("modes").toString(), " ", {}); modal::Table m;
	for (int i = 0; i + 1 < a.size() && m.size() < modal::kModes; i += 2) { const double r = a[i].getDoubleValue(), g = a[i + 1].getDoubleValue(); if (std::isfinite(r) && std::isfinite(g) && r > 0 && r < 1000 && g > 0 && g <= 1) m.push_back({ r, g }); }
	useCustom(c.getProperty("name").toString(), m);
}

juce::AudioProcessorEditor* ModalFxProcessor::createEditor() { return new ModalFxEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ModalFxProcessor(); }
