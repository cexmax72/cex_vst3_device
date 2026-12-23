// Prove di Cex Dynamics senza DAW. Uso: dynamics_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro i due motori campione per campione (gia' confrontati con Max)
//   use    Trig, Side, Sync dopo un salto, soglia di Comp, storia, snapshot, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/dynamics/Processor.h"
#include "../plugins/dynamics/Editor.h"
#include <cstdio>
using E = DynamicsEngine;
static int bad = 0;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
struct Head : juce::AudioPlayHead {
	double ppq = 0, bpm = 128.22; bool play = true;
	juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(play); return i; }
};
using Set = std::vector<std::pair<const char*, float>>;
struct Rig {
	DynamicsProcessor p; Head h; double sr, ppq0 = 0; int sc; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR; float amp = 1;
	Rig(double s, int block, int side = 0) : sr(s), sc(side)
	{
		auto l = p.getBusesLayout(); l.inputBuses.getReference(1) = side == 2 ? juce::AudioChannelSet::stereo() : side == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::disabled();
		check(p.setBusesLayout(l), "ingressi: stereo + sidechain da " + juce::String(side)); p.setRateAndBufferSizeDetails(s, block); p.setPlayHead(&h); p.prepareToPlay(s, block);
	}
	void set(const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
	float in(juce::int64 i, int c) const { const double q = (double) i / sr, k = std::floor(q / .37), t = q - k * .37, f = 110 * std::pow(2.0, std::fmod(k * 5, 17) / 12) * (c ? 1.5 : 1); return amp * (float) (.7 * std::exp(-t * 7) * std::sin(6.283185307 * f * t)); }
	float side(juce::int64 i, int c) const { const double q = (double) i / sr, t = q - std::floor(q / .5) * .5; return (float) ((c ? .7 : .9) * std::exp(-t * 12) * std::sin(6.283185307 * 60 * t)); }
	void run(int samples, int block)
	{
		juce::AudioBuffer<float> b(2 + sc, block);
		for (int d = 0; d < samples;) {
			const int k = juce::jmin(block, samples - d); b.setSize(2 + sc, k, false, false, true);
			for (int c = 0; c < 2 + sc; ++c) for (int i = 0; i < k; ++i) b.setSample(c, i, c < 2 ? in(n + i, c) : side(n + i, c - 2));
			h.ppq = ppq0 + (double) n / sr * h.bpm / 60; p.processBlock(b, m); for (int i = 0; i < k; ++i) { outL.push_back(b.getSample(0, i)); outR.push_back(b.getSample(1, i)); }
			n += k; d += k;
		}
	}
	void live(double seconds) { const int k = (int) (sr * .01); for (int i = 0; i < (int) (seconds * 100); ++i) { run(k, k); juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } }
	double rms(size_t a, size_t b) const { double s = 0; for (size_t i = a; i < b; ++i) s += outL[i] * outL[i] + outR[i] * outR[i]; return std::sqrt(s / (double) (2 * (b - a))); }
};

static void dsp()
{
	struct Case { const char* name; int sc; Set set; };
	const std::vector<Case> cs { { "Env", 0, {} }, { "Half-life con Side stereo", 2, { { "function", 1 }, { "character", 1 }, { "source", 3 }, { "half", 90 } } }, { "Comp con Side mono, Dry/Wet", 1, { { "function", 3 }, { "source", 3 }, { "shape", .3f }, { "mod", .2f }, { "drywet", .7f }, { "level", -3 } } },
		{ "Sync in L/R", 0, { { "source", 2 }, { "ratio", 5 }, { "mode", 2 }, { "function2", 1 }, { "shape2", .2f } } }, { "Series, Filter e Follow", 0, { { "function", 4 }, { "mode", 3 }, { "function2", 2 }, { "shape", .4f }, { "mod", .8f }, { "sense", 6 } } }, { "Linked, Comp", 0, { { "function", 3 }, { "mode", 1 }, { "shape", .3f }, { "mod", .3f }, { "mod2", .2f } } } };
	constexpr int len = 44100 * 5;
	for (const auto& c : cs) for (const int block : { 64, 777 }) {
		Rig r(44100, 1024, c.sc); for (auto& [k, v] : c.set) r.set(k, v); r.run(len, block);
		auto a = std::make_unique<E>(), b = std::make_unique<E>(); a->prepare(44100); b->prepare(44100); b->set(E::p_role, 1);
		auto g = [&r](const char* i) { return (double) r.get(i); };
		for (auto* e : { a.get(), b.get() }) { e->set(E::p_sense, g("sense")); e->set(E::p_ratioi, g("ratio")); e->set(E::p_source, g("source")); e->set(E::p_mode, g("mode")); }
		a->set(E::p_func, g("function")); a->set(E::p_alt, g("alt")); a->set(E::p_shape, g("shape")); a->set(E::p_modp, g("mod")); a->set(E::p_sh2, g("shape2")); a->set(E::p_md2, g("mod2")); a->set(E::p_vchar, g("character")); a->set(E::p_hatt, g("attack")); a->set(E::p_hhalf, g("half"));
		b->set(E::p_func, g("function2")); b->set(E::p_alt, g("alt2")); b->set(E::p_shape, g("shape2")); b->set(E::p_modp, g("mod2")); b->set(E::p_drywet, g("drywet")); b->set(E::p_level, std::pow(10.0, g("level") / 20));
		double in[6] {}, o1[5], o2[5], se = 0, ss = 0;
		for (int i = 0; i < len; ++i) {
			const double q = i / 44100.0 * r.h.bpm / 60; in[0] = r.in(i, 0); in[1] = r.in(i, 1); in[2] = q - std::floor(q); in[3] = c.sc == 2 ? .5 * ((double) r.side(i, 0) + r.side(i, 1)) : c.sc == 1 ? r.side(i, 0) : 0; in[4] = in[5] = 0; a->tick(in, o1); in[4] = o1[0]; in[5] = o1[1]; b->tick(in, o2);
			const double d = o2[0] - r.outL[(size_t) i], e = o2[1] - r.outR[(size_t) i]; se += d * d + e * e; ss += o2[0] * o2[0] + o2[1] * o2[1];
		}
		const double db = 10 * std::log10(se / (ss + 1e-30) + 1e-30); check(db < -90 && ss > 1, juce::String(c.name) + ", blocchi da " + juce::String(block) + ": differenza " + juce::String(db, 0) + " dB");
	}
}

static void use()
{
	{
		Rig r(48000, 512); r.set("source", 1); r.set("shape", .2f); r.run(48000, 480); check(r.rms(24000, 48000) < 1e-6, "sorgente Trig: chiuso senza Trig"); r.p.trigOnce(); r.run(9600, 2048); check(r.rms(48000, 57600) > 1e-3, "un tocco di Trig apre anche con blocchi da 2048");
		r.run(96000, 480); check(r.rms(140000, 150000) < 1e-3, "dopo il tocco si richiude"); r.set("trig", 1); r.run(480, 480); r.p.snapshots.store(0); juce::MemoryBlock m; r.p.getStateInformation(m); Rig z(48000, 512); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(z.get("trig") < .5f, "Trig non resta premuto riaprendo il progetto");
	}
	{
		// Side: gain segue la sidechain, non l'ingresso
		Rig r(48000, 512, 2); r.set("source", 3); r.set("function", 2); r.set("shape", 0); r.amp = 0; r.run(48000, 480); float hi = 0; for (int i = 0; i < 200; ++i) { r.run(240, 240); hi = juce::jmax(hi, r.p.channel(0).gain); } check(hi > .1f && r.p.sidechainOn(), "Side: la sidechain muove il guadagno con l'ingresso muto (" + juce::String(hi, 2) + ")");
		Rig q(48000, 512); q.set("source", 3); q.run(48000, 480); check(q.rms(24000, 48000) < 1e-6 && ! q.p.sidechainOn(), "Side senza sidechain: chiuso, e il pannello lo sa");
	}
	{
		// Sync 1/1 dopo un salto a meta' battuta: l'apertura cade ancora all'inizio delle quattro semiminime
		Rig r(48000, 512); r.h.bpm = 120; r.set("source", 2); r.set("ratio", 0); r.set("shape", 0); r.ppq0 = 6; double at = -1; float last = 0; for (int i = 0; i < 400 && at < 0; ++i) { r.run(480, 480); const float g = r.p.channel(0).gain; if (i > 2 && g > last + .2f) at = r.ppq0 + (double) r.n / 48000 * 2; last = g; } check(std::abs(at - 8) < .06, "Sync 1/1 partendo dal battito 6: apre al battito " + juce::String(at, 2));
	}
	{
		// Comp: con una sinusoide a -6 dB la riduzione segue soglia e rapporto scritti sul pannello
		Rig r(48000, 512); r.set("function", 3); r.set("shape", 1 - 18 / 30.1f); r.set("mod", .25f); juce::AudioBuffer<float> b(2, 480); double ph = 0; for (int k = 0; k < 300; ++k) { for (int i = 0; i < 480; ++i) { const float s = .5f * (float) std::sin(ph); ph += 6.283185307 * 1000 / 48000; b.setSample(0, i, s); b.setSample(1, i, s); } r.p.processBlock(b, r.m); }
		const float got = r.p.channel(0).reduction, pk = 12 * (1 - 1 / 7.0f), rm = 9 * (1 - 1 / 7.0f); check(got > rm - 1 && got < pk + 1, "Comp 7:1 a -18 dB su una sinusoide a -6 dB: riduzione " + juce::String(got, 1) + " dB (attesa fra " + juce::String(rm, 1) + " e " + juce::String(pk, 1) + ")");
	}
	{
		Rig r(48000, 512); r.set("mode", 3); r.run(48000 * 5, 480); float a = 0, b = 0; for (int i = 0; i < 240; ++i) { a = juce::jmax(a, r.p.history(0, i).level); b = juce::jmax(b, r.p.history(1, i).level); } check(a > .1f && b > .05f && b < 2, "storia dei due canali: picchi " + juce::String(a, 2) + " e " + juce::String(b, 2));
		r.set("shape", .77f); r.set("half", 900); r.set("function2", 5); r.p.snapshots.store(3); r.set("shape", .1f); r.set("half", 20); r.set("function2", 0); r.p.snapshots.recall(3); check(std::abs(r.get("shape") - .77f) < 1e-4f && std::abs(r.get("half") - 900) < .5f && r.get("function2") > 4.5f, "snapshot 4: valori ripresi");
		juce::MemoryBlock m; r.p.getStateInformation(m); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(std::abs(z.get("shape") - .77f) < 1e-4f && std::abs(z.get("half") - 900) < .5f && z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0), "stato e snapshot in un'altra istanza"); z.p.setStateInformation("spazzatura", 10); check(std::abs(z.get("shape") - .77f) < 1e-4f, "stato illeggibile ignorato");
		auto* h = r.p.apvts.getParameter("half"); check(std::abs(h->convertFrom0to1(h->getValueForText("1.5 s")) - 1500) < 5 && std::abs(h->convertFrom0to1(h->getValueForText("80 ms")) - 80) < 1, "valori scritti a mano: 1.5 s e 80 ms");
	}
}

static void stress()
{
	juce::Random q(7);
	for (const double sr : { 44100.0, 48000.0, 96000.0, 192000.0 }) {
		Rig r(sr, 512, 2); float pk = 0; bool nan = false; const int per = (int) (sr * .25); double cpu = 0;
		for (int i = 0; i < 60; ++i) {
			for (auto* p : r.p.getParameters()) if (auto* w = dynamic_cast<juce::RangedAudioParameter*>(p); w->getParameterID() != "level") p->setValueNotifyingHost(q.nextInt(4) == 0 ? (float) q.nextInt(2) : q.nextFloat());
			r.h.play = q.nextInt(5) > 0; r.outL.clear(); r.outR.clear(); const auto t = juce::Time::getHighResolutionTicks(); r.run(per, 1 + q.nextInt(512)); cpu = juce::jmax(cpu, juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) / .25);
			for (const auto* v : { &r.outL, &r.outR }) for (float x : *v) { if (! std::isfinite(x)) nan = true; else pk = juce::jmax(pk, std::abs(x)); }
		}
		check(! nan && pk < 40, juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + ", CPU al massimo " + juce::String(cpu * 100, 1) + "% di un core" + (nan ? "  NaN!" : ""));
	}
	struct L { const char* name; Set set; };
	for (const auto& l : { L { "partenza", {} }, L { "Follow in serie con Follow", { { "function", 2 }, { "function2", 2 }, { "mode", 3 } } }, L { "Vactrol e Comp", { { "function", 1 }, { "function2", 3 }, { "mode", 3 } } } })
		for (const int block : { 64, 512 }) { Rig r(48000, block); for (auto& [k, v] : l.set) r.set(k, v); r.run(48000, block); const auto t = juce::Time::getHighResolutionTicks(); r.run(192000, block); const double c = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) / 4 * 100; check(c < 15, juce::String(l.name) + ", 48 kHz, blocchi da " + juce::String(block) + ": CPU " + juce::String(c, 1) + "% di un core"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 512, 2); for (auto& [k, v] : Set { { "shape", .42f }, { "mod", .36f }, { "sense", 3 } }) r.set(k, v);
	for (int i : { 0, 1, 3, 4, 2 }) r.p.snapshots.store(i); r.run(48000 * 5, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor());
	check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true);
	auto shot = [&](const char* n, float scale) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, scale); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(.83); shot("dy_env.png", 1);
	double ms = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 36, 54, 640, 372 }, false, 1.0f); ms += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(ms < 25, "disegno dello schermo: " + juce::String(ms, 1) + " ms (in software)");
	auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(src, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };
	auto drag = [&](float x, float y, float y2, int mods = juce::ModifierKeys::leftButtonModifier, bool up = true) { auto* c = e->getComponentAt(juce::Point<float>(x, y)); if (c == nullptr) return; auto l = [&](float b) { return c->getLocalPoint(e.get(), juce::Point<float>(x, b)); }; const auto s = l(y); c->mouseDown(ev(c, s, s, mods)); if (y != y2) c->mouseDrag(ev(c, l(y2), s, mods)); if (up) c->mouseUp(ev(c, l(y2), s, mods)); };
	struct K { const char* id; float x, y; }; auto knobs = [&](const std::vector<K>& ks) { r.live(.1); for (const auto& k : ks) { auto* p = r.p.apvts.getParameter(k.id); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag(k.x, k.y, k.y - 72); const float b = p->getValue(); check(std::abs(b - a - .4f) < .06f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); } };
	knobs({ { "shape", 816, 262 }, { "mod", 976, 182 }, { "sense", 92, 592 }, { "ratio", 180, 592 }, { "shape2", 402, 592 }, { "mod2", 502, 592 }, { "drywet", 888, 604 }, { "level", 1040, 604 } });
	{ auto y = [](float d) { return 68 + 16 + 200 * (12 - d) / 60; }; r.set("function", 3); r.set("mode", 0); r.set("shape", .5f); r.live(.1); drag(500, y(-15.05f), y(-20)); check(std::abs(-30.1f + 30.1f * r.get("shape") + 20) < .1f, "soglia trascinata sullo schermo: " + juce::String(-30.1f + 30.1f * r.get("shape"), 1) + " dB"); r.set("mode", 1); r.set("mod", .5f); r.live(.1); drag(500, y(-15.05f), y(-10)); check(std::abs(-30.1f + 30.1f * r.get("mod") + 10) < .1f, "Linked: la linea muove Mod"); r.set("mode", 2); r.set("function2", 3); r.set("shape2", .9f); r.live(.1); drag(500, y(-3.01f), y(-6)); check(std::abs(-30.1f + 30.1f * r.get("shape2") + 6) < .1f, "L/R: la seconda soglia muove Shape 2"); r.set("function", 0); r.set("mode", 0); r.live(.1); }
	r.set("function", 1); r.set("character", 1); knobs({ { "attack", 976, 318 }, { "half", 816, 262 }, { "mod", 976, 182 } });
	struct B { const char* id; float x, y, v; }; std::vector<B> bs; for (int i = 5; i >= 0; --i) { bs.push_back({ "function", 741 + 62.0f * (float) i, 101, (float) i }); bs.push_back({ "function2", 381 + 58.0f * (float) i, 522, (float) i }); } for (int i = 3; i >= 0; --i) { bs.push_back({ "source", 82 + 64.0f * (float) i, 488, (float) i }); bs.push_back({ "mode", 386 + 68.0f * (float) i, 488, (float) i }); }
	for (const auto& b : { B { "alt", 1119, 101, 1 }, { "alt", 1119, 101, 0 }, { "alt2", 734, 522, 1 }, { "alt2", 734, 522, 0 }, { "character", 1092, 330, 0 }, { "character", 1092, 362, 1 } }) bs.push_back(b);
	for (const auto& b : bs) { drag(b.x, b.y, b.y); check(std::abs(r.get(b.id) - b.v) < .1f, juce::String("tasto ") + b.id + " = " + juce::String(b.v, 0)); }
	drag(271, 587, 600, juce::ModifierKeys::leftButtonModifier, false); const bool held = r.get("trig") > .5f; if (auto* c = e->getComponentAt(271, 587)) c->mouseUp(ev(c, { 50, 50 }, { 50, 50 }, 0)); check(held && r.get("trig") < .5f, "Trig: su mentre e' premuto, giu' quando si lascia");
	drag(812 + 164, 488, 488); check(r.p.snapshots.isFull(5), "clic su uno snapshot vuoto memorizza"); drag(812 + 164, 488, 488, juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota"); drag(826, 488, 488); check(std::abs(r.get("shape") - .42f) < .001f && r.p.snapshots.current() == 0, "clic su uno snapshot pieno richiama");
	auto scene = [&](const char* n, const Set& s, double t) { for (auto& [k, v] : s) r.set(k, v); r.live(t); shot(n, 1); };
	r.set("function", 0); r.live(.2); scene("dy_comp.png", { { "function", 3 }, { "mode", 3 }, { "function2", 4 }, { "shape2", .5f }, { "mod2", .62f } }, 4.2); scene("dy_half.png", { { "function", 1 }, { "character", 1 }, { "mode", 2 }, { "half", 120 }, { "attack", 2 }, { "source", 3 } }, 4.2); scene("dy_lorenz.png", { { "function", 5 }, { "mode", 2 }, { "function2", 3 }, { "shape2", .4f }, { "mod2", .2f }, { "source", 0 } }, 4.2); scene("dy_linked.png", { { "function", 3 }, { "mode", 1 }, { "source", 0 } }, .5);
	e->setSize(1800, 1080); shot("dy_big.png", 1); e->setSize(720, 432); shot("dy_small.png", 1);
}

int main(int c, char** a)
{
	if (c < 3) return 2; juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]);
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else if (part == "ui") ui(juce::File(juce::String(a[2])));
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
