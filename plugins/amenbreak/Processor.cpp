#include "Processor.h"
#include "Editor.h"

using namespace cexam;
namespace {
constexpr const char* kGlobal[] { "pattern", "play", "sync", "speed", "notes", "chopon", "chop", "ghost", "roll", "drop", "slice", "repeat", "variation", "fill", "stutter", "feel", "swing", "punch", "drive", "crush", "tone", "room", "out" };
enum { gPattern, gPlay, gSync, gSpeed, gNotes, gChopOn, gChop, gGhost, gRoll, gDrop, gSlice, gRepeat, gVariation, gFill, gStutter, gFeel, gSwing, gPunch, gDrive, gCrush, gTone, gRoom, gOut };
// I kit di campioni non stanno nel plug-in: si leggono, se ci sono, da una di queste cartelle
struct KitFiles { const char* folder; const char* file[kSounds]; };
constexpr KitFiles kKitFiles[3] {
	{ "Funk69", { "DSC_HWD_kick_one_shot_lud_hard_close", "DSC_RTF_snare_fat", "DSC_RTS_snare_ghost_dry", "SO_VS_ride_shoobie_motown_acoustic", "TS_AB_cymbal_18in_breakbeat_crash" } },
	{ "Jungle94", { "cj_kick_one_shot_live_mid_peac", "cj_snare_one_shot_live_heah", "TSP_KOAN_snare_ghost", "cj_cymbal_one_shot_live_eqd", "cj_cymbal_one_shot_live_ahman" } },
	{ "ModernDnB", { "TSP_SL_kick_system", "TSP_SL_snare_killa", "TSP_KOAN_snare_ghost_brush_lower", "SS_CABJ_ride_sharp_turismo", "MO_YFBOB_crash_textured_softer" } } };
constexpr const char* kPlain5[kSounds] { "kick", "snare", "snare ghost", "ride", "crash" };
juce::File kitFile(int kit, int t)
{
	const auto& k = kKitFiles[kit - 1]; const auto rel = juce::String(k.folder) + "/" + k.file[t] + ".wav";
	for (const auto& d : { juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Cex AmenBreak"), juce::File("D:/Musica Elettronica/Progetti/M4L/cex_m4l_device/cex_instr_amenbreak/samples") }) if (const auto f = d.getChildFile(rel); f.existsAsFile()) return f;
	return {};
}
std::unique_ptr<Sound> fromReader(juce::AudioFormatReader& r)
{
	const int n = (int) juce::jmin(r.lengthInSamples, (juce::int64) (30 * r.sampleRate)), c = juce::jlimit(1, 2, (int) r.numChannels); if (n < 16) return {}; juce::AudioBuffer<float> b(c, n); if (! r.read(&b, 0, n, 0, true, true)) return {};
	auto s = std::make_unique<Sound>(); s->builtin = false; s->stereo = c == 2; s->rate = r.sampleRate; for (int q = 0; q < c; ++q) { s->ch[q].assign(b.getReadPointer(q), b.getReadPointer(q) + n); for (auto& v : s->ch[q]) if (! std::isfinite(v)) v = 0; } s->finish(); return s;
}
std::unique_ptr<Sound> fromFile(const juce::File& f) { juce::AudioFormatManager fm; fm.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(f)); return r != nullptr && r->sampleRate > 0 ? fromReader(*r) : nullptr; }
}

juce::AudioProcessorValueTreeState::ParameterLayout AmenBreakProcessor::layout()
{
	using FA = juce::AudioParameterFloatAttributes; using S = juce::String; using R = juce::NormalisableRange<float>; juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100)) + "%"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 100; });
	const auto swing = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v)) + "%"; });
	auto sign = [](float v, int d) { const S n(v, d); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n); };
	const auto st = FA().withLabel("st").withStringFromValueFunction([sign](float v, int) { const auto n = sign(v, 1); return (n.endsWith(".0") ? n.dropLastCharacters(2) : n) + " st"; });
	const auto tone = FA().withStringFromValueFunction([sign](float v, int) { return sign(v * 9, 1) + " dB"; }).withValueFromStringFunction([](const S& s) { return s.getFloatValue() / 9; });
	const auto db = FA().withLabel("dB").withStringFromValueFunction([sign](float v, int) { return v <= -69.9f ? S("off") : sign(v, 1) + " dB"; }).withValueFromStringFunction([](const S& s) { return s.trim().equalsIgnoreCase("off") ? -70.0f : s.getFloatValue(); });
	auto f = [&](const S& id, const S& name, R r, float def, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, r, def, a)); };
	auto b = [&](const S& id, const S& name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, def)); };
	auto c = [&](const S& id, const S& name, juce::StringArray v, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, v, def)); };
	c("pattern", "Pattern", { "A", "B", "C", "D", "E", "F", "G", "H" }, 0); b("play", "Play", true); b("sync", "Sync", true); c("speed", "Speed", { "1/2x", "1x", "2x" }, 1); c("notes", "Notes", { "Sounds", "16 slices" }, 0);
	b("chopon", "Chop On", true); f("chop", "Chop", { 0, 1 }, .35f, pct); f("ghost", "Ghost", { 0, 1 }, .2f, pct); f("roll", "Roll", { 0, 1 }, .15f, pct); f("drop", "Drop", { 0, 1 }, 0, pct);
	c("slice", "Slice", { "1/8", "1/4", "1/2" }, 1); c("repeat", "Repeat", { "1 bar", "2 bars", "4 bars", "8 bars", "Hold" }, 2); juce::StringArray v { "Auto" }; for (int i = 1; i <= kVariations; ++i) v.add(S(i)); c("variation", "Variation", v, 0); b("fill", "Fill", false); b("stutter", "Stutter", false);
	f("feel", "Feel", { 0, 1 }, 1, pct); f("swing", "Swing", { 50, 75 }, 50, swing);
	f("punch", "Punch", { 0, 1 }, .3f, pct); f("drive", "Drive", { 0, 1 }, .2f, pct); f("crush", "Crush", { 0, 1 }, 0, pct); f("tone", "Tone", { -1, 1 }, 0, tone); f("room", "Room", { 0, 1 }, .15f, pct); f("out", "Out", { -70, 6 }, -6, db);
	for (int t = 0; t < kSounds; ++t) { const S n = S(kSoundNames[t]) + " "; f(soundId(t, Tune), n + "Tune", { -24, 24 }, 0, st); f(soundId(t, Decay), n + "Decay", { .05f, 1 }, 1, pct); f(soundId(t, Level), n + "Level", { -70, 6 }, 0, db); b(soundId(t, Mute), n + "Mute", false); }
	return l;
}

AmenBreakProcessor::AmenBreakProcessor() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "AmenBreak", layout())
{
	for (size_t i = 0; i < std::size(kGlobal); ++i) gp[i] = apvts.getRawParameterValue(kGlobal[i]);
	for (int t = 0; t < kSounds; ++t) { for (int p = 0; p < kSoundParams; ++p) sp[(size_t) t][(size_t) p] = apvts.getRawParameterValue(soundId(t, p)); shown.heard[(size_t) t] = -1.0f; }
	setKit(0);
}

Settings AmenBreakProcessor::settings() const
{
	auto g = [this](int i) { return (double) gp[(size_t) i]->load(std::memory_order_relaxed); }; auto n = [&](int i) { return juce::roundToInt(g(i)); }; Settings s; auto& p = s.play; auto& c = p.chop;
	p.pattern = juce::jlimit(0, kPatterns - 1, n(gPattern)); p.run = n(gPlay) > 0; p.sync = n(gSync) > 0; p.speed = juce::jlimit(0, 2, n(gSpeed)); s.slices = n(gNotes) > 0; p.repeat = juce::jlimit(0, 4, n(gRepeat)); p.keep = juce::jlimit(0, kVariations, n(gVariation)); p.fill = n(gFill) > 0; p.stutter = n(gStutter) > 0;
	c.on = n(gChopOn) > 0; c.chop = g(gChop); c.ghost = g(gGhost); c.roll = g(gRoll); c.drop = g(gDrop); c.slice = juce::jlimit(0, 2, n(gSlice)); c.feel = g(gFeel); c.swing = g(gSwing); c.seed = seed.load(std::memory_order_relaxed);
	s.fx = { g(gPunch), g(gDrive), g(gCrush), g(gTone), g(gRoom) }; s.out = g(gOut);
	for (size_t t = 0; t < kSounds; ++t) { s.voice[t] = { sp[t][Tune]->load(std::memory_order_relaxed), sp[t][Decay]->load(std::memory_order_relaxed), sp[t][Level]->load(std::memory_order_relaxed) }; p.mute[t] = sp[t][Mute]->load(std::memory_order_relaxed) > .5f; }
	return s;
}

void AmenBreakProcessor::prepareToPlay(double r, int) { sr = r; engine.prepare(r); heardKeys = 0; shown.on = false; shown.peak = 0.0f; for (size_t t = 0; t < kSounds; ++t) { shown.heard[t] = -1.0f; shown.count[t] = 0; } }

void AmenBreakProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (n == 0) { midi.clear(); return; }
	{ const int g = published.load(std::memory_order_acquire); for (int t = 0; t < kSounds; ++t) engine.use(t, live[(size_t) t].load(std::memory_order_acquire)); taken.store(g, std::memory_order_release); }
	Clock c; c.ppq = lastBeat;
	if (auto* ph = getPlayHead()) if (const auto p = ph->getPosition(); p.hasValue()) {
		if (const auto b = p->getBpm(); b.hasValue() && *b > 0) c.bpm = *b;
		if (const auto q = p->getPpqPosition(); q.hasValue()) { c.ppq = *q; c.playing = p->getIsPlaying(); }
		if (const auto q = p->getLoopPoints(); q.hasValue() && p->getIsLooping()) { c.loop = true; c.loopStart = q->ppqStart; c.loopEnd = q->ppqEnd; }
	}
	const double ps = c.bpm / 60 / sr.load(std::memory_order_relaxed); c.block = n * ps * 1.01; lastBeat = c.ppq; const auto s = settings();
	if (const auto k = heardKeys.exchange(0)) for (int t = 0; t < kSounds; ++t) if (k >> t & 1) engine.hear(t, .85f, s);
	Note notes[256]; int count = 0;
	for (const auto m : midi) {
		const auto& e = m.getMessage(); const int at = juce::jlimit(0, n - 1, m.samplePosition); if (count >= 256) break;
		if (e.isNoteOnOrOff()) notes[count++] = { at, e.getNoteNumber() - kNote, e.isNoteOn() ? e.getFloatVelocity() : 0.0f }; else if (e.isAllNotesOff() || e.isAllSoundOff()) for (int k = 0; k < 16 && count < 256; ++k) notes[count++] = { at, k, 0 };
	}
	midi.clear(); buf.clear(); double L[256], R[256]; float pk = 0;
	for (int i = 0, next = 0; i < n;) {
		const int m = juce::jmin(256, n - i); Note part[256]; int k = 0; while (next < count && notes[next].at < i + m) { part[k] = notes[next++]; part[k++].at -= i; }
		auto q = c; q.ppq += i * ps; engine.process(L, R, m, q, bank, s, part, k); auto* a = buf.getWritePointer(0); auto* b = buf.getWritePointer(juce::jmin(1, buf.getNumChannels() - 1));
		for (int j = 0; j < m; ++j) { a[i + j] = (float) L[j]; b[i + j] = (float) R[j]; pk = juce::jmax(pk, std::abs(a[i + j]), std::abs(b[i + j])); } i += m;
	}
	const auto& w = engine.player.shown(); const auto rx = std::memory_order_relaxed; shown.on.store(w.on, rx); if (w.on) { shown.pos.store(w.pos, rx); shown.bar.store((int) w.bar, rx); shown.variation.store(w.variation, rx); } shown.pattern.store(w.pattern, rx); shown.bpm.store(c.bpm, rx);
	shown.peak.store(juce::jmax(pk, shown.peak.load(rx) * std::exp(-(float) n / (float) (.2 * sr.load(rx)))), rx); for (size_t t = 0; t < kSounds; ++t) { shown.count[t].store(engine.count[t], rx); shown.heard[t].store((float) engine.voice[t].heard(), rx); }
}

std::array<Cooked, kSteps> AmenBreakProcessor::heard() const
{
	const auto s = settings(); const bool on = shown.on; const auto b0 = on ? floorDiv(shown.bar.load(), 4) * 4 : 0; const int pat = on ? shown.pattern.load() : s.play.pattern; std::array<Cooked, kSteps> r;
	for (int b = 0; b < 4; ++b) { const int v = variationOf(s.play, b0 + b); for (int i = 0; i < 16; ++i) r[(size_t) (b * 16 + i)] = cook(bank, pat, s.play.chop, v, b * 16 + i); } return r;
}
int AmenBreakProcessor::save()
{
	int p = 0; while (p < kPatterns && ! bank.empty(p)) ++p; if (p == kPatterns) return -1; const auto h = heard();
	for (int s = 0; s < kSteps; ++s) for (int r = 0; r < kRows; ++r) bank.put(p, r, s, h[(size_t) s].row[(size_t) r].cell); return p;
}
juce::MidiMessageSequence AmenBreakProcessor::clip(double& beats) const
{
	const auto s = settings(); const double tk = 960.0 / kStepsPerBeat[s.play.speed]; juce::MidiMessageSequence out; beats = (double) kSteps / kStepsPerBeat[s.play.speed]; const auto h = heard();
	for (int i = 0; i < kSteps; ++i) for (const auto& r : h[(size_t) i].row) if (r.vel > 0 && ! s.play.mute[(size_t) r.sound]) for (int k = 0; k < r.hits; ++k) {
		const double len = (1 - h[(size_t) i].late) / r.hits, at = std::round((i + h[(size_t) i].late + k * len) * tk);
		out.addEvent(juce::MidiMessage::noteOn(1, kNote + r.sound, (juce::uint8) juce::jlimit(1, 127, juce::roundToInt(r.vel * (1 - .12 * k) * 127))), at); out.addEvent(juce::MidiMessage::noteOff(1, kNote + r.sound), juce::jmin(beats * 960, at + juce::jmax(5.0, std::round(len * tk * .8))));
	}
	out.sort(); out.updateMatchedPairs(); return out;
}

// ---- suoni
void AmenBreakProcessor::use(int t, std::unique_ptr<Sound> s, const juce::String& name)
{
	const juce::ScopedLock l(soundLock); auto& cur = sounds[(size_t) t]; std::swap(cur, s); names[(size_t) t] = name; live[(size_t) t].store(cur.get(), std::memory_order_release); const int g = published.fetch_add(1, std::memory_order_acq_rel) + 1; ++version;
	if (s != nullptr) old.emplace_back(g, std::move(s)); const int seen = taken.load(std::memory_order_acquire); std::erase_if(old, [seen](const auto& o) { return o.first <= seen; });
}
bool AmenBreakProcessor::setKit(int k)
{
	k = juce::jlimit(0, kKits - 1, k); if (k != kUser) base = k; kitNow = k; bool found = true;
	for (int t = 0; t < kSounds; ++t) {
		if (k == kUser && own[(size_t) t].sound != nullptr) { use(t, std::make_unique<Sound>(*own[(size_t) t].sound), own[(size_t) t].name); continue; }
		std::unique_ptr<Sound> s; if (base > 0) { s = fromFile(kitFile(base, t)); found = found && s != nullptr; } const bool in = s == nullptr; use(t, in ? std::make_unique<Sound>(cexam::kit(t)) : std::move(s), juce::String(kPlain5[t]) + (in ? ", built-in" : ", " + juce::String(kKitNames[base])));
	}
	return found;
}
juce::String AmenBreakProcessor::loadSound(int t, const juce::File& file)
{
	auto s = fromFile(file); if (s == nullptr) return "cannot read this file"; own[(size_t) t] = { std::move(s), file.getFileNameWithoutExtension() }; setKit(kUser); return {};
}
void AmenBreakProcessor::dropSound(int t) { own[(size_t) t] = {}; setKit(kitNow); }

// ---- stato: parametri, pattern, kit; dentro ci sono solo i WAV caricati dall'utente (FLAC), dei kit si salva il numero
void AmenBreakProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr); t.setProperty("selected", selected, nullptr); t.setProperty("seed", seed.load(), nullptr); t.setProperty("kit", kitNow, nullptr); t.setProperty("base", base, nullptr); t.appendChild(apvts.copyState(), nullptr);
	for (int p = 0; p < kPatterns; ++p) { juce::ValueTree q("PATTERN"); q.setProperty("break", bank.which(p), nullptr); if (bank.which(p) == kEdited) for (int r = 0; r < kRows; ++r) { juce::String s; for (int i = 0; i < kSteps; ++i) s << ".gx"[bank.get(p, r, i)]; q.setProperty(juce::String(kRowNames[r]).toLowerCase(), s, nullptr); } t.appendChild(q, nullptr); }
	for (int k = 0; k < kSounds; ++k) if (own[(size_t) k].sound != nullptr) {
		const auto& s = *own[(size_t) k].sound; juce::MemoryBlock m; const int ch = s.stereo ? 2 : 1; const float* src[] { s.ch[0].data(), s.ch[s.stereo ? 1 : 0].data() }; juce::FlacAudioFormat flac; std::unique_ptr<juce::OutputStream> o = std::make_unique<juce::MemoryOutputStream>(m, false);
		if (auto w = flac.createWriterFor(o, juce::AudioFormatWriterOptions().withSampleRate(s.rate).withNumChannels(ch).withBitsPerSample(24))) { w->writeFromFloatArrays(src, ch, s.size()); w.reset(); juce::ValueTree q("SOUND"); q.setProperty("sound", k + 1, nullptr); q.setProperty("name", own[(size_t) k].name, nullptr); q.setProperty("flac", m.toBase64Encoding(), nullptr); t.appendChild(q, nullptr); }
	}
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void AmenBreakProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size); if (x == nullptr) return; const auto t = juce::ValueTree::fromXml(*x); if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200)); selected = juce::jlimit(0, kSounds - 1, (int) t.getProperty("selected", 1)); seed = (int) t.getProperty("seed", 1); int p = 0; for (auto& o : own) o = {};
	for (const auto& q : t) {
		if (q.hasType("PATTERN") && p < kPatterns) { const int b = juce::jlimit(0, 7, (int) q.getProperty("break", kEmpty)); bank.load(p, juce::jmin(b, (int) kEmpty)); if (b == kEdited) { for (int r = 0; r < kRows; ++r) { const auto s = q.getProperty(juce::String(kRowNames[r]).toLowerCase()).toString(); for (int i = 0; i < kSteps; ++i) bank.put(p, r, i, s[i] == 'x' ? 2 : s[i] == 'g' ? 1 : 0); } bank.setWhich(p, kEdited); } ++p; }
		if (q.hasType("SOUND")) {
			const int k = (int) q.getProperty("sound") - 1; juce::MemoryBlock m; if (k < 0 || k >= kSounds || ! m.fromBase64Encoding(q.getProperty("flac").toString())) continue;
			juce::FlacAudioFormat flac; const std::unique_ptr<juce::AudioFormatReader> r(flac.createReaderFor(new juce::MemoryInputStream(m, false), true)); if (r != nullptr && r->sampleRate > 0) own[(size_t) k] = { fromReader(*r), q.getProperty("name").toString() };
		}
	}
	base = juce::jlimit(0, 3, (int) t.getProperty("base", 0)); setKit((int) t.getProperty("kit", 0));
}

juce::AudioProcessorEditor* AmenBreakProcessor::createEditor() { return new AmenBreakEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AmenBreakProcessor(); }
