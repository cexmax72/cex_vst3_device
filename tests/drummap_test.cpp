// Prove di Cex DrumMap senza DAW. Uso: drummap_test <parte> <cartella>
//   dsp    battute della mappa contro il motore originale, note contro lo script del device M4L
//   use    griglia, swing, loop, Reset, passi previsti, note in uscita, snapshot, clip MIDI, stato
//   stress valori a caso a quattro frequenze: nessuna nota appesa, niente NaN, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/drummap/Processor.h"
#include "../plugins/drummap/Editor.h"
#include "DrumMapCases.h"
#include "DrumMapRef.h"
#include <cstdio>
#include <map>
#include <thread>
using namespace cexdm; using P = DrumMapProcessor;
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
static void engine()
{
	int wrong = 0, dice = 0; for (const auto& r : kDrumMapRefs) for (int p = 0; p < kParts; ++p) { uint32_t h = 0, a = 0; for (int k = 0; k < kBar; ++k) { const int v = std::min(255, levelAt(k, p, r.x, r.y) + (r.dice[p] * (r.chaos >> 2) >> 8)); if (v > 255 - r.density[p]) { h |= 1u << k; if (v > 192) a |= 1u << k; } } if (h != r.hit[p] || a != r.accent[p]) ++wrong; dice += r.chaos > 0; }
	const int all = (int) std::size(kDrumMapRefs) * 3; check(wrong == 0, "battute della mappa uguali al motore originale: " + juce::String(all - wrong) + " su " + juce::String(all) + ", " + juce::String(dice) + " con Chaos");
	const char* names[] { "Map", "Euclid", "Sieve" }; for (int m = 0; m < 3; ++m) {
		int cases = 0, no = 0, notes = 0; for (const auto& c : kDrumMapCases) if (c.mode == m) {
			Settings s; s.mode = m; s.x = c.x; s.y = c.y; s.part = c.part; s.drift = c.drift; s.drop = c.drop; s.ghost = c.ghost; s.late = c.late; s.roll = c.roll; s.repeat = c.repeat; s.take = c.take; s.accents = c.accents; s.vel = c.vel; s.acc = c.acc;
			std::vector<std::array<int, 5>> mine, his = c.notes; const Rhythm r(s); for (int k = 0; k < c.steps; ++k) for (int p = 0; p < kParts; ++p) if (s.part[(size_t) p].on) Rhythm::notes(r.at(p, k), [&](double t, int v, double len) { mine.push_back({ k, p, v, near(t * 62.5), near(std::min(60.0, len * 62.5)) }); });
			std::sort(mine.begin(), mine.end()); std::sort(his.begin(), his.end()); ++cases; notes += (int) his.size(); if (mine != his) { if (++no < 3) std::printf("      %s: note %d, il device %d\n", names[m], (int) mine.size(), (int) his.size()); }
		}
		check(no == 0, juce::String(names[m]) + " con Drift: " + juce::String(cases - no) + " situazioni uguali al device su " + juce::String(cases) + ", " + juce::String(notes) + " note");
	}
}
// quello che la finestra e le clip prevedono, in tempi: { secondi, nota, velocity }
static std::vector<std::array<double, 3>> foresee(const Settings& s, double bpm, int steps, int64_t shift = 0)
{
	std::vector<std::array<double, 3>> l; const Rhythm r(s, shift); const double sec = stepBeats(s) * 60 / bpm; for (int k = 0; k < steps; ++k) for (int p = 0; p < kParts; ++p) if (s.part[(size_t) p].on) Rhythm::notes(r.at(p, k), [&](double t, int v, double) { l.push_back({ (k + swung(s, k) + t) * sec, (double) s.part[(size_t) p].note, (double) v }); }); std::sort(l.begin(), l.end()); return l;
}
static void dsp()
{
	engine();
	{ int no = 0, n = 0; double far = 0; for (int c = 0; c < 9; ++c) { Rig r(48000, 100 + c * 77); r.set("mode", (float) (c % 3)); r.set("mapx", (float) (c * 11)); r.set("chaos", c > 5 ? 60.0f : 0.0f); for (int p = 1; p < 4; ++p) { r.set("dens" + juce::String(p), 70); r.set("drifts" + juce::String(p), 1); } r.set("drift", c > 2 ? 80.0f : 0.0f); r.set("repeat", (float) (c % 4)); r.set("swing", (float) (c % 2 * 100)); r.set("div", (float) (c / 3)); r.h.bpm = 100 + c * 10;
		const auto w = foresee(r.p.settings(), r.h.bpm, 200); r.run(48000 * 7, 100 + c * 77); std::sort(r.n.begin(), r.n.end(), [](const Out& a, const Out& b) { return a.at != b.at ? a.at < b.at : a.pitch < b.pitch; }); std::vector<bool> used(w.size()); for (const auto& e : r.n) { ++n; bool ok = false; for (size_t i = 0; i < w.size() && ! ok; ++i) if (! used[i] && w[i][1] == e.pitch && w[i][2] == e.vel && std::abs(w[i][0] - e.at) < 1e-4) { used[i] = ok = true; far = juce::jmax(far, std::abs(w[i][0] - e.at)); } no += ! ok; } if (r.wrong) ++no; } check(no == 0 && n > 300, "le note suonate sono quelle previste, con swing, Drift e Chaos: " + juce::String(n - no) + " su " + juce::String(n) + ", scarto massimo " + num(far * 1e6, 0) + " microsecondi"); }
	{ Rig r(48000, 480); r.set("mode", Euclid); r.set("len1", 1); r.set("dens1", 100); r.set("on2", 0); r.set("on3", 0); r.set("swing", 100); r.run(48000 * 4, 480); double a = r.n[1].at - r.n[0].at, b = r.n[2].at - r.n[1].at; check(std::abs(a - .165) < .0001 && std::abs(b - .085) < .0001 && std::abs(r.n[0].len - .06) < .0001, "swing al massimo a 120 BPM: " + num(a * 1000, 0) + " e " + num(b * 1000, 0) + " ms, come nel device (165 e 85)"); }
	{ Rig r(48000, 480); r.set("mode", Euclid); r.set("len1", 1); r.set("dens1", 100); r.set("on2", 0); r.set("on3", 0); r.set("sync", 0); r.set("rate", 90); r.h.play = false; r.run(48000 * 20, 480); check(r.n.size() == 120, "senza Sync a 90 BPM: " + juce::String((int) r.n.size()) + " sedicesimi in 20 secondi"); }
}
static void use()
{
	auto all = [](Rig& r) { r.set("mode", Euclid); r.set("len1", 1); r.set("dens1", 100); r.set("on2", 0); r.set("on3", 0); };
	{ Rig r(48000, 64); all(r); r.set("swing", 70); r.h.loop = true; r.h.ls = 0; r.h.le = 4; r.run(48000 * 20, 64); check(r.n.size() == 160 && r.wrong == 0, "loop di una battuta: " + juce::String((int) r.n.size()) + " note su 160"); }
	{ Rig r(48000, 700); all(r); r.h.loop = true; r.h.ls = 1; r.h.le = 3.5; r.h.ppq = 1; r.run(48000 * 25, 700); check(std::abs((int) r.n.size() - 200) <= 1 && r.wrong == 0, "loop di 2,5 battiti con blocchi da 700: " + juce::String((int) r.n.size()) + " note su 200"); }
	{ auto bars = [](int repeat) { Rig r(48000, 480); r.set("drift", 100); r.set("repeat", (float) repeat); for (int p = 1; p < 4; ++p) r.set("dens" + juce::String(p), 80); r.h.loop = true; r.h.le = 4; r.run(48000 * 16, 480); std::array<std::vector<int>, 8> b; for (const auto& e : r.n) { const int i = juce::jlimit(0, 7, (int) ((e.at + 1e-5) / 2)); b[(size_t) i].push_back(juce::roundToInt((e.at - i * 2) * 1000) * 1000 + e.pitch * 7 + e.vel); } int same = 0; for (size_t i = 2; i < 7; ++i) same += b[i] == b[1]; return same; }; const int a = bars(1), b = bars(0); check(a == 5 && b == 0, "in un loop di una battuta Drift torna uguale con Repeat a 1 (" + juce::String(a) + " su 5) e cambia con Off (" + juce::String(b) + ")"); }
	{ Rig r(48000, 256); r.set("on2", 0); r.set("on3", 0); r.run(48000 * 2, 256); const auto a = r.heard(); r.n.clear(); r.now = 0; r.h.ppq = 8; r.run(48000 * 2, 256); check(r.heard() == a && ! a.isEmpty(), "saltando all'inizio di un'altra battuta la mappa riparte dal passo 1"); }
	{ Rig r(48000, 480); r.set("mode", Euclid); r.set("on2", 0); r.set("on3", 0); r.set("len1", 16); r.set("dens1", 7); r.run(48000 + 4800, 480); r.n.clear(); r.p.restart(); r.run(48000, 480); check(r.n.size() >= 1 && r.p.shown.origin == 18 && std::abs(r.n[0].at - 1.125) < .001, "Reset riparte dal passo 1, al passo dopo"); r.h.play = false; r.run(480, 480); r.h.play = true; r.h.ppq = 0; r.run(480, 480); check(r.p.shown.origin == 0, "ripartendo la DAW torna alla posizione del brano"); }
	{ Rig r(48000, 256); r.set("drift", 60); r.run(48000, 256); r.h.play = false; r.run(256, 256); check(r.open.empty(), "fermando la DAW nessuna nota resta appesa"); const auto k = r.n.size(); r.run(48000, 256); check(r.n.size() == k && r.p.shown.waits, "fermo: niente note"); r.set("sync", 0); r.run(48000 * 2, 256); check(r.n.size() >= k + 4, "senza Sync va da solo"); r.set("play", 0); r.run(256, 256); check(r.open.empty() && ! r.p.shown.run, "Play spento ferma tutto"); }
	{ Rig r(48000, 256); r.set("play", 0); r.key(50, true, 3); r.run(256, 256); r.key(50, false, 3); r.run(256, 256); check(r.n.size() == 1 && r.n[0].pitch == 50 && r.open.empty(), "le note in arrivo passano"); }
	{ Rig r(48000, 480); r.set("channel", 10); r.set("listen", 1); r.set("note1", 35); r.run(48000 * 2, 480); bool ok = r.n[0].ch == 10; int low = 0; for (const auto& e : r.n) low += e.pitch == 35; check(ok && low > 0 && r.peak > .05f && r.peak < 1.5f, "canale 10, nota scelta e Listen, picco " + num(r.peak, 2)); r.set("listen", 0); r.run(96000, 480); r.peak = 0; r.run(48000, 480); check(r.peak == 0, "senza Listen non esce suono"); r.set("channel", 3); r.run(48000, 480); check(r.wrong == 0, "cambiando canale niente note doppie"); for (int p = 1; p < 4; ++p) r.set("note" + juce::String(p), 40); r.run(48000 * 4, 480); check(r.wrong == 0, "tre parti sulla stessa nota: niente note doppie"); juce::AudioBuffer<float> b(2, 480); r.p.processBlockBypassed(b, r.m); r.take(480); check(r.open.empty(), "escluso dalla DAW: note fermate"); }
	{ Rig r(48000, 480); r.set("drift", 50); r.set("take", 77); r.p.snapshots.store(3); r.set("mapx", 90); r.set("play", 0); r.p.newTake(); const int t = r.p.value("take"); r.p.snapshots.recall(3); check(t != 77 && r.p.value("take") == 77 && std::abs(r.get("mapx") - 50) < .1f && r.get("play") < .5f, "snapshot: tornano mappa e Take, Play non cambia"); r.p.editorWidth = 900; juce::MemoryBlock a, b; r.p.getStateInformation(a); P q; q.setStateInformation(a.getData(), (int) a.getSize()); q.getStateInformation(b); check(a == b && q.snapshots.isFull(3) && q.editorWidth == 900 && q.value("take") == 77, "lo stato riletto e' identico"); juce::MemoryBlock j; j.append("CEX rotto", 9); q.setStateInformation(j.getData(), 9); check(q.value("take") == 77, "uno stato rovinato non cambia niente"); }
	{ Rig r(48000, 480); r.set("drift", 70); r.set("swing", 50); r.set("chaos", 50); for (int p = 1; p < 4; ++p) r.set("dens" + juce::String(p), 65); double beats = 0; const auto s = r.p.clip(4, beats); std::vector<std::pair<int, int>> a, b; for (const auto* e : s) if (e->message.isNoteOn()) a.push_back({ e->message.getNoteNumber() * 1000 + e->message.getVelocity(), juce::roundToInt(e->message.getTimeStamp()) }); r.run(48000 * 8, 480); for (const auto& e : r.n) b.push_back({ e.pitch * 1000 + e.vel, juce::roundToInt(e.at * 2 * 960) }); std::sort(a.begin(), a.end()); std::sort(b.begin(), b.end()); int same = 0; for (size_t i = 0; i < juce::jmin(a.size(), b.size()); ++i) same += a[i].first == b[i].first && std::abs(a[i].second - b[i].second) <= 1; check(beats == 16 && a.size() == b.size() && same == (int) a.size(), "clip di quattro battute: " + juce::String(same) + " note su " + juce::String((int) b.size()) + ", le stesse che poi si sentono");
	  const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("cex_dm_prova.mid"); check(DrumMapEditor::writeClip(r.p, 1, f), "file MIDI scritto"); juce::MidiFile m; { juce::FileInputStream in(f); check(m.readFrom(in) && m.getTimeFormat() == 960 && m.getNumTracks() == 1 && std::abs(m.getLastTimestamp() - 4 * 960) < 1, "il file dura una battuta"); } f.deleteFile(); for (int p = 1; p < 4; ++p) r.set("on" + juce::String(p), 0); check(! DrumMapEditor::writeClip(r.p, 1, f), "senza parti niente file"); }
}
static void stress()
{
	std::vector<std::thread> th; std::array<juce::String, 4> msg; std::array<bool, 4> good {}; const double rates[] { 44100, 48000, 96000, 192000 }; std::array<std::unique_ptr<Rig>, 4> rig; for (size_t i = 0; i < 4; ++i) rig[i] = std::make_unique<Rig>(rates[i], 1024);
	for (size_t n = 0; n < 4; ++n) th.emplace_back([&, n] {
		auto& r = *rig[n]; juce::Random q((int) n + 9);
		for (int round = 0; round < 400; ++round) {
			for (auto* p : r.p.getParameters()) if (q.nextFloat() < .25f) p->setValueNotifyingHost(q.nextInt(5) == 0 ? (float) q.nextInt(2) : q.nextFloat()); if (q.nextInt(5) == 0) r.p.restart(); if (q.nextInt(9) == 0) r.p.newTake(); if (q.nextInt(3) == 0) { double b; r.p.clip(4, b); }
			r.h.bpm = 20 + q.nextFloat() * 400; if (q.nextInt(4) == 0) r.h.ppq = q.nextFloat() * 500 - 20; r.h.play = q.nextInt(6) != 0; r.h.loop = q.nextInt(3) == 0; r.h.ls = std::floor(r.h.ppq); r.h.le = r.h.ls + .25 * (1 + q.nextInt(16)); r.run((int) (r.sr * .15), 1 + q.nextInt(1024));
		}
		r.set("play", 0); r.run(1024, 512); good[n] = ! r.nan && r.peak < 4 && r.open.empty() && r.wrong == 0 && r.n.size() > 150; msg[n] = num(rates[n] / 1000, 1) + " kHz, valori a caso: " + juce::String((int) r.n.size()) + " note, appese " + juce::String((int) r.open.size()) + ", doppie " + juce::String(r.wrong) + ", picco " + num(r.peak, 2);
	});
	for (auto& t : th) t.join(); for (size_t i = 0; i < 4; ++i) check(good[i], msg[i]);
	auto cpu = [](const char* name, std::function<void(Rig&)> f) { Rig r(48000, 256); f(r); r.run(48000, 256); const auto t0 = juce::Time::getMillisecondCounterHiRes(); r.run(48000 * 20, 256); const double pc = (juce::Time::getMillisecondCounterHiRes() - t0) / 200; check(pc < 5, juce::String("CPU a 48 kHz, ") + name + ": " + num(pc, 3) + "% di un core"); };
	cpu("partenza", [](Rig&) {}); cpu("tutto pieno a 240 BPM, con Drift e Listen", [](Rig& r) { r.h.bpm = 240; r.set("drift", 100); r.set("roll", 100); r.set("drop", 0); r.set("listen", 1); for (int p = 1; p < 4; ++p) r.set("dens" + juce::String(p), 100); });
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
	Rig r(48000, 480); std::unique_ptr<juce::AudioProcessorEditor> ed(r.p.createEditor()); check(ed != nullptr && ed->getWidth() == 1200 && ed->getHeight() == 720, "finestra 1200 x 720"); ed->setVisible(true); Hand h { *ed }; r.p.snapshots.store(0); r.set("drift", 45); r.set("repeat", 2); r.set("take", 20); r.live(3.2); photo(*ed, dir.getChildFile("DrumMap.png"));
	{ const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f); const auto t1 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 10; ++i) { r.set("dens1", 20.0f + (float) i * 5); ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f); } r.set("dens1", 50); const auto t2 = juce::Time::getMillisecondCounterHiRes(); check((t2 - t1) / 10 < 60, "disegno di tutta la finestra: " + num((t1 - t0) / 20, 1) + " ms, girando una densita' " + num((t2 - t1) / 10, 1)); }
	h.drag(198, 234, 266, 302); check(std::abs(r.get("mapx") - 75) < 1 && std::abs(r.get("mapy") - 25) < 1, "il punto si trascina sulla mappa: " + num(r.get("mapx"), 0) + ", " + num(r.get("mapy"), 0));
	int dead = 0; auto knobs = [&](std::vector<std::tuple<juce::String, float, float>> l) { for (const auto& [id, x, y] : l) { const float a = r.get(id); h.drag(x, y, x, y + (r.p.apvts.getParameter(id)->getValue() > .5f ? 60.0f : -60.0f)); if (r.get(id) == a) { ++dead; std::printf("      ferma: %s\n", id.toRawUTF8()); } h.click(x, y, kLeft, 2); if (std::abs(r.p.apvts.getParameter(id)->getValue() - r.p.apvts.getParameter(id)->getDefaultValue()) > 1e-4f) { ++dead; std::printf("      doppio clic: %s\n", id.toRawUTF8()); } } };
	knobs({ { "mapx", 84.0f, 494.0f }, { "mapy", 167.0f, 494.0f }, { "chaos", 250.0f, 494.0f }, { "drift", 596.0f, 452.0f }, { "drop", 679.0f, 452.0f }, { "ghost", 762.0f, 452.0f }, { "late", 596.0f, 546.0f }, { "roll", 679.0f, 546.0f }, { "rate", 848.0f, 492.0f }, { "swing", 906.0f, 492.0f }, { "vel", 964.0f, 492.0f }, { "acc", 1022.0f, 492.0f } });
	for (int i = 0; i < 3; ++i) { const juce::String k(i + 1); const float x = 384.0f + (float) i * 60, y = 611.0f + (float) i * 30; knobs({ { "dens" + k, x, 494.0f }, { "len" + k, x, 611.0f }, { "rot" + k, x, 641.0f }, { "note" + k, x, 671.0f }, { "ma" + k, 92.0f, y }, { "sa" + k, 135.0f, y }, { "mb" + k, 224.0f, y }, { "sb" + k, 267.0f, y } }); } check(dead == 0, "tutte le manopole e i numeri si muovono e il doppio clic li riporta");
	{ auto flips = [&](const juce::String& id, float x, float y) { const float a = r.get(id); h.click(x, y); const bool ok = r.get(id) != a; h.click(x, y); check(ok && r.get(id) == a, "tasto " + id); }; flips("sync", 853, 442); flips("accents", 1097, 442); flips("listen", 1077, 480); flips("play", 1130, 480); for (int i = 0; i < 3; ++i) { const juce::String k(i + 1); flips("on" + k, 384.0f + (float) i * 60, 442); flips("drifts" + k, 651.0f + (float) i * 58, 641); flips("op" + k, 179, 611.0f + (float) i * 30); } }
	{ auto pick = [&](const char* id, float x, float y, float v) { h.click(x, y); check(std::abs(r.get(id) - v) < .1f, juce::String("scelta ") + id + " " + num(v, 0)); }; for (int i = 2; i >= 0; --i) pick("mode", 84 + (float) i * 83, 442, (float) i); for (int i = 3; i >= 0; --i) pick("repeat", 652 + (float) i * 41.7f, 673, (float) i); pick("div", 955, 442, 1); pick("div", 898, 442, 0); pick("div", 898, 442, 2); pick("div", 955, 442, 0); pick("channel", 1145, 518, 2); pick("channel", 1062, 518, 1); pick("channel", 1062, 518, 16); pick("channel", 1145, 518, 1); }
	{ const int t = r.p.value("take"); h.click(763, 553); check(r.p.value("take") != t, "New"); r.live(.03); h.click(1003, 442); r.live(.3); check(r.p.shown.origin != 0, "Reset"); r.set("swing", 77); h.click(822 + 41.9f + 18, 628); r.set("swing", 20); h.click(822 + 41.9f + 18, 628); check(r.p.snapshots.isFull(9) && std::abs(r.get("swing") - 77) < .1f, "snapshot 10: salva e richiama"); h.click(822 + 41.9f + 18, 628, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(9), "Alt+clic lo svuota"); r.set("swing", 0); }
	r.p.snapshots.recall(0); { r.set("mode", Euclid); r.live(.1); h.drag(198, 112, 320, 234); check(r.p.value("rot1") == 4, "un anello si trascina: Rotate " + juce::String(r.p.value("rot1"))); h.drag(198, 146, 110, 234); check(r.p.value("rot2") == -3, "anche all'indietro: " + juce::String(r.p.value("rot2"))); r.set("rot1", 0); r.set("rot2", 0); r.h.play = false; r.live(.05); r.h.play = true; r.h.ppq = 0; r.set("dens1", 32); r.set("dens2", 42); r.set("dens3", 65); r.set("rot2", 3); r.set("drift", 40); r.set("swing", 40); r.live(3.3); photo(*ed, dir.getChildFile("DrumMap_euclid.png")); }
	{ r.set("mode", Sieve); r.set("len1", 16); r.set("on3", 0); r.set("len2", 32); r.live(.8); photo(*ed, dir.getChildFile("x_sieve.png")); r.set("mode", Map); r.set("on3", 1); r.set("mapx", 20); r.set("mapy", 85); r.set("chaos", 70); r.set("dens3", 90); r.live(.7); ed->setSize(720, 432); r.live(.2); photo(*ed, dir.getChildFile("x_piccola.png")); ed.reset(); check(r.p.editorWidth == 720, "la larghezza della finestra si ricorda"); }
}
int main(int argc, char** argv)
{
	juce::ScopedJuceInitialiser_GUI gui; const juce::String part = argc > 1 ? argv[1] : "dsp"; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 2 ? argv[2] : ".");
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else ui(dir);
	std::printf("%s\n", bad ? "FALLITO" : "TUTTO OK"); return bad ? 1 : 0;
}

