// Prove di Cex Shatter senza DAW. Uso: shatter_test <parte> <cartella>
//   dsp    il plug-in intero contro il motore del device tradotto da gen~: stesse scene, stesso suono
//   use    griglia, scene, note, Quantize, Loop, Reset, Punch, Solo, caso, parametri dell'effetto scelto, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/shatter/Processor.h"
#include "../plugins/shatter/Editor.h"
#include "ShatterRef.h"
#include <cstdio>
#include <thread>
using namespace cexsh; using P = ShatterProcessor;
static int bad = 0; static constexpr int kLeft = juce::ModifierKeys::leftButtonModifier;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
static juce::String num(double v, int d) { return d == 0 ? juce::String(juce::roundToInt(v)) : juce::String(v, d); }
struct Head : juce::AudioPlayHead {
	double ppq = 0, bpm = 120, ls = 0, le = 0; int sig = 4, den = 4; bool play = true, loop = false;
	juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(play); i.setTimeSignature(juce::AudioPlayHead::TimeSignature { sig, den }); if (loop) { i.setIsLooping(true); i.setLoopPoints(juce::AudioPlayHead::LoopPoints { ls, le }); } return i; }
};
// un ritmo semplice e sempre uguale: cassa, rullante, un po' di basso
static void sound(double t, double& l, double& r)
{
	const double q = std::fmod(t, .5), h = std::fmod(t, .25); const int b = (int) (t / .5) % 2; const double k = std::exp(-q * 12), f = b ? 185 : 55, nz = 2 * cexsh::hash(t * 9173.1) - 1;
	l = .5 * k * std::sin(6.2831853 * f * q) + (b ? .25 * nz * k : 0) + .05 * nz * std::exp(-h * 60) + .1 * std::sin(6.2831853 * 82.4 * t); r = .45 * k * std::sin(6.2831853 * f * 1.01 * q) + (b ? .2 * nz * k : 0) - .04 * nz * std::exp(-h * 60) + .1 * std::sin(6.2831853 * 82.4 * t + .5);
}
struct Rig {
	P p; Head h; double sr; juce::MidiBuffer m; std::vector<float> in[2], out[2]; int64_t n = 0; std::function<void(double, double&, double&)> source = sound;
	Rig(double s, int block) : sr(s) { p.setRateAndBufferSizeDetails(s, block); p.setPlayHead(&h); p.prepareToPlay(s, block); }
	void set(const juce::String& id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const juce::String& id) { return p.apvts.getRawParameterValue(id)->load(); }
	void empty() { for (int s = 0; s < kScenes; ++s) p.bank.clear(s); }
	void run(int samples, int block)
	{
		juce::AudioBuffer<float> b(2, block);
		for (int d = 0; d < samples;) {
			const int k = juce::jmin(block, samples - d); b.setSize(2, k, false, false, true); for (int i = 0; i < k; ++i) { double x, y; source((double) (n + i) / sr, x, y); b.setSample(0, i, (float) x); b.setSample(1, i, (float) y); in[0].push_back((float) x); in[1].push_back((float) y); }
			p.processBlock(b, m); for (int c = 0; c < 2; ++c) out[c].insert(out[c].end(), b.getReadPointer(c), b.getReadPointer(c) + k); d += k; n += k;
			if (h.play) { h.ppq += k / sr * h.bpm / 60; if (h.loop && h.ppq >= h.le - 1e-9) h.ppq -= h.le - h.ls; }
		}
	}
	void beats(double b, int block = 480) { run(juce::roundToInt(b * 60 / h.bpm * sr), block); }
	void wipe() { for (int c = 0; c < 2; ++c) { in[c].clear(); out[c].clear(); } }
	void live(double seconds) { const int k = (int) (sr * .01); for (int i = 0; i < (int) (seconds * 100); ++i) { run(k, k); juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } }
	double diff(size_t a = 0, size_t z = SIZE_MAX) const { double v = 0; for (int c = 0; c < 2; ++c) for (size_t i = a; i < juce::jmin(z, in[c].size()); ++i) v = juce::jmax(v, (double) std::abs(in[c][i] - out[c][i])); return v; }
	size_t at(double beat) const { return (size_t) (beat * 60 / h.bpm * sr); }
};
static cexsh::Bank::Dice dice(int seed) { auto r = std::make_shared<juce::Random>(seed); return [r] { return r->nextFloat(); }; }

static void dsp()
{
	struct Case { const char* name; int scene; std::function<void(Rig&)> set; }; const Case cases[] { { "pattern di partenza", 0, [](Rig&) {} }, { "scena a caso 1, Chance e Chaos", 3, [](Rig& r) { r.p.bank.random(3, dice(5)); r.set("chance", .8f); r.set("chaos", .4f); r.set("seed", 23); } },
		{ "scena a caso 2, 1/8T, 12 passi, Mix e Filter", 7, [](Rig& r) { r.p.bank.random(7, dice(11)); r.set("rate", 3); r.set("steps", 12); r.set("mix", .7f); r.set("filter", .75f); r.set("level", -4); } }, { "scena piena", 9, [](Rig& r) { auto d = dice(3); for (int l = 0; l < kLanes; ++l) { for (int i = 0; i < 16; i += 4) r.p.bank.block(9, l, i, 1 + (int) (d() * 4)); r.p.bank.randomValues(9, l, d); } } },
		{ "Punch Retrig e Drive, Solo spento", 0, [](Rig& r) { r.set("punch0", 1); r.set("punch7", 1); } }, { "solo Stretch, 97 BPM", 5, [](Rig& r) { r.p.bank.random(5, dice(8)); r.p.bank.block(5, 2, 0, 12); r.p.solo = 2; r.h.bpm = 97; } } };
	for (const auto& c : cases) for (const int block : { 480, 77 }) {
		Rig r(48000, block); c.set(r); r.set("scene", (float) c.scene + 1); r.set("quantize", 0); using R = ShatterRef; auto e = std::make_unique<R>(); e->prepare(48000); e->seedNoise(0x51A7u);
		std::vector<float> d((size_t) Bank::kCellSize), v((size_t) Bank::kParSize), st(600); r.p.bank.writeCells(d.data()); r.p.bank.writeValues(v.data()); e->bind_dat({ d.data(), Bank::kCellSize, 1 }); e->bind_par({ v.data(), Bank::kParSize, 1 }); e->bind_st({ st.data(), 600, 1 });
		constexpr double rt[] { .125, 1.0 / 6, .25, 1.0 / 3, .5, 1 }; e->set(R::p_play, 1); e->set(R::p_tempo, r.h.bpm); e->set(R::p_steps, r.get("steps")); e->set(R::p_stb, rt[(int) r.get("rate")]); e->set(R::p_sc, c.scene); e->set(R::p_seed, r.get("seed")); e->set(R::p_chance, r.get("chance")); e->set(R::p_chaos, r.get("chaos")); e->set(R::p_mfil, r.get("filter")); e->set(R::p_mixp, r.get("mix")); e->set(R::p_lev, std::pow(10.0, (double) r.get("level") / 20)); e->set(R::p_solo, r.p.solo.load()); for (int k = 0; k < 10; ++k) e->set((R::Param) (R::p_pu0 + k), r.get("punch" + juce::String(k)));
		const int n = 48000 * 10; r.run(n, block); double se = 0, ss = 0, worst = 0; const double ps = r.h.bpm / 60 / 48000;
		for (int i = 0; i < n; ++i) { const double b = i * ps, ph = b - std::floor(b); e->set(R::p_bt, (i / 512) * 512 * ps); double x[3] { r.in[0][(size_t) i], r.in[1][(size_t) i], ph }, o[2]; e->tick(x, o); for (int q = 0; q < 2; ++q) { const double y = r.out[q][(size_t) i], w = o[q] - y; se += w * w; ss += o[q] * o[q]; worst = juce::jmax(worst, std::abs(w)); } }
		const double db = 10 * std::log10(se / ss + 1e-30); check(db < -60 && ss > 50 && r.diff() > .05, juce::String(c.name) + ", blocchi da " + juce::String(block) + ": scarto dal device " + num(db, 0) + " dB, massimo " + num(worst, 6));
	}
}

static void use()
{
	{ Rig r(48000, 480); r.empty(); r.beats(16); check(r.diff() == 0, "griglia vuota: esce il suono che entra, identico"); r.h.play = false; r.wipe(); r.run(48000, 480); check(r.diff() == 0, "fermo: identico"); }
	{ Rig r(48000, 480); r.set("mix", 0); r.run(4800, 480); r.wipe(); r.run(48000 * 4, 480); check(r.diff(24000) < 2e-3, "Mix a zero: suono originale, scarto " + num(r.diff(24000), 6)); }
	{ Rig r(48000, 64); r.empty(); r.p.bank.block(0, 5, 4, 4); r.beats(4, 64); const double a = r.diff(0, r.at(1) - 4), b = r.diff(r.at(1), r.at(2)), c = r.diff(r.at(2) + 480, r.at(4)); check(a == 0 && b > .02 && c < 1e-6, "un blocco di Gate sui passi 5-8 cambia solo quelli"); }
	{ Rig r(48000, 512); r.empty(); r.p.bank.block(0, 5, 0, 2); r.h.loop = true; r.h.ls = 4; r.h.le = 8; r.h.ppq = 4; r.beats(12, 512); bool ok = true; for (int k = 0; k < 3; ++k) ok = ok && r.diff(r.at(4 * k + .02), r.at(4 * k + .5)) > .005 && r.diff(r.at(4 * k + .6), r.at(4 * k + 3.98)) < 1e-6; check(ok, "loop della DAW con blocchi che lo scavalcano: ogni giro uguale"); }
	{ Rig r(48000, 64); r.empty(); r.p.bank.block(1, 5, 0, 16); r.beats(1, 64); r.set("scene", 2); r.beats(3, 64); const double w = r.diff(r.at(1), r.at(4) - 70); r.beats(2, 64); check(w == 0 && r.diff(r.at(4), r.at(6)) > .02 && r.p.shown.scene == 1, "Quantize 1 Bar: la scena cambia alla battuta"); r.set("quantize", 0); r.set("scene", 1); r.beats(.25, 64); check(r.p.shown.scene == 0, "Quantize Off: subito"); }
	{ Rig r(48000, 64); r.h.sig = 3; r.empty(); r.beats(1, 64); r.set("scene", 4); r.beats(1.9, 64); const bool w = r.p.shown.scene == 0; r.beats(.2, 64); check(w && r.p.shown.scene == 3, "in 3/4 la battuta dura 3 quarti"); }
	{ Rig r(48000, 64); r.empty(); r.set("quantize", 0); r.set("loop", 0); r.p.bank.block(0, 5, 0, 1); r.beats(.1, 64); r.wipe(); r.beats(16, 64); const double later = r.diff(r.at(4.5)); r.wipe(); r.p.reset(); r.beats(1, 64); check(later == 0 && r.diff() > .005, "Loop spento: il pattern suona una volta, Reset lo fa ripartire"); }
	{ Rig r(48000, 64); r.empty(); r.p.bank.block(0, 5, 0, 1); r.beats(1.6, 64); r.p.reset(); r.wipe(); r.beats(.6, 64); check(r.diff(r.at(.17), r.at(.4)) > .005, "Reset con Loop: il passo 1 cade sul passo che viene"); }
	// ---- note
	{ Rig r(48000, 480); r.empty(); r.set("quantize", 0); r.p.bank.block(4, 5, 0, 16); r.m.addEvent(juce::MidiMessage::noteOn(1, 40, .8f), 100); r.run(480, 480); check(r.p.scene() == 4 && r.p.shown.scene == 4, "la nota 40 sceglie la scena 5"); r.p.sync(); check(r.get("scene") == 5, "e il parametro Scene la segue"); r.m.addEvent(juce::MidiMessage::noteOn(1, 60, .8f), 0); r.run(480, 480); check(r.p.scene() == 4, "le altre note non fanno niente");
	  r.set("trigger", 1); r.run(4800, 480); r.m.addEvent(juce::MidiMessage::noteOff(1, 40), 0); r.run(4800, 480); r.wipe(); r.run(24000, 480); const double off = r.diff(); r.m.addEvent(juce::MidiMessage::noteOn(1, 40, .8f), 0); r.wipe(); r.run(24000, 480); check(off < 1e-6 && r.diff() > .02, "Gate: suona solo finche' la nota e' tenuta"); r.m.addEvent(juce::MidiMessage::allNotesOff(1), 0); r.run(4800, 480); r.wipe(); r.run(24000, 480); check(r.diff() < 1e-6, "All Notes Off la rilascia"); }
	// ---- Punch, Solo, Pattern
	{ Rig r(48000, 480); r.empty(); r.h.play = false; bool ok = true; for (int k = 0; k < kEffects; ++k) { const juce::String id = "punch" + juce::String(k); r.set(id, 1); r.wipe(); r.run(48000, 480); const double on = r.diff(9600); r.set(id, 0); r.run(48000 * 13, 4800); r.wipe(); r.run(48000, 480); const double off = r.diff(); if (on < .01 || off > 1e-6) { ok = false; std::printf("      %s: %g acceso, %g spento\n", kLaneNames[k], on, off); } } check(ok, "i dieci Punch suonano da fermo e poi lasciano il suono intatto"); }
	{ Rig r(48000, 480); r.set("pattern", 0); r.beats(8); check(r.diff() == 0, "Pattern spento: suono intatto"); r.set("pattern", 1); r.p.solo = 9; r.beats(4); r.beats(12); r.wipe(); r.beats(8); check(r.diff() < 1e-6, "Solo su Ring, che nella scena non c'e': suono intatto"); r.set("level", -70); r.beats(4); r.wipe(); r.beats(2); float pk = 0; for (const float v : r.out[0]) pk = juce::jmax(pk, std::abs(v)); check(pk < 1e-4f, "Level a off: silenzio"); }
	{ Rig r(48000, 480); r.empty(); r.p.bank.block(0, 5, 0, 16); r.set("chance", 0); r.beats(8); check(r.diff() == 0, "Chance a zero: nessun blocco"); r.set("chance", .5f); int hit = 0; for (int k = 0; k < 40; ++k) hit += plays(5, k, 0, 1, .5); check(hit > 10 && hit < 30, "Chance 50%: " + juce::String(hit) + " giri su 40"); }
	// ---- quello che lo schermo prevede e' quello che succede
	{ Rig r(48000, 64); r.empty(); r.set("chance", .6f); r.p.bank.block(0, kRandom, 0, 8); r.p.bank.block(0, 9, 8, 8); int same = 0; for (int c = 0; c < 40; ++c) { r.beats(1, 64); const int want = plays(kRandom, c, 0, 1, (double) .6f) ? chosen(r.p.bank, 0, c, 0, 1) : -1; int got = -1; for (int k = 0; k < kEffects; ++k) if (r.p.shown.level[(size_t) k] > .5f) got = k; r.beats(2, 64); const bool ring = r.p.shown.level[9] > .5f; same += want == got && ring == plays(9, c, 8, 1, (double) .6f); r.beats(1, 64); } check(same == 40, "Random e Chance previsti dallo schermo: " + juce::String(same) + " giri su 40"); }
	// ---- caso e Undo
	{ Rig r(48000, 480); auto d = dice(9); const auto a = r.p.bank.get(0); r.p.keep(); r.p.bank.random(0, d); const auto b = r.p.bank.get(0); r.p.undo(); const bool back = r.p.bank.get(0) == a; r.p.undo(); check(! (a == b) && back && r.p.bank.get(0) == b, "Rand, Undo e di nuovo avanti"); r.set("scene", 3); r.p.undo(); check(r.p.scene() == 0 && r.p.bank.get(0) == a, "Undo torna alla scena modificata"); bool ok = true; for (int k = 0; k < 500; ++k) { k % 2 ? r.p.bank.mutate(0, d) : r.p.bank.random(0, d); for (int l = 0; l < kLanes; ++l) { for (int i = 0; i < kSteps; ++i) ok = ok && ! (r.p.bank.cell(0, l, i) == 2 && (i == 0 || ! r.p.bank.cell(0, l, i - 1))); for (int i = 0; i < kValues; ++i) ok = ok && r.p.bank.value(0, l, i) >= 0 && r.p.bank.value(0, l, i) <= 1; } } check(ok, "500 scene a caso: blocchi e valori sempre validi"); }
	// ---- parametri dell'effetto scelto
	{ Rig r(48000, 480); r.set("effect", 7); r.p.sync(); check(r.get("q0") == startValue(7, 0) && r.get("q2") == startValue(7, 2), "Param 1-4 mostrano i valori di Drive"); check(r.p.apvts.getParameter("q0")->getCurrentValueAsText() == "21 dB" && r.p.apvts.getParameter("q1")->getCurrentValueAsText() == "Soft", "scritti come in Drive"); r.set("q0", .9f); check(r.p.bank.value(0, 7, 0) == r.get("q0") && r.p.bank.value(0, 0, 0) == startValue(0, 0), "e scrivono solo in Drive"); r.set("scene", 2); r.p.sync(); check(r.get("q0") == startValue(7, 0) && std::abs(r.p.bank.value(0, 7, 0) - .9f) < 1e-6f, "un'altra scena ha i suoi valori");
	}
	// ---- stato
	{ Rig r(48000, 480); r.p.bank.random(0, dice(2)); r.p.bank.random(13, dice(4)); r.set("scene", 14); r.set("effect", 10); r.p.sync(); r.set("q3", .123f); r.p.bank.setValue(13, 10, 9, .77f); r.set("chaos", .3f); r.set("rate", 4); r.p.solo = 3; r.p.editorWidth = 900; juce::MemoryBlock a, b; r.p.getStateInformation(a); P q; q.setStateInformation(a.getData(), (int) a.getSize()); q.getStateInformation(b); bool same = true; for (int s = 0; s < kScenes; ++s) { const auto u = q.bank.get(s), w = r.p.bank.get(s); same = same && u.cell == w.cell; for (size_t l = 0; l < kLanes; ++l) for (size_t i = 0; i < kValues; ++i) same = same && std::abs(u.value[l][i] - w.value[l][i]) < 1e-7f; }
	  check(a == b, "lo stato riletto e' identico, " + juce::String((int) a.getSize() / 1024) + " KB"); check(same && q.scene() == 13 && q.effect() == 10 && q.solo == 3 && q.editorWidth == 900 && std::abs(q.value("q3") - .123f) < 1e-5f, "scene, valori, scelta e Solo tornano"); juce::MemoryBlock junk; junk.append("CEX rotto", 9); q.setStateInformation(junk.getData(), 9); check(q.scene() == 13, "uno stato rovinato non cambia niente"); }
	{ Rig r(48000, 128); std::atomic<bool> stop { false }; std::thread t([&] { while (! stop) { r.run(128, 128); r.wipe(); } }); auto d = dice(6); for (int i = 0; i < 3000; ++i) { r.p.bank.mutate(i % 16, d); if (i % 50 == 0) { r.set("scene", (float) (1 + i / 50 % 16)); r.p.sync(); } } stop = true; t.join(); check(true, "3000 modifiche mentre suona"); }
	{ P q; auto l = q.getBusesLayout(); l.inputBuses.getReference(0) = juce::AudioChannelSet::mono(); check(q.checkBusesLayoutSupported(l) && q.setBusesLayout(l), "ingresso mono accettato"); q.setRateAndBufferSizeDetails(48000, 256); q.prepareToPlay(48000, 256); juce::AudioBuffer<float> b(2, 256); b.clear(); for (int i = 0; i < 256; ++i) b.setSample(0, i, .3f); juce::MidiBuffer m; q.processBlock(b, m); check(b.getSample(1, 200) == .3f, "mono: esce su tutti e due i canali"); }
}

static void stress()
{
	std::vector<std::thread> th; std::array<juce::String, 4> msg; std::array<bool, 4> good {}; const double rates[] { 44100, 48000, 96000, 192000 }; std::array<std::unique_ptr<Rig>, 4> rig; for (size_t i = 0; i < 4; ++i) rig[i] = std::make_unique<Rig>(rates[i], 1024);
	for (size_t n = 0; n < 4; ++n) th.emplace_back([&, n] {
		auto& r = *rig[n]; juce::Random q((int) n + 5); auto d = dice((int) n + 50); float top = 0; bool nan = false;
		for (int round = 0; round < 80; ++round) {
			for (auto* p : r.p.getParameters()) if (q.nextFloat() < .3f) p->setValueNotifyingHost(q.nextInt(5) == 0 ? (float) q.nextInt(2) : q.nextFloat()); r.set("level", 0); r.p.bank.random(q.nextInt(16), d); { const int s = r.p.scene(); for (int l = 0; l < kLanes; ++l) for (int i = 0; i < kValues; ++i) if (q.nextInt(4) == 0) r.p.bank.setValue(s, l, i, (float) q.nextInt(2)); for (int l = 0; l < kLanes; ++l) r.p.bank.block(s, l, q.nextInt(12), 1 + q.nextInt(8)); }
			r.p.solo = q.nextInt(5) ? -1 : q.nextInt(10); r.h.bpm = 20 + q.nextFloat() * 400; if (q.nextInt(4) == 0) r.h.ppq = q.nextFloat() * 500 - 20; r.h.play = q.nextInt(6) != 0; r.h.loop = q.nextInt(3) == 0; r.h.ls = std::floor(r.h.ppq); r.h.le = r.h.ls + .25 * (1 + q.nextInt(16)); if (q.nextInt(3) == 0) r.m.addEvent(juce::MidiMessage::noteOn(1, 30 + q.nextInt(30), .8f), 0); if (q.nextInt(5) == 0) r.p.reset();
			const double gain = q.nextInt(4) ? 1 : 4; r.source = [gain](double t, double& a, double& b) { sound(t, a, b); a *= gain; b *= gain; }; r.wipe(); r.run((int) (r.sr * .25), 1 + q.nextInt(1024)); r.m.clear(); for (auto& o : r.out) for (const float v : o) { if (! std::isfinite(v)) nan = true; top = juce::jmax(top, std::abs(v)); }
		}
		r.h.bpm = 120; r.h.loop = false; for (int k = 0; k < 10; ++k) r.set("punch" + juce::String(k), 0); r.set("pattern", 0); r.set("filter", 1); r.set("mix", 1); r.set("level", 0); r.p.solo = -1; r.source = sound; r.run((int) r.sr * 14, 1024); r.wipe(); r.run((int) r.sr, 512); const double rest = r.diff();
		good[n] = ! nan && rest < 1e-4; msg[n] = num(rates[n] / 1000, 1) + " kHz, valori a caso: picco " + num(20 * std::log10(top), 1) + " dBFS" + (nan ? ", NaN" : "") + ", poi il suono torna intatto (" + num(rest, 7) + ")";
	});
	for (auto& t : th) t.join(); for (size_t i = 0; i < 4; ++i) check(good[i], msg[i]);
	auto cpu = [](const char* name, std::function<void(Rig&)> f, double sr = 48000) { Rig r(sr, 256); f(r); r.source = [](double t, double& a, double& b) { a = b = std::fmod(t * 110, 1.0) - .5; }; r.run((int) sr, 256); double t0 = juce::Time::getMillisecondCounterHiRes(); r.run((int) sr * 6, 256); const double pc = (juce::Time::getMillisecondCounterHiRes() - t0) / 60; check(pc < 25, juce::String("CPU ") + name + ": " + num(pc, 2) + "% di un core"); };
	auto full = [](Rig& r) { for (int l = 0; l < kEffects; ++l) { r.p.bank.block(0, l, 0, 16); r.p.bank.setValue(0, l, 4, .3f); } }; cpu("a 48 kHz, griglia vuota", [](Rig& r) { r.empty(); }); cpu("a 48 kHz, pattern iniziale", [](Rig&) {}); cpu("a 48 kHz, dieci effetti insieme", full); cpu("a 192 kHz, dieci effetti insieme", full, 192000);
}

// ---------------------------------------------------------------- finestra
static void photo(juce::Component& c, const juce::File& f) { const auto im = c.createComponentSnapshot(c.getLocalBounds(), true, 1.0f); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); }
struct Hand
{
	juce::Component& ed;
	juce::MouseEvent ev(juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods, int clicks, bool moved) { const auto now = juce::Time::getCurrentTime(); return { juce::Desktop::getInstance().getMainMouseSource(), c->getLocalPoint(&ed, p), juce::ModifierKeys(mods), 0, 0, 0, 0, 0, c, c, now, c->getLocalPoint(&ed, d), now, clicks, moved }; }
	void click(float x, float y, int clicks = 1) { drag(x, y, x, y, clicks); }
	void drag(float x, float y, float x1, float y1, int clicks = 1) { const juce::Point<float> a(x, y), b(x1, y1); auto* c = ed.getComponentAt(a.toInt()); if (c == nullptr) { std::printf("      niente a %g,%g\n", x, y); return; } c->mouseDown(ev(c, a, a, kLeft, clicks, false)); if (a != b) for (int i = 1; i <= 8; ++i) c->mouseDrag(ev(c, a + (b - a) * ((float) i / 8), a, kLeft, clicks, true)); if (clicks > 1) c->mouseDoubleClick(ev(c, b, a, kLeft, clicks, false)); c->mouseUp(ev(c, b, a, kLeft, clicks, a != b)); }
};
static void ui(const juce::File& dir)
{
	Rig r(48000, 480); std::unique_ptr<juce::AudioProcessorEditor> ed(r.p.createEditor()); check(ed != nullptr && ed->getWidth() == 1200 && ed->getHeight() == 720, "finestra 1200 x 720"); ed->setVisible(true); Hand h { *ed }; r.p.bank.block(1, 0, 0, 2); r.p.bank.block(2, 4, 0, 2); r.live(3.05); photo(*ed, dir.getChildFile("Shatter.png"));
	{ const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f); check(true, "disegno di tutta la finestra: " + num((juce::Time::getMillisecondCounterHiRes() - t0) / 20, 1) + " ms"); }
	auto X = [](int i) { return 112 + 1026.0f / 16 * ((float) i + .5f); }; auto Y = [](int lane) { return 94 + 21.6f * ((float) (lane == 10 ? 1 : lane + 2) + .5f); }; auto& b = r.p.bank;
	r.h.play = false; b.clear(0); h.drag(X(3), Y(4), X(6), Y(4)); int from; check(b.span(0, 4, 5, from) == 4 && from == 3 && r.p.effect() == 4, "schermo: un trascinamento fa un blocco di quattro passi e sceglie Tape"); h.click(X(5), Y(4)); check(! b.cell(0, 4, 5) && b.cell(0, 4, 6) == 1, "un clic toglie un passo e divide il blocco"); h.drag(X(3), Y(4), X(9), Y(4)); check(! b.used(0), "trascinare da un passo pieno cancella");
	h.click(936, 507); check(b.used(0), "Undo"); h.click(80, Y(10)); check(r.p.effect() == 10, "clic sul nome: Random"); r.live(.1); { const float w = b.value(0, 10, 9); h.drag(90 + 4 * 91, 620, 90 + 4 * 91, 590); check(b.value(0, 10, 9) > w, "peso di Ring"); h.click(90 + 4 * 91, 620, 2); check(b.value(0, 10, 9) == .5f, "doppio clic: valore di partenza"); h.drag(90, 522, 90, 560); check(b.value(0, 10, 0) < .5f, "peso di Retrig"); } b.clear(0); b.demo(); b.block(0, kRandom, 7, 2); b.block(0, kRandom, 13, 1); r.h.play = true; r.h.ppq = 0; r.live(3.3); photo(*ed, dir.getChildFile("Shatter_random.png")); r.h.play = false;
	// i valori di ogni effetto
	{ int dead = 0; for (int l = 0; l < kEffects; ++l) { h.click(80 + (float) (l % 6 * 76), 440 + (float) (l / 6 * 32)); if (r.p.effect() != l) { ++dead; std::printf("      tasto fermo: %s\n", kLaneNames[l]); } for (int i = 0; i < 8; ++i) { const float a = b.value(0, l, i), x = 104 + 112.0f * (float) (i % 4), y = i < 4 ? 522.0f : 620.0f; h.drag(x, y, x, y + (a > .5f ? 50.0f : -50.0f)); if (std::abs(b.value(0, l, i) - a) < .1f) { ++dead; std::printf("      ferma: %s %d\n", kLaneNames[l], i); } h.click(x, y, 2); if (std::abs(b.value(0, l, i) - startValue(l, i)) > 1e-5f) { ++dead; std::printf("      doppio clic: %s %d\n", kLaneNames[l], i); } } } check(dead == 0, "ottanta manopole degli effetti e doppio clic"); }
	{ int dead = 0; for (const auto& [id, x, y] : std::vector<std::tuple<const char*, float, float>> { { "chance", 750.0f, 554.0f }, { "chaos", 812.0f, 554.0f }, { "filter", 874.0f, 554.0f }, { "mix", 936.0f, 554.0f }, { "seed", 1032.0f, 526.0f }, { "level", 1116.0f, 526.0f }, { "steps", 1050.0f, 442.0f } }) { const float a = r.get(id); h.drag(x, y, x, y + (r.p.apvts.getParameter(id)->getValue() > .5f ? 60.0f : -60.0f)); if (r.get(id) == a) { ++dead; std::printf("      ferma: %s\n", id); } h.click(x, y, 2); if (r.get(id) != a) { ++dead; std::printf("      doppio clic: %s\n", id); } } check(dead == 0, "le altre sette manopole"); }
	{ bool ok = true; for (int k = 0; k < kEffects; ++k) { const juce::Point<float> a(565 + (float) (k % 2 * 87), 445 + (float) (k / 2 * 40)); auto* c = ed->getComponentAt(a.toInt()); const juce::String id = "punch" + juce::String(k); c->mouseDown(h.ev(c, a, a, kLeft, 1, false)); const bool on = r.get(id) > .5f; c->mouseUp(h.ev(c, a, a, kLeft, 1, false)); if (! on || r.get(id) > .5f) { ok = false; std::printf("      Punch %d\n", k); } } check(ok, "Punch: acceso solo finche' si tiene premuto"); }
	{ h.click(609, 667); check(r.get("pattern") < .5f, "Pattern"); h.click(609, 667); h.click(1032, 477); check(r.get("loop") < .5f, "Loop"); h.click(1032, 477); h.click(926, 648); check(r.get("trigger") > .5f, "Latch e Gate"); h.click(926, 648); h.click(870, 648); check(r.get("quantize") == 3, "Quantize avanti"); h.click(808, 648); check(r.get("quantize") == 2, "e indietro"); h.click(1140, 442); check(r.get("rate") == 3, "Rate"); h.click(1100, 442); h.click(1116, 477); }
	{ h.click(720 + 31 * 4 + 15, 472); check(r.p.scene() == 12, "scena 13"); h.click(750, 507); check(b.used(12), "Rand"); const auto a = b.get(12); h.click(812, 507); check(! (b.get(12) == a), "Mutate"); h.click(874, 507); check(! b.used(12), "Clear"); h.click(936, 507); check(b.used(12), "Undo"); h.click(80, 440); h.click(435, 472); check(r.p.solo == 0, "S"); h.click(435, 472); check(r.p.solo == -1, "S di nuovo"); const auto c = b.get(12); h.click(460, 472); check(! (b.get(12) == c), "R"); const auto e = b.get(12); h.click(486, 472); check(! (b.get(12) == e), "M"); }
	{ for (int l = 0; l < kLanes; ++l) for (int i = 0; i < 16; i += 2) b.block(0, l, i, 1 + i / 2 % 2); h.click(735, 442); r.set("chance", .6f); r.set("rate", 0); r.h.play = true; r.h.ppq = 0; r.live(1.2); photo(*ed, dir.getChildFile("x_pieno.png")); r.set("steps", 5); r.live(.8); photo(*ed, dir.getChildFile("x_cinque.png")); ed->setSize(720, 432); r.live(.2); photo(*ed, dir.getChildFile("x_piccola.png")); ed.reset(); check(r.p.editorWidth == 720, "la larghezza della finestra si ricorda"); }
}
int main(int argc, char** argv)
{
	juce::ScopedJuceInitialiser_GUI gui; const juce::String part = argc > 1 ? argv[1] : "dsp"; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 2 ? argv[2] : ".");
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else ui(dir);
	std::printf("%s\n", bad ? "FALLITO" : "TUTTO OK"); return bad ? 1 : 0;
}
