// Prove di Cex ModalFx senza DAW. Uso: modalfx_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro il risonatore (gia' confrontato con Max)
//   modes  frequenza e durata disegnate contro quelle misurate, modi e guide
//   use    note MIDI, Glide, LFO, inviluppo, Mode, materiali, WAV, snapshot, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/modalfx/Processor.h"
#include "../plugins/modalfx/Editor.h"
#include <cstdio>
#include <thread>
static int bad = 0; static constexpr int kLeft = juce::ModifierKeys::leftButtonModifier; static constexpr double kTau = 6.283185307179586;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
static juce::String num(double v, int d) { return d == 0 ? juce::String(juce::roundToInt(v)) : juce::String(v, d); }
struct Head : juce::AudioPlayHead {
	double ppq = 0, bpm = 120; bool play = true;
	juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(play); return i; }
};
using Set = std::vector<std::pair<const char*, float>>;
static float noise(juce::int64 i, int c = 0) { juce::uint32 z = (juce::uint32) i * 2654435761u + (juce::uint32) c * 77777u; z ^= z >> 15; z *= 2246822519u; z ^= z >> 13; z *= 3266489917u; z ^= z >> 16; return (float) ((double) z / 2147483648.0 - 1); }
// colpi di rumore: durata, distanza, volume
static std::function<float(juce::int64, int)> hits(double sr, double len, double every, float amp) { return [=](juce::int64 i, int c) { const double t = std::fmod((double) i / sr, every); return t < len ? amp * noise(i, c) * (float) (1 - t / len) : 0.0f; }; }
struct Rig {
	ModalFxProcessor p; Head h; double sr; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR; std::function<float(juce::int64, int)> gen;
	Rig(double s, int block, const Set& v = {}) : sr(s)
	{
		for (auto& [k, x] : v) set(k, x); gen = hits(s, .02, .5, .4f); p.setRateAndBufferSizeDetails(s, block); p.setPlayHead(&h); p.prepareToPlay(s, block);
	}
	void set(const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
	void on(int k) { m.addEvent(juce::MidiMessage::noteOn(1, k, .8f), 0); } void off(int k) { m.addEvent(juce::MidiMessage::noteOff(1, k), 0); }
	void run(int samples, int block)
	{
		juce::AudioBuffer<float> b(2, block);
		for (int d = 0; d < samples;) {
			const int k = juce::jmin(block, samples - d); b.setSize(2, k, false, false, true); for (int c = 0; c < 2; ++c) for (int i = 0; i < k; ++i) b.setSample(c, i, gen(n + i, c));
			h.ppq = (double) n / sr * h.bpm / 60; p.processBlock(b, m); for (int i = 0; i < k; ++i) { outL.push_back(b.getSample(0, i)); outR.push_back(b.getSample(1, i)); } n += k; d += k;
		}
	}
	void live(double seconds) { const int k = (int) (sr * .01); for (int i = 0; i < (int) (seconds * 100); ++i) { run(k, k); juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } }
	double rms(double a, double b) const { double s = 0; const auto i0 = (size_t) (a * sr), i1 = juce::jmin(outL.size(), (size_t) (b * sr)); for (size_t i = i0; i < i1; ++i) s += outL[i] * outL[i] + outR[i] * outR[i]; return std::sqrt(s / (double) (2 * (i1 - i0))); }
};
// ampiezza e fase a una frequenza, finestra di Hann
static std::complex<double> tone(const std::vector<float>& y, double sr, double t, double len, double f) { std::complex<double> z; const auto a = (size_t) (t * sr), n = (size_t) (len * sr); for (size_t i = 0; i < n && a + i < y.size(); ++i) z += (double) y[a + i] * (.5 - .5 * std::cos(kTau * (double) i / (double) n)) * std::polar(1.0, -kTau * f * (double) (a + i) / sr); return z * (4.0 / (double) n); }
static double loudest(const std::vector<float>& y, double sr, double t, double len, double lo, double hi) { double best = 0, at = 0; const double st = .3 / len; for (double f = lo; f < hi; f += st) if (const double v = std::abs(tone(y, sr, t, len, f)); v > best) { best = v; at = f; } return at; }

static void dsp()
{
	struct Case { const char* name; Set set; }; constexpr int len = 44100 * 3;
	const std::vector<Case> cs { { "Morph, partenza", {} }, { "Morph, Both con Blend, Input, Width e Level", { { "mode", 0 }, { "blend", .7f }, { "input", 6 }, { "width", 1 }, { "level", -5 }, { "drywet", .9f }, { "geometry", .2f }, { "freq", 55 }, { "fine", 20 }, { "position", .8f } } }, { "Morph, Bowed", { { "mode", 2 }, { "freq", 43 }, { "drywet", 1 } } }, { "Plate, Both", { { "material", 2 }, { "inharm", -.6f }, { "mode", 0 }, { "damping", .75f }, { "drywet", 1 } } } };
	for (const auto& c : cs) for (const int block : { 64, 777 }) {
		Rig r(44100, 1024, c.set); r.run(len, block); auto g = [&r](const char* i) { return (double) r.get(i); };
		// riferimento scritto a parte: solo il risonatore e' in comune
		modal::Tuning t; t.hz = 440 * std::pow(2, (g("freq") + g("fine") / 100 - 69) / 12); t.geometry = g("geometry"); t.bright = g("bright"); t.damping = t.baseDamping = g("damping"); t.inharm = g("inharm"); t.material = (int) g("material"); const auto b = modal::tune(t, 44100);
		modal::Resonator m; m.prepare(44100); m.set(b); m.positionNow = g("position"); const int mode = (int) g("mode"); const double co = .5 * std::cos(g("blend") * kTau / 2), gr = mode == 2 ? 0 : mode == 1 ? .5 : .5 + co, gw = mode == 1 ? 0 : mode == 2 ? .5 : .5 - co, gi = std::pow(10, g("input") / 20) / 2, lv = std::pow(10, g("level") / 20), mx = g("drywet"); double se = 0, ss = 0;
		for (int j = 0; j + 64 <= len; j += 64) {
			double in[64], ce[64] {}, si[64] {}, gu[64] {}; for (int k = 0; k < 64; ++k) in[k] = ((double) r.gen(j + k, 0) + r.gen(j + k, 1)) * gi; m.begin(g("position")); m.modes(in, ce, si, 64); m.guides(in, gu, 64);
			for (int k = 0; k < 64; ++k) for (int q = 0; q < 2; ++q) { const double w = m.limit(ce[k] * gr + gu[k] * gw + (q ? -1 : 1) * si[k] * gr * g("width")) * b.makeup, y = (r.gen(j + k, q) * (1 - mx) + w * mx) * lv, e = y - (q ? r.outR : r.outL)[(size_t) (j + k)]; se += e * e; ss += y * y; }
		}
		const double db = 10 * std::log10(se / ss + 1e-30); check(db < -110 && ss > 1, juce::String(c.name) + ", blocchi da " + juce::String(block) + ": differenza " + num(db, 0) + " dB");
	}
}

static void modes()
{
	struct Case { const char* name; double sr; Set set; std::vector<int> which; };
	const std::vector<Case> cs { { "Morph C1", 48000, { { "freq", 36 } }, { 0, 4, 12 } }, { "Morph C1 a 96 kHz", 96000, { { "freq", 36 } }, { 0, 4, 12 } }, { "Morph C1 a 192 kHz", 192000, { { "freq", 36 } }, { 0, 4 } }, { "Morph G3, Geometry 0.8", 44100, { { "freq", 67 }, { "geometry", .8f } }, { 0, 2, 5 } }, { "Bar C3, Inharm +0.5", 48000, { { "freq", 60 }, { "material", 1 }, { "inharm", .5f } }, { 0, 1, 3 } }, { "Bell C3 a 96 kHz", 96000, { { "freq", 60 }, { "material", 4 } }, { 0, 1, 4 } }, { "Tube C2, Damping 0.8", 48000, { { "freq", 48 }, { "material", 5 }, { "damping", .8f } }, { 0, 1, 2 } },
		{ "Bowed C2", 48000, { { "freq", 48 }, { "mode", 2 } }, { 0, 3 } }, { "Bowed G1 a 96 kHz", 96000, { { "freq", 43 }, { "mode", 2 } }, { 0, 2 } }, { "Bowed Membrane C3", 44100, { { "freq", 60 }, { "mode", 2 }, { "material", 3 } }, { 0, 1 } } };
	std::vector<juce::String> out(cs.size()); std::vector<char> good(cs.size(), 1); std::vector<std::thread> th;
	for (size_t n = 0; n < cs.size(); ++n) th.emplace_back([&, n] {
		const auto& c = cs[n]; cexmodal::Settings s; s.mix = 1; s.width = 0; s.position = 0; for (const auto& [k, v] : c.set) { const juce::String i(k); if (i == "material") s.material = (int) v; else if (i == "mode") s.mode = (int) v; else (i == "freq" ? s.freq : i == "geometry" ? s.geometry : i == "inharm" ? s.inharm : s.damping) = v; }
		cexmodal::Engine e; e.prepare(c.sr); e.set(s); const int len = (int) (c.sr * 6); std::vector<float> y((size_t) len); y[0] = .02f; { std::vector<float> z = y; for (int i = 0; i < len; i += 480) e.process(y.data() + i, z.data() + i, 480, {}); }
		const int F = modal::factorFor(c.sr); const double base = c.sr / F; modal::Tuning t; t.hz = cexmodal::hzOf(s.freq); t.geometry = s.geometry; t.damping = t.baseDamping = s.damping; t.inharm = s.inharm; t.material = s.material; const auto b = modal::tune(t, base);
		for (const int i : c.which) {
			const auto k = (size_t) i; double hz = b.f[k] * base, want = s.mode == cexmodal::Bowed ? modal::guideTime(b.f[k], base, F, &hz) : modal::ringTime(b.f[k], b.q[k], base, F); const double w = juce::jlimit(.06, .4, want / 6), t0 = .05, t1 = t0 + juce::jmin(want * .6, 5.4 - w);
			const auto a = tone(y, c.sr, t0, w, hz), z = tone(y, c.sr, t1, w, hz), q = tone(y, c.sr, t0 + .01, w, hz); const double got = -60 * (t1 - t0) / (20 * std::log10(std::abs(z) / std::abs(a))), off = std::arg(q / a) / kTau / .01;
			if (std::abs(got / want - 1) > .15 || std::abs(off / hz) > .006) good[n] = 0; out[n] << "  " << num(hz, 0) << " Hz (" << (off >= 0 ? "+" : "") << num(off, 2) << ") " << num(want, 2) << "/" << num(got, 2) << " s";
		}
	});
	for (auto& t : th) t.join(); for (size_t n = 0; n < cs.size(); ++n) check(good[n] != 0, juce::String(cs[n].name) + ", durata disegnata/misurata:" + out[n]);
}

static void use(const juce::File& dir)
{
	const Set solo { { "drywet", 1 }, { "width", 0 }, { "position", 0 }, { "geometry", .27f } };
	auto rig = [&](const Set& v) { Set a = solo; a.insert(a.end(), v.begin(), v.end()); return std::make_unique<Rig>(48000, 480, a); };
	auto pitch = [](Rig& r, double lo = 40, double hi = 600) { const double t = (double) r.outL.size() / r.sr; return loudest(r.outL, r.sr, t - .4, .4, lo, hi); }; auto hz = [](double n) { return 440 * std::pow(2, (n - 69) / 12); }; auto near = [](double a, double b) { return std::abs(a / b - 1) < .012; };
	{
		auto r = rig({ { "midi", 1 }, { "glide", 0 }, { "bright", 0 } }); r->run(48000, 480); check(near(pitch(*r), hz(36)), "MIDI acceso senza note: suona Freq (" + num(pitch(*r), 1) + " Hz)"); r->on(60); r->run(48000, 480); check(near(pitch(*r), hz(60)), "nota C3: " + num(pitch(*r), 1) + " Hz"); r->on(55); r->run(48000, 480); check(near(pitch(*r), hz(55)), "seconda nota: vale l'ultima"); r->off(55); r->run(48000, 480); check(near(pitch(*r), hz(60)), "rilasciata: torna quella ancora tenuta"); r->off(60); r->run(48000, 480); check(near(pitch(*r), hz(60)), "tutte rilasciate: l'altezza resta");
		r->set("transp", -12); r->set("fine", 50); r->run(48000, 480); check(near(pitch(*r), hz(48.5)), "Transp -12 e Fine +50: " + num(pitch(*r), 1) + " Hz"); r->set("midi", 0); r->set("fine", 0); r->run(48000, 480); check(near(pitch(*r), hz(36)), "MIDI spento: torna Freq"); r->on(70); r->run(48000, 480); check(near(pitch(*r), hz(36)), "MIDI spento: le note non contano");
	}
	{ Rig r(48000, 480, { { "midi", 1 }, { "glide", 400 } }); r.on(48); r.run(48000, 480); r.on(60); r.run(9600, 480); const double a = r.p.live(ModalFxProcessor::pitch); r.run(12000, 480); const double b = r.p.live(ModalFxProcessor::pitch); check(std::abs(a - 54) < .3 && std::abs(b - 60) < 1e-3, "Glide 400 ms: a meta' strada " + num(a, 2) + ", poi " + num(b, 2)); }
	{ Rig r(48000, 480, { { "position", .5f }, { "lfoamt", .6f }, { "rate", 1 } }); float lo = 1, hi = 0; r.run(48000, 480); for (int i = 0; i < 100; ++i) { r.run(480, 480); lo = juce::jmin(lo, r.p.live(ModalFxProcessor::position)); hi = juce::jmax(hi, r.p.live(ModalFxProcessor::position)); } check(lo < .3f && lo > .19f && hi > .7f && hi < .81f, "LFO su Position: da " + num(lo, 2) + " a " + num(hi, 2)); }
	{
		float at[2]; for (int k = 0; k < 2; ++k) { Rig r(48000, 480, { { "position", .5f }, { "lfoamt", 1 }, { "sync", 1 }, { "division", 2 } }); r.n = k ? 48000 * 7 : 0; r.run(48000 * 2 + 6000, 480); at[k] = r.p.live(ModalFxProcessor::position); } check(std::abs(at[0] - at[1]) < .01f, "Sync: stessa fase nello stesso punto del brano (" + num(at[0], 3) + ", " + num(at[1], 3) + ")");
		Rig r(48000, 480, { { "position", .5f }, { "lfoamt", 1 }, { "sync", 1 }, { "division", 3 } }); r.run(48000, 480); r.h.play = false; r.run(48000, 480); const float a = r.p.live(ModalFxProcessor::position); r.run(5000, 480); check(std::abs(a - r.p.live(ModalFxProcessor::position)) < 1e-4f, "Sync a trasporto fermo: LFO fermo");
	}
	{ auto tail = [&](float amount) { auto r = rig({ { "envdamp", amount }, { "damping", .5f } }); r->gen = [](juce::int64 i, int c) { return i < 24000 ? .4f * noise(i, c) : 0.0f; }; r->run(48000, 480); return r->p.live(ModalFxProcessor::damping); }; auto peak = [&](float amount) { auto r = rig({ { "envdamp", amount }, { "damping", .5f } }); r->gen = [](juce::int64 i, int c) { return .4f * noise(i, c); }; r->run(24000, 480); return r->p.live(ModalFxProcessor::damping); }; check(peak(.4f) > .85f && peak(-.4f) < .15f && std::abs(tail(.4f) - .5f) < .1f, "Env > Damp: Damping da 0.50 a " + num(peak(.4f), 2) + " o " + num(peak(-.4f), 2) + " mentre si suona, poi torna"); }
	{ auto r = rig({ { "mode", 2 } }); r->run(48000, 480); double e = 0; r->set("width", 1); r->run(48000, 480); for (size_t i = 48000; i < 96000; ++i) e = juce::jmax(e, (double) std::abs(r->outL[i] - r->outR[i])); check(e < 1e-6, "Bowed: mono, Width non agisce"); auto q = rig({ { "width", 1 }, { "position", .3f } }); q->run(48000, 480); e = 0; for (size_t i = 0; i < 48000; ++i) e = juce::jmax(e, (double) std::abs(q->outL[i] - q->outR[i])); check(e > .01, "Modal con Width 100%: stereo"); }
	{ auto r = rig({ { "mode", 1 }, { "blend", 1 } }); auto q = rig({ { "mode", 1 }, { "blend", 0 } }); r->run(48000, 480); q->run(48000, 480); check(r->rms(0, 1) > .001 && r->outL == q->outL, "Modal: Blend non cambia niente"); }
	{
		juce::String t; double lo = 1e9, hi = -1e9; for (int m = 0; m < 6; ++m) for (const float d : { .45f, .75f }) { Rig r(48000, 480, { { "drywet", 1 }, { "material", (float) m }, { "freq", 48 }, { "damping", d } }); r.run(96000, 480); const double v = 20 * std::log10(r.rms(1, 2)); if (d > .5f) { lo = juce::jmin(lo, v); hi = juce::jmax(hi, v); t << " " << num(v, 1); } } check(hi - lo < 8, "volume dei sei materiali vicino (dB):" + t);
	}
	{ auto r = rig({ { "damping", .9f }, { "freq", 60 } }); r->run(48000, 480); r->set("mode", 2); r->run(24000, 480); r->gen = [](juce::int64, int) { return 0.0f; }; r->set("mode", 1); r->run(24000, 480); check(r->rms(1.9, 2) < 1e-4, "tornando a Modal non torna la vecchia coda (" + num(r->rms(1.9, 2), 6) + ")"); }
	// un cambio non deve fare uno scatto piu' forte del suono che c'e'
	for (const auto& [id, a, b] : { std::tuple { "material", 0.f, 1.f }, { "material", 4.f, 0.f }, { "mode", 1.f, 2.f }, { "mode", 2.f, 1.f }, { "freq", 40.f, 64.f }, { "geometry", 0.f, 1.f }, { "damping", .2f, 1.f }, { "position", 0.f, .5f }, { "blend", 0.f, 1.f }, { "width", 0.f, 1.f }, { "level", -24.f, 6.f }, { "drywet", 0.f, 1.f } }) {
		Rig r(48000, 480, { { "drywet", 1 }, { "bright", .1f } }); if (juce::String(id) == "blend") r.set("mode", 0); r.set(id, a); r.gen = [](juce::int64 i, int) { return .05f * (float) std::sin(kTau * 100 * (double) i / 48000); }; r.run(96000, 480); r.set(id, b); r.run(48000, 480);
		double j = 0, k = 1e-4; for (size_t i = 48000; i < 143990; ++i) { const double d = std::abs((double) r.outL[i + 1] - 2 * r.outL[i] + r.outL[i - 1]); if (i > 95900 && i < 99000) j = juce::jmax(j, d); else k = juce::jmax(k, d); } check(j < .02 + 4 * k, juce::String("cambio di ") + id + " da " + juce::String(a, 1) + " a " + juce::String(b, 1) + " senza scatti (" + juce::String(j, 5) + " contro " + juce::String(k, 5) + ")");
	}
	{ Rig r(48000, 480, { { "drywet", 0 } }); r.run(48000, 480); double e = 0; for (int i = 0; i < 48000; ++i) e = juce::jmax(e, (double) std::abs(r.outR[(size_t) i] - r.gen(i, 1))); check(e < 1e-6, "Dry/Wet a 0: esce il suono com'era"); }
	{ ModalFxProcessor p; auto l = p.getBusesLayout(); l.inputBuses.getReference(0) = juce::AudioChannelSet::mono(); check(p.setBusesLayout(l), "ingresso mono accettato"); p.prepareToPlay(48000, 256); juce::AudioBuffer<float> b(2, 256); juce::MidiBuffer m; float e = 0; for (int k = 0; k < 40; ++k) { for (int i = 0; i < 256; ++i) { b.setSample(0, i, .2f * noise(k * 256 + i)); b.setSample(1, i, 5); } p.processBlock(b, m); e = juce::jmax(e, b.getMagnitude(1, 0, 256)); } check(e > .05f && e < 1.5f, "ingresso mono: esce da due canali"); }
	// Custom: un suono con sei parziali noti
	auto write = [&](const char* name, double sr, int len, auto&& f) { const auto file = dir.getChildFile(name); file.deleteFile(); juce::AudioBuffer<float> b(1, len); for (int i = 0; i < len; ++i) b.setSample(0, i, (float) f(i / sr)); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> o(w.createWriterFor(new juce::FileOutputStream(file), sr, 1, 24, {}, 0)); o->writeFromAudioSampleBuffer(b, 0, len); return file; };
	const double part[] { 1, 1.53, 2.31, 3.17, 4.6, 6.9 }; const auto good = write("sei parziali.wav", 44100, 60000, [&](double t) { double s = 0; for (int i = 0; i < 6; ++i) s += std::sin(kTau * 200 * part[i] * t) * std::exp(-t * 2) / (i + 1.5); return t < .1 ? 0 : s * .3; }), mute = write("muto.wav", 44100, 20000, [](double) { return 0; }), tiny = write("corto.wav", 44100, 500, [](double) { return .5; });
	{
		Rig r(48000, 480, { { "drywet", 1 }, { "freq", 48 }, { "position", 0 }, { "width", 0 }, { "material", 6 } }); check(r.p.loadSound(mute) == "No sound" && r.p.loadSound(tiny) == "Too short" && r.p.loadSound(dir.getChildFile("manca.wav")) == "Cannot read" && r.p.customModes().empty(), "file muto, troppo corto o assente: lo dice, e non cambia niente");
		check(r.p.loadSound(good).isEmpty(), "WAV caricato: " + r.p.customName()); const auto t = r.p.customModes(); bool ok = t.size() == 6; juce::String s; for (size_t i = 0; i < t.size(); ++i) { s << " " << num(t[i].first, 3); if (i < 6 && std::abs(t[i].first / part[i] - 1) > .003) ok = false; } check(ok, "rapporti trovati:" + s); r.run(96000, 480); const double f = hz(48); check(near(loudest(r.outL, 48000, 1.55, .4, f * 1.4, f * 1.7), f * 1.53), "il secondo modo suona a " + num(loudest(r.outL, 48000, 1.55, .4, f * 1.4, f * 1.7), 1) + " Hz");
		juce::MemoryBlock m; r.p.getStateInformation(m); Rig z(48000, 480); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(z.p.customModes().size() == 6 && z.p.customName() == "sei parziali" && std::abs(z.p.customModes()[4].first - t[4].first) < 1e-6, "i modi trovati restano salvati, senza il file"); juce::MemoryBlock m2; z.p.getStateInformation(m2); check(m == m2, "stato riletto identico");
	}
	{
		Rig r(48000, 480); r.set("material", 3); r.set("freq", 61); r.set("glide", 333); r.p.snapshots.store(3); r.set("material", 0); r.set("freq", 40); r.set("glide", 5); r.p.snapshots.recall(3); check(r.get("material") == 3 && r.get("freq") == 61 && std::abs(r.get("glide") - 333) < .1f, "snapshot 4: valori ripresi"); juce::MemoryBlock m; r.p.getStateInformation(m); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(z.get("freq") == 61 && z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0), "stato e snapshot in un'altra istanza"); z.p.setStateInformation("spazzatura", 10); check(z.get("freq") == 61, "stato illeggibile ignorato");
		for (const auto& [id, t, v] : { std::tuple { "freq", "C3", 60.f }, { "freq", "A#1", 46.f }, { "freq", "50", 50.f }, { "glide", "0.5 s", 500.f }, { "rate", "2.5 Hz", 2.5f }, { "transp", "-7 st", -7.f }, { "inharm", "-50%", -.5f } }) { auto* q = r.p.apvts.getParameter(id); check(std::abs(q->convertFrom0to1(q->getValueForText(t)) / v - 1) < .01f, juce::String("valore scritto a mano: ") + t); }
		const double a = r.p.getTailLengthSeconds(); r.set("damping", 1); check(a > .1 && r.p.getTailLengthSeconds() > a, "durata della coda per la DAW: " + num(a, 1) + " s, " + num(r.p.getTailLengthSeconds(), 1) + " con Damping 100%");
	}
}

static void stress()
{
	const double rates[] { 44100, 48000, 96000, 192000 }; juce::String out[4]; bool good[4]; std::vector<std::thread> th;
	for (int z = 0; z < 4; ++z) th.emplace_back([&, z] {
		const double sr = rates[z]; juce::Random q(7 + z); cexmodal::Engine e; e.prepare(sr); float pk = 0; bool nan = false; juce::int64 n = 0; std::vector<float> l(4096), r(4096); double ppq = 0;
		for (int i = 0; i < 160; ++i) {
			auto u = [&] { return q.nextInt(4) == 0 ? (double) q.nextInt(2) : q.nextDouble(); }; cexmodal::Settings s; s.geometry = u(); s.bright = u(); s.damping = u(); s.position = u(); s.freq = 24 + 72 * u(); s.fine = u() * 100 - 50; s.blend = u(); s.width = u(); s.rate = .02 + 9.98 * u(); s.lfoAmt = u(); s.input = u() * 36 - 24; s.envDamp = u() * 2 - 1; s.mix = u(); s.transp = u() * 48 - 24; s.glide = u() * 300; s.inharm = u() * 2 - 1; s.mode = q.nextInt(3); s.material = q.nextInt(7); s.sync = q.nextBool(); s.division = q.nextInt(13); s.midi = q.nextBool(); e.set(s);
			if (q.nextInt(5) == 0) { modal::Table t; for (int k = q.nextInt(33); k > 0; --k) t.push_back({ .25 + 60 * u(), .003 + .997 * u() }); e.setCustom(t); }
			for (int k = (int) (sr * .1); k > 0;) { const int m = juce::jmin(k, 1 + q.nextInt(700)); if (q.nextInt(4) == 0) q.nextBool() ? e.noteOn(q.nextInt(128)) : e.noteOff(q.nextInt(128)); for (int j = 0; j < m; ++j, ++n) { l[(size_t) j] = .5f * noise(n, 0); r[(size_t) j] = .5f * noise(n, 1); } e.process(l.data(), r.data(), m, { 120, ppq, q.nextInt(5) > 0 }); ppq += m / sr * 2; k -= m; for (int j = 0; j < m; ++j) { if (! std::isfinite(l[(size_t) j] + r[(size_t) j])) nan = true; pk = juce::jmax(pk, std::abs(l[(size_t) j]), std::abs(r[(size_t) j])); } }
		}
		good[z] = ! nan && pk < 200; out[z] = juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + (nan ? "  NaN!" : "");
	});
	for (auto& t : th) t.join(); for (int z = 0; z < 4; ++z) check(good[z], out[z]);
	for (const double sr : { 48000.0, 192000.0 }) for (const auto& [name, set] : { std::pair<const char*, Set> { "Modal C1, 64 modi", {} }, { "Both con LFO, Env > Damp e Bar", { { "mode", 0 }, { "lfoamt", .5f }, { "envdamp", .4f }, { "material", 1 } } }, { "Both Morph con LFO e Env > Damp", { { "mode", 0 }, { "lfoamt", .5f }, { "envdamp", .4f } } } })
		for (const int block : { 64, 512 }) { Rig r(sr, block, set); r.run((int) sr / 2, block); r.outL.reserve((size_t) sr * 3); r.outR.reserve((size_t) sr * 3); const auto t = juce::Time::getHighResolutionTicks(); r.run((int) sr * 2, block); const double c = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) / 2 * 100; check(c < (sr > 1e5 ? 45 : 12), juce::String(name) + ", " + juce::String(sr / 1000, 0) + " kHz, blocchi da " + juce::String(block) + ": CPU " + juce::String(c, 1) + "% di un core"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 480, { { "mode", 0 }, { "lfoamt", .35f }, { "envdamp", .2f }, { "drywet", .6f }, { "freq", 36 } }); r.gen = [](juce::int64 i, int c) { const double t = std::fmod((double) i / 48000, .5); const int k = (int) (i / 24000) % 4; return (float) ((k == 3 ? .25 : .45) * noise(i, c) * std::exp(-t * 90)); };
	for (int i : { 0, 1, 3, 2 }) r.p.snapshots.store(i); r.run(48000 * 2, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor()); auto* target = dynamic_cast<juce::FileDragAndDropTarget*>(e.get());
	check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true);
	auto shot = [&](const char* n) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, 1); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(2.6); shot("mf_morph.png");
	double ms = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 36, 54, 640, 372 }, false, 1.0f); ms += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(ms < 25, "disegno dello schermo: " + juce::String(ms, 1) + " ms (in software)");
	auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(src, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };
	auto drag = [&](juce::Point<float> a, juce::Point<float> b, int mods = kLeft) { auto* c = e->getComponentAt(a); if (c == nullptr) return; const auto s = c->getLocalPoint(e.get(), a), d = c->getLocalPoint(e.get(), b); c->mouseDown(ev(c, s, s, mods)); if (a != b) c->mouseDrag(ev(c, d, s, mods)); c->mouseUp(ev(c, d, s, mods)); };
	struct K { const char* id; float x, y; }; auto knob = [&](const K& k) { auto* p = r.p.apvts.getParameter(k.id); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag({ k.x, k.y }, { k.x, k.y - 72 }); const float b = p->getValue(); check(std::abs(b - a - .4f) < .06f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); };
	for (const auto& k : { K { "freq", 806, 284 }, { "geometry", 976, 206 }, { "bright", 1096, 206 }, { "damping", 976, 336 }, { "position", 1096, 336 }, { "fine", 86, 592 }, { "inharm", 182, 592 }, { "rate", 300, 592 }, { "lfoamt", 402, 592 }, { "input", 520, 592 }, { "envdamp", 616, 592 }, { "transp", 732, 592 }, { "glide", 828, 592 }, { "blend", 929, 606 }, { "width", 996, 606 }, { "drywet", 1062, 606 }, { "level", 1129, 606 } }) knob(k);
	auto click = [&](float x, float y) { drag({ x, y }, { x, y }); };
	for (int i = 6; i >= 0; --i) { click(740.0f + 63 * (float) i, 98); check(r.get("material") == (float) i, "tasto materiale " + juce::String(i)); } for (int i = 0; i < 3; ++i) { click(745.0f + 74 * (float) i, 134); check(r.get("mode") == (float) i, "tasto Mode " + juce::String(i)); }
	click(292, 488); check(r.get("sync") > .5f, "tasto Sync"); r.live(.1); knob({ "division", 300, 592 }); click(292, 488); click(726, 488); check(r.get("sync") < .5f && r.get("midi") > .5f, "Sync si spegne, MIDI si accende"); click(726, 488); check(r.get("midi") < .5f, "MIDI si spegne");
	// punto sullo schermo
	constexpr float X = 96, Y = 88; auto xf = [](double n) { return X + 546 * (float) (std::log(440 * std::pow(2, (n - 69) / 12) / 20) / std::log(1000.0)); }; auto yd = [](float d) { return Y + 286 * (1 - d); };
	r.set("mode", 1); r.set("freq", 48); r.set("fine", 0); r.set("damping", .5f); r.live(.1); drag({ xf(48), yd(.5f) }, { xf(60), yd(.7f) }); check(r.get("freq") == 60 && std::abs(r.get("damping") - .7f) < .01f, "punto trascinato a C3 e Damping 70%"); r.live(.1); drag({ xf(48), yd(.2f) }, { xf(90), yd(.9f) }); check(r.get("freq") == 60, "lontano dal punto non succede niente");
	r.set("mode", 2); r.live(.1); drag({ xf(60), yd(.7f) }, { xf(50), yd(.2f) }); check(r.get("freq") == 50 && std::abs(r.get("damping") - .7f) < .01f, "in Bowed il punto muove solo la nota"); r.set("mode", 1); r.set("midi", 1); r.live(.1); drag({ xf(50), yd(.7f) }, { xf(70), yd(.4f) }); check(r.get("freq") == 50 && std::abs(r.get("damping") - .4f) < .01f, "con MIDI il punto muove solo Damping"); r.set("midi", 0);
	click(910 + 150 + 14, 488); check(r.p.snapshots.isFull(5), "clic su uno snapshot vuoto memorizza"); drag({ 1074, 488 }, { 1074, 488 }, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota"); click(924, 488); check(r.get("freq") == 36 && r.p.snapshots.current() == 0, "clic su uno snapshot pieno richiama");
	// un file trascinato sulla finestra
	const auto wav = dir.getChildFile("bicchiere.wav"); { wav.deleteFile(); juce::AudioBuffer<float> b(1, 60000); for (int i = 0; i < 60000; ++i) { double s = 0, t = i / 44100.0; int k = 0; for (const double f : { 1.0, 2.32, 4.25, 6.63, 9.38, 12.2 }) s += std::sin(kTau * 520 * f * t) * std::exp(-t * (2 + k)) / (1 + .6 * k++); b.setSample(0, i, (float) s * .3f); } juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> o(w.createWriterFor(new juce::FileOutputStream(wav), 44100, 1, 24, {}, 0)); o->writeFromAudioSampleBuffer(b, 0, 60000); }
	check(target != nullptr && target->isInterestedInFileDrag({ wav.getFullPathName() }) && ! target->isInterestedInFileDrag({ "a.txt" }), "accetta file audio e non altro"); target->fileDragEnter({ wav.getFullPathName() }, 10, 10); shot("mf_drop.png"); target->filesDropped({ wav.getFullPathName() }, 10, 10); check(r.get("material") == 6 && r.p.customModes().size() >= 6, "file lasciato sulla finestra: Custom con " + juce::String(r.p.customModes().size()) + " modi");
	auto scene = [&](const char* n, const Set& s, double t) { for (auto& [k, v] : s) r.set(k, v); r.run((int) (48000 * t), 480); r.live(2.6); shot(n); };
	scene("mf_custom.png", { { "mode", 1 }, { "freq", 64 }, { "damping", .7f }, { "sync", 1 } }, 1); r.set("midi", 1); r.on(55); scene("mf_bell.png", { { "material", 4 }, { "sync", 0 }, { "bright", .7f } }, 1); scene("mf_bowed.png", { { "mode", 2 }, { "material", 0 }, { "midi", 0 }, { "freq", 48 }, { "lfoamt", 0 } }, 1);
	e->setSize(1800, 1080); shot("mf_big.png"); e->setSize(720, 432); shot("mf_small.png");
}

int main(int c, char** a)
{
	if (c < 3) return 2; juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]); const juce::File dir { juce::String(a[2]) };
	if (part == "dsp") dsp(); else if (part == "modes") modes(); else if (part == "use") use(dir); else if (part == "stress") stress(); else if (part == "ui") ui(dir);
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
