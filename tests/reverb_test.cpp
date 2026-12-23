// Prove di Cex Reverb senza DAW. Uso: reverb_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro i motori (gia' confrontati con Max)
//   fall   la durata disegnata sullo schermo contro la coda misurata
//   use    Freeze, Pre-Delay a tempo, Duck, Width, cambio di modello, snapshot, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/reverb/Processor.h"
#include "../plugins/reverb/Editor.h"
#include <cstdio>
#include <thread>
static int bad = 0; static constexpr int kLeft = juce::ModifierKeys::leftButtonModifier;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
struct Head : juce::AudioPlayHead {
	double ppq = 0, bpm = 120; bool play = true;
	juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(play); return i; }
};
using Set = std::vector<std::pair<const char*, float>>;
struct Rig {
	ReverbProcessor p; Head h; double sr, ppq0 = 0; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR; float amp = 1; std::function<float(juce::int64, int)> gen;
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

// rumore per i primi 'on' secondi, poi silenzio
static std::function<float(juce::int64, int)> burst(double sr, double on, float amp = .3f) { return [=](juce::int64 i, int c) { if ((double) i >= on * sr) return 0.0f; juce::uint32 z = (juce::uint32) i * 2654435761u + (juce::uint32) c * 77777u; z ^= z >> 15; z *= 2246822519u; z ^= z >> 13; z *= 3266489917u; z ^= z >> 16; return amp * (float) ((double) z / 2147483648.0 - 1); }; }

static void dsp()
{
	struct Case { const char* name; Set set; }; constexpr int len = 44100 * 3;
	const std::vector<Case> cs { { "Classic, partenza", {} }, { "Classic, Input, Width, Duck e Level", { { "input", 5 }, { "width", 1.6f }, { "duck", .7f }, { "level", -4 }, { "drywet", .8f }, { "time", .9f }, { "damping", .1f }, { "predelay", 40 } } }, { "Space, Pitch +7 e Tone", { { "model", 1 }, { "pitch", 7 }, { "tone", .3f }, { "size", .9f }, { "drywet", 1 }, { "modamt", 0 } } }, { "Space, Pre-Delay 1/8D", { { "model", 1 }, { "sync", 1 }, { "prediv", 6 }, { "modamt", 0 }, { "duck", 1 }, { "time", .8f } } } };
	for (const auto& c : cs) for (const int block : { 64, 777 }) {
		Rig r(44100, 1024, c.set); r.run(len, block); auto g = [&r](const char* i) { return (double) r.get(i); };
		// riferimento scritto a parte, con lo schema del device M4L: solo i tre motori sono in comune
		plate::Engine pl; pl.prepare(44100); pl.set(g("time"), g("diffusion"), g("damping"), g("lowcut"), g("modrate"), false); pl.jumpDiffusion(); PreDelayEngine pd; pd.prepare(44100); pd.set(0, g("sync") > .5 ? .75 * 500 : g("predelay")); SpaceEngine sp; sp.prepare(44100);
		const std::pair<const char*, int> ids[] { { "model", SpaceEngine::p_model }, { "size", SpaceEngine::p_size }, { "pitch", SpaceEngine::p_pitch }, { "tone", SpaceEngine::p_tone }, { "modamt", SpaceEngine::p_modamt }, { "modrate", SpaceEngine::p_modrate }, { "time", SpaceEngine::p_time }, { "diffusion", SpaceEngine::p_diff }, { "damping", SpaceEngine::p_damp }, { "lowcut", SpaceEngine::p_lowcut } }; for (const auto& [n, k] : ids) sp.set(k, g(n)); sp.m_sz = .05 + .94 * g("size");
		double e = 0, se = 0, ss = 0; const double gi = std::pow(10, g("input") / 20), lv = std::pow(10, g("level") / 20), mix = g("drywet"), wd = g("width");
		for (int i = 0; i < len; ++i) {
			const double x[] { r.in(i, 0), r.in(i, 1) }, a = std::abs(x[0]) + std::abs(x[1]); e += (a - e) / (a > e ? 220 : 8820); double z[] { x[0] * gi, x[1] * gi }, d[2], q[4], w[2]; pd.tick(z, d); q[0] = d[0]; q[1] = d[1]; pl.tick(d[0], d[1], q[2], q[3]); sp.tick(q, w);
			const double k = 1 - juce::jmin(1.0, e * 4) * g("duck"), o[] { (w[0] * (1 + wd) + w[1] * (1 - wd)) / 2 * k, (w[1] * (1 + wd) + w[0] * (1 - wd)) / 2 * k };
			for (int j = 0; j < 2; ++j) { const double y = (x[j] * (1 - mix) + o[j] * mix) * lv, f = y - (j ? r.outR : r.outL)[(size_t) i]; se += f * f; ss += y * y; }
		}
		// con Space a riposo il rumore casuale non entra (Mod Amt 0): il confronto e' esatto
		const double db = 10 * std::log10(se / ss + 1e-30); check(db < -110 && ss > 1, juce::String(c.name) + ", blocchi da " + juce::String(block) + ": differenza " + juce::String(db, 0) + " dB");
	}
}

static void fall()
{
	struct Case { const char* name; double sr; Set set; };
	const std::vector<Case> cs { { "Classic, partenza", 48000, {} }, { "Classic, Time 0.8, Damping 0.2", 48000, { { "time", .8f }, { "damping", .2f } } }, { "Classic, Diffusion 0.95", 48000, { { "diffusion", .95f }, { "time", .4f } } }, { "Classic, Time 0.8 a 96 kHz", 96000, { { "time", .8f }, { "damping", .5f } } }, { "Space, partenza", 48000, { { "model", 1 } } }, { "Space, Size 0.3, Time 0.8", 48000, { { "model", 1 }, { "size", .3f }, { "time", .8f }, { "damping", .1f } } }, { "Space, Low Cut 0.8, Tone -0.5", 48000, { { "model", 1 }, { "lowcut", .8f }, { "tone", -.5f }, { "time", .75f } } }, { "Space, Time 0.8 a 96 kHz", 96000, { { "model", 1 }, { "time", .8f } } } };
	std::vector<juce::String> out(cs.size()); std::vector<double> worst(cs.size()); std::vector<std::thread> th;
	for (size_t n = 0; n < cs.size(); ++n) th.emplace_back([&, n] {
		const auto& c = cs[n]; cexreverb::Settings s; for (const auto& [k, v] : c.set) { const juce::String i(k); (i == "time" ? s.time : i == "diffusion" ? s.diffusion : i == "damping" ? s.damping : i == "size" ? s.size : i == "lowcut" ? s.lowcut : s.tone) = v; if (i == "model") { s.model = 1; if (s.tone == 1) s.tone = 0; } }
		cexreverb::Engine e; e.prepare(c.sr); e.seed(5); s.mix = 1; e.set(s); const int len = (int) (c.sr * 8); const auto src = burst(c.sr, 1, .4f); std::vector<double> y((size_t) len); for (int i = 0; i < len; ++i) { double l = src(i, 0), r = src(i, 1); e.tick(l, r); y[(size_t) i] = l; }
		juce::String t;
		for (const double f : { 250.0, 1000.0, 4000.0 }) {
			// banda di circa un quarto d'ottava, energia in blocchi da 20 ms, pendenza fra -5 e -35 dB
			double d[4] {}; const double w = 6.283185307179586 * f / c.sr, al = std::sin(w) / 12, a0 = 1 + al; std::vector<double> en; double acc = 0; const int bl = (int) (c.sr * .02);
			for (int i = 0; i < len; ++i) { double x = y[(size_t) i]; for (int k = 0; k < 2; ++k) { const double v = (al * x + d[k * 2]) / a0; d[k * 2] = 2 * std::cos(w) * v + d[k * 2 + 1]; d[k * 2 + 1] = -al * x - (1 - al) * v; x = v; } if (i > c.sr) { acc += x * x; if ((i + 1) % bl == 0) { en.push_back(acc); acc = 0; } } }
			std::vector<double> sch(en.size()); double q = 0; for (size_t i = en.size(); i-- > 0;) sch[i] = q += en[i]; double sx = 0, sy = 0, sxx = 0, sxy = 0, m = 0;
			for (size_t i = 0; i < sch.size(); ++i) { const double v = 10 * std::log10(sch[i] / sch[0] + 1e-30), x = (double) i * .02; if (v < -5 && v > -35) { sx += x; sy += v; sxx += x * x; sxy += x * v; ++m; } }
			const double got = -60 / ((m * sxy - sx * sy) / (m * sxx - sx * sx)), want = cexreverb::fallTime(s, f, c.sr); t << "  " << juce::roundToInt(f) << " Hz " << juce::String(want, 2) << "/" << juce::String(got, 2) << " s"; const double d1 = std::abs(got / want - 1); worst[n] = juce::jmax(worst[n], f == 1000 ? d1 : d1 * .6);
		}
		out[n] = t;
	});
	for (auto& t : th) t.join();
	for (size_t n = 0; n < cs.size(); ++n) check(worst[n] < .18, juce::String(cs[n].name) + ": disegnata/misurata" + out[n]);   // 18% a 1 kHz, 30% altrove
}

static void use()
{
	for (const int model : { 0, 1 }) {
		const juce::String m(model ? "Space" : "Classic"); Rig r(48000, 480, { { "model", (float) model }, { "drywet", 1 }, { "time", .9f } }); r.gen = burst(48000, 1.5); r.run(72000, 480); r.set("freeze", 1); r.run(48000 * 9, 480); const double a = r.rms(96000, 144000), b = r.rms(48000 * 9, 48000 * 10); check(a > .001 && std::abs(20 * std::log10(b / a)) < (model ? .1 : 3),   // la memoria a 16 bit di Classic perde un po', come l'originale
			 m + " congelato: dopo 8 secondi il livello cambia di " + juce::String(20 * std::log10(b / a), 2) + " dB");
		r.set("tailmix", 0); r.run(9600, 480); check(r.rms(r.outL.size() - 4800, r.outL.size()) < 1e-5, m + ": Tail Mix a 0 zittisce la coda congelata"); r.set("tailmix", 1); r.set("freeze", 0); r.set("time", .3f); r.run(48000 * 4, 480); check(r.rms(r.outL.size() - 4800, r.outL.size()) < a * .01, m + ": tolto Freeze la coda si spegne");
		Rig f(48000, 480, { { "model", (float) model }, { "drywet", 1 }, { "freeze", 1 } }); f.gen = burst(48000, 2); f.run(96000, 480); check(f.rms(48000, 96000) < 1e-3, m + ": da congelato non entra suono nuovo");
	}
	for (const auto& [name, set, want] : { std::tuple<const char*, Set, double> { "Pre-Delay 120 ms", { { "predelay", 120 } }, .12 }, { "Sync 1/8 a 120 bpm", { { "sync", 1 }, { "prediv", 5 } }, .25 }, { "Sync 1/4T", { { "sync", 1 }, { "prediv", 7 } }, 1.0 / 3 } }) {
		double at[2]; for (int k = 0; k < 2; ++k) { Rig r(48000, 480, { { "drywet", 1 } }); if (k) for (auto& [i, v] : set) r.set(i, v); r.run(9600, 480); const auto n0 = r.n; r.outL.clear(); r.gen = [n0](juce::int64 i, int) { return i == n0 ? .9f : 0.0f; }; Rig q(48000, 480, { { "drywet", 1 } }); if (k) for (auto& [i, v] : set) q.set(i, v); q.gen = [](juce::int64 i, int) { return i == 9600 ? .9f : 0.0f; }; q.run(48000, 480); size_t j = 9000; while (j < q.outL.size() && std::abs(q.outL[j]) < 1e-3f) ++j; at[k] = (double) j / 48000; } check(std::abs(at[1] - at[0] - want) < .0002, juce::String(name) + ": la coda parte " + juce::String((at[1] - at[0]) * 1000, 1) + " ms dopo");
	}
	{ Rig a(48000, 480, { { "drywet", 1 } }), b(48000, 480, { { "drywet", 1 }, { "duck", 1 } }); a.gen = b.gen = burst(48000, 1); a.run(96000, 480); b.run(96000, 480); check(b.rms(24000, 48000) < a.rms(24000, 48000) * .3 && b.rms(76800, 96000) > a.rms(76800, 96000) * .9, "Duck: coda bassa mentre si suona (" + juce::String(b.rms(24000, 48000) / a.rms(24000, 48000), 2) + "), intera dopo (" + juce::String(b.rms(76800, 96000) / a.rms(76800, 96000), 2) + ")"); }
	{ Rig r(48000, 480, { { "drywet", 1 }, { "width", 0 } }); r.run(48000, 480); double e = 0; for (size_t i = 0; i < r.outL.size(); ++i) e = juce::jmax(e, (double) std::abs(r.outL[i] - r.outR[i])); check(e < 1e-6, "Width 0: coda mono"); }
	{ Rig r(48000, 480, { { "drywet", 1 }, { "time", .95f } }); r.gen = burst(48000, 1); r.run(48000, 480); r.set("model", 1); r.run(48000, 480); r.set("model", 0); r.run(24000, 480); check(r.rms(r.outL.size() - 9600, r.outL.size()) < 1e-3, "tornando a Classic non torna la vecchia coda"); }
	for (const auto& [id, a, b] : { std::tuple { "model", 0.f, 1.f }, { "model", 1.f, 0.f }, { "freeze", 0.f, 1.f }, { "time", .2f, 1.f }, { "modrate", .1f, 5.f }, { "predelay", 0.f, 300.f }, { "damping", 0.f, 1.f }, { "level", -24.f, 6.f } }) for (const float model : { 0.f, 1.f }) {
		if (juce::String(id) == "model" && model > 0) continue; Rig r(48000, 480, { { "drywet", 1 }, { "model", model } }); r.set(id, a); r.gen = [](juce::int64 i, int) { return .3f * (float) std::sin(6.283185307 * 100 * (double) i / 48000); }; r.run(72000, 480); r.set(id, b); r.run(24000, 480);
		float j = 0, k = 0; for (size_t i = 48000; i < 95999; ++i) { const float d = std::abs(r.outL[i + 1] - 2 * r.outL[i] + r.outL[i - 1]); if (i > 71900 && i < 74000) j = juce::jmax(j, d); else k = juce::jmax(k, d); } check(j < juce::jmax(.004f, 6 * k), juce::String("cambio di ") + id + " da " + juce::String(a, 1) + " a " + juce::String(b, 1) + (juce::String(id) == "model" ? "" : model > 0 ? " in Space" : " in Classic") + " senza scatti (" + juce::String(j, 4) + " contro " + juce::String(k, 4) + ")");
	}
	{ Rig r(48000, 480, { { "drywet", 0 } }); r.run(48000, 480); double e = 0; for (int i = 0; i < 48000; ++i) e = juce::jmax(e, (double) std::abs(r.outL[(size_t) i] - r.in(i, 0))); check(e < 1e-6, "Dry/Wet a 0: esce il suono com'era"); }
	{ ReverbProcessor p; auto l = p.getBusesLayout(); l.inputBuses.getReference(0) = juce::AudioChannelSet::mono(); check(p.setBusesLayout(l), "ingresso mono accettato"); p.prepareToPlay(48000, 256); juce::AudioBuffer<float> b(2, 256); juce::MidiBuffer m; float e = 0; for (int k = 0; k < 40; ++k) { for (int i = 0; i < 256; ++i) { b.setSample(0, i, .3f * std::sin((float) (k * 256 + i) * .05f)); b.setSample(1, i, 5); } p.processBlock(b, m); for (int i = 0; i < 256; ++i) e = juce::jmax(e, std::abs(b.getSample(1, i))); } check(e > .1f && e < 1, "ingresso mono: esce da due canali"); }
	{ ReverbProcessor p; auto set = [&p](const char* i, float v) { auto* q = p.apvts.getParameter(i); q->setValueNotifyingHost(q->convertTo0to1(v)); }; const double t = p.getTailLengthSeconds(); set("freeze", 1); check(t > 1 && t < 20 && std::isinf(p.getTailLengthSeconds()), "durata della coda per la DAW: " + juce::String(t, 1) + " s, infinita con Freeze"); }
	{
		Rig r(48000, 480); r.set("time", .777f); r.set("model", 1); r.set("prediv", 9); r.set("pitch", -5); r.p.snapshots.store(3); r.set("time", .1f); r.set("model", 0); r.set("prediv", 1); r.set("freeze", 1); r.p.snapshots.recall(3); check(std::abs(r.get("time") - .777f) < .001f && r.get("model") > .5f && r.get("prediv") > 8.5f, "snapshot 4: valori ripresi"); check(r.get("freeze") > .5f, "uno snapshot non tocca Freeze"); r.set("freeze", 0);
		juce::MemoryBlock m; r.p.getStateInformation(m); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(std::abs(z.get("time") - .777f) < .001f && std::abs(z.get("pitch") + 5) < 1e-3f && z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0), "stato e snapshot in un'altra istanza"); z.p.setStateInformation("spazzatura", 10); check(std::abs(z.get("time") - .777f) < .001f, "stato illeggibile ignorato");
		for (const auto& [id, t, v] : { std::tuple { "predelay", "120 ms", 120.f }, { "predelay", "0.2 s", 200.f }, { "pitch", "-7 st", -7.f }, { "time", "80%", .8f }, { "modrate", "2.5 Hz", 2.5f } }) { auto* q = r.p.apvts.getParameter(id); check(std::abs(q->convertFrom0to1(q->getValueForText(t)) / v - 1) < .01f, juce::String("valore scritto a mano: ") + t); }
	}
}

static void stress()
{
	const double rates[] { 44100, 48000, 96000, 192000 }; juce::String out[4]; bool good[4]; std::vector<std::thread> th;
	for (int z = 0; z < 4; ++z) th.emplace_back([&, z] {
		const double sr = rates[z]; juce::Random q(7 + z); cexreverb::Engine e; e.prepare(sr); e.seed(3); float pk = 0; bool nan = false; const auto src = burst(sr, 1e9, .5f); juce::int64 n = 0;
		for (int i = 0; i < 80; ++i) {
			auto u = [&] { return q.nextInt(4) == 0 ? (double) q.nextInt(2) : q.nextDouble(); }; cexreverb::Settings s; s.time = u() * 1.25; s.diffusion = u(); s.damping = u(); s.lowcut = u(); s.input = u() * 36 - 24; s.rate = .05 + 4.95 * u(); s.width = u() * 2; s.duck = u(); s.tailMix = u(); s.mix = u(); s.size = u(); s.pitch = u() * 24 - 12; s.tone = u() * 2 - 1; s.preMs = u() * 500; s.modAmt = u(); s.model = q.nextInt(2); s.freeze = q.nextInt(3) == 0; e.set(s);
			for (int k = 0; k < (int) (sr * .25); ++k, ++n) { double l = src(n, 0), r = src(n, 1); e.tick(l, r); if (! std::isfinite(l + r)) nan = true; pk = juce::jmax(pk, (float) std::abs(l), (float) std::abs(r)); }
		}
		good[z] = ! nan && pk < 20; out[z] = juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + (nan ? "  NaN!" : "");
	});
	for (auto& t : th) t.join(); for (int z = 0; z < 4; ++z) check(good[z], out[z]);
	for (const double sr : { 48000.0, 192000.0 }) for (const auto& [name, set] : { std::pair<const char*, Set> { "Classic", {} }, { "Space con Pitch", { { "model", 1 }, { "pitch", 7 }, { "modamt", 1 } } } })
		for (const int block : { 64, 512 }) { Rig r(sr, block, set); r.gen = [](juce::int64 i, int) { return (i & 255) < 128 ? .1f : -.1f; }; r.run((int) sr / 2, block); const auto t = juce::Time::getHighResolutionTicks(); r.run((int) sr * 2, block); const double c = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) / 2 * 100; check(c < (sr > 1e5 ? 45 : 12), juce::String(name) + ", " + juce::String(sr / 1000, 0) + " kHz, blocchi da " + juce::String(block) + ": CPU " + juce::String(c, 1) + "% di un core"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 480, { { "time", .72f }, { "damping", .35f }, { "predelay", 24 }, { "drywet", .4f } }); const auto hit = burst(48000, 1e9, .3f);
	r.gen = [hit](juce::int64 i, int c) { const double q = (double) i / 48000, bar = std::fmod(q, 3.0), t = std::fmod(bar, .5); double s = 0; if (bar < 2) { const double f = 110 * std::pow(2.0, std::fmod(std::floor(bar / .5) * 5, 12) / 12); for (int j = 1; j < 24; ++j) s += std::sin(6.283185307 * f * j * t) / j; s *= .3 * std::exp(-t * 7); if (t < .12) s += hit(i, c) * std::exp(-t * 40); } return (float) s; };
	for (int i : { 0, 1, 3, 2 }) r.p.snapshots.store(i); r.run(48000 * 7, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor());
	check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true);
	auto shot = [&](const char* n) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, 1); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(.5); shot("rv_classic.png");
	double ms = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 36, 54, 1128, 372 }, false, 1.0f); ms += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(ms < 25, "disegno dello schermo: " + juce::String(ms, 1) + " ms (in software)");
	auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(src, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };

	auto drag = [&](juce::Point<float> a, juce::Point<float> b, int mods = kLeft) { auto* c = e->getComponentAt(a); if (c == nullptr) return; const auto s = c->getLocalPoint(e.get(), a), d = c->getLocalPoint(e.get(), b); c->mouseDown(ev(c, s, s, mods)); if (a != b) c->mouseDrag(ev(c, d, s, mods)); c->mouseUp(ev(c, d, s, mods)); };
	struct K { const char* id; float x, y; }; auto knob = [&](const K& k) { auto* p = r.p.apvts.getParameter(k.id); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag({ k.x, k.y }, { k.x, k.y - 72 }); const float b = p->getValue(); check(std::abs(b - a - .4f) < .06f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); };
	for (const auto& k : { K { "input", 74, 596 }, { "predelay", 144, 596 }, { "time", 230, 596 }, { "diffusion", 300, 596 }, { "damping", 370, 596 }, { "lowcut", 440, 596 }, { "modrate", 524, 596 }, { "modamt", 593, 596 }, { "size", 661, 596 }, { "pitch", 730, 596 }, { "tone", 798, 596 }, { "duck", 882, 596 }, { "tailmix", 952, 596 }, { "width", 1029, 602 }, { "drywet", 1082, 602 }, { "level", 1135, 602 } }) knob(k);
	struct B { const char* id; float x, y, v; }; for (const auto& b : { B { "model", 400, 481, 1 }, { "model", 270, 481, 0 }, { "sync", 109, 480, 1 }, { "freeze", 917, 483, 1 } }) { drag({ b.x, b.y }, { b.x, b.y }); check(std::abs(r.get(b.id) - b.v) < .1f, juce::String("tasto ") + b.id + " = " + juce::String(b.v, 0)); }
	r.live(.1); knob({ "prediv", 144, 596 }); drag({ 109, 480 }, { 109, 480 }); check(r.get("sync") < .5f, "Sync si spegne ripremendolo"); drag({ 917, 483 }, { 917, 483 }); check(r.get("freeze") < .5f, "Freeze Latch si spegne ripremendolo");
	drag({ 946, 517 }, { 946, 517 }); check(r.get("freezemode") > .5f, "tasto Moment."); { auto* c = e->getComponentAt(juce::Point<float>(917, 483)); const auto s = c->getLocalPoint(e.get(), juce::Point<float>(917, 483)); c->mouseDown(ev(c, s, s, kLeft)); const bool on = r.get("freeze") > .5f; c->mouseUp(ev(c, s, s, kLeft)); check(on && r.get("freeze") < .5f, "Freeze Momentary: solo finche' il tasto resta premuto"); } drag({ 886, 517 }, { 886, 517 }); check(r.get("freezemode") < .5f, "tasto Latch");
	// segni sullo schermo: dove si lasciano, li' arrivano
	for (const float model : { 0.f, 1.f }) {
		for (auto& [k, v] : Set { { "model", model }, { "time", .55f }, { "damping", .5f }, { "lowcut", .5f }, { "tone", 0 }, { "pitch", 0 }, { "size", .7f } }) r.set(k, v); r.live(.1); const juce::String m(model > 0 ? "Space: " : "Classic: "); constexpr float X = 48, Y = 70;
		auto yf = [](double f) { return Y + 14 + 292 * (1 - (float) (std::log(f / 20) / std::log(1000.0))); }; auto xt = [](double t) { return X + 812 + 270 * (float) (std::log(t / .1) / std::log(300.0)); }; const auto q = r.p.settings();
		drag({ xt(cexreverb::fallTime(q, 1000, 48000)), yf(1000) }, { xt(3), yf(1000) }); const double t3 = cexreverb::fallTime(r.p.settings(), 1000, 48000); check(std::abs(t3 - 3) < .1, m + "trascinare il segno di Time a 3 s: " + juce::String(t3, 2) + " s"); r.live(.05);
		drag({ X + 200, yf(cexreverb::dampingCorner(r.p.settings(), 48000)) }, { X + 200, yf(3000) }); const double d = cexreverb::dampingCorner(r.p.settings(), 48000); check(std::abs(d - 3000) < 150, m + "linea Damping a 3 kHz: " + juce::String(d, 0) + " Hz"); r.live(.05);
		drag({ X + 200, yf(cexreverb::lowCutCorner(r.p.settings(), 48000)) }, { X + 200, yf(300) }); const double l = cexreverb::lowCutCorner(r.p.settings(), 48000); check(std::abs(l - 300) < 20, m + "linea Low Cut a 300 Hz: " + juce::String(l, 0) + " Hz"); r.live(.05);
	}
	const float sx = 1010 + 18.2f * 5 + 9; drag({ sx, 480 }, { sx, 480 }); check(r.p.snapshots.isFull(5), "clic su uno snapshot vuoto memorizza"); drag({ sx, 480 }, { sx, 480 }, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota"); drag({ 1019, 480 }, { 1019, 480 }); check(std::abs(r.get("time") - .72f) < .001f && r.p.snapshots.current() == 0, "clic su uno snapshot pieno richiama");
	auto scene = [&](const char* n, const Set& s, double t) { for (auto& [k, v] : s) r.set(k, v); r.run((int) (48000 * t), 480); r.live(.15); shot(n); };
	scene("rv_space.png", { { "model", 1 }, { "time", .8f }, { "size", .85f }, { "pitch", 12 }, { "damping", .2f }, { "lowcut", .4f }, { "modamt", .4f }, { "sync", 1 }, { "drywet", .5f } }, 7); r.set("freeze", 1); scene("rv_freeze.png", {}, 3);
	e->setSize(1800, 1080); shot("rv_big.png"); e->setSize(720, 432); shot("rv_small.png");
}

int main(int c, char** a)
{
	if (c < 3) return 2; juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]);
	if (part == "dsp") dsp(); else if (part == "fall") fall(); else if (part == "use") use(); else if (part == "stress") stress(); else if (part == "ui") ui(juce::File(juce::String(a[2])));
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
