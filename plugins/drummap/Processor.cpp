#include "Processor.h"
#include "Editor.h"

using namespace cexdm;
namespace {
constexpr const char* kIds[] { "mode", "mapx", "mapy", "chaos", "drift", "drop", "ghost", "late", "roll", "repeat", "take", "sync", "div", "rate", "swing", "vel", "acc", "accents", "play", "channel", "listen" };
enum { gMode, gX, gY, gChaos, gDrift, gDrop, gGhost, gLate, gRoll, gRepeat, gTake, gSync, gDiv, gRate, gSwing, gVel, gAcc, gAccents, gPlay, gChannel, gListen, gParts };
constexpr const char* kPartIds[] { "on", "drifts", "dens", "len", "rot", "note", "ma", "sa", "mb", "sb", "op" }; constexpr const char* kPartNames[] { "BD", "SD", "HH" };
enum { pOn, pDrifts, pDens, pLen, pRot, pNote, pMa, pSa, pMb, pSb, pOp, pCount };
static_assert(std::size(kIds) == gParts && std::size(kPartIds) == pCount);
}

juce::AudioProcessorValueTreeState::ParameterLayout DrumMapProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using IA = juce::AudioParameterIntAttributes; using S = juce::String; juce::AudioProcessorValueTreeState::ParameterLayout l;
	auto b = [&](const S& id, const S& name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, def)); };
	auto c = [&](const S& id, const S& name, juce::StringArray v, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, v, def)); };
	auto n = [&](const S& id, const S& name, int lo, int hi, int def, IA a = {}) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, lo, hi, def, a)); };
	auto f = [&](const S& id, const S& name, float lo, float hi, float def, const S& unit = "%") { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, juce::NormalisableRange<float>(lo, hi), def, FA().withLabel(unit.trim()).withStringFromValueFunction([unit](float v, int) { return S(juce::roundToInt(v)) + unit; }))); };
	c("mode", "Mode", { "Map", "Euclid", "Sieve" }, Map); f("mapx", "Map X", 0, 100, 50); f("mapy", "Map Y", 0, 100, 50); f("chaos", "Chaos", 0, 100, 0);
	for (int i = 0; i < kParts; ++i) f("dens" + S(i + 1), S(kPartNames[i]) + " Density", 0, 100, 50);
	f("drift", "Drift", 0, 100, 0); f("drop", "Drop", 0, 100, 50); f("ghost", "Ghost", 0, 100, 50); f("late", "Late", 0, 100, 50); f("roll", "Roll", 0, 100, 30); c("repeat", "Repeat", { "Off", "1", "2", "4" }, 0); n("take", "Take", 1, 250, 1);
	b("sync", "Sync", true); c("div", "Division", { "1/32", "1/16", "1/8" }, 0); f("rate", "Rate", 30, 300, 120, " BPM"); f("swing", "Swing", 0, 100, 0); n("vel", "Velocity", 1, 127, 90); n("acc", "Accent", 1, 127, 127); b("accents", "Accents", true); b("play", "Play", true); n("channel", "Channel", 1, 16, 1); b("listen", "Listen", false);
	const int len[] { 16, 12, 8 }, note[] { 36, 38, 42 }, m[3][4] { { 3, 0, 8, 6 }, { 8, 4, 16, 15 }, { 2, 0, 3, 1 } };
	const auto sign = IA().withStringFromValueFunction([](int v, int) { return v > 0 ? "+" + S(v) : S(v); }), pitch = IA().withStringFromValueFunction([](int v, int) { return juce::MidiMessage::getMidiNoteName(v, true, true, 3); });
	for (int i = 0; i < kParts; ++i) {
		const S k(i + 1), t = S(kPartNames[i]) + " "; const auto q = (size_t) i; b("on" + k, t + "On", true); b("drifts" + k, t + "Drift", i > 0); n("len" + k, t + "Length", 1, 32, len[q]); n("rot" + k, t + "Rotate", -16, 16, 0, sign); n("note" + k, t + "Note", 0, 127, note[q], pitch);
		n("ma" + k, t + "Modulo 1", 1, 16, m[q][0]); n("sa" + k, t + "Shift 1", 0, 15, m[q][1]); c("op" + k, t + "Join", { "Either", "Both" }, i == 2); n("mb" + k, t + "Modulo 2", 1, 16, m[q][2]); n("sb" + k, t + "Shift 2", 0, 15, m[q][3]);
	}
	return l;
}

DrumMapProcessor::DrumMapProcessor() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "DrumMap", layout()), snapshots(apvts, { "play", "sync", "div", "channel", "listen" })
{
	for (size_t i = 0; i < gParts; ++i) gp[i] = apvts.getRawParameterValue(kIds[i]); for (int p = 0; p < kParts; ++p) for (int i = 0; i < pCount; ++i) gp[(size_t) (gParts + p * pCount + i)] = apvts.getRawParameterValue(juce::String(kPartIds[i]) + juce::String(p + 1));
	out.ensureSize(8192);
}

Settings DrumMapProcessor::settings() const
{
	auto g = [this](int i) { return gp[(size_t) i]->load(std::memory_order_relaxed); }; auto n = [&](int i, int lo, int hi) { return juce::jlimit(lo, hi, juce::roundToInt(g(i))); }; auto b = [&](int i) { return g(i) > .5f; }; auto u = [&](int i) { return juce::jlimit(0.0, 1.0, (double) g(i) / 100); }; Settings s;
	s.mode = n(gMode, 0, 2); s.x = u(gX); s.y = u(gY); s.chaos = u(gChaos); s.drift = u(gDrift); s.drop = u(gDrop); s.ghost = u(gGhost); s.late = u(gLate); s.roll = u(gRoll); const int bars = n(gRepeat, 0, 3); s.repeat = bars == 3 ? 4 : bars; s.take = n(gTake, 1, 250);
	s.sync = b(gSync); s.div = n(gDiv, 0, 2); s.rate = juce::jlimit(30.0f, 300.0f, g(gRate)); s.swing = u(gSwing); s.vel = n(gVel, 1, 127); s.acc = n(gAcc, 1, 127); s.accents = b(gAccents); s.play = b(gPlay);
	for (int p = 0; p < kParts; ++p) { auto& q = s.part[(size_t) p]; const int o = gParts + p * pCount; q.on = b(o + pOn); q.drift = b(o + pDrifts); q.density = u(o + pDens); q.length = n(o + pLen, 1, 32); q.rotate = n(o + pRot, -16, 16); q.note = n(o + pNote, 0, 127); q.m1 = n(o + pMa, 1, 16); q.s1 = n(o + pSa, 0, 15); q.m2 = n(o + pMb, 1, 16); q.s2 = n(o + pSb, 0, 15); q.both = b(o + pOp); }
	return s;
}
void DrumMapProcessor::newTake()
{
	const int was = value("take"); int t = 1 + juce::Random::getSystemRandom().nextInt(249); if (t >= was) ++t; auto& p = *apvts.getParameter("take"); p.beginChangeGesture(); p.setValueNotifyingHost(p.convertTo0to1((float) t)); p.endChangeGesture();
}
juce::MidiMessageSequence DrumMapProcessor::clip(int bars, double& beats) const
{
	struct N { double a, b; int p, v; }; std::vector<N> l; const auto s = settings(); const Rhythm r(s, shown.shift.load()); const auto k0 = bar(), org = shown.origin.load(); const double sb = stepBeats(s), sixty = kNoteTime * (s.sync ? shown.bpm.load() : s.rate) / 60; const int ch = value("channel"); beats = bars * kBar * sb;
	for (int k = 0; k < bars * kBar; ++k) for (int p = 0; p < kParts; ++p) if (s.part[(size_t) p].on) Rhythm::notes(r.at(p, k0 + k), [&](double t, int v, double len) { const double a = std::round((k + swung(s, k0 + k + org) + t) * sb * 960); if (a < beats * 960 - 1) l.push_back({ a, juce::jmin(beats * 960, a + juce::jmax(10.0, std::round(juce::jmin(sixty, len * sb) * 960))), s.part[(size_t) p].note, v }); });
	std::stable_sort(l.begin(), l.end(), [](const N& a, const N& b) { return a.a < b.a; }); for (size_t i = 0; i < l.size(); ++i) for (size_t j = i + 1; j < l.size() && l[j].a < l[i].b; ++j) if (l[j].p == l[i].p) { l[i].b = l[j].a; break; }
	juce::MidiMessageSequence m; for (const auto& e : l) if (e.b > e.a) { m.addEvent(juce::MidiMessage::noteOn(ch, e.p, (juce::uint8) e.v), e.a); m.addEvent(juce::MidiMessage::noteOff(ch, e.p), e.b); } m.sort(); m.updateMatchedPairs(); return m;
}

// ---- suono
void DrumMapProcessor::prepareToPlay(double r, int) { sr = r; player.prepare(r); kit.prepare(r); sounding = 0; shown.run = false; }
void DrumMapProcessor::offs(juce::MidiBuffer& m, double until)
{
	for (int i = 0; i < sounding;) if (on[(size_t) i].end <= until) { m.addEvent(juce::MidiMessage::noteOff(on[(size_t) i].channel, on[(size_t) i].pitch), juce::jmax(0, (int) on[(size_t) i].end)); on[(size_t) i] = on[(size_t) --sounding]; } else ++i;
}
void DrumMapProcessor::halt(juce::MidiBuffer& m, int at) { offs(m, at); for (int i = 0; i < sounding; ++i) m.addEvent(juce::MidiMessage::noteOff(on[(size_t) i].channel, on[(size_t) i].pitch), at); sounding = 0; }

void DrumMapProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0) return; out.clear(); const auto s = settings(); const int ch = juce::jlimit(1, 16, juce::roundToInt(gp[gChannel]->load())); const bool listen = gp[gListen]->load() > .5f; const auto rx = std::memory_order_relaxed;
	Clock c; if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) {
		if (const auto b = p->getBpm(); b.hasValue() && *b > 0) c.bpm = *b;
		if (const auto q = p->getPpqPosition(); q.hasValue()) { c.ppq = *q; c.playing = p->getIsPlaying(); }
		if (const auto q = p->getLoopPoints(); q.hasValue() && p->getIsLooping()) { c.loop = true; c.loopStart = q->ppqStart; c.loopEnd = q->ppqEnd; }
	}
	c.block = n * c.bpm / 60 / sr.load(rx) * 1.01; if (again.exchange(false)) player.restart();
	player.run(c, n, s, [&](int at, int part, int vel, double len) {
		const int pitch = s.part[(size_t) part].note; offs(out, at); for (int i = 0; i < sounding; ++i) if (auto& o = on[(size_t) i]; o.pitch == pitch && o.channel == ch) { if (o.start == at) return; out.addEvent(juce::MidiMessage::noteOff(ch, pitch), at); o = on[(size_t) --sounding]; break; }      // due parti sulla stessa nota: una basta
		out.addEvent(juce::MidiMessage::noteOn(ch, pitch, (juce::uint8) vel), at); if (sounding < (int) on.size()) on[(size_t) sounding++] = { pitch, ch, at + len, at }; if (listen) kit.hit(at, part, vel);
	}, [&] { halt(out, 0); });
	out.addEvents(midi, 0, n, 0); offs(out, n - 1); for (int i = 0; i < sounding; ++i) { on[(size_t) i].end -= n; on[(size_t) i].start -= n; } midi.swapWith(out);
	kit.add(buf.getWritePointer(0), buf.getWritePointer(juce::jmin(1, buf.getNumChannels() - 1)), n);
	shown.run.store(player.running, rx); shown.waits.store(s.sync && ! c.playing, rx); shown.pos.store(player.pos, rx); shown.origin.store(player.origin, rx); shown.shift.store(player.shift, rx); shown.bpm.store(c.bpm, rx);
}
void DrumMapProcessor::processBlockBypassed(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) { buf.clear(); if (sounding > 0) { out.clear(); halt(out, 0); out.addEvents(midi, 0, -1, 0); midi.swapWith(out); } shown.run = false; }

// ---- stato: parametri e snapshot
void DrumMapProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr); if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void DrumMapProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy()); editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
}

juce::AudioProcessorEditor* DrumMapProcessor::createEditor() { return new DrumMapEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DrumMapProcessor(); }
