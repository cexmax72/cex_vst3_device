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
	p.f("position", "Position", u, 0, frame); p.c("bank", "Bank", { "Basic", "Harmonic", "Formant", "PWM", "User" }, 0); p.f("fade", "Fade", { 0, 2000, 0, .4f }, 50, time()); p.f("stretch", "Stretch", { -1, 1 }, 0, sg); p.f("smear", "Smear", u, 0, pct()); p.f("wave", "Wave", u, 1, pct()); p.f("sub", "Sub", u, 0, pct()); p.f("level", "Level", { -48, 6 }, -6, db);
	p.c("warp", "Warp", { "Off", "FM", "PW", "Sync", "Fold" }, 0); p.f("amount", "Amount", u, 0, pct()); p.i("ratio", "Ratio", 1, 8, 1, st("x", "", false)); p.c("unison", "Unison", { "1", "2", "4" }, 0); p.f("detune", "Detune", { 0, 50 }, 15, cents); p.f("width", "Width", u, .7f, pct()); p.f("offset", "Offset", u, .1f, pct());
	p.f("attack", "Attack", expo(1, 5000), 2, time()); p.f("decay", "Decay", expo(5, 8000), 300, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 400, time()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2);
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.f("velo", "Velo", u, .5f, pct());
	Start s; s.attack = 2; s.decay = 300; s.lfo = .3f; s.lfoDiv = 10; add(l, kDests, {}, s); return l;      // come il device: nessuna modulazione collegata
}

TableOscProcessor::TableOscProcessor()
	: Instrument("TableOsc", layout()), Thread("TableOsc tables"), tables((size_t) cextab::kTotal)
{
	for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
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
	auto* p = apvts.getParameter("bank"); p->beginChangeGesture(); p->setValueNotifyingHost(1); p->endChangeGesture(); changed(); return true;
}

// ---------------------------------------------------------------- audio
void TableOscProcessor::prepareToPlay(double r, int)
{
	const juce::ScopedLock l(buildLock); if (stale()) { const int p = pending.exchange(-1); build(p >= 0 ? p : 1 - latest); }
	if (const int p = pending.exchange(-1); p >= 0) synth->choose(p, pendingFrames.load()); synth->prepare(r, tables.data()); spare = true; restart();
}

// ---------------------------------------------------------------- nello stato anche i fotogrammi dell'utente
void TableOscProcessor::saveMore(juce::ValueTree& t)
{
	std::vector<float> u; S name; { const juce::ScopedLock l(userLock); u = user; name = userName; }
	if (! u.empty()) {
		float pk = 0; for (const float v : u) pk = juce::jmax(pk, std::abs(v)); if (pk > 1) for (auto& v : u) v /= pk;      // il livello non conta: ogni fotogramma e' portato allo stesso picco
		juce::MemoryBlock m; { std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::MemoryOutputStream>(m, false); juce::FlacAudioFormat f; if (const auto w = f.createWriterFor(out, juce::AudioFormatWriterOptions().withSampleRate(48000).withNumChannels(1).withBitsPerSample(24))) { const float* c[] { u.data() }; w->writeFromFloatArrays(c, 1, (int) u.size()); } }
		juce::ValueTree c("WAV"); c.setProperty("name", name, nullptr); c.setProperty("flac", m.toBase64Encoding(), nullptr); t.appendChild(c, nullptr);
	}
}
void TableOscProcessor::loadMore(const juce::ValueTree& t)
{
	std::vector<float> u; S name; juce::MemoryBlock m;
	if (const auto c = t.getChildWithName("WAV"); c.isValid() && m.fromBase64Encoding(c.getProperty("flac").toString())) {
		juce::FlacAudioFormat f; const std::unique_ptr<juce::AudioFormatReader> r(f.createReaderFor(new juce::MemoryInputStream(m, false), true)); name = c.getProperty("name").toString();
		if (r != nullptr && r->lengthInSamples >= cextab::N) { const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) cextab::kFrameRow) / cextab::N * cextab::N; juce::AudioBuffer<float> b(1, n); if (r->read(&b, 0, n, 0, true, false)) u.assign(b.getReadPointer(0), b.getReadPointer(0) + n); }
	}
	{ const juce::ScopedLock l(userLock); user = std::move(u); userName = name; ++userTurn; }
}

juce::AudioProcessorEditor* TableOscProcessor::createEditor() { return new TableOscEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TableOscProcessor(); }
