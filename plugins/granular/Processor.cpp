#include "Processor.h"
#include "Editor.h"

namespace {
constexpr const char* kIds[] { "position", "size", "pitch", "density", "texture", "drywet", "spread", "feedback", "reverb", "input", "level", "mode", "freeze", "sync", "lofi", "peak", "rndpos", "rndpitch", "scale", "window" };
constexpr double kMost = 20;      // secondi letti al massimo da un file
}

juce::AudioProcessorValueTreeState::ParameterLayout GranularProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using IA = juce::AudioParameterIntAttributes; using S = juce::String; using R = juce::NormalisableRange<float>;
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100.0f)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100.0f; });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { const S n(v, 1); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + " dB"; });
	const auto st = FA().withLabel("st").withStringFromValueFunction([](float v, int) { const float w = std::round(v * 100) / 100; const bool whole = std::abs(w - std::round(w)) < .005f; return (w > .004f ? "+" : "") + (whole ? S(juce::roundToInt(w)) : S(w, 2)) + " st"; });
	const auto pm = IA().withLabel("st").withStringFromValueFunction([](int v, int) { return S::fromUTF8("\xc2\xb1") + S(v) + " st"; }).withValueFromStringFunction([](const S& s) { return s.retainCharacters("0123456789").getIntValue(); });
	auto f = [&](const char* id, const char* n, R r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), n, r, def, a)); };
	auto c = [&](const char* id, const char* n, const juce::StringArray& o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), n, o, def)); };
	auto b = [&](const char* id, const char* n) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), n, false)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("position", "Position", { 0, 1 }, .3f, pct); f("size", "Size", { 0, 1 }, .55f, pct); f("pitch", "Pitch", { -24, 24 }, 0, st); f("density", "Density", { 0, 1 }, .78f, pct); f("texture", "Texture", { 0, 1 }, .5f, pct); f("drywet", "Dry/Wet", { 0, 1 }, .7f, pct); f("spread", "Spread", { 0, 1 }, .6f, pct); f("feedback", "Feedback", { 0, 1 }, .25f, pct);
	f("reverb", "Reverb", { 0, 1 }, .3f, pct); f("input", "In", { -18, 18 }, 0, db); f("level", "Level", { -24, 6 }, 0, db); c("mode", "Mode", { "Granular", "Stretch", "Looping", "Spectral" }, 0); b("freeze", "Freeze"); b("trig", "Trig"); c("sync", "Sync", { "Free", "1/4", "1/8", "1/16", "1/32" }, 0); b("lofi", "Lo-fi");
	b("peak", "Peak Freeze"); f("rndpos", "Rnd Pos", { 0, 1 }, 0, pct); l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID("rndpitch", 1), "Rnd Pitch", 0, 24, 0, pm)); c("scale", "Scale", { "Off", "Major", "Minor", "Penta", "Fifths", "Octave" }, 0); c("window", "Window", { "Round", "Ramps" }, 0); f("reverse", "Reverse", { 0, 1 }, 0, pct);
	return l;
}

GranularProcessor::GranularProcessor()
	: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Granular", layout()), snapshots(apvts, { "freeze", "trig" })
{
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
	apvts.addParameterListener("trig", this); startTimerHz(5);
}
GranularProcessor::~GranularProcessor() { stopTimer(); apvts.removeParameterListener("trig", this); }

bool GranularProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto st = juce::AudioChannelSet::stereo(); const auto in = l.getMainInputChannelSet();
	return l.getMainOutputChannelSet() == st && (in == st || in == juce::AudioChannelSet::mono());
}

cexgran::Settings GranularProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cexgran::Settings s;
	s.position = v(0); s.size = v(1); s.pitch = v(2); s.density = v(3); s.texture = v(4); s.mix = v(5); s.spread = v(6); s.feedback = v(7); s.reverb = v(8); s.input = v(9); s.level = v(10);
	s.mode = juce::jlimit(0, 3, k(11)); s.freeze = v(12) > .5; s.sync = juce::jlimit(0, 4, k(13)); s.lofi = v(14) > .5; s.peak = v(15) > .5; s.rndPos = v(16); s.rndPitch = v(17); s.scale = juce::jlimit(0, 5, k(18)); s.ramps = v(19) > .5; s.reverse = apvts.getRawParameterValue("reverse")->load(std::memory_order_relaxed);
	return s;
}

double GranularProcessor::getTailLengthSeconds() const { const auto s = settings(); return s.freeze ? 60.0 : (s.lofi ? 20.0 : 8.0) + 30 * s.feedback * s.feedback; }

// ---------------------------------------------------------------- il suono fermo
bool GranularProcessor::frozenNow(Sound& s) const
{
	cexgran::Clip c; bool ok = false; for (int i = 0; i < 4 && ! ok; ++i) { ok = engine.copyFrozen(c); if (! ok && engine.holding.load()) juce::Thread::sleep(3); else if (! ok) break; }
	if (! ok) return false; s.rate = engine.baseRate(); s.l.resize(c.l.size()); s.r.resize(c.r.size()); for (size_t i = 0; i < c.l.size(); ++i) { s.l[i] = (float) c.l[i] / 32768; s.r[i] = (float) c.r[i] / 32768; } return true;
}
void GranularProcessor::hand()
{
	cexgran::Clip c; { const juce::ScopedLock l(keep); if (sound.l.empty() || size.load() == 0 || ! cexgran::makeClip(sound.l, sound.r, sound.rate, base.load(), size.load(), c)) return; }
	const juce::SpinLock::ScopedLockType l(handLock); std::swap(handed, c); fresh.store(true, std::memory_order_release);
}
juce::String GranularProcessor::loadSound(const juce::File& file)
{
	const auto s = settings(); if (! s.keepsSound()) return s.mode == cexgran::Spectral ? "Not in Spectral" : "Not in Lo-fi";
	juce::AudioFormatManager fm; fm.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(file)); if (r == nullptr || r->sampleRate < 1000) return "Cannot read";
	const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) (4.1 * r->sampleRate)); if (n < .01 * r->sampleRate) return "Too short";
	juce::AudioBuffer<float> b(2, n); if (! r->read(&b, 0, n, 0, true, true)) return "Cannot read"; if (r->numChannels == 1) b.copyFrom(1, 0, b, 0, 0, n);
	{ const juce::ScopedLock l(keep); sound.rate = r->sampleRate; sound.l.assign(b.getReadPointer(0), b.getReadPointer(0) + n); sound.r.assign(b.getReadPointer(1), b.getReadPointer(1) + n); for (auto* v : { &sound.l, &sound.r }) for (auto& x : *v) if (! std::isfinite(x)) x = 0; name = file.getFileName(); }
	if (! s.freeze) { auto* p = apvts.getParameter("freeze"); p->beginChangeGesture(); p->setValueNotifyingHost(1); p->endChangeGesture(); }
	hand(); return {};
}
juce::String GranularProcessor::saveSound(const juce::File& to)
{
	Sound s; if (! frozenNow(s)) return "Freeze first"; const auto file = to.hasFileExtension("wav") ? to : to.withFileExtension("wav"); juce::TemporaryFile temp(file);
	{
		std::unique_ptr<juce::OutputStream> out(temp.getFile().createOutputStream()); if (out == nullptr) return "Cannot write"; juce::WavAudioFormat w; const auto writer = w.createWriterFor(out, juce::AudioFormatWriterOptions().withSampleRate(s.rate).withNumChannels(2).withBitsPerSample(16)); if (writer == nullptr) return "Cannot write";
		const float* c[] { s.l.data(), s.r.data() }; if (! writer->writeFromFloatArrays(c, 2, (int) s.l.size())) return "Cannot write";
	}
	if (! temp.overwriteTargetFileWithTemporary()) return "Cannot write"; const juce::ScopedLock l(keep); sound = s; name = file.getFileName(); return {};
}
void GranularProcessor::timerCallback()
{
	// senza Freeze si registra sopra: il suono caricato non serve piu'
	if (src[12]->load() < .5f) { const juce::ScopedLock l(keep); if (! sound.l.empty() || name.isNotEmpty()) { sound = {}; name.clear(); } }
}

// ---------------------------------------------------------------- audio
void GranularProcessor::prepareToPlay(double r, int)
{
	// alcune DAW ripreparano il plug-in a ogni avvio: il suono fermo si conserva
	if (Sound s; settings().freeze && size.load() > 0 && frozenNow(s)) { const juce::ScopedLock l(keep); sound = std::move(s); }
	{ const juce::SpinLock::ScopedLockType l(handLock); fresh = false; }
	engine.prepare(r); base = engine.baseRate(); size = engine.memory(); setLatencySamples(engine.latency()); seen = clicks.load(); for (auto& m : meter) m = 0.0f;
	const auto s = settings(); if (s.freeze) hand();
	if (fresh.load()) { const juce::SpinLock::ScopedLockType l(handLock); engine.take(handed); fresh = false; }
	engine.set(s); const juce::SpinLock::ScopedLockType l(viewLock); shared = engine.view;
}

void GranularProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; midi.clear();
	const int n = buf.getNumSamples();
	if (n == 0 || buf.getNumChannels() < 2) return;
	cexgran::Clock clock; if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) { if (const auto b = p->getBpm(); b.hasValue() && *b > 0) clock.bpm = *b; if (const auto q = p->getPpqPosition(); q.hasValue()) { clock.ppq = *q; clock.playing = p->getIsPlaying(); } }
	if (fresh.load(std::memory_order_acquire)) if (const juce::SpinLock::ScopedTryLockType l(handLock); l.isLocked()) { engine.take(handed); fresh = false; }
	engine.set(settings()); if (const auto c = clicks.load(); c != seen) { seen = c; engine.trigger(); }
	if (getMainBusNumInputChannels() < 2) buf.copyFrom(1, 0, buf, 0, 0, n);
	engine.process(buf.getWritePointer(0), buf.getWritePointer(1), n, clock); for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);

	const float pk[] { (float) engine.peakIn, (float) engine.peakOut[0], (float) engine.peakOut[1] }; engine.peakIn = engine.peakOut[0] = engine.peakOut[1] = 0;
	const float fall = std::exp(-(float) n / (float) (.3 * getSampleRate())); for (size_t i = 0; i < 3; ++i) meter[i].store(juce::jmax(pk[i], meter[i].load() * fall)); hits.store(engine.triggers, std::memory_order_relaxed);
	if (const juce::SpinLock::ScopedTryLockType l(viewLock); l.isLocked()) shared = engine.view;
}

// ---------------------------------------------------------------- stato: con Freeze acceso dentro c'e' anche il suono
void GranularProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr);
	if (settings().freeze) {
		Sound s; const bool live = frozenNow(s); const juce::ScopedLock l(keep); if (! live) s = sound;
		if (! s.l.empty()) {
			juce::MemoryBlock m; { std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::MemoryOutputStream>(m, false); juce::FlacAudioFormat f; if (const auto w = f.createWriterFor(out, juce::AudioFormatWriterOptions().withSampleRate(s.rate).withNumChannels(2).withBitsPerSample(16))) { const float* c[] { s.l.data(), s.r.data() }; w->writeFromFloatArrays(c, 2, (int) s.l.size()); } }
			juce::ValueTree c("SOUND"); c.setProperty("name", name, nullptr); c.setProperty("flac", m.toBase64Encoding(), nullptr); t.appendChild(c, nullptr);
		}
	}
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void GranularProcessor::setStateInformation(const void* data, int bytes)
{
	const auto x = getXmlFromBinary(data, bytes);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	Sound s; const auto c = t.getChildWithName("SOUND");
	if (juce::MemoryBlock m; c.isValid() && m.fromBase64Encoding(c.getProperty("flac").toString())) {
		juce::FlacAudioFormat f; const std::unique_ptr<juce::AudioFormatReader> r(f.createReaderFor(new juce::MemoryInputStream(m, false), true));
		if (r != nullptr && r->sampleRate >= 1000 && r->lengthInSamples > 0) { const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) (kMost * r->sampleRate)); juce::AudioBuffer<float> b(2, n); if (r->read(&b, 0, n, 0, true, true)) { s.rate = r->sampleRate; s.l.assign(b.getReadPointer(0), b.getReadPointer(0) + n); s.r.assign(b.getReadPointer(1), b.getReadPointer(1) + n); } }
	}
	{ const juce::ScopedLock l(keep); sound = std::move(s); name = c.getProperty("name").toString(); }
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); hand();
}

juce::AudioProcessorEditor* GranularProcessor::createEditor() { return new GranularEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GranularProcessor(); }
