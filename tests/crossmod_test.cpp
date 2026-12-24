// Prove di Cex CrossMod senza DAW. Uso: crossmod_test <parte> <cartella>
//   dsp    il plug-in a blocchi contro i motori (gia' confrontati con Max)
//   use    ritardo, frequenze, vocoder, sidechain, Swap, cambi senza scatti, snapshot, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/crossmod/Processor.h"
#include "../plugins/crossmod/Editor.h"
#include <complex>
#include <cstdio>
#include <thread>
static int bad = 0; static constexpr int kLeft = juce::ModifierKeys::leftButtonModifier; static constexpr double kTau = 6.283185307179586;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
static juce::String num(double v, int d) { return d == 0 ? juce::String(juce::roundToInt(v)) : juce::String(v, d); }
using Set = std::vector<std::pair<const char*, float>>; using Gen = std::function<float(juce::int64, int)>;
static float noise(juce::int64 i, int c = 0) { juce::uint32 z = (juce::uint32) i * 2654435761u + (juce::uint32) c * 77777u; z ^= z >> 15; z *= 2246822519u; z ^= z >> 13; z *= 3266489917u; z ^= z >> 16; return (float) ((double) z / 2147483648.0 - 1); }
static Gen sine(double sr, double f, double a) { return [=](juce::int64 i, int) { return (float) (a * std::sin(kTau * f * (double) i / sr)); }; }
static Gen silence() { return [](juce::int64, int) { return 0.0f; }; }
// una "voce": impulsi a 140 Hz con due formanti che si muovono
static Gen voice(double sr) { return [=](juce::int64 i, int c) { const double t = (double) i / sr, p = std::fmod(t * 140, 1) / 140, k = std::fmod(t, .4); return (float) (.55 * std::exp(-k * 5) * (std::exp(-p * 300) * std::sin(kTau * (500 + 300 * std::sin(t * 5)) * p) + .6 * std::exp(-p * 400) * std::sin(kTau * (1700 + (c ? 60 : 0)) * p))); }; }
struct Rig {
	CrossModProcessor p; double sr; int sc; juce::MidiBuffer m; juce::int64 n = 0; std::vector<float> outL, outR; Gen in = silence(), side = silence();
	Rig(double s, int block, const Set& v = {}, int sideCh = 0) : sr(s), sc(sideCh)
	{
		auto l = p.getBusesLayout(); l.inputBuses.getReference(1) = sc == 2 ? juce::AudioChannelSet::stereo() : sc == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::disabled(); if (! p.setBusesLayout(l)) check(false, "ingressi non accettati");
		for (auto& [k, x] : v) set(k, x); p.setRateAndBufferSizeDetails(s, block); p.prepareToPlay(s, block);
	}
	void set(const char* id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
	void run(int samples, int block)
	{
		juce::AudioBuffer<float> b(2 + sc, block);
		for (int d = 0; d < samples;) {
			const int k = juce::jmin(block, samples - d); b.setSize(2 + sc, k, false, false, true); for (int c = 0; c < 2 + sc; ++c) for (int i = 0; i < k; ++i) b.setSample(c, i, c < 2 ? in(n + i, c) : side(n + i, c - 2));
			p.processBlock(b, m); for (int i = 0; i < k; ++i) { outL.push_back(b.getSample(0, i)); outR.push_back(b.getSample(1, i)); } n += k; d += k;
		}
	}
	void live(double seconds) { const int k = (int) (sr * .01); for (int i = 0; i < (int) (seconds * 100); ++i) { run(k, k); juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } }
	double rms(double a, double b) const { double s = 0; const auto i0 = (size_t) (a * sr), i1 = juce::jmin(outL.size(), (size_t) (b * sr)); for (size_t i = i0; i < i1; ++i) s += outL[i] * outL[i] + outR[i] * outR[i]; return std::sqrt(s / (double) (2 * (i1 - i0))); }
};
static double tone(const std::vector<float>& y, double sr, double t, double len, double f) { std::complex<double> z; const auto a = (size_t) (t * sr), n = (size_t) (len * sr); for (size_t i = 0; i < n && a + i < y.size(); ++i) z += (double) y[a + i] * (.5 - .5 * std::cos(kTau * (double) i / (double) n)) * std::polar(1.0, -kTau * f * (double) (a + i) / sr); return std::abs(z) * 4 / (double) n; }
static double dB(double v) { return 20 * std::log10(v + 1e-15); }

static void dsp()
{
	struct Case { const char* name; Set set; }; constexpr int len = 60 * 1470;
	const std::vector<Case> cs { { "partenza (Diode, Saw)", {} }, { "Fold con livelli e Fine", { { "algo", .15f }, { "timbre", .8f }, { "carrier", 6 }, { "modulator", -5 }, { "freq", 52 }, { "fine", 20 }, { "source", 2 } } }, { "Comp con la sidechain", { { "algo", .62f }, { "source", 0 } } }, { "con la sidechain e Swap", { { "algo", .4f }, { "source", 0 }, { "swap", 1 } } }, { "Vocoder", { { "algo", .85f }, { "timbre", .4f } } }, { "Shift", { { "mode", 1 }, { "algo", .7f }, { "timbre", .8f }, { "source", 1 }, { "carrier", -10 }, { "modulator", 12 } } }, { "Shift con la sidechain", { { "mode", 1 }, { "algo", .3f }, { "source", 0 }, { "modulator", 12 }, { "carrier", -24 } } },
		{ "Doppler", { { "mode", 2 }, { "algo", .3f }, { "timbre", .7f }, { "source", 0 }, { "radius", .5f } } }, { "Cheby", { { "mode", 3 }, { "algo", .4f }, { "timbre", .6f } } }, { "Bits", { { "mode", 4 }, { "algo", .3f }, { "timbre", .7f }, { "source", 1 } } } };
	// in Fold la sidechain piega l'oscillatore, e gli arrotondamenti del guadagno si sommano nella fase
	for (const auto& c : cs) for (const int block : { 64, 777 }) {
		Rig r(44100, 1024, c.set, 2); r.set("drywet", 1); r.set("level", -3); r.in = voice(44100); r.side = [](juce::int64 i, int q) { return .4f * (float) std::sin(kTau * (q ? 331 : 220) * (double) i / 44100); }; r.run(len, block); auto g = [&r](const char* i) { return (double) r.get(i); };
		// riferimento scritto a parte: in comune ci sono solo i motori
		const int mode = (int) g("mode"), src = (int) g("source"); const bool sw = g("swap") > .5, sh = mode == 1; const double gc = sh ? 1 : std::pow(10, g("carrier") / 20), gm = sh ? 1 : std::pow(10, g("modulator") / 20), lv = std::pow(10, g("level") / 20), f = 440 * std::pow(2, (g("freq") + g("fine") / 100 - 69) / 12);
		std::vector<double> ref[2]; for (auto& v : ref) v.assign(len, 0); xmod::Core co[2] { xmod::Core(44100), xmod::Core(44100) }; co[0].seed(0x21u); co[1].seed(0x9e3779b9u); ModesEngine me; me.prepare(44100); { using E = ModesEngine; me.set(E::p_mode, mode); me.set(E::p_src, src); me.set(E::p_space, g("space")); me.set(E::p_p1, g("algo")); me.set(E::p_p2, g("timbre")); me.set(E::p_freq, f); me.set(E::p_rate, g("rate")); me.set(E::p_radius, g("radius")); }
		auto car = [&](int i, int q) { return (sw ? (double) r.in(i, q) : ((double) r.side(i, 0) + r.side(i, 1)) * .5) * gc; }; auto mod = [&](int i, int q) { return (sw ? ((double) r.side(i, 0) + r.side(i, 1)) * .5 : (double) r.in(i, q)) * gm; };
		if (mode < 2) { xmod::Params p; const double a = sh ? (g("carrier") + 24) / 36 : .85, b = sh ? (g("modulator") + 24) / 36 : .85; p.drive[0] = (float) (a * a); p.drive[1] = (float) (b * b); p.algo = (float) g("algo"); p.timbre = (float) g("timbre"); p.freq = (float) f; p.source = src; for (int j = 0; j + 60 <= len; j += 60) for (int q = 0; q < 2; ++q) { float x[60], y[60], o[60]; for (int k = 0; k < 60; ++k) { x[k] = (float) car(j + k, q); y[k] = (float) mod(j + k, q); } co[q].process(x, y, o, p, sh); for (int k = 0; k < 60; ++k) if (j + k + 59 < len) ref[q][(size_t) (j + k + 59)] = o[k]; } }
		else for (int i = 0; i < len; ++i) { double e[7] {}, o[6]; if (i >= 66) for (int q = 0; q < 2; ++q) { e[2 + q] = car(i - 66, q); e[4 + q] = mod(i - 66, q); } e[6] = gc; me.tick(e, o); ref[0][(size_t) i] = o[0]; ref[1][(size_t) i] = o[1]; }
		double se = 0, ss = 0; for (size_t i = 4410; i < (size_t) len; ++i) for (int q = 0; q < 2; ++q) { const double y = ref[q][i] * lv, e = y - (q ? r.outR : r.outL)[i]; se += e * e; ss += y * y; }
		const double d = 10 * std::log10(se / ss + 1e-30); check(d < (juce::String(c.name).startsWith("Fold") ? -80 : -140) && ss > 1, juce::String(c.name) + ", blocchi da " + juce::String(block) + ": differenza " + num(d, 0) + " dB");
	}
}

static void use()
{
	// il ritardo dichiarato e' quello vero, a ogni frequenza: il diretto, e i modi che lasciano passare il suono
	for (const double sr : { 44100.0, 48000.0, 96000.0, 192000.0 }) for (const auto& [name, set] : { std::pair<const char*, Set> { "Dry", { { "drywet", 0 } } }, { "Bits a 16 bit", { { "mode", 4 }, { "algo", 0 }, { "timbre", 0 }, { "source", 0 } } }, { "Xfade", { { "algo", 0 }, { "timbre", 1 }, { "source", 0 } } } }) {
		Rig r(sr, 512, set); r.in = [sr](juce::int64 i, int) { const double t = (double) i / sr; return (float) (.1 * std::sin(kTau * (100 * t + 1500 * t * t))); }; r.run((int) (sr * 1.2), 512); const int L = r.p.getLatencySamples(); double best = -1; int at = 0; for (int d = 0; d < 700; ++d) { double s = 0; for (int i = (int) (sr * .3); i < (int) sr; i += 3) s += r.outL[(size_t) (i + d)] * r.in(i, 0); if (s > best) { best = s; at = d; } }
		check(std::abs(at - L) <= 1, juce::String(name) + " a " + num(sr / 1000, 1) + " kHz: ritardo " + juce::String(at) + ", dichiarato " + juce::String(L));
	}
	// spostatore di frequenza: 1000 Hz in ingresso
	for (const double sr : { 44100.0, 96000.0, 192000.0 }) for (const float al : { .35f, .8f }) {
		Rig r(sr, 480, { { "mode", 1 }, { "algo", al }, { "timbre", 1 }, { "source", 1 }, { "carrier", -24 }, { "modulator", 12 } }); r.in = sine(sr, 1000, .3); r.run((int) sr * 2, 480); const double f = xmod::shiftHz(al), up = tone(r.outL, sr, 1, .9, 1000 + f), dn = tone(r.outL, sr, 1, .9, std::abs(1000 - f)); check(dB(up / .3) > -6 && dB(dn / up) < -25, "Shift di " + num(f, 1) + " Hz a " + num(sr / 1000, 0) + " kHz: banda voluta " + num(dB(up / .3), 1) + " dB, l'altra " + num(dB(dn / up), 0) + " dB sotto");
	}
	// la portante interna suona alla nota giusta
	for (const double sr : { 44100.0, 96000.0 }) { Rig r(sr, 480, { { "algo", .375f }, { "source", 1 }, { "freq", 69 } }); r.in = [](juce::int64, int) { return .4f; }; r.run((int) sr * 2, 480); const double a = tone(r.outL, sr, 1, .9, 440), b = tone(r.outL, sr, 1, .9, 466); check(a > .01 && dB(b / a) < -40, "Ring con una costante a " + num(sr / 1000, 0) + " kHz: si sente La 440 (" + num(dB(a), 1) + " dB)"); }
	// vocoder: apre le bande che ci sono nel modulatore, a ogni frequenza
	for (const double sr : { 44100.0, 48000.0, 96000.0, 192000.0 }) { Rig r(sr, 480, { { "algo", .85f }, { "source", 3 }, { "freq", 45 } }); r.in = sine(sr, 880, .5); r.run((int) sr * 2, 480); const double a = tone(r.outL, sr, 1, .9, 880), b = tone(r.outL, sr, 1, .9, 220), c = tone(r.outL, sr, 1, .9, 3520); check(a > .003 && dB(b / a) < -15 && dB(c / a) < -15, "Vocoder a " + num(sr / 1000, 0) + " kHz: 880 Hz " + num(dB(a), 0) + " dB, 220 " + num(dB(b / a), 0) + ", 3520 " + num(dB(c / a), 0)); }
	{ double e[2]; for (int k = 0; k < 2; ++k) { Rig r(48000, 480, { { "algo", .85f }, { "source", 0 }, { "noise", (float) k } }); r.in = [](juce::int64 i, int c) { return .3f * noise(i, c); }; r.run(96000, 480); e[k] = r.rms(1, 2); } check(e[0] < 1e-4 && e[1] > .01, "Noise nel vocoder, con la portante muta: da " + num(dB(e[0]), 1) + " a " + num(dB(e[1]), 1) + " dB"); }
	{ std::vector<float> y[2]; for (int k = 0; k < 2; ++k) { Rig r(48000, 480, { { "algo", .3f }, { "noise", (float) k } }); r.in = voice(48000); r.run(48000, 480); y[k] = r.outL; } check(y[0] == y[1], "Noise non tocca gli altri algoritmi"); }
	// sidechain: niente, mono, stereo; Swap
	{ Rig a(48000, 480, { { "algo", .375f }, { "source", 0 } }, 0); a.in = voice(48000); a.run(48000, 480); check(a.rms(.1, 1) < 1e-4 && ! a.p.sidechainOn(), "Side senza sidechain: Ring tace");
	  Rig b(48000, 480, { { "algo", .375f }, { "source", 0 } }, 1), c(48000, 480, { { "algo", .375f }, { "source", 0 } }, 2); for (auto* r : { &b, &c }) { r->in = voice(48000); r->side = sine(48000, 300, .5); r->run(48000, 480); } check(b.rms(.1, 1) > .005 && b.outL == c.outL && b.p.sidechainOn(), "sidechain mono e stereo uguali: " + num(dB(b.rms(.1, 1)), 1) + " dB");
	  Rig d(48000, 480, { { "algo", 0 }, { "timbre", 0 }, { "source", 0 }, { "swap", 1 } }, 2), e(48000, 480, { { "algo", 0 }, { "timbre", 0 }, { "source", 0 } }, 2); for (auto* r : { &d, &e }) { r->in = sine(48000, 500, .2); r->side = sine(48000, 1300, .2); r->run(48000, 480); } const double d5 = tone(d.outL, 48000, .3, .6, 500), d13 = tone(d.outL, 48000, .3, .6, 1300), e5 = tone(e.outL, 48000, .3, .6, 500), e13 = tone(e.outL, 48000, .3, .6, 1300); check((d5 > 5 * d13) == (e13 > 5 * e5) && (d5 > 5 * d13) != (e5 > 5 * e13), "Swap scambia traccia e sidechain (500/1300 Hz: " + num(dB(e5 / e13), 0) + " > " + num(dB(d5 / d13), 0) + " dB)"); }
	// Doppler: un giro sposta il suono da un orecchio all'altro
	{ Rig r(48000, 480, { { "mode", 2 }, { "algo", .5f }, { "timbre", .5f }, { "radius", .8f }, { "rate", 1 } }); r.in = sine(48000, 1000, .3); r.run(48000 * 4, 480); double lo = 9, hi = 0; for (int k = 0; k < 40; ++k) { double a = 0, b = 0; for (size_t i = 0; i < 4800; ++i) { const auto j = (size_t) (48000 + k * 3000) + i; a += r.outL[j] * r.outL[j]; b += r.outR[j] * r.outR[j]; } const double q = std::sqrt(a / b); lo = juce::jmin(lo, q); hi = juce::jmax(hi, q); } check(hi > 1.5 && lo < .67, "Doppler: sinistra/destra fra " + num(dB(lo), 1) + " e " + num(dB(hi), 1) + " dB"); }
	// un cambio non deve fare uno scatto piu' forte del suono che c'e'
	for (const auto& [id, a, b, extra] : { std::tuple<const char*, float, float, Set> { "mode", 0.f, 1.f, {} }, { "mode", 1.f, 0.f, {} }, { "mode", 0.f, 2.f, {} }, { "mode", 2.f, 0.f, {} }, { "mode", 3.f, 4.f, {} }, { "mode", 4.f, 1.f, {} }, { "source", 1.f, 0.f, {} }, { "source", 0.f, 2.f, {} }, { "algo", 0.f, .4f, {} }, { "algo", .1f, .9f, {} }, { "timbre", 0.f, 1.f, {} }, { "carrier", -24.f, 12.f, {} }, { "modulator", 12.f, -24.f, {} }, { "level", -24.f, 6.f, {} }, { "drywet", 0.f, 1.f, {} }, { "space", 0.f, 2.f, { { "mode", 2 } } }, { "swap", 0.f, 1.f, { { "source", 0 } } } }) {
		Set v { { "source", 1 }, { "freq", 36 }, { "algo", .05f } }; Rig r(48000, 480, v, 2); for (auto& [k, x] : extra) r.set(k, x); r.set(id, a); r.in = sine(48000, 100, .1); r.side = sine(48000, 150, .1); r.run(96000, 480); r.set(id, b); r.run(48000, 480);
		double j = 0, k = 1e-4; for (size_t i = 48000; i < 143990; ++i) { const double d = std::abs((double) r.outL[i + 1] - 2 * r.outL[i] + r.outL[i - 1]); if (i > 95900 && i < 99500) j = juce::jmax(j, d); else k = juce::jmax(k, d); }
		// Algo attraversa gli algoritmi che stanno in mezzo: il confronto e' con lo stesso viaggio fatto piano
		if (juce::String(id) == "algo") { Rig z(48000, 480, v, 2); z.in = r.in; z.side = r.side; for (int q = 0; q <= 300; ++q) { z.set(id, a + (b - a) * (float) q / 300); z.run(480, 480); } for (size_t i = 4800; i + 1 < z.outL.size(); ++i) k = juce::jmax(k, std::abs((double) z.outL[i + 1] - 2 * z.outL[i] + z.outL[i - 1])); } check(j < .02 + 4 * k, juce::String("cambio di ") + id + " da " + juce::String(a, 1) + " a " + juce::String(b, 1) + " senza scatti (" + juce::String(j, 5) + " contro " + juce::String(k, 5) + ")");
	}
	{ Rig r(48000, 480, { { "mode", 1 }, { "source", 1 }, { "algo", .52f }, { "carrier", 6 } }); r.in = voice(48000); r.run(48000, 480); r.set("mode", 4); r.run(24000, 480); r.in = silence(); r.set("source", 0); r.run(24000, 480); r.set("mode", 1); r.run(24000, 480); check(r.rms(2.2, 2.5) < 1e-4, "tornando a Shift non torna il suono di prima (" + num(r.rms(2.2, 2.5), 6) + ")"); }
	{ CrossModProcessor p; auto l = p.getBusesLayout(); l.inputBuses.getReference(0) = juce::AudioChannelSet::mono(); check(p.setBusesLayout(l), "ingresso mono accettato"); p.prepareToPlay(48000, 256); juce::AudioBuffer<float> b(2, 256); juce::MidiBuffer m; float e = 0; for (int k = 0; k < 40; ++k) { for (int i = 0; i < 256; ++i) { b.setSample(0, i, .3f * noise(k * 256 + i)); b.setSample(1, i, 5); } p.processBlock(b, m); e = juce::jmax(e, b.getMagnitude(1, 0, 256)); } check(e > .02f && e < 1.5f, "ingresso mono: esce da due canali"); }
	{
		Rig r(48000, 480); r.set("mode", 3); r.set("freq", 61); r.set("rate", 7); r.p.snapshots.store(3); r.set("mode", 0); r.set("freq", 40); r.set("rate", 1); r.p.snapshots.recall(3); check(r.get("mode") == 3 && r.get("freq") == 61 && std::abs(r.get("rate") - 7) < .01f, "snapshot 4: valori ripresi"); juce::MemoryBlock m; r.p.getStateInformation(m); Rig z(44100, 256); z.p.setStateInformation(m.getData(), (int) m.getSize()); check(z.get("freq") == 61 && z.get("mode") == 3 && z.p.snapshots.isFull(3) && ! z.p.snapshots.isFull(0), "stato e snapshot in un'altra istanza"); juce::MemoryBlock m2; z.p.getStateInformation(m2); check(m == m2, "stato riletto identico"); z.p.setStateInformation("spazzatura", 10); check(z.get("freq") == 61, "stato illeggibile ignorato");
		for (const auto& [id, t, v] : { std::tuple { "freq", "C3", 60.f }, { "freq", "A#1", 46.f }, { "freq", "50", 50.f }, { "rate", "2.5 Hz", 2.5f }, { "algo", "40%", .4f }, { "carrier", "-6 dB", -6.f }, { "fine", "-20", -20.f } }) { auto* q = r.p.apvts.getParameter(id); check(std::abs(q->convertFrom0to1(q->getValueForText(t)) / v - 1) < .01f, juce::String("valore scritto a mano: ") + t); }
	}
	// la mappa del pannello e' quella del motore: onde quadre fra due punti, e si misura il salto (Cheby toglie la continua)
	for (const int mode : { 3, 4 }) { double worst = 0; for (const float al : { 0.f, .3f, .55f }) for (const float ti : { .2f, .5f, .9f }) for (const auto& [a, b] : { std::pair { .3f, .2f }, { -.5f, .4f }, { .7f, -.1f } }) {
		cexcross::Settings s; s.mode = mode; s.algo = al; s.timbre = ti; Rig r(48000, 480, { { "mode", (float) mode }, { "algo", al }, { "timbre", ti }, { "source", 0 } }, 2); r.in = [a](juce::int64 i, int) { return i / 240 % 2 ? a : 0.0f; }; r.side = [b](juce::int64 i, int) { return i / 240 % 2 ? b : 0.0f; }; r.run(48000, 480);
		double hi = 0, lo = 0; const auto L = (size_t) r.p.getLatencySamples(); for (size_t k = 0; k < 20; ++k) { hi += r.outL[38400 + 240 + 120 + L + k * 480]; lo += r.outL[38400 + 120 + L + k * 480]; } const double want = (cexcross::transfer(s, a, b) - cexcross::transfer(s, 0, 0)) * (mode == 3 ? .7 : 1); worst = juce::jmax(worst, std::abs((hi - lo) / 20 - want)); }
		check(worst < (mode == 3 ? .06 : .002), juce::String(mode == 3 ? "Cheby" : "Bits") + ": la mappa disegnata e' quella del motore, scarto " + num(worst, 4)); }
}

static void stress()
{
	const double rates[] { 44100, 48000, 96000, 192000 }; juce::String out[4]; bool good[4]; std::vector<std::thread> th;
	for (int z = 0; z < 4; ++z) th.emplace_back([&, z] {
		const double sr = rates[z]; juce::Random q(7 + z); cexcross::Engine e; e.prepare(sr); float pk = 0; bool nan = false; juce::int64 n = 0; std::vector<float> l(4096), r(4096), sd(4096);
		for (int i = 0; i < 200; ++i) {
			auto u = [&] { return q.nextInt(4) == 0 ? (double) q.nextInt(2) : q.nextDouble(); }; cexcross::Settings s; s.algo = u(); s.timbre = u(); s.freq = 24 + 72 * u(); s.fine = u() * 100 - 50; s.carrier = u() * 36 - 24; s.modulator = u() * 36 - 24; s.mix = u(); s.level = u() * 30 - 24; s.rate = .02 * std::pow(1000.0, u()); s.radius = u(); s.noise = u(); s.mode = q.nextInt(5); s.source = q.nextInt(4); s.space = q.nextInt(3); s.swap = q.nextBool(); e.set(s);
			for (int k = (int) (sr * .1); k > 0;) { const int m = juce::jmin(k, 1 + q.nextInt(700)); for (int j = 0; j < m; ++j, ++n) { l[(size_t) j] = .7f * noise(n, 0); r[(size_t) j] = .7f * noise(n, 1); sd[(size_t) j] = .7f * noise(n, 2); } e.process(l.data(), r.data(), q.nextInt(3) ? sd.data() : nullptr, m); k -= m; for (int j = 0; j < m; ++j) { if (! std::isfinite(l[(size_t) j] + r[(size_t) j])) nan = true; pk = juce::jmax(pk, std::abs(l[(size_t) j]), std::abs(r[(size_t) j])); } }
		}
		good[z] = ! nan && pk < 40; out[z] = juce::String(sr / 1000, 1) + " kHz: picco " + juce::String(pk, 2) + (nan ? "  NaN!" : "");
	});
	for (auto& t : th) t.join(); for (int z = 0; z < 4; ++z) check(good[z], out[z]);
	for (const double sr : { 48000.0, 192000.0 }) for (const auto& [name, set] : { std::pair<const char*, Set> { "Diode", {} }, { "Vocoder", { { "algo", .85f } } }, { "Shift", { { "mode", 1 }, { "source", 1 } } }, { "Doppler", { { "mode", 2 } } } })
		for (const int block : { 64, 512 }) { Rig r(sr, block, set); r.in = voice(sr); r.run((int) sr / 2, block); juce::AudioBuffer<float> b(2, block); juce::MidiBuffer m; double t = 0; const int nb = (int) sr * 2 / block; for (int k = 0; k < nb; ++k) { for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) b.setSample(c, i, .3f * noise(k * block + i, c)); const auto t0 = juce::Time::getHighResolutionTicks(); r.p.processBlock(b, m); t += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0); } const double c = t / 2 * 100; check(c < (sr > 1e5 ? 30 : 12), juce::String(name) + ", " + juce::String(sr / 1000, 0) + " kHz, blocchi da " + juce::String(block) + ": CPU " + juce::String(c, 1) + "% di un core"); }
}

static void ui(const juce::File& dir)
{
	Rig r(48000, 480, { { "algo", .25f } }, 2); r.in = voice(48000); r.side = sine(48000, 165, .5); for (int i : { 0, 1, 3, 2 }) r.p.snapshots.store(i); r.run(48000, 480); std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor());
	check(e->getWidth() == 1200, "la finestra si apre larga " + juce::String(e->getWidth())); e->addToDesktop(0); e->setVisible(true);
	auto shot = [&](const char* n) { auto im = e->createComponentSnapshot(e->getLocalBounds(), false, 1); auto f = dir.getChildFile(n); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
	r.live(1.65); shot("cm_diode.png");
	double ms = 0; for (int i = 0; i < 20; ++i) { const auto t = juce::Time::getHighResolutionTicks(); auto im = e->createComponentSnapshot({ 36, 54, 1128, 372 }, false, 1.0f); ms += juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t) * 50; } check(ms < 25, "disegno dello schermo: " + juce::String(ms, 1) + " ms (in software)");
	auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime();
	auto ev = [&](juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods) { return juce::MouseEvent(src, p, juce::ModifierKeys(mods), juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, c, c, now, d, now, 1, false); };
	auto drag = [&](juce::Point<float> a, juce::Point<float> b, int mods = kLeft) { auto* c = e->getComponentAt(a); if (c == nullptr) return; const auto s = c->getLocalPoint(e.get(), a), d = c->getLocalPoint(e.get(), b); c->mouseDown(ev(c, s, s, mods)); if (a != b) c->mouseDrag(ev(c, d, s, mods)); c->mouseUp(ev(c, d, s, mods)); };
	struct K { const char* id; float x, y; }; for (const auto& k : { K { "algo", 122, 586 }, { "timbre", 266, 586 }, { "freq", 402, 592 }, { "fine", 470, 592 }, { "carrier", 631, 592 }, { "modulator", 696, 592 }, { "noise", 761, 592 }, { "rate", 842, 592 }, { "radius", 910, 592 }, { "drywet", 1010, 592 }, { "level", 1110, 592 } }) { auto* p = r.p.apvts.getParameter(k.id); p->setValueNotifyingHost(.3f); const float a = p->getValue(); drag({ k.x, k.y }, { k.x, k.y - 72 }); const float b = p->getValue(); check(std::abs(b - a - .4f) < .06f, juce::String("manopola ") + k.id + " " + juce::String(a, 2) + " > " + juce::String(b, 2)); }
	auto click = [&](float x, float y) { drag({ x, y }, { x, y }); };
	for (int i = 4; i >= 0; --i) { click(74 + 60.8f * (float) i, 480); check(r.get("mode") == (float) i, "tasto Mode " + juce::String(i)); } for (int i = 3; i >= 0; --i) { click(399 + 51 * (float) i, 480); check(r.get("source") == (float) i, "tasto Source " + juce::String(i)); } for (int i = 0; i < 3; ++i) { click(832 + 43.5f * (float) i, 480); check(r.get("space") == (float) i, "tasto Space " + juce::String(i)); }
	click(543, 578); check(r.get("swap") > .5f, "Swap si accende"); click(543, 578); check(r.get("swap") < .5f, "Swap si spegne");
	// il segno sullo schermo, in ogni modo
	constexpr float X = 96, Y = 82, Z = 296; auto lev = [](float c, float m) { return juce::Point<float>(X + Z * (.5f + .5f * (c + 24) / 36), Y + Z * (.5f - .5f * (m + 24) / 36)); }; auto at = [](float u, float v) { return juce::Point<float>(X + Z * u, Y + Z * (1 - v)); };
	r.set("algo", .3f); r.set("carrier", 0); r.set("modulator", 0); r.live(.1); drag(lev(0, 0), lev(-12, 6)); check(std::abs(r.get("carrier") + 12) < .2f && std::abs(r.get("modulator") - 6) < .2f, "mappa: segno trascinato a -12 e +6 dB"); r.live(.1); drag(at(.2f, .2f), at(.9f, .9f)); check(std::abs(r.get("carrier") + 12) < .2f, "lontano dal segno non succede niente");
	r.set("mode", 2); r.set("algo", .5f); r.set("timbre", .5f); r.live(.1); drag(at(.5f, .5f), at(.2f, .8f)); check(std::abs(r.get("algo") - .2f) < .01f && std::abs(r.get("timbre") - .8f) < .01f, "Doppler: posizione trascinata");
	r.set("mode", 1); r.set("source", 1); r.set("algo", .5f); r.live(.1); drag(at(.25f, .25f), at(.25f, .4f)); check(std::abs(xmod::shiftHz(r.get("algo")) - 600) < 15, "Shift: segno trascinato a " + num(xmod::shiftHz(r.get("algo")), 0) + " Hz (600)");
	r.set("source", 0); r.set("algo", 0); r.live(.1); drag({ X + Z / 2, Y + Z * .14f }, { X + Z * .86f, Y + Z / 2 }); check(std::abs(r.get("algo") - .25f) < .01f, "Shift con Side: fase trascinata a " + num(r.get("algo") * 360, 0) + " gradi");
	click(964 + 24.2f * 5 + 11, 480); check(r.p.snapshots.isFull(5), "clic su uno snapshot vuoto memorizza"); drag({ 1096, 480 }, { 1096, 480 }, kLeft | juce::ModifierKeys::altModifier); check(! r.p.snapshots.isFull(5), "Alt+clic svuota"); click(975, 480); check(r.get("mode") == 0 && std::abs(r.get("algo") - .25f) < .01f && r.p.snapshots.current() == 0, "clic su uno snapshot pieno richiama");
	auto scene = [&](const char* n, const Set& s) { for (auto& [k, v] : s) r.set(k, v); r.run(24000, 480); r.live(1.65); shot(n); };
	auto plug = [&r](int ch) { auto l = r.p.getBusesLayout(); l.inputBuses.getReference(1) = ch ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::disabled(); check(r.p.setBusesLayout(l), ch ? "sidechain collegata" : "sidechain staccata"); r.sc = ch; r.p.prepareToPlay(48000, 480); };
	scene("cm_side.png", { { "algo", .3f } }); plug(0); scene("cm_diode.png", { { "algo", .25f } }); scene("cm_noise.png", { { "algo", .8f } }); scene("cm_vocoder.png", { { "algo", .8f }, { "timbre", .6f }, { "source", 1 }, { "noise", .3f } }); scene("cm_shift.png", { { "mode", 1 }, { "algo", .75f }, { "timbre", .7f }, { "source", 1 }, { "carrier", -12 }, { "modulator", 12 } }); plug(2); scene("cm_phase.png", { { "source", 0 }, { "algo", .2f } }); scene("cm_doppler.png", { { "mode", 2 }, { "algo", .4f }, { "timbre", .6f }, { "source", 0 }, { "rate", .8f }, { "radius", .6f }, { "carrier", 0 }, { "modulator", 0 } }); plug(0); scene("cm_cheby.png", { { "mode", 3 }, { "algo", .3f }, { "timbre", .6f }, { "source", 1 } }); scene("cm_bits.png", { { "mode", 4 }, { "algo", .82f }, { "timbre", .8f }, { "source", 2 } }); scene("cm_fold.png", { { "mode", 0 }, { "algo", .14f }, { "timbre", .7f } });
	e->setSize(1800, 1080); shot("cm_big.png"); e->setSize(720, 432); shot("cm_small.png");
}

int main(int c, char** a)
{
	if (c < 3) return 2; juce::ScopedJuceInitialiser_GUI gui; const juce::String part(a[1]); const juce::File dir { juce::String(a[2]) };
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else if (part == "ui") ui(dir);
	std::printf("%s: %s\n", a[1], bad ? "FAIL" : "PASS"); return bad ? 1 : 0;
}
