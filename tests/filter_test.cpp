// Prove di Cex Filter senza DAW. Uso: filter_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro i due motori (gia' confrontati con Max); curva disegnata contro risposta misurata
//   use    LFO, Sync dopo un salto, inviluppo, oscillazione, cambio di modo, snapshot, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/filter/Processor.h"
#include "../plugins/filter/Editor.h"
#include <cstdio>
static int bad = 0; static constexpr int kLeft = juce::ModifierKeys::leftButtonModifier;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
struct Head : juce::AudioPlayHead {
	double ppq = 0, bpm = 120; bool play = true;
	juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(play); return i; }
};
using Set = std::vector<std::pair<const char*, float>>;
struct Rig {
	FilterProcessor p; Head h; double sr, ppq0 = 0; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR; float amp = 1; std::function<float(juce::int64, int)> gen;
	Rig(double s, int block, const Set& v = {}) : sr(s)
	{
		for (auto& [k, x] : v) set(k, x);
		p.setRateAndBufferSizeDetails(s, block); p.setPlayHead(&h); p.prepareToPlay(s, block);
	}
	void set(const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
	float in(juce::int64 i, int c) const { if (gen) return gen(i, c); const double q = (double) i / sr, k = std::floor(q / .37), t = q - k * .37, f = 110 * std::pow(2.0, std::fmod(k * 5, 17) / 12) * (c ? 1.5 : 1), z = std::exp(-t * 7); double s = 0; for (int j = 1; j < 12; ++j) s += std::sin(6.283185307 * f * j * t) / j; return amp * (float) (.4 * z * s); }
	void run(int samples, int block)
	{
		juce::AudioBuffer<float> b(2, block);
		for (int d = 0; d < samples;) {
			const int k = juce::jmin(block, samples - d); b.setSize(2, k, false, false, true); for (int c = 0; c < 2; ++c) for (int i = 0; i < k; ++i) b.setSample(c, i, in(n + i, c));
			h.ppq = ppq0 + (double) n / sr * h.bpm / 60; p.processBlock(b, m); for (int i = 0; i < k; ++i) { outL.push_back(b.getSample(0, i)); outR.push_back(b.getSample(1, i)); } n += k; d += k;
		}
	}
	void live(double seconds) { const int k = (int) (sr * .01); for (int i = 0; i < (int) (seconds * 100); ++i) { run(k, k); juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } }
	double rms(size_t a, size_t b, int c = 2) const { double s = 0; for (size_t i = a; i < b; ++i) s += c == 0 ? 2 * outL[i] * outL[i] : c == 1 ? 2 * outR[i] * outR[i] : outL[i] * outL[i] + outR[i] * outR[i]; return std::sqrt(s / (double) (2 * (b - a))); }
};

static void dsp()
{
	struct Case { const char* name; Set set; }; constexpr int len = 44100 * 3;
	const std::vector<Case> cs { { "LP4 con LFO, Spread e Drive", { { "lfocut", 1.5f }, { "rate", 2.3f }, { "phase", 90 }, { "spread", 12 }, { "drive", 9 }, { "res", .6f } } }, { "BP2 con inviluppo", { { "mode", 0 }, { "envcut", 3 }, { "envres", .4f }, { "cutoff", 300 }, { "level", -3 } } }, { "LP2 Tri, Dry/Wet", { { "mode", 1 }, { "shape", 1 }, { "lfocut", -2 }, { "drywet", .6f } } }, { "Moog Sync 1/8T, Env > Res", { { "mode", 3 }, { "sync", 1 }, { "div", 8 }, { "lfocut", 2 }, { "envres", .5f }, { "envcut", -1 } } } };
	for (const auto& c : cs) for (const int block : { 64, 777 }) {
		Rig r(44100, 1024, c.set); r.run(len, block); auto g = [&r](const char* i) { return (double) r.get(i); };
		// riferimento scritto a parte, con lo schema del device M4L: solo i due motori sono in comune (il rumore a -90 dB non c'e')
		ripples::Engine rp[2]; MoogEngine mg[2]; for (int k = 0; k < 2; ++k) { rp[k].prepare(44100); mg[k].prepare(44100); mg[k].set(MoogEngine::p_freq, g("cutoff")); mg[k].set(MoogEngine::p_res, g("res")); mg[k].m_fsm = g("cutoff"); mg[k].m_rsm = g("res"); }
		double env = 0, ph = 0, se = 0, ss = 0; const double dg = std::pow(10, g("drive") / 20), comp = std::pow(10, -g("drive") / 40), lev = std::pow(10, g("level") / 20), kn = std::log(g("cutoff") / 20) / std::log(1000.0); const int mode = (int) g("mode");
		for (int i = 0; i < len; ++i) {
			const double x[] { r.in(i, 0), r.in(i, 1) }, a = std::abs(x[0]) + std::abs(x[1]); env += (a - env) / (a > env ? g("attack") * 44.1 : g("release") * 44.1); if (g("sync") > .5) { ph = i / 44100.0 * 2 / (1.0 / 3); ph -= std::floor(ph); }
			for (int k = 0; k < 2; ++k) {
				double q = ph + k * g("phase") / 360; q -= std::floor(q); const double l = g("shape") > .5 ? 1 - 4 * std::abs(q - .5) : std::cos(6.283185307179586 * q), oct = l * g("lfocut") + env * g("envcut") + (k ? 1 : -1) * g("spread") / 24, v = env * g("envres") * 4.3; double w;
				if (mode == 3) { const double z[] { x[k] * dg, oct, v }; mg[k].tick(z, &w); } else { float o[3]; rp[k].tick((float) (x[k] * dg * 10), (float) ((kn - 1) * ripples::kFreqVolts + oct), (float) g("res"), (float) v, o[0], o[1], o[2]); w = o[mode]; }
				const double y = (w * comp * g("drywet") + x[k] * (1 - g("drywet"))) * lev, d = y - (k ? r.outR : r.outL)[(size_t) i]; se += d * d; ss += y * y;
			}
			ph += g("rate") / 44100; ph -= std::floor(ph);
		}
		const double db = 10 * std::log10(se / ss + 1e-30); check(db < -55 && ss > 1, juce::String(c.name) + ", blocchi da " + juce::String(block) + ": differenza " + juce::String(db, 1) + " dB (il rumore interno e' a circa -90)");
	}
	// la curva sullo schermo deve essere quella vera
	for (int mode = 0; mode < 4; ++mode) for (const auto& [cut, res] : { std::pair { 1000.f, .2f }, { 1000.f, .7f }, { 5000.f, .5f } }) {
		double worst = 0, at = 0; for (const double f : { 60.0, 250.0, 800.0, 1000.0, 1250.0, 3000.0, 6000.0 }) {
			Rig r(48000, 480, { { "mode", (float) mode }, { "cutoff", cut }, { "res", res } }); r.gen = [f](juce::int64 i, int) { return .002f * (float) std::sin(6.283185307179586 * f * (double) i / 48000); }; r.run(24000, 480);
			double re = 0, im = 0; for (int i = 14400; i < 24000; ++i) { const double a = 6.283185307179586 * f * i / 48000; re += r.outL[(size_t) i] * std::sin(a); im += r.outL[(size_t) i] * std::cos(a); }
			const double got = 20 * std::log10(std::hypot(re, im) / 4800 / .002), want = 20 * std::log10(cexfilter::response(mode, f, cut, res)); if (want > -45 && std::abs(got - want) > std::abs(worst)) { worst = got - want; at = f; }
		}
		check(std::abs(worst) < 1.5, juce::StringArray { "BP2", "LP2", "LP4", "Moog" }[mode] + " " + juce::String(cut, 0) + " Hz, Res " + juce::String(res, 1) + ": curva disegnata e misura, scarto massimo " + juce::String(worst, 2) + " dB a " + juce::String(at, 0) + " Hz");
	}
}

static void use()
{
	{ Rig r(48000, 480, { { "mode", 2 }, { "res", 1 }, { "cutoff", 500 } }); r.amp = 0; r.run(96000, 480); const double a = r.rms(72000, 96000); Rig q(48000, 480, { { "mode", 3 }, { "res", 1 }, { "cutoff", 500 } }); q.amp = 0; q.run(96000, 480); const double b = q.rms(72000, 96000); check(a > .02 && a < 2 && b > .02 && b < 2, "Res al massimo senza ingresso: oscilla da solo (LP4 " + juce::String(a, 2) + ", Moog " + juce::String(b, 2) + ")"); }
	for (const int mode : { 2, 3 }) {
		// la scritta SELF-OSCILLATION compare dove il filtro oscilla davvero
		float th = 0; while (cexfilter::loopGain(mode, th) < 4) th += .001f; double lv[2]; for (int k = 0; k < 2; ++k) { Rig r(48000, 480, { { "mode", (float) mode }, { "res", th + (k ? .03f : -.03f) }, { "cutoff", 500 } }); r.amp = 0; r.run(48000 * 3, 480); lv[k] = r.rms(120000, 144000); }
		check(lv[0] < 1e-3 && lv[1] > 5e-3, juce::String(mode == 3 ? "Moog" : "LP4") + ": oscilla da Res " + juce::String(th * 100, 1) + "% (livello sotto " + juce::String(lv[0], 5) + ", sopra " + juce::String(lv[1], 3) + ")");
	}
	{ Rig r(48000, 480, { { "sync", 1 }, { "div", 0 }, { "lfocut", 1 } }); r.ppq0 = 6; r.run(4800, 480); const float a = r.p.history(0).lfo[0], want = (float) std::cos(6.283185307 * (6 + 4800 / 48000.0 * 2) / 4); check(std::abs(a - want) < .02f, "Sync 1/1 partendo dal battito 6: LFO " + juce::String(a, 2) + ", atteso " + juce::String(want, 2)); r.h.play = false; r.run(9600, 480); const float b = r.p.history(0).lfo[0]; r.run(9600, 480); check(std::abs(b - r.p.history(0).lfo[0]) < 1e-4f, "a DAW ferma l'LFO con Sync resta fermo"); }
	{ Rig r(48000, 480, { { "shape", 2 }, { "rate", 5 }, { "lfocut", 2 } }); r.run(96000, 480); std::vector<float> v; for (int i = 190; i >= 0; --i) { const float x = r.p.history(i).lfo[0]; if (v.empty() || x != v.back()) v.push_back(x); } check(v.size() >= 9 && v.size() <= 11, "S&H a 5 Hz: " + juce::String((int) v.size()) + " valori in 1,9 secondi"); }
	{ Rig r(48000, 480, { { "spread", 24 } }); r.run(4800, 480); const float o = (r.p.cutoffNow(1) - r.p.cutoffNow(0)) * std::log2(1000.0f); check(std::abs(o - 2) < .01f, "Spread +24: due ottave fra L e R (" + juce::String(o, 2) + ")"); }
	for (const auto& [id, a, b] : { std::tuple { "mode", 2.f, 3.f }, { "mode", 3.f, 0.f }, { "cutoff", 300.f, 9000.f }, { "drive", 0.f, 24.f } }) {
		Rig r(48000, 480, { { "res", .2f } }); r.set(id, a); r.gen = [](juce::int64 i, int) { return .3f * (float) std::sin(6.283185307 * 100 * (double) i / 48000); }; r.run(24000, 480); r.set(id, b); r.run(24000, 480);
		float j = 0, k = 0; for (size_t i = 12000; i < 47999; ++i) { const float d = std::abs(r.outL[i + 1] - 2 * r.outL[i] + r.outL[i - 1]); if (i > 23900 && i < 26000) j = juce::jmax(j, d); else k = juce::jmax(k, d); } check(j < juce::jmax(.004f, 6 * k), juce::String("cambio di ") + id + " da " + juce::String(a, 0) + " a " + juce::String(b, 0) + " senza scatti (" + juce::String(j, 4) + " contro " + juce::String(k, 4) + ")");
	}
	{ Rig r(48000, 480, { { "drywet", 0 } }); r.run(48000, 480); double e = 0; for (int i = 0; i < 48000; ++i) e = juce::jmax(e, (double) std::abs(r.outL[(size_t) i] - r.in(i, 0))); check(e < 1e-6, "Dry/Wet a 0: esce il suono com'era"); }
	{ FilterProcessor p; auto l = p.getBusesLayout(); l.inputBuses.getReference(0) = juce::AudioChannelSet::mono(); check(p.setBusesLayout(l), "ingresso mono accettato"); p.prepareToPlay(48000, 256); juce::AudioBuffer<float> b(2, 256); juce::MidiBuffer m; float e = 0; for (int k = 0; k < 20; ++k) { for (int i = 0; i < 256; ++i) { b.setSample(0, i, .3f * std::sin((float) (k * 256 + i) * .05f)); b.setSample(1, i, 5); } p.processBlock(b, m); for (int i = 0; i < 256; ++i) e = juce::jmax(e, std::abs(b.getSample(1, i))); } check(e > .1f && e < 1, "ingresso mono: esce da due canali"); }
	{
		Rig r(48000, 480); r.set("cutoff", 777); r.set("mode", 3); r.set("div", 9); r.set("envres", -.4f); r.p.snapshots.store(3); r.set("cutoff", 100); r.set("mode", 0); r.set("div", 1); r.p.snapshots.recall(3); check(std::abs(r.get("cutoff") - 777) < .5f && r.get("mode") > 2.5f && r.get("div") > 8.5f, "snapshot 4: valori ripresi");
		juce::MemoryBlock m; r.p.getStateInformation(m); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(std::abs(z.get("cutoff") - 777) < .5f && std::abs(z.get("envres") + .4f) < 1e-4f && z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0), "stato e snapshot in un'altra istanza"); z.p.setStateInformation("spazzatura", 10); check(std::abs(z.get("cutoff") - 777) < .5f, "stato illeggibile ignorato");
		for (const auto& [id, t, v] : { std::tuple { "cutoff", "2.5 kHz", 2500.f }, { "cutoff", "440", 440.f }, { "release", "1.2 s", 1200.f }, { "envcut", "-2.5 oct", -2.5f }, { "res", "35%", .35f } }) { auto* q = r.p.apvts.getParameter(id); check(std::abs(q->convertFrom0to1(q->getValueForText(t)) / v - 1) < .01f, juce::String("valore scritto a mano: ") + t); }
	}
}

static void stress()
{
	juce::Random q(7);
	for (const double sr : { 44100.0, 48000.0, 96000.0, 192000.0 }) {
		Rig r(sr, 512); float pk = 0; bool nan = false; const int per = (int) (sr * .25); double cpu = 0;
		for (int i = 0; i < 60; ++i) {
			for (auto* p : r.p.getParameters()) if (auto* w = dynamic_cast<juce::RangedAudioParameter*>(p); w->getParameterID() != "level") p->setValueNotifyingHost(q.nextInt(4) == 0 ? (float) q.nextInt(2) : q.nextFloat());
			r.h.play = q.nextInt(5) > 0; r.outL.clear(); r.outR.clear(); const auto t = juce::Time::getHighResolutionTicks(); r.run(per, 1 + q.nextInt(512)); cpu = juce::jmax(cpu, juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) / .25);
			for (const auto* v : { &r.outL, &r.outR }) for (float x : *v) { if (! std::isfinite(x)) nan = true; else pk = juce::jmax(pk, std::abs(x)); }
		}
		check(! nan && pk < 20, juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + ", CPU al massimo " + juce::String(cpu * 100, 1) + "% di un core" + (nan ? "  NaN!" : ""));
	}
	for (const auto& [name, set] : { std::pair<const char*, Set> { "partenza", {} }, { "Moog con LFO e inviluppo", { { "mode", 3 }, { "lfocut", 2 }, { "envcut", 2 } } }, { "LP4 con LFO e inviluppo", { { "lfocut", 2 }, { "envcut", 2 } } } })
		for (const int block : { 64, 512 }) { Rig r(48000, block, set); r.run(48000, block); const auto t = juce::Time::getHighResolutionTicks(); r.run(192000, block); const double c = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) / 4 * 100; check(c < 15, juce::String(name) + ", 48 kHz, blocchi da " + juce::String(block) + ": CPU " + juce::String(c, 1) + "% di un core"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 480, { { "res", .55f }, { "drive", 6 }, { "rate", .32f }, { "phase", 90 }, { "lfocut", .8f }, { "attack", 4 }, { "release", 169 }, { "envcut", 1.6f } }); r.gen = [&r](juce::int64 i, int c) { juce::uint32 z = (juce::uint32) i * 2654435761u + (juce::uint32) c; z ^= z >> 15; z *= 2246822519u; z ^= z >> 13; const double t = std::fmod((double) i / 48000, .25); return (float) (.25 * std::exp(-t * 14) * ((double) z / 2147483648.0 - 1)) + [&] { const double q = (double) i / 48000, k = std::floor(q / .5), u = q - k * .5, f = 55 * std::pow(2.0, std::fmod(k * 5, 12) / 12); double s = 0; for (int j = 1; j < 30; ++j) s += std::sin(6.283185307 * f * j * u) / j; return (float) (.35 * std::exp(-u * 3) * s); }(); };
	for (int i : { 0, 1, 3, 4, 2 }) r.p.snapshots.store(i); r.run(48000 * 4, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor());
	check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true);
	auto shot = [&](const char* n) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, 1); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(1.1); shot("fl_lp4.png");
	double ms = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 36, 54, 640, 372 }, false, 1.0f); ms += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(ms < 25, "disegno dello schermo: " + juce::String(ms, 1) + " ms (in software)");
	auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(src, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };

	auto drag = [&](juce::Point<float> a, juce::Point<float> b, int mods = kLeft) { auto* c = e->getComponentAt(a); if (c == nullptr) return; const auto s = c->getLocalPoint(e.get(), a), d = c->getLocalPoint(e.get(), b); c->mouseDown(ev(c, s, s, mods)); if (a != b) c->mouseDrag(ev(c, d, s, mods)); c->mouseUp(ev(c, d, s, mods)); };
	struct K { const char* id; float x, y; }; auto knob = [&](const K& k) { auto* p = r.p.apvts.getParameter(k.id); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag({ k.x, k.y }, { k.x, k.y - 72 }); const float b = p->getValue(); check(std::abs(b - a - .4f) < .06f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); };
	for (const auto& k : { K { "cutoff", 836, 262 }, { "res", 1034, 192 }, { "drive", 1034, 320 }, { "spread", 1118, 256 }, { "rate", 104, 588 }, { "phase", 226, 588 }, { "lfocut", 348, 588 }, { "attack", 514, 578 }, { "release", 616, 578 }, { "envcut", 718, 578 }, { "envres", 820, 578 }, { "drywet", 972, 592 }, { "level", 1092, 592 } }) knob(k);
	struct B { const char* id; float x, y, v; }; for (const auto& b : { B { "mode", 741, 101, 0 }, { "mode", 803, 101, 1 }, { "mode", 865, 101, 2 }, { "mode", 927, 101, 3 }, { "shape", 134, 488, 1 }, { "shape", 190, 488, 2 }, { "shape", 78, 488, 0 }, { "sync", 256, 488, 1 } }) { drag({ b.x, b.y }, { b.x, b.y }); check(std::abs(r.get(b.id) - b.v) < .1f, juce::String("tasto ") + b.id + " = " + juce::String(b.v, 0)); }
	r.live(.1); knob({ "div", 104, 588 }); drag({ 256, 488 }, { 256, 488 }); check(r.get("sync") < .5f, "Sync si spegne ripremendolo");
	drag({ 300, 200 }, { 48 + 42 + 280, 70 + 14 + 302 * .32f }); check(std::abs(r.p.apvts.getParameter("cutoff")->getValue() - .5f) < .01f && std::abs(r.get("res") - .6f) < .01f, "trascinare sullo schermo: Cutoff " + juce::String(r.get("cutoff"), 0) + " Hz, Res " + juce::String(r.get("res"), 2));
	drag({ 914 + 164, 488 }, { 914 + 164, 488 }); check(r.p.snapshots.isFull(5), "clic su uno snapshot vuoto memorizza"); drag({ 914 + 164, 488 }, { 914 + 164, 488 }, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota"); drag({ 928, 488 }, { 928, 488 }); check(std::abs(r.get("res") - .55f) < .001f && r.p.snapshots.current() == 0, "clic su uno snapshot pieno richiama");
	auto scene = [&](const char* n, const Set& s, double t) { for (auto& [k, v] : s) r.set(k, v); r.live(t); shot(n); };
	scene("fl_moog.png", { { "mode", 3 }, { "cutoff", 448 }, { "res", .9f }, { "drive", 15 }, { "sync", 1 }, { "lfocut", 1 }, { "spread", 12 } }, 3); scene("fl_bp2.png", { { "mode", 0 }, { "cutoff", 1000 }, { "res", .7f }, { "drive", 0 }, { "lfocut", 0 }, { "envcut", 0 } }, 1);
	e->setSize(1800, 1080); shot("fl_big.png"); e->setSize(720, 432); shot("fl_small.png");
}

int main(int c, char** a)
{
	if (c < 3) return 2; juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]);
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else if (part == "ui") ui(juce::File(juce::String(a[2])));
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
