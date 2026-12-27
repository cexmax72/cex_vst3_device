#include "Processor.h"
#include "Editor.h"

using namespace cexcd;
namespace {
constexpr const char* kIds[] { "scale", "root", "prog", "ctype", "color", "ctime", "autokey", "density", "evolve", "breath", "drift", "length", "human", "melody", "sync", "step", "tempo", "play", "listen", "role", "send", "bars", "take", "lwave", "lsync", "lrate", "lphase", "rtype", "rsync", "rrate", "rsmooth", "etrig", "eloop", "eatt", "edec" };
enum { gScale, gRoot, gProg, gType, gColor, gTime, gAuto, gDensity, gEvolve, gBreath, gDrift, gLength, gHuman, gMelody, gSync, gStep, gTempo, gPlay, gListen, gRole, gSend, gBars, gTake, gLWave, gLSync, gLRate, gLPhase, gRType, gRSync, gRRate, gRSmooth, gETrig, gELoop, gEAtt, gEDec, gParts };
constexpr const char* kPartIds[] { "on", "dens", "vel", "oct", "chan" }; enum { pOn, pDens, pVel, pOct, pChan, pCount }; constexpr const char* kPartNames[] { "Melody", "Bass", "Chords", "Ghost", "Perc" };
constexpr const char* kSlotIds[] { "src", "cc", "cch", "depth" }; enum { sSrc, sCc, sCh, sDepth, sCount }; constexpr int gSlots = gParts + kParts * pCount;
static_assert(std::size(kIds) == gParts && std::size(kPartIds) == pCount && std::size(kSlotIds) == sCount);
double envTime(double v) { return .005 * std::pow(1600, v / 100); }
juce::String timeText(double s) { return s < 1 ? juce::String(juce::roundToInt(s * 1000)) + " ms" : juce::String(s, 1) + " s"; }
double steady() { return juce::Time::getMillisecondCounterHiRes(); }
}

juce::AudioProcessorValueTreeState::ParameterLayout ConductorProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using IA = juce::AudioParameterIntAttributes; using S = juce::String; juce::AudioProcessorValueTreeState::ParameterLayout l; using Text = std::function<S(float)>;
	auto b = [&](const S& id, const S& name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, def)); };
	auto c = [&](const S& id, const S& name, juce::StringArray v, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, v, def)); };
	auto n = [&](const S& id, const S& name, int lo, int hi, int def, bool sign = false) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, lo, hi, def, sign ? IA().withStringFromValueFunction([](int v, int) { return v > 0 ? "+" + S(v) : S(v); }) : IA())); };
	auto f = [&](const S& id, const S& name, float lo, float hi, float def, Text t) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, juce::NormalisableRange<float>(lo, hi), def, FA().withStringFromValueFunction([t](float v, int) { return t(v); }))); };
	const Text pc = [](float v) { return S(juce::roundToInt(v)) + "%"; }, rate = [](float v) { const double h = freeRate(v / 100); return S(h, h < 1 ? 2 : 1) + " Hz"; };
	juce::StringArray scales, roots; for (auto* s : kScaleName) scales.add(s); for (auto* s : kNote) roots.add(S::fromUTF8(s));
	c("scale", "Scale", scales, 0); c("root", "Root", roots, 0); c("prog", "Progression", { "Classic", "Pedal", "Falling", "Rising", "Wander" }, 0); c("ctype", "Chord Type", { "Color", "Triad", "Seventh", "Sus", "Quartal", "Open 5ths", "Cluster", "Drone" }, 0); f("color", "Color", 0, 100, 50, pc); c("ctime", "Chord Time", { "1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" }, 3); b("autokey", "Auto Key", true);
	const float dens[] { 50, 35, 60, 25, 40 }; const int vel[] { 90, 95, 65, 40, 80 }, oct[] { 1, -2, 0, 2, 0 }, ch[] { 1, 2, 3, 4, 10 }; for (int i = 0; i < kParts; ++i) f("dens" + S(i + 1), S(kPartNames[i]) + " Density", 0, 100, dens[i], pc);
	f("density", "Density", 0, 100, 70, pc); f("evolve", "Evolve", 0, 100, 30, pc); f("breath", "Breath", 0, 100, 40, pc); f("drift", "Drift", 0, 100, 20, pc); f("length", "Length", -2, 2, 0, [](float v) { return S(std::pow(2.0f, v), 2) + S::fromUTF8("\xc3\x97"); }); f("human", "Human", 0, 50, 12, [](float v) { return S(juce::roundToInt(v)) + " ms"; });
	c("melody", "Melody Mode", { "Free", "Up", "Down", "Up / Down", "Converge", "Random", "Pedal", "Wave", "Motif", "Answer", "Long", "Canon" }, 0); b("sync", "Sync", true); c("step", "Step", { "1/4", "1/8", "1/16" }, 1); f("tempo", "Tempo", 30, 200, 90, [](float v) { return S(juce::roundToInt(v)) + " BPM"; }); b("play", "Play", true); b("listen", "Listen", false);
	c("role", "Role", { "conducts link 1", "conducts link 2", "conducts link 3", "conducts link 4", "follows link 1", "follows link 2", "follows link 3", "follows link 4" }, 0); c("send", "This copy sends", { "sends all the parts", "sends Melody", "sends Bass", "sends Chords", "sends Ghost", "sends Perc" }, 0); c("bars", "Clip Bars", { "4 bars", "8 bars", "16 bars", "32 bars", "64 bars", "128 bars" }, 2); n("take", "Take", 1, 250, 1);
	for (int i = 0; i < kParts; ++i) { const S k(i + 1), t = S(kPartNames[i]) + " "; b("on" + k, t + "On", true); n("vel" + k, t + "Velocity", 1, 127, vel[i]); n("oct" + k, t + "Octave", -3, 3, oct[i], true); n("chan" + k, t + "Channel", 1, 16, ch[i]); }
	c("lwave", "LFO Wave", { "Sine", "Triangle", "Ramp up", "Ramp down", "Square" }, 0); b("lsync", "LFO Sync", true); f("lrate", "LFO Rate", 0, 100, 50, rate); f("lphase", "LFO Phase", 0, 360, 0, [](float v) { return S(juce::roundToInt(v)) + S::fromUTF8("\xc2\xb0"); });
	c("rtype", "Random Type", { "Walk", "Steps", "Lorenz" }, 0); b("rsync", "Random Sync", false); f("rrate", "Random Rate", 0, 100, 40, rate); f("rsmooth", "Random Smooth", 0, 100, 60, pc);
	const Text tm = [](float v) { return timeText(envTime(v)); }; c("etrig", "Envelope Trigger", { "on notes", "gate", "on chords" }, 0); b("eloop", "Envelope Loop", false); f("eatt", "Envelope Attack", 0, 100, 18.8f, tm); f("edec", "Envelope Decay", 0, 100, 74.3f, tm);
	const int cc[] { 1, 74, 71, 11, 20, 21, 22, 23 }; for (int i = 0; i < kSlots; ++i) { const S k(i + 1), t = "CC " + k + " "; c("src" + k, t + "Source", { "Off", "LFO", "Random", "Envelope", "Velocity", "Pitch", "Evolve", "Breath", "Chord" }, 0); n("cc" + k, t + "Number", 0, 127, cc[i]); n("cch" + k, t + "Channel", 1, 16, 1); f("depth" + k, t + "Depth", -100, 100, 100, [](float v) { const int r = juce::roundToInt(v); return (r > 0 ? "+" : "") + S(r) + "%"; }); }
	return l;
}

ConductorProcessor::ConductorProcessor() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Conductor", layout()), snapshots(apvts, { "play", "sync", "listen", "role", "send", "bars", "chan1", "chan2", "chan3", "chan4", "chan5" })
{
	for (size_t i = 0; i < gParts; ++i) gp[i] = apvts.getRawParameterValue(kIds[i]); for (int p = 0; p < kParts; ++p) for (int i = 0; i < pCount; ++i) gp[(size_t) (gParts + p * pCount + i)] = apvts.getRawParameterValue(juce::String(kPartIds[i]) + juce::String(p + 1)); for (int p = 0; p < kSlots; ++p) for (int i = 0; i < sCount; ++i) gp[(size_t) (gSlots + p * sCount + i)] = apvts.getRawParameterValue(juce::String(kSlotIds[i]) + juce::String(p + 1));
	out.ensureSize(16384); for (auto& o : owner) o.fill(-1); shared.core.s = core.s = settings();
}

Settings ConductorProcessor::settings() const
{
	auto g = [this](int i) { return gp[(size_t) i]->load(std::memory_order_relaxed); }; auto n = [&](int i, int lo, int hi) { return juce::jlimit(lo, hi, juce::roundToInt(g(i))); }; auto b = [&](int i) { return g(i) > .5f; }; auto u = [&](int i) { return juce::jlimit(0.0, 1.0, (double) g(i) / 100); }; Settings s;
	s.scale = n(gScale, 0, kScales - 1); s.root = n(gRoot, 0, 11); s.progression = n(gProg, 0, 4); s.type = n(gType, 0, 7); s.color = u(gColor); s.time = n(gTime, 0, 5); s.autoKey = b(gAuto); s.density = u(gDensity); s.evolve = u(gEvolve); s.breath = u(gBreath); s.drift = u(gDrift); s.length = std::pow(2.0, juce::jlimit(-2.0, 2.0, (double) g(gLength))); s.human = juce::jlimit(0.0, 50.0, (double) g(gHuman)); s.melody = n(gMelody, 0, 11);
	s.sync = b(gSync); s.step = n(gStep, 0, 2); s.tempo = juce::jlimit(30.0, 200.0, (double) g(gTempo)); s.play = b(gPlay); s.take = n(gTake, 1, 250); s.bps = (s.sync ? shown.bpm.load() : s.tempo) / 60; s.bar = s.sync ? shown.bar.load() : 4;
	for (int p = 0; p < kParts; ++p) { auto& q = s.part[(size_t) p]; const int o = gParts + p * pCount; q.on = b(o + pOn); q.density = u(o + pDens); q.velocity = n(o + pVel, 1, 127); q.octave = n(o + pOct, -3, 3); } return s;
}
MoverSettings ConductorProcessor::moverSettings() const
{
	auto g = [this](int i) { return (double) gp[(size_t) i]->load(std::memory_order_relaxed); }; MoverSettings s; s.wave = juce::roundToInt(g(gLWave)); s.lfoSync = g(gLSync) > .5; s.lfoRate = g(gLRate) / 100; s.phase = g(gLPhase); s.chance = juce::roundToInt(g(gRType)); s.chanceSync = g(gRSync) > .5; s.chanceRate = g(gRRate) / 100; s.smooth = g(gRSmooth) / 100; s.trigger = juce::roundToInt(g(gETrig)); s.loop = g(gELoop) > .5; s.attack = envTime(g(gEAtt)); s.decay = envTime(g(gEDec));
	for (int i = 0; i < kSlots; ++i) { const int o = gSlots + i * sCount; s.slot[(size_t) i] = { juce::roundToInt(g(o + sSrc)), juce::jlimit(0, 127, juce::roundToInt(g(o + sCc))), juce::jlimit(1, 16, juce::roundToInt(g(o + sCh))), g(o + sDepth) / 100 }; } return s;
}
bool ConductorProcessor::found() const { return steady() - Link::get(value("role") & 3).alive.load() < 1500; }
void ConductorProcessor::press(int act) { const int i = pressIn.load(); pressed[(size_t) (i & 15)] = act; pressIn = i + 1; }
void ConductorProcessor::newTake() { auto& p = *apvts.getParameter("take"); p.beginChangeGesture(); p.setValueNotifyingHost(p.convertTo0to1((float) (value("take") % 250 + 1))); p.endChangeGesture(); }

// ---- la musica in fila
void Score::close(int part, double t) { auto& l = notes[(size_t) part]; for (size_t i = l.size(); i-- > 0;) if (l[i].off > t) l[i].off = juce::jmax(l[i].on, t); }
void Score::note(int part, double on, double off, int pitch, int vel)
{
	auto& l = notes[(size_t) part]; for (size_t i = l.size(); i-- > 0;) { auto& x = l[i]; if (x.pitch != pitch) continue; if (std::abs(x.on - on) < 1e-4 && x.off > x.on) return; if (x.on < on && x.off > on) x.off = on; if (x.on > on && off > x.on && x.off > x.on) off = x.on; if (x.on < on - 64) break; } l.push_back({ on, off, pitch, vel });
}
void Score::add(const Event& e, double bar)
{
	switch (e.type) {
		case Event::NoteOn: note(e.part, e.t, e.t + e.len, e.pitch, e.vel); break; case Event::Release: close(e.part, e.t); break; case Event::Halt: for (int p = 0; p < kParts; ++p) close(p, e.t); break;
		case Event::NewChord: chords.push_back({ e.t, e.chord }); break; case Event::Bar: bars.push_back({ e.t, (int) std::floor(e.song / bar + 1e-3) + 1 }); break; case Event::BreathOn: breaths.push_back({ e.t, open }); break; case Event::BreathOff: if (! breaths.empty() && breaths.back().off == open) breaths.back().off = e.t; break;
	}
}
void Score::forget(double t)
{
	for (auto& l : notes) std::erase_if(l, [t](const Note& n) { return n.off < t; }); std::erase_if(bars, [t](const Bar& b) { return b.t < t; }); std::erase_if(breaths, [t](const Breath& b) { return b.off < t; }); while (chords.size() > 1 && chords[1].t < t) chords.erase(chords.begin());
}
void ConductorProcessor::Look::held(Score& s) const { for (int i = 0; i < voices.size(); ++i) { const auto& v = voices[i]; s.note(v.part, core.t + v.on * ps, core.t + v.off * ps, v.pitch, v.vel); } }
ConductorProcessor::Look ConductorProcessor::now() const
{
	Look l; { const juce::SpinLock::ScopedLockType k(share); l = shared; } const auto s = settings(); auto& c = l.core; if (! c.live && (c.count == 0 || ! (c.s == s))) c.ready(s, c.pos); c.s = s; if (c.live) c.setStep(); return l;
}
ConductorProcessor::Clip ConductorProcessor::clip(int bars) const
{
	Clip k; auto l = now(); auto& c = l.core; Score s; l.held(s); k.beats = bars * c.s.bar; double from = -1; const double first = c.t;
	for (int i = 0; i < 200000 && (from < 0 || c.t + c.ahead() < from + k.beats + .5); ++i) c.one([&](const Event& e) { if (e.type == Event::Bar && from < 0 && e.t > first - 1e-9) from = e.t; if (e.type == Event::NewChord && (from < 0 || e.t <= from + 1e-9 || k.key.isEmpty())) k.key = juce::String::fromUTF8(keyName(e.chord.key, e.chord.scale).c_str()); s.add(e, c.s.bar); });
	if (k.key.isEmpty()) k.key = juce::String::fromUTF8(keyName(l.core.c.key, l.core.c.scl).c_str());
	for (int p = 0; p < kParts; ++p) {
		auto& m = k.part[(size_t) p]; const int ch = value("chan" + juce::String(p + 1));
		for (const auto& x : s.notes[(size_t) p]) { const double a = std::round(juce::jmax(0.0, x.on - from) * 960), b = std::round(juce::jmin(k.beats, x.off - from) * 960); if (x.on - from >= k.beats - 1e-6 || b < a + 2) continue; m.addEvent(juce::MidiMessage::noteOn(ch, x.pitch, (juce::uint8) x.vel), a); m.addEvent(juce::MidiMessage::noteOff(ch, x.pitch), b); }
		m.sort(); m.updateMatchedPairs();
	}
	return k;
}

// ---- suono
void ConductorProcessor::prepareToPlay(double r, int) { sr = r; voices.clear(); band.prepare(r); movers.prepare(r); for (auto& o : owner) o.fill(-1); core.live = false; own = 0; role = -1; shown.run = false; }
void ConductorProcessor::halt() { voices.release(-1, 0); }
void ConductorProcessor::keep(const Event& e) { const auto w = fifo.write(1); if (w.blockSize1 > 0) log[(size_t) w.startIndex1] = e; }

// un evento diventa note qui, e chi dirige lo racconta a chi segue
void ConductorProcessor::say(const Event& e, bool tell)
{
	keep(e); const double at = (e.t - core.t) / ps; const bool mine = send == 0 || send == e.part + 1;
	if (e.type == Event::NoteOn) voices.add(e.part, e.pitch, e.vel, mine ? chan[(size_t) e.part] : 0, at, at + e.len / ps); else if (e.type == Event::Release) voices.release(e.part, at); else if (e.type == Event::Halt) halt(); else if (e.type == Event::NewChord) chordIn = juce::jmax(0, (int) at);
	if (tell) Link::get(role & 3).put({ e, core.s.sync, core.s.bps, steady() + (e.t - core.t) / core.s.bps * 1000, this });
}

void ConductorProcessor::conduct(const cexpm::Clock& c, int n)
{
	auto s = settings(); const double beats = c.bpm / 60 * n / sr.load(); const bool on = s.play && (! s.sync || c.playing); auto tell = [this](const Event& e) { say(e, true); };
	while (pressOut != pressIn.load()) { const int a = pressed[(size_t) (pressOut++ & 15)]; if (core.live) core.act(a, tell); else if (a == Composer::NewKey || a >= Composer::Jump0 || a == Composer::Next) core.early.add(a); }
	if (core.live && (! on || wasSync != s.sync)) { core.live = false; Event e; e.type = Event::Halt; e.t = core.t; say(e, true); own = 0; }
	wasSync = s.sync; double b = s.sync ? c.ppq : own; shown.run = on;
	if (! on) { core.t = 0; core.loop = false; if (! (core.s == s) || core.pos != b || core.count == 0 || core.early.n != early) { core.ready(s, b); core.count = juce::jmax<juce::int64>(1, core.count); early = core.early.n; } core.live = false; return; }      // fermo: pronto a partire da qui
	if (! core.live) { core.loop = false; core.t = 0; Event e; e.type = Event::Halt; e.step = -1; keep(e); core.ready(s, b); core.early.clear(); early = 0; movers.forget(); }
	else if (s.sync) {
		const double ll = c.loopEnd - c.loopStart; if (c.loop && ll > 1e-6 && last < c.loopEnd && b >= c.loopEnd - 1e-9 && b < c.loopEnd + c.block) b -= ll; const double off = b - core.pos;
		if (std::abs(off) < .02) core.pos += off * .05; else { core.pos = b; Event e; e.type = Event::Halt; e.t = core.t; say(e, true); core.align(0); core.c.jumped(); }
	}
	last = b; core.s = s; core.setLoop(s.sync && c.loop && c.loopEnd - c.loopStart > 1e-6, c.loopStart, c.loopEnd); core.setStep();
	for (int i = 0; i < 4096 && core.ahead() < beats + look * s.bps; ++i) core.one(tell);
	auto& bus = Link::get(role & 3); bus.alive = steady(); bus.evolve = (float) core.c.slow(); bus.breath = core.c.breathLeft > 0; bus.chord = (float) core.c.cur / 3; bus.free = ! s.sync; bus.bps = s.bps;
}
void ConductorProcessor::follow(const cexpm::Clock& c, int n)
{
	auto& bus = Link::get(role & 3); const bool here = steady() - bus.alive.load() < 1500; pressOut = pressIn.load(); auto s = settings(); core.s = s; core.live = false; const bool on = here && s.play && (bus.free || c.playing); shown.run = on; if (! on && voices.size() > 0) halt();
	const juce::SpinLock::ScopedTryLockType l(bus.lock); if (! l.isLocked()) return; read = juce::jmax(read, bus.written - Link::size);
	for (; read < bus.written; ++read) {
		const auto& i = bus.ring[(size_t) (read % Link::size)]; auto e = i.e; double beats = i.sync ? e.song - c.ppq : (i.when - steady()) / 1000 * i.bps; if (i.sync && c.loop && beats < -(c.loopEnd - c.loopStart) / 2) beats += c.loopEnd - c.loopStart; if (i.sync && ! c.playing && e.type == Event::NoteOn) continue;
		if (std::abs(beats) > 8) { if (e.type == Event::NoteOn) continue; beats = 0; } ps = i.bps / sr.load(); beats = juce::jmax(0.0, beats); e.t = core.t + beats; if (s.play || e.type != Event::NoteOn) say(e, false);
	}
	juce::ignoreUnused(n);
}

void ConductorProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0) return; out.clear(); const auto rx = std::memory_order_relaxed; const double rate = sr.load(rx);
	Clock c; double bar = 4; if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) {
		if (const auto b = p->getBpm(); b.hasValue() && *b > 0) c.bpm = juce::jlimit(10.0, 999.0, *b); if (const auto q = p->getPpqPosition(); q.hasValue()) { c.ppq = *q; c.playing = p->getIsPlaying(); }
		if (const auto q = p->getTimeSignature(); q.hasValue() && q->numerator > 0 && q->denominator > 0) bar = juce::jlimit(.5, 16.0, 4.0 * q->numerator / q->denominator); if (const auto q = p->getLoopPoints(); q.hasValue() && p->getIsLooping()) { c.loop = true; c.loopStart = q->ppqStart; c.loopEnd = q->ppqEnd; }
	}
	shown.bpm.store(c.bpm, rx); shown.bar.store(bar, rx); const bool listen = gp[gListen]->load(rx) > .5f;
	const int newRole = juce::jlimit(0, 7, juce::roundToInt(gp[gRole]->load(rx))), newSend = juce::jlimit(0, kParts, juce::roundToInt(gp[gSend]->load(rx))); if (newRole != role || newSend != send) { if (role >= 0) { halt(); if (core.live && role < 4) { Event e; e.type = Event::Halt; e.t = core.t; Link::get(role).put({ e, true, 2, steady(), this }); } } if (newRole != role) { Event e; e.type = Event::Halt; e.step = -1; keep(e); core.live = false; read = Link::get(newRole & 3).written; } role = newRole; send = newSend; }
	for (int p = 0; p < kParts; ++p) chan[(size_t) p] = juce::jlimit(1, 16, juce::roundToInt(gp[(size_t) (gParts + p * pCount + pChan)]->load(rx)));
	const auto& boss = Link::get(role & 3); const bool synced = role < 4 ? gp[gSync]->load(rx) > .5f : ! boss.free.load(); if (! synced) c.bpm = role < 4 ? juce::jlimit(30.0, 200.0, (double) gp[gTempo]->load(rx)) : boss.bps.load() * 60; shown.waits.store(synced && ! c.playing, rx); c.block = n * c.bpm / 60 / rate * 1.01; ps = c.bpm / 60 / rate; look = .03 + 2.0 * n / rate;      // in anticipo: Human puo' suonare prima, e chi segue deve fare in tempo a leggere
	if (role < 4) conduct(c, n); else follow(c, n);
	voices.run(n, [&](int at, const Voices::Voice& v) {
		if (v.ch == 0) return; 		auto& o = owner[(size_t) (v.ch - 1)][(size_t) v.pitch]; if (o >= 0) { out.addEvent(juce::MidiMessage::noteOff(v.ch, v.pitch), at); movers.noteOff(v.ch, v.pitch); } o = v.part; out.addEvent(juce::MidiMessage::noteOn(v.ch, v.pitch, (juce::uint8) v.vel), at); movers.note(v.ch, v.pitch, v.vel); if (listen) band.on(at, v.part, v.pitch, v.vel);
	}, [&](int at, const Voices::Voice& v) { if (v.ch == 0) return; band.off(at, v.part, v.pitch); auto& o = owner[(size_t) (v.ch - 1)][(size_t) v.pitch]; if (o != v.part) return; o = -1; out.addEvent(juce::MidiMessage::noteOff(v.ch, v.pitch), at); movers.noteOff(v.ch, v.pitch); });
	const auto ms = moverSettings(); auto& bus = Link::get(role & 3); const bool f = role >= 4; const double song = synced ? c.ppq : core.pos, ev = f ? bus.evolve.load() : core.c.slow(), ch = f ? bus.chord.load() : core.c.cur / 3.0; const bool br = f ? bus.breath.load() : core.live && core.c.breathLeft > 0;
	for (int i = 0; i < n;) { const int m = juce::jmin(n - i, juce::jmax(64, (int) (rate * .005))); if (chordIn >= 0 && (chordIn -= m) < 0) movers.newChord(); movers.run(ms, m, song + (shown.run ? i * ps : 0), ev, br, ch, [&](int k, int v) { const auto& q = ms.slot[(size_t) k]; out.addEvent(juce::MidiMessage::controllerEvent(q.channel, q.cc, v), i); }); i += m; }
	shown.lfo.store(movers.lfo, rx); shown.chance.store(movers.chance, rx); shown.lfoPos.store(movers.lfoPos, rx); shown.chancePos.store(movers.chancePos, rx); int env = 0; for (const auto& q : ms.slot) if (q.source == Envelope) { env = q.channel - 1; break; } shown.envelope.store(movers.envelope[(size_t) env], rx); for (size_t i = 0; i < kSlots; ++i) shown.slot[i].store((float) movers.out[i], rx);
	if (shown.run) { core.move(n * ps); own += synced ? 0 : n * ps; }
	out.addEvents(midi, 0, n, 0); midi.swapWith(out); band.add(buf.getWritePointer(0), buf.getWritePointer(juce::jmin(1, buf.getNumChannels() - 1)), n);
	{ const juce::SpinLock::ScopedTryLockType l(share); if (l.isLocked()) { shared.core = core; shared.voices = voices; shared.ps = ps; } }
}
void ConductorProcessor::processBlockBypassed(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	buf.clear(); if (voices.size() > 0) { voices.release(-1, 0); out.clear(); voices.run(juce::jmax(2, buf.getNumSamples()), [](int, const Voices::Voice&) {}, [&](int, const Voices::Voice& v) { if (v.ch == 0) return; auto& o = owner[(size_t) (v.ch - 1)][(size_t) v.pitch]; if (o == v.part) { o = -1; out.addEvent(juce::MidiMessage::noteOff(v.ch, v.pitch), 0); } }); voices.clear(); band.halt(); out.addEvents(midi, 0, -1, 0); midi.swapWith(out); }
	if (core.live && role < 4) { Event e; e.type = Event::Halt; Link::get(role).put({ e, true, 2, steady(), this }); } core.live = false; shown.run = false;
}

// ---- stato: parametri e snapshot
void ConductorProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr); if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void ConductorProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy()); editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
}

juce::AudioProcessorEditor* ConductorProcessor::createEditor() { return new ConductorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ConductorProcessor(); }
