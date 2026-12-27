// I parametri delle modulazioni interne, uguali in tutti gli instrument: li crea, li legge per il motore e scrive i valori
#pragma once
#include "../../dsp/mod/Modulators.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace cex::modp {
using S = juce::String; using FA = juce::AudioParameterFloatAttributes; using IA = juce::AudioParameterIntAttributes; using Range = juce::NormalisableRange<float>; using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
inline const juce::StringArray divNames { "4/1", "2/1", "1/1", "1/2D", "1/2", "1/4D", "1/2T", "1/4", "1/8D", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, rhythmNames { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4", "1/2", "1/1" }, engineNames { "Tide", "Drunk", "Segment", "Keyframe", "Euclid" }, typeNames { "Ramp", "Step", "Hold" }, easeNames { "Step", "Linear", "In 4", "Out 4", "Sine", "Bounce" }, shapeNames { "Gate", "Decay", "Ramp", "Random", "Stairs" }, sourceNames { "Env", "LFO", "A 1", "A 2", "A 3", "A 4", "B 1", "B 2", "B 3", "B 4", "Vel", "Wheel" };
constexpr double divBeats[] { 16, 8, 4, 3, 2, 1.5, 4 / 3.0, 1, .75, 2 / 3.0, .5, 1 / 3.0, .25, 1 / 6.0, .125 }, rhythmBeats[] { .125, 1 / 6.0, .25, 1 / 3.0, .5, 1, 2, 4 };

inline float number(const S& s) { return s.retainCharacters("0123456789.-").getFloatValue(); }
inline S signedText(double v, int d) { const S n(v, d); const double w = n.getDoubleValue(); return w > 0 ? "+" + n : w == 0 ? n.replace("-", "") : n; }
inline S timeText(double v) { return v < 9.95 ? S(v, 1) + " ms" : v < 999.5 ? S(juce::roundToInt(v)) + " ms" : S(v / 1000, 2) + " s"; }
inline float timeOf(const S& s) { return number(s) * (s.trim().endsWithIgnoreCase("s") && ! s.trim().endsWithIgnoreCase("ms") ? 1000.0f : 1.0f); }
inline Range expo(float a, float b) { const float k = std::log(b / a); return { a, b, [=](float, float, float u) { return a * std::exp(k * u); }, [=](float, float, float v) { return std::log(juce::jmax(a, v) / a) / k; } }; }
inline FA pct() { return FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v * 100)) + "%"; }).withValueFromStringFunction([](const S& s) { return number(s) / 100; }); }
inline FA bip() { return FA().withStringFromValueFunction([](float v, int) { return signedText(v * 100, 0) + "%"; }).withValueFromStringFunction([](const S& s) { return number(s) / 100; }); }
inline FA time() { return FA().withLabel("ms").withStringFromValueFunction([](float v, int) { return timeText(v); }).withValueFromStringFunction(timeOf); }
inline FA hertz() { return FA().withLabel("Hz").withStringFromValueFunction([](float v, int) { return S(v, v < 1 ? 3 : 2) + " Hz"; }).withValueFromStringFunction(number); }
inline S segTime(double v) { const double a = std::pow(1 / 31.25, -.125), b = std::pow(1 / 500000.0, -.125); return timeText(std::pow(a + v * (b - a), 8) / 31.25); }
inline S slideTime(double v) { return timeText(.1 * std::pow(40000, v)); }

struct Adder {
	Layout& l;
	void f(const S& id, const S& n, Range r, float d, const FA& a) { l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id, 1), n, r, d, a)); }
	void i(const S& id, const S& n, int lo, int hi, int d, const IA& a = {}) { l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID(id, 1), n, lo, hi, d, a)); }
	void c(const S& id, const S& n, const juce::StringArray& o, int d) { l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(id, 1), n, o, d)); }
	void b(const S& id, const S& n, bool d = false) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id, 1), n, d)); }
};
// come sono i modulatori appena aperto lo strumento
struct Start { int engine[cexmod::kMods] { 0, 1 }; bool note[cexmod::kMods] { true, false }; float rate[cexmod::kMods] { .5f, 1.5f }, attack = 10, decay = 600, lfo = 1; int lfoDiv = 7; std::vector<cexmod::Link> more; };      // more: altri collegamenti gia' fatti
// first = primo collegamento gia' fatto (sorgente, destinazione, quanto)
inline void add(Layout& l, const juce::StringArray& dests, cexmod::Link first, const Start& start = {})
{
	Adder p { l }; juce::StringArray src { "None" }; src.addArray(sourceNames); const Range u { 0, 1 }, w { -1, 1 };
	p.f("env_attack", "Env Attack", expo(1, 5000), start.attack, time()); p.f("env_decay", "Env Decay", expo(5, 8000), start.decay, time()); p.f("lfo_rate", "LFO Rate", expo(.05f, 20), start.lfo, hertz()); p.c("lfo_div", "LFO Division", divNames, start.lfoDiv); p.b("lfo_sync", "LFO Sync");
	for (int k = 0; k < cexmod::kLinks; ++k) { const S a = "link" + S(k + 1) + "_", n = "Link " + S(k + 1) + " "; const auto q = k == 0 ? first : k <= (int) start.more.size() ? start.more[(size_t) (k - 1)] : cexmod::Link(); const bool on = q.src >= 0; p.c(a + "src", n + "Source", src, on ? q.src + 1 : 0); p.c(a + "dst", n + "Destination", dests, on ? q.dst : 0); p.f(a + "amt", n + "Amount", w, on ? (float) q.amount : .3f, bip()); }
	for (int m = 0; m < cexmod::kMods; ++m) {
		const S a = m ? "b_" : "a_", n = m ? "B " : "A "; const cexmod::ModSet d;
		p.c(a + "engine", n + "Engine", engineNames, start.engine[m]); p.b(a + "sync", n + "Sync"); p.b(a + "note", n + "Restart on Note", start.note[m]); p.f(a + "rate", n + "Rate", expo(.05f, 20), start.rate[m], hertz()); p.c(a + "div", n + "Division", divNames, 7);
		p.f(a + "shape", n + "Tide Shape", u, .5f, pct()); p.f(a + "slope", n + "Tide Slope", u, .5f, pct()); p.f(a + "smooth", n + "Tide Smooth", u, .5f, pct()); p.f(a + "shift", n + "Tide Shift", u, .7f, pct()); p.c(a + "cycle", n + "Tide Cycle", { "AD", "Loop", "AR" }, 1); p.c(a + "outs", n + "Tide Outputs", { "Gates", "Ampl", "Phase", "Freq" }, 2);
		p.f(a + "interp", n + "Drunk Interp", u, .6f, pct()); p.f(a + "random", n + "Drunk Random", u, .4f, pct()); p.f(a + "step", n + "Drunk Step", u, .5f, pct()); p.f(a + "evolve", n + "Drunk Evolve", u, 0, pct()); p.f(a + "width", n + "Drunk Width", u, .5f, pct()); p.f(a + "breath", n + "Drunk Breath", u, 0, pct()); p.b(a + "freeze", n + "Drunk Freeze");
		static constexpr int ty[] { 0, 0, 2, 0, 1, 1 }; static constexpr float mn[] { .25f, .4f, .6f, .5f, .3f, .7f }, ax[] { .5f, .5f, .3f, .5f, .2f, .2f }; p.i(a + "length", n + "Segments", 1, 6, 4);
		for (int i = 0; i < 6; ++i) { const S b = a + "seg" + S(i + 1) + "_", q = n + "Segment " + S(i + 1) + " "; const auto z = (size_t) i; p.c(b + "type", q + "Type", typeNames, ty[z]); p.b(b + "loop", q + "Loop", i == 2); p.f(b + "main", q + "Main", u, mn[z], pct()); p.f(b + "aux", q + "Aux", u, ax[z], pct()); }
		p.f(a + "frame", n + "Frame", u, 0, pct()); p.c(a + "drive", n + "Frame Drive", { "Manual", "Loop", "Step" }, 1); p.b(a + "poly", n + "Poly LFO"); for (int i = 0; i < 4; ++i) p.c(a + "ease" + S(i + 1), n + "Ease " + S(i + 1), easeNames, d.ease[(size_t) i]); for (int i = 0; i < 4; ++i) p.f(a + "resp" + S(i + 1), n + "Response " + S(i + 1), u, 0, pct());
		p.f(a + "pshape", n + "Poly Shape", u, .3f, pct()); p.f(a + "pshapespread", n + "Poly Shape Spread", w, .4f, bip()); p.f(a + "pphasespread", n + "Poly Phase Spread", w, .4f, bip()); p.f(a + "pcouple", n + "Poly Couple", w, 0, bip());
		static constexpr int rt[] { 2, 2, 4, 2 }, st[] { 16, 12, 8, 16 }, fi[] { 5, 7, 3, 9 }, ro[] { 0, 2, 0, 5 }, sh[] { 1, 0, 3, 4 }; const auto ln = FA().withStringFromValueFunction([](float v, int) { return S(juce::roundToInt(v)) + "%"; }).withValueFromStringFunction(number);
		for (int i = 0; i < 4; ++i) { const S b = a + "euc" + S(i + 1) + "_", q = n + "Rhythm " + S(i + 1) + " "; p.c(b + "rate", q + "Rate", rhythmNames, rt[i]); p.i(b + "steps", q + "Steps", 1, 32, st[i]); p.i(b + "fill", q + "Fill", 0, 32, fi[i]); p.i(b + "rotate", q + "Rotate", 0, 31, ro[i]); p.c(b + "shape", q + "Shape", shapeNames, sh[i]); p.f(b + "chance", q + "Chance", u, 1, pct()); p.f(b + "length", q + "Length", expo(5, 800), 90, ln); p.f(b + "attack", q + "Attack", Range(0, 2000, 0, .3f), 1, time()); }
	}
}
// legge tutto dai parametri, senza allocare
class Reader
{
public:
	Reader(juce::AudioProcessorValueTreeState& t)
	{
		auto g = [&t](const S& id) { auto* p = t.getRawParameterValue(id); jassert(p != nullptr); return p; };
		for (const char* s : { "env_attack", "env_decay", "lfo_rate", "lfo_div", "lfo_sync" }) head.push_back(g(s)); for (int k = 1; k <= cexmod::kLinks; ++k) for (const char* s : { "_src", "_dst", "_amt" }) links.push_back(g("link" + S(k) + s));
		for (int m = 0; m < cexmod::kMods; ++m) {
			const S a = m ? "b_" : "a_"; auto& v = mod[(size_t) m]; for (const char* s : { "engine", "sync", "note", "rate", "div", "shape", "slope", "smooth", "shift", "cycle", "outs", "interp", "random", "step", "evolve", "width", "breath", "freeze", "length" }) v.push_back(g(a + s));
			for (int i = 1; i <= 6; ++i) for (const char* s : { "_type", "_loop", "_main", "_aux" }) v.push_back(g(a + "seg" + S(i) + s)); for (const char* s : { "frame", "drive", "poly", "pshape", "pshapespread", "pphasespread", "pcouple" }) v.push_back(g(a + s)); for (int i = 1; i <= 4; ++i) { v.push_back(g(a + "ease" + S(i))); v.push_back(g(a + "resp" + S(i))); }
			for (int i = 1; i <= 4; ++i) for (const char* s : { "_rate", "_steps", "_fill", "_rotate", "_shape", "_chance", "_length", "_attack" }) v.push_back(g(a + "euc" + S(i) + s));
		}
	}
	void read(cexmod::Settings& s) const
	{
		const std::vector<std::atomic<float>*>* from = &head; size_t i = 0; auto v = [&] { return (double) (*from)[i++]->load(std::memory_order_relaxed); }; auto k = [&] { return juce::roundToInt(v()); }; auto on = [&] { return v() > .5; };
		s.attack = v(); s.decay = v(); s.lfoHz = v(); s.lfoBeats = divBeats[k()]; s.lfoSync = on(); from = &links; i = 0; for (auto& l : s.link) { l.src = k() - 1; l.dst = k(); l.amount = v(); }
		for (size_t m = 0; m < cexmod::kMods; ++m) {
			auto& q = s.mod[m]; from = &mod[m]; i = 0; q.engine = k(); q.sync = on(); q.note = on(); q.hz = v(); q.beats = divBeats[k()]; q.tide.shape = v(); q.tide.slope = v(); q.tide.smooth = v(); q.tide.shift = v(); q.tide.cycle = k(); q.tide.outs = k(); q.drunk.interp = v(); q.drunk.random = v(); q.drunk.step = v(); q.drunk.evolve = v(); q.drunk.width = v(); q.drunk.breath = v(); q.drunk.freeze = on(); q.length = k();
			for (auto& g : q.seg) { g.type = k(); g.loop = on(); g.main = v(); g.aux = v(); } q.frame = v(); q.drive = k(); q.poly = on(); q.pShape = v(); q.pShapeSpread = v(); q.pPhaseSpread = v(); q.pCouple = v(); for (size_t j = 0; j < 4; ++j) { q.ease[j] = k(); q.resp[j] = v(); }
			for (auto& r : q.rhythm) { r.beats = rhythmBeats[k()]; r.steps = k(); r.fill = k(); r.rotate = k(); r.shape = k(); r.chance = v(); r.length = v(); r.attack = v(); }
		}
	}
private:
	std::vector<std::atomic<float>*> head, links; std::array<std::vector<std::atomic<float>*>, cexmod::kMods> mod;
};
// i punti di Keyframe che si vedono appena aperto, e il loro posto nello stato
inline cexmod::Keys firstKeys(int m) { cexmod::Keys k; static constexpr float a[2][3][5] { { { 0, .15f, .8f, .5f, .3f }, { .45f, .9f, .2f, .5f, .85f }, { .8f, .4f, .65f, .95f, .1f } }, { { 0, .5f, .2f, .9f, .6f }, { .3f, .1f, .7f, .4f, .3f }, { .7f, .8f, .5f, .1f, .9f } } }; k.n = 3; for (int i = 0; i < 3; ++i) for (int c = 0; c < 5; ++c) k.v[(size_t) (c * cexmod::kKeys + i)] = a[m][i][c]; return k; }
inline juce::ValueTree toTree(const std::array<cexmod::Keys, cexmod::kMods>& keys) { juce::ValueTree t("KEYFRAMES"); for (int m = 0; m < cexmod::kMods; ++m) { juce::StringArray s; const auto& k = keys[(size_t) m]; for (int i = 0; i < k.n; ++i) for (int c = 0; c < 5; ++c) s.add(S(k.v[(size_t) (c * cexmod::kKeys + i)], 6)); t.setProperty(m ? "b" : "a", s.joinIntoString(" "), nullptr); } return t; }
inline void fromTree(const juce::ValueTree& t, std::array<cexmod::Keys, cexmod::kMods>& keys)
{
	if (! t.hasType("KEYFRAMES")) return;
	for (int m = 0; m < cexmod::kMods; ++m) { cexmod::Keys k; const auto s = juce::StringArray::fromTokens(t.getProperty(m ? "b" : "a").toString(), " ", {}); k.n = juce::jmin(cexmod::kKeys, s.size() / 5); float last = 0; for (int i = 0; i < k.n; ++i) for (int c = 0; c < 5; ++c) { float x = s[i * 5 + c].getFloatValue(); x = std::isfinite(x) ? juce::jlimit(0.0f, 1.0f, x) : 0; if (c == 0) last = x = juce::jmax(x, last); k.v[(size_t) (c * cexmod::kKeys + i)] = x; } keys[(size_t) m] = k; }
}
}
