// Prove di Cex Resonator senza DAW. Uso: resonator_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro i nuclei (gia' confrontati con Max)
//   map    frequenza e durata disegnate contro quelle misurate
//   use    note MIDI, Gate, voci, colpi a tempo, Synth, Comb, materiali, cambi, ritardo, snapshot, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/resonator/Processor.h"
#include "../plugins/resonator/Editor.h"
#include <complex>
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
	ResonatorProcessor p; Head h; double sr; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR; std::function<float(juce::int64, int)> gen;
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

static bool near(double a, double b, double t = .01) { return std::abs(a / b - 1) < t; }
static double hzOf(double n) { return cexres::hzOf(n); }

static void dsp()
{
	struct Case { const char* name; Set set; }; constexpr int len = 44100 * 3;
	const std::vector<Case> cs { { "Modal, partenza", {} }, { "Modal con Glass, In, Width e Level", { { "material", 5 }, { "inharm", -.4f }, { "input", 6 }, { "width", .3f }, { "level", -5 }, { "drywet", .8f }, { "freq", 60 }, { "fine", 20 } } }, { "Trumpet marine con Buzz", { { "material", 8 }, { "buzz", .7f } } }, { "Sympa, quattro voci", { { "model", 1 }, { "poly", 2 }, { "structure", .6f } } }, { "Inharm", { { "model", 2 }, { "structure", .7f }, { "freq", 40 } } }, { "FM", { { "model", 3 }, { "position", .7f } } }, { "Chords, due voci", { { "model", 4 }, { "poly", 1 } } }, { "Verb", { { "model", 5 }, { "drywet", .5f } } }, { "Synth, Ensemble", { { "synth", 1 }, { "model", 4 } } }, { "Comb", { { "model", 6 }, { "structure", .5f }, { "drywet", .7f }, { "stereo", 1 } } } };
	std::vector<juce::String> out(cs.size()); std::vector<char> good(cs.size(), 1); std::vector<std::thread> th;
	for (size_t z = 0; z < cs.size(); ++z) th.emplace_back([&, z] { for (const int block : { 64, 777 }) {
		const auto& c = cs[z]; Rig r(44100, 1024, c.set); r.gen = [](juce::int64 i, int q) { const double t = std::fmod((double) i / 44100 + .3, .5); return t < .02 ? .4f * noise(i, q) * (float) (1 - t / .02) : 0.0f; }; r.run(len, block); auto g = [&r](const char* i) { return (double) r.get(i); };
		// riferimento scritto a parte: in comune ci sono solo i nuclei gia' confrontati con Max
		const double gi = std::pow(10, g("input") / 20), lv = std::pow(10, g("level") / 20), mx = g("drywet"), wd = g("width"); std::vector<double> a((size_t) len + 64), b(a); const int model = (int) g("model"); auto in = [&r](int i, int q) { return i < 0 ? 0.0 : (double) r.gen(i, q); };
		if (model == 6) { CombEngine e; e.prepare(44100); using E = CombEngine; const auto s = r.p.settings(); e.set(E::p_hz, hzOf(s.freq)); for (int q = 1; q < 4; ++q) e.set(E::p_s1 + q - 1, cexres::combChord(q, s.structure)); e.set(E::p_trig, 0); e.set(E::p_auto, 1); e.set(E::p_decay, s.damping); e.set(E::p_tone, s.bright); e.set(E::p_burst, s.position); e.set(E::p_scatter, s.scatter); e.set(E::p_harm, s.harm); e.set(E::p_drive, s.drive); e.set(E::p_stereo, s.stereo); e.set(E::p_freeze, 0); for (int i = 0; i < len; ++i) { const double x[] { in(i - 31, 0) * gi, in(i - 31, 1) * gi }; double y[2]; e.tick(x, y); a[(size_t) i] = y[0]; b[(size_t) i] = y[1]; } }
		else {
			reson::Unit u; const int mat = (int) g("material"); reson::CexMaterial t; t.buzz = mat == 8 ? g("buzz") : 0; for (const auto& m : cexres::materials()[(size_t) mat].modes) { const int k = t.m.n++; t.m.ratio[k] = m.ratio; t.m.gain[k] = m.level; t.m.decay[k] = m.length; } u.setMaterial(&t); u.choose(model, g("synth") > .5, 1 << (int) g("poly")); u.prepare(44100);
			reson::Knobs k { mat ? (g("inharm") + 1) / 2 : g("structure"), g("bright"), g("damping"), g("position"), (g("freq") + g("fine") / 100 - 12) / 60, 0 }; u.wake(k);
			for (int i = 0; i + 32 <= len; i += 32) { double x[32], o[2][32]; for (int j = 0; j < 32; ++j) x[j] = (in(i + j, 0) + in(i + j, 1)) / 2 * gi; u.block(x, o[0], o[1], k, false, true); for (size_t j = 0; j < 32; ++j) { a[(size_t) i + 31 + j] = o[0][j] * (1 + wd) / 2 + o[1][j] * (1 - wd) / 2; b[(size_t) i + 31 + j] = o[1][j] * (1 + wd) / 2 + o[0][j] * (1 - wd) / 2; } }
		}
		double se = 0, ss = 0; for (int i = 4410; i < len; ++i) for (int q = 0; q < 2; ++q) { const double y = (in(i - 31, q) * (1 - mx) + (q ? b : a)[(size_t) i] * mx) * lv, e = y - (q ? r.outR : r.outL)[(size_t) i]; se += e * e; ss += y * y; }
		const double db = 10 * std::log10(se / ss + 1e-30); if (! (db < -75 && ss > .5)) good[z] = 0; out[z] << "  " << num(db, 0) << " dB (blocchi da " << block << ")";
	} });
	for (auto& t : th) t.join(); for (size_t z = 0; z < cs.size(); ++z) check(good[z] != 0, juce::String(cs[z].name) + ", differenza dal nucleo:" + out[z]);
}

static void map()
{
	using cexres::Settings; struct Case { const char* name; double sr; Settings s; std::vector<int> which; }; std::vector<Case> cs;
	auto add = [&](const char* n, double sr, std::function<void(Settings&)> f, std::vector<int> w) { Settings s; s.position = 0; s.strum = cexres::Never; f(s); cs.push_back({ n, sr, s, w }); };
	for (const double sr : { 44100.0, 96000.0, 192000.0 }) {
		add("Modal, Structure 0.5", sr, [](Settings& s) { s.structure = .5; s.damping = .5; }, { 0, 1, 3 }); add("Modal, Structure 0.8, C3", sr, [](Settings& s) { s.structure = .8; s.damping = .6; s.freq = 60; }, { 0, 2, 5 }); add("Glass, Inharm +0.4", sr, [](Settings& s) { s.material = 5; s.inharm = .4; s.freq = 57; s.damping = .55; }, { 0, 1, 2 }); add("Church bell, Inharm -0.5", sr, [](Settings& s) { s.material = 3; s.inharm = -.5; s.damping = .5; }, { 0, 1, 2 });
		add("Inharm, Structure 0.25", sr, [](Settings& s) { s.model = 2; s.structure = .25; s.damping = .5; }, { 0, 1, 5 }); add("Inharm, Structure 0.6", sr, [](Settings& s) { s.model = 2; s.structure = .6; s.damping = .5; }, { 0, 1, 2 }); add("Comb scuro", sr, [](Settings& s) { s.model = 6; s.structure = 0; s.damping = .6; s.bright = .4; s.drive = s.scatter = 0; }, { 0, 1, 3 }); add("Comb brillante", sr, [](Settings& s) { s.model = 6; s.structure = 0; s.damping = .8; s.bright = .8; s.drive = s.scatter = 0; }, { 0, 1 });
		add("Chords, due corde: 5", sr, [](Settings& s) { s.model = 4; s.structure = .5; s.poly = 2; s.damping = .5; }, { 0, 32 });
	}
	std::vector<juce::String> out(cs.size()); std::vector<char> good(cs.size(), 1); std::vector<std::thread> th; std::atomic<size_t> next { 0 };
	for (int w = 0; w < 8; ++w) th.emplace_back([&] { for (size_t n; (n = next++) < cs.size();) {
		const auto& c = cs[n]; auto e = std::make_unique<cexres::Engine>(); e->prepare(c.sr); e->set(c.s); const int len = (int) (c.sr * 5); std::vector<float> l((size_t) len), r((size_t) len); l[0] = r[0] = .01f; for (int i = 0; i < len; i += 480) e->process(l.data() + i, r.data() + i, juce::jmin(480, len - i), {}); for (size_t i = 0; i < l.size(); ++i) l[i] += (c.s.inside() > 1 ? 0 : r[i]);
		const auto all = cexres::partialsOf(c.s, hzOf(c.s.freq), c.s.model == cexres::Comb ? c.sr : c.sr / cexdsp::factorFor(c.sr));
		for (int k : c.which) {
			if (c.s.inside() > 1 && k > 0) for (k = 0; k < (int) all.size() && ! (all[(size_t) k].string == 1 && all[(size_t) k].number == 1);) ++k;
			const auto& p = all[(size_t) k]; const double win = juce::jlimit(.08, .3, p.seconds / 4.0), hz = loudest(l, c.sr, .04, win, p.hz * .98, p.hz * 1.02), t1 = .04 + juce::jmin(p.seconds * .5, 4.5), got = -60 * (t1 - .04) / (20 * std::log10(std::abs(tone(l, c.sr, t1, win, hz)) / std::abs(tone(l, c.sr, .04, win, hz))));
			if (std::abs(got / p.seconds - 1) > .2 || std::abs(hz / p.hz - 1) > .016) good[n] = 0; out[n] << "  " << num(p.hz, 0) << "/" << num(hz, 0) << " Hz " << num(p.seconds, 2) << "/" << num(got, 2) << " s";
		}
	} });
	for (auto& t : th) t.join(); for (size_t n = 0; n < cs.size(); ++n) check(good[n] != 0, juce::String(cs[n].name) + " a " + num(cs[n].sr / 1000, 0) + " kHz, disegnato/misurato:" + out[n]);
}

static void use()
{
	auto rig = [&](const Set& v) { Set a { { "structure", .3f }, { "damping", .5f }, { "position", 0 }, { "bright", .3f } }; a.insert(a.end(), v.begin(), v.end()); return std::make_unique<Rig>(48000, 480, a); };
	auto pitch = [](Rig& r, double lo = 60, double hi = 900) { const double t = (double) r.outL.size() / r.sr; return loudest(r.outL, r.sr, t - .4, .4, lo, hi); }; auto loud = [](Rig& r, double hz) { const double t = (double) r.outL.size() / r.sr; return std::abs(tone(r.outL, r.sr, t - .4, .4, hz)) + std::abs(tone(r.outR, r.sr, t - .4, .4, hz)); };
	{
		auto r = rig({ { "midi", 1 } }); r->run(48000, 480); check(near(pitch(*r), hzOf(48)), "MIDI senza note: suona Freq (" + num(pitch(*r), 1) + " Hz)"); r->on(60); r->run(48000, 480); check(near(pitch(*r), hzOf(60)) && r->p.note(0) == 60, "nota C3: " + num(pitch(*r), 1) + " Hz"); r->on(55); r->run(48000, 480); check(near(pitch(*r), hzOf(55)), "una voce: vale l'ultima nota"); r->off(55); r->run(48000, 480); check(near(pitch(*r), hzOf(60)), "rilasciata: torna quella ancora tenuta"); r->off(60); r->run(48000, 480); check(near(pitch(*r), hzOf(60)) && r->p.isOn(0), "senza Gate la nota resta");
		r->set("transp", -12); r->set("fine", 50); r->run(48000, 480); check(near(pitch(*r), hzOf(48.5)), "Transp -12 e Fine +50: " + num(pitch(*r), 1) + " Hz"); r->set("midi", 0); r->set("fine", 0); r->run(48000, 480); check(near(pitch(*r), hzOf(48)) && r->p.note(0) < 0, "MIDI spento: torna Freq");
	}
	{
		auto r = rig({ { "midi", 1 }, { "gate", 1 }, { "poly", 2 } }); r->run(48000, 480); check(r->rms(.5, 1) < 1e-5, "Gate senza note: silenzio"); for (const int k : { 48, 52, 55, 59 }) r->on(k); r->run(48000, 480); bool all = true; juce::String t; for (const int k : { 48, 52, 55, 59 }) { all = all && loud(*r, hzOf(k)) > .001; t << " " << num(loud(*r, hzOf(k)), 4); } check(all, "quattro note, quattro voci:" + t); r->on(62); r->run(48000, 480); check(loud(*r, hzOf(62)) > .002 && r->p.note(0) == 62, "la quinta nota prende la voce piu' vecchia"); r->off(62); r->run(4800, 480); check(r->p.note(0) == 48 && r->p.isOn(0), "lasciata, torna la nota che aveva perso la voce"); for (const int k : { 48, 52, 55, 59 }) r->off(k); r->run(96000, 480); int on = 0; for (int v = 0; v < 4; ++v) on += r->p.isOn(v); check(on == 0 && r->rms(4.9, 5) < .001, "lasciate tutte: la coda si spegne"); r->on(50); r->run(4800, 480); on = 0; for (int v = 0; v < 4; ++v) on += r->p.isOn(v); check(on == 1, "una nota nuova: una voce sola"); r->m.addEvent(juce::MidiMessage::allNotesOff(1), 0); r->run(480, 480); check(! r->p.isOn(0) && ! r->p.isOn(1) && ! r->p.isOn(2) && ! r->p.isOn(3), "All Notes Off");
	}
	{ auto r = rig({ { "poly", 2 } }); const auto a = r->p.strums(); r->run(48000 * 4, 480); const int n = (int) (r->p.strums() - a); check(n >= 6 && n <= 9, "Strum Auto: " + juce::String(n) + " attacchi su 8 colpi"); }
	for (const auto& [k, want] : { std::pair { 1, 8 }, { 2, 16 }, { 3, 32 } }) { for (const int block : { 64, 700 }) { auto r = rig({ { "strum", (float) k }, { "model", 1 } }); r->run(48000 * 4, block); const int n = (int) r->p.strums(); check(std::abs(n - want) <= 1, "Strum a tempo, valore " + juce::String(k) + ", blocchi da " + juce::String(block) + ": " + juce::String(n) + " colpi in 8 quarti"); } }
	{ auto r = rig({ { "strum", 2 }, { "model", 6 } }); r->h.play = false; r->run(48000, 480); check(r->p.strums() == 0, "trasporto fermo: nessun colpo a tempo"); r->h.play = true; r->set("strum", 4); r->run(48000, 480); check(r->p.strums() == 0, "Strum Off: nessun colpo"); }
	{ auto r = rig({ { "synth", 1 }, { "midi", 1 }, { "model", 1 } }); r->gen = [](juce::int64, int) { return 0.0f; }; r->run(24000, 480); const double before = r->rms(0, .5); r->on(60); r->run(48000, 480); check(before < 1e-5 && r->rms(.6, 1) > .005, "Synth: parte con la nota, anche senza suono in ingresso (" + num(r->rms(.6, 1), 3) + ")"); }
	{ auto r = rig({ { "model", 6 }, { "midi", 1 } }); r->gen = [](juce::int64, int) { return 0.0f; }; r->run(4800, 480); r->on(57); r->run(24000, 480); check(r->rms(.2, .5) > .001, "Comb: la nota da' il colpo"); r->set("freeze", 1); r->run(480, 480); r->run(48000 * 3, 480); const double a = r->rms(.6, 1), b = r->rms(3, 3.4); check(b > .3 * a && b < 1, "Comb con Freeze: il suono resta (" + num(a, 5) + ", " + num(b, 5) + ")"); }
	{ auto r = rig({ { "material", 4 }, { "damping", .8f } }), q = rig({ { "damping", .8f } }); r->run(48000, 480); q->run(48000, 480); double e = 0; for (size_t i = 0; i < 48000; ++i) e = juce::jmax(e, (double) std::abs(r->outL[i] - q->outL[i])); check(e > .01, "il materiale agisce da subito"); r->set("model", 1); r->run(48000, 480); r->set("material", 0); r->run(480, 480); check(r->rms(1.5, 2) > .001, "materiale fuori da Modal: nessun effetto"); }
	{ auto r = rig({ { "damping", .95f } }); r->run(48000, 480); r->gen = [](juce::int64, int) { return 0.0f; }; r->set("model", 2); r->run(24000, 480); r->set("model", 0); r->run(24000, 480); check(r->rms(1.9, 2) < 1e-4, "tornando a Modal non torna la vecchia coda (" + num(r->rms(1.9, 2), 6) + ")"); }
	{ auto r = rig({ { "drywet", 1 } }); r->run(48000, 480); juce::String t; double lo = 99, hi = -99; for (int m = 0; m < 9; ++m) { auto q = rig({ { "material", (float) m }, { "damping", .7f }, { "bright", .5f }, { "position", .25f } }); q->run(96000, 480); const double v = 20 * std::log10(q->rms(1, 2)); lo = juce::jmin(lo, v); hi = juce::jmax(hi, v); t << " " << num(v, 1); } check(hi - lo < 14, "volume dei materiali (dB):" + t); }
	{ auto r = rig({ { "model", 3 }, { "input", 18 }, { "bright", 1 }, { "damping", 0 } }); r->gen = [](juce::int64 i, int c) { return noise(i, c); }; r->run(96000, 480); bool ok = true; for (const float x : r->outL) ok = ok && std::isfinite(x) && std::abs(x) < 2; check(ok && r->rms(1, 2) > .001, "FM con un ingresso fortissimo: resta sano"); }
	// un cambio non deve fare uno scatto piu' forte del suono che c'e'
	for (const auto& [id, a, b] : { std::tuple { "model", 0.f, 1.f }, { "model", 1.f, 4.f }, { "model", 2.f, 6.f }, { "model", 6.f, 0.f }, { "material", 0.f, 1.f }, { "material", 4.f, 0.f }, { "synth", 0.f, 1.f }, { "poly", 0.f, 2.f }, { "midi", 0.f, 1.f }, { "freq", 40.f, 64.f }, { "structure", 0.f, 1.f }, { "damping", .2f, .9f }, { "position", 0.f, .5f }, { "width", 0.f, 1.f }, { "level", -24.f, 6.f }, { "drywet", 0.f, 1.f } }) {
		Rig r(48000, 480, { { "bright", .4f } }); r.set(id, a); r.gen = [](juce::int64 i, int) { return .05f * (float) std::sin(kTau * 100 * (double) i / 48000); }; r.run(96000, 480); r.set(id, b); r.run(48000, 480);
		double j = 0, k = 1e-4; for (size_t i = 48000; i < 143990; ++i) { const double d = std::abs((double) r.outL[i + 1] - 2 * r.outL[i] + r.outL[i - 1]); if (i > 95900 && i < 99000) j = juce::jmax(j, d); else k = juce::jmax(k, d); } check(j < .02 + 4 * k, juce::String("cambio di ") + id + " da " + juce::String(a, 1) + " a " + juce::String(b, 1) + " senza scatti (" + juce::String(j, 5) + " contro " + juce::String(k, 5) + ")");
	}
	for (const double sr : { 44100.0, 96000.0, 192000.0 }) { Rig r(sr, 480, { { "drywet", 0 } }); r.run((int) sr / 2, 333); const int d = r.p.getLatencySamples(); double e = 0; for (int i = d; i < (int) sr / 2; ++i) e = juce::jmax(e, (double) std::abs(r.outR[(size_t) i] - r.gen(i - d, 1))); check(e < 1e-6 && d > 0, "Dry/Wet a 0 a " + num(sr / 1000, 0) + " kHz: esce il suono com'era, col ritardo dichiarato di " + juce::String(d) + " campioni"); }
	for (const double sr : { 48000.0, 96000.0, 192000.0 }) { Rig r(sr, 480, { { "drywet", 1 }, { "bright", 1 }, { "damping", 0 } }); r.gen = [sr](juce::int64 i, int) { return i == (juce::int64) (sr * .2) ? .5f : 0.0f; }; r.run((int) (sr * .3), 480); const int d = r.p.getLatencySamples(), at = (int) (sr * .2); double before = 0, after = 0; for (int i = 0; i < (int) (sr * .02); ++i) { if (i < d - 6 * sr / 48000) before = juce::jmax(before, (double) std::abs(r.outL[(size_t) (at + i)])); else after = juce::jmax(after, (double) std::abs(r.outL[(size_t) (at + i)])); } check(after > .001 && before < .1 * after, "a " + num(sr / 1000, 0) + " kHz il risonatore risponde al momento giusto"); }
	{ ResonatorProcessor p; auto l = p.getBusesLayout(); l.inputBuses.getReference(0) = juce::AudioChannelSet::mono(); check(p.setBusesLayout(l), "ingresso mono accettato"); p.prepareToPlay(48000, 256); juce::AudioBuffer<float> b(2, 256); juce::MidiBuffer m; float e = 0; for (int k = 0; k < 40; ++k) { for (int i = 0; i < 256; ++i) { b.setSample(0, i, .2f * noise(k * 256 + i)); b.setSample(1, i, 5); } p.processBlock(b, m); e = juce::jmax(e, b.getMagnitude(1, 0, 256)); } check(e > .02f && e < 1.6f, "ingresso mono: esce da due canali (" + num(e, 2) + ")"); }
	{
		Rig r(48000, 480); r.set("model", 3); r.set("freq", 61); r.set("material", 7); r.set("harm", .5f); r.p.snapshots.store(3); r.set("model", 0); r.set("freq", 40); r.set("material", 0); r.set("freeze", 1); r.p.snapshots.recall(3); check(r.get("model") == 3 && r.get("freq") == 61 && r.get("material") == 7 && std::abs(r.get("harm") - .5f) < .01f && r.get("freeze") > .5f, "snapshot 4: valori ripresi, Freeze resta fuori"); juce::MemoryBlock m, m2; r.p.getStateInformation(m); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); z.p.getStateInformation(m2); check(z.get("freq") == 61 && z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0) && m == m2, "stato e snapshot in un'altra istanza"); z.p.setStateInformation("spazzatura", 10); check(z.get("freq") == 61, "stato illeggibile ignorato");
		for (const auto& [id, t, v] : { std::tuple { "freq", "C3", 60.f }, { "freq", "A#1", 46.f }, { "freq", "50", 50.f }, { "transp", "-7 st", -7.f }, { "inharm", "-50%", -.5f }, { "harm", "x1.5", .585f }, { "input", "-6 dB", -6.f } }) { auto* q = r.p.apvts.getParameter(id); check(std::abs(q->convertFrom0to1(q->getValueForText(t)) / v - 1) < .01f, juce::String("valore scritto a mano: ") + t); }
		r.set("model", 0); r.set("material", 0); r.set("damping", .4f); const double a = r.p.getTailLengthSeconds(); r.set("damping", .8f); check(a > .1 && r.p.getTailLengthSeconds() > a, "durata della coda per la DAW: " + num(a, 1) + " s, " + num(r.p.getTailLengthSeconds(), 1) + " con Damping 80%");
	}
}

static void stress()
{
	const double rates[] { 44100, 48000, 96000, 192000 }; juce::String out[4]; bool good[4]; std::vector<std::thread> th;
	for (int z = 0; z < 4; ++z) th.emplace_back([&, z] {
		const double sr = rates[z]; juce::Random q(7 + z); auto e = std::make_unique<cexres::Engine>(); e->prepare(sr); float pk = 0; bool nan = false; juce::int64 n = 0; std::vector<float> l(4096), r(4096); double ppq = 0;
		for (int i = 0; i < 200; ++i) {
			auto u = [&] { return q.nextInt(4) == 0 ? (double) q.nextInt(2) : q.nextDouble(); }; cexres::Settings s; s.structure = u(); s.bright = u(); s.damping = u(); s.position = u(); s.freq = 24 + 72 * u(); s.fine = u() * 100 - 50; s.transp = u() * 48 - 24; s.input = u() * 36 - 18; s.mix = u(); s.width = u(); s.level = u() * 30 - 24; s.inharm = u() * 2 - 1; s.buzz = u(); s.scatter = u(); s.harm = u() * 2 - 1; s.drive = u(); s.stereo = u();
			s.model = q.nextInt(7); s.poly = q.nextInt(3); s.strum = q.nextInt(5); s.material = q.nextInt(9); s.synth = q.nextInt(3) == 0; s.midi = q.nextBool(); s.gate = q.nextBool(); s.freeze = q.nextInt(4) == 0; e->set(s);
			for (int k = (int) (sr * .1); k > 0;) { const int m = juce::jmin(k, 1 + q.nextInt(700)); if (q.nextInt(4) == 0) q.nextBool() ? e->noteOn(q.nextInt(128)) : e->noteOff(q.nextInt(128)); for (int j = 0; j < m; ++j, ++n) { l[(size_t) j] = .5f * noise(n, 0); r[(size_t) j] = .5f * noise(n, 1); } e->set(s); e->process(l.data(), r.data(), m, { 120, ppq, q.nextInt(5) > 0 }); ppq += m / sr * 2; k -= m; for (int j = 0; j < m; ++j) { if (! std::isfinite(l[(size_t) j] + r[(size_t) j])) nan = true; pk = juce::jmax(pk, std::abs(l[(size_t) j]), std::abs(r[(size_t) j])); } }
		}
		good[z] = ! nan && pk < 30; out[z] = juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + (nan ? "  NaN!" : "");
	});
	for (auto& t : th) t.join(); for (int z = 0; z < 4; ++z) check(good[z], out[z]);
	for (const double sr : { 48000.0, 192000.0 }) for (const auto& [name, set, notes] : { std::tuple<const char*, Set, int> { "Modal", {}, 0 }, { "Modal, quattro note", { { "midi", 1 }, { "poly", 2 } }, 4 }, { "Sympa, quattro note", { { "midi", 1 }, { "poly", 2 }, { "model", 1 } }, 4 }, { "Verb, quattro note", { { "midi", 1 }, { "poly", 2 }, { "model", 5 } }, 4 }, { "Synth, quattro note", { { "midi", 1 }, { "poly", 2 }, { "synth", 1 } }, 4 }, { "Comb", { { "model", 6 } }, 0 } })
		{ Rig r(sr, 256, set); for (int i = 0; i < notes; ++i) r.on(40 + 5 * i); r.run((int) sr / 2, 256); r.outL.reserve((size_t) sr * 3); r.outR.reserve((size_t) sr * 3); const auto t = juce::Time::getHighResolutionTicks(); r.run((int) sr, 256); const double c = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 100; check(c < 30, juce::String(name) + ", " + juce::String(sr / 1000, 0) + " kHz: CPU " + juce::String(c, 1) + "% di un core"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 480, { { "model", 1 }, { "structure", .42f }, { "bright", .6f }, { "damping", .6f }, { "position", .3f } }); r.gen = [](juce::int64 i, int c) { const double t = std::fmod((double) i / 48000, .5); const int k = (int) (i / 24000) % 4; return (float) ((k == 3 ? .25 : .45) * noise(i, c) * std::exp(-t * 60)); };
	for (int i : { 0, 1, 3, 2 }) r.p.snapshots.store(i); r.run(48000 * 2, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor()); check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true);
	auto shot = [&](const char* n) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, 1); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(2.1); shot("rs_sympa.png"); double ms = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 36, 54, 1128, 372 }, false, 1.0f); ms += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(ms < 25, "disegno dello schermo: " + juce::String(ms, 1) + " ms (in software)");
	auto mouse = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(mouse, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };
	auto drag = [&](juce::Point<float> a, juce::Point<float> b, int mods = kLeft) { auto* c = e->getComponentAt(a); if (c == nullptr) return; const auto s = c->getLocalPoint(e.get(), a), d = c->getLocalPoint(e.get(), b); c->mouseDown(ev(c, s, s, mods)); if (a != b) c->mouseDrag(ev(c, d, s, mods)); c->mouseUp(ev(c, d, s, mods)); };
	struct K { const char* id; float x, y; }; auto knob = [&](const K& k) { auto* p = r.p.apvts.getParameter(k.id); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag({ k.x, k.y }, { k.x, k.y - 72 }); const float b = p->getValue(); check(std::abs(b - a - .4f) < .06f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); };
	for (const auto& k : { K { "structure", 82, 592 }, { "bright", 166, 592 }, { "damping", 250, 592 }, { "position", 334, 592 }, { "freq", 421, 592 }, { "fine", 483, 592 }, { "transp", 545, 592 }, { "input", 632, 592 }, { "inharm", 807, 592 }, { "buzz", 902, 592 }, { "drywet", 994, 592 }, { "width", 1062, 592 }, { "level", 1130, 592 } }) knob(k);
	auto click = [&](float x, float y) { drag({ x, y }, { x, y }); }; click(300, 200);
	for (int i = 0; i < 5; ++i) { click(607 + 30.6f * (float) i, 480); check(r.get("strum") == (float) i, "tasto Strum " + juce::String(i)); } for (int i = 0; i < 3; ++i) { click(260 + 44.0f * (float) i, 514); check(r.get("poly") == (float) i, "tasto Voices " + juce::String(1 << i)); } r.set("poly", 0); r.set("strum", 0);
	for (const auto& [id, x, y] : { std::tuple { "synth", 74.f, 514.f }, { "midi", 426.f, 480.f }, { "gate", 482.f, 480.f } }) { click(x, y); const bool a = r.get(id) > .5f; click(x, y); check(a && r.get(id) < .5f, juce::String("tasto ") + id + ": si accende e si spegne"); }
	click(782, 480); const float back = r.get("material"); click(928, 480); click(928, 480); check(back == 8 && r.get("material") == 1, "frecce del materiale, in tondo"); r.set("material", 0);
	for (int i = 6; i >= 0; --i) { click(67 + 47.5f * (float) i, 480); check(r.get("model") == (float) i, "tasto modello " + juce::String(i)); if (i == 6) { r.live(.1); for (const auto& k : { K { "scatter", 784, 592 }, { "harm", 831, 592 }, { "drive", 879, 592 }, { "stereo", 926, 592 } }) knob(k); click(914, 480); check(r.get("freeze") > .5f, "tasto Freeze"); click(914, 480); check(r.get("freeze") < .5f, "Freeze si spegne"); } }
	// punti sullo schermo
	auto X = [](float u) { return 96 + 500 * u; }; auto Y = [](double n) { return 112 + 262 * (1 - (float) ((std::log2(cexres::hzOf(n)) - 5) / 9)); };
	r.set("structure", .5f); r.set("freq", 48); r.set("fine", 0); r.live(.1); drag({ X(.5f), Y(48) }, { X(.8f), Y(60) }); check(std::abs(r.get("structure") - .8f) < .01f && r.get("freq") == 60, "punto trascinato: Structure 80% e C3"); r.live(.1); drag({ X(.3f), Y(60) }, { X(.1f), Y(40) }); check(r.get("freq") == 60, "lontano dal punto non succede niente");
	r.set("material", 5); r.set("inharm", 0); r.live(.1); drag({ X(.5f), Y(60) }, { X(.75f), Y(60) }); check(std::abs(r.get("inharm") - .5f) < .01f && std::abs(r.get("structure") - .8f) < .01f, "con un materiale il punto muove Inharm"); r.set("material", 0); r.set("midi", 1); r.live(.1); drag({ X(.8f), Y(60) }, { X(.4f), Y(72) }); check(r.get("freq") == 60 && std::abs(r.get("structure") - .4f) < .01f, "con MIDI il punto non muove Freq"); r.set("midi", 0);
	r.set("position", .5f); r.live(.1); drag({ 865, 382 }, { 766, 382 }); check(std::abs(r.get("position") - .2f) < .01f, "punto di Position a 20%");
	click(968 + 5 * 23.6f + 11, 480); check(r.p.snapshots.isFull(5), "clic su uno snapshot vuoto memorizza"); drag({ 1097, 480 }, { 1097, 480 }, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota"); click(979, 480); check(r.get("model") == 1 && r.p.snapshots.current() == 0, "clic su uno snapshot pieno richiama");
	auto scene = [&](const char* n, const Set& s) { for (auto& [k, v] : s) r.set(k, v); r.run(48000, 480); r.live(1.1); shot(n); };
	scene("rs_bowl.png", { { "model", 0 }, { "material", 4 }, { "freq", 57 }, { "damping", .7f } }); scene("rs_modal.png", { { "material", 0 }, { "freq", 48 }, { "structure", .55f } }); scene("rs_comb.png", { { "model", 6 }, { "structure", .5f }, { "damping", .65f }, { "strum", 2 } }); scene("rs_fm.png", { { "model", 3 }, { "structure", .62f }, { "strum", 0 } }); scene("rs_synth.png", { { "model", 2 }, { "synth", 1 }, { "poly", 1 } });
	r.set("synth", 0); r.set("midi", 1); r.set("poly", 2); for (const int k : { 48, 55, 60, 64 }) r.on(k); scene("rs_midi.png", { { "model", 4 }, { "structure", .3f }, { "strum", 2 } }); e->setSize(1800, 1080); r.live(.2); shot("rs_big.png"); e->setSize(720, 432); shot("rs_small.png");
}

int main(int c, char** a)
{
	if (c < 3) return 2; juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]); const juce::File dir { juce::String(a[2]) };
	if (part == "dsp") dsp(); else if (part == "map") map(); else if (part == "use") use(); else if (part == "stress") stress(); else if (part == "ui") ui(dir);
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
