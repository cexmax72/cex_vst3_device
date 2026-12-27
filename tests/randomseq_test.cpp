// Prove di Cex RandomSeq senza DAW. Uso: randomseq_test <parte> <cartella>
//   dsp    pattern contro lo script del device M4L, note e tempi contro il motore originale
//   use    griglia, loop, memoria, passi previsti, note in uscita, snapshot, clip MIDI, stato
//   stress valori a caso a quattro frequenze: nessuna nota appesa, niente NaN, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/randomseq/Processor.h"
#include "../plugins/randomseq/Editor.h"
#include "RandomSeqPatterns.h"
#include "RandomSeqRef.h"
#include <cstdio>
#include <map>
#include <thread>
using namespace cexrq; using P = RandomSeqProcessor;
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
static Settings refSettings(const RandomSeqRef& q)
{
	Settings s; s.recipe.model = q.model; s.bias = q.bias; s.jitter = q.jitter; s.length = q.length; s.wide = q.wide; s.mode = q.mode; s.spread = q.spread; s.xbias = q.xbias; s.fit = q.fit; const int sc[] { 0, 1, cexpm::kScales, cexpm::kScales + 1, cexpm::kScales + 2 }; s.scale = sc[q.scale]; s.dejaT = q.t; s.dejaX = q.x; s.octave = 3;
	s.amount = q.deja == .5f ? .5f : q.deja < .5f ? q.deja / 1.06382978723f : .53f + (q.deja - .5f) / 1.06382978723f; return s;
}
static void engine()
{
	int wrong = 0, by[kModels] {}; { Builder b; for (const auto& c : kRandomSeqPatterns) { Recipe r { c.model, c.length, c.rotate, c.seed, c.parts, c.hits, c.walk, false, (double) c.fill }; const auto p = b.get(r, c.cycle); if (p.bits != c.bits || p.at != c.at || p.total != c.total) { ++wrong; ++by[c.model]; } } }
	const int all = (int) std::size(kRandomSeqPatterns); if (wrong) for (int m = 3; m < kModels; ++m) std::printf("      %s: %d\n", kModelNames[m], by[m]); check(wrong == 0, juce::String(all - wrong) + " pattern uguali al device su " + juce::String(all));
	for (const auto& q : kRandomSeqRefs) {
		const auto s = refSettings(q); Builder b; Brain g; g.init(12345); g.next = 1; g.behind = true; int same = 0, free = 0, no = 0; double far = 0; std::array<std::vector<std::array<double, 2>>, 3> mine, his; for (const auto& e : q.ev) his[(size_t) e[0]].push_back({ (double) e[1], (double) e[2] });
		for (int k = 0; k < 64; ++k) { const auto t = g.tick(s, b); for (int i = 0; i < t.n; ++i) { const auto& h = t.hit[(size_t) i]; mine[h.voice].push_back({ h.pitch - 60.0, ((double) t.s + t.late + h.at / t.speed) * 1000 }); } }
		for (size_t v = 0; v < 3; ++v) for (size_t i = 0; i < his[v].size(); ++i) { const auto e = his[v][i], h = i < mine[v].size() ? mine[v][i] : std::array<double, 2> { -99, 0 }; const bool glides = s.shape(s.fit, (int) v) < .5f, when = std::abs(e[1] - h[1]) < 12; if (when && (glides || e[0] == h[0])) { ++(glides ? free : same); far = std::max(far, std::abs(e[1] - h[1])); } else if (++no < 4) std::printf("      voce %d, nota %.0f a %.0f, il modulo %.0f a %.0f\n", (int) v + 1, h[0], h[1], e[0], e[1]); }
		char m[200]; std::snprintf(m, sizeof m, "modulo, %s: %d note uguali su %d%s, scarto massimo %.1f millesimi di passo", q.name, same, (int) q.ev.size() - free, free ? " (piu' quelle di Scale fit sotto meta', solo i tempi)" : "", far); check(no == 0 && same > 30, m);
	}
}
static void dsp()
{
	engine();
	{ Rig r(48000, 480); r.set("voice1", 0); r.set("voice3", 0); r.run(48000 * 4, 480); double far = 0, dl = 0; for (size_t i = 0; i < r.n.size(); ++i) { far = juce::jmax(far, std::abs(r.n[i].at - (double) i * .125)); if (r.n[i].len > 0) dl = juce::jmax(dl, std::abs(r.n[i].len - .0625)); } check(r.n.size() == 32 && far < 5e-5 && dl < 5e-5, "a 1/16 e 120 BPM una nota ogni 125 ms, lunga 62,5 ms: " + juce::String((int) r.n.size())); }
	{ int no = 0; for (int range = 0; range < 3; ++range) for (int ck = 0; ck < 4; ++ck) { Rig r(48000, 333); r.set("voice1", 0); r.set("voice3", 0); r.set("range", (float) range); r.set("clock", (float) ck); r.run(48000 * 8, 333); const double st = kClock[ck] * kRange[range] * .5; if (std::abs((double) r.n.size() - 8 / st) > 1.01) { ++no; std::printf("      range %d clock %d: %d note, attese %.0f\n", range, ck, (int) r.n.size(), 8 / st); } } check(no == 0, "Range e Clock: dodici velocita'"); }
	{ Rig r(48000, 480); r.set("sync", 0); r.set("rate", 90); r.h.play = false; r.set("voice1", 0); r.set("voice3", 0); r.run(48000 * 20, 480); check(r.n.size() == 30, "senza Sync a 90 BPM: " + juce::String((int) r.n.size()) + " note in 20 secondi"); }
	{ Rig r(48000, 128); r.set("jitter", 100); r.set("voice1", 0); r.set("voice3", 0); r.run(48000 * 60, 128); double a = 1e9, b = 0; for (size_t i = 1; i < r.n.size(); ++i) { const double d = r.n[i].at - r.n[i - 1].at; a = juce::jmin(a, d); b = juce::jmax(b, d); } check(std::abs((double) r.n.size() - 480) < 9 && b > a * 3 && r.wrong == 0, "Jitter al massimo: distanze da " + num(a * 1000, 0) + " a " + num(b * 1000, 0) + " ms, ma il tempo resta quello (" + juce::String((int) r.n.size()) + " su 480)"); }
}
static void use()
{
	auto only2 = [](Rig& r) { r.set("voice1", 0); r.set("voice3", 0); };
	{ Rig r(48000, 64); only2(r); r.set("dejat", 1); r.set("dejax", 1); r.set("amount", 50); r.set("length", 16); r.h.loop = true; r.h.ls = 0; r.h.le = 4; r.run(48000 * 20, 64); int no = 0; for (size_t i = 16; i < r.n.size(); ++i) no += r.n[i].pitch != r.n[i - 16].pitch; check(r.n.size() == 160 && no == 0 && r.wrong == 0, "loop di una battuta: " + juce::String((int) r.n.size()) + " note su 160, e con Amount a meta' tornano uguali"); }
	{ Rig r(48000, 700); only2(r); r.h.loop = true; r.h.ls = 1; r.h.le = 3.5; r.h.ppq = 1; r.run(48000 * 25, 700); check(std::abs((int) r.n.size() - 200) <= 1 && r.wrong == 0, "loop di 2,5 battiti con blocchi da 700: " + juce::String((int) r.n.size()) + " note su 200"); }
	{ Rig r(48000, 256); r.set("model", Euclid); r.set("steps", 16); r.set("fill", 31); r.set("voice2", 0); r.set("voice3", 0); r.run(48000 * 4, 256); std::vector<int> a; for (const auto& e : r.n) a.push_back(juce::roundToInt(e.at * 8)); check(a == std::vector<int> { 0, 4, 7, 10, 13, 16, 20, 23, 26, 29 }, "Euclid 5 su 16 cade sui passi giusti"); r.n.clear(); r.now = 0; r.h.ppq = 5; r.run(48000 * 2, 256); a.clear(); for (const auto& e : r.n) a.push_back(juce::roundToInt(e.at * 8)); check(a == std::vector<int> { 0, 3, 6, 9, 12 }, "saltando nel brano il pattern segue la posizione"); }
	{ int no = 0, n = 0; for (int m = 0; m < kModels; ++m) { Rig r(48000, 480); r.set("model", (float) m); r.set("amount", 20); r.set("tbias", 80); r.run(48000, 480); const auto f = r.p.coming(12); r.n.clear(); r.run(72000, 480); const auto g = r.p.recent(12); for (size_t i = 0; i < 12; ++i) { ++n; if (f[i].s != g[i].s || f[i].n != g[i].n) { ++no; continue; } for (int k = 0; k < f[i].n; ++k) { const auto &a = f[i].hit[(size_t) k], &b = g[i].hit[(size_t) k]; if (a.pitch != b.pitch || a.voice != b.voice || a.vel != b.vel) { ++no; break; } } } } check(no == 0, "i passi mostrati a destra della linea sono quelli che poi suonano: " + juce::String(n - no) + " su " + juce::String(n)); }
	{ Rig r(48000, 256); r.run(48000, 256); r.h.play = false; r.run(256, 256); check(r.open.empty(), "fermando la DAW nessuna nota resta appesa"); const auto k = r.n.size(); r.run(48000, 256); check(r.n.size() == k && r.p.shown.waits, "fermo: niente note"); r.set("sync", 0); r.run(48000 * 2, 256); check(r.n.size() >= k + 4, "senza Sync va da solo"); r.set("play", 0); r.run(256, 256); check(r.open.empty() && ! r.p.shown.run, "Play spento ferma tutto"); }
	{ Rig r(48000, 256); r.set("play", 0); r.key(50, true, 3); r.run(256, 256); r.key(50, false, 3); r.run(256, 256); check(r.n.size() == 1 && r.n[0].pitch == 50 && r.open.empty(), "le note in arrivo passano"); }
	{ Rig r(48000, 480); r.set("output", 1); r.run(48000 * 4, 480); int no = 0; bool k[3] {}; for (const auto& e : r.n) { if (e.pitch == 36) k[0] = true; else if (e.pitch == 38) k[1] = true; else if (e.pitch == 42) k[2] = true; else ++no; } check(no == 0 && k[0] && k[1] && k[2], "Drums: solo C1, D1 e F#1"); }
	{ Rig r(48000, 480); r.set("scale", 0); r.set("root", 2); r.set("fit", 60); r.set("xrange", 1); r.set("spread", 60); r.run(48000 * 20, 480); int no = 0; juce::String all; const int least = kWeights[r.p.settings().fitLevel(0) - 1]; const auto q = scaleOf(0); for (const auto& e : r.n) if (q.d[(size_t) mod(e.pitch - 2, 12)].weight < least) ++no; check(no == 0 && r.n.size() > 200, "le note stanno nella scala e nella tonica scelte: " + juce::String((int) r.n.size())); }
	{ Rig r(48000, 480); r.set("channel", 7); r.set("listen", 1); r.run(48000, 480); check(r.n[0].ch == 7 && r.peak > .05f && r.peak < 1, "canale 7 e Listen, picco " + num(r.peak, 2)); r.set("listen", 0); r.run(96000, 480); r.peak = 0; r.run(48000, 480); check(r.peak == 0, "senza Listen non esce suono"); r.set("channel", 3); r.run(48000, 480); check(r.wrong == 0, "cambiando canale niente note doppie"); juce::AudioBuffer<float> b(2, 480); r.run(480 * 3, 480); r.p.processBlockBypassed(b, r.m); r.take(480); check(r.open.empty(), "escluso dalla DAW: note fermate"); }
	{ Rig r(48000, 480); r.set("model", Necklace); const auto a = r.p.pattern().bits; int same = 0; auto was = a; for (int i = 0; i < 30; ++i) { r.p.newPattern(); const auto b = r.p.pattern().bits; same += b == was; was = b; } check(same == 0, "New pattern da' ogni volta un altro ritmo"); const auto m = r.p.brain().x[0].loop; r.p.otherNotes(); r.run(480, 480); check(r.p.brain().x[0].loop != m, "un clic a destra riscrive la memoria"); }
	{ Rig r(48000, 480); r.set("dejat", 1); r.set("dejax", 1); r.set("lock", 1); r.set("length", 8); r.set("steps", 16); r.set("model", Euclid); only2(r); r.run(48000 * 3, 480); r.p.snapshots.store(3); r.set("spread", 90); r.set("play", 0); r.p.snapshots.recall(3); check(std::abs(r.get("spread") - 50) < .1f && r.get("play") < .5f, "snapshot: torna Spread, Play non cambia"); r.set("play", 1); r.p.picked = 5; r.p.editorWidth = 900; r.run(48000, 480); juce::MemoryBlock a, b; r.p.getStateInformation(a); Rig q(48000, 480); q.p.setStateInformation(a.getData(), (int) a.getSize()); q.p.getStateInformation(b); check(a == b && q.p.snapshots.isFull(3) && q.p.editorWidth == 900 && q.p.picked == 5, "lo stato riletto e' identico");
	  q.run(48000 * 2, 480); auto set = [](const Rig& x) { std::array<int, 128> s {}; for (size_t i = x.n.size() - 8; i < x.n.size(); ++i) ++s[(size_t) x.n[i].pitch]; return s; }; check(set(q) == set(r), "riaprendo il progetto un loop bloccato ha le stesse note"); juce::MemoryBlock j; j.append("CEX rotto", 9); q.p.setStateInformation(j.getData(), 9); check(std::abs(q.get("lock") - 1) < .1f, "uno stato rovinato non cambia niente"); }
	{ Rig r(48000, 480); double beats = 0; check(r.p.lastBars(2, beats).getNumEvents() == 0 && r.p.lastSteps(8, beats).getNumEvents() == 0, "prima di suonare niente clip"); r.run(48000 * 9, 480); const double bar = 2; auto count = [&](double from, double to) { int n = 0; for (const auto& e : r.n) n += e.at >= from - 1e-4 && e.at < to - 1e-4; return n; }; auto ons = [](const juce::MidiMessageSequence& s) { int n = 0; for (const auto* e : s) n += e->message.isNoteOn(); return n; };
	  auto s = r.p.lastBars(2, beats); check(beats == 8 && ons(s) == count(8 - 2 * bar, 8), "clip delle ultime 2 battute intere: " + juce::String(ons(s)) + " note, sentite " + juce::String(count(8 - 2 * bar, 8))); s = r.p.lastBars(8, beats); check(beats == 16 && ons(s) == count(0, 8), "8 battute chieste, 4 suonate: " + num(beats, 0) + " battiti"); r.run(48000 * 20, 480); s = r.p.lastBars(8, beats); check(beats == 32 && ons(s) == count(12, 28), "clip delle ultime 8: " + juce::String(ons(s)) + " note"); s = r.p.lastSteps(8, beats); check(std::abs(beats - 2) < 1e-9 && ons(s) >= 8, "clip degli ultimi 8 passi: " + juce::String(ons(s)) + " note");
	  const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("cex_rq_prova.mid"); check(RandomSeqEditor::writeClip(r.p, s, beats, f), "file MIDI scritto"); juce::MidiFile m; { juce::FileInputStream in(f); check(m.readFrom(in) && m.getTimeFormat() == 960 && m.getNumTracks() == 1 && std::abs(m.getLastTimestamp() - 2 * 960) < 1, "il file dura quanto deve"); } f.deleteFile(); }
}
static void stress()
{
	std::vector<std::thread> th; std::array<juce::String, 4> msg; std::array<bool, 4> good {}; const double rates[] { 44100, 48000, 96000, 192000 }; std::array<std::unique_ptr<Rig>, 4> rig; for (size_t i = 0; i < 4; ++i) rig[i] = std::make_unique<Rig>(rates[i], 1024);
	for (size_t n = 0; n < 4; ++n) th.emplace_back([&, n] {
		auto& r = *rig[n]; juce::Random q((int) n + 9);
		for (int round = 0; round < 400; ++round) {
			for (auto* p : r.p.getParameters()) if (q.nextFloat() < .25f) p->setValueNotifyingHost(q.nextInt(5) == 0 ? (float) q.nextInt(2) : q.nextFloat()); if (q.nextInt(5) == 0) r.p.otherNotes(); if (q.nextInt(9) == 0) r.p.newPattern(); if (q.nextInt(3) == 0) { r.p.coming(12); double b; r.p.lastBars(8, b); }
			r.h.bpm = 20 + q.nextFloat() * 400; if (q.nextInt(4) == 0) r.h.ppq = q.nextFloat() * 500 - 20; r.h.play = q.nextInt(6) != 0; r.h.loop = q.nextInt(3) == 0; r.h.ls = std::floor(r.h.ppq); r.h.le = r.h.ls + .25 * (1 + q.nextInt(16)); r.run((int) (r.sr * .15), 1 + q.nextInt(1024));
		}
		r.set("play", 0); r.run(1024, 512); good[n] = ! r.nan && r.peak < 4 && r.open.empty() && r.wrong == 0 && r.n.size() > 150; msg[n] = num(rates[n] / 1000, 1) + " kHz, valori a caso: " + juce::String((int) r.n.size()) + " note, appese " + juce::String((int) r.open.size()) + ", doppie " + juce::String(r.wrong) + ", picco " + num(r.peak, 2);
	});
	for (auto& t : th) t.join(); for (size_t i = 0; i < 4; ++i) check(good[i], msg[i]);
	auto cpu = [](const char* name, std::function<void(Rig&)> f, double sr = 48000) { Rig r(sr, 256); f(r); r.run((int) sr, 256); const auto t0 = juce::Time::getMillisecondCounterHiRes(); r.run((int) sr * 20, 256); const double pc = (juce::Time::getMillisecondCounterHiRes() - t0) / 200; check(pc < 5, juce::String("CPU ") + name + ": " + num(pc, 3) + "% di un core"); };
	cpu("a 48 kHz, partenza", [](Rig&) {}); cpu("a 48 kHz, Divide 1/32 x4 a 240 BPM con Listen", [](Rig& r) { r.h.bpm = 240; r.set("clock", 3); r.set("range", 2); r.set("model", Divide); r.set("tbias", 100); r.set("listen", 1); }); cpu("a 48 kHz, Composition di 32 passi, uno nuovo a ogni ciclo", [](Rig& r) { r.set("model", Composition); r.set("steps", 32); r.set("walk", 2); });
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
	Rig r(48000, 480); { auto b = r.p.brain(); juce::ignoreUnused(b); } std::unique_ptr<juce::AudioProcessorEditor> ed(r.p.createEditor()); check(ed != nullptr && ed->getWidth() == 1200 && ed->getHeight() == 720, "finestra 1200 x 720"); ed->setVisible(true); Hand h { *ed }; r.p.snapshots.store(0); r.live(4.27); photo(*ed, dir.getChildFile("RandomSeq.png"));
	{ const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f); check(true, "disegno di tutta la finestra: " + num((juce::Time::getMillisecondCounterHiRes() - t0) / 20, 1) + " ms"); }
	const float now = 92 + 24 * 1048.0f / 36, cw = 1048.0f / 36;
	{ h.drag(now - 8 * cw, 361, now - 15 * cw, 361); check(r.p.picked == 15, "la graffa sceglie quanti passi: " + juce::String(r.p.picked)); h.drag(now - 15 * cw, 361, now + 90, 361); check(r.p.picked == 1, "mai meno di uno"); h.drag(now - cw, 361, now - 8 * cw, 361); const auto a = r.p.brain().x[1].loop; h.click(900, 200); r.live(.05); check(r.p.brain().x[1].loop != a, "un clic sui passi futuri cambia le note"); const auto b = r.p.brain().x[1].loop; r.h.play = false; h.click(300, 200); r.live(.05); check(r.p.brain().x[1].loop == b, "a sinistra della linea no"); }
	int dead = 0; auto knobs = [&](std::vector<std::tuple<const char*, float, float>> l) { for (const auto& [id, x, y] : l) { const float a = r.get(id); h.drag(x, y, x, y + (r.p.apvts.getParameter(id)->getValue() > .5f ? 60.0f : -60.0f)); if (r.get(id) == a) { ++dead; std::printf("      ferma: %s\n", id); } h.click(x, y, kLeft, 2); if (std::abs(r.p.apvts.getParameter(id)->getValue() - r.p.apvts.getParameter(id)->getDefaultValue()) > 1e-4f) { ++dead; std::printf("      doppio clic: %s\n", id); } } };
	knobs({ { "rate", 76.0f, 516.0f }, { "tbias", 140.0f, 516.0f }, { "jitter", 204.0f, 516.0f }, { "gate", 332.0f, 516.0f }, { "amount", 424.0f, 516.0f }, { "length", 494.0f, 516.0f }, { "spread", 600.0f, 516.0f }, { "xbias", 686.0f, 516.0f }, { "fit", 772.0f, 516.0f }, { "octave", 880.0f, 496.0f }, { "yvel", 950.0f, 496.0f } }); r.set("model", Euclid); r.live(.1); knobs({ { "fill", 140.0f, 516.0f }, { "steps", 204.0f, 516.0f }, { "rotate", 268.0f, 516.0f } }); check(dead == 0, "tutte le manopole si muovono e il doppio clic le riporta");
	{ auto flips = [&](const char* id, float x, float y) { const float a = r.get(id); h.click(x, y); const bool ok = r.get(id) != a; h.click(x, y); check(ok && r.get(id) == a, juce::String("tasto ") + id); }; flips("sync", 80, 474); flips("dejat", 424, 442); flips("dejax", 494, 442); flips("lock", 459, 474); flips("voice1", 1062, 442); flips("voice2", 1100, 442); flips("voice3", 1138, 442); flips("listen", 1038, 522); flips("play", 1118, 522); for (int i = 0; i < 8; ++i) flips(("part" + juce::String(i + 1)).toRawUTF8(), 63 + (float) i * 40.1f, 673); }
	{ auto pick = [&](const char* id, float x, float y, float v) { h.click(x, y); check(std::abs(r.get(id) - v) < .1f, juce::String("scelta ") + id + " " + num(v, 0)); }; for (int i = 2; i >= 0; --i) { pick("range", 226 + (float) i * 55, 442, (float) i); pick("walk", 260 + (float) i * 41.5f, 609, (float) i); pick("xmode", 687 + (float) i * 52.5f, 474, (float) i); } for (int i = 1; i >= 0; --i) { pick("hits", 104 + (float) i * 58, 609, (float) i); pick("xrange", 579 + (float) i * 52, 474, (float) i); pick("output", 880 + (float) i * 74, 442, (float) i); } pick("range", 281, 442, 1); pick("walk", 301, 609, 1);
	  pick("model", 185, 442, 4); pick("model", 54, 442, 3); pick("clock", 185, 474, 3); pick("clock", 185, 474, 0); pick("clock", 131, 474, 3); pick("clock", 131, 474, 2); pick("root", 564, 442, 11); pick("root", 620, 442, 0); pick("scale", 647, 442, kScales - 1); pick("scale", 808, 442, 0); pick("channel", 1145, 482, 2); pick("channel", 1010, 482, 1); pick("channel", 1010, 482, 16); pick("channel", 1145, 482, 1); }
	{ h.click(459, 630); check(std::abs(r.get("amount") - 50) < 1.5f, "la curva regola Amount"); r.set("model", Sieve); r.live(.05); const float s = r.get("seed"); h.click(281, 474); check(r.get("seed") != s, "New pattern"); r.set("spread", 77); h.click(844 + 39.2f + 18, 628); r.set("spread", 20); h.click(844 + 39.2f + 18, 628); check(r.p.snapshots.isFull(9) && std::abs(r.get("spread") - 77) < .1f, "snapshot 10: salva e richiama"); h.click(844 + 39.2f + 18, 628, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(9), "Alt+clic lo svuota"); }
	r.p.snapshots.recall(0); r.h.play = true; { r.set("model", Euclid); r.set("steps", 16); r.set("fill", 31); r.set("lock", 1); r.set("scale", 5); r.set("fit", 60); r.set("spread", 62); r.live(3.13); photo(*ed, dir.getChildFile("RandomSeq_euclid.png")); }
	{ r.set("lock", 0); r.set("model", Composition); r.set("steps", 13); r.set("part3", 0); r.set("part2", 0); r.set("part5", 1); r.set("part8", 1); r.set("output", 1); r.set("root", 9); r.set("scale", 14); r.live(2.4); photo(*ed, dir.getChildFile("x_drums.png")); r.set("model", Divide); r.set("tbias", 90); r.set("jitter", 60); r.set("output", 0); r.set("xrange", 1); r.set("sync", 0); r.set("rate", 300); r.live(5.4); ed->setSize(720, 432); r.live(.2); photo(*ed, dir.getChildFile("x_piccola.png")); ed.reset(); check(r.p.editorWidth == 720, "la larghezza della finestra si ricorda"); }
}
int main(int argc, char** argv)
{
	juce::ScopedJuceInitialiser_GUI gui; const juce::String part = argc > 1 ? argv[1] : "dsp"; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 2 ? argv[2] : ".");
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else ui(dir);
	std::printf("%s\n", bad ? "FALLITO" : "TUTTO OK"); return bad ? 1 : 0;
}

