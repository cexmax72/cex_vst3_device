#include "Processor.h"
#include "Editor.h"

using namespace cexpm;
namespace {
constexpr const char* kIds[] { "source", "scale", "root", "note1", "note2", "note3", "note4", "note5", "note6", "note7", "note8", "octave", "latch", "index", "change", "walk", "every", "rate", "sync", "play", "gate", "rests", "velocity", "accent", "channel", "listen" };
enum { gSource, gScale, gRoot, gNote, gOctave = gNote + 8, gLatch, gIndex, gChange, gWalk, gEvery, gRate, gSync, gPlay, gGate, gRests, gVelocity, gAccent, gChannel, gListen };
static_assert(std::size(kIds) == gListen + 1);
}

juce::AudioProcessorValueTreeState::ParameterLayout PermuteProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using IA = juce::AudioParameterIntAttributes; using S = juce::String; juce::AudioProcessorValueTreeState::ParameterLayout l;
	auto b = [&](const S& id, const S& name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, def)); };
	auto c = [&](const S& id, const S& name, juce::StringArray v, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, v, def)); };
	auto n = [&](const S& id, const S& name, int lo, int hi, int def, const IA& a = {}) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, lo, hi, def, a)); };
	auto f = [&](const S& id, const S& name, float lo, float hi, float def, int dec) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, juce::NormalisableRange<float>(lo, hi), def, FA().withLabel("%").withStringFromValueFunction([dec](float v, int) { return (dec ? S(v, dec) : S(juce::roundToInt(v))) + "%"; }))); };
	juce::StringArray sc, rt, wk; for (const auto& s : kScale) sc.add(s.name); for (const auto* s : kRateNames) rt.add(s); for (const auto* s : kWalkNames) wk.add(s);
	c("source", "Source", { "Scale", "Keys" }, 0); c("scale", "Scale", sc, 0); c("root", "Root", { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" }, 0); for (int i = 1; i <= kMax; ++i) b("note" + S(i), "Note " + S(i), true); n("octave", "Octave", 0, 7, 3); b("latch", "Latch", false);
	f("index", "Index", 0, 100, 30.6f, 1); n("change", "Change", 0, 6, 6, IA().withStringFromValueFunction([](int v, int) { return "last " + S(v + 2); }).withValueFromStringFunction([](const S& s) { return s.retainCharacters("0123456789").getIntValue() - 2; }));
	c("walk", "Walk", wk, Next); c("every", "Every", { "1", "2", "4", "8" }, 0); c("rate", "Rate", rt, 2); b("sync", "Sync", true); b("play", "Play", true); f("gate", "Gate", 5, 150, 60, 0); n("rests", "Rests", 0, 8, 0); n("velocity", "Velocity", 1, 127, 90); n("accent", "Accent", 0, 64, 20, IA().withStringFromValueFunction([](int v, int) { return "+" + S(v); }));
	n("channel", "Channel", 1, 16, 1); b("listen", "Listen", false);
	return l;
}

PermuteProcessor::PermuteProcessor() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Permute", layout()), snapshots(apvts, { "play", "sync", "latch", "channel", "listen" })
{
	for (size_t i = 0; i < std::size(kIds); ++i) gp[i] = apvts.getRawParameterValue(kIds[i]);
	out.ensureSize(4096);
}

Settings PermuteProcessor::settings() const
{
	auto g = [this](int i) { return (double) gp[(size_t) i]->load(std::memory_order_relaxed); }; auto n = [&](int i) { return juce::roundToInt(g(i)); }; Settings s;
	s.keys = n(gSource) > 0; s.scale = juce::jlimit(0, kScales - 1, n(gScale)); s.root = juce::jlimit(0, 11, n(gRoot)); for (int i = 0; i < kMax; ++i) s.on[(size_t) i] = n(gNote + i) > 0; s.octave = n(gOctave); s.latch = n(gLatch) > 0;
	s.melody = { g(gIndex), juce::jlimit(0, 6, n(gChange)), juce::jlimit(0, kWalks - 1, n(gWalk)), juce::jlimit(0, kEverys - 1, n(gEvery)) }; s.rate = juce::jlimit(0, kRates - 1, n(gRate)); s.sync = n(gSync) > 0; s.play = n(gPlay) > 0; s.gate = g(gGate); s.rests = n(gRests); s.velocity = n(gVelocity); s.accent = n(gAccent); return s;
}
Notes PermuteProcessor::notes() const
{
	const auto s = settings(); if (! s.keys) return fromScale(s); Notes r; auto k = shown.keys.load(); for (; k & 255; k >>= 8) r.pitch[(size_t) r.n++] = (int) (k & 255) - 1; return r;
}
juce::int64 PermuteProcessor::cycle() const { const int n = notes().n, L = n + value("rests"); return n ? juce::jmax<juce::int64>(0, shown.step.load()) / L : 0; }
void PermuteProcessor::setNumber(int t)
{
	const int n = notes().n; if (n == 0) return; auto& p = *apvts.getParameter("index"); p.beginChangeGesture(); p.setValueNotifyingHost(p.convertTo0to1((float) indexFor(settings().melody, n, juce::jlimit(0, total(n) - 1, t), change()))); p.endChangeGesture();
}
void PermuteProcessor::put(int note, int step)
{
	const int n = notes().n; if (step < 0 || step >= n) return; auto o = unrank(number(), n); for (int i = 0; i < n; ++i) if (o[(size_t) i] == note && i != step) { std::swap(o[(size_t) i], o[(size_t) step]); setNumber(rank(o, n)); return; }
}
juce::MidiMessageSequence PermuteProcessor::clip(int cycles, double& beats) const
{
	const auto s = settings(); const auto q = notes(); const auto k = change(); const int L = q.n + s.rests, ch = value("channel"); const double tk = kBeats[s.rate] * 960; beats = cycles * L * kBeats[s.rate]; juce::MidiMessageSequence m; if (q.n == 0) return m;
	struct N { double a, b; int p, v; }; std::vector<N> l; for (int c = 0; c < cycles; ++c) { const auto o = unrank(numberAt(s.melody, q.n, k + c), q.n); for (int i = 0; i < q.n; ++i) { const double a = std::round((c * L + i) * tk); l.push_back({ a, juce::jmin(beats * 960, a + juce::jmax(10.0, std::round(tk * s.gate / 100))), q.pitch[(size_t) o[(size_t) i]], velocityOf(s, i) }); } }
	for (size_t i = 0; i < l.size(); ++i) for (size_t j = i + 1; j < l.size() && l[j].a < l[i].b; ++j) if (l[j].p == l[i].p) { l[i].b = l[j].a; break; }
	for (const auto& e : l) { m.addEvent(juce::MidiMessage::noteOn(ch, e.p, (juce::uint8) e.v), e.a); m.addEvent(juce::MidiMessage::noteOff(ch, e.p), e.b); } m.sort(); m.updateMatchedPairs(); return m;
}

// ---- suono
void PermuteProcessor::prepareToPlay(double r, int)
{
	sr = r; player.prepare(r); tone.prepare(r); sounding = 0; shown.run = false; shown.step = 0; const auto s = settings(); wasKeys = s.keys; wasLatch = s.latch;
	if (s.keys && s.latch) { for (auto k = shown.keys.load(); k & 255; k >>= 8) player.toggle((int) (k & 255) - 1, s); } else shown.keys = 0;       // con Latch le note restano anche se la DAW ferma e riavvia il plug-in
}
void PermuteProcessor::offs(juce::MidiBuffer& m, double until)
{
	for (int i = 0; i < sounding;) if (on[(size_t) i].end <= until) { m.addEvent(juce::MidiMessage::noteOff(on[(size_t) i].channel, on[(size_t) i].pitch), juce::jmax(0, (int) on[(size_t) i].end)); on[(size_t) i] = on[(size_t) --sounding]; } else ++i;
}
void PermuteProcessor::halt(juce::MidiBuffer& m, int at) { offs(m, at); for (int i = 0; i < sounding; ++i) m.addEvent(juce::MidiMessage::noteOff(on[(size_t) i].channel, on[(size_t) i].pitch), at); sounding = 0; tone.halt(at); }

void PermuteProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0) return; out.clear(); const auto s = settings(); const int ch = juce::jlimit(1, 16, juce::roundToInt(gp[gChannel]->load())); const bool listen = gp[gListen]->load() > .5f; const auto rx = std::memory_order_relaxed;
	Clock c; if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) {
		if (const auto b = p->getBpm(); b.hasValue() && *b > 0) c.bpm = *b;
		if (const auto q = p->getPpqPosition(); q.hasValue()) { c.ppq = *q; c.playing = p->getIsPlaying(); }
		if (const auto q = p->getLoopPoints(); q.hasValue() && p->getIsLooping()) { c.loop = true; c.loopStart = q->ppqStart; c.loopEnd = q->ppqEnd; }
	}
	const double ps = c.bpm / 60 / sr.load(rx); c.block = n * ps * 1.01;
	if (s.keys != wasKeys) { wasKeys = s.keys; halt(out, 0); if (s.keys) { for (int p = 0; p < 128; ++p) if (player.down().test((size_t) p)) for (int k = 1; k <= 16; ++k) out.addEvent(juce::MidiMessage::noteOff(k, p), 0); } else player.restart(); }       // note passate prima di scegliere Keys
	if (s.latch != wasLatch) { wasLatch = s.latch; if (s.latch) player.latchOn(); else if (s.keys && player.notes(s).n == 0) halt(out, 0); }
	if (forget.exchange(false)) { player.prepare(sr.load(rx)); halt(out, 0); }
	for (int w = 0; w < 2; ++w) for (auto k = clicks[(size_t) w].exchange(0); k != 0; k &= k - 1) { int b = 0; while (! (k >> b & 1)) ++b; if (s.keys && player.toggle(w * 64 + b, s)) halt(out, 0); }
	int done = 0;
	auto run = [&](int to) {
		if (to <= done && done > 0) return; const int m = to - done; if (m <= 0) return; auto q = c; q.ppq += done * ps; if (q.loop && c.ppq < q.loopEnd - 1e-9 && q.ppq >= q.loopEnd - 1e-9) q.ppq -= q.loopEnd - q.loopStart;
		player.run(q, m, s, [&](int at, int pitch, int vel, double len) {
			at += done; offs(out, at); for (int i = 0; i < sounding; ++i) if (on[(size_t) i].pitch == pitch && on[(size_t) i].channel == ch) { out.addEvent(juce::MidiMessage::noteOff(ch, pitch), at); on[(size_t) i] = on[(size_t) --sounding]; break; }
			out.addEvent(juce::MidiMessage::noteOn(ch, pitch, (juce::uint8) vel), at); if (sounding < (int) on.size()) on[(size_t) sounding++] = { pitch, ch, at + len }; if (listen) tone.note(at, pitch, vel, len); shown.pitch.store(pitch, rx); shown.vel.store(vel, rx); shown.count.fetch_add(1, rx);
		}, [&](int at) { halt(out, at + done); });
		done = to;
	};
	for (const auto m : midi) {
		const auto e = m.getMessage(); const int at = juce::jlimit(0, n - 1, m.samplePosition); run(at);
		if (e.isNoteOnOrOff()) { if (player.key(e.getNoteNumber(), e.isNoteOn(), s)) halt(out, at); if (! s.keys) out.addEvent(e, at); }
		else { if (e.isAllNotesOff() || e.isAllSoundOff()) for (int p = 0; p < 128; ++p) if (player.down().test((size_t) p) && player.key(p, false, s)) halt(out, at); out.addEvent(e, at); }
	}
	run(n); offs(out, n - 1); for (int i = 0; i < sounding; ++i) on[(size_t) i].end -= n; midi.swapWith(out);
	tone.add(buf.getWritePointer(0), buf.getWritePointer(juce::jmin(1, buf.getNumChannels() - 1)), n);
	if (s.keys) { const auto q = player.notes(s); juce::uint64 k = 0; for (int i = q.n; --i >= 0;) k = k << 8 | (juce::uint64) (q.pitch[(size_t) i] + 1); shown.keys.store(k, rx); }
	shown.run.store(player.running, rx); shown.waits.store(s.sync && ! c.playing, rx); shown.step.store(player.step, rx);
}
void PermuteProcessor::processBlockBypassed(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) { buf.clear(); if (sounding > 0) { out.clear(); halt(out, 0); out.addEvents(midi, 0, -1, 0); midi.swapWith(out); } shown.run = false; }

// ---- stato: parametri, snapshot e, con Latch, le note tenute
void PermuteProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); if (value("source") && value("latch")) t.setProperty("keys", juce::String::toHexString((juce::int64) shown.keys.load()), nullptr); t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr); if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void PermuteProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); snapshots.fromTree(t.getChildWithName("SNAPSHOTS")); const auto k = (juce::uint64) t.getProperty("keys").toString().getHexValue64(); for (auto& c : clicks) c = 0; forget = true; shown.keys = k; for (auto q = k; q & 255; q >>= 8) click((int) (q & 255) - 1);
}

juce::AudioProcessorEditor* PermuteProcessor::createEditor() { return new PermuteEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PermuteProcessor(); }
