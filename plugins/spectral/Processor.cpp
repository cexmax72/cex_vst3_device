#include "Processor.h"
#include "Editor.h"

namespace {
constexpr const char* kIds[] { "position", "warp", "pitch", "refresh", "quant", "input", "drywet", "level", "freeze", "glitch", "scrub", "speed", "scan" };
juce::String signedText(double v, int d) { const juce::String n(v, d); const double w = n.getDoubleValue(); return w > 0 ? "+" + n : w == 0 ? n.replace("-", "") : n; }
}

juce::AudioProcessorValueTreeState::ParameterLayout SpectralProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using S = juce::String; using R = juce::NormalisableRange<float>;
	juce::AudioProcessorValueTreeState::ParameterLayout l; auto num = [](const S& s) { return s.retainCharacters("0123456789.-").getFloatValue(); };
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([=](const S& s) { return num(s) / 100.0f; });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(num);
	const auto st = FA().withLabel("st").withStringFromValueFunction([](float v, int) { const float w = std::round(v * 100) / 100; return signedText(w, std::abs(w - std::round(w)) < .005f ? 0 : 2) + " st"; }).withValueFromStringFunction(num);
	const auto ab = FA().withStringFromValueFunction([](float v, int) { const int b = juce::roundToInt(v * 100); return b == 0 ? S("A") : b == 100 ? S("B") : "A " + S(100 - b) + " : B " + S(b); }).withValueFromStringFunction([=](const S& s) { return s.trim().equalsIgnoreCase("a") ? 0.0f : s.trim().equalsIgnoreCase("b") ? 1.0f : num(s.fromLastOccurrenceOf("B", false, true)) / 100.0f; });
	const auto wp = FA().withStringFromValueFunction([](float v, int) { return signedText((v - .5) * 200, 0) + "%"; }).withValueFromStringFunction([=](const S& s) { return num(s) / 200 + .5f; });
	// sotto la meta' cambia solo una parte delle righe a ogni fotogramma, sopra le fasi si mescolano e il nuovo sfuma nel vecchio
	const auto rf = FA().withStringFromValueFunction([](float v, int) { return std::abs(v - .5f) < .005f ? S("all") : v < .5f ? S(juce::roundToInt(100 * std::pow(2 * (.01 + .99 * v), 2.0))) + "% bins" : "blur " + S(juce::roundToInt((v - .5f) * 200)) + "%"; })
		.withValueFromStringFunction([=](const S& s) { return s.trim().equalsIgnoreCase("all") ? .5f : s.containsIgnoreCase("blur") ? .5f + num(s) / 200 : (float) ((std::sqrt(juce::jmax(0.0f, num(s)) / 100) / 2 - .01) / .99); });
	const auto qn = FA().withStringFromValueFunction([](float v, int) { return v <= .48f ? S(juce::roundToInt(20 * std::log10(cexspec::stepOf(v)))) + " dB" : v >= .52f ? "fold " + S(juce::roundToInt((v - .52f) / .48f * 100)) + "%" : S("off"); })
		.withValueFromStringFunction([=](const S& s) { return s.trim().equalsIgnoreCase("off") ? .5f : s.containsIgnoreCase("fold") ? .52f + .48f * num(s) / 100 : (float) (.5 * std::sqrt(juce::jlimit(0.0, .92, 1 - std::log2(5215 * std::pow(10.0, num(s) / 20)) / 9))); });
	const auto sp = FA().withStringFromValueFunction([](float v, int) { const S n(std::abs(v), 2); return (v < 0 && n.getFloatValue() > 0 ? "-x" : "x") + n; }).withValueFromStringFunction(num);
	const auto sc = FA().withStringFromValueFunction([](float v, int) { return v > .995f ? S("newest") : v < .005f ? S("oldest") : S(juce::roundToInt(v * 100)) + "%"; }).withValueFromStringFunction([=](const S& s) { return s.trim().equalsIgnoreCase("newest") ? 1.0f : s.trim().equalsIgnoreCase("oldest") ? 0.0f : num(s) / 100; });
	auto f = [&](const char* id, const char* n, R r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), n, r, def, a)); };
	auto m = [&](const char* id, const char* n, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), n, juce::StringArray { "Latch", "Momentary" }, def)); };
	auto b = [&](const char* id, const char* n) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), n, false)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("position", "Position", { 0, 1 }, 0, ab); f("warp", "Warp", { 0, 1 }, .5f, wp); f("pitch", "Pitch", { -24, 24 }, 0, st); f("refresh", "Refresh", { 0, 1 }, .5f, rf); f("quant", "Quant", { 0, 1 }, .5f, qn); f("input", "In", { -18, 18 }, 0, db); f("drywet", "Dry/Wet", { 0, 1 }, 1, pct); f("level", "Level", { -24, 6 }, 0, db);
	b("freeze", "Freeze"); m("freezemode", "Freeze Mode", 0); b("glitch", "Glitch"); m("glitchmode", "Glitch Mode", 1); b("scrub", "Scrub"); f("speed", "Speed", { -2, 2 }, 1, sp); f("scan", "Scan", { 0, 1 }, 1, sc); m("scrubmode", "Scrub Mode", 0);
	return l;
}

SpectralProcessor::SpectralProcessor()
	: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Spectral", layout()), snapshots(apvts, { "freeze", "glitch", "scrub", "speed", "scan", "freezemode", "glitchmode", "scrubmode" })
{
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
	startTimerHz(5);
}

bool SpectralProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto st = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet();
	return l.getMainOutputChannelSet() == st && (in == st || in == juce::AudioChannelSet::mono());
}

cexspec::Settings SpectralProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); };
	cexspec::Settings s; s.position = v(0); s.warp = v(1); s.pitch = v(2); s.refresh = v(3); s.quant = v(4); s.input = v(5); s.mix = v(6); s.level = v(7); s.freeze = v(8) > .5; s.glitch = v(9) > .5; s.scrub = v(10) > .5; s.speed = v(11); s.scan = v(12); return s;
}

// ---------------------------------------------------------------- quello che resta fermo
bool SpectralProcessor::heldNow(cexspec::Spectra& q) const { for (int i = 0; ready && i < 4; ++i) { if (engine.copy(q)) return true; if (! engine.holdsSpectra()) break; juce::Thread::sleep(3); } return false; }
bool SpectralProcessor::heldNow(Sound& s) const { for (int i = 0; ready && i < 4; ++i) { if (engine.copy(s.l, s.r)) { s.rate = engine.baseRate(); return ! s.l.empty(); } if (! engine.holdsSound()) break; juce::Thread::sleep(3); } return false; }
void SpectralProcessor::hand()
{
	if (! ready) return; cexspec::Spectra q; std::unique_ptr<cexspec::Reel> r; const double to = base.load();
	{ const juce::ScopedLock l(keep); q = spectra; if (! sound.l.empty()) { r = std::make_unique<cexspec::Reel>(to); r->record(cexspec::resample(sound.l, sound.rate, to), cexspec::resample(sound.r, sound.rate, to)); } }
	cexspec::retune(q, to); if (q.empty() && ! r) return; const juce::SpinLock::ScopedLockType l(handLock); std::swap(handed, q); std::swap(handedReel, r); fresh.store(true, std::memory_order_release);
}
void SpectralProcessor::timerCallback() { const auto s = settings(); const juce::ScopedLock l(keep); if (! s.freeze) spectra = {}; if (! s.scrub) sound = {}; }

// ---------------------------------------------------------------- audio
void SpectralProcessor::prepareToPlay(double r, int)
{
	// alcune DAW ripreparano il plug-in a ogni avvio: quello che e' fermo si conserva
	const auto s = settings(); { cexspec::Spectra q; Sound w; const bool a = s.freeze && heldNow(q), b = s.scrub && heldNow(w); const juce::ScopedLock l(keep); if (a) spectra = std::move(q); if (b) sound = std::move(w); if (! s.freeze) spectra = {}; if (! s.scrub) sound = {}; }
	{ const juce::SpinLock::ScopedLockType l(handLock); fresh = false; handed = {}; handedReel.reset(); }
	engine.prepare(r); base = engine.baseRate(); ready = true; setLatencySamples(engine.latency()); for (auto& m : meter) m = 0.0f;
	hand(); if (fresh.load()) { const juce::SpinLock::ScopedLockType l(handLock); engine.take(handed); engine.take(handedReel); fresh = false; }
	engine.set(s); const juce::SpinLock::ScopedLockType l(viewLock); shared = engine.view;
}

void SpectralProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; midi.clear();
	const int n = buf.getNumSamples();
	if (n == 0 || buf.getNumChannels() < 2) return;
	if (fresh.load(std::memory_order_acquire)) if (const juce::SpinLock::ScopedTryLockType l(handLock); l.isLocked()) { engine.take(handed); engine.take(handedReel); fresh = false; }
	engine.set(settings());
	if (getMainBusNumInputChannels() < 2) buf.copyFrom(1, 0, buf, 0, 0, n);
	engine.process(buf.getWritePointer(0), buf.getWritePointer(1), n); for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);

	const float pk[] { (float) engine.peakIn, (float) engine.peakOut[0], (float) engine.peakOut[1] }; engine.peakIn = engine.peakOut[0] = engine.peakOut[1] = 0;
	const float fall = std::exp(-(float) n / (float) (.3 * getSampleRate())); for (size_t i = 0; i < 3; ++i) meter[i].store(juce::jmax(pk[i], meter[i].load() * fall));
	if (const juce::SpinLock::ScopedTryLockType l(viewLock); l.isLocked()) shared = engine.view;
}

// ---------------------------------------------------------------- stato: con Freeze e Scrub accesi c'e' anche quello che tengono fermo
void SpectralProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr); const auto s = settings();
	if (s.freeze) {
		cexspec::Spectra q; if (! heldNow(q)) { const juce::ScopedLock l(keep); q = spectra; }
		if (! q.empty()) { juce::MemoryBlock m; for (const auto& v : q.mag) m.append(v.data(), v.size() * sizeof(float)); for (const auto& v : q.turn) m.append(v.data(), v.size() * sizeof(uint16_t)); juce::ValueTree c("SPECTRA"); c.setProperty("rate", q.rate, nullptr); c.setProperty("rows", (int) q.mag[0].size(), nullptr); c.setProperty("data", m.toBase64Encoding(), nullptr); t.appendChild(c, nullptr); }
	}
	if (s.scrub) {
		Sound w; if (! heldNow(w)) { const juce::ScopedLock l(keep); w = sound; }
		if (! w.l.empty()) {
			juce::MemoryBlock m; { std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::MemoryOutputStream>(m, false); juce::FlacAudioFormat f; if (const auto wr = f.createWriterFor(out, juce::AudioFormatWriterOptions().withSampleRate(w.rate).withNumChannels(2).withBitsPerSample(24))) { const float* c[] { w.l.data(), w.r.data() }; wr->writeFromFloatArrays(c, 2, (int) w.l.size()); } }
			juce::ValueTree c("SOUND"); c.setProperty("flac", m.toBase64Encoding(), nullptr); t.appendChild(c, nullptr);
		}
	}
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void SpectralProcessor::setStateInformation(const void* data, int bytes)
{
	const auto x = getXmlFromBinary(data, bytes);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	cexspec::Spectra q; Sound s; juce::MemoryBlock m;
	if (const auto c = t.getChildWithName("SPECTRA"); c.isValid() && (int) c.getProperty("rows") == Engine::kRows && (double) c.getProperty("rate") > 1000 && m.fromBase64Encoding(c.getProperty("data").toString()) && m.getSize() == (size_t) Engine::kRows * 20) {
		const char* p = (const char*) m.getData(); q.rate = c.getProperty("rate"); bool ok = true;
		for (auto& v : q.mag) { v.resize(Engine::kRows); std::memcpy(v.data(), p, Engine::kRows * sizeof(float)); p += Engine::kRows * sizeof(float); for (const float a : v) ok = ok && std::abs(a) < 1e10f; } for (auto& v : q.turn) { v.resize(Engine::kRows); std::memcpy(v.data(), p, Engine::kRows * sizeof(uint16_t)); p += Engine::kRows * sizeof(uint16_t); } if (! ok) q = {};
	}
	if (const auto c = t.getChildWithName("SOUND"); c.isValid() && m.fromBase64Encoding(c.getProperty("flac").toString())) {
		juce::FlacAudioFormat f; const std::unique_ptr<juce::AudioFormatReader> r(f.createReaderFor(new juce::MemoryInputStream(m, false), true));
		if (r != nullptr && r->sampleRate >= 1000 && r->lengthInSamples > 0) { const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) Tape::kFrames * Tape::kHop * 2); juce::AudioBuffer<float> b(2, n); if (r->read(&b, 0, n, 0, true, true)) { s.rate = r->sampleRate; s.l.assign(b.getReadPointer(0), b.getReadPointer(0) + n); s.r.assign(b.getReadPointer(1), b.getReadPointer(1) + n); } }
	}
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	{ const juce::ScopedLock l(keep); spectra = std::move(q); sound = std::move(s); }
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); hand();
}

juce::AudioProcessorEditor* SpectralProcessor::createEditor() { return new SpectralEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SpectralProcessor(); }
