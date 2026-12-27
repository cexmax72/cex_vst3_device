#include "Processor.h"
#include "Editor.h"

using namespace cexrq;
namespace {
constexpr const char* kIds[] { "model", "range", "sync", "clock", "rate", "tbias", "jitter", "gate", "fill", "steps", "rotate", "seed", "part1", "part2", "part3", "part4", "part5", "part6", "part7", "part8", "hits", "walk", "dejat", "dejax", "lock", "amount", "length",
	"root", "scale", "xrange", "xmode", "spread", "xbias", "fit", "output", "octave", "yvel", "voice1", "voice2", "voice3", "play", "channel", "listen" };
enum { gModel, gRange, gSync, gClock, gRate, gBias, gJitter, gGate, gFill, gSteps, gRotate, gSeed, gPart, gHits = gPart + 8, gWalk, gDejaT, gDejaX, gLock, gAmount, gLength, gRoot, gScale, gWide, gMode, gSpread, gXBias, gFit, gOutput, gOctave, gYVel, gVoice, gPlay = gVoice + 3, gChannel, gListen };
static_assert(std::size(kIds) == gListen + 1);
constexpr size_t kLog = 2048, kNotes = 8192;
}

juce::AudioProcessorValueTreeState::ParameterLayout RandomSeqProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using S = juce::String; juce::AudioProcessorValueTreeState::ParameterLayout l;
	auto b = [&](const S& id, const S& name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, def)); };
	auto c = [&](const S& id, const S& name, juce::StringArray v, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, v, def)); };
	auto n = [&](const S& id, const S& name, int lo, int hi, int def) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, lo, hi, def)); };
	auto f = [&](const S& id, const S& name, float lo, float hi, float def, const S& unit = "%") { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, juce::NormalisableRange<float>(lo, hi), def, FA().withLabel(unit.trim()).withStringFromValueFunction([unit](float v, int) { return S(juce::roundToInt(v)) + unit; }))); };
	juce::StringArray md, sc; for (const auto* s : kModelNames) md.add(s); for (int i = 0; i < kScales; ++i) sc.add(scaleName(i));
	c("model", "Rhythm", md, Coin); c("range", "Range", { "/4", "x1", "x4" }, 1); b("sync", "Sync", true); c("clock", "Clock", { "1/4", "1/8", "1/16", "1/32" }, 2); f("rate", "Rate", 10, 400, 120, " BPM"); f("tbias", "T Bias", 0, 100, 50); f("jitter", "Jitter", 0, 100, 0); f("gate", "Gate", 5, 150, 50);
	f("fill", "Fill", 0, 100, 40); n("steps", "Steps", 2, kMaxLen, 12); n("rotate", "Rotate", 0, kMaxLen - 1, 0); n("seed", "Pattern", 0, 999, 1); for (int i = 1; i <= kParts; ++i) b("part" + S(i), "Duration " + S(i), i == 2 || i == 3); c("hits", "Hits", { "Fill", "Free" }, 0); c("walk", "Walk", { "Hold", "Next", "Rnd" }, Next);
	b("dejat", "Deja vu Rhythm", false); b("dejax", "Deja vu Notes", false); b("lock", "Lock", false); f("amount", "Amount", 0, 100, 0); n("length", "Length", 1, kCells, 8);
	c("root", "Root", { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" }, 0); c("scale", "Scale", sc, 0); c("xrange", "X Range", { "2 oct", "5 oct" }, 0); c("xmode", "X Mode", { "Ident", "Bump", "Tilt" }, 0); f("spread", "Spread", 0, 100, 50); f("xbias", "X Bias", 0, 100, 50); f("fit", "Scale fit", 0, 100, 70);
	c("output", "Output", { "Melody", "Drums" }, 0); n("octave", "Octave", 0, 7, 3); f("yvel", "Y to Vel", 0, 100, 30); for (int i = 1; i <= kVoices; ++i) b("voice" + S(i), "Voice " + S(i), true); b("play", "Play", true); n("channel", "Channel", 1, 16, 1); b("listen", "Listen", false);
	return l;
}

RandomSeqProcessor::RandomSeqProcessor() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "RandomSeq", layout()), snapshots(apvts, { "play", "sync", "channel", "listen" }), log(kLog), notes(kNotes)
{
	for (size_t i = 0; i < std::size(kIds); ++i) gp[i] = apvts.getRawParameterValue(kIds[i]);
	out.ensureSize(8192); player.brain.init((uint32_t) juce::Random::getSystemRandom().nextInt()); shared = player.brain;
}

Settings RandomSeqProcessor::settings() const
{
	auto g = [this](int i) { return gp[(size_t) i]->load(std::memory_order_relaxed); }; auto n = [&](int i, int lo, int hi) { return juce::jlimit(lo, hi, juce::roundToInt(g(i))); }; auto b = [&](int i) { return g(i) > .5f; }; auto u = [&](int i) { return juce::jlimit(0.0f, 1.0f, g(i) / 100); }; Settings s; auto& r = s.recipe;
	r.model = n(gModel, 0, kModels - 1); r.length = n(gSteps, 2, kMaxLen); r.rotate = n(gRotate, 0, kMaxLen - 1); r.seed = n(gSeed, 0, 999); r.parts = 0; for (int i = 0; i < kParts; ++i) r.parts |= b(gPart + i) ? 1 << i : 0; r.hits = n(gHits, 0, 1); r.walk = n(gWalk, 0, 2); r.lock = b(gLock); r.fill = u(gFill);
	s.sync = b(gSync); s.play = b(gPlay); s.dejaT = b(gDejaT); s.dejaX = b(gDejaX); s.drums = b(gOutput); s.range = n(gRange, 0, 2); s.clock = n(gClock, 0, 3); s.rate = juce::jlimit(10.0f, 400.0f, g(gRate)); s.bias = u(gBias); s.jitter = u(gJitter); s.gate = g(gGate); s.amount = u(gAmount); s.length = n(gLength, 1, kCells);
	s.root = n(gRoot, 0, 11); s.scale = n(gScale, 0, kScales - 1); s.wide = n(gWide, 0, 1); s.mode = n(gMode, 0, 2); s.spread = u(gSpread); s.xbias = u(gXBias); s.fit = u(gFit); s.octave = n(gOctave, 0, 7); s.yvel = u(gYVel); for (int i = 0; i < kVoices; ++i) s.on[(size_t) i] = b(gVoice + i); return s;
}
std::vector<Step> RandomSeqProcessor::recent(int n) const
{
	std::vector<Step> r; const auto w = logged.load(std::memory_order_acquire); for (auto i = juce::jmax<juce::int64>(0, w - juce::jmin(n, (int) kLog - 64)); i < w; ++i) r.push_back(log[(size_t) i % kLog]); return r;
}
std::vector<Step> RandomSeqProcessor::coming(int n) { std::vector<Step> r; auto b = brain(); const auto s = settings(); for (int i = 0; i < n; ++i) r.push_back(b.tick(s, ahead)); return r; }
void RandomSeqProcessor::newPattern()
{
	auto s = settings().recipe; const auto now = pattern(); const auto c = brain().cycle; auto& q = juce::Random::getSystemRandom(); const int was = s.seed; Builder b;
	for (int i = 0; i < 60; ++i) { s.seed = q.nextInt(1000); if (s.seed != was && b.get(s, c).bits != now.bits) break; } if (s.seed == was) s.seed = (was + 1) % 1000;
	auto& p = *apvts.getParameter("seed"); p.beginChangeGesture(); p.setValueNotifyingHost(p.convertTo0to1((float) s.seed)); p.endChangeGesture();
}
juce::MidiMessageSequence RandomSeqProcessor::cut(double from, double beats) const
{
	struct N { double a, b; int p, v; }; std::vector<N> l; const int ch = value("channel"); const auto w = played.load(std::memory_order_acquire);
	for (auto i = juce::jmax<juce::int64>(0, w - (juce::int64) kNotes + 256); i < w; ++i) { const auto q = notes[(size_t) i % kNotes]; const double a = std::round((q.beat - from) * 960); if (a < 0 || a > beats * 960 - 1) continue; l.push_back({ a, juce::jmin(beats * 960, a + juce::jmax(10.0, std::round(q.length * 960))), q.pitch, q.vel }); }
	for (size_t i = 0; i < l.size(); ++i) for (size_t j = i + 1; j < l.size() && l[j].a < l[i].b; ++j) if (l[j].p == l[i].p) { l[i].b = l[j].a; break; }
	juce::MidiMessageSequence m; for (const auto& e : l) if (e.b > e.a) { m.addEvent(juce::MidiMessage::noteOn(ch, e.p, (juce::uint8) e.v), e.a); m.addEvent(juce::MidiMessage::noteOff(ch, e.p), e.b); } m.sort(); m.updateMatchedPairs(); return m;
}
juce::MidiMessageSequence RandomSeqProcessor::lastBars(int bars, double& beats) const
{
	const double R = shown.beats.load(), ph = shown.phase.load(), bar = juce::jmax(.25, shown.bar.load()); double end = R - ph; if (end < bar - 1e-6) end += bar;      // la battuta in corso solo se non ce n'e' una intera
	double from = end - bars * bar; while (from < end - bar - 1e-6 && from + bar <= 1e-6) from += bar; beats = end - from; return cut(from - 1e-6, beats);
}
juce::MidiMessageSequence RandomSeqProcessor::lastSteps(int k, double& beats) const { const auto l = recent(k); beats = 0; if (l.empty()) return {}; const auto& a = l.front(); beats = (double) l.size() * a.length; return cut(a.beat - juce::jmax(0.0, a.late * a.length) - 1e-6, beats); }

// ---- suono
void RandomSeqProcessor::prepareToPlay(double r, int) { sr = r; player.prepare(r); tone.prepare(r); sounding = 0; shown.run = false; }
void RandomSeqProcessor::offs(juce::MidiBuffer& m, double until)
{
	for (int i = 0; i < sounding;) if (on[(size_t) i].end <= until) { m.addEvent(juce::MidiMessage::noteOff(on[(size_t) i].channel, on[(size_t) i].pitch), juce::jmax(0, (int) on[(size_t) i].end)); on[(size_t) i] = on[(size_t) --sounding]; } else ++i;
}
void RandomSeqProcessor::halt(juce::MidiBuffer& m, int at) { offs(m, at); for (int i = 0; i < sounding; ++i) m.addEvent(juce::MidiMessage::noteOff(on[(size_t) i].channel, on[(size_t) i].pitch), at); sounding = 0; tone.halt(at); }

void RandomSeqProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0) return; out.clear(); const auto s = settings(); const int ch = juce::jlimit(1, 16, juce::roundToInt(gp[gChannel]->load())); const bool listen = gp[gListen]->load() > .5f; const auto rx = std::memory_order_relaxed;
	Clock c; double bar = 4, phase = -1; if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) {
		if (const auto b = p->getBpm(); b.hasValue() && *b > 0) c.bpm = *b;
		if (const auto t = p->getTimeSignature(); t.hasValue() && t->numerator > 0 && t->denominator > 0) bar = 4.0 * t->numerator / t->denominator;
		if (const auto q = p->getPpqPosition(); q.hasValue()) { c.ppq = *q; c.playing = p->getIsPlaying(); if (const auto l = p->getPpqPositionOfLastBarStart(); l.hasValue()) phase = c.ppq - *l; }
		if (const auto q = p->getLoopPoints(); q.hasValue() && p->getIsLooping()) { c.loop = true; c.loopStart = q->ppqStart; c.loopEnd = q->ppqEnd; }
	}
	c.block = n * c.bpm / 60 / sr.load(rx) * 1.01;
	if (const juce::SpinLock::ScopedTryLockType l(lock); l.isLocked() && load) { load = false; auto b = shared; b.next = player.brain.next; player.brain = b; }
	if (reroll.exchange(false)) player.brain.again();
	const double before = player.beats, ps = (s.sync ? c.bpm : s.rate) / 60 / sr.load(rx);
	player.run(c, n, s, [&](int at, int, int pitch, int vel, double len) {
		offs(out, at); for (int i = 0; i < sounding; ++i) if (auto& o = on[(size_t) i]; o.pitch == pitch && o.channel == ch) { if (o.start == at) return; out.addEvent(juce::MidiMessage::noteOff(ch, pitch), at); o = on[(size_t) --sounding]; break; }      // due voci sulla stessa nota: una basta
		out.addEvent(juce::MidiMessage::noteOn(ch, pitch, (juce::uint8) vel), at); if (sounding < (int) on.size()) on[(size_t) sounding++] = { pitch, ch, at + len, at }; if (listen) tone.note(at, pitch, vel, len);
		const auto w = played.load(rx); notes[(size_t) w % kNotes] = { before + at * ps, len * ps, pitch, vel }; played.store(w + 1, std::memory_order_release);
	}, [&](const Step& q) { const auto w = logged.load(rx); log[(size_t) w % kLog] = q; logged.store(w + 1, std::memory_order_release); }, [&] { halt(out, 0); });
	out.addEvents(midi, 0, n, 0); offs(out, n - 1); for (int i = 0; i < sounding; ++i) { on[(size_t) i].end -= n; on[(size_t) i].start -= n; } midi.swapWith(out);
	tone.add(buf.getWritePointer(0), buf.getWritePointer(juce::jmin(1, buf.getNumChannels() - 1)), n);
	if (player.running) { const double sb = stepBeats(s), now = player.pos * sb; if (! s.sync || phase < 0) { bar = 4; phase = std::fmod(juce::jmax(0.0, now), bar); } else phase = std::fmod(phase + n * ps, bar); shown.beats.store(player.beats, rx); shown.phase.store(phase, rx); shown.bar.store(bar, rx); }
	shown.run.store(player.running, rx); shown.waits.store(s.sync && ! c.playing, rx); shown.along.store(player.running ? player.pos - (double) (player.brain.next - 1) : 1, rx);
	if (const juce::SpinLock::ScopedTryLockType l(lock); l.isLocked() && ! load) shared = player.brain;
}
void RandomSeqProcessor::processBlockBypassed(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) { buf.clear(); if (sounding > 0) { out.clear(); halt(out, 0); out.addEvents(midi, 0, -1, 0); midi.swapWith(out); } shown.run = false; }

// ---- stato: parametri, snapshot e la memoria di Deja vu
void RandomSeqProcessor::getStateInformation(juce::MemoryBlock& d)
{
	const auto b = brain(); juce::MemoryOutputStream m; m.writeInt((int) b.seed); for (const auto* q : { &b.t, &b.x[0], &b.x[1], &b.x[2] }) { for (float v : q->loop) m.writeFloat(v); m.writeInt(q->write); m.writeInt(q->step); }
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); t.setProperty("picked", picked, nullptr); t.setProperty("memory", m.getMemoryBlock().toBase64Encoding(), nullptr); t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr); if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void RandomSeqProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); picked = juce::jlimit(1, 24, (int) t.getProperty("picked", 8)); snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	juce::MemoryBlock b; if (! b.fromBase64Encoding(t.getProperty("memory").toString()) || b.getSize() != 4 + 4 * 72) return; juce::MemoryInputStream m(b, false); auto q = brain(); q.seed = (uint32_t) m.readInt();
	for (auto* k : { &q.t, &q.x[0], &q.x[1], &q.x[2] }) { for (auto& v : k->loop) { v = m.readFloat(); if (! (v >= 0 && v <= 1)) v = .5f; } k->write = juce::jlimit(0, kCells - 1, m.readInt()); k->step = juce::jlimit(0, kCells - 1, m.readInt()); }
	const juce::SpinLock::ScopedLockType l(lock); shared = q; load = true;
}

juce::AudioProcessorEditor* RandomSeqProcessor::createEditor() { return new RandomSeqEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RandomSeqProcessor(); }
