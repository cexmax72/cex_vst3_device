// Prove di Cex Spectral senza DAW. Uso: spectral_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro vocoder e Scrub (gia' confrontati con Max)
//   use    livello, ritardo, Pitch, Quant, Refresh, Freeze, Scrub, stato, frequenze, snapshot
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/spectral/Processor.h"
#include "../plugins/spectral/Editor.h"
#include <complex>
#include <set>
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
	std::unique_ptr<SpectralProcessor> own = std::make_unique<SpectralProcessor>(); SpectralProcessor& p = *own; Head h; double sr; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR; std::function<float(juce::int64, int)> gen;
	Rig(double s, int block, const Set& v = {}) : sr(s)
	{
		for (auto& [k, x] : v) set(k, x); gen = hits(s, .02, .5, .4f); p.setRateAndBufferSizeDetails(s, block); p.setPlayHead(&h); p.prepareToPlay(s, block);
	}
	void set(const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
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

using cexspec::Engine; using cexspec::Tape;
static float sine(juce::int64 i, double f, double sr, float a = .3f) { return a * (float) std::sin(kTau * f * (double) i / sr); }
static bool near(double a, double b, double t = .01) { return std::abs(a / b - 1) < t; }

static void dsp()
{
	struct Case { const char* name; Set set; }; constexpr int len = 44100 * 6 / 1024 * 1024;
	const std::vector<Case> cs { { "comandi fermi", {} }, { "Warp, Pitch, Quant a gradini", { { "position", .3f }, { "warp", .8f }, { "pitch", 7 }, { "quant", .44f }, { "input", 12 }, { "level", -3 } } }, { "Pitch in giu', Quant ripiegato", { { "position", .7f }, { "warp", .1f }, { "pitch", -9 }, { "quant", .85f } } }, { "Refresh alto, Glitch", { { "refresh", .9f }, { "glitch", 1 } } }, { "Refresh basso", { { "refresh", .2f }, { "position", .5f } } } };
	std::vector<juce::String> out(cs.size()); std::vector<char> good(cs.size(), 1); std::vector<std::thread> th;
	for (size_t z = 0; z < cs.size(); ++z) th.emplace_back([&, z] { for (const int block : { 64, 777 }) {
		Rig r(44100, 1024, cs[z].set); const bool moves = block == 64; constexpr int from = 2048 * 80, hold = 2048 * 100; if (moves) { r.run(from, 64); r.set("scrub", 1); r.set("speed", -.7f); r.set("scan", .8f); r.run(hold - from, 64); r.set("freeze", 1); r.run(len - hold, 64); } else r.run(len, block); auto g = [&r](const char* i) { return r.get(i); };
		// riferimento scritto a parte: in comune ci sono solo i due nuclei. I comandi cambiano al confine di un fotogramma
		std::vector<double> a(8192), b(8192); void* bf[] { a.data(), b.data() }; size_t sz[] { 65408, 65408 }; auto k = std::make_unique<grainlib::PhaseVocoder>(); auto e = std::make_unique<cexspec::Reel>(44100.0); juce::uint32 seed = 0x21; grainlib::Random::state_ = &seed; std::memset((void*) k.get(), 0, sizeof(*k)); k->Init(bf, sz, grainlib::lut_sine_window_4096, 4096, 2, 16, 44100);
		grainlib::Parameters p; std::memset((void*) &p, 0, sizeof(p)); p.position = g("position"); p.pitch = g("pitch"); p.gate = g("glitch") > .5f; const float w = g("warp") - .5f; p.spectral.warp = 4 * w * w * w + .5f; p.spectral.quantization = g("quant"); p.spectral.refresh_rate = .01f + .99f * g("refresh"); float q = g("refresh") - .5f; q *= q * 4.2f; q -= .05f; p.spectral.phase_randomization = juce::jlimit(0.0f, 1.0f, q);
		const double gi = std::pow(10, g("input") / 20), lv = .5 * std::pow(10, g("level") / 20); double se = 0, ss = 0;
		for (int i = 0; i < len; ++i) { const bool on = moves && i >= from; p.freeze = moves && i >= hold; float l = r.gen(i, 0), m = r.gen(i, 1), x = l, y = m; e->tick(x, y, { on, g("speed"), g("scan") }); const double f = on ? juce::jmin(1.0, (i - from + 1) / 2205.0) : 0; grainlib::FloatFrame u { (float) ((l + (x - l) * f) * gi), (float) ((m + (y - m) * f) * gi) }, v; k->Process(p, &u, &v, 1); k->Buffer(); const double d = v.l * lv - r.outL[(size_t) i], h = v.r * lv - r.outR[(size_t) i]; if (i > 6000) { se += d * d + h * h; ss += (v.l * v.l + v.r * v.r) * lv * lv; } }
		const double db = 10 * std::log10(se / ss + 1e-30); if (! (db < -75 && ss > .05)) good[z] = 0; out[z] << "  " << num(db, 0) << " dB (blocchi da " << block << (moves ? ", con Scrub e Freeze" : "") << ")";
	} });
	for (auto& t : th) t.join(); for (size_t z = 0; z < cs.size(); ++z) check(good[z] != 0, juce::String(cs[z].name) + ", differenza dai nuclei:" + out[z]);
}

static void use()
{
	auto silent = [](juce::int64, int) { return 0.0f; }; auto end = [](Rig& r) { return (double) r.outL.size() / r.sr; }; auto last = [&](Rig& r, double len) { return r.rms(end(r) - len, end(r)); };
	auto tones = [](double sr, double f, float a = .3f) { return [=](juce::int64 i, int) { return sine(i, f, sr, a); }; };
	// livello e ritardo, con il segnale diretto a meta': se non fossero allineati si cancellerebbero
	for (const double sr : { 44100., 48000., 96000., 192000. }) { double lev[3]; int k = 0; for (const float m : { 0.f, .5f, 1.f }) { Rig r(sr, 480, { { "drywet", m } }); r.gen = tones(sr, 1003); r.run((int) (sr * 1.2), 480); lev[k++] = std::abs(tone(r.outL, sr, .7, .4, 1003)) / .3; if (m == 0) { const int d = r.p.getLatencySamples(); double e = 0; for (int i = d; i < (int) sr; ++i) e = juce::jmax(e, (double) std::abs(r.outL[(size_t) i] - r.gen(i - d, 0))); check(e < 1e-4, "a " + num(sr / 1000, 1) + " kHz il segnale diretto passa intatto dopo " + num(d / sr * 1000, 0) + " ms"); } } check(near(lev[1], 1, .02) && near(lev[2], 1, .02), "a " + num(sr / 1000, 1) + " kHz, a comandi fermi: livello meta' e meta' x" + num(lev[1], 3) + ", tutto elaborato x" + num(lev[2], 3)); }
	// il vocoder sposta le ampiezze e tiene le fasi delle righe d'arrivo: come nell'originale l'altezza e' giusta entro un passo fra fotogrammi, 47 Hz
	for (const float st : { 12.f, 7.f, -12.f }) { Rig r(48000, 480, { { "pitch", st } }); r.gen = tones(48000, 600); r.run(48000 * 2, 480); const double want = 600 * std::pow(2, st / 12), got = loudest(r.outL, 48000, 1, .8, want * .8, want * 1.25); check(std::abs(got - want) < 48, "Pitch " + num(st, 0) + ": 600 Hz diventa " + num(got, 0) + " Hz"); }
	{ Rig a(48000, 480, { { "quant", 0 } }), b(48000, 480, { { "quant", 0 } }); a.gen = tones(48000, 1003, .05f); b.gen = tones(48000, 1003, .2f); a.run(96000, 480); b.run(96000, 480); check(last(a, .5) < 1e-5 && last(b, .5) > .02, "Quant a zero: sotto i -20 dB tace, sopra suona"); }
	// Freeze
	{
		Rig r(48000, 480); r.gen = tones(48000, 440); r.run(48000, 480); r.set("freeze", 1); r.run(4800, 480); r.gen = tones(48000, 2000); r.run(48000 * 4, 480); const double a = std::abs(loudest(r.outL, 48000, 4, .8, 300, 600) - 440), hi = std::abs(tone(r.outL, 48000, 4, .8, 2000)); check(a < 48 && hi < .003 && last(r, .5) > .1, "Freeze tiene i 440 Hz (scarto " + num(a, 1) + "), il suono nuovo non entra (" + juce::String(hi, 5) + "), livello " + num(last(r, .5), 3));
		juce::MemoryBlock m; r.p.getStateInformation(m); for (const double sr : { 48000., 44100., 96000. }) { Rig z(sr, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); z.gen = silent; z.run((int) sr * 2, 256); const double f = loudest(z.outL, sr, 1, .8, 300, 600); check(std::abs(f - 440) < 6 && last(z, .5) > .1, "progetto riaperto a " + num(sr / 1000, 1) + " kHz: lo spettro fermo suona ancora, " + num(f, 0) + " Hz (stato di " + num((double) m.getSize() / 1024, 0) + " KB)"); }
		{ Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); z.p.prepareToPlay(48000, 512); z.sr = 48000; z.gen = silent; z.outL.clear(); z.outR.clear(); z.run(96000, 512); check(last(z, .5) > .1, "ripreparato a un'altra frequenza: lo spettro fermo resta"); }
		r.gen = silent; r.set("freeze", 0); r.run(48000, 480); check(last(r, .3) < 1e-3, "Freeze spento: torna il suono in arrivo");
		Rig e(48000, 480, { { "freeze", 1 } }); e.gen = tones(48000, 440); e.run(24000, 480); check(e.p.getView().waiting, "aperto con Freeze gia' acceso e niente in memoria: prima si riempie"); e.run(48000, 480); check(e.p.getView().frozen, "poi si ferma"); e.gen = silent; e.run(48000, 480); check(last(e, .3) > .1, "e suona");
	}
	{ Rig r(48000, 480, { { "position", 0 } }); r.gen = tones(48000, 440); r.run(48000, 480); r.set("position", 1); r.gen = tones(48000, 1200); r.run(48000, 480); r.set("freeze", 1); r.gen = silent; r.run(48000, 480); const double b = loudest(r.outL, 48000, 2.3, .6, 300, 1500); r.set("position", 0); r.run(48000, 480); const double a = loudest(r.outL, 48000, 3.3, .6, 300, 1500); check(std::abs(b - 1200) < 48 && std::abs(a - 440) < 48, "due spettri in memoria: B " + num(b, 0) + " Hz, A " + num(a, 0) + " Hz"); }
	// Scrub: otto note da mezzo secondo, una ogni 2 semitoni e mezzo
	{
		auto steps = [](double sr) { return [=](juce::int64 i, int) { const double t = (double) i / sr; const int k = juce::jmin(7, (int) (t / .5)); return sine(i, 300 * std::pow(2, k * 2.5 / 12), sr); }; }; auto note = [](int k) { return 300 * std::pow(2, k * 2.5 / 12); };
		Rig r(48000, 480); r.gen = steps(48000); r.run(48000 * 4, 480); r.set("speed", 0); r.set("scrub", 1); r.gen = silent; const double len = r.p.seconds(); double t = 4; int ok = 0; juce::String s; for (const int k : { 1, 5, 3 }) { const int back = r.p.getView().filled; const double age = 4 - (k + .5) * .5; r.set("scan", (float) (1 - (age * 48000 / 512) / (back - 1))); r.run(48000, 480); t += 1; const double f = loudest(r.outL, 48000, t - .6, .5, 250, 900); s << " " << num(f, 0) << "/" << num(note(k), 0); ok += near(f, note(k), .015); } check(ok == 3, "Speed 0: Scan ferma il suono in tre punti, Hz:" + s + " (nastro di " + num(len, 2) + " s)");
		juce::MemoryBlock m; r.p.getStateInformation(m); for (const double sr : { 48000., 44100. }) { Rig z(sr, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); z.gen = silent; z.run((int) sr * 2, 256); const double f = loudest(z.outL, sr, 1, .8, 250, 900); check(near(f, note(3), .03), "progetto riaperto a " + num(sr / 1000, 1) + " kHz: Scrub legge ancora, " + num(f, 0) + " Hz (stato di " + num((double) m.getSize() / 1024, 0) + " KB)"); }
		r.set("speed", 1); r.set("scan", 0); r.run(48000 * 2, 480); const double f = loudest(r.outL, 48000, t + 1.3, .3, 250, 900); check(f > note(2) * .98 && f < note(4) * 1.02, "Speed 1: le note tornano all'altezza vera (" + num(f, 0) + " Hz)"); r.set("scrub", 0); r.run(48000, 480); check(last(r, .3) < 1e-3, "Scrub spento: torna il suono in arrivo");
		Rig e(48000, 480, { { "scrub", 1 } }); e.gen = tones(48000, 440); e.run(48000, 480); check(e.p.getView().refilling && last(e, .3) > .1, "aperto con Scrub gia' acceso e il nastro vuoto: registra, e il suono passa"); e.run(48000 * 4, 480); check(e.p.getView().scrubbing, "poi legge");
	}
	{
		Rig r(48000, 480); r.set("pitch", 7); r.set("quant", .2f); r.p.snapshots.store(3); r.set("pitch", 0); r.set("quant", .5f); r.set("freeze", 1); r.set("speed", .5f); r.p.snapshots.recall(3); check(std::abs(r.get("pitch") - 7) < .01f && std::abs(r.get("quant") - .2f) < .001f && r.get("freeze") > .5f && std::abs(r.get("speed") - .5f) < .001f, "snapshot 4: valori ripresi, Freeze e Scrub restano fuori"); r.set("freeze", 0); juce::MemoryBlock m; r.p.getStateInformation(m); check(m.getSize() < 20000, "senza Freeze e Scrub lo stato e' piccolo"); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0) && std::abs(z.get("pitch") - 7) < .01f, "stato e snapshot in un'altra istanza"); z.p.setStateInformation("spazzatura", 10); check(std::abs(z.get("pitch") - 7) < .01f, "stato illeggibile ignorato");
		int bad2 = 0; for (auto* q : r.p.getParameters()) for (int i = 0; i <= 20; ++i) { const auto t = q->getText((float) i / 20, 40); const auto u = q->getText(q->getValueForText(t), 40); if (t != u) { ++bad2; std::printf("     %s: %s > %s\n", q->getName(40).toRawUTF8(), t.toRawUTF8(), u.toRawUTF8()); } } check(bad2 == 0, "i valori mostrati si possono riscrivere a mano");
	}
}

static void stress()
{
	const double rates[] { 44100, 48000, 96000, 192000 }; juce::String out[4]; bool good[4]; std::vector<std::thread> th;
	for (int z = 0; z < 4; ++z) th.emplace_back([&, z] {
		const double sr = rates[z]; juce::Random q(7 + z); auto e = std::make_unique<Engine>(); e->prepare(sr); float pk = 0; bool nan = false; juce::int64 n = 0; std::vector<float> l(4096), r(4096); cexspec::Spectra keep; bool have = false;
		for (int i = 0; i < 240; ++i) {
			auto u = [&] { return q.nextInt(4) == 0 ? (double) q.nextInt(2) : q.nextDouble(); }; cexspec::Settings s; s.position = u(); s.warp = u(); s.pitch = u() * 48 - 24; s.refresh = u(); s.quant = u(); s.input = u() * 36 - 18; s.mix = u(); s.level = u() * 30 - 24; s.speed = u() * 4 - 2; s.scan = u(); s.freeze = q.nextInt(3) == 0; s.glitch = q.nextInt(3) == 0; s.scrub = q.nextBool(); if (have && q.nextInt(10) == 0) { auto c = keep; e->take(c); }
			for (int k = (int) (sr * .15); k > 0;) { const int m = juce::jmin(k, 1 + q.nextInt(700)); for (int j = 0; j < m; ++j, ++n) { l[(size_t) j] = .9f * noise(n, 0); r[(size_t) j] = .9f * noise(n, 1); } if (q.nextInt(300) == 0) l[0] = std::numeric_limits<float>::quiet_NaN(); e->set(s); e->process(l.data(), r.data(), m); k -= m; for (int j = 0; j < m; ++j) { if (! std::isfinite(l[(size_t) j] + r[(size_t) j])) nan = true; pk = juce::jmax(pk, std::abs(l[(size_t) j]), std::abs(r[(size_t) j])); } } if (cexspec::Spectra c; e->copy(c)) { keep = c; have = true; }
		}
		good[z] = ! nan && pk < 4.5f && have; out[z] = juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + (nan ? "  NaN!" : "") + (have ? "" : "  mai fermo");
	});
	for (auto& t : th) t.join(); for (int z = 0; z < 4; ++z) check(good[z], out[z]);
	for (const double sr : { 48000.0, 192000.0 }) for (const auto& [name, set] : { std::pair<const char*, Set> { "comandi fermi", {} }, { "tutto acceso", { { "pitch", 5 }, { "quant", .8f }, { "refresh", .9f }, { "glitch", 1 }, { "scrub", 1 } } } })
		{ Rig r(sr, 256, set); r.run((int) sr / 2, 256); r.outL.reserve((size_t) sr * 3); r.outR.reserve((size_t) sr * 3); double worst = 0; const auto t0 = juce::Time::getHighResolutionTicks(); for (int i = 0; i < (int) (sr / 256); ++i) { const auto t = juce::Time::getHighResolutionTicks(); r.run(256, 256); worst = juce::jmax(worst, juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t)); } const double c = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0) * 100; check(c < 30, juce::String(name) + ", " + juce::String(sr / 1000, 0) + " kHz: CPU " + juce::String(c, 1) + "% di un core, blocco peggiore " + juce::String(worst * 1000, 2) + " ms"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 480); const double f0[4][4] { { 131, 196, 262, 330 }, { 110, 165, 262, 330 }, { 87, 175, 220, 262 }, { 98, 147, 247, 294 } };
	r.gen = [&f0](juce::int64 i, int c) { const double t = (double) i / 48000, b = std::fmod(t, .25); const int k = (int) (t / 2) % 4; double v = 0; for (const double f : f0[k]) for (int h = 1; h < 12; ++h) v += .035 / h * std::sin(kTau * f * h * t + h); return (float) (v + .4 * std::exp(-b * 22) * std::sin(kTau * 60 * b) + .12 * noise(i, c) * std::exp(-b * 45)); };
	for (int i : { 0, 1, 3, 2 }) r.p.snapshots.store(i); r.run(48000 * 5, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor()); check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true);
	auto shot = [&](const char* n) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, 1); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(1.1); shot("sp_live.png"); double ms = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 36, 54, 1128, 372 }, false, 1.0f); ms += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(ms < 25, "disegno dello schermo: " + juce::String(ms, 1) + " ms (in software)");
	auto mouse = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(mouse, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };
	std::function<void()> during; auto drag = [&](juce::Point<float> a, juce::Point<float> b, int mods = kLeft) { auto* c = e->getComponentAt(a); if (c == nullptr) return; const auto s = c->getLocalPoint(e.get(), a), d = c->getLocalPoint(e.get(), b); c->mouseDown(ev(c, s, s, mods)); if (a != b) c->mouseDrag(ev(c, d, s, mods)); if (during) during(); c->mouseUp(ev(c, d, s, mods)); };
	struct K { const char* id; float x, y; }; for (const auto& k : { K { "position", 78, 542 }, { "warp", 155, 542 }, { "pitch", 231, 542 }, { "refresh", 308, 542 }, { "quant", 384, 542 }, { "speed", 692, 584 }, { "scan", 790, 584 }, { "input", 914, 590 }, { "drywet", 1014, 590 }, { "level", 1114, 590 } }) { auto* p = r.p.apvts.getParameter(k.id); const float was = p->getValue(); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag({ k.x, k.y }, { k.x, k.y - 72 }); const float b = p->getValue(); check(std::abs(b - a - .4f) < .02f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); p->setValueNotifyingHost(was); }
	auto click = [&](float x, float y) { drag({ x, y }, { x, y }); };
	for (const auto& [id, mode, x, y, mx, my] : { std::tuple { "freeze", "freezemode", 527.f, 483.f, 485.f, 520.f }, { "glitch", "glitchmode", 527.f, 577.f, 485.f, 614.f }, { "scrub", "scrubmode", 679.f, 480.f, 756.f, 480.f } }) {
		const float step = juce::String(id) == "scrub" ? 60.f : 83.f; click(mx, my); check(r.get(mode) < .5f, juce::String(mode) + ": Latch"); click(x, y); const bool a = r.get(id) > .5f; click(x, y); check(a && r.get(id) < .5f, juce::String(id) + ": si accende e si spegne"); click(mx + step, my); bool in = false; during = [&] { in = r.get(id) > .5f; }; click(x, y); during = nullptr; check(r.get(mode) > .5f && in && r.get(id) < .5f, juce::String(id) + " con Mom.: acceso solo mentre si preme");
	}
	r.set("freezemode", 0); r.live(.2);
	// schermo: Position, Pitch, Scrub
	drag({ 756, 95 }, { 756 + 188 * .4f, 95 }); check(std::abs(r.get("position") - .4f) < .01f, "punto di Position"); r.live(.1); { const auto Y = [](double st) { return 66 + 38 + 272 * (1 - (float) (std::log(1000 * std::pow(2, st / 12) / 20) / std::log(1000.0))); }; drag({ 1124, Y(0) }, { 1124, Y(7) + 1 }); check(r.get("pitch") == 7, "punto di Pitch: " + juce::String(r.get("pitch"), 2)); r.live(.1); }
	bool in = false; during = [&] { in = r.get("scrub") > .5f; }; r.set("scan", 1); drag({ 600, 240 }, { 416, 240 }); check(in && r.get("scrub") < .5f && std::abs(r.get("scan") - .5f) < .01f, "trascinare sul sonogramma con Mom.: Scrub finche' si tiene, Scan " + juce::String(r.get("scan"), 2)); during = nullptr; r.set("scrubmode", 0); drag({ 700, 519 }, { 800, 519 }); check(r.get("scrub") > .5f && std::abs(r.get("scan") - .795f) < .02f, "striscia piccola con Latch: Scrub resta acceso, Scan " + juce::String(r.get("scan"), 2)); r.set("scrub", 0);
	click(874 + 5 * 35.5f + 15, 480); check(r.p.snapshots.isFull(5), "clic su uno snapshot vuoto memorizza"); drag({ 1067, 480 }, { 1067, 480 }, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota"); r.set("warp", .9f); click(890, 480); check(std::abs(r.get("warp") - .5f) < .001f && r.p.snapshots.current() == 0, "clic su uno snapshot pieno richiama"); r.run(48000 * 5, 480);
	auto scene = [&](const char* n, const Set& s, double t = 1.1) { for (auto& [k, v] : s) r.set(k, v); r.live(t); shot(n); };
	scene("sp_scrub.png", { { "scan", .4f }, { "speed", .5f }, { "scrub", 1 }, { "position", .5f }, { "pitch", 5 } }, 2.4); scene("sp_glitch.png", { { "scrub", 0 }, { "glitch", 1 }, { "quant", .25f }, { "warp", .7f } }); scene("sp_freeze.png", { { "glitch", 0 }, { "quant", .5f }, { "warp", .5f }, { "pitch", -12 }, { "position", 0 }, { "freeze", 1 } });
	e->setSize(1800, 1080); r.live(.2); shot("sp_big.png"); e->setSize(720, 432); shot("sp_small.png");
}

int main(int c, char** a)
{
	if (c < 3) return 2; std::setvbuf(stdout, nullptr, _IONBF, 0); juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]); const juce::File dir { juce::String(a[2]) };
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else if (part == "ui") ui(dir);
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
