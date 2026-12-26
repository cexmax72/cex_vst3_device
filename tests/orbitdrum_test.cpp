// Prove di Cex OrbitDrum senza DAW. Uso: orbitdrum_test <parte> <cartella>
//   dsp    voce, effetti e sequencer contro i motori del device (gia' confrontati con Max)
//   use    lunghezze, loop, battute, note, Rec, Fill, uscite, suoni, clip MIDI, stato
//   stress valori a caso a quattro frequenze: niente NaN, uscita limitata, carico della CPU
//   ui     fotografie del pannello e prova dei comandi con il mouse
#include "../plugins/orbitdrum/Processor.h"
#include "../plugins/orbitdrum/Editor.h"
#include "OrbitDrumRingsRef.h"
#include "OrbitDrumSpaceRef.h"
#include "OrbitDrumVoiceRef.h"
#include <cstdio>
#include <set>
#include <thread>
using namespace cexod; using P = OrbitDrumProcessor;
static int bad = 0; static constexpr int kLeft = juce::ModifierKeys::leftButtonModifier;
static void check(bool ok, const juce::String& s) { std::printf("%s %s\n", ok ? "ok  " : "NO  ", s.toRawUTF8()); if (! ok) ++bad; }
static juce::String num(double v, int d) { return d == 0 ? juce::String(juce::roundToInt(v)) : juce::String(v, d); }
struct Head : juce::AudioPlayHead {
	double ppq = 0, bpm = 120, ls = 0, le = 0; int sig = 4, den = 4; bool play = true, loop = false;
	juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(play); i.setTimeSignature(juce::AudioPlayHead::TimeSignature { sig, den }); const double b = 4.0 * sig / den; i.setPpqPositionOfLastBarStart(std::floor(ppq / b) * b); if (loop) { i.setIsLooping(true); i.setLoopPoints(juce::AudioPlayHead::LoopPoints { ls, le }); } return i; }
};
struct Rig {
	P p; Head h; double sr; juce::MidiBuffer m; std::array<std::vector<float>, 8> out;
	Rig(double s, int block, bool aux = false) : sr(s)
	{
		if (aux) { auto l = p.getBusesLayout(); for (int i = 1; i < 4; ++i) l.outputBuses.getReference(i) = juce::AudioChannelSet::stereo(); check(p.setBusesLayout(l), "quattro uscite stereo accettate"); }
		p.setRateAndBufferSizeDetails(s, block); p.setPlayHead(&h); p.prepareToPlay(s, block);
	}
	void set(const juce::String& id, float v) { auto* q = p.apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
	float get(const juce::String& id) { return p.apvts.getRawParameterValue(id)->load(); }
	void empty() { p.bank.clearAll(); } void put(int t, int i, float v = .8f, std::initializer_list<std::pair<int, float>> o = {}, int pat = 0, bool fill = false) { Step s; s.on = true; s.set(Vel, v); for (auto& [l, x] : o) s.set(l, x); p.bank.put(pat, fill, t, i, s); }
	void ring(int t, int steps, int rate = 4, int rot = 0, int aro = 0, float sw = 0, int pat = 0) { p.bank.setRing(pat, t, { steps, rate, rot, aro, sw }); }
	void run(int samples, int block)
	{
		juce::AudioBuffer<float> b(p.getTotalNumOutputChannels(), block);
		for (int d = 0; d < samples;) {
			const int k = juce::jmin(block, samples - d); b.setSize(b.getNumChannels(), k, false, false, true); p.processBlock(b, m); for (int c = 0; c < b.getNumChannels(); ++c) out[(size_t) c].insert(out[(size_t) c].end(), b.getReadPointer(c), b.getReadPointer(c) + k); d += k;
			if (h.play) { h.ppq += k / sr * h.bpm / 60; if (h.loop && h.ppq >= h.le - 1e-9) h.ppq -= h.le - h.ls; }
		}
	}
	int hits(int t) const { return p.shown[(size_t) t].count; }
	void live(double seconds) { const int k = (int) (sr * .01); for (int i = 0; i < (int) (seconds * 100); ++i) { run(k, k); juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } }
	float peak(int c, size_t from = 0) const { float v = 0; for (size_t i = from; i < out[(size_t) c].size(); ++i) v = juce::jmax(v, std::abs(out[(size_t) c][i])); return v; }
};
static Sound tone(int n, double rate, bool stereo, std::function<double(double, int)> f) { Sound s; s.rate = rate; s.stereo = stereo; s.builtin = false; for (int c = 0; c < (stereo ? 2 : 1); ++c) { s.ch[c].resize((size_t) n); for (int i = 0; i < n; ++i) s.ch[c][(size_t) i] = (float) f(i / rate, c); } s.finish(); return s; }

static void dsp()
{
	constexpr int N = 44100 * 4; const double bpsmp = 2.0 / 44100;
	// ---- voce: stesso campione, stessi colpi. Random e' l'unica differenza voluta (li' il caso non e' lo stesso)
	Rand rnd; const auto snd = tone(16000, 44100, true, [&](double t, int c) { const double e = std::exp(-t * 9), w = rnd.next() * 2 - 1; return c ? .6 * e * std::sin(6.2831853 * 331 * t) + .2 * w * std::exp(-t * 12) : .7 * e * std::sin(6.2831853 * (180 * t + 3 * (1 - std::exp(-t * 30)))) + .25 * w * std::exp(-t * 25); });
	std::vector<float> smp((size_t) 32000), mips; int size = 16; std::vector<int> start { 0 }; for (const auto& l : snd.dark) { start.push_back(size); size += (int) l[0].size() + 8; } mips.assign((size_t) size * 2, 0.0f);
	for (size_t c = 0; c < 2; ++c) { std::copy(snd.ch[c].begin(), snd.ch[c].end(), smp.begin() + (int) c * 16000); for (size_t q = 0; q < kLevels; ++q) std::copy(snd.dark[q][c].begin(), snd.dark[q][c].end(), mips.begin() + (int) c * size + start[q + 1]); } for (size_t q = 1; q <= kLevels; ++q) mips[q] = (float) start[q];
	using V = VoiceRef; struct Case { const char* name; VoiceSet s; std::vector<std::pair<int, double>> ref; std::array<float, 3> step; double tol; }; std::vector<Case> cs(6);
	auto& a = cs[0]; a = { "partenza", {}, {}, { 0, 0, 0 }, -90 };
	cs[1] = { "Tune +14 e valori del passo", {}, { { V::p_tune, 14 }, { V::p_cut, 9000 }, { V::p_res, .4 } }, { 5, -.3f, .4f }, -45 }; cs[1].s.tune = 14; cs[1].s.cutoff = 9000; cs[1].s.reso = .4;
	cs[2] = { "Tune -7, Start, Decay, Velocity > Level", {}, { { V::p_tune, -7 }, { V::p_start, .2 }, { V::p_decay, 400 }, { V::p_lev, -5 }, { V::p_ma4, .5 }, { V::p_mt4, 7 } }, { 0, 0, 0 }, -60 }; cs[2].s.tune = -7; cs[2].s.start = .2; cs[2].s.decay = 400; cs[2].s.level = -5; cs[2].s.amount[3][7] = .5f;
	cs[3] = { "Drive, filtro e Pan mossi dagli LFO", {}, { { V::p_drv, .5 }, { V::p_cut, 900 }, { V::p_res, .8 }, { V::p_ma1, .6 }, { V::p_mt1, 3 }, { V::p_lr1, 2 }, { V::p_lw1, 1 }, { V::p_ma2, .7 }, { V::p_mt2, 6 }, { V::p_lr2, 1 }, { V::p_pan, -.2 }, { V::p_decay, 700 } }, { 0, 0, 0 }, -45 }; { auto& s = cs[3].s; s.drive = .5; s.cutoff = 900; s.reso = .8; s.cycles = { 2, 1 }; s.shape = { 1, 0 }; s.amount[0][3] = .6f; s.amount[1][6] = .7f; s.pan = -.2; s.decay = 700; }
	cs[4] = { "Tune mosso di due ottave", {}, { { V::p_ma1, .5 }, { V::p_mt1, 0 }, { V::p_lr1, 3 } }, { 0, 0, 0 }, -45 }; cs[4].s.cycles[0] = 3; cs[4].s.amount[0][0] = .5f;
	cs[5] = { "Cutoff e Decay di Perform, mandata", {}, { { V::p_mcut, -.4 }, { V::p_mdec, .5 }, { V::p_snd, .7 }, { V::p_decay, 300 } }, { 0, 0, 0 }, -60 }; cs[5].s.macroCut = -.4; cs[5].s.macroDecay = .5; cs[5].s.send = .7; cs[5].s.decay = 300;
	for (const auto& c : cs) {
		auto e = std::make_unique<V>(); e->prepare(44100); std::vector<float> st(64, 0.0f); for (size_t i = 0; i < 3; ++i) st[16 + i] = c.step[i]; e->bind_smp({ smp.data(), 16000, 2 }); e->bind_mips({ mips.data(), size, 2 }); e->bind_st({ st.data(), 64, 1 }); e->set(V::p_fsr, 44100); e->set(V::p_mip, kLevels); e->set(V::p_ma1, 0); e->set(V::p_ma2, 0); e->set(V::p_ma3, 0); e->set(V::p_ma4, 0); for (auto& [k, v] : c.ref) e->set(k, v);
		Voice v; v.prepare(44100, 1); v.use(&snd); double se = 0, ss = 0; const int every = 7000; std::vector<double> L(N), R(N), sl(N), srr(N);
		for (int i = 0; i < N; i += every) { v.hit(.4f + .1f * (float) (i / every % 6), c.step[0], c.step[1], c.step[2], c.s, i * bpsmp); const int m = juce::jmin(every, N - i); v.render(&L[(size_t) i], &R[(size_t) i], &sl[(size_t) i], &srr[(size_t) i], m, c.s, i * bpsmp, bpsmp); }
		for (int i = 0; i < N; ++i) { double in[2] { i % every == 0 ? .4 + .1 * (i / every % 6) : 0, i * bpsmp }, o[10]; e->tick(in, o); for (const auto& [x, y] : { std::pair { o[0], L[(size_t) i] }, { o[1], R[(size_t) i] }, { o[8], sl[(size_t) i] } }) { se += (x - y) * (x - y); ss += x * x; } }
		const double db = 10 * std::log10(se / ss + 1e-30); check(db < c.tol && ss > 10, juce::String("voce, ") + c.name + ": scarto dal device " + num(db, 0) + " dB");
	}
	// ---- effetti
	struct Fx { const char* name; Space::Set s; }; for (const auto& c : { Fx { "partenza", { .75, .4, .5, .4, .6, 0 } }, Fx { "tutto alto", { 1.0 / 3, .8, .8, .7, .9, .6 } }, Fx { "stanza piccola", { .125, .2, .3, 1, 0, 1 } } }) {
		using E = SpaceRef; auto e = std::make_unique<E>(); e->prepare(44100); e->set(E::p_tb, c.s.beats); e->set(E::p_fbk, c.s.feedback); e->set(E::p_dly, c.s.delay); e->set(E::p_rvb, c.s.reverb); e->set(E::p_siz, c.s.size); e->set(E::p_duk, c.s.duck); for (int i = 0; i < 44100 * 3; ++i) { double in[5] { 0, 0, 0, 0, 2 }, o[2]; e->tick(in, o); }        // il device parte da valori suoi e ci scivola: prima si aspetta che arrivi
		Space s; s.prepare(44100); std::vector<double> a0(N), a1(N), y0(N), y1(N); for (int i = 0; i < N; ++i) { const double t = std::fmod(i / 44100.0, .37), q = std::exp(-t * 14); a0[(size_t) i] = q * std::sin(1400 * t); a1[(size_t) i] = .7 * q * std::sin(2100 * t); } s.process(a0.data(), a1.data(), a0.data(), a1.data(), y0.data(), y1.data(), N, c.s, 2);
		double se = 0, ss = 0; for (int i = 0; i < N; ++i) { double in[5] { a0[(size_t) i], a1[(size_t) i], a0[(size_t) i], a1[(size_t) i], 2 }, o[2]; e->tick(in, o); if (i < 22050) continue; for (const auto& [x, y] : { std::pair { o[0], y0[(size_t) i] }, { o[1], y1[(size_t) i] } }) { se += (x - y) * (x - y); ss += x * x; } }
		const double db = 10 * std::log10(se / ss + 1e-30); check(db < -40 && ss > 10, juce::String("effetti, ") + c.name + ": scarto dal device " + num(db, 0) + " dB");
	}
	// ---- sequencer: gli stessi colpi, alla stessa distanza di pochi campioni (il device guarda una traccia ogni 8)
	Bank bank; Rand r; for (int t = 0; t < kTracks; ++t) { bank.setRing(0, t, { 3 + (int) (r.next() * 30), (int) (r.next() * 9), (int) (r.next() * 9) - 4, (int) (r.next() * 7) - 3, (float) (r.next() * .4) }); for (int i = 0; i < 64; ++i) if (r.next() < .5) { Step s; s.on = true; s.set(Vel, .3f + (float) r.next() * .7f); s.set(Time, r.next() < .4 ? (float) (r.next() - .5) : 0); s.set(Ratchet, r.next() < .2 ? 1 + std::floor((float) r.next() * 5) : 1); s.set(Cond, r.next() < .3 ? std::floor((float) r.next() * 22) : 0); bank.put(0, false, t, i, s); } }
	std::vector<float> dat(131072, 0.0f), par(1040, 0.0f), st(64, 0.0f); for (int t = 0; t < kTracks; ++t) { const auto q = bank.ring(0, t); const float z[] { (float) q.steps, (float) stepsPerBeat(q, false, 4), (float) q.rotate, (float) q.autoRot, q.swing }; std::copy(z, z + 5, par.begin() + t * 8); for (int i = 0; i < 64; ++i) { const auto s = bank.get(0, false, t, i); const auto b = (size_t) ((t * 64 + i) * 8); dat[b] = s.on ? 1 + s[Cond] : 0; dat[b + 1] = s[Vel]; dat[b + 2] = 1; dat[b + 3] = s[Time]; dat[b + 4] = s[Ratchet]; } }
	for (const bool loop : { false, true }) {
		using E = RingsRef; auto e = std::make_unique<E>(); e->prepare(44100); e->bind_dat({ dat.data(), 131072, 1 }); e->bind_par({ par.data(), 1040, 1 }); e->bind_st({ st.data(), 64, 1 }); e->set(E::p_msw, .1); e->set(E::p_mrot, 2); e->set(E::p_play, 0); for (int i = 0; i < 16; ++i) { double in[1] { 0 }, o[10]; e->tick(in, o); } e->set(E::p_play, 1); if (loop) { e->set(E::p_lon, 1); e->set(E::p_ls, 4); e->set(E::p_ll, 8); }
		Sequencer q; q.prepare(44100); Sequencer::Play pl; pl.swing = .1; pl.rotate = 2; const int len = 44100 * 20; struct H { int at, t; double v; }; std::vector<H> x, y; auto beatAt = [&](int i) { double b = i * bpsmp; if (loop) while (b >= 12 - 1e-9) b -= 8; return b; };
		for (int i = 0; i < len; ++i) { const double b = beatAt(i); e->set(E::p_bt, b); double in[1] { b - std::floor(b + 1e-9) }, o[10]; if (in[0] < 0) in[0] = 0; e->tick(in, o); for (int t = 0; t < 8; ++t) if (o[t] > 0) x.push_back({ i, t, o[t] }); }
		for (int i = 0; i < len; i += 480) { Clock c; c.ppq = beatAt(i); c.playing = true; c.barStart = std::floor(c.ppq / 4 + 1e-9) * 4; c.block = 480 * bpsmp; if (loop) { c.loop = true; c.loopStart = 4; c.loopEnd = 12; } for (int j = 0; j < 480; j += 64) { auto d = c; d.ppq += j * bpsmp; q.run(d, juce::jmin(64, 480 - j), bank, pl, [&](const Hit& h) { y.push_back({ i + j + h.at, h.track, h.vel }); }); } }
		int miss = 0, extra = 0, far = 0; std::vector<char> used(y.size(), 0); for (const auto& h : x) { bool ok = false; for (size_t j = 0; j < y.size(); ++j) if (! used[j] && y[j].t == h.t && std::abs(y[j].at - h.at) < 24 && std::abs(y[j].v - h.v) < .005) { used[j] = 1; ok = true; far = juce::jmax(far, std::abs(y[j].at - h.at)); break; } if (! ok) { if (++miss <= 6) std::printf("      manca: traccia %d a %.3f s, %.2f (battito %.3f)\n", h.t, h.at / 44100.0, h.v, beatAt(h.at)); } } for (size_t j = 0; j < y.size(); ++j) if (! used[j] && y[j].at < len - 24 && ++extra <= 6) std::printf("      in piu': traccia %d a %.3f s, %.2f (battito %.3f)\n", y[j].t, y[j].at / 44100.0, y[j].v, beatAt(y[j].at));
		check(miss == 0 && extra == 0 && x.size() > 500, juce::String("sequencer") + (loop ? " in loop" : "") + ": " + juce::String((int) x.size()) + " colpi del device, mancano " + juce::String(miss) + ", in piu' " + juce::String(extra) + ", distanza massima " + juce::String(far) + " campioni");
	}
}

static std::vector<int> onsets(Rig& r, int t, int samples, int block) { std::vector<int> v; int last = r.hits(t); for (int i = 0; i < samples; i += block) { r.run(block, block); if (const int n = r.hits(t); n != last) { for (int k = last; k < n; ++k) v.push_back(i); last = n; } } return v; }
static void use()
{
	{ Rig r(48000, 480); r.run(48000 * 8, 480); check(r.peak(0) > .1f && r.peak(0) < 2, "il pattern iniziale suona: picco " + num(r.peak(0), 2)); check(r.hits(0) == 12 && r.hits(2) == 32 && r.hits(6) == 19, "colpi in 4 battute: Kick " + juce::String(r.hits(0)) + ", Hat " + juce::String(r.hits(2)) + ", Rim " + juce::String(r.hits(6))); check(r.p.meet(0, false, 9999, false) == 231, "anelli da 16, 12, 7 e 11: insieme ogni " + num(r.p.meet(0, false, 9999, false), 0) + " battute"); }
	{ Rig r(48000, 16); r.empty(); r.ring(0, 5); r.put(0, 0); const auto v = onsets(r, 0, 48000 * 4, 16); bool ok = v.size() == 7; for (size_t i = 1; i < v.size(); ++i) ok = ok && std::abs(v[i] - v[i - 1] - 30000) <= 16; check(ok, "un anello da 5 riparte ogni 5 sedicesimi: " + juce::String((int) v.size()) + " colpi"); }
	{ Rig r(48000, 16); r.empty(); r.ring(0, 5); r.put(0, 0); r.set("divide", 1); const auto v = onsets(r, 0, 48000 * 6, 16); check(v.size() == 3 && std::abs(v[1] - 96000) <= 16, "Divide: un giro per battuta"); r.h.play = false; r.run(480, 16); r.h.play = true; r.h.ppq = 0; r.h.sig = 3; const auto w = onsets(r, 0, 48000 * 6, 16); check(w.size() == 4 && std::abs(w[1] - 72000) <= 16, "Divide in 3/4"); }
	{ Rig r(48000, 64); r.empty(); r.put(0, 0); r.put(0, 8, .8f, { { Time, -.4f } }); r.h.loop = true; r.h.ls = 0; r.h.le = 4; r.run(48000 * 20, 64); check(r.hits(0) == 20, "loop di una battuta, dieci giri: " + juce::String(r.hits(0)) + " colpi su 20"); }
	{ Rig r(48000, 512); r.empty(); r.put(0, 0); r.put(0, 15, .8f, { { Time, .3f } }); r.h.loop = true; r.h.ls = 0; r.h.le = 4; r.run(48000 * 20, 512); check(r.hits(0) == 20, "loop con blocchi da 512: " + juce::String(r.hits(0)) + " colpi su 20"); }
	{ Rig r(48000, 64); r.empty(); r.put(0, 0, .8f, { { Time, -.3f } }); r.run(4800, 64); check(r.hits(0) == 1, "Play su un passo in anticipo: suona subito"); r.h.play = false; r.run(48000, 64); const int n = r.hits(0); r.run(48000, 64); check(r.hits(0) == n, "fermo: niente colpi"); }
	{ Rig r(48000, 64); r.empty(); for (int i = 0; i < 16; ++i) r.put(0, i, .8f, { { Prob, .3f } }); r.run(48000 * 60, 480); const double q = r.hits(0) / 480.0; check(std::abs(q - .3) < .07, "Prob 30%: suona il " + num(q * 100, 0) + "%"); r.set("chance", 0); const int n = r.hits(0); r.run(48000 * 4, 480); check(r.hits(0) == n, "Chance a zero: silenzio"); }
	{ Rig r(48000, 64); r.empty(); r.put(0, 0); r.put(1, 0, .8f, {}, 1); r.run(24000, 64); r.set("pattern", 2); r.run(24000, 64); const bool wait = r.hits(1) == 0 && r.p.patternNow == 0; r.run(48000 * 2, 64); check(wait && r.hits(1) == 1 && r.p.patternNow == 1, "il pattern cambia alla battuta: " + juce::String((int) wait) + " " + juce::String(r.hits(1)) + " " + juce::String(r.p.patternNow.load())); }
	{ Rig r(48000, 64); r.empty(); r.put(1, 0, .8f, {}, 1); r.h.loop = true; r.h.ls = 0; r.h.le = 4; r.run(48000 * 3, 64); r.set("pattern", 2); r.run(48000 * 2, 64); check(r.p.patternNow == 1 && r.hits(1) == 1, "il pattern cambia anche in un loop di una sola battuta"); }
	{ Rig r(48000, 64); r.empty(); r.put(0, 0); const bool same = r.p.bank.raw(0, true, 0, 0) == r.p.bank.raw(0, false, 0, 0); r.put(0, 4, .8f, {}, 0, true); check(same && r.p.bank.hasFill(0) && r.p.bank.get(0, true, 0, 0).on && r.p.bank.get(0, true, 0, 4).on && ! r.p.bank.get(0, false, 0, 4).on, "Fill nasce come copia e poi e' indipendente"); r.set("fill", 1); r.run(48000 * 2, 64); check(r.hits(0) == 2, "Fill suona i suoi passi"); }
	{ Rig r(48000, 480); r.empty(); r.h.play = false; r.m.addEvent(juce::MidiMessage::noteOn(1, 38, .9f), 100); r.run(480, 480); check(r.hits(2) == 1 && r.hits(0) == 0, "la nota 38 suona Hat anche da fermo"); r.p.hear(5); r.run(480, 480); check(r.hits(5) == 1, "Hear"); r.set(P::trackId(2, P::Mute), 1); r.m.addEvent(juce::MidiMessage::noteOn(1, 38, .9f), 100); r.run(480, 480); check(r.hits(2) == 1, "Mute"); }
	{ Rig r(48000, 480); r.empty(); r.set("rec", 1); auto at = [&](double beat, int key) { while (r.h.ppq < beat - 1e-9) r.run(480, 480); r.m.addEvent(juce::MidiMessage::noteOn(1, key, .6f), 0); r.run(480, 480); }; at(1.03, 36); at(1.97, 37); r.run(48000, 480); const auto a = r.p.bank.get(0, false, 0, 4), b = r.p.bank.get(0, false, 1, 8); check(a.on && std::abs(a[Vel] - .6f) < .01f && b.on, "Rec scrive sul passo piu' vicino, in ritardo e in anticipo"); check(r.hits(0) == 1 && r.hits(1) == 1, "Rec non raddoppia i colpi: " + juce::String(r.hits(0)) + " e " + juce::String(r.hits(1))); r.run(48000 * 2, 480); check(r.hits(0) == 2 && r.hits(1) == 2, "al giro dopo i passi registrati suonano"); }
	{ Rig r(48000, 480, true); r.empty(); r.put(0, 0); r.put(1, 0); r.p.mods[0].pair = 2; r.run(48000, 480); check(r.out.size() == 8 && r.peak(4) > .1f && r.peak(5) > .1f && r.peak(2) == 0 && r.peak(6) == 0 && r.peak(0) > .05f, "Kick su 5/6, Snare su 1/2"); }
	{ Rig r(48000, 480); r.empty(); r.put(0, 0); r.p.mods[0].pair = 2; r.run(48000, 480); check(r.peak(0) > .1f, "se l'uscita 5/6 non c'e', la traccia torna su 1/2"); }
	{ Rig r(48000, 480); r.empty(); r.put(0, 0); r.ring(0, 64); r.run(48000 * 2, 480); const float dry = r.peak(0, 60000); r.p.prepareToPlay(48000, 480); r.h.ppq = 0; for (auto& o : r.out) o.clear(); r.set(P::trackId(0, P::Send), 1); r.run(48000 * 2, 480); check(dry < .001f && r.peak(0, 60000) > .003f, "Send: il delay e il riverbero restano dopo il colpo: " + num(dry, 5) + " e " + num(r.peak(0, 60000), 5)); }
	// ---- suoni
	{ Rig r(48000, 480); const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("cex_od_prova.wav"); { juce::WavAudioFormat w; f.deleteFile(); std::unique_ptr<juce::OutputStream> o = f.createOutputStream(); if (auto q = w.createWriterFor(o, juce::AudioFormatWriterOptions().withSampleRate(44100).withNumChannels(2).withBitsPerSample(24))) { juce::AudioBuffer<float> b(2, 22050); for (int i = 0; i < 22050; ++i) { b.setSample(0, i, .5f * std::sin(6.2831853f * 1000 * (float) i / 44100)); b.setSample(1, i, .25f * std::sin(6.2831853f * 1500 * (float) i / 44100)); } q->writeFromAudioSampleBuffer(b, 0, 22050); } }
		check(r.p.loadSound(3, f).isEmpty() && r.p.soundName(3) == "cex_od_prova" && ! r.p.sound(3).builtin && r.p.sound(3).stereo, "WAV stereo caricato"); check(r.p.loadSound(3, juce::File("C:/niente.wav")).isNotEmpty(), "file che manca: messaggio e suono di prima");
		r.empty(); r.put(3, 0); r.ring(3, 64); r.set(P::trackId(3, P::Decay), 10000); r.set("out", 0); r.run(9600, 480); int z = 0; for (size_t i = 2401; i < 7200; ++i) if (r.out[0][i - 1] < 0 && r.out[0][i] >= 0) ++z; check(std::abs(z - 100) <= 1, "un 1000 Hz a 44,1 kHz resta 1000 Hz a 48: " + juce::String(z * 10)); f.deleteFile();
		// ---- stato
		r.p.demo(); r.ring(4, 23, 7, -5, 3, .21f, 9); r.put(4, 22, .37f, { { Time, -.13f }, { Ratchet, 5 }, { Pitch, -11 }, { Cut, .42f }, { Pan, -.7f }, { Cond, 17 }, { Prob, .55f } }, 9); r.put(1, 3, .5f, {}, 9, true); r.p.mods[2].amount[1][3] = -.37f; r.p.mods[2].rate[1] = 9; r.p.mods[2].shape[0] = 5; r.p.mods[6].pair = 3; r.p.track = 6; r.set("fxsize", .33f); r.set(P::trackId(5, P::Tune), -3.5f);
		juce::MemoryBlock a, b; r.p.getStateInformation(a); P q; q.setStateInformation(a.getData(), (int) a.getSize()); q.getStateInformation(b); const auto s = q.bank.get(9, false, 4, 22); check(a == b, "lo stato riletto e' identico, " + juce::String((int) a.getSize() / 1024) + " KB con un suono");
		check(s[Ratchet] == 5 && s[Pitch] == -11 && s[Cond] == 17 && std::abs(s[Time] + .13f) < 1e-4f && std::abs(s[Vel] - .37f) < .003f && q.bank.ring(9, 4).steps == 23 && q.bank.ring(9, 4).rate == 7 && q.bank.hasFill(9) && ! q.bank.hasFill(0) && q.mods[2].rate[1] == 9 && q.mods[6].pair == 3 && q.track == 6, "passi, anelli, Fill, sorgenti e uscite tornano"); check(q.soundName(3) == "cex_od_prova" && q.sound(3).size() == 22050, "il suono caricato e' dentro il progetto");
		juce::MemoryBlock junk; junk.append("CEX rotto", 9); q.setStateInformation(junk.getData(), 9); check(q.track == 6, "uno stato rovinato non cambia niente"); r.p.resetSound(3); check(r.p.sound(3).builtin, "ritorno al suono interno"); }
	// ---- suoni cambiati mentre si suona
	{ Rig r(48000, 128); std::atomic<bool> stop { false }; std::thread t([&] { juce::AudioBuffer<float> b(2, 128); juce::MidiBuffer m; while (! stop) { r.p.processBlock(b, m); r.h.ppq += .0053; } }); for (int i = 0; i < 400; ++i) r.p.resetSound(i % 8); stop = true; t.join(); check(true, "400 cambi di suono mentre suona"); }
	// ---- clip
	{ Rig r(48000, 480); double beats = 0; auto s = r.p.clip(beats); check(beats == 64, "clip del pattern iniziale: 16 battute"); r.empty(); r.put(0, 0, .8f, { { Ratchet, 3 } }); r.put(1, 4, .5f, { { Cond, 6 } }); s = r.p.clip(beats); int k = 0, sn = 0; double sat = 0; for (const auto* e : s) if (e->message.isNoteOn()) { if (e->message.getNoteNumber() == 36) ++k; else { ++sn; sat = e->message.getTimeStamp(); } } check(beats == 8 && k == 6 && sn == 1 && std::abs(sat - 5 * 960) < 2, "clip con ripetizioni e condizione 2:2: " + num(beats / 4, 0) + " battute, " + juce::String(k) + " + " + juce::String(sn) + " note");
		const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("cex_od_prova.mid"); check(OrbitDrumEditor::writeClip(r.p, f), "file MIDI scritto"); juce::MidiFile m; { juce::FileInputStream i(f); check(m.readFrom(i) && m.getTimeFormat() == 960 && std::abs(m.getLastTimestamp() - 8 * 960) < 1, "il file dura 2 battute"); } f.deleteFile(); }
	// ---- altezza e volume uguali a ogni frequenza
	{ double ref = 0; for (const double sr : { 44100.0, 48000.0, 96000.0, 192000.0 }) { Rig r(sr, 512); r.empty(); r.put(5, 0); r.ring(5, 64); r.run((int) (sr * .5), 512); double e = 0; for (const float v : r.out[0]) e += v * v; const double db = 10 * std::log10(e / sr); if (ref == 0) ref = db; check(std::abs(db - ref) < .1, "Tom a " + num(sr / 1000, 1) + " kHz: energia " + num(db, 2) + " dB"); } }
}

static void stress()
{
	std::vector<std::thread> th; std::array<juce::String, 4> msg; std::array<bool, 4> good {}; const double rates[] { 44100, 48000, 96000, 192000 }; std::array<std::unique_ptr<Rig>, 4> rig; for (size_t i = 0; i < 4; ++i) rig[i] = std::make_unique<Rig>(rates[i], 1024, false);
	for (size_t n = 0; n < 4; ++n) th.emplace_back([&, n] {
		auto& r = *rig[n]; juce::Random q((int) n + 5); float top = 0; bool nan = false;
		for (int round = 0; round < 60; ++round) {
			for (auto* p : r.p.getParameters()) if (q.nextFloat() < .3f) p->setValueNotifyingHost(q.nextInt(5) == 0 ? (float) q.nextInt(2) : q.nextFloat()); r.set("out", 0);
			for (int i = 0; i < 80; ++i) { Step s; s.on = q.nextBool(); for (int l = 0; l < kLanes; ++l) s.set(l, kLane[l].lo + (kLane[l].hi - kLane[l].lo) * q.nextFloat()); r.p.bank.put(q.nextInt(16), q.nextBool(), q.nextInt(8), q.nextInt(64), s); } for (int t = 0; t < 8; ++t) { r.p.bank.setRing(q.nextInt(16), t, { 1 + q.nextInt(64), q.nextInt(9), q.nextInt(65) - 32, q.nextInt(33) - 16, q.nextFloat() * .5f }); for (auto& a : r.p.mods[(size_t) t].amount) for (auto& v : a) v = q.nextInt(3) ? 0.0f : q.nextFloat() * 2 - 1; for (size_t j = 0; j < 2; ++j) { r.p.mods[(size_t) t].rate[j] = q.nextInt(11); r.p.mods[(size_t) t].shape[j] = q.nextInt(6); } }
			r.h.bpm = 20 + q.nextFloat() * 400; if (q.nextInt(4) == 0) r.h.ppq = q.nextFloat() * 500; r.h.play = q.nextInt(6) != 0; r.h.loop = q.nextInt(3) == 0; r.h.ls = std::floor(r.h.ppq); r.h.le = r.h.ls + .25 * (1 + q.nextInt(16));
			for (auto& o : r.out) o.clear(); r.run((int) (r.sr * .25), 1 + q.nextInt(1024)); for (int c = 0; c < 2; ++c) for (const float v : r.out[(size_t) c]) { if (! std::isfinite(v)) nan = true; top = juce::jmax(top, std::abs(v)); }
		}
		good[n] = ! nan && top < 60; msg[n] = num(rates[n] / 1000, 1) + " kHz, valori a caso: picco " + num(20 * std::log10(top), 1) + " dBFS" + (nan ? ", NaN" : "");
	});
	for (auto& t : th) t.join(); for (size_t i = 0; i < 4; ++i) check(good[i], msg[i]);
	auto cpu = [](const char* name, std::function<void(Rig&)> f, double sr = 48000, bool warm = true) { Rig r(sr, 256); f(r); if (warm) r.run((int) sr, 256); const auto t0 = juce::Time::getMillisecondCounterHiRes(); r.run((int) sr * 6, 256); const double pc = (juce::Time::getMillisecondCounterHiRes() - t0) / 60; check(pc < 25, juce::String("CPU ") + name + ": " + num(pc, 2) + "% di un core"); };
	cpu("a 48 kHz, fermo", [](Rig& r) { r.h.play = false; }); cpu("a 48 kHz, pattern iniziale", [](Rig&) {});
	auto full = [](Rig& r) { for (int t = 0; t < 8; ++t) { for (int i = 0; i < 16; ++i) r.put(t, i, .8f, { { Ratchet, 2 } }); r.ring(t, 16); r.set(P::trackId(t, P::Send), .5f); r.set(P::trackId(t, P::Drive), .5f); r.set(P::trackId(t, P::Tune), 7); r.set(P::trackId(t, P::Decay), 10000); for (size_t j = 0; j < 4; ++j) r.p.mods[(size_t) t].amount[j][j] = .2f; } };
	cpu("a 48 kHz, otto anelli pieni con modulazioni, Drive ed effetti", full); cpu("a 192 kHz, lo stesso", full, 192000);
}

// ---------------------------------------------------------------- finestra
static void photo(juce::Component& c, const juce::File& f) { const auto im = c.createComponentSnapshot(c.getLocalBounds(), true, 1.0f); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); }
struct Hand
{
	juce::Component& ed;
	juce::MouseEvent ev(juce::Component* c, juce::Point<float> p, juce::Point<float> d, int mods, int clicks, bool moved) { const auto now = juce::Time::getCurrentTime(); return { juce::Desktop::getInstance().getMainMouseSource(), c->getLocalPoint(&ed, p), juce::ModifierKeys(mods), 0, 0, 0, 0, 0, c, c, now, c->getLocalPoint(&ed, d), now, clicks, moved }; }
	void click(float x, float y, int mods = kLeft, int clicks = 1) { drag(x, y, x, y, mods, clicks); }
	void drag(float x, float y, float x1, float y1, int mods = kLeft, int clicks = 1) { const juce::Point<float> a(x, y), b(x1, y1); auto* c = ed.getComponentAt(a.toInt()); if (c == nullptr) { std::printf("      niente a %g,%g\n", x, y); return; } c->mouseDown(ev(c, a, a, mods, clicks, false)); if (a != b) for (int i = 1; i <= 8; ++i) c->mouseDrag(ev(c, a + (b - a) * ((float) i / 8), a, mods, clicks, true)); if (clicks > 1) c->mouseDoubleClick(ev(c, b, a, mods, clicks, false)); c->mouseUp(ev(c, b, a, mods, clicks, a != b)); }
};
static void ui(const juce::File& dir)
{
	Rig r(48000, 480); std::unique_ptr<juce::AudioProcessorEditor> ed(r.p.createEditor()); check(ed != nullptr && ed->getWidth() == 1200 && ed->getHeight() == 720, "finestra 1200 x 720"); ed->setVisible(true); auto* oe = dynamic_cast<OrbitDrumEditor*>(ed.get()); Hand h { *ed };
	r.put(0, 14, .5f, { { Cond, 6 } }); r.put(1, 15, .35f, { { Prob, .4f }, { Ratchet, 2 } }); r.put(3, 7, .6f); r.put(4, 12, .6f, { { Time, .12f } }); r.ring(5, 20); r.put(5, 9, .7f, { { Pitch, -3 } }); r.put(5, 17, .75f, { { Pitch, 5 } }); r.p.track = 2; r.set(P::trackId(2, P::Cutoff), 9000); r.p.mods[2].amount[0][3] = .25f; r.p.mods[2].amount[2][0] = .06f; r.p.mods[2].amount[3][3] = .2f; r.set(P::trackId(2, P::Send), .3f); r.live(4.4); photo(*ed, dir.getChildFile("OrbitDrum.png"));
	{ const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f); check(true, "disegno di tutta la finestra: " + num((juce::Time::getMillisecondCounterHiRes() - t0) / 20, 1) + " ms"); }
	h.click(711, 81); r.live(1.5); photo(*ed, dir.getChildFile("OrbitDrum_mod.png")); { h.drag(874, 170, 874, 110); check(r.p.mods[2].amount[1][0] > .3f, "Mod: una casella si trascina"); h.click(874, 170, kLeft, 2); check(r.p.mods[2].amount[1][0] == 0, "Mod: doppio clic azzera"); h.drag(774, 134, 774, 90); check(r.p.mods[2].rate[0] > 5, "Mod: Rate dell'LFO"); h.click(824, 134); check(r.p.mods[2].shape[0] == 1, "Mod: forma dell'LFO"); }
	h.click(767, 81); r.live(.2); photo(*ed, dir.getChildFile("OrbitDrum_outs.png")); h.click(780, 124); check(r.p.mods[0].pair == 1, "Outs: Kick su 3/4"); h.click(700, 124); check(r.p.mods[0].pair == 0, "Outs: Kick su 1/2"); h.click(655, 81);
	r.h.play = false; r.live(.1); r.h.ppq = 0; r.live(.1);
	{ h.click(202, 100); check(! r.p.bank.get(0, false, 0, 0).on && r.p.track == 0, "mappa: un clic spegne il passo 1 di Kick"); h.click(202, 100); check(r.p.bank.get(0, false, 0, 0).on, "e un altro lo riaccende"); }
	{ h.click(420, 123 + 33.5f); check(r.p.track == 1, "elenco: scelta dell'anello"); h.click(371, 123 + 33.5f); check(r.get(P::trackId(1, P::Mute)) > .5f, "elenco: mute"); h.click(220, 670); check(r.get(P::trackId(1, P::Mute)) < .5f, "tasto Mute"); h.click(230, 443); check(r.p.track == 3, "tasto della traccia"); }
	{ const float cw = 516.0f / 16; h.drag(628 + cw * 2.5f, 272, 628 + cw * 5.5f, 125); check(r.p.bank.get(0, false, 3, 5).on && r.p.bank.get(0, false, 3, 5)[Vel] > .9f, "valori dei passi: Vel si disegna"); h.click(628 + 64.6f * 4 + 20, 106); h.click(628 + cw * 5.5f, 125); check(r.p.bank.get(0, false, 3, 5)[Pitch] > 20, "Pitch"); h.click(628 + 64.6f * 7 + 20, 106); h.click(628 + cw * 5.5f, 235); check(r.p.bank.get(0, false, 3, 5)[Cond] > 1, "Cond"); h.click(648, 106); }
	{ h.drag(640, 340, 760, 330); check(std::abs(r.get(P::trackId(3, P::Start)) - .44f) < .03f, "campione: Start"); h.drag(1000, 330, 1040, 300); check(r.get(P::trackId(3, P::Cutoff)) < 2000 && r.get(P::trackId(3, P::Reso)) > .8f, "filtro: Cutoff e Reso"); }
	// ogni manopola e ogni tasto a parametro
	int dead = 0; for (const auto& [id, x, y] : std::vector<std::tuple<const char*, float, float>> { { "mswing", 779.0f, 498.0f }, { "chance", 844.0f, 498.0f }, { "mrotate", 909.0f, 498.0f }, { "mcutoff", 779.0f, 606.0f }, { "mdecay", 844.0f, 606.0f }, { "out", 909.0f, 606.0f }, { "fxtime", 991.0f, 498.0f }, { "fxfeedbk", 1059.0f, 498.0f }, { "fxdelay", 1127.0f, 498.0f }, { "fxreverb", 991.0f, 606.0f }, { "fxsize", 1059.0f, 606.0f }, { "fxduck", 1127.0f, 606.0f }, { "t4tune", 304.0f, 498.0f }, { "t4start", 352.0f, 498.0f }, { "t4decay", 400.0f, 498.0f }, { "t4level", 448.0f, 498.0f }, { "t4pan", 496.0f, 498.0f }, { "t4cutoff", 304.0f, 606.0f }, { "t4reso", 352.0f, 606.0f }, { "t4drive", 400.0f, 606.0f }, { "t4send", 448.0f, 606.0f } }) { const float a = r.get(id); h.drag(x, y, x, y + (r.p.apvts.getParameter(id)->getValue() > .5f ? 60.0f : -60.0f)); if (r.get(id) == a) { ++dead; std::printf("      ferma: %s\n", id); } h.click(x, y, kLeft, 2); } check(dead == 0, "tutte le manopole si muovono");
	{ int n = 0; const char* nm[] { "Steps", "Rate", "Rotate", "Auto rot", "Swing" }; for (int i = 0; i < 5; ++i) { const auto a = r.p.bank.ring(0, 3); const float x = 78 + 71.0f * (float) (i % 3), y = i < 3 ? 524.0f : 622.0f; h.drag(x, y, x, y - 50); const auto b = r.p.bank.ring(0, 3); if (a.steps == b.steps && a.rate == b.rate && a.rotate == b.rotate && a.autoRot == b.autoRot && a.swing == b.swing) { ++n; std::printf("      ferma: %s\n", nm[i]); } h.click(x, y, kLeft, 2); } const auto q = r.p.bank.ring(0, 3); check(n == 0 && q.steps == 16 && q.rate == 4 && q.rotate == 0 && q.autoRot == 0 && q.swing == 0, "manopole dell'anello e doppio clic"); }
	{ h.click(220, 644); check(r.get("divide") > .5f, "Divide"); h.click(220, 618); check(r.get("divide") < .5f, "Meter"); h.click(590, 573); check(r.get("fill") > .5f, "Fill"); h.click(590, 573); h.click(682, 573); check(r.get("rec") > .5f, "Rec"); h.click(682, 573);
	  h.click(575, 605); h.click(546 + 22, 430 + 104); check(r.get("pattern") > 12.5f, "tasto del pattern 13"); h.click(636, 605); check(r.p.bank.get(12, false, 0, 0).on && r.p.bank.ring(12, 2).steps == 12, "Copy e Paste"); h.click(68, 443); h.click(697, 605); check(! r.p.bank.get(12, false, 0, 0).on && r.p.bank.get(12, false, 1, 4).on, "Clear pulisce solo l'anello scelto");
	  int n = 0; for (int i = 0; i < 6 && n == 0; ++i) { h.click(590, 635); n = 0; for (int k = 0; k < 16; ++k) n += r.p.bank.get(12, false, 0, k).on; } check(n > 0, "Random: " + juce::String(n) + " passi"); for (int k = 0; k < 16; ++k) r.p.bank.put(12, false, 0, k, {}); for (int k : { 0, 1, 2, 3 }) r.put(0, k, .5f + .1f * (float) k, {}, 12); h.click(682, 635); check(r.p.bank.get(12, false, 0, 0).on && r.p.bank.get(12, false, 0, 4).on && r.p.bank.get(12, false, 0, 8).on && r.p.bank.get(12, false, 0, 12).on && ! r.p.bank.get(12, false, 0, 1).on, "Even: quattro colpi a distanza uguale"); const int before = r.hits(0); h.click(504, 443); r.run(480, 480); check(r.hits(0) == before + 1, "Hear"); }
	{ // casi estremi: 64 passi, giri veloci, tutto acceso, Fill
	  h.click(546 + 22, 430 + 13); for (int t = 0; t < 8; ++t) { r.ring(t, t < 3 ? 64 : 5 + 7 * t, t, t, t - 3, .1f * (float) (t % 4)); for (int i = 0; i < 64; ++i) if ((i * 5 + t) % 3) r.put(t, i, .3f + .1f * (float) (i % 8), { { Cond, (float) (i % 5 == 0 ? i % 22 : 0) }, { Prob, i % 7 ? 1.0f : .4f }, { Time, .1f * (float) (i % 5 - 2) } }); } r.set("divide", 1); r.set("fill", 1); r.p.mods[0].pair = 1; r.h.play = true; for (auto& a : r.p.mods[0].amount) for (size_t d = 0; d < 8; ++d) a[d] = (float) d / 4 - 1; r.live(1.2); photo(*ed, dir.getChildFile("x_pieno.png")); h.click(711, 81); r.live(.3); photo(*ed, dir.getChildFile("x_mod.png")); }
	{ ed->setSize(720, 432); r.live(.2); photo(*ed, dir.getChildFile("x_piccola.png")); oe->fileDragEnter({ "a.wav" }, 290, 130); photo(*ed, dir.getChildFile("x_drop.png")); oe->fileDragExit({}); check(oe->isInterestedInFileDrag({ "a.wav" }) && ! oe->isInterestedInFileDrag({ "a.txt" }), "accetta solo file audio"); ed.reset(); check(r.p.editorWidth == 720, "la larghezza della finestra si ricorda"); }
}
int main(int argc, char** argv)
{
	juce::ScopedJuceInitialiser_GUI gui; const juce::String part = argc > 1 ? argv[1] : "dsp"; const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 2 ? argv[2] : ".");
	if (part == "dsp") dsp(); else if (part == "use") use(); else if (part == "stress") stress(); else ui(dir);
	std::printf("%s\n", bad ? "FALLITO" : "TUTTO OK"); return bad ? 1 : 0;
}
