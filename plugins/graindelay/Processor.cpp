#include "Processor.h"
#include "Editor.h"

using E = GrainDelayEngine;
namespace {
const juce::StringArray kRatios { "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64" };   // grani per battito: 1/4 1/2 1 2 3 4 6 8 12 16
const juce::StringArray kMedia { "Dirty tape", "Clean tape", "Vintage", "Digital" };
constexpr const char* kIds[] { "time", "size", "shape", "pitch", "trnd", "srnd", "shrnd", "prnd", "density", "ratio", "seed", "latch", "freeze", "sync", "media", "feedback", "drywet", "reverb", "level", "mode", "gliss" };
}

juce::AudioProcessorValueTreeState::ParameterLayout GrainDelayProcessor::layout()
{
	juce::AudioProcessorValueTreeState::ParameterLayout l;
	const auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100.0f)) + "%"; })
		.withValueFromStringFunction([](const juce::String& s) { return s.getFloatValue() / 100.0f; });
	const auto st = juce::AudioParameterFloatAttributes().withLabel("st").withStringFromValueFunction([](float v, int) { return (v > 0 ? "+" : "") + juce::String(v, std::abs(v - std::round(v)) < 0.005f ? 0 : 2) + " st"; });
	const auto db = juce::AudioParameterFloatAttributes().withLabel("dB").withStringFromValueFunction([](float v, int) { return juce::String(v, 1) + " dB"; });
	auto f = [&](const char* id, const char* name, float lo, float hi, float def, const juce::AudioParameterFloatAttributes& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), name, juce::NormalisableRange<float>(lo, hi), def, a)); };
	auto b = [&](const char* id, const char* name, bool def) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), name, def)); };
	auto c = [&](const char* id, const char* name, const juce::StringArray& o, int def) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), name, o, def)); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	f("time", "Time", 0, 1, 0.3f, pct); f("size", "Size", 0, 1, 0.55f, pct); f("shape", "Shape", 0, 1, 0.5f, pct); f("pitch", "Pitch", -24, 24, 0, st);
	f("density", "Density", 0, 1, 0.3f, pct); f("feedback", "Feedback", 0, 1, 0, pct); f("drywet", "Dry/Wet", 0, 1, 0.5f, pct); f("reverb", "Reverb", 0, 1, 0, pct);
	f("trnd", "T Rnd", 0, 1, 0, pct); f("srnd", "S Rnd", 0, 1, 0, pct); f("shrnd", "Sh Rnd", 0, 1, 0, pct); f("prnd", "P Rnd", 0, 1, 0, pct);
	c("media", "Media", kMedia, 3); b("freeze", "Freeze", false); b("seed", "Seed", false); f("level", "Level", -24, 6, 0, db);
	c("mode", "Mode", { "Grain", "Delay" }, 0); f("gliss", "Gliss", -24, 24, 0, st); c("ratio", "Ratio", kRatios, 3); b("sync", "Sync", false); b("latch", "Latch", true);
	b("reverse", "Reverse", false); b("normalize", "Normalize", false); b("fade", "Fade", false); b("shuffle", "Shuffle", false); b("undo", "Undo", false);
	return l;
}

GrainDelayProcessor::GrainDelayProcessor()
	: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
	  apvts(*this, nullptr, "GrainDelay", layout()),
	  snapshots(apvts, { "freeze", "seed", "reverse", "normalize", "fade", "shuffle", "undo" }),
	  pulses { { { "reverse", Op::reverse, nullptr, false }, { "normalize", Op::normalize, nullptr, false }, { "fade", Op::fade, nullptr, false }, { "shuffle", Op::shuffle, nullptr, false }, { "undo", Op::undo, nullptr, false } } }
{
	for (auto& p : pulses) p.v = apvts.getRawParameterValue(p.id);
	for (size_t i = 0; i < src.size(); ++i) src[i] = apvts.getRawParameterValue(kIds[i]);
	engine.seedNoise((uint32_t) juce::Random::getSystemRandom().nextInt());
	startTimerHz(50);
}

bool GrainDelayProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
	const auto in = l.getMainInputChannelSet();
	return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void GrainDelayProcessor::prepareToPlay(double sr, int)
{
	rate = sr;
	tapeLen = juce::jmax(65536, (int) std::ceil(8.2 * sr));                // come il buffer~ del device M4L
	usable = juce::jmin(tapeLen - 2048, (int) std::floor(tapeSeconds * sr));
	for (auto& t : tape) t.assign((size_t) tapeLen * 2, 0.0f);
	active = 0; wanted = 0; undoReady = false; undoWrite = -1; writePos = 0; beat = 0.0;
	binSize = juce::jmax(1, usable / numBins); lastBin = -1;
	for (auto& p : peaks) p = 0.0f;
	engine.prepare(sr);
	engine.bind_buf({ tape[0].data(), tapeLen, 2 });
	seedSeen = seedClicks.load(); seedHold = 0;
}

void GrainDelayProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
	juce::ScopedNoDenormals nd;
	midi.clear();
	const int n = buf.getNumSamples();
	if (tapeLen == 0 || n == 0) return;

	if (const int w = wanted.load(std::memory_order_acquire); w != active.load(std::memory_order_relaxed)) {
		engine.bind_buf({ tape[(size_t) w].data(), tapeLen, 2 });
		active.store(w, std::memory_order_release);
	}
	static constexpr int ids[] { E::p_time, E::p_size, E::p_shape, E::p_pitch, E::p_trnd, E::p_srnd, E::p_shrnd, E::p_prnd, E::p_density, E::p_ratioi, E::p_seed, E::p_latch, E::p_freeze, E::p_sync, E::p_media, E::p_feedback, E::p_drywet, E::p_reverb, E::p_level, E::p_mode, E::p_gliss };
	for (size_t i = 0; i < src.size(); ++i) {
		const float v = src[i]->load(std::memory_order_relaxed);
		engine.set(ids[i], ids[i] == E::p_level ? juce::Decibels::decibelsToGain((double) v) : (double) v);
	}
	const bool seedDown = src[10]->load() > 0.5f;
	if (const int c = seedClicks.load(); c != seedSeen && seedHold <= 0) { seedSeen = c; seedHold = (int) (0.06 * rate); }

	// il battito della DAW: fermo quando la DAW e' ferma, come phasor~ @lock 1
	bool play = false; double inc = 0.0;
	if (auto* ph = getPlayHead())
		if (const auto p = ph->getPosition(); p.hasValue() && p->getIsPlaying())
			if (const auto q = p->getPpqPosition()) { play = true; beat = *q; inc = p->getBpm().orFallback(120.0) / 60.0 / rate; }

	const bool mono = getMainBusNumInputChannels() == 1;
	float* L = buf.getWritePointer(0); float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr;
	const bool frz = src[12]->load() > 0.5f;
	const float* tl = tape[(size_t) active.load()].data(); const float* tr = tl + tapeLen;
	double in[3], out[4]; float pk = 0, fb = 0, pin = 0;
	for (int i = 0; i < n; ++i) {
		if (! seedDown) { if (seedHold > 0) { engine.set(E::p_seed, --seedHold > (int) (0.03 * rate) ? 1.0 : 0.0); } }   // un tocco: 30 ms giu', 30 ms su
		in[0] = L[i]; in[1] = R != nullptr && ! mono ? R[i] : L[i];
		in[2] = beat - std::floor(beat); if (play) beat += inc;
		pin = juce::jmax(pin, (float) std::abs(in[0]), (float) std::abs(in[1]));
		const int w0 = (int) engine.m_w;
		engine.tick(in, out);
		if (! frz) {
			const int b = w0 / binSize; const float a = juce::jmax(std::abs(tl[w0]), std::abs(tr[w0]));
			auto& q = peaks[(size_t) b % peaks.size()];
			if (b != lastBin || a > q.load(std::memory_order_relaxed)) { lastBin = b; q.store(a, std::memory_order_relaxed); }
		}
		L[i] = (float) out[0]; if (R != nullptr) R[i] = (float) out[1];
		pk = juce::jmax(pk, std::abs(L[i]), std::abs((float) out[1]));
		fb = juce::jmax(fb, (float) std::abs(engine.m_prevl * engine.m_sfb));
	}
	for (int c = 2; c < buf.getNumChannels(); ++c) buf.clear(c, 0, n);
	writePos.store((int) engine.m_w, std::memory_order_release);
	frozenNow.store(frz, std::memory_order_release);

	const float fall = std::exp(-(float) n / (float) (0.25 * rate));
	meterOut = juce::jmax(pk, meterOut * fall); meterFb = juce::jmax(fb, meterFb * fall); meterIn = juce::jmax(pin, meterIn * fall);

	// fotografia per il pannello (seqlock: chi legge riprova se la trova a meta')
	view.seq.fetch_add(1, std::memory_order_acq_rel);
	int num = 0; const float md = (float) usable; const bool dm = engine.m_dtr > 0;
	auto put = [&](float age, float lev, float len, float spd, float pan, float ph) { if (num < 40 && lev > 0.004f) { const float v[] { age, lev, len, spd, pan, ph }; for (int k = 0; k < 6; ++k) view.f[(size_t) (num * 6 + k)].store(v[k], std::memory_order_relaxed); ++num; } };
	if (dm) {
		const double* d = engine.m_dtap.raw();
		for (int t = 0; t < 8; ++t) put((float) d[t] / md, (float) d[8 + t], 0.02f, (float) engine.m_dsp, 0.0f, 0.5f);
	} else {
		const double* g = engine.m_gr.raw(); auto at = [g](int i, int c) { return g[c * 32 + i]; };
		for (int i = 0; i < 32; ++i) {
			const int s = (int) at(i, 0); if (s >= 3 || at(i, 16) <= 0.0) continue;
			double e = 1.0; if (s != 1) { const double t = s == 0 ? at(i, 1) : 1.0 - at(i, 1), q = s == 0 ? t : t * t * t * t; e = q + (t * t * (3 - 2 * t) - q) * at(i, 5); }
			const double l = at(i, 8) + at(i, 9), r = at(i, 10) + at(i, 11);
			put((float) at(i, 6) / md, (float) (e * juce::jmax(0.0, at(i, 13))), (float) (1.0 / at(i, 16)) / md, (float) at(i, 7), (float) ((r - l) / juce::jmax(1.0e-6, r + l)), (float) juce::jlimit(0.0, 1.0, 1.0 - at(i, 12) * at(i, 16)));
		}
	}
	// tempo di una ripetizione nel modo Delay: libero, oppure il rapporto dell'orologio scelto da Density
	double base = engine.m_ci1;
	if (src[13]->load() > 0.5f || src[11]->load() < 0.5f) { const double rt = engine.m_ddn * 20, ix = std::min(std::floor(rt), 20.0), f = (rt - ix - 0.5) * (engine.m_ddn < 0.5 ? 4 : 1.5) + 0.5; base *= engine.m_kr.raw()[(size_t) (f > 0.5 ? ix + 1 : ix)]; }
	const float tail[] { (float) num, meterFb, meterOut, meterIn, dm ? 1.0f : 0.0f, (float) (base / md) };
	for (int k = 0; k < 6; ++k) view.f[(size_t) (240 + k)].store(tail[k], std::memory_order_relaxed);
	view.seq.fetch_add(1, std::memory_order_release);
}

GrainDelayProcessor::View GrainDelayProcessor::getView() const
{
	View v;
	for (int tries = 0; tries < 8; ++tries) {
		const auto a = view.seq.load(std::memory_order_acquire);
		if (a & 1u) continue;
		std::array<float, 246> c; for (size_t i = 0; i < c.size(); ++i) c[i] = view.f[i].load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if (view.seq.load(std::memory_order_relaxed) != a) continue;
		v.num = juce::jlimit(0, 40, (int) c[240]);
		for (int i = 0; i < v.num; ++i) { const float* q = c.data() + i * 6; v.grain[(size_t) i] = { q[0], q[1], q[2], q[3], q[4], q[5] }; }
		v.feedback = c[241]; v.output = c[242]; v.input = c[243]; v.delayMode = c[244] > 0.5f; v.base = c[245];
		break;
	}
	return v;
}

float GrainDelayProcessor::tapePeak(float u) const
{
	if (tapeLen == 0) return 0.0f;
	int pos = writePos.load(std::memory_order_acquire) - 1 - (int) (u * (float) (usable - 1));
	if (pos < 0) pos += tapeLen;
	return peaks[(size_t) (pos / binSize) % peaks.size()].load(std::memory_order_relaxed);
}

// ---- operazioni sul nastro (gd_bufops.js): solo a nastro fermo, su una copia, poi si scambiano i due nastri
void GrainDelayProcessor::timerCallback()
{
	for (auto& p : pulses) {
		const bool on = p.v->load() > 0.5f;
		if (on && ! p.was && pending == Op::none) {
			pending = p.op; pendingTicks = 0;
			if (raw("freeze") < 0.5f) { auto* f = apvts.getParameter("freeze"); f->beginChangeGesture(); f->setValueNotifyingHost(1.0f); f->endChangeGesture(); }
		} else if (on && p.was && pending == Op::none) {                    // il tasto torna su da solo
			auto* q = apvts.getParameter(p.id); q->beginChangeGesture(); q->setValueNotifyingHost(0.0f); q->endChangeGesture();
		}
		p.was = on;
	}
	if (pending == Op::none) return;
	if (++pendingTicks > 100) { pending = Op::none; return; }                // la DAW non sta elaborando audio
	if (pendingTicks < 5 || ! frozenNow.load(std::memory_order_acquire) || wanted.load() != active.load(std::memory_order_acquire)) return;
	const auto op = pending; pending = Op::none;
	runOp(op);
}

void GrainDelayProcessor::runOp(Op op)
{
	const int cur = active.load(), w = writePos.load(std::memory_order_acquire), N = tapeLen, L = usable;
	if (N == 0) return;
	auto& from = tape[(size_t) cur]; auto& to = tape[(size_t) (1 - cur)];
	if (op == Op::undo) {
		if (! undoReady || undoWrite != w) return;                             // il nastro e' ripartito: non c'e' piu' niente da annullare
	} else {
		to = from;
		auto idx = [&](int d) { int p = w - 1 - d; if (p < 0) p += N; return (size_t) p; };   // d = 0: il campione piu' nuovo
		juce::Random rnd; std::array<int, 16> perm; for (int i = 0; i < 16; ++i) perm[(size_t) i] = i;
		for (int i = 15; i > 0; --i) std::swap(perm[(size_t) i], perm[(size_t) rnd.nextInt(i + 1)]);
		float pk = 0; for (int c = 0; c < 2; ++c) for (int d = 0; d < L; ++d) pk = juce::jmax(pk, std::abs(from[(size_t) (c * N) + idx(d)]));
		const float g = pk > 1.0e-6f ? juce::jmin(0.891f / pk, 32.0f) : 1.0f;
		const int sl = L / 16, nf = juce::jmax(8, juce::jmin(juce::roundToInt(L / 4.0 * 0.005), sl / 4));
		for (int c = 0; c < 2; ++c) {
			const float* a = from.data() + (size_t) (c * N); float* o = to.data() + (size_t) (c * N);
			if (op == Op::reverse) for (int d = 0; d < L; ++d) o[idx(d)] = a[idx(L - 1 - d)];
			else if (op == Op::normalize) for (int d = 0; d < L; ++d) o[idx(d)] = a[idx(d)] * g;
			else if (op == Op::fade) for (int d = 0; d < L; ++d) o[idx(d)] = a[idx(d)] * (1.0f - (float) d / (float) L);
			else for (int k = 0; k < 16; ++k) for (int j = 0; j < sl; ++j) {
				float e = 1.0f;
				if (j < nf) e = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::pi * (float) j / (float) nf);
				else if (j >= sl - nf) e = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::pi * (float) (sl - 1 - j) / (float) nf);
				o[idx(k * sl + j)] = a[idx(perm[(size_t) k] * sl + j)] * e;
			}
		}
	}
	if (raw("freeze") < 0.5f || writePos.load(std::memory_order_acquire) != w) return;   // Freeze tolto nel frattempo
	rebuildPeaks(to, w);
	undoWrite = w; undoReady = true;
	wanted.store(1 - cur, std::memory_order_release);
}

void GrainDelayProcessor::rebuildPeaks(const std::vector<float>& t, int w)
{
	std::array<float, 2 * numBins + 200> q {};
	for (int d = usable - 1; d >= 0; --d) { int p = w - 1 - d; if (p < 0) p += tapeLen; auto& v = q[(size_t) (p / binSize) % q.size()]; v = juce::jmax(v, std::abs(t[(size_t) p]), std::abs(t[(size_t) (p + tapeLen)])); }
	for (size_t i = 0; i < q.size(); ++i) peaks[i].store(q[i], std::memory_order_relaxed);
}

void GrainDelayProcessor::getStateInformation(juce::MemoryBlock& d)
{
	juce::ValueTree t("CEXSTATE"); t.setProperty("version", 1, nullptr); t.setProperty("width", editorWidth, nullptr);
	t.appendChild(apvts.copyState(), nullptr); t.appendChild(snapshots.toTree(), nullptr);
	if (const auto x = t.createXml()) copyXmlToBinary(*x, d);
}
void GrainDelayProcessor::setStateInformation(const void* data, int size)
{
	const auto x = getXmlFromBinary(data, size);
	if (x == nullptr) return;
	const auto t = juce::ValueTree::fromXml(*x);
	if (! t.hasType("CEXSTATE")) return;
	if (const auto p = t.getChildWithName(apvts.state.getType()); p.isValid()) apvts.replaceState(p.createCopy());
	snapshots.fromTree(t.getChildWithName("SNAPSHOTS"));
	editorWidth = juce::jlimit(720, 2400, (int) t.getProperty("width", 1200));
}

juce::AudioProcessorEditor* GrainDelayProcessor::createEditor() { return new GrainDelayEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GrainDelayProcessor(); }
