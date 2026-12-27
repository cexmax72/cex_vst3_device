#include "Processor.h"
#include "Editor.h"

using namespace cexsh; using E = ShatterEngine; using S = juce::String;
namespace {
constexpr const char* kGlobal[] { "", "scene", "chance", "chaos", "filter", "mix", "steps", "seed", "level", "rate", "quantize", "trigger", "loop", "pattern" };
enum { gNone, gScene, gChance, gChaos, gFilter, gMix, gSteps, gSeed, gLevel, gRate, gQuant, gTrig, gLoop, gPattern, gPunch };
constexpr double kRates[6] { .125, 1.0 / 6, .25, 1.0 / 3, .5, 1 };
S sign(float v, int d) { const S n(v, d); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n); }
S pc(float v) { return S(juce::roundToInt(v * 100)) + "%"; }
S hz(float f) { return f >= 1000 ? S(f / 1000, f < 10000 ? 1 : 0) + " kHz" : S(juce::roundToInt(f)) + " Hz"; }
S semi(float v) { return sign(std::floor((v - .5f) * 24 + .5f), 0) + " st"; }
S whole0(float v) { return S(juce::roundToInt(v)); }
}

S ShatterProcessor::filterText(float v) { const float f = v * 2 - 1; return std::abs(f) <= .02f ? S("Off") : f < 0 ? "LP " + hz(60 * std::pow(333.0f, 1 + f)) : "HP " + hz(20 * std::pow(500.0f, f)); }
S ShatterProcessor::text(int l, int i, float v) const
{
	if (l == kRandom) return pc(v);
	if (i == 4) return filterText(v);
	if (i == 5) { const int p = juce::roundToInt((v - .5f) * 100); return p ? S(std::abs(p)) + (p < 0 ? " L" : " R") : S("C"); }
	if (i == 6) return sign(v * 36 - 24, 1) + " dB";
	if (i > 6) return pc(v);
	const auto div = [&] { return S(kDivNames[juce::jlimit(0, 13, (int) std::floor(v * 13 + .5f))]); };
	switch (l * 4 + i) {
		case 0: case 4: case 12: case 20: case 24: return div();
		case 1: return pc(v * .6f); case 2: case 11: case 15: return semi(v); case 3: return sign((v - .5f) * 200, 0) + "%";
		case 6: return S(1 + (int) std::floor(v * 15 + .5f)) + " back"; case 9: return whole0(10 * std::pow(20.0f, v)) + " ms"; case 14: return S(std::pow(50.0f, v), v < .59f ? 1 : 0) + " ms";
		case 16: case 21: return pc(.05f + .95f * v); case 17: return S(std::pow(4.0f, v * 2 - 1), 2); case 18: { constexpr const char* m[] { "Stop", "Start", "Both" }; return m[juce::jlimit(0, 2, (int) std::floor(v * 2 + .5f))]; }
		case 25: return pc(v * .95f); case 28: return whole0(v * 42) + " dB"; case 29: { constexpr const char* m[] { "Soft", "Hard", "Fold", "Rectify" }; return m[juce::jlimit(0, 3, (int) std::floor(v * 3 + .5f))]; }
		case 30: return hz(400 * std::pow(50.0f, v)); case 32: return hz(200 * std::pow(240.0f, v)); case 33: return S(1 + v * 15, 1) + " bit"; case 36: return hz(std::pow(5000.0f, v)); case 38: return sign((v - .5f) * 6, 1) + " oct"; case 39: return whole0(v * 180) + S::fromUTF8("\xc2\xb0");
		default: return pc(v);
	}
}

juce::AudioProcessorValueTreeState::ParameterLayout ShatterProcessor::layout(ShatterProcessor* me)
{
	using FA = juce::AudioParameterFloatAttributes; juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return pc(v); }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100; });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return v <= -69.9f ? S("off") : sign(v, 1) + " dB"; }).withValueFromStringFunction([](const S& s) { return s.trim().equalsIgnoreCase("off") ? -70.0f : s.getFloatValue(); });
	const auto cut = FA().withStringFromValueFunction([](float v, int) { return v > .994f ? S("Off") : hz(80 * std::pow(250.0f, v)); });
	auto f = [&](const S& id, const S& name, juce::NormalisableRange<float> r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto b = [&](const S& id, const S& name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, def)); };
	auto c = [&](const S& id, const S& name, juce::StringArray v, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, v, def)); };
	auto n = [&](const S& id, const S& name, int lo, int hi, int def) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), name, lo, hi, def)); };
	n("scene", "Scene", 1, kScenes, 1); f("chance", "Chance", { 0, 1 }, 1, pct); f("chaos", "Chaos", { 0, 1 }, 0, pct); f("filter", "Filter", { 0, 1 }, 1, cut); f("mix", "Mix", { 0, 1 }, 1, pct); n("steps", "Steps", 1, 16, 16); c("rate", "Rate", { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4" }, 2); f("level", "Level", { -70, 6 }, 0, db);
	c("effect", "Effect", juce::StringArray(kLaneNames, kLanes), 0); constexpr const char* q[] { "Param 1", "Param 2", "Param 3", "Param 4", "FX Filter", "FX Pan", "FX Volume", "FX Mix" };
	for (int i = 0; i < 8; ++i) f("q" + S(i), q[i], { 0, 1 }, startValue(0, i), FA().withStringFromValueFunction([me, i](float v, int) { return me->apvts.getRawParameterValue("effect") == nullptr ? pc(v) : me->text(me->effect(), i, v); }));
	for (int k = 0; k < kEffects; ++k) b("punch" + S(k), "Punch " + S(kLaneNames[k]), false);
	c("quantize", "Quantize", { "Off", "1/4", "1 Bar", "2 Bars", "4 Bars" }, 2); c("trigger", "Trigger", { "Latch", "Gate" }, 0); b("loop", "Loop", true); b("pattern", "Pattern", true); n("seed", "Seed", 0, 127, 1);
	return l;
}

ShatterProcessor::ShatterProcessor() : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo(), true).withOutput("Out", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "Shatter", layout(this)),
	cells((size_t) Bank::kCellSize), values((size_t) Bank::kParSize), st(600)
{
	for (size_t i = 1; i < std::size(kGlobal); ++i) gp[i] = apvts.getRawParameterValue(kGlobal[i]);
	for (int k = 0; k < kEffects; ++k) gp[(size_t) (gPunch + k)] = apvts.getRawParameterValue("punch" + S(k));
	engine.bind_dat({ cells.data(), Bank::kCellSize, 1 }); engine.bind_par({ values.data(), Bank::kParSize, 1 }); engine.bind_st({ st.data(), 600, 1 }); bank.demo();
	apvts.addParameterListener("scene", this); for (int i = 0; i < 8; ++i) apvts.addParameterListener("q" + S(i), this); startTimerHz(30);
}
ShatterProcessor::~ShatterProcessor() { stopTimer(); apvts.removeParameterListener("scene", this); for (int i = 0; i < 8; ++i) apvts.removeParameterListener("q" + S(i), this); }

// Gli otto parametri "Param / FX" valgono per l'effetto scelto nella scena scelta. Quando la scelta cambia, sync() li aggiorna: quelle scritture non tornano nella scena
void ShatterProcessor::parameterChanged(const S& id, float v)
{
	if (pushing && juce::MessageManager::existsAndIsCurrentThread()) return;
	if (id == "scene") sceneNow = juce::jlimit(0, kScenes - 1, juce::roundToInt(v) - 1); else if (id[0] == 'q') { const int i = id.getTrailingIntValue(), s = scene(), l = effect(); if (std::abs(bank.value(s, l, i) - v) > 1e-6f) bank.setValue(s, l, i, v); }
}
void ShatterProcessor::sync()
{
	const juce::ScopedValueSetter<bool> w(pushing, true); auto set = [this](const S& id, float real) { auto* p = apvts.getParameter(id); const float v = p->convertTo0to1(real); if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v); };
	if (const int k = noted; k != seenNoted) { seenNoted = k; set("scene", (float) scene() + 1); }                // la scena scelta da una nota
	const int s = scene(), l = effect(); for (int i = 0; i < 8; ++i) set("q" + S(i), bank.value(s, l, i));
}
void ShatterProcessor::keep() { before = { scene(), bank.get(scene()) }; }
bool ShatterProcessor::undo()
{
	if (! before) return false; const auto [s, q] = *before; before = { s, bank.get(s) }; bank.put(s, q); if (s != scene()) { auto* p = apvts.getParameter("scene"); p->setValueNotifyingHost(p->convertTo0to1((float) s + 1)); } sync(); return true;
}

void ShatterProcessor::prepareToPlay(double sr, int)
{
	engine.prepare(sr); engine.seedNoise(0x51A7u); std::fill(st.begin(), st.end(), 0.0f); seenCells = seenValues = 0; down = {}; offset = 0; wasPlaying = false; bin = -1; top = {}; mask = 0; tick = 0; seenResets = resets;
	for (auto& r : shown.wave) for (auto& v : r) v = 0; for (auto& a : shown.active) a = 0; for (auto& v : shown.level) v = 0; shown.in = shown.out = 0; shown.running = false; shown.pos = 0; shown.cycle = 0;
}

void ShatterProcessor::draw(const double* o, float in)
{
	constexpr auto rx = std::memory_order_relaxed; const double steps = juce::jmax(1, juce::roundToInt(gp[gSteps]->load(rx))); const int b = juce::jlimit(0, kBins - 1, (int) (o[12] / steps * kBins));
	if (b != bin) {
		if (bin >= 0) for (int k = bin, n = (b - bin + kBins) % kBins > 8 ? 1 : 8; k != b && n > 0; k = (k + 1) % kBins, --n) { for (size_t r = 0; r < kRows; ++r) shown.wave[r][(size_t) k].store(top[r], rx); shown.active[(size_t) k].store(mask, rx); }
		bin = b; top = {}; mask = 0;
	}
	top[0] = juce::jmax(top[0], in); for (size_t r = 1; r < kRows - 1; ++r) top[r] = juce::jmax(top[r], (float) o[r + 1]); top[kRows - 1] = juce::jmax(top[kRows - 1], (float) std::abs(o[0]), (float) std::abs(o[1]));
	if (--tick < 0) { tick = 31; for (size_t k = 0; k < kEffects; ++k) { shown.level[k].store(st[4 + k], rx); if (st[4 + k] > .5f) mask = (uint16_t) (mask | 1 << k); } shown.pos.store(o[12], rx); shown.cycle.store(o[14], rx); shown.scene.store((int) st[1], rx); shown.on.store(st[2] > .5f, rx); }
}

void ShatterProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); constexpr auto rx = std::memory_order_relaxed; if (n == 0) { midi.clear(); return; }
	double bpm = 120, ppq = lastBeat, bar = 4, ls = 0, le = 0; bool play = false;
	if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) {
		if (const auto b = p->getBpm(); b.hasValue() && *b > 0) bpm = *b;
		if (const auto q = p->getPpqPosition(); q.hasValue()) { ppq = *q; play = p->getIsPlaying(); }
		if (const auto q = p->getTimeSignature(); q.hasValue() && q->numerator > 0 && q->denominator > 0) bar = 4.0 * q->numerator / q->denominator;
		if (const auto q = p->getLoopPoints(); q.hasValue() && p->getIsLooping() && q->ppqEnd > q->ppqStart) { ls = q->ppqStart; le = q->ppqEnd; }
	}
	if (const auto c = bank.cells.load(std::memory_order_acquire); c != seenCells) { seenCells = c; bank.writeCells(cells.data()); rev = (rev + 1) % 1000; engine.set(E::p_rev, rev); }
	if (const auto v = bank.values.load(std::memory_order_acquire); v != seenValues) { seenValues = v; bank.writeValues(values.data()); }
	auto g = [this](int i) { return (double) gp[(size_t) i]->load(rx); }; const double stb = kRates[juce::jlimit(0, 5, juce::roundToInt(g(gRate)))], steps = juce::jlimit(1, 16, juce::roundToInt(g(gSteps)));
	const int qz = juce::roundToInt(g(gQuant)); const double q[] { 0, 1, bar, 2 * bar, 4 * bar };
	engine.set(E::p_play, play); engine.set(E::p_tempo, bpm); engine.set(E::p_steps, steps); engine.set(E::p_stb, stb); engine.set(E::p_loop, g(gLoop)); engine.set(E::p_qz, q[juce::jlimit(0, 4, qz)]); engine.set(E::p_gated, g(gTrig)); engine.set(E::p_pat, g(gPattern)); engine.set(E::p_seed, juce::roundToInt(g(gSeed)));
	engine.set(E::p_chance, g(gChance)); engine.set(E::p_chaos, g(gChaos)); engine.set(E::p_mfil, g(gFilter)); engine.set(E::p_mixp, g(gMix)); engine.set(E::p_lev, g(gLevel) <= -69.9 ? 0 : std::pow(10.0, g(gLevel) / 20)); engine.set(E::p_solo, solo.load(rx)); for (int k = 0; k < kEffects; ++k) engine.set((E::Param) (E::p_pu0 + k), g(gPunch + k) > .5);
	const double ps = bpm / 60 / getSampleRate(); if (! play) offset = 0; if (play && ! wasPlaying) offset = 0; wasPlaying = play;
	if (const int r = resets; r != seenResets) { seenResets = r; if (g(gLoop) > .5) { offset = play ? std::ceil(ppq / stb - 1e-6) : 0; offset -= std::floor(offset / steps) * steps; } else engine.set(E::p_trg, trigger = (trigger + 1) % 100000); }
	engine.set(E::p_ofs, offset); auto held = [this] { for (const bool d : down) if (d) return 1; return 0; }; engine.set(E::p_held, held()); engine.set(E::p_sc, sceneNow.load(rx));
	const bool looping = le > ls && ppq < le; const float *i0 = buf.getReadPointer(0), *i1 = buf.getReadPointer(getTotalNumInputChannels() > 1 ? 1 : 0); auto *o0 = buf.getWritePointer(0), *o1 = buf.getWritePointer(1); float pin = 0, pout = 0; auto it = midi.cbegin(); double out[16];
	for (int i = 0; i < n; ++i) {
		for (; it != midi.cend() && (*it).samplePosition <= i; ++it) {
			const auto m = (*it).getMessage();
			if (m.isAllNotesOff() || m.isAllSoundOff()) down = {}; else if (m.isNoteOnOrOff()) {
				const int s = m.getNoteNumber() - kNote; if (s < 0 || s >= kScenes) continue; down[(size_t) s] = m.isNoteOn();
				if (m.isNoteOn()) { sceneNow.store(s, rx); noted.fetch_add(1, rx); engine.set(E::p_sc, s); engine.set(E::p_trg, trigger = (trigger + 1) % 100000); }
			} else continue;
			engine.set(E::p_held, held());
		}
		double b = ppq + i * ps; if (looping && b >= le) b = ls + std::fmod(b - ls, le - ls); engine.set(E::p_bt, b);
		double in[2] { i0[i], i1[i] }; for (auto& x : in) if (! (std::abs(x) < 64)) x = std::isfinite(x) ? juce::jlimit(-64.0, 64.0, x) : 0; const float a = (float) juce::jmax(std::abs(in[0]), std::abs(in[1]));
		engine.tick(in, out); draw(out, a); o0[i] = (float) out[0]; o1[i] = (float) out[1]; pin = juce::jmax(pin, a); pout = juce::jmax(pout, std::abs(o0[i]), std::abs(o1[i]));
	}
	midi.clear(); lastBeat = play ? ppq + n * ps : ppq; const float fall = std::exp(-(float) n / (float) (.2 * getSampleRate())); shown.in.store(juce::jmax(pin, shown.in.load(rx) * fall), rx); shown.out.store(juce::jmax(pout, shown.out.load(rx) * fall), rx); shown.running.store(play, rx);
}

// ---- stato: parametri e scene. Per ogni corsia un carattere per passo ('.' vuoto, 'o' comincia, '-' continua) e i valori, se non sono quelli di partenza
void ShatterProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); t.setProperty("solo", solo.load(), nullptr); t.setProperty("scene", scene(), nullptr); t.appendChild(apvts.copyState(), nullptr);
	for (int s = 0; s < kScenes; ++s) for (int l = 0; l < kLanes; ++l) {
		S c, v; bool full = false, moved = false; for (int i = 0; i < kSteps; ++i) { const int x = bank.cell(s, l, i); c << ".o-"[x]; full = full || x; } for (int i = 0; i < kValues; ++i) { const float x = bank.value(s, l, i); moved = moved || x != startValue(l, i); v << (i ? " " : "") << S(x, 10); }
		if (! full && ! moved) continue; juce::ValueTree q("LANE"); q.setProperty("scene", s + 1, nullptr); q.setProperty("effect", kLaneNames[l], nullptr); if (full) q.setProperty("steps", c, nullptr); if (moved) q.setProperty("values", v, nullptr); t.appendChild(q, nullptr);
	}
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void ShatterProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); solo = juce::jlimit(-1, kEffects - 1, (int) t.getProperty("solo", -1)); sceneNow = juce::jlimit(0, kScenes - 1, (int) t.getProperty("scene", whole("scene") - 1)); before.reset();
	std::array<Scene, kScenes> all; for (auto& s : all) for (int l = 0; l < kLanes; ++l) for (int i = 0; i < kValues; ++i) s.value[(size_t) l][(size_t) i] = startValue(l, i);
	for (const auto& q : t) if (q.hasType("LANE")) {
		const int s = (int) q.getProperty("scene") - 1, l = juce::StringArray(kLaneNames, kLanes).indexOf(q.getProperty("effect").toString()); if (s < 0 || s >= kScenes || l < 0) continue; const auto c = q.getProperty("steps").toString();
		for (int i = 0; i < juce::jmin(kSteps, c.length()); ++i) all[(size_t) s].cell[(size_t) l][(size_t) i] = c[i] == 'o' ? 1 : c[i] == '-' ? 2 : 0; if (const auto v = juce::StringArray::fromTokens(q.getProperty("values").toString(), " ", ""); v.size() == kValues) for (int i = 0; i < kValues; ++i) all[(size_t) s].value[(size_t) l][(size_t) i] = v[i].getFloatValue();
	}
	for (int s = 0; s < kScenes; ++s) bank.put(s, all[(size_t) s]); noted.fetch_add(1); if (juce::MessageManager::existsAndIsCurrentThread()) sync();
}

juce::AudioProcessorEditor* ShatterProcessor::createEditor() { return new ShatterEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ShatterProcessor(); }
