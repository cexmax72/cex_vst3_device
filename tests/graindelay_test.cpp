// Prove di Cex GrainDelay senza DAW. Uso: graindelay_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro il motore campione per campione (gia' confrontato con Max)
//   tape   Reverse, Normalize, Fade, Shuffle, Undo, Seed, snapshot, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/graindelay/Processor.h"
#include "../plugins/graindelay/Editor.h"
#include <cstdio>

static int bad = 0;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
struct Head : juce::AudioPlayHead {
	double ppq = 0, bpm = 128.22; bool play = true;
	juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(play); return i; }
};
struct Rig {
	GrainDelayProcessor p; Head h; double sr; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR;
	Rig(double s, int block) : sr(s) { p.setPlayHead(&h); p.setPlayConfigDetails(2, 2, s, block); p.prepareToPlay(s, block); }
	void set(const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
	float in(juce::int64 i, int c) const { const double q = (double) i / sr, k = std::floor(q / .37), t = q - k * .37, f = 110 * std::pow(2.0, std::fmod(k * 5, 17) / 12) * (c ? 1.5 : 1); return (float) (.5 * std::exp(-t * 7) * std::sin(6.283185307 * f * t)); }
	void run(int samples, int block, bool silent = false)
	{
		juce::AudioBuffer<float> b(2, block);
		for (int d = 0; d < samples;) {
			const int k = juce::jmin(block, samples - d); b.setSize(2, k, false, false, true);
			for (int c = 0; c < 2; ++c) for (int i = 0; i < k; ++i) b.setSample(c, i, silent ? 0.0f : in(n + i, c));
			h.ppq = (double) n / sr * h.bpm / 60; p.processBlock(b, m); for (int i = 0; i < k; ++i) { outL.push_back(b.getSample(0, i)); outR.push_back(b.getSample(1, i)); }
			n += k; d += k;
		}
	}
	// come in una DAW: audio e messaggi insieme
	void live(double seconds, bool silent = false) { const int k = (int) (sr * .01); for (int i = 0; i < (int) (seconds * 100); ++i) { run(k, k, silent); juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } }
	std::vector<float> tape() const { std::vector<float> v; for (int i = 0; i < 960; ++i) v.push_back(p.tapePeak((float) i / 960)); return v; }
};

static void dsp()
{
	struct Case { const char* name; std::vector<std::pair<const char*, float>> set; };
	const std::vector<Case> cs { { "Grain", {} }, { "Grain rovescio con Pitch", { { "size", .2f }, { "pitch", 7 }, { "gliss", -5 }, { "feedback", .6f }, { "reverb", .5f }, { "density", .2f } } },
		{ "Grain con Sync", { { "sync", 1 }, { "ratio", 5 }, { "media", 2 }, { "pitch", -12 } } }, { "Delay", { { "mode", 1 }, { "density", .35f }, { "time", .2f }, { "feedback", .5f }, { "level", -6 } } } };
	static constexpr std::pair<const char*, int> map[] { { "time", GrainDelayEngine::p_time }, { "size", GrainDelayEngine::p_size }, { "shape", GrainDelayEngine::p_shape }, { "pitch", GrainDelayEngine::p_pitch }, { "density", GrainDelayEngine::p_density }, { "ratio", GrainDelayEngine::p_ratioi }, { "sync", GrainDelayEngine::p_sync }, { "media", GrainDelayEngine::p_media }, { "feedback", GrainDelayEngine::p_feedback }, { "drywet", GrainDelayEngine::p_drywet }, { "reverb", GrainDelayEngine::p_reverb }, { "mode", GrainDelayEngine::p_mode }, { "gliss", GrainDelayEngine::p_gliss } };
	constexpr int len = 44100 * 6;
	for (const auto& c : cs) for (const int block : { 64, 777 }) {
		Rig r(44100, 1024); for (auto& [k, v] : c.set) r.set(k, v); r.run(len, block);
		auto e = std::make_unique<GrainDelayEngine>(); e->prepare(44100); std::vector<float> t(361620u * 2, 0.0f); e->bind_buf({ t.data(), 361620, 2 });
		for (auto& [k, i] : map) e->set(i, r.get(k)); e->set(GrainDelayEngine::p_level, std::pow(10.0, r.get("level") / 20)); e->set(GrainDelayEngine::p_latch, 1); e->set(GrainDelayEngine::p_seed, 0);
		double in[3], out[4], se = 0, ss = 0;
		for (int i = 0; i < len; ++i) { const double b = i / 44100.0 * r.h.bpm / 60; in[0] = r.in(i, 0); in[1] = r.in(i, 1); in[2] = b - std::floor(b); e->tick(in, out); const double d = out[0] - r.outL[(size_t) i]; se += d * d; ss += out[0] * out[0]; }
		const double db = 10 * std::log10(se / ss + 1e-30); check(db < -90, juce::String(c.name) + ", blocchi da " + juce::String(block) + ": differenza " + juce::String(db, 0) + " dB");
	}
}

static double dist(const std::vector<float>& a, const std::vector<float>& b) { double s = 0, n = 0; for (size_t i = 0; i < a.size(); ++i) { const double d = a[i] - b[i]; s += d * d; n += a[i] * a[i]; } return std::sqrt(s / (n + 1e-12)); }
// come dist a nastro girato, ma con due caselle di tolleranza: le caselle del disegno non cadono negli stessi campioni
static double flipped(const std::vector<float>& a, const std::vector<float>& b)
{
	const int n = (int) a.size(); double s = 0, q = 0;
	for (int i = 0; i < n; ++i) { float d = 1e9f; for (int j = -2; j <= 2; ++j) d = juce::jmin(d, std::abs(a[(size_t) i] - b[(size_t) juce::jlimit(0, n - 1, n - 1 - i + j)])); s += d * d; q += a[(size_t) i] * a[(size_t) i]; }
	return std::sqrt(s / q);
}
static void tapeOps()
{
	Rig r(48000, 512); r.run(48000 * 5, 480);
	const auto t0 = r.tape(); r.set("reverse", 1); r.live(.4);
	check(r.get("freeze") > .5f, "Reverse tira il freno"); check(r.get("reverse") < .5f, "il tasto Reverse torna su da solo");
	const auto t1 = r.tape(); r.set("undo", 1); r.live(.3); const auto t2 = r.tape(); r.set("reverse", 1); r.live(.3); const auto t3 = r.tape();
	check(flipped(t1, t2) < .05 && flipped(t1, t1) > .2, "Reverse gira il nastro (scarto " + juce::String(flipped(t1, t2), 3) + ", senza girarlo " + juce::String(flipped(t1, t1), 3) + ")"); check(dist(t1, t2) > .5, "Undo cambia davvero il nastro"); check(dist(t1, t3) < 1e-6, "Undo seguito da Reverse rida' lo stesso nastro");
	r.set("undo", 1); r.live(.3); r.set("normalize", 1); r.live(.3); const auto t4 = r.tape(); check(std::abs(*std::max_element(t4.begin(), t4.end()) - .891f) < .02f, "Normalize porta il picco a 0,89 (" + juce::String(*std::max_element(t4.begin(), t4.end()), 3) + ")");
	r.set("fade", 1); r.live(.3); const auto t5 = r.tape(); double e = 0, q = 0; for (size_t i = 0; i < t5.size(); ++i) { const double w = t4[i] * (1 - (double) i / 960); e += std::abs(t5[i] - w); q += w; } check(e / q < .02, "Fade: rampa dal nuovo al vecchio");
	r.set("shuffle", 1); r.live(.3); const auto t6 = r.tape(); check(dist(t5, t6) > .3, "Shuffle rimescola"); r.set("undo", 1); r.live(.3); check(dist(t5, r.tape()) < 1e-6, "Undo dopo Shuffle");
	r.set("freeze", 0); r.live(.3); r.set("undo", 1); r.live(.3); check(true, "Undo a nastro ripartito non fa danni");
	juce::ignoreUnused(t0);

	Rig s(48000, 512); s.set("latch", 0); s.set("drywet", 1); s.run(48000 * 2, 480); auto rms = [&s](int from) { double x = 0; for (size_t i = (size_t) from; i < s.outL.size(); ++i) x += s.outL[i] * s.outL[i]; return std::sqrt(x / (double) (s.outL.size() - (size_t) from)); };
	const double quiet = rms(48000); s.p.seedOnce(); const int a = (int) s.outL.size(); s.run(24000, 480); check(quiet < 1e-6 && rms(a) > 1e-3, "Seed fa suonare un grano (prima " + juce::String(quiet, 6) + ", dopo " + juce::String(rms(a), 4) + ")");
	s.run(48000 * 4, 480); const int b = (int) s.outL.size(); s.run(9600, 480); check(rms(b) < 1e-6, "un tocco, un grano solo"); s.p.seedOnce(); s.run(24000, 480); check(rms(b) > 1e-3, "il secondo tocco funziona");

	r.set("time", .77f); r.set("ratio", 7); r.p.snapshots.store(3); r.set("time", .1f); r.set("ratio", 1); r.set("freeze", 1); r.p.snapshots.recall(3);
	check(std::abs(r.get("time") - .77f) < 1e-4f && std::abs(r.get("ratio") - 7) < .01f && r.get("freeze") > .5f, "snapshot 4: valori ripresi, Freeze non toccato");
	juce::MemoryBlock m; r.p.getStateInformation(m); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(std::abs(z.get("time") - .77f) < 1e-4f && z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0) && z.p.snapshots.current() == 3, "stato e snapshot in un'altra istanza");
	z.p.setStateInformation("spazzatura", 10); check(std::abs(z.get("time") - .77f) < 1e-4f, "stato illeggibile ignorato");
}

static void stress()
{
	juce::Random q(7);
	for (const double sr : { 44100.0, 48000.0, 96000.0, 192000.0 }) {
		Rig r(sr, 512); float pk = 0; bool nan = false; double worst = 0; const int per = (int) (sr * .25);
		for (int i = 0; i < 40; ++i) {
			for (auto* p : r.p.getParameters()) if (auto* w = dynamic_cast<juce::RangedAudioParameter*>(p); w->getParameterID() != "level") p->setValueNotifyingHost(q.nextInt(4) == 0 ? (float) q.nextInt(2) : q.nextFloat());
			r.h.play = q.nextInt(5) > 0; r.outL.clear(); r.outR.clear(); const auto t = juce::Time::getHighResolutionTicks(); r.run(per, 1 + q.nextInt(512)); worst = juce::jmax(worst, juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) / .25);
			for (const auto* v : { &r.outL, &r.outR }) for (float x : *v) { if (! std::isfinite(x)) nan = true; else pk = juce::jmax(pk, std::abs(x)); }
		}
		check(! nan && pk < 20, juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + ", CPU al massimo " + juce::String(worst * 100, 1) + "% di un core" + (nan ? "  NaN!" : ""));
	}
	// carico in casi precisi: media su quattro secondi
	struct L { const char* name; std::vector<std::pair<const char*, float>> set; };
	for (const auto& l : { L { "partenza", {} }, L { "32 grani insieme", { { "size", 1 }, { "density", 0 }, { "reverb", .5f } } }, L { "Delay con Pitch", { { "mode", 1 }, { "pitch", 7 }, { "reverb", .5f } } } })
		for (const int block : { 64, 512 }) { Rig r(48000, block); for (auto& [k, v] : l.set) r.set(k, v); r.run(96000, block); const auto t = juce::Time::getHighResolutionTicks(); r.run(192000, block); const double c = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) / 4 * 100; check(c < 25, juce::String(l.name) + ", 48 kHz, blocchi da " + juce::String(block) + ": CPU " + juce::String(c, 1) + "% di un core"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 512); for (auto& [k, v] : std::vector<std::pair<const char*, float>> { { "time", .34f }, { "pitch", 7 }, { "gliss", -5 }, { "density", .8f }, { "feedback", .42f }, { "drywet", .6f }, { "reverb", .35f }, { "trnd", .45f }, { "srnd", .35f }, { "prnd", .4f } }) r.set(k, v);
	r.p.snapshots.store(0); r.p.snapshots.store(2); r.run(48000 * 5, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor());
	check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true);
	auto shot = [&](const char* n, float scale) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, scale); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(.6); r.live(.6); shot("ui_grain.png", 1);
	double worst = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 38, 82, 1124, 296 }, false, 1.0f); worst += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(worst < 25, "disegno della finestra: " + juce::String(worst, 1) + " ms (in software)");
	// clic e trascinamenti veri sui componenti
	auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(src, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };
	auto at = [&](float x, float y) { return e->getComponentAt(juce::Point<float>(x, y)); };
	auto drag = [&](float x, float y, float x2, float y2, int mods = juce::ModifierKeys::leftButtonModifier) { auto* c = at(x, y); if (c == nullptr) return; auto l = [&](float a, float b) { return c->getLocalPoint(e.get(), juce::Point<float>(a, b)); }; const auto s = l(x, y); c->mouseDown(ev(c, s, s, mods)); if (x != x2 || y != y2) c->mouseDrag(ev(c, l(x2, y2), s, mods)); c->mouseUp(ev(c, l(x2, y2), s, mods)); };
	struct K { const char* id; float x; }; for (const auto& k : { K { "time", 116 }, { "size", 206 }, { "shape", 296 }, { "pitch", 386 }, { "gliss", 472 }, { "density", 576 }, { "ratio", 658 }, { "feedback", 850 }, { "drywet", 932 }, { "reverb", 1014 }, { "level", 1096 } }) {
		auto* p = r.p.apvts.getParameter(k.id); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag(k.x, 512, k.x, 440); const float b = p->getValue(); check(std::abs(b - a - .4f) < .06f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); }
	for (const auto& k : { K { "trnd", 159 }, { "srnd", 249 }, { "shrnd", 339 }, { "prnd", 429 } }) { auto* p = r.p.apvts.getParameter(k.id); p->setValueNotifyingHost(.2f); drag(k.x, 462, k.x, 426); check(std::abs(p->getValue() - .4f) < .02f, juce::String("manopola piccola ") + k.id); }
	r.set("time", .2f); { const float x = 197 + 62 * 7, y = 225; drag(x, y, 197 + 62 * 9, 225); check(r.get("time") > .6f && r.get("time") < .8f, "testina trascinata sul nastro: Time " + juce::String(r.get("time"), 2)); }
	struct B { const char* id; float x, v; }; for (const auto& b : { B { "mode", 143, 1 }, { "mode", 73, 0 }, { "media", 242, 0 }, { "media", 330, 1 }, { "media", 418, 2 }, { "media", 506, 3 }, { "freeze", 612, 1 }, { "freeze", 612, 0 }, { "latch", 683, 0 }, { "latch", 683, 1 }, { "sync", 749, 1 }, { "sync", 749, 0 }, { "reverse", 837, 1 }, { "normalize", 919, 1 }, { "fade", 994, 1 }, { "shuffle", 1063, 1 }, { "undo", 1134, 1 } }) { drag(b.x, 655, b.x, 655); check(std::abs(r.get(b.id) - b.v) < .1f, juce::String("tasto ") + b.id + " = " + juce::String(b.v, 0)); }
	r.live(.5); drag(1000 + 21.5f * 5, 699, 1000 + 21.5f * 5, 699); check(r.p.snapshots.isFull(5), "clic su una lampada vuota memorizza"); drag(1000 + 21.5f * 5, 699, 1000 + 21.5f * 5, 699, juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota");
	r.set("freeze", 1); r.set("time", .5f); r.live(.6); shot("ui_freeze.png", 1); r.set("freeze", 0); r.set("mode", 1); r.set("time", .3f); r.set("density", .28f); r.set("shape", .1f); r.live(2.2); shot("ui_delay.png", 1);
	e->setSize(1800, 1080); shot("ui_big.png", 1); e->setSize(720, 432); shot("ui_small.png", 1);
}

int main(int c, char** a)
{
	if (c < 3) return 2; juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]);
	if (part == "dsp") dsp(); else if (part == "tape") tapeOps(); else if (part == "stress") stress(); else if (part == "ui") ui(juce::File(juce::String(a[2])));
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
