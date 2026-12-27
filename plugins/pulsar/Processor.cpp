#include "Processor.h"
#include "Editor.h"
#include <juce_audio_formats/juce_audio_formats.h>
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "wave", "envelope", "cycles", "skew", "warp", "overlap", "vowel", "tone", "freq1", "freq2", "freq3", "shift", "level1", "level2", "level3", "spread", "pan1", "pan2", "pan3", "track", "detune", "train", "rate", "sync", "div", "sweep", "time", "jitter", "freeze", "burst", "rest", "random", "channel", "attack", "decay", "sustain", "release", "voices", "transp", "fine", "glide", "bend", "velo", "level" };
const juce::StringArray kDests { "Shift", "Spread", "Vowel", "Cycles", "Overlap", "Bend", "Rate", "Random", "Pitch", "Level" }, kVow { "A", "E", "I", "O", "U" };
S vowelText(float v, int) { if (v < .05f) return "dials"; const int k = juce::jlimit(1, 5, juce::roundToInt(v)); return kVow[k - 1] + (std::abs(v - (float) k) >= .05f ? " " + S(v, 1) : S()); }
float vowelOf(const S& s) { const auto t = s.trim(); if (t.startsWithIgnoreCase("d")) return 0; if (t.containsAnyOf("0123456789")) return number(t); const int k = kVow.indexOf(t.substring(0, 1), true); return k < 0 ? 0 : (float) (k + 1); }
S panText(float v, int) { const int p = juce::roundToInt(v * 100); return p == 0 ? S("C") : (p < 0 ? "L " : "R ") + S(std::abs(p)); }
float panOf(const S& s) { const float v = std::abs(number(s)) / 100; return s.trim().startsWithIgnoreCase("L") || s.contains("-") ? -v : v; }
}

juce::AudioProcessorValueTreeState::ParameterLayout PulsarProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }, w { -1, 1 };
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number), oct = FA().withLabel("oct").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " oct"; }).withValueFromStringFunction(number), cyc = FA().withStringFromValueFunction([](float v, int) { return S(v, v < 9.95f ? 1 : 0); }).withValueFromStringFunction(number),
		hz = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return v < 999.5f ? S(juce::roundToInt(v)) + " Hz" : S(v / 1000, 2) + " kHz"; }).withValueFromStringFunction([](const S& s) { return number(s) * (s.containsIgnoreCase("k") ? 1000.0f : 1.0f); }), beat = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return S(v, v < 9.995f ? 2 : 1) + " Hz"; }).withValueFromStringFunction(number), vow = FA().withStringFromValueFunction(vowelText).withValueFromStringFunction(vowelOf), pan = FA().withStringFromValueFunction(panText).withValueFromStringFunction(panOf);
	const auto st = [](const char* before, const char* unit, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + unit; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.c("wave", "Wave", { "Sine", "Triangle", "Saw", "Square", "Sinc", "Fold", "Noise", "User" }, 0); p.c("envelope", "Envelope", { "Rect", "Gauss", "Decay", "Attack", "Triangle", "FOF" }, 2); p.f("cycles", "Cycles", expo(.5f, 64), 2, cyc); p.f("skew", "Skew", w, 0, bip()); p.f("warp", "Pulse Bend", w, 0, bip()); p.f("overlap", "Overlap", u, .5f, pct()); p.f("vowel", "Vowel", { 0, 5 }, 0, vow); p.f("tone", "Tone", w, 0, bip());
	p.f("freq1", "Freq 1", expo(60, 9000), 420, hz); p.f("freq2", "Freq 2", expo(60, 9000), 1100, hz); p.f("freq3", "Freq 3", expo(60, 9000), 2600, hz); p.i("shift", "Shift", -48, 48, 0, st("", " st", true)); p.f("level1", "Level 1", u, 1, pct()); p.f("level2", "Level 2", u, .6f, pct()); p.f("level3", "Level 3", u, .35f, pct()); p.f("spread", "Spread", { 0, 2 }, 1, pct());
	p.f("pan1", "Pan 1", w, 0, pan); p.f("pan2", "Pan 2", w, -.3f, pan); p.f("pan3", "Pan 3", w, .3f, pan); p.f("track", "Track", u, .25f, pct()); p.f("detune", "Detune", u, .05f, pct());
	p.c("train", "Train", { "Tone", "Rhythm" }, 0); p.f("rate", "Train Rate", expo((float) cexpls::kRateLow, (float) cexpls::kRateHigh), 8, beat); p.b("sync", "Train Sync"); p.c("div", "Train Division", { "1/64", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1 bar" }, 5); p.f("sweep", "Sweep", { -6, 6 }, 0, oct); p.f("time", "Sweep Time", expo(10, 20000), 1000, time()); p.f("jitter", "Jitter", u, 0, pct()); p.b("freeze", "Freeze");
	p.i("burst", "Burst", 1, 16, 4); p.i("rest", "Rest", 0, 16, 0); p.f("random", "Random", u, 0, pct()); p.f("channel", "Channel", u, 0, pct());
	p.f("attack", "Attack", expo(1, 5000), 5, time()); p.f("decay", "Decay", expo(5, 8000), 600, time()); p.f("sustain", "Sustain", u, .7f, pct()); p.f("release", "Release", expo(5, 8000), 700, time()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 3);
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.f("velo", "Velo", u, .5f, pct()); p.f("level", "Level", { -48, 6 }, -6, db);
	Start s; s.decay = 800; s.lfo = .12f; s.lfoDiv = 2; s.more = { { cexmod::kLfo, cexpls::dShift, .05 } }; add(l, kDests, { cexmod::kEnv, cexpls::dShift, .11 }, s); return l;      // come Env a 0,3 e LFO a 0,2 nel device
}

PulsarProcessor::PulsarProcessor() : Instrument("Pulsar", layout()) { for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); for (auto& s : sets) s.resize((size_t) cexpls::kBank); cexpls::shared(); }
cexpls::Settings PulsarProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cexpls::Settings s; s.wave = k(0); s.env = k(1); s.cycles = v(2); s.skew = v(3); s.warp = v(4); s.overlap = v(5); s.vowel = v(6); s.tone = v(7); for (int i = 0; i < 3; ++i) { const auto j = (size_t) i; s.freq[j] = v(8 + i); s.gain[j] = v(12 + i); s.pan[j] = v(16 + i); } s.shift = v(11); s.spread = v(15); s.track = v(19); s.detune = v(20);
	s.rhythm = k(21) == 1; s.rate = v(22); s.sync = v(23) > .5; s.div = k(24); s.sweep = v(25); s.time = v(26); s.jitter = v(27); s.freeze = v(28) > .5; s.burst = k(29); s.rest = k(30); s.random = v(31); s.channel = v(32);
	s.attack = v(33); s.decay = v(34); s.sustain = v(35); s.release = v(36); s.voices = 1 << k(37); s.transp = k(38); s.fine = k(39); s.glide = v(40); s.bend = k(41); s.velo = v(42); s.level = v(43); mods.read(s.mod); return s;
}
void PulsarProcessor::prepareToPlay(double r, int) { synth->prepare(r); take(); restart(); }

// ---------------------------------------------------------------- l'onda User
void PulsarProcessor::use(const std::vector<float>& cycle, const juce::String& name)
{
	const juce::ScopedLock b(buildLock); const int waiting = pending.exchange(-1); std::shared_ptr<Drawn> d; int set = 2;      // se il motore non ha ancora preso l'ultima, si riscrive quella
	if (cycle.size() == (size_t) cexpls::N) { set = waiting == 0 || waiting == 1 ? waiting : 1 - latest; cexpls::Cycle c; std::copy(cycle.begin(), cycle.end(), c.begin()); auto& t = sets[(size_t) set]; cexpls::render(c, t.data()); latest = set; d = std::make_shared<Drawn>(); std::copy_n(t.begin() + 4 * cexpls::M, cexpls::M, d->begin()); }
	{ const juce::ScopedLock l(userLock); user = set == 2 ? std::vector<float>() : cycle; userName = set == 2 ? juce::String() : name; drawn = d; } pending.store(set, std::memory_order_release);
}
bool PulsarProcessor::load(const juce::File& f)
{
	juce::AudioFormatManager m; m.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(m.createReaderFor(f)); if (r == nullptr || r->lengthInSamples < 64 || r->numChannels < 1) return false;
	const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) (r->sampleRate * 30)); juce::AudioBuffer<float> b((int) juce::jmin(2u, r->numChannels), n); if (! r->read(&b, 0, n, 0, true, true)) return false;
	std::vector<float> x(b.getReadPointer(0), b.getReadPointer(0) + n); for (auto& v : x) if (! std::isfinite(v)) v = 0; cexpls::Cycle c; if (! cexpls::pick(x, c)) return false; use(std::vector<float>(c.begin(), c.end()), f.getFileNameWithoutExtension()); changed(); return true;
}
void PulsarProcessor::saveMore(juce::ValueTree& t) { const juce::ScopedLock l(userLock); if (user.empty()) return; juce::ValueTree c("CYCLE"); c.setProperty("name", userName, nullptr); c.setProperty("data", juce::MemoryBlock(user.data(), user.size() * sizeof(float)).toBase64Encoding(), nullptr); t.appendChild(c, nullptr); }
void PulsarProcessor::loadMore(const juce::ValueTree& t)
{
	std::vector<float> x; juce::MemoryBlock m; const auto c = t.getChildWithName("CYCLE"); if (c.isValid() && m.fromBase64Encoding(c.getProperty("data").toString()) && m.getSize() == cexpls::N * sizeof(float)) { x.resize((size_t) cexpls::N); std::memcpy(x.data(), m.getData(), m.getSize()); for (auto& v : x) v = std::isfinite(v) ? juce::jlimit(-100.0f, 100.0f, v) : 0; } use(x, c.getProperty("name").toString());
}

juce::AudioProcessorEditor* PulsarProcessor::createEditor() { return new PulsarEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PulsarProcessor(); }
