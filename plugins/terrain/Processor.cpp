#include "Processor.h"
#include "Editor.h"
#include <juce_audio_formats/juce_audio_formats.h>
using namespace cex::modp;

namespace {
constexpr const char* kIds[] { "from", "to", "morph", "detail", "warp", "smooth", "x", "y", "sides", "star", "radius", "petals", "stretch", "shear", "rotate", "width", "freeze", "eco", "attack", "decay", "sustain", "release", "filter", "cutoff", "reso", "fenv", "key", "voices", "glide", "level", "transp", "fine", "bend", "velo" };
const juce::StringArray kDests { "X", "Y", "Radius", "Morph", "Sides", "Star", "Warp", "Cutoff", "Pitch", "Level" }, kSurface { "Waves", "Ripples", "Hills", "Cells", "Ridges", "Facets", "Folds", "User" };
}

juce::AudioProcessorValueTreeState::ParameterLayout TerrainProcessor::layout()
{
	Layout l; Adder p { l }; const Range u { 0, 1 }, w { -1, 1 };
	const auto db = FA().withLabel("dB").withStringFromValueFunction([](float v, int) { return signedText(v, 1) + " dB"; }).withValueFromStringFunction(number), times = FA().withStringFromValueFunction([](float v, int) { return "x" + S(v, 2); }).withValueFromStringFunction(number), sides = FA().withStringFromValueFunction([](float v, int) { return v > 11.95f ? S("circle") : S(v, 1); }).withValueFromStringFunction([](const S& s) { return s.trim().startsWithIgnoreCase("c") ? 12.0f : number(s); }),
		oct = FA().withStringFromValueFunction([](float v, int) { return signedText(v, 2); }).withValueFromStringFunction(number), turn = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return signedText(v, 2) + " Hz"; }).withValueFromStringFunction(number), hz = FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return v < 999.5f ? S(juce::roundToInt(v)) + " Hz" : S(v / 1000, 2) + " kHz"; }).withValueFromStringFunction([](const S& s) { return number(s) * (s.containsIgnoreCase("k") ? 1000.0f : 1.0f); });
	const auto st = [](const char* before, const char* unit, bool sign) { return IA().withStringFromValueFunction([=](int v, int) { return S::fromUTF8(before) + (sign && v > 0 ? "+" : "") + S(v) + unit; }).withValueFromStringFunction([=](const S& s) { const int v = juce::roundToInt(number(s)); return *before != 0 ? std::abs(v) : v; }); };
	// stesso ordine delle pagine del Roto-Control nel device M4L
	p.c("from", "Surface", kSurface, 0); p.c("to", "Morph To", kSurface, 1); p.f("morph", "Morph", u, .3f, pct()); p.f("detail", "Detail", expo(.25f, 4), 1, times); p.f("warp", "Warp", u, .2f, pct()); p.f("smooth", "Smooth", u, 0, pct()); p.f("x", "X", w, -.12f, bip()); p.f("y", "Y", w, .08f, bip());
	p.f("sides", "Sides", { 3, 12 }, 5, sides); p.f("star", "Star", u, .35f, pct()); p.f("radius", "Radius", u, .42f, pct()); p.f("petals", "Petals", u, 0, pct()); p.f("stretch", "Stretch", { -2, 2 }, 0, oct); p.f("shear", "Shear", w, 0, bip()); p.f("rotate", "Rotate", { -2, 2 }, .1f, turn); p.f("width", "Width", u, .4f, pct());
	p.b("freeze", "Freeze"); p.b("eco", "Eco"); p.f("attack", "Attack", expo(1, 5000), 8, time()); p.f("decay", "Decay", expo(5, 8000), 600, time()); p.f("sustain", "Sustain", u, .6f, pct()); p.f("release", "Release", expo(5, 8000), 900, time());
	p.c("filter", "Filter", { "LP", "BP", "HP" }, 0); p.f("cutoff", "Cutoff", expo(20, 20000), 4000, hz); p.f("reso", "Reso", u, .2f, pct()); p.f("fenv", "Filter Env", w, .25f, bip()); p.f("key", "Filter Key", u, .5f, pct()); p.c("voices", "Voices", { "1", "2", "4", "8" }, 2); p.f("glide", "Glide", { 0, 2000, 0, .3f }, 0, time()); p.f("level", "Level", { -48, 6 }, -6, db);
	p.i("transp", "Transp", -24, 24, 0, st("", " st", true)); p.i("fine", "Fine", -100, 100, 0, st("", " ct", true)); p.i("bend", "Bend", 0, 24, 2, st("\xc2\xb1", " st", false)); p.f("velo", "Velo", u, .5f, pct());
	// Motion ed Envelope del device: Wander lento su X, Y e Morph, l'inviluppo su Radius
	Start s; s.engine[0] = 1; s.engine[1] = 0; s.note[0] = s.note[1] = false; s.rate[0] = .08f; s.attack = 20; s.decay = 1200; s.more = { { cexmod::kA1 + 1, cexter::dY, .09 }, { cexmod::kEnv, cexter::dRadius, .35 }, { cexmod::kA1 + 3, cexter::dMorph, .1 } }; add(l, kDests, { cexmod::kA1, cexter::dX, .09 }, s); return l;
}

TerrainProcessor::TerrainProcessor() : Instrument("Terrain", layout(), { "eco" }) { for (size_t i = 0; i < std::size(kIds); ++i) src[i] = apvts.getRawParameterValue(kIds[i]); cexter::shared(); }
cexter::Settings TerrainProcessor::settings() const
{
	auto v = [this](int i) { return (double) src[(size_t) i]->load(std::memory_order_relaxed); }; auto k = [&v](int i) { return juce::roundToInt(v(i)); };
	cexter::Settings s; s.from = k(0); s.to = k(1); s.morph = v(2); s.detail = v(3); s.warp = v(4); s.smooth = v(5); s.x = v(6); s.y = v(7); s.form = { v(8), v(9), v(11), v(12), v(13) }; s.radius = v(10); s.rotate = v(14); s.width = v(15); s.freeze = v(16) > .5; s.eco = v(17) > .5;
	s.attack = v(18); s.decay = v(19); s.sustain = v(20); s.release = v(21); s.filter = k(22); s.cutoff = v(23); s.reso = v(24); s.filterEnv = v(25); s.key = v(26); s.voices = 1 << k(27); s.glide = v(28); s.level = v(29); s.transp = k(30); s.fine = k(31); s.bend = k(32); s.velo = v(33); mods.read(s.mod); return s;
}
void TerrainProcessor::prepareToPlay(double r, int) { take(); synth->prepare(r); restart(); }

// ---------------------------------------------------------------- la superficie User
void TerrainProcessor::use(const std::vector<float>& rows, const juce::String& name)
{
	const juce::ScopedLock b(buildLock); std::shared_ptr<std::vector<float>> d; const bool some = ! rows.empty(); if (some) { d = std::make_shared<std::vector<float>>((size_t) cexter::kBank); cexter::render(cexter::gridOf(rows), d->data()); }
	const int waiting = pending.exchange(-1); int set = 2; if (some) { set = waiting == 0 || waiting == 1 ? waiting : 1 - latest; sets[(size_t) set] .resize((size_t) cexter::kBank); std::copy(d->begin(), d->end(), sets[(size_t) set].begin()); latest = set; }      // se il motore non ha ancora preso l'ultima, si riscrive quella
	{ const juce::ScopedLock l(userLock); user = rows; userName = some ? name : juce::String(); map = d; } pending.store(set, std::memory_order_release);
}
bool TerrainProcessor::load(const juce::File& f)
{
	juce::AudioFormatManager m; m.registerBasicFormats(); const std::unique_ptr<juce::AudioFormatReader> r(m.createReaderFor(f)); if (r == nullptr || r->lengthInSamples < 64 || r->numChannels < 1) return false;
	const int n = (int) juce::jmin(r->lengthInSamples, (juce::int64) (r->sampleRate * 120)); juce::AudioBuffer<float> b((int) juce::jmin(2u, r->numChannels), n); if (! r->read(&b, 0, n, 0, true, true)) return false;
	std::vector<float> x(b.getReadPointer(0), b.getReadPointer(0) + n); for (auto& v : x) if (! std::isfinite(v)) v = 0; const auto rows = cexter::rowsOf(x); if (rows.empty()) return false; use(rows, f.getFileNameWithoutExtension()); changed(); return true;
}
void TerrainProcessor::saveMore(juce::ValueTree& t) { const juce::ScopedLock l(userLock); if (user.empty()) return; juce::ValueTree c("MAP"); c.setProperty("name", userName, nullptr); c.setProperty("data", juce::MemoryBlock(user.data(), user.size() * sizeof(float)).toBase64Encoding(), nullptr); t.appendChild(c, nullptr); }
void TerrainProcessor::loadMore(const juce::ValueTree& t)
{
	std::vector<float> x; juce::MemoryBlock m; const auto c = t.getChildWithName("MAP"); constexpr size_t row = cexter::N * sizeof(float); if (c.isValid() && m.fromBase64Encoding(c.getProperty("data").toString()) && m.getSize() >= row && m.getSize() % row == 0 && m.getSize() <= row * cexter::kRows) { x.resize(m.getSize() / sizeof(float)); std::memcpy(x.data(), m.getData(), m.getSize()); for (auto& v : x) v = std::isfinite(v) ? juce::jlimit(-100.0f, 100.0f, v) : 0; } use(x, c.getProperty("name").toString());
}

juce::AudioProcessorEditor* TerrainProcessor::createEditor() { return new TerrainEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TerrainProcessor(); }
