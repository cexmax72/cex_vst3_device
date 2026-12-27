// Prove di Cex Permute senza DAW. Uso: permute_test <parte> <cartella>
//   dsp    numeri degli ordini e note suonate contro lo script del device M4L
//   use    loop, salti, note tenute, Latch, canale, ascolto, snapshot, clip MIDI, stato
//   stress valori a caso a quattro frequenze: nessuna nota appesa, niente NaN, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/permute/Processor.h"
#include "../plugins/permute/Editor.h"
#include "PermuteCases.h"
#include <cstdio>
#include <map>
#include <thread>
using namespace cexpm; using P = PermuteProcessor;
static int bad = 0; static constexpr int kLeft = juce::ModifierKeys::leftButtonModifier;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
static juce::String num(double v, int d) { return d == 0 ? juce::String(juce::roundToInt(v)) : juce::String(v, d); }
struct Head : juce::AudioPlayHead {
	double ppq = 0, bpm = 120, ls = 0, le = 0; int sig = 4, den = 4; bool play = true, loop = false;
	juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(play); i.setTimeSignature(juce::AudioPlayHead::TimeSignature { sig, den }); const double b = 4.0 * sig / den; i.setPpqPositionOfLastBarStart(std::floor(ppq / b) * b); if (loop) { i.setIsLooping(true); i.setLoopPoints(juce::AudioPlayHead::LoopPoints { ls, le }); } return i; }
};
struct Out { double at; int pitch, vel, ch; double len; };
struct Rig {
	P p; Head h; double sr; juce::MidiBuffer m; std::vector<Out> n; std::map<int, size_t> open; juce::int64 now = 0; int wrong = 0; float peak = 0; bool nan = false;
	Rig(double s, int block) : sr(s) { p.setRateAndBufferSizeDetails(s, block); p.setPlayHead(&h); p.prepareToPlay(s, block); }
	void set(const juce::String& id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const juce::String& id) { return p.apvts.getRawParameterValue(id)->load(); }
	void key(int k, bool on, int at = 0) { m.addEvent(on ? juce::MidiMessage::noteOn(1, k, .8f) : juce::MidiMessage::noteOff(1, k), at); }
	void take(int k)
	{
		int prev = 0; for (const auto e : m) { const auto q = e.getMessage(); if (e.samplePosition < prev || e.samplePosition >= k) ++wrong; prev = e.samplePosition; const int id = q.getChannel() * 128 + q.getNoteNumber(); const double t = (double) (now + e.samplePosition) / sr;
			if (q.isNoteOn()) { if (open.count(id)) ++wrong; open[id] = n.size(); n.push_back({ t, q.getNoteNumber(), q.getVelocity(), q.getChannel(), -1 }); } else if (q.isNoteOff() && open.count(id)) { n[open[id]].len = t - n[open[id]].at; open.erase(id); } else if (q.isAllNotesOff()) for (int i = 0; i < 128; ++i) open.erase(q.getChannel() * 128 + i); } m.clear();
	}
	void run(int samples, int block)
	{
		juce::AudioBuffer<float> b(2, block);
		for (int d = 0; d < samples;) { const int k = juce::jmin(block, samples - d); b.setSize(2, k, false, false, true); p.processBlock(b, m); take(k); now += k; for (int c = 0; c < 2; ++c) for (int i = 0; i < k; ++i) { const float v = b.getSample(c, i); nan |= ! std::isfinite(v); peak = juce::jmax(peak, std::abs(v)); } d += k; if (h.play) { h.ppq += k / sr * h.bpm / 60; if (h.loop && h.ppq >= h.le - 1e-9) h.ppq -= h.le - h.ls; } }
	}
	void live(double seconds) { const int k = (int) (sr * .01); for (int i = 0; i < (int) (seconds * 100); ++i) { run(k, k); juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } }
	juce::String heard(size_t from = 0, size_t count = 99) const { juce::String s; for (size_t i = from; i < n.size() && i < from + count; ++i) s << n[i].pitch << " "; return s.trimEnd(); }
};
static void dsp()
{
	int wrong = 0; for (const auto& c : kPermuteNumbers) { const Melody m { c.index, c.change, c.walk, c.every }; if (numberAt(m, c.n, changeOf(m, c.cycle)) != c.number) ++wrong; } check(wrong == 0, "numeri uguali al device: " + juce::String((int) std::size(kPermuteNumbers) - wrong) + " su " + juce::String((int) std::size(kPermuteNumbers)));
	wrong = 0; for (int n = 1; n <= 8; ++n) for (int q = 0; q < kFact[n]; ++q) if (rank(unrank(q, n), n) != q || bellRank(bellOrder(q, n), n) != q) ++wrong; check(wrong == 0, "tutti gli ordini da 1 a 8 note, andata e ritorno");
	wrong = 0; for (int n = 2; n <= 8; ++n) for (int q = 0; q < kFact[n]; ++q) { const auto a = bellOrder(q, n), b = bellOrder((q + 1) % kFact[n], n); int d = 0; for (int i = 0; i < n; ++i) d += a[(size_t) i] != b[(size_t) i]; if (d != 2) ++wrong; } check(wrong == 0, "Swap cambia sempre due note");
	{ Rig r(48000, 64); wrong = 0; for (int w = 0; w < 4; ++w) for (int t = 0; t < 40320; t += 7) { r.set("walk", (float) w); r.set("change", (float) (t % 7)); r.p.setNumber(t); if (r.p.number() != t) ++wrong; } check(wrong == 0, "ogni numero si ritrova dal parametro Index"); }
	for (const auto& q : kPermuteRuns) {
		Rig r(48000, 480); for (const auto& t : juce::StringArray::fromTokens(q.set, " ", "")) r.set(t.upToFirstOccurrenceOf("=", false, false), t.fromFirstOccurrenceOf("=", false, false).getFloatValue()); r.h.bpm = q.bpm; r.h.ppq = q.start; const auto ks = juce::StringArray::fromTokens(q.keys, " ", "");
		for (int t = 0; t < (int) (q.seconds * 1000); t += 10) { for (const auto& k : ks) { const auto a = juce::StringArray::fromTokens(k, ",", ""); if (a.size() == 3 && a[0].getIntValue() == t) r.key(a[1].getIntValue(), a[2].getIntValue() > 0); } r.run(480, 480); }
		int same = 0, late = 0; double far = 0, dl = 0; const auto k = juce::jmin(r.n.size(), q.notes.size()); for (size_t i = 0; i < k; ++i) { const auto& a = r.n[i]; const auto& b = q.notes[i]; const double d = std::abs(a.at * 1000 - b.ms); if (a.pitch == b.pitch && a.vel == b.vel && d < 1) { ++same; far = juce::jmax(far, d); if (a.len > 0 && i + 1 < k && r.n[i + 1].pitch != a.pitch) dl = juce::jmax(dl, a.len * 1000 - b.len); } else if (++late < 4) std::printf("      nota %d: %d a %.1f ms, il device %d a %.1f\n", (int) i, a.pitch, a.at * 1000, b.pitch, b.ms); }
		const auto extra = (int) q.notes.size() - (int) r.n.size(); check(late == 0 && extra >= 0 && extra <= 2 && same > 30 && dl < 1, juce::String("note, ") + q.name + ": " + juce::String(same) + " uguali su " + juce::String((int) q.notes.size()) + ", scarto massimo " + num(far, 2) + " ms");
	}
}
static void use()
{
	{ Rig r(48000, 64); r.set("rate", 2); r.set("walk", 0); r.set("index", 0); r.h.loop = true; r.h.ls = 0; r.h.le = 4; r.run(48000 * 20, 64); check(r.n.size() == 80 && r.heard(0, 9) == "60 62 64 65 67 69 71 72 60" && r.wrong == 0, "loop di una battuta, dieci giri: " + juce::String((int) r.n.size()) + " note su 80"); }
	{ Rig r(48000, 700); r.set("rate", 2); r.set("walk", 0); r.set("gate", 100); r.h.loop = true; r.h.ls = 1; r.h.le = 3.5; r.h.ppq = 1; r.run(48000 * 25, 700); check(std::abs((int) r.n.size() - 100) <= 1 && r.wrong == 0, "loop di 2,5 battiti con blocchi da 700: " + juce::String((int) r.n.size()) + " note su 100"); }
	{ Rig r(48000, 256); r.set("rate", 2); r.run(48000 * 4, 256); const auto a = r.heard(8, 8); r.n.clear(); r.h.ppq = 4; r.run(48000 * 2, 256); check(r.heard(0, 8) == a, "tornando allo stesso punto suona la stessa melodia"); r.h.play = false; r.run(256, 256); check(r.open.empty(), "fermando la DAW nessuna nota resta appesa"); const auto k = r.n.size(); r.run(48000, 256); check(r.n.size() == k && r.p.shown.waits, "fermo: niente note"); r.set("sync", 0); r.run(48000, 256); check(r.n.size() >= k + 4, "senza Sync va da solo"); r.set("play", 0); r.run(256, 256); check(r.open.empty() && ! r.p.shown.run, "Play spento ferma tutto"); }
	{ Rig r(48000, 256); r.set("play", 0); r.key(50, true, 3); r.m.addEvent(juce::MidiMessage::controllerEvent(1, 74, 40), 9); r.run(256, 256); check(r.n.size() == 1 && r.n[0].pitch == 50, "con Scale le note in arrivo passano"); r.set("source", 1); r.run(256, 256); check(r.open.empty(), "scegliendo Keys la nota passata si ferma"); r.n.clear(); r.key(55, true); r.run(256, 256); check(r.n.empty() && r.p.notes().n == 2, "con Keys le note in arrivo restano dentro"); }
	{ Rig r(48000, 480); r.set("source", 1); r.set("rate", 3); r.set("walk", 0); r.set("index", 0); r.run(4800 + 960, 480); r.key(64, true, 100); r.key(60, true, 100); r.key(67, true, 100); r.run(48000, 480); check(r.heard(0, 4) == "60 64 67 60" && std::abs(r.n[0].at - .125) < .001, "Keys: il ciclo parte al passo dopo il primo tasto"); r.m.addEvent(juce::MidiMessage::allNotesOff(1), 0); r.run(480, 480); check(r.p.notes().n == 0 && r.open.empty(), "All notes off"); }
	{ Rig r(48000, 480); r.set("source", 1); r.set("latch", 1); for (int k : { 60, 63, 67 }) r.key(k, true); r.run(4800, 480); for (int k : { 60, 63, 67 }) r.key(k, false); r.run(48000, 480); check(r.p.notes().n == 3 && r.n.size() > 3, "Latch tiene le note"); juce::MemoryBlock a; r.p.getStateInformation(a); { Rig q(48000, 480); q.p.setStateInformation(a.getData(), (int) a.getSize()); q.run(48000, 480); check(q.p.notes().n == 3 && q.n.size() > 3, "e riaprendo il progetto ci sono ancora"); q.p.prepareToPlay(44100, 480); q.sr = 44100; q.open.clear(); q.run(44100, 480); check(q.p.notes().n == 3, "anche dopo un cambio di frequenza"); } r.p.click(70); r.run(480, 480); const int four = r.p.notes().n; r.p.click(70); r.p.click(60); r.run(480, 480); check(four == 4 && r.p.notes().n == 2, "la tastiera della finestra aggiunge e toglie"); r.key(48, true); r.run(480, 480); check(r.p.notes().n == 1, "un tasto nuovo ricomincia"); r.set("latch", 0); r.key(48, false); r.run(480, 480); check(r.p.notes().n == 0 && r.open.empty(), "Latch spento lascia le note"); }
	{ Rig r(48000, 480); r.set("channel", 7); r.set("listen", 1); r.run(48000, 480); check(r.n[0].ch == 7 && r.peak > .05f && r.peak < .9f, "canale 7 e Listen, picco " + num(r.peak, 2)); r.set("listen", 0); r.run(96000, 480); r.peak = 0; r.run(48000, 480); check(r.peak == 0, "senza Listen non esce suono"); r.set("channel", 3); r.run(48000, 480); check(r.wrong == 0 && r.open.size() <= 1, "cambiando canale nessuna nota resta appesa"); juce::AudioBuffer<float> b(2, 480); r.run(480 * 3, 480); r.p.processBlockBypassed(b, r.m); r.take(480); check(r.open.empty(), "escluso dalla DAW: note fermate"); }
	{ Rig r(48000, 480); r.set("walk", 0); r.p.setNumber(1233); r.p.snapshots.store(3); r.set("index", 80); r.set("note3", 0); r.set("play", 0); r.p.snapshots.recall(3); check(r.p.number() == 1233 && r.p.notes().n == 8 && r.get("play") < .5f, "snapshot: torna la melodia, Play non cambia"); r.p.put(0, 7); check(unrank(r.p.number(), 8)[7] == 0, "una nota spostata a mano"); r.p.snapshots.store(15); r.p.editorWidth = 900; juce::MemoryBlock a, b; r.p.getStateInformation(a); P q; q.setStateInformation(a.getData(), (int) a.getSize()); q.getStateInformation(b); check(a == b && q.number() == r.p.number() && q.snapshots.isFull(15) && q.editorWidth == 900, "lo stato riletto e' identico"); juce::MemoryBlock j; j.append("CEX rotto", 9); q.setStateInformation(j.getData(), 9); check(q.number() == r.p.number(), "uno stato rovinato non cambia niente"); }
	{ Rig r(48000, 480); r.set("rate", 2); r.set("rests", 3); r.set("gate", 150); double beats = 0; const auto s = r.p.clip(8, beats); int n = 0; for (const auto* e : s) n += e->message.isNoteOn(); check(beats == 44 && n == 64, "clip MIDI di otto melodie: " + juce::String(n) + " note in " + num(beats, 0) + " battiti"); r.run(48000 * 22, 480); int same = 0, i = 0; for (const auto* e : s) if (e->message.isNoteOn()) { if (i < (int) r.n.size() && r.n[(size_t) i].pitch == e->message.getNoteNumber()) ++same; ++i; } check(same == 64, "e sono le stesse che si sentono");
	  const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("cex_pm_prova.mid"); r.h.ppq = 0; check(PermuteEditor::writeClip(r.p, 1, f), "file MIDI scritto"); juce::MidiFile m; { juce::FileInputStream in(f); check(m.readFrom(in) && m.getTimeFormat() == 960 && m.getNumTracks() == 1 && std::abs(m.getLastTimestamp() - 5.5 * 960) < 1, "il file dura quanto deve, pause comprese"); } f.deleteFile(); for (int k = 1; k < 9; ++k) r.set("note" + juce::String(k), 0); check(! PermuteEditor::writeClip(r.p, 1, f), "senza note niente file"); }
}
static void stress()
{
	std::vector<std::thread> th; std::array<juce::String, 4> msg; std::array<bool, 4> good {}; const double rates[] { 44100, 48000, 96000, 192000 }; std::array<std::unique_ptr<Rig>, 4> rig; for (size_t i = 0; i < 4; ++i) rig[i] = std::make_unique<Rig>(rates[i], 1024);
	for (size_t n = 0; n < 4; ++n) th.emplace_back([&, n] {
		auto& r = *rig[n]; juce::Random q((int) n + 9);
		for (int round = 0; round < 400; ++round) {
			for (auto* p : r.p.getParameters()) if (q.nextFloat() < .25f) p->setValueNotifyingHost(q.nextInt(5) == 0 ? (float) q.nextInt(2) : q.nextFloat()); for (int i = 0; i < 4; ++i) r.key(30 + q.nextInt(60), q.nextBool(), 0); if (q.nextInt(4) == 0) r.p.click(q.nextInt(128)); if (q.nextInt(9) == 0) r.m.addEvent(juce::MidiMessage::allNotesOff(1), 0);
			r.h.bpm = 20 + q.nextFloat() * 400; if (q.nextInt(4) == 0) r.h.ppq = q.nextFloat() * 500 - 20; r.h.play = q.nextInt(6) != 0; r.h.loop = q.nextInt(3) == 0; r.h.ls = std::floor(r.h.ppq); r.h.le = r.h.ls + .25 * (1 + q.nextInt(16)); if (q.nextBool()) { r.set("source", 1); } r.run((int) (r.sr * .15), 1 + q.nextInt(1024));
		}
		r.set("play", 0); r.set("source", 1); r.run(1024, 512); good[n] = ! r.nan && r.peak < 4 && r.open.empty() && r.n.size() > 150; msg[n] = num(rates[n] / 1000, 1) + " kHz, valori a caso: " + juce::String((int) r.n.size()) + " note, appese " + juce::String((int) r.open.size()) + ", picco " + num(r.peak, 2);
	});
	for (auto& t : th) t.join(); for (size_t i = 0; i < 4; ++i) check(good[i], msg[i]);
	auto cpu = [](const char* name, std::function<void(Rig&)> f, double sr = 48000) { Rig r(sr, 256); f(r); r.run((int) sr, 256); const auto t0 = juce::Time::getMillisecondCounterHiRes(); r.run((int) sr * 20, 256); const double pc = (juce::Time::getMillisecondCounterHiRes() - t0) / 200; check(pc < 5, juce::String("CPU ") + name + ": " + num(pc, 3) + "% di un core"); };
	cpu("a 48 kHz, partenza", [](Rig&) {}); cpu("a 48 kHz, 1/32 a 240 BPM con Listen", [](Rig& r) { r.h.bpm = 240; r.set("rate", 4); r.set("walk", 2); r.set("listen", 1); });
}

// ---------------------------------------------------------------- finestra
static void photo(juce::Component& c, const juce::File& f) { const auto im = c.createComponentSnapshot(c.getLocalBounds(), true, 1.0f); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); }
struct Hand
{
	juce::Component& ed;
	juce::MouseEvent ev(juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods, int clicks, bool moved) { const auto now = juce::Time::getCurrentTime(); return { juce::Desktop::getInstance().getMainMouseSource(), c->getLocalPoint(&ed, p), juce::ModifierKeys(mods), 0, 0, 0, 0, 0, c, c, now, c->getLocalPoint(&ed, d), now, clicks, moved }; }
	void click(float x, float y, int mods = kLeft, int clicks = 1) { drag(x, y, x, y, mods, clicks); }
	void drag(float x, float y, float x1, float y1, int mods = kLeft, int clicks = 1) { const juce::Point<float> a(x, y), b(x1, y1); auto* c = ed.getComponentAt(a.toInt()); if (c == nullptr) { std::printf("      niente a %g,%g\n", x, y); return; } c->mouseDown(ev(c, a, a, mods, clicks, false)); if (a != b) for (int i = 1; i <= 8; ++i) c->mouseDrag(ev(c, a + (b - a) * ((float) i / 8), a, mods, clicks, true)); if (clicks > 1) c->mouseDoubleClick(ev(c, b, a, mods, clicks, false)); c->mouseUp(ev(c, b, a, mods, clicks, a != b)); }
};
static void ui(const juce::File& dir)
{
	Rig r(48000, 480); std::unique_ptr<juce::AudioProcessorEditor> ed(r.p.createEditor()); check(ed != nullptr && ed->getWidth() == 1200 && ed->getHeight() == 720, "finestra 1200 x 720"); ed->setVisible(true); Hand h { *ed }; r.p.snapshots.store(0); r.live(1.9); photo(*ed, dir.getChildFile("Permute.png"));
	{ const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f); check(true, "disegno di tutta la finestra: " + num((juce::Time::getMillisecondCounterHiRes() - t0) / 20, 1) + " ms"); }
	auto order = [&] { return unrank(r.p.number(), r.p.notes().n); };
	{ r.h.play = false; r.run(480, 480); const auto a = order(); h.drag(290, 138, 690, 138); const auto b = order(); check(b[5] == a[0], "una nota si trascina su un altro passo"); const auto m = r.p.settings().melody; const int want = numberAt(m, 8, changeOf(m, r.p.cycle() + 3)); h.click(500, 112 + 26 * 4); check(r.p.number() == want, "un clic su una riga salta a quell'ordine"); }
	int dead = 0; for (const auto& [id, x, y] : std::vector<std::tuple<const char*, float, float>> { { "octave", 84.0f, 572.0f }, { "index", 400.0f, 508.0f }, { "change", 484.0f, 508.0f }, { "rate", 700.0f, 486.0f }, { "gate", 776.0f, 486.0f }, { "rests", 852.0f, 486.0f }, { "velocity", 700.0f, 590.0f }, { "accent", 776.0f, 590.0f } }) { const float a = r.get(id); h.drag(x, y, x, y + (r.p.apvts.getParameter(id)->getValue() > .5f ? 60.0f : -60.0f)); if (r.get(id) == a) { ++dead; std::printf("      ferma: %s\n", id); } h.click(x, y, kLeft, 2); if (std::abs(r.p.apvts.getParameter(id)->getValue() - r.p.apvts.getParameter(id)->getDefaultValue()) > 1e-4f) { ++dead; std::printf("      doppio clic: %s\n", id); } } check(dead == 0, "tutte le manopole si muovono e il doppio clic le riporta");
	{ auto flips = [&](const char* id, float x, float y) { const float a = r.get(id); h.click(x, y); const bool ok = r.get(id) != a; h.click(x, y); check(ok && r.get(id) == a, juce::String("tasto ") + id); }; flips("sync", 854, 588); flips("play", 854, 626); flips("listen", 973, 569); flips("latch", 281, 443); flips("note1", 61, 513); flips("note8", 311, 513); auto pick = [&](const char* id, float x, float y, float v) { h.click(x, y); check(std::abs(r.get(id) - v) < .1f, juce::String("scelta ") + id + " " + num(v, 0)); }; for (int i = 3; i >= 0; --i) { pick("walk", 424 + (float) i * 61.5f, 588, (float) i); pick("every", 424 + (float) i * 61.5f, 618, (float) i); } pick("root", 100, 474, 1); pick("root", 52, 474, 0); pick("root", 52, 474, 11); pick("root", 100, 474, 0); pick("scale", 250, 474, 1); pick("scale", 144, 474, 0); pick("channel", 980, 534, 2); pick("channel", 920, 534, 1); pick("channel", 920, 534, 16); pick("channel", 980, 534, 1); }
	{ const int a = r.p.number(); h.click(615, 447); const int b = r.p.number(); h.click(566, 447); h.click(566, 447); const int c = r.p.number(); h.click(589, 508); check(b == a + 1 && c == a - 1 && r.p.number() != c, "+, - e New"); const int k = r.p.number(); h.click(914 + 30 * 9 - 8 * 30 + 14, 495); h.click(589, 508); h.click(914 + 30 * 9 - 8 * 30 + 14, 495); check(r.p.number() == k && r.p.snapshots.isFull(9), "snapshot 10: salva e richiama"); h.click(914 + 44, 495, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(9), "Alt+clic lo svuota"); }
	{ h.click(185, 443); r.live(.1); check(r.p.notes().n == 0, "Keys: senza tasti niente note"); photo(*ed, dir.getChildFile("x_vuoto.png")); const float ww = 284.0f / 21; auto kb = [&](int white) { h.click(44 + ((float) white + .5f) * ww, 680); r.live(.05); }; kb(0); kb(2); kb(4); h.click(44 + 6 * ww, 645); r.live(.05); const auto q = r.p.notes(); check(q.n == 4 && q.pitch[0] == 48 && q.pitch[3] == 58, "la tastiera tiene i tasti, anche i neri: " + juce::String(q.n) + ", l'ultimo " + juce::String(q.pitch[3])); kb(0); check(r.p.notes().n == 3, "un altro clic lascia"); kb(0); kb(8); r.set("walk", 2); r.set("every", 1); r.set("change", 2); r.set("rests", 3); r.set("gate", 110); r.set("rate", 3); r.set("latch", 1); r.h.play = true; r.live(1.35); photo(*ed, dir.getChildFile("Permute_keys.png")); }
	{ r.set("source", 0); r.set("root", 9); r.set("scale", 8); r.set("note4", 0); r.set("walk", 3); r.set("change", 6); r.set("every", 0); r.live(1.1); ed->setSize(720, 432); r.live(.2); photo(*ed, dir.getChildFile("x_piccola.png")); ed.reset(); check(r.p.editorWidth == 720, "la larghezza della finestra si ricorda"); }
}
int main(int argc, char** argv)
{
	juce::ScopedJuceInitialiser_GUI gui; const juce::String part = argc > 1 ? argv[1] : "dsp"; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 2 ? argv[2] : ".");
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else ui(dir);
	std::printf("%s\n", bad ? "FALLITO" : "TUTTO OK"); return bad ? 1 : 0;
}

