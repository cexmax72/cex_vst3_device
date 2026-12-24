// Prove di Cex Granular senza DAW. Uso: granular_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro il nucleo (gia' confrontato con Max)
//   use    Freeze, Peak, grani a tempo, scale, Reverse, WAV, stato, Lo-fi, cambi, ritardo, snapshot
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/granular/Processor.h"
#include "../plugins/granular/Editor.h"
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
	GranularProcessor p; Head h; double sr; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR; std::function<float(juce::int64, int)> gen;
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

using cexgran::Engine; using State = cexgran::State;
static float sine(juce::int64 i, double f, double sr, float a = .3f) { return a * (float) std::sin(kTau * f * (double) i / sr); }
static bool near(double a, double b, double t = .01) { return std::abs(a / b - 1) < t; }
static juce::File wav(const juce::File& dir, const char* n, double sr, int len, std::function<float(int, int)> f)
{
	auto file = dir.getChildFile(n); file.deleteFile(); juce::AudioBuffer<float> b(2, len); for (int c = 0; c < 2; ++c) for (int i = 0; i < len; ++i) b.setSample(c, i, f(i, c)); std::unique_ptr<juce::OutputStream> o = std::make_unique<juce::FileOutputStream>(file); juce::WavAudioFormat w; if (auto x = w.createWriterFor(o, juce::AudioFormatWriterOptions().withSampleRate(sr).withNumChannels(2).withBitsPerSample(24))) x->writeFromAudioSampleBuffer(b, 0, len); return file;
}
static std::vector<float> readWav(const juce::File& f, double* sr = nullptr) { juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r(m.createReaderFor(f)); if (! r) return {}; juce::AudioBuffer<float> b(2, (int) r->lengthInSamples); r->read(&b, 0, b.getNumSamples(), 0, true, true); if (sr) *sr = r->sampleRate; return { b.getReadPointer(0), b.getReadPointer(0) + b.getNumSamples() }; }

static void dsp()
{
	struct Case { const char* name; Set set; }; constexpr int len = 44100 * 4 / 64 * 64, stop = 44100 * 3 / 64 * 64;
	const std::vector<Case> cs { { "Granular, partenza", {} }, { "Granular, regolari, Ramps e Reverse", { { "density", .2f }, { "window", 1 }, { "reverse", .5f }, { "pitch", 7 }, { "texture", .3f }, { "size", .8f }, { "level", -4 }, { "input", 5 } } }, { "Stretch", { { "mode", 1 }, { "pitch", -5 }, { "position", .5f } } }, { "Looping", { { "mode", 2 }, { "position", .1f }, { "density", .3f }, { "feedback", .5f } } }, { "Spectral", { { "mode", 3 }, { "size", .7f }, { "drywet", 1 } } }, { "Granular, Lo-fi", { { "lofi", 1 }, { "drywet", .5f } } }, { "Stretch, Lo-fi", { { "mode", 1 }, { "lofi", 1 } } } };
	std::vector<juce::String> out(cs.size()); std::vector<char> good(cs.size(), 1); std::vector<std::thread> th;
	for (size_t z = 0; z < cs.size(); ++z) th.emplace_back([&, z] { for (const int block : { 64, 777 }) {
		const auto& c = cs[z]; Rig r(44100, 1024, c.set); const bool hold = block == 64; r.run(stop, block); if (hold) r.set("freeze", 1); r.run(len - stop, block); auto g = [&r](const char* i) { return (float) r.get(i); };
		// riferimento scritto a parte, con il nucleo che miscela da solo come nel device; in comune c'e' solo il nucleo
		const int sm = (int) (4000 * 44100. * .002) + 128, lg = sm + 65536; std::vector<double> a((size_t) lg / 8 + 1), b((size_t) sm / 8 + 1); auto k = std::make_unique<grainlib::GranularProcessor>(); juce::uint32 seed = 0x21; grainlib::Random::state_ = &seed; std::memset((void*) k.get(), 0, sizeof(*k)); k->Init(a.data(), (size_t) lg, b.data(), (size_t) sm); k->set_sample_rate(44100); k->set_num_channels(2); k->set_low_fidelity(g("lofi") > .5f); k->set_playback_mode((grainlib::PlaybackMode) (int) g("mode")); k->Prepare();
		auto* p = k->mutable_parameters(); p->position = g("position"); p->size = g("size"); p->pitch = g("pitch"); p->density = g("density"); p->texture = g("texture"); p->dry_wet = g("drywet"); p->stereo_spread = g("spread"); p->feedback = g("feedback"); p->reverb = g("reverb"); p->granular.reverse = g("reverse"); p->granular.ramps = g("window") > .5f; p->trigger = false;
		const double gi = std::pow(10, g("input") / 20), lv = Engine::kUnity * std::pow(10, g("level") / 20); double se = 0, ss = 0; grainlib::FloatFrame x[32], y[32];
		for (int i = 0; i + 64 <= len; i += 32) { p->freeze = hold && i >= stop; for (int j = 0; j < 32; ++j) x[j] = { (float) (r.gen(i + j, 0) * gi), (float) (r.gen(i + j, 1) * gi) }; k->Process(x, y, 32); k->Prepare(); if (i >= 4416) for (int j = 0; j < 32; ++j) { const double e = y[j].l * lv - r.outL[(size_t) (i + 31 + j)], f = y[j].r * lv - r.outR[(size_t) (i + 31 + j)]; se += e * e + f * f; ss += y[j].l * y[j].l * lv * lv + y[j].r * y[j].r * lv * lv; } }
		const double db = 10 * std::log10(se / ss + 1e-30); if (! (db < -75 && ss > .5)) good[z] = 0; out[z] << "  " << num(db, 0) << " dB (blocchi da " << block << (hold ? ", con Freeze" : "") << ")";
	} });
	for (auto& t : th) t.join(); for (size_t z = 0; z < cs.size(); ++z) check(good[z] != 0, juce::String(cs[z].name) + ", differenza dal nucleo:" + out[z]);
}

static void use(const juce::File& dir)
{
	auto rig = [](const Set& v, double sr = 48000) { Set a { { "drywet", 1 }, { "reverb", 0 }, { "spread", 0 }, { "feedback", 0 } }; a.insert(a.end(), v.begin(), v.end()); return std::make_unique<Rig>(sr, 480, a); }; auto silent = [](juce::int64, int) { return 0.0f; };
	auto end = [](Rig& r) { return (double) r.outL.size() / r.sr; }; auto last = [&](Rig& r, double len) { return r.rms(end(r) - len, end(r)); };
	// Freeze in ogni modo
	for (int m = 0; m < 4; ++m) for (const float lo : { 0.f, 1.f }) { auto r = rig({ { "mode", (float) m }, { "lofi", lo }, { "position", .1f }, { "density", m == 2 ? 0.f : .8f }, { "size", .5f } }); r->gen = [](juce::int64 i, int c) { return .2f * noise(i, c); }; r->run(48000 * 4, 480); r->set("freeze", 1); r->run(4800, 480); r->gen = silent; r->run(48000 * 6, 480); const double v = last(*r, 2); r->set("freeze", 0); r->run(48000 * 17, 480); check(v > .003 && last(*r, .5) < 1e-4, juce::String("Freeze, modo ") + juce::String(m) + (lo > 0 ? " Lo-fi" : "") + ": il suono resta (" + num(v, 4) + ") e poi si svuota (" + num(last(*r, .5), 6) + ")"); }
	{ auto r = rig({ { "freeze", 1 } }); r->run(48000, 480); const auto a = r->p.getView().state; r->run(48000 * 4, 480); check(a == State::Refilling && r->p.getView().state == State::Frozen, "Freeze gia' acceso all'avvio: prima registra, poi ferma"); }
	{ auto r = rig({ { "peak", 1 }, { "density", 0 } }); r->gen = [](juce::int64 i, int c) { return (i % 96000) >= 72000 && (i % 96000) < 73000 ? .5f * noise(i, c) : .002f * noise(i, c); }; r->run(48000, 480); r->set("freeze", 1); r->run(19200, 480); const auto a = r->p.getView().state; r->run(14400, 480); const auto b = r->p.getView().state; r->set("freeze", 0); r->run(480, 480); r->gen = silent; r->run(48000, 480); r->set("freeze", 1); r->run(24000, 480); const auto c = r->p.getView().state; r->run(28800, 480); check(a == State::WaitingHit && b == State::Frozen && c == State::WaitingHit && r->p.getView().state == State::Frozen, "Peak: aspetta il colpo, o al massimo un secondo"); }
	// grani a tempo
	for (const auto& [k, want] : { std::pair { 1, 8 }, { 2, 16 }, { 3, 32 }, { 4, 64 } }) for (const int block : { 64, 700 }) { auto r = rig({ { "sync", (float) k }, { "density", .5f } }); r->run(48000 * 4, block); const int n = (int) r->p.triggers(); check(std::abs(n - want) <= 1, "grani a tempo, valore " + juce::String(k) + ", blocchi da " + juce::String(block) + ": " + juce::String(n) + " in 8 quarti"); }
	{ auto r = rig({ { "sync", 2 }, { "density", .5f } }); r->h.play = false; r->gen = [](juce::int64 i, int c) { return .2f * noise(i, c); }; r->run(96000, 480); const bool none = r->p.triggers() == 0 && last(*r, .5) < 1e-6; r->set("trig", 1); r->run(480, 480); r->set("trig", 0); r->run(4800, 480); check(none && r->p.triggers() == 1 && last(*r, .1) > 1e-4, "trasporto fermo: nessun grano; Trig ne suona uno"); }
	for (const auto& [sc, mask, nm] : { std::tuple { 0, 4095, "Off" }, { 1, 0b101010110101, "Major" }, { 2, 0b010110101101, "Minor" }, { 3, 0b010010101001, "Penta" }, { 4, 0b10000001, "Fifths" }, { 5, 1, "Octave" } }) {
		auto r = rig({ { "sync", 4 }, { "density", .5f }, { "size", .3f }, { "rndpitch", 24 }, { "scale", (float) sc } }); std::set<int> seen; bool ok = true; const double g = Engine::grainSamples(.3);
		for (int i = 0; i < 1200; ++i) { r->run(480, 480); for (const auto& q : r->p.getView().grain) if (q.on) { const double st = 12 * std::log2((q.from - q.to) * 48000 / g); const int n = (int) std::lround(st); if (std::abs(st - n) > .05 && st < 23) ok = false; if (n < 22) { seen.insert(n); if (! (mask >> (((n % 12) + 12) % 12) & 1)) ok = false; } } }
		check(ok && *seen.begin() < -10 && *seen.rbegin() > 10 && (sc || seen.size() > 25), juce::String("Rnd Pitch, scala ") + nm + ": " + juce::String((int) seen.size()) + " altezze, da " + juce::String(*seen.begin()) + " a " + juce::String(*seen.rbegin()));
	}
	{ auto r = rig({ { "sync", 3 }, { "density", .5f }, { "position", .5f }, { "rndpos", .5f }, { "reverse", 1 } }); r->run(48000 * 4, 480); float lo = 9, hi = 0; bool rev = true; for (int i = 0; i < 800; ++i) { r->run(480, 480); for (const auto& q : r->p.getView().grain) if (q.on && q.at < .2f) { lo = juce::jmin(lo, q.from); hi = juce::jmax(hi, q.from); rev = rev && q.reverse; } } check(rev && lo < .6f && hi > 3.4f && hi < 4.1f, "Rnd Pos: da " + num(lo, 2) + " a " + num(hi, 2) + " s, tutti al contrario"); }
	// Looping: il ritardo disegnato e' quello che si sente
	for (const double sr : { 44100.0, 96000.0, 192000.0 }) { auto r = rig({ { "mode", 2 }, { "position", .05f }, { "density", 0 }, { "size", 0 } }, sr); r->gen = silent; r->run((int) sr * 10, 480); const auto n0 = r->n; r->gen = [n0](juce::int64 i, int) { return i == n0 ? .5f : 0.0f; }; const float d = r->p.getView().delay; r->run((int) (sr * .5), 480); size_t at = 0; float b = 0; for (size_t i = (size_t) n0; i < r->outL.size(); ++i) if (std::abs(r->outL[i]) > b) { b = std::abs(r->outL[i]); at = i; } const double got = ((double) at - (double) n0 - r->p.getLatencySamples()) / sr; check(b > .02f && std::abs(got - d) < .002, "ritardo di Looping a " + num(sr / 1000, 0) + " kHz, disegnato/misurato: " + num(d * 1000, 1) + "/" + num(got * 1000, 1) + " ms"); }
	{ auto r = rig({ { "mode", 2 }, { "sync", 2 }, { "density", 0 } }); r->run(48000 * 3, 480); const auto v = r->p.getView(); r->set("sync", 0); r->run(480, 480); check(v.tapped && ! r->p.getView().tapped, "Looping a tempo: aggancia il valore di nota, e Free lo lascia"); }
	// file
	const int four = 48000 * 4; const auto tone220 = wav(dir, "gr_tone.wav", 48000, four, [](int i, int) { return sine(i, 220, 48000); }), shorty = wav(dir, "gr_short.wav", 44100, 11025, [](int i, int) { return sine(i, 440, 44100); }), tiny = wav(dir, "gr_tiny.wav", 48000, 100, [](int, int) { return 0.f; }), other = dir.getChildFile("gr_saved.wav");
	for (const double sr : { 44100.0, 96000.0 }) for (int m = 0; m < 3; ++m) { auto r = rig({ { "mode", (float) m }, { "density", m == 2 ? 0.f : .3f }, { "size", .9f }, { "pitch", m == 1 ? 0.f : 12.f } }, sr); r->gen = silent; r->run(4800, 480); const auto e = r->p.loadSound(tone220); r->run((int) sr * 3, 480); const double f = loudest(r->outL, sr, 1.5, .5, 150, 600), want = m == 1 ? 220 : 440; check(e.isEmpty() && r->get("freeze") > .5f && r->p.soundName() == "gr_tone.wav" && last(*r, 1) > .02 && near(f, want, .012), "WAV caricato a " + num(sr / 1000, 0) + " kHz, modo " + juce::String(m) + ": suona " + num(f, 1) + " Hz"); }
	{
		auto r = rig({}); r->gen = silent; check(r->p.loadSound(tiny) == "Too short" && r->p.loadSound(dir.getChildFile("manca.wav")) == "Cannot read" && r->p.saveSound(other) == "Freeze first" && r->get("freeze") < .5f, "file corto o assente, Save senza Freeze: lo dice"); r->set("mode", 3); check(r->p.loadSound(tone220) == "Not in Spectral", "niente file in Spectral"); r->set("mode", 0); r->set("lofi", 1); check(r->p.loadSound(tone220) == "Not in Lo-fi", "niente file in Lo-fi"); r->set("lofi", 0);
		r->p.loadSound(tone220); r->run(48000, 480); check(r->p.saveSound(other).isEmpty(), "memoria salvata in un WAV"); double sr = 0; const auto y = readWav(other, &sr); double e = 0; const int lag = four - (int) y.size(); for (size_t i = (size_t) -lag + 100; i + 100 < y.size(); ++i) e = juce::jmax(e, (double) std::abs(y[i] - sine((juce::int64) i + lag, 220, 48000))); check(sr == 48000 && std::abs(lag) < 200 && e < 1e-4, "WAV salvato uguale a quello caricato (" + juce::String((int) y.size()) + " campioni, scarto " + num(e, 6) + ")");
		// stato in un'altra istanza, anche a un'altra frequenza
		r->set("pitch", 12); juce::MemoryBlock m; r->p.getStateInformation(m); for (const double q : { 48000.0, 96000.0 }) for (const bool late : { false, true }) { auto z = std::make_unique<GranularProcessor>(); if (late) z->prepareToPlay(q, 480); z->setStateInformation(m.getData(), (int) m.getSize()); if (! late) z->prepareToPlay(q, 480); juce::AudioBuffer<float> b(2, 480); juce::MidiBuffer mm; std::vector<float> o; for (int i = 0; i < (int) q * 2 / 480; ++i) { b.clear(); z->processBlock(b, mm); o.insert(o.end(), b.getReadPointer(0), b.getReadPointer(0) + 480); } const double f = loudest(o, q, 1, .5, 150, 600); check(near(f, 440, .012) && z->soundName() == "gr_saved.wav", "stato con il suono, " + num(q / 1000, 0) + " kHz" + (late ? ", gia' in funzione" : "") + ": " + num(f, 1) + " Hz"); juce::MemoryBlock m2; z->getStateInformation(m2); if (q == 48000) check(m == m2, "stato riscritto identico (" + num((double) m.getSize() / 1024, 0) + " kB)"); }
		r->p.prepareToPlay(48000, 480); r->run(48000, 480); check(r->p.getView().state == State::Frozen && last(*r, .5) > .02, "la DAW riprepara il plug-in: il suono fermo resta");
		for (const auto& [id, nm] : { std::pair { "lofi", "Lo-fi" }, { "mode", "Spectral" } }) { r->set(id, id[0] == 'm' ? 3.f : 1.f); r->run(48000, 480); juce::MemoryBlock q; r->p.getStateInformation(q); const bool kept = q.getSize() > 50000; r->set(id, 0); r->run(24000, 480); r->p.saveSound(other); const auto w = readWav(other); double d = 0; for (size_t i = 0; i < juce::jmin(w.size(), y.size()); ++i) d = juce::jmax(d, (double) std::abs(w[i] - y[i])); check(kept && w.size() == y.size() && d < 1e-4, juce::String("andata e ritorno da ") + nm + ": il suono fermo torna"); }
		r->set("freeze", 0); r->live(.6); check(r->p.soundName().isEmpty() && r->p.getView().state == State::Recording, "Freeze spento: si registra di nuovo e il file si dimentica"); r->p.loadSound(shorty); r->run(4800, 480); r->p.saveSound(other); const auto w = readWav(other); double d = 0; const int per = 12000; for (size_t i = 0; i + per < w.size(); ++i) d = juce::jmax(d, (double) std::abs(w[i] - w[i + per])); check(d < 1e-4 && w.size() > 190000, "file corto a 44,1 kHz: ripetuto fino a riempire la memoria");
	}
	{ auto r = rig({ { "density", .3f } }); r->run(48000 * 4, 480); r->set("freeze", 1); r->run(4800, 480); r->p.saveSound(other); const auto y = readWav(other); const auto n = (juce::int64) 48000 * 4 - 1; double e = 0; for (int i = 4000; i < 40000; ++i) { const auto k = y.size() - 1 - (size_t) i; double best = 9; for (int j = -40; j < 41; ++j) best = juce::jmin(best, (double) std::abs(y[k] - r->gen(n - i + j, 0))); e = juce::jmax(e, best); } check(e < .02, "Save di un suono registrato: la fine e' il momento di Freeze"); }
	// un cambio non deve fare uno scatto piu' forte del suono che c'e'
	for (const auto& [id, a, b] : { std::tuple { "mode", 0.f, 1.f }, { "mode", 1.f, 2.f }, { "mode", 0.f, 3.f }, { "mode", 3.f, 0.f }, { "lofi", 0.f, 1.f }, { "lofi", 1.f, 0.f }, { "position", 0.f, .5f }, { "size", .3f, .8f }, { "level", -24.f, 6.f }, { "drywet", 0.f, 1.f }, { "input", -18.f, 6.f }, { "texture", .2f, .9f } }) {
		Rig r(48000, 480, { { "density", .9f }, { "size", .7f } }); r.set(id, a); r.gen = [](juce::int64 i, int) { return .05f * (float) std::sin(kTau * 100 * (double) i / 48000); }; r.run(48000 * 5, 480); r.set(id, b); r.run(48000 * 2, 480);
		double j = 0, k = 1e-4; for (size_t i = 48000 * 2; i < 48000 * 7 - 10; ++i) { const double d = std::abs((double) r.outL[i + 1] - 2 * r.outL[i] + r.outL[i - 1]); if (i > 239900 && i < 243000) j = juce::jmax(j, d); else k = juce::jmax(k, d); } check(j < .01 + 3 * k, juce::String("cambio di ") + id + " da " + juce::String(a, 1) + " a " + juce::String(b, 1) + " senza scatti (" + juce::String(j, 5) + " contro " + juce::String(k, 5) + ")");
	}
	for (const double sr : { 44100.0, 96000.0, 192000.0 }) { Rig r(sr, 480, { { "drywet", 0 } }); r.gen = [](juce::int64 i, int c) { return .01f * noise(i, c); }; r.run((int) sr / 2, 333); const int d = r.p.getLatencySamples(); double e = 0; for (int i = d; i < (int) sr / 2; ++i) e = juce::jmax(e, (double) std::abs(r.outR[(size_t) i] - r.gen(i - d, 1))); check(e < 4e-6 && d > 0, "Dry/Wet a 0 a " + num(sr / 1000, 0) + " kHz: esce il suono com'era, col ritardo dichiarato di " + juce::String(d) + " campioni (scarto " + num(e, 8) + ")"); }
	{ GranularProcessor p; auto l = p.getBusesLayout(); l.inputBuses.getReference(0) = juce::AudioChannelSet::mono(); check(p.setBusesLayout(l), "ingresso mono accettato"); p.prepareToPlay(48000, 256); juce::AudioBuffer<float> b(2, 256); juce::MidiBuffer m; float e = 0; for (int k = 0; k < 400; ++k) { for (int i = 0; i < 256; ++i) { b.setSample(0, i, .2f * noise(k * 256 + i)); b.setSample(1, i, 5); } p.processBlock(b, m); e = juce::jmax(e, b.getMagnitude(1, 0, 256)); } check(e > .02f && e < 1.6f, "ingresso mono: esce da due canali (" + num(e, 2) + ")"); }
	{
		Rig r(48000, 480); r.set("mode", 1); r.set("pitch", 7); r.set("scale", 3); r.p.snapshots.store(3); r.set("mode", 0); r.set("pitch", 0); r.set("scale", 0); r.set("freeze", 1); r.p.snapshots.recall(3); check(r.get("mode") == 1 && std::abs(r.get("pitch") - 7) < .01f && r.get("scale") == 3 && r.get("freeze") > .5f, "snapshot 4: valori ripresi, Freeze resta fuori"); r.set("freeze", 0); juce::MemoryBlock m; r.p.getStateInformation(m); check(m.getSize() < 20000, "senza Freeze lo stato e' piccolo"); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0) && z.get("mode") == 1, "stato e snapshot in un'altra istanza"); z.p.setStateInformation("spazzatura", 10); check(z.get("mode") == 1, "stato illeggibile ignorato");
		for (const auto& [id, t, v] : { std::tuple { "pitch", "-7 st", -7.f }, { "pitch", "2.5", 2.5f }, { "position", "40%", .4f }, { "rndpitch", "12", 12.f }, { "input", "-6 dB", -6.f } }) { auto* q = r.p.apvts.getParameter(id); check(std::abs(q->convertFrom0to1(q->getValueForText(t)) - v) < .01f, juce::String("valore scritto a mano: ") + t); }
	}
}

static void stress()
{
	const double rates[] { 44100, 48000, 96000, 192000 }; juce::String out[4]; bool good[4]; std::vector<std::thread> th;
	for (int z = 0; z < 4; ++z) th.emplace_back([&, z] {
		const double sr = rates[z]; juce::Random q(7 + z); auto e = std::make_unique<Engine>(); e->prepare(sr); float pk = 0; bool nan = false; juce::int64 n = 0; std::vector<float> l(4096), r(4096); double ppq = 0; cexgran::Clip clip; clip.l.assign((size_t) e->memory(), 20000); clip.r = clip.l; int modes = 0, lofi = 0;
		for (int i = 0; i < 240; ++i) {
			auto u = [&] { return q.nextInt(4) == 0 ? (double) q.nextInt(2) : q.nextDouble(); }; cexgran::Settings s; s.position = u(); s.size = u(); s.pitch = u() * 48 - 24; s.density = u(); s.texture = u(); s.reverse = u(); s.rndPos = u(); s.rndPitch = u() * 24; s.input = u() * 36 - 18; s.feedback = u(); s.spread = u(); s.reverb = u(); s.mix = u(); s.level = u() * 30 - 24;
			if (i % 4 == 0) { modes = q.nextInt(4); lofi = q.nextInt(3) == 0; } s.mode = modes; s.lofi = lofi; s.sync = q.nextInt(5); s.scale = q.nextInt(6); s.ramps = q.nextBool(); s.freeze = q.nextBool(); s.peak = q.nextInt(4) == 0; if (q.nextInt(8) == 0) e->take(clip);
			for (int k = (int) (sr * .15); k > 0;) { const int m = juce::jmin(k, 1 + q.nextInt(700)); if (q.nextInt(6) == 0) e->trigger(); for (int j = 0; j < m; ++j, ++n) { l[(size_t) j] = .5f * noise(n, 0); r[(size_t) j] = .5f * noise(n, 1); } e->set(s); e->process(l.data(), r.data(), m, { 120, ppq, q.nextInt(5) > 0 }); ppq += m / sr * 2; k -= m; for (int j = 0; j < m; ++j) { if (! std::isfinite(l[(size_t) j] + r[(size_t) j])) nan = true; pk = juce::jmax(pk, std::abs(l[(size_t) j]), std::abs(r[(size_t) j])); } }
		}
		good[z] = ! nan && pk < 7; out[z] = juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + (nan ? "  NaN!" : "");
	});
	for (auto& t : th) t.join(); for (int z = 0; z < 4; ++z) check(good[z], out[z]);
	for (const double sr : { 48000.0, 192000.0 }) for (const auto& [name, set] : { std::pair<const char*, Set> { "Granular", {} }, { "Granular, tutti i grani", { { "density", 1 }, { "size", 1 } } }, { "Stretch", { { "mode", 1 } } }, { "Looping", { { "mode", 2 } } }, { "Spectral", { { "mode", 3 } } }, { "Granular Lo-fi", { { "lofi", 1 }, { "density", 1 } } } })
		{ Rig r(sr, 256, set); r.run((int) sr / 2, 256); r.outL.reserve((size_t) sr * 3); r.outR.reserve((size_t) sr * 3); const auto t = juce::Time::getHighResolutionTicks(); r.run((int) sr, 256); const double c = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 100; check(c < 30, juce::String(name) + ", " + juce::String(sr / 1000, 0) + " kHz: CPU " + juce::String(c, 1) + "% di un core"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 480, { { "density", .74f }, { "size", .62f } }); r.gen = [](juce::int64 i, int c) { const double t = std::fmod((double) i / 48000, .5); const int k = (int) (i / 24000) % 4; return (float) ((k == 3 ? .25 : .6) * noise(i, c) * std::exp(-t * 14)) + sine(i, 110, 48000, .08f); };
	for (int i : { 0, 1, 3, 2 }) r.p.snapshots.store(i); r.run(48000 * 4, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor()); check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true); auto* target = dynamic_cast<juce::FileDragAndDropTarget*>(e.get());
	auto shot = [&](const char* n) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, 1); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(1.1); shot("gr_granular.png"); double ms = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 36, 54, 1128, 372 }, false, 1.0f); ms += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(ms < 25, "disegno dello schermo: " + juce::String(ms, 1) + " ms (in software)");
	auto mouse = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(mouse, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };
	auto drag = [&](juce::Point<float> a, juce::Point<float> b, int mods = kLeft) { auto* c = e->getComponentAt(a); if (c == nullptr) return; const auto s = c->getLocalPoint(e.get(), a), d = c->getLocalPoint(e.get(), b); c->mouseDown(ev(c, s, s, mods)); if (a != b) c->mouseDrag(ev(c, d, s, mods)); c->mouseUp(ev(c, d, s, mods)); };
	struct K { const char* id; float x; }; r.set("rndpitch", 5); r.live(.1);
	for (const auto& k : { K { "position", 80 }, { "size", 164 }, { "pitch", 248 }, { "density", 332 }, { "texture", 416 }, { "reverse", 537 }, { "rndpos", 653 }, { "rndpitch", 724 }, { "scale", 795 }, { "input", 874 }, { "feedback", 926 }, { "spread", 978 }, { "reverb", 1030 }, { "drywet", 1082 }, { "level", 1134 } }) { auto* p = r.p.apvts.getParameter(k.id); const float was = p->getValue(); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag({ k.x, 592 }, { k.x, 520 }); const float b = p->getValue(); check(std::abs(b - a - .4f) < .11f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); p->setValueNotifyingHost(was); }
	auto click = [&](float x, float y) { drag({ x, y }, { x, y }); };
	for (int i = 4; i >= 0; --i) { click(151 + 65.f * (float) i, 514); check(r.get("sync") == (float) i, "tasto Sync " + juce::String(i)); } for (int i = 3; i >= 0; --i) { click(95 + 102.f * (float) i, 480); check(r.get("mode") == (float) i, "tasto modo " + juce::String(i)); } click(567, 480); check(r.get("window") > .5f, "tasto Ramps"); click(506, 480); check(r.get("window") < .5f, "tasto Round");
	for (const auto& [id, x] : { std::pair { "freeze", 654.f }, { "peak", 723.f }, { "lofi", 792.f } }) { click(x, 480); const bool a = r.get(id) > .5f; click(x, 480); check(a && r.get(id) < .5f, juce::String("tasto ") + id + ": si accende e si spegne"); }
	const auto t0 = r.p.triggers(); click(79, 514); r.live(.1); check(r.p.triggers() == t0 + 1 && r.get("trig") < .5f, "tasto Trig: un grano");
	// punti sullo schermo
	auto V = [&] { return r.p.getView(); }; r.set("position", .25f); r.set("size", .5f); r.live(.2); const double g = Engine::grainSamples(.5) / 48000, avail = V().seconds - 2 * g; auto X = [&](double ago) { return 84 + 1032 * (float) (ago / V().seconds); }; constexpr float yb = 66 + 272 - 42 - 13;
	drag({ X(.25 * avail), yb }, { X(.6 * avail), yb }); check(std::abs(r.get("position") - .6f) < .01f, "punto trascinato: Position " + num(r.get("position") * 100, 0) + "%"); r.live(.1); drag({ X(.6 * avail + g), yb }, { X(.6 * avail + 3 * g), yb }); check(near(Engine::grainSamples(r.get("size")) / 48000, 3 * g, .06), "fine della staffa: Size tre volte piu' lungo"); r.live(.1); drag({ 900, 200 }, { 300, 200 }); check(std::abs(r.get("position") - .6f) < .01f, "lontano dai punti non succede niente");
	click(854 + 5 * 37.6f + 15, 480); check(r.p.snapshots.isFull(5), "clic su uno snapshot vuoto memorizza"); drag({ 1057, 480 }, { 1057, 480 }, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota"); r.set("mode", 2); click(870, 480); check(r.get("mode") == 0 && r.p.snapshots.current() == 0, "clic su uno snapshot pieno richiama");
	auto scene = [&](const char* n, const Set& s, double run = 1) { for (auto& [k, v] : s) r.set(k, v); r.run((int) (48000 * run), 480); r.live(1.1); shot(n); };
	scene("gr_dense.png", { { "density", .9f }, { "size", .8f }, { "reverse", .4f }, { "window", 1 }, { "texture", .4f }, { "pitch", 5 }, { "spread", 1 } }); scene("gr_tempo.png", { { "density", .5f }, { "sync", 3 }, { "rndpos", .3f }, { "rndpitch", 12 }, { "scale", 3 }, { "position", .5f }, { "pitch", 0 } }); scene("gr_stretch.png", { { "mode", 1 }, { "sync", 0 }, { "size", .9f }, { "position", .4f } }); scene("gr_delay.png", { { "mode", 2 }, { "position", .15f }, { "density", .1f } }, 6); scene("gr_loop.png", { { "freeze", 1 }, { "size", .6f }, { "position", .3f } }, 4);
	scene("gr_spectral.png", { { "freeze", 0 }, { "mode", 3 }, { "position", .45f }, { "size", .5f }, { "texture", .5f } }, 3); { auto* c = e->getComponentAt(juce::Point<float>(1102, 200)); r.set("position", 0); r.live(.1); const float rows = (float) V().frames, y0 = 66 + 56 + 256.f / rows - 4; std::printf("     spettri in memoria: %g\n", rows); drag({ 1102, y0 }, { 1102, y0 + 256.f * (rows - 1) / rows * .4f }); check(c != nullptr && std::abs(r.get("position") - .4f) < .01f, "Spectral: il punto muove Position in verticale"); }
	scene("gr_lofi.png", { { "mode", 0 }, { "lofi", 1 }, { "density", .8f }, { "size", .7f }, { "rndpos", 0 }, { "window", 0 } }, 8); r.set("lofi", 0); r.run(48000, 480);
	const auto f = wav(dir, "pad.wav", 48000, 48000 * 3, [](int i, int c) { return (float) std::sin(3.14159 * i / 144000.) * (sine(i, 220 + c, 48000, .3f) + sine(i, 331, 48000, .2f)); }); check(target != nullptr && target->isInterestedInFileDrag({ f.getFullPathName() }) && ! target->isInterestedInFileDrag({ "a.txt" }), "accetta file audio e non altro"); target->fileDragEnter({ f.getFullPathName() }, 10, 10); shot("gr_drop.png"); target->filesDropped({ f.getFullPathName() }, 10, 10); r.live(.3); check(r.get("freeze") > .5f && r.p.soundName() == "pad.wav" && V().state == State::Frozen, "file lasciato sulla finestra: memoria piena e ferma");
	scene("gr_file.png", { { "density", .25f }, { "size", .8f }, { "texture", .7f }, { "reverse", 0 } }); e->setSize(1800, 1080); r.live(.2); shot("gr_big.png"); e->setSize(720, 432); shot("gr_small.png");
}

int main(int c, char** a)
{
	if (c < 3) return 2; juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]); const juce::File dir { juce::String(a[2]) };
	if (part == "dsp") dsp(); else if (part == "use") use(dir); else if (part == "stress") stress(); else if (part == "ui") ui(dir);
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
