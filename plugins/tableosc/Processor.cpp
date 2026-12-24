#include "Processor.h"
#include "Editor.h"
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "bank", "position", "fade", "stretch", "smear", "warp", "amount", "ratio", "unison", "detune", "width", "offset", "attack", "decay", "sustain", "release", "voices", "transp", "fine", "glide", "bend", "wave", "sub", "velo", "level" };
const juce::StringArray kDests { "Position", "Amount", "Ratio", "Detune", "Width", "Pitch", "Wave", "Sub", "Level" };
}

juce::AudioProcessorValueTreeState::ParameterLayout TableOscProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }; const auto cents = FA().withLabel("ct").withStringFromValueFunction([](float v, int) { return S(v, 1) + " ct"; }).withValueFromStringFunction(number);
	const auto frame = FA().withStringFromValueFunction([](float v, int) { return S(1 + v * 63, 1) + " / 64"; }).withValueFromStringFunction([](const S& s) { return (number(s.upToFirstOccurrenceOf("/", false, false)) - 1) / 63; }), sg = FA().withStringFromValueFunction([](float v, int) { return signedText(v, 2); }).withValueFromStringFunction(number), db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number);
	const auto st = [](const char* before, const char* unit, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + unit; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("position", "Position", u, .35f, frame); p.c("bank", "Bank", { "Basic", "Harmonic", "Formant", "PWM", "User" }, 0); p.f("fade", "Fade", { 0, 2000, 0, .4f }, 50, time()); p.f("stretch", "Stretch", { -1, 1 }, 0, sg); p.f("smear", "Smear", u, 0, pct()); p.f("wave", "Wave", u, 1, pct()); p.f("sub", "Sub", u, 0, pct()); p.f("level", "Level", { -48, 6 }, -6, db);
	p.c("warp", "Warp", { "Off", "FM", "PW", "Sync", "Fold" }, 0); p.f("amount", "Amount", u, 0, pct()); p.i("ratio", "Ratio", 1, 8, 2, st("x", "", false)); p.c("unison", "Unison", { "1", "2", "4" }, 0); p.f("detune", "Detune", { 0, 50 }, 10, cents); p.f("width", "Width", u, .7f, pct()); p.f("offset", "Offset", u, 0, pct());
	p.f("attack", "Attack", expo(1, 5000), 2, time()); p.f("decay", "Decay", expo(5, 8000), 300, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 400, time()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2);
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.f("velo", "Velo", u, .5f, pct());
	add(l, kDests, { cexmod::kEnv, cextab::dPosition, .3 }); return l;
}

TableOscProcessor::TableOscProcessor()
	: AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), Thread("TableOsc tables"), apvts(*this, nullptr, "TableOsc", layout()), snapshots(apvts, {}), tables((size_t) cextab::kTotal), mods(apvts)
{
	for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
	for (int m = 0; m < cexmod::kMods; ++m) keys[(size_t) m] = firstKeys(m);
	shown = std::make_shared<cextab::View>(); startThread(Priority::low);
}
TableOscProcessor::~TableOscProcessor() { stopThread(3000); }

cextab::Settings TableOscProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cextab::Settings s; s.pos = v(1); s.fade = v(2); s.warp = k(5); s.amount = v(6); s.ratio = k(7); s.unison = 1 << k(8); s.detune = v(9); s.width = v(10); s.offset = v(11); s.attack = v(12); s.decay = v(13); s.sustain = v(14); s.release = v(15); s.voices = 1 << k(16); s.transp = k(17); s.fine = k(18); s.glide = v(19); s.bend = k(20); s.wave = v(21); s.sub = v(22); s.velo = v(23); s.level = v(24); mods.read(s.mod); return s;
}

// ---------------------------------------------------------------- le tabelle, fuori dal thread audio
cextab::Recipe TableOscProcessor::wanted() const { return { juce::roundToInt(src[0]->load()), src[3]->load(), src[4]->load() }; }
bool TableOscProcessor::stale() const { return ! (wanted() == made) || (made.bank == 4 && madeUser != userTurn.load()); }
void TableOscProcessor::build(int set)
{
	const auto q = wanted(); std::vector<cextab::Spectrum> f; int turn;
	{ std::vector<float> u; { const juce::ScopedLock l(userLock); turn = userTurn.load(); if (q.bank == 4) u = user; } if (q.bank < 4) f = cextab::builtIn(q.bank); else for (size_t i = 0; i + cextab::N <= u.size(); i += cextab::N) f.push_back(cextab::fromTime(u.data() + i)); }
	if (f.empty()) { f.resize(1); cextab::harm(f[0], 1, 0, 1); }
	auto v = std::make_shared<cextab::View>(); cextab::write(f, q, tables.data() + (size_t) set * cextab::kSet, *v); made = q; madeUser = turn; latest = set; pendingFrames = v->frames; pending.store(set, std::memory_order_release); const juce::ScopedLock l(userLock); shown = v;
}
void TableOscProcessor::run()
{
	while (! threadShouldExit()) {
		wait(20); if (made.bank < 0) continue; const juce::ScopedLock l(buildLock); if (! stale()) continue;
		// il banco non ancora preso dal motore si puo' riscrivere; altrimenti si aspetta che l'altro abbia finito di sfumare
		if (const int p = pending.exchange(-1); p >= 0) build(p); else if (spare.load(std::memory_order_acquire) || juce::Time::getMillisecondCounter() - lastBlock.load() > 400) { spare = false; build(1 - latest); }
	}
}
bool TableOscProcessor::load(const juce::File& f)
{
	juce::AudioFormatManager m; m.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(m.createReaderFor(f)); if (r == nullptr || r->lengthInSamples < 2) return false;
	const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) (cextab::N * 4096)); juce::AudioBuffer<float> b(1, n); if (! r->read(&b, 0, n, 0, true, false)) return false; std::vector<float> x(b.getReadPointer(0), b.getReadPointer(0) + n); for (auto& v : x) if (! std::isfinite(v)) v = 0;
	auto g = cextab::framesOf(x); if (g.empty()) return false; { const juce::ScopedLock l(userLock); user = std::move(g); userName = f.getFileNameWithoutExtension(); ++userTurn; }
	auto* p = apvts.getParameter("bank"); p->beginChangeGesture(); p->setValueNotifyingHost(1); p->endChangeGesture(); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); return true;
}

// ---------------------------------------------------------------- audio
void TableOscProcessor::prepareToPlay(double r, int)
{
	const juce::ScopedLock l(buildLock); if (stale()) { const int p = pending.exchange(-1); build(p >= 0 ? p : 1 - latest); }
	if (const int p = pending.exchange(-1); p >= 0) synth->choose(p, pendingFrames.load()); synth->prepare(r, tables.data()); spare = true; keysNew = true; beat = 0; for (auto& m : meter) m = 0.0f;
}
void TableOscProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); lastBlock = juce::Time::getMillisecondCounter(); if (n == 0 || buf.getNumChannels() < 2) { midi.clear(); return; }
	if (pending.load() >= 0) spare = false;
	if (const int p = pending.exchange(-1, std::memory_order_acquire); p >= 0) { synth->choose(p, pendingFrames.load()); }
	if (keysNew.load(std::memory_order_acquire)) if (const juce::SpinLock::ScopedTryLockType l(keyLock); l.isLocked()) { synth->keys() = keys; keysNew = false; }
	now = settings(); cexmod::Clock c; const double sr = getSampleRate(); c.beat = beat;
	if (auto* h = getPlayHead()) if (const auto i = h->getPosition()) {
		c.bps = juce::jlimit(5.0, 999.0, i->getBpm().orFallback(120.0)) / 60; if (const auto t = i->getTimeSignature()) c.perBar = juce::jmax(.25, 4.0 * t->numerator / juce::jmax(1, t->denominator)); if (i->getIsPlaying()) if (const auto q = i->getPpqPosition()) { c.beat = *q; if (const auto b = i->getPpqPositionOfLastBarStart()) c.bar = *b; else c.bar = std::floor(*q / c.perBar) * c.perBar; } else c.bar = std::floor(c.beat / c.perBar) * c.perBar; else c.bar = std::floor(c.beat / c.perBar) * c.perBar;
	} else c.bar = std::floor(c.beat / c.perBar) * c.perBar;
	auto* l = buf.getWritePointer(0); auto* r = buf.getWritePointer(1); int at = 0; const auto until = [&](int to) { if (to <= at) return; synth->process(l + at, r + at, to - at, now, c); c.beat += c.bps / sr * (to - at); if (c.beat >= c.bar + c.perBar) c.bar += c.perBar; at = to; };
	for (const auto m : midi) {
		until(juce::jlimit(0, n, m.samplePosition)); const auto e = m.getMessage();
		if (e.isNoteOn()) synth->note(e.getNoteNumber(), e.getFloatVelocity(), now, c); else if (e.isNoteOff()) synth->note(e.getNoteNumber(), 0, now, c); else if (e.isPitchWheel()) synth->setBend(juce::jlimit(-1.0, 1.0, (e.getPitchWheelValue() - 8192) / 8191.0)); else if (e.isControllerOfType(1)) synth->setWheel(e.getControllerValue() / 127.0); else if (e.isSustainPedalOn()) synth->pedal(true); else if (e.isSustainPedalOff()) synth->pedal(false); else if (e.isAllNotesOff()) synth->allOff(false); else if (e.isAllSoundOff()) synth->allOff(true);
	}
	until(n); midi.clear(); beat = c.beat; for (int ch = 2; ch < buf.getNumChannels(); ++ch) buf.clear(ch, 0, n); if (synth->settled()) spare.store(true, std::memory_order_release);
	const float pk[] { (float) synth->peakL, (float) synth->peakR }; synth->peakL = synth->peakR = 0; const float fall = std::exp(-(float) n / (float) (.3 * sr)); for (size_t i = 0; i < 2; ++i) meter[i].store(juce::jmax(pk[i], meter[i].load() * fall));
	if (const juce::SpinLock::ScopedTryLockType v(viewLock); v.isLocked()) shared = synth->view;
}

// ---------------------------------------------------------------- stato: parametri, snapshot, punti di Keyframe, fotogrammi dell'utente
void TableOscProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr); t.appendChild(toTree(keyframes()), nullptr);
	std::vector<float> u; S name; { const juce::ScopedLock l(userLock); u = user; name = userName; }
	if (! u.empty()) {
		float pk = 0; for (const float v : u) pk = juce::jmax(pk, std::abs(v)); if (pk > 1) for (auto& v : u) v /= pk;      // il livello non conta: ogni fotogramma e' portato allo stesso picco
		juce::MemoryBlock m; { std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::MemoryOutputStream>(m, false); juce::FlacAudioFormat f; if (const auto w = f.createWriterFor(out, juce::AudioFormatWriterOptions().withSampleRate(48000).withNumChannels(1).withBitsPerSample(24))) { const float* c[] { u.data() }; w->writeFromFloatArrays(c, 1, (int) u.size()); } }
		juce::ValueTree c("WAV"); c.setProperty("name", name, nullptr); c.setProperty("flac", m.toBase64Encoding(), nullptr); t.appendChild(c, nullptr);
	}
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void TableOscProcessor::setStateInformation(const void* data, int bytes)
{
	const auto x = getXmlFromBinary(data, bytes); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
	std::vector<float> u; S name; juce::MemoryBlock m;
	if (const auto c = t.getChildWithName("WAV"); c.isValid() && m.fromBase64Encoding(c.getProperty("flac").toString())) {
		juce::FlacAudioFormat f; const std::unique_ptr<juce::AudioFormatReader> r(f.createReaderFor(new juce::MemoryInputStream(m, false), true)); name = c.getProperty("name").toString();
		if (r != nullptr && r->lengthInSamples >= cextab::N) { const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) cextab::kFrameRow) / cextab::N * cextab::N; juce::AudioBuffer<float> b(1, n); if (r->read(&b, 0, n, 0, true, false)) u.assign(b.getReadPointer(0), b.getReadPointer(0) + n); }
	}
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	{ const juce::ScopedLock l(userLock); user = std::move(u); userName = name; ++userTurn; }
	auto k = keyframes(); fromTree(t.getChildWithName("KEYFRAMES"), k); { const juce::SpinLock::ScopedLockType l(keyLock); keys = k; } keysNew = true;
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS")); editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
}

juce::AudioProcessorEditor* TableOscProcessor::createEditor() { return new TableOscEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TableOscProcessor(); }
