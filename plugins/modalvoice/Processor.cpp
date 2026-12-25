#include "Processor.h"
#include "Editor.h"
#include <juce_audio_formats/juce_audio_formats.h>
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "bow", "blow", "strike", "contour", "bowt", "blowt", "striket", "flow", "mallet", "bright", "damping", "position", "space", "geometry", "inharm", "buzz", "wav", "model", "material", "freeze", "velo", "level", "voices", "transp", "fine", "glide", "bend" };
const juce::StringArray kDests { "Bow", "Blow", "Strike", "Strike T", "Geometry", "Bright", "Damping", "Position", "Pitch", "Level" };
}

juce::AudioProcessorValueTreeState::ParameterLayout ModalVoiceProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }; juce::StringArray materials; for (const auto& m : cexres::materials()) materials.add(m.name);
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number);
	const auto st = [](const char* before, const char* t, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + t; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.f("bow", "Bow", u, 0, pct()); p.f("blow", "Blow", u, 0, pct()); p.f("strike", "Strike", u, .8f, pct()); p.f("contour", "Contour", u, .2f, pct()); p.f("flow", "Flow", u, .5f, pct()); p.f("mallet", "Mallet", u, .5f, pct()); p.f("bowt", "Bow T", u, .5f, pct()); p.f("blowt", "Blow T", u, .5f, pct()); p.f("striket", "Strike T", u, .5f, pct());
	p.c("model", "Model", { "Modal", "String", "Strings", "Ominous" }, 0); p.f("geometry", "Geometry", u, .4f, pct()); p.f("bright", "Bright", u, .6f, pct()); p.f("damping", "Damping", u, .5f, pct()); p.f("position", "Position", u, .3f, pct()); p.f("space", "Space", u, .6f, pct()); p.b("freeze", "Freeze");
	p.c("material", "Material", materials, 0); p.f("inharm", "Inharm", { -1, 1 }, 0, bip()); p.f("buzz", "Buzz", u, .5f, pct()); p.f("wav", "WAV", u, .8f, pct());
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.f("velo", "Velo", u, .5f, pct()); p.f("level", "Level", { -48, 6 }, -6, db); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2);
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.more = { { cexmod::kA1 + 2, cexmo::dPosition, .15 }, { cexmod::kVel, cexmo::dBright, .15 } }; add(l, kDests, { cexmod::kA1, cexmo::dGeometry, .08 }, s); return l;
}

ModalVoiceProcessor::ModalVoiceProcessor() : Instrument("ModalVoice", layout()) { static_assert(std::size(kIds) == 27); for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); for (auto& s : sets) s.resize((size_t) kLongest); }
cexmo::Settings ModalVoiceProcessor::settings() const
{
	int i = 0; auto v = [&] { return (double) src[(size_t) i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); }; using namespace cexmo;
	Settings s; for (const Pot p : { pBow, pBlow, pStrike, pContour, pBowT, pBlowT, pStrikeT, pFlow, pMallet, pBright, pDamping, pPosition, pSpace }) s.pot[p] = v(); s.geometry = v(); s.inharm = v(); s.buzz = v(); s.wav = v(); s.model = k(); s.material = k(); s.freeze = v() > .5; s.velo = v(); s.level = v(); s.voices = 1 << k(); s.transp = v(); s.fine = v(); s.glide = v(); s.bend = v(); mods.read(s.mod); return s;
}
void ModalVoiceProcessor::prepareToPlay(double r, int) { synth->prepare(r); take(); restart(); }

// ---------------------------------------------------------------- il suono che fa da colpo
void ModalVoiceProcessor::use(const std::vector<juce::int16>& x, const juce::String& n)
{
	const juce::ScopedLock b(buildLock); const int waiting = pending.exchange(-1); int set = 2;      // se il motore non ha ancora preso l'ultimo, si riscrive quello
	if (! x.empty()) { set = waiting == 0 || waiting == 1 ? waiting : 1 - latest; auto& t = sets[(size_t) set]; const auto len = juce::jmin(x.size(), t.size()); for (size_t i = 0; i < len; ++i) t[i] = (float) x[i] / 32767.0f; sizes[(size_t) set] = (int) len; latest = set; }
	{ const juce::ScopedLock l(userLock); sound = x; name = x.empty() ? juce::String() : n; } pending.store(set, std::memory_order_release);
}
// come nel device: mono, senza il silenzio iniziale, picco a 1, quattro secondi al massimo
bool ModalVoiceProcessor::load(const juce::File& f)
{
	juce::AudioFormatManager m; m.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(m.createReaderFor(f)); if (r == nullptr || r->lengthInSamples < 33 || r->numChannels < 1 || r->sampleRate < 1000) return false;
	const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) (r->sampleRate * 30)); juce::AudioBuffer<float> b((int) juce::jmin(2u, r->numChannels), n); if (! r->read(&b, 0, n, 0, true, true)) return false;
	std::vector<float> x((size_t) n); float top = 0; for (int i = 0; i < n; ++i) { float v = 0; for (int c = 0; c < b.getNumChannels(); ++c) v += b.getSample(c, i); x[(size_t) i] = std::isfinite(v) ? v : 0; top = juce::jmax(top, std::abs(x[(size_t) i])); } if (top < 1e-4f) return false;
	int on = 0; while (std::abs(x[(size_t) on]) < .02f * top) ++on; on = juce::jmax(0, on - 32); const int keep = juce::jmin(n - on, (int) (4 * r->sampleRate));
	cexdsp::Resampler q; q.prepare(r->sampleRate, cexmo::kRate); const int T = q.taps(), lead = T / 2 - 1; std::vector<float> pad((size_t) (keep + 2 * T + 8)); std::copy_n(x.begin() + on, keep, pad.begin() + lead); const int len = juce::jlimit(1, kLongest, (int) (keep / q.step)); std::vector<float> y((size_t) len); top = 1e-9f; double at = 0; int pos = 0;
	for (int i = 0; i < len; ++i) { y[(size_t) i] = pos + T <= (int) pad.size() ? q.read(pad.data() + pos, at) : 0; top = juce::jmax(top, std::abs(y[(size_t) i])); at += q.step; const int k = (int) at; at -= k; pos += k; }
	const float fade = juce::jmax(1.0f, juce::jmin(240.0f, (float) (len / 4))); std::vector<juce::int16> o((size_t) len); for (int i = 0; i < len; ++i) o[(size_t) i] = (juce::int16) juce::roundToInt(32767 * y[(size_t) i] / top * juce::jmin(1.0f, (float) (len - 1 - i) / fade, (float) (i + 1) / 16)); use(o, f.getFileNameWithoutExtension()); changed(); return true;
}
void ModalVoiceProcessor::saveMore(juce::ValueTree& t) { const juce::ScopedLock l(userLock); if (sound.empty()) return; juce::ValueTree c("STRIKE"); c.setProperty("name", name, nullptr); c.setProperty("data", juce::MemoryBlock(sound.data(), sound.size() * 2).toBase64Encoding(), nullptr); t.appendChild(c, nullptr); }
void ModalVoiceProcessor::loadMore(const juce::ValueTree& t)
{
	std::vector<juce::int16> x; juce::MemoryBlock m; const auto c = t.getChildWithName("STRIKE"); if (c.isValid() && m.fromBase64Encoding(c.getProperty("data").toString()) && m.getSize() >= 2 && m.getSize() <= (size_t) kLongest * 2) { x.resize(m.getSize() / 2); std::memcpy(x.data(), m.getData(), x.size() * 2); } use(x, c.getProperty("name").toString());
}

juce::AudioProcessorEditor* ModalVoiceProcessor::createEditor() { return new ModalVoiceEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ModalVoiceProcessor(); }
