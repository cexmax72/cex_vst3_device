#include "Processor.h"
#include "Editor.h"
#include <numeric>

using namespace cexod;
namespace {
constexpr const char* kGlobal[] { "pattern", "fill", "divide", "rec", "mswing", "chance", "mrotate", "mcutoff", "mdecay", "out", "fxtime", "fxfeedbk", "fxdelay", "fxreverb", "fxsize", "fxduck" };
enum { gPattern, gFill, gDivide, gRec, gSwing, gChance, gRotate, gCutoff, gDecay, gOut, gTime, gFeedbk, gDelay, gReverb, gSize, gDuck };
constexpr double kFxBeats[] { .125, .25, 1.0 / 3, .375, .5, 2.0 / 3, .75, 1, 1.5, 2 };
}

juce::AudioProcessorValueTreeState::ParameterLayout OrbitDrumProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using S = juce::String; using R = juce::NormalisableRange<float>;
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100; });
	const auto st = FA().withLabel("st").withStringFromValueFunction([](float v, int) { const S n(v, 1); return (v > .04f ? "+" : "") + (n.getFloatValue() == 0 ? S("0") : n.endsWith(".0") ? n.dropLastCharacters(2) : n) + " st"; });
	const auto ms = FA().withLabel("ms").withStringFromValueFunction([](float v, int) { return v < 1000 ? S(juce::roundToInt(v)) + " ms" : S(v / 1000, 2) + " s"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() * (s.trim().endsWithIgnoreCase("s") && ! s.trim().endsWithIgnoreCase("ms") ? 1000.0f : 1.0f); });
	const auto hz = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return v < 1000 ? S(juce::roundToInt(v)) + " Hz" : S(v / 1000, 1) + " kHz"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() * (s.containsIgnoreCase("k") ? 1000.0f : 1.0f); });
	const auto pan = FA().withStringFromValueFunction([](float v, int) { const int n = juce::roundToInt(std::abs(v) * 50); return n == 0 ? S("C") : S(n) + (v < 0 ? " L" : " R"); }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 50 * (s.containsIgnoreCase("L") ? -1.0f : 1.0f); });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { if (v <= -59.9f) return S("off"); const S n(v, 1); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + " dB"; }).withValueFromStringFunction([](const S& s) { return s.trim().equalsIgnoreCase("off") ? -60.0f : s.getFloatValue(); });
	const auto oct = FA().withStringFromValueFunction([](float v, int) { const S n(v * 4, 1); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + " oct"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 4; });
	const auto times = FA().withStringFromValueFunction([](float v, int) { return "x" + S(std::pow(4.0f, v), 2); }).withValueFromStringFunction([](const S& s) { return std::log(juce::jmax(.25f, s.retainCharacters("0123456789.").getFloatValue())) / std::log(4.0f); });
	auto f = [&](const S& id, const S& name, R r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto b = [&](const S& id, const S& name) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, false)); };
	l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID("pattern", 1), "Pattern", 1, kPatterns, 1)); b("fill", "Fill"); b("divide", "Divide"); b("rec", "Rec");
	f("mswing", "Swing", { 0, .5f }, 0, pct); f("chance", "Chance", { 0, 1 }, 1, pct); l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID("mrotate", 1), "Rotate", -16, 16, 0)); f("mcutoff", "Cutoff", { -1, 1 }, 0, oct); f("mdecay", "Decay", { -1, 1 }, 0, times); f("out", "Out", { -60, 6 }, -6, db);
	juce::StringArray tm; for (auto* q : kFxTimes) tm.add(q);
	l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID("fxtime", 1), "FX Time", tm, 6)); f("fxfeedbk", "FX Feedbk", { 0, .95f }, .4f, pct); f("fxdelay", "FX Delay", { 0, 1 }, .5f, pct); f("fxreverb", "FX Reverb", { 0, 1 }, .4f, pct); f("fxsize", "FX Size", { 0, 1 }, .6f, pct); f("fxduck", "FX Duck", { 0, 1 }, 0, pct);
	for (int t = 0; t < kTracks; ++t) {
		const S n = S(kTrackNames[t]) + " "; auto id = [t](int p) { return trackId(t, p); };
		f(id(Tune), n + "Tune", { -24, 24 }, 0, st); f(id(Start), n + "Start", { 0, 1 }, 0, pct); f(id(Decay), n + "Decay", R(5, 10000, 0, 1.0f / 3), 2000, ms);
		f(id(Cutoff), n + "Cutoff", R(30.0f, 20000.0f, [](float a, float z, float u) { return a * std::pow(z / a, u); }, [](float a, float z, float v) { return std::log(v / a) / std::log(z / a); }), 20000, hz);
		f(id(Reso), n + "Reso", { 0, 1 }, 0, pct); f(id(Drive), n + "Drive", { 0, 1 }, 0, pct); f(id(Pan), n + "Pan", { -1, 1 }, 0, pan); f(id(Level), n + "Level", { -60, 6 }, 0, db); f(id(Send), n + "Send", { 0, 1 }, 0, pct); b(id(Mute), n + "Mute");
	}
	return l;
}

OrbitDrumProcessor::OrbitDrumProcessor()
	: AudioProcessor(BusesProperties().withOutput("Out 1/2", juce::AudioChannelSet::stereo(), true).withOutput("Out 3/4", juce::AudioChannelSet::stereo(), false).withOutput("Out 5/6", juce::AudioChannelSet::stereo(), false).withOutput("Out 7/8", juce::AudioChannelSet::stereo(), false)), apvts(*this, nullptr, "OrbitDrum", layout())
{
	for (size_t i = 0; i < std::size(kGlobal); ++i) gp[i] = apvts.getRawParameterValue(kGlobal[i]);
	for (int t = 0; t < kTracks; ++t) { for (int p = 0; p < kTrackParams; ++p) tp[(size_t) t][(size_t) p] = apvts.getRawParameterValue(trackId(t, p)); resetSound(t); }
	demo();
}

void OrbitDrumProcessor::demo()
{
	auto put = [this](int t, int steps, std::initializer_list<std::pair<int, float>> hits) { auto r = bank.ring(0, t); r.steps = steps; bank.setRing(0, t, r); for (const auto& [i, v] : hits) { Step s; s.on = true; s.set(Vel, v); bank.put(0, false, t, i, s); } };
	put(0, 16, { { 0, .95f }, { 6, .7f }, { 10, .85f } }); put(1, 16, { { 4, .9f }, { 12, .9f } }); put(2, 12, { { 0, .7f }, { 2, .45f }, { 4, .7f }, { 6, .45f }, { 8, .7f }, { 10, .45f } }); put(6, 7, { { 0, .5f }, { 3, .4f } }); put(7, 11, { { 5, .45f } });
}

bool OrbitDrumProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
	for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
	return true;
}

Settings OrbitDrumProcessor::settings() const
{
	auto g = [this](int i) { return (double) gp[(size_t) i]->load(std::memory_order_relaxed); }; Settings s;
	s.play.pattern = juce::jlimit(0, kPatterns - 1, juce::roundToInt(g(gPattern)) - 1); s.play.fill = g(gFill) > .5; s.play.divide = g(gDivide) > .5; s.play.swing = g(gSwing); s.play.chance = g(gChance); s.play.rotate = juce::roundToInt(g(gRotate)); s.out = g(gOut);
	s.space = { kFxBeats[juce::jlimit(0, 9, juce::roundToInt(g(gTime)))], g(gFeedbk), g(gDelay), g(gReverb), g(gSize), g(gDuck) }; const double bar = barLen.load(std::memory_order_relaxed);
	for (size_t t = 0; t < kTracks; ++t) {
		auto p = [&](int i) { return (double) tp[t][(size_t) i]->load(std::memory_order_relaxed); }; auto& v = s.voice[t]; const auto& m = mods[t];
		v.tune = p(Tune); v.start = p(Start); v.decay = p(Decay); v.cutoff = p(Cutoff); v.reso = p(Reso); v.drive = p(Drive); v.pan = p(Pan); v.level = p(Level); v.send = p(Send); v.macroCut = g(gCutoff); v.macroDecay = g(gDecay);
		s.play.mute[t] = p(Mute) > .5; s.pair[t] = m.pair.load(std::memory_order_relaxed);
		for (size_t j = 0; j < 2; ++j) { v.cycles[j] = 1 / lfoBeats(m.rate[j].load(std::memory_order_relaxed), bar); v.shape[j] = m.shape[j].load(std::memory_order_relaxed); }
		for (size_t a = 0; a < kSources; ++a) for (size_t d = 0; d < kTargets; ++d) v.amount[a][d] = m.amount[a][d].load(std::memory_order_relaxed);
	}
	return s;
}

void OrbitDrumProcessor::prepareToPlay(double r, int)
{
	sr = r; engine.prepare(r); for (auto& p : pending) p.track = -1; heardKeys = 0;
	for (auto& s : shown) { s.step = -1; s.level = 0.0f; s.heard = -1.0f; }
}

void OrbitDrumProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (n == 0) { midi.clear(); return; }
	{ const int g = published.load(std::memory_order_acquire); for (int t = 0; t < kTracks; ++t) engine.use(t, live[(size_t) t].load(std::memory_order_acquire)); taken.store(g, std::memory_order_release); }

	Clock c; bool hostTime = false; c.ppq = lastBeat;
	if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) {
		if (const auto b = p->getBpm(); b.hasValue() && *b > 0) c.bpm = *b;
		if (const auto q = p->getTimeSignature(); q.hasValue() && q->denominator > 0 && q->numerator > 0) c.bar = 4.0 * q->numerator / q->denominator;
		if (const auto q = p->getPpqPosition(); q.hasValue()) { c.ppq = *q; hostTime = true; c.playing = p->getIsPlaying(); }
		if (const auto q = p->getPpqPositionOfLastBarStart(); q.hasValue() && std::abs(*q - c.ppq) < 64) c.barStart = *q; else c.barStart = std::floor(c.ppq / c.bar) * c.bar;
		if (const auto q = p->getLoopPoints(); q.hasValue() && p->getIsLooping()) { c.loop = true; c.loopStart = q->ppqStart; c.loopEnd = q->ppqEnd; }
	}
	juce::ignoreUnused(hostTime);
	const double perSample = c.bpm / 60 / sr.load(std::memory_order_relaxed); c.block = n * perSample * 1.01; barLen.store(c.bar, std::memory_order_relaxed); const auto s = settings();

	Note notes[128]; int count = 0; const bool rec = gp[gRec]->load(std::memory_order_relaxed) > .5f && c.playing;
	if (const auto k = heardKeys.exchange(0)) for (int t = 0; t < kTracks; ++t) if (k >> t & 1) notes[count++] = { 0, t, .85f };
	for (const auto m : midi) {
		const auto& e = m.getMessage(); if (! e.isNoteOn() || count >= 128) continue; const int t = e.getNoteNumber() - kNote; if (t < 0 || t >= kTracks) continue;
		const int at = juce::jlimit(0, n - 1, m.samplePosition); notes[count++] = { at, t, e.getFloatVelocity() }; if (rec) record(t, e.getFloatVelocity(), c.ppq + at * perSample, s);
	}
	midi.clear();

	double tmp[8][256]; float* dest[8] {}; double* outs[8] {};
	for (int b = 0; b < 4 && b < getBusCount(false); ++b) if (auto* bus = getBus(false, b); bus != nullptr && bus->isEnabled() && bus->getNumberOfChannels() == 2) for (int q = 0; q < 2; ++q) { const int ch = getChannelIndexInProcessBlockBuffer(false, b, q); if (ch < buf.getNumChannels()) { dest[b * 2 + q] = buf.getWritePointer(ch); outs[b * 2 + q] = tmp[b * 2 + q]; } }
	buf.clear(); double fxp = 0;
	for (int i = 0, next = 0; i < n;) {
		const int m = juce::jmin(256, n - i); Note part[128]; int k = 0; while (next < count && notes[next].at < i + m) { part[k] = notes[next++]; part[k++].at -= i; }
		auto q = c; q.ppq += i * perSample; engine.process(outs, m, q, bank, s, part, k); fxp = juce::jmax(fxp, engine.space.level);
		for (int j = 0; j < 8; ++j) if (dest[j] != nullptr) for (int a = 0; a < m; ++a) dest[j][i + a] = (float) tmp[j][a];
		i += m;
	}
	lastBeat = engine.seq.beat(); writePending(s, ! c.playing);

	const float fall = std::exp(-(float) n / (float) (.2 * sr.load(std::memory_order_relaxed)));
	for (size_t t = 0; t < kTracks; ++t) {
		auto& v = engine.voice[t]; auto& w = shown[t]; const auto& q = engine.seq.shown((int) t); w.step.store(q.step, std::memory_order_relaxed); w.offset.store(q.offset, std::memory_order_relaxed); w.frac.store((float) q.frac, std::memory_order_relaxed);
		w.count.store(engine.count[t], std::memory_order_relaxed); w.level.store(juce::jmax((float) v.peak, w.level.load(std::memory_order_relaxed) * fall), std::memory_order_relaxed); v.peak = 0; w.heard.store((float) v.heard(), std::memory_order_relaxed);
		for (int j = 0; j < kSources; ++j) w.source[(size_t) j].store((float) v.source(j), std::memory_order_relaxed);
	}
	fxPeak.store(juce::jmax((float) fxp, fxPeak.load(std::memory_order_relaxed) * fall), std::memory_order_relaxed); beatNow.store(lastBeat, std::memory_order_relaxed); running.store(c.playing, std::memory_order_relaxed); patternNow.store(engine.seq.playing(), std::memory_order_relaxed);
}

// Rec: il colpo va sul passo piu' vicino. Se quel passo deve ancora arrivare si scrive quando e' passato, cosi' non suona due volte
void OrbitDrumProcessor::record(int t, float vel, double beat, const Settings& s)
{
	const int p = engine.seq.playing(); const auto r = bank.ring(p, t); const double spb = stepsPerBeat(r, s.play.divide, barLen.load(std::memory_order_relaxed)), pos = beat * spb; auto k = (juce::int64) std::floor(pos + .5);
	auto off = [&](juce::int64 q) { return (double) q + ((q % 2) != 0 ? juce::jmin(.75, r.swing + s.play.swing) : 0.0); };          // con lo swing il passo dispari sta piu' avanti
	for (const auto q : { k - 1, k + 1 }) if (std::abs(off(q) - pos) < std::abs(off(k) - pos)) k = q;
	const auto cycle = (juce::int64) std::floor((double) k / r.steps); const int i = wrap((int) ((k - turnOffset(r, s.play.rotate, cycle)) % r.steps), r.steps);
	for (auto& q : pending) if (q.track < 0) { q = { t, i, (off(k) + .02) / spb, vel }; break; }
}
void OrbitDrumProcessor::writePending(const Settings& s, bool all)
{
	const int p = engine.seq.playing();
	for (auto& q : pending) if (q.track >= 0 && (all || lastBeat >= q.beat || q.beat - lastBeat > 8)) { auto st = bank.get(p, s.play.fill, q.track, q.step); st.on = true; st.set(Vel, q.vel); bank.put(p, s.play.fill, q.track, q.step, st); q.track = -1; }
}

void OrbitDrumProcessor::use(int t, std::unique_ptr<Sound> s, const juce::String& name)
{
	const juce::ScopedLock l(soundLock); auto& cur = sounds[(size_t) t]; std::swap(cur, s); names[(size_t) t] = name; live[(size_t) t].store(cur.get(), std::memory_order_release); const int g = published.fetch_add(1, std::memory_order_acq_rel) + 1; ++version;
	if (s != nullptr) old.emplace_back(g, std::move(s)); const int seen = taken.load(std::memory_order_acquire); std::erase_if(old, [seen](const auto& o) { return o.first <= seen; });
}
void OrbitDrumProcessor::resetSound(int t) { use(t, std::make_unique<Sound>(Sound::kit(t)), {}); }
namespace {
std::unique_ptr<Sound> fromReader(juce::AudioFormatReader& r)
{
	const int n = (int) juce::jmin(r.lengthInSamples, (juce::int64) (60 * r.sampleRate)), c = juce::jlimit(1, 2, (int) r.numChannels); juce::AudioBuffer<float> b(c, n); if (n < 16 || ! r.read(&b, 0, n, 0, true, true)) return {};
	auto s = std::make_unique<Sound>(); s->builtin = false; s->stereo = c == 2; s->rate = r.sampleRate; for (int q = 0; q < c; ++q) { s->ch[q].assign(b.getReadPointer(q), b.getReadPointer(q) + n); for (auto& v : s->ch[q]) if (! std::isfinite(v)) v = 0; } s->finish(); return s;
}
}
juce::String OrbitDrumProcessor::loadSound(int t, const juce::File& file)
{
	juce::AudioFormatManager fm; fm.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(file)); if (r == nullptr || r->sampleRate <= 0) return "cannot read this file";
	auto s = fromReader(*r); if (s == nullptr) return "file too short"; use(t, std::move(s), file.getFileNameWithoutExtension()); return {};
}

double OrbitDrumProcessor::meet(int p, bool f, int maxBars, bool conditions) const
{
	const double bar = barLen; const bool div = value("divide") > 0; std::array<double, kTracks> per {}; int used = 0;
	for (int t = 0; t < kTracks; ++t) {
		if (tp[(size_t) t][Mute]->load() > .5f) continue; const auto r = bank.ring(p, t); bool any = false; int c = 1;
		for (int i = 0; i < r.steps; ++i) { const auto s = bank.get(p, f, t, i); if (! s.on) continue; any = true; const int q = (int) std::lround(s[Cond]); if (q > 4) c = std::lcm(c, q < 7 ? 2 : q < 10 ? 3 : q < 14 ? 4 : 8); }
		if (! any) continue; const int a = std::abs(r.autoRot) % r.steps; per[(size_t) used++] = r.steps / stepsPerBeat(r, div, bar) * std::lcm(a ? r.steps / std::gcd(r.steps, a) : 1, conditions ? c : 1);
	}
	for (int n = 1; n <= maxBars; ++n) { bool ok = true; for (int i = 0; i < used && ok; ++i) { const double x = n * bar / per[(size_t) i]; ok = std::abs(x - std::round(x)) < 1e-6 * juce::jmax(1.0, x); } if (ok) return n; }
	return -1;
}

juce::MidiMessageSequence OrbitDrumProcessor::clip(double& beats) const
{
	juce::MidiMessageSequence out; auto s = settings(); Clock c; c.bar = barLen; c.playing = true; const double bars = meet(s.play.pattern, s.play.fill, 16, true); beats = (bars < 0 ? 16 : bars) * c.bar;
	// lo stesso sequencer che suona, fatto correre dall'inizio: 960 colpi di orologio per battito
	Sequencer q; q.prepare(1920); std::vector<Hit> hits; std::vector<double> at; const int total = (int) std::lround(beats * 960);
	for (int i = 0; i < total; i += 32) { c.ppq = i / 960.0; q.run(c, juce::jmin(32, total - i), bank, s.play, [&](const Hit& h) { hits.push_back(h); at.push_back(i + h.at); }); }
	for (size_t i = 0; i < hits.size(); ++i) {
		const auto& h = hits[i]; double end = juce::jmin((double) total, at[i] + 120); for (size_t j = i + 1; j < hits.size(); ++j) if (hits[j].track == h.track) { end = juce::jmin(end, juce::jmax(at[i] + 1, at[j] - 1)); break; }
		out.addEvent(juce::MidiMessage::noteOn(1, kNote + h.track, (juce::uint8) juce::jlimit(1, 127, juce::roundToInt(h.vel * 127))), at[i]); out.addEvent(juce::MidiMessage::noteOff(1, kNote + h.track), end);
	}
	out.sort(); out.updateMatchedPairs(); return out;
}

// ---- stato: parametri, pattern (solo i passi diversi dal vuoto), modulazioni e uscite, suoni caricati in FLAC
void OrbitDrumProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); t.setProperty("track", track, nullptr); t.appendChild(apvts.copyState(), nullptr);
	juce::ValueTree ps("PATTERNS"); const auto empty = Step().pack();
	for (int p = 0; p < kPatterns; ++p) {
		juce::ValueTree q("PATTERN"); q.setProperty("n", p + 1, nullptr); if (bank.hasFill(p)) q.setProperty("fill", 1, nullptr); bool any = bank.hasFill(p);
		for (int k = 0; k < kTracks; ++k) {
			const auto r = bank.ring(p, k); if (r.steps != 16 || r.rate != 4 || r.rotate || r.autoRot || r.swing != 0) { q.setProperty("ring" + juce::String(k + 1), juce::String(r.steps) + " " + juce::String(r.rate) + " " + juce::String(r.rotate) + " " + juce::String(r.autoRot) + " " + juce::String(r.swing, 6), nullptr); any = true; }
			for (int f = 0; f < (bank.hasFill(p) ? 2 : 1); ++f) { juce::StringArray a; for (int i = 0; i < kSteps; ++i) if (const auto v = bank.raw(p, f > 0, k, i); v != empty) { a.add(juce::String(i)); a.add(juce::String::toHexString((juce::int64) v)); } if (! a.isEmpty()) { q.setProperty((f ? "f" : "t") + juce::String(k + 1), a.joinIntoString(" "), nullptr); any = true; } }
		}
		if (any) ps.appendChild(q, nullptr);
	}
	t.appendChild(ps, nullptr);
	juce::ValueTree ms("TRACKS");
	for (int k = 0; k < kTracks; ++k) { const auto& m = mods[(size_t) k]; juce::StringArray a; for (const auto& x : m.amount) for (const auto& v : x) a.add(juce::String(v.load(), 6)); juce::ValueTree q("TRACK"); q.setProperty("pair", m.pair.load(), nullptr); q.setProperty("lfo", juce::String(m.rate[0].load()) + " " + juce::String(m.shape[0].load()) + " " + juce::String(m.rate[1].load()) + " " + juce::String(m.shape[1].load()), nullptr); q.setProperty("mod", a.joinIntoString(" "), nullptr); ms.appendChild(q, nullptr); }
	t.appendChild(ms, nullptr);
	{ const juce::ScopedLock l(soundLock);
	  for (int k = 0; k < kTracks; ++k) if (const auto& s = *sounds[(size_t) k]; ! s.builtin) {
		juce::MemoryBlock m; const int ch = s.stereo ? 2 : 1; const float* src[] { s.ch[0].data(), s.ch[s.stereo ? 1 : 0].data() }; juce::FlacAudioFormat flac; std::unique_ptr<juce::OutputStream> o = std::make_unique<juce::MemoryOutputStream>(m, false);
		if (auto w = flac.createWriterFor(o, juce::AudioFormatWriterOptions().withSampleRate(s.rate).withNumChannels(ch).withBitsPerSample(24))) { w->writeFromFloatArrays(src, ch, s.size()); w.reset(); juce::ValueTree q("SOUND"); q.setProperty("track", k + 1, nullptr); q.setProperty("name", names[(size_t) k], nullptr); q.setProperty("flac", m.toBase64Encoding(), nullptr); t.appendChild(q, nullptr); }
	  } }
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void OrbitDrumProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); track = juce::jlimit(0, kTracks - 1, (int) t.getProperty("track", 0)); bank.clearAll();
	for (const auto& q : t.getChildWithName("PATTERNS")) {
		const int p = (int) q.getProperty("n") - 1; if (p < 0 || p >= kPatterns) continue; const bool hasFill = (int) q.getProperty("fill", 0) != 0;
		for (int k = 0; k < kTracks; ++k) {
			const auto r = juce::StringArray::fromTokens(q.getProperty("ring" + juce::String(k + 1)).toString(), " ", {}); if (r.size() == 5) bank.setRing(p, k, { r[0].getIntValue(), r[1].getIntValue(), r[2].getIntValue(), r[3].getIntValue(), r[4].getFloatValue() });
			for (int f = 0; f < 2; ++f) { const auto a = juce::StringArray::fromTokens(q.getProperty((f ? "f" : "t") + juce::String(k + 1)).toString(), " ", {}); for (int i = 0; i + 1 < a.size(); i += 2) { const int st = a[i].getIntValue(); if (st >= 0 && st < kSteps) bank.putRaw(p, f > 0, k, st, Step::unpack((uint64_t) a[i + 1].getHexValue64()).pack()); } }
		}
		bank.setFill(p, hasFill);
	}
	const auto ms = t.getChildWithName("TRACKS");
	for (int k = 0; k < kTracks; ++k) {
		auto& m = mods[(size_t) k]; const auto q = ms.getChild(k); m.pair = juce::jlimit(0, 3, (int) q.getProperty("pair", 0)); const auto l = juce::StringArray::fromTokens(q.getProperty("lfo", "5 0 7 0").toString(), " ", {}), a = juce::StringArray::fromTokens(q.getProperty("mod").toString(), " ", {});
		for (int j = 0; j < 2; ++j) { m.rate[(size_t) j] = juce::jlimit(0, 10, l[j * 2].getIntValue()); m.shape[(size_t) j] = juce::jlimit(0, 5, l[j * 2 + 1].getIntValue()); }
		for (int j = 0; j < kSources * kTargets; ++j) m.amount[(size_t) (j / kTargets)][(size_t) (j % kTargets)] = juce::jlimit(-1.0f, 1.0f, a[j].getFloatValue());
	}
	std::array<bool, kTracks> loaded {};
	for (const auto& q : t) if (q.hasType("SOUND")) {
		const int k = (int) q.getProperty("track") - 1; juce::MemoryBlock m; if (k < 0 || k >= kTracks || ! m.fromBase64Encoding(q.getProperty("flac").toString())) continue;
		juce::FlacAudioFormat flac; const std::unique_ptr<juce::AudioFormatReader> r(flac.createReaderFor(new juce::MemoryInputStream(m, false), true)); if (r != nullptr && r->sampleRate > 0) if (auto s = fromReader(*r)) { use(k, std::move(s), q.getProperty("name").toString()); loaded[(size_t) k] = true; }
	}
	for (int k = 0; k < kTracks; ++k) if (! loaded[(size_t) k] && ! sounds[(size_t) k]->builtin) resetSound(k);
}

juce::AudioProcessorEditor* OrbitDrumProcessor::createEditor() { return new OrbitDrumEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OrbitDrumProcessor(); }
