#include "Editor.h"
#include <complex>
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexso::kBlock;
using cexso::kInfo;
using cexso::kModels;

namespace {
constexpr float boxY = 302, boxH = 74, waveX = 70, waveW = 300, barX = 378, barW = 222; constexpr int kFft = 4096, kBars = 64, kWave = 800; const C kNow = rgb(0xff86c8), kPlay = rgb(0xeafff2);
struct Family { const char* name; int first; juce::uint32 ink; }; constexpr Family kFamily[] { { "analog", 0, 0x7dffb0 }, { "triple", 9, 0xc8ff7d }, { "digital", 14, 0x62c8ff }, { "formant", 21, 0xff86c8 }, { "fm", 24, 0xffb347 }, { "physical", 28, 0xb9a2ff }, { "drum", 34, 0xff8a6a }, { "wave", 37, 0x7de8ff }, { "noise", 41, 0xd9d6ca } };
const Family& familyOf(int m) { int f = 8; while (m < kFamily[f].first) --f; return kFamily[f]; }
bool strikes(int m) { return m == 28 || (m >= 32 && m <= 36); }      // modelli che si spengono da soli
juce::Rectangle<float> cellOf(int m) { return { 70 + 66.4f * (float) (m & 7), 93 + 34.0f * (float) (m >> 3), 63.6f, 32 }; }
float dotX(double t) { return waveX + 12 + (float) t * (waveW - 24); } float dotY(double c) { return boxY + boxH - 10 - (float) c * (boxH - 20); } float barAt(double hz) { return barX + 5 + (float) (std::log(hz / 40) / std::log(400.0)) * (barW - 10); }
using Tone = std::vector<float>;
// da un punto che sale, kWave campioni a 48 kHz
juce::Path waveOf(const Tone& y, double sr, juce::Rectangle<float> r, float least, bool steps)
{
	juce::Path p; const int n = (int) y.size(), len = juce::jmin(n / 2, juce::roundToInt(kWave * sr / 48000)); int at = 0; float pk = least; for (int i = 1; i < n - len; ++i) if (y[(size_t) i - 1] < 0 && y[(size_t) i] >= 0) { at = i; break; } for (int i = 0; i < len; ++i) pk = juce::jmax(pk, std::abs(y[(size_t) (at + i)]));
	const int st = steps ? 1 : juce::jmax(1, len / 200); float last = 0; for (int i = 0; i < len; i += st) { const float v = y[(size_t) (at + i)]; const juce::Point<float> q { r.getX() + r.getWidth() * (float) i / (float) len, r.getCentreY() - r.getHeight() * .46f * v / pk }; if (i == 0) p.startNewSubPath(q); else { if (steps && v != last) p.lineTo(q.x, p.getCurrentPosition().y); if (! steps || v != last || i + st >= len) p.lineTo(q); } last = v; } return p;
}
// da 40 Hz a 16 kHz, 66 dB
std::array<float, kBars> barsOf(const Tone& y, double sr)
{
	std::vector<std::complex<float>> a(kFft); for (int i = 0; i < kFft; ++i) a[(size_t) i] = y[(size_t) i] * (.5f - .5f * std::cos(2 * kPi * (float) i / kFft)); for (int i = 1, j = 0; i < kFft; ++i) { int b = kFft >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[(size_t) i], a[(size_t) j]); }
	for (int l = 2; l <= kFft; l <<= 1) { const auto w = std::polar(1.0f, -2 * kPi / (float) l); for (int i = 0; i < kFft; i += l) { std::complex<float> k = 1; for (int j = 0; j < l / 2; ++j) { const auto u = a[(size_t) (i + j)], v = a[(size_t) (i + j + l / 2)] * k; a[(size_t) (i + j)] = u + v; a[(size_t) (i + j + l / 2)] = u - v; k *= w; } } }
	std::array<float, kBars> o; for (int b = 0; b < kBars; ++b) { const double f0 = 40 * std::pow(400, (b - .5) / kBars) * kFft / sr, f1 = 40 * std::pow(400, (b + .5) / kBars) * kFft / sr; double s = 0; for (int n = juce::jmax(1, (int) f0); n <= juce::jmin(kFft / 2 - 1, (int) std::ceil(f1)); ++n) s = juce::jmax(s, (double) std::norm(a[(size_t) n]) * juce::jmax(0.0, 1 - juce::jmax(0.0, f0 - n, n - f1))); o[(size_t) b] = clip01((float) ((10 * std::log10(s + 1e-12) - 20 * std::log10(kFft / 8.0) + 66) / 66)); } return o;
}
}

struct ShapeOscEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "SHAPEOSC", "forty-eight shapes, two controls", false); cex::panel::frame(g, 36, 414, 240, 280, "SHAPE"); cex::panel::frame(g, 286, 414, 276, 280, S::fromUTF8("PITCH \xc2\xb7 CHORD")); cex::panel::frame(g, 572, 414, 286, 280, S::fromUTF8("ENVELOPE \xc2\xb7 OUT")); lcd(g, { 73, 430, 166, 26 }); text(g, "VOICES", 294, 443, bahn(10.5f, true), rgb(0xe9e6da), 1); }
};
// una scritta che cambia
struct ShapeOscEditor::Note : juce::Component
{
	std::function<S()> get; S now; int just; float px; bool bright; Note(std::function<S()> f, int j, float p, bool b) : get(std::move(f)), now(get()), just(j), px(p), bright(b) { setInterceptsMouseClicks(false, false); }
	void refresh() { if (const S s = get(); s != now) { now = s; repaint(); } }
	void paint(G& g) override { text(g, now, just > 0 ? 0 : just < 0 ? (float) getWidth() : (float) getWidth() / 2, (float) getHeight() / 2, bahn(px, bright), bright ? phosphor : faint, just); }
};

// ---------------------------------------------------------------- le onde dei 48 modelli e il suono che si vede quando nessuno suona: un Do 3 fatto con lo stesso motore
struct ShapeOscEditor::Preview
{
	static constexpr double rate = 48000; cexso::Model model; cexdsp::Resampler down; Tone tone; cexso::Settings done; bool ready = false; int thumbs = 0; std::array<juce::Path, kModels> thumb;
	Preview() { down.prepare(cexso::kRate, rate); }
	Tone render(int m, double timbre, double color, int n)
	{
		cexso::Controls c; c.model = m; c.note = 48; c.timbre = timbre; c.color = color; const int skip = strikes(m) ? 480 : 19200, need = skip + n * 2 + down.taps(); Tone y((size_t) (need + kBlock)); model.prepare(0x21); for (int i = 0; i < need; i += kBlock) { c.strike = i == 0; model.render(c, y.data() + i); } Tone o((size_t) n); for (int i = 0; i < n; ++i) o[(size_t) i] = down.read(y.data() + skip + i * 2, 0); return o;
	}
	bool advance(const cexso::Settings& s)
	{
		for (int k = 0; k < 2 && thumbs < kModels; ++k, ++thumbs) thumb[(size_t) thumbs] = waveOf(render(thumbs, .5, .5, 2048), rate, { 0, 0, 1, 1 }, .02f, false);
		if (ready && s.model == done.model && s.timbre == done.timbre && s.color == done.color && s.rate == done.rate && s.bits == done.bits) return false; tone = render(s.model, s.timbre, s.color, kFft); cexso::Crush q; for (auto& x : tone) { double a = .5 * x, b = a; q.run(a, b, s.rate, s.bits, rate); x = (float) a; } done = s; ready = true; return true;
	}
};

// ---------------------------------------------------------------- la mappa dei modelli, l'onda da trascinare, lo spettro
struct ShapeOscEditor::Atlas : juce::Component, juce::SettableTooltipClient
{
	ShapeOscProcessor& p; ShapeOscEditor& ed; Preview& pre; ShapeOscProcessor::View v; cexso::Settings s; Tone live { Tone((size_t) kFft) }; juce::Path wave; std::array<float, kBars> bars {}; bool sounding = false, drawn = false; std::unique_ptr<juce::ParameterAttachment> held[2]; juce::Point<float> offset;
	Atlas(ShapeOscEditor& e) : p(e.shape), ed(e), pre(*e.preview), s(p.settings()) { setTitle("Shape atlas"); setTooltip("Click a shape to choose it. Drag on the wave: Timbre from left to right, Color upwards"); setOpaque(true); advance(); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	static int modelAt(juce::Point<float> q) { for (int i = 0; i < kModels; ++i) if (cellOf(i).contains(q)) return i; return -1; } static bool onWave(juce::Point<float> q) { return juce::Rectangle<float>(waveX, boxY, waveW, boxH).contains(q); }
	void mouseMove(const juce::MouseEvent& e) override { const auto q = to(e); setMouseCursor(onWave(q) ? juce::MouseCursor::CrosshairCursor : modelAt(q) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; const auto q = to(e); s = p.settings(); if (const int m = modelAt(q); m >= 0) { setTo(ed.param("model"), (float) m); s = p.settings(); repaint(); return; } if (! onWave(q)) return;
		for (int i = 0; i < 2; ++i) { held[i] = std::make_unique<juce::ParameterAttachment>(ed.param(i ? "color" : "timbre"), [](float) {}); held[i]->beginGesture(); } offset = juce::Point<float>(dotX(s.timbre), dotY(s.color)) - q; if (offset.getDistanceFromOrigin() > 12) { offset = {}; mouseDrag(e); }
	}
	void mouseDrag(const juce::MouseEvent& e) override { if (held[0] == nullptr) return; const auto q = to(e) + offset; held[0]->setValueAsPartOfGesture(clip01((q.x - waveX - 12) / (waveW - 24))); held[1]->setValueAsPartOfGesture(clip01((boxY + boxH - 10 - q.y) / (boxH - 20))); s = p.settings(); repaint(); }
	void mouseUp(const juce::MouseEvent&) override { for (auto& h : held) { if (h) h->endGesture(); h = nullptr; } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (onWave(to(e))) for (const char* id : { "timbre", "color" }) { auto& q = ed.param(id); setTo(q, q.convertFrom0to1(q.getDefaultValue())); } }
	void advance()
	{
		s = p.settings(); v = p.getView(); const bool fresh = pre.advance(s), was = sounding; const auto& n = v.voice[(size_t) v.newest]; sounding = v.sounding && n.amp > .002; const auto& t = p.trace(); const juce::Rectangle<float> r { waveX + 6, boxY + 4, waveW - 12, boxH - 8 };
		if (sounding) { const int h = t.head.load(std::memory_order_acquire); for (int i = 0; i < kFft; ++i) live[(size_t) i] = t.y[(size_t) ((h - kFft + i + cexso::Synth::kTrace) % cexso::Synth::kTrace)].load(std::memory_order_relaxed); wave = waveOf(live, v.base, r, .02f, n.hz < 24000 || n.bits < 9); bars = barsOf(live, v.base); }
		else if (fresh || was || ! drawn) { wave = waveOf(pre.tone, Preview::rate, r, .02f, s.rate < 24000 || s.bits < 9); bars = barsOf(pre.tone, Preview::rate); } drawn = true; repaint();
	}
	void cell(G& g, int m) const
	{
		const auto r = cellOf(m); const bool on = s.model == m; bool heard = false; for (const auto& w : v.voice) heard = heard || (w.model == m && w.amp > .02); const auto ink = rgb(familyOf(m).ink); g.setColour(on ? ink : phosphor.withAlpha(.07f)); g.fillRoundedRectangle(r, 3); if (heard || ! on) { g.setColour(heard ? kPlay : strongGrid); g.drawRoundedRectangle(r.reduced(heard ? .5f : 0), 3, heard ? 1.6f : 1); }
		text(g, kInfo[m].cell, r.getX() + 5, r.getY() + 9, bahn(9.5f, true), on ? glass : ink, 1); if (m < pre.thumbs) { g.setColour(on ? glass : dimGreen); g.strokePath(pre.thumb[(size_t) m], juce::PathStrokeType(1.1f), juce::AffineTransform::scale(r.getWidth() - 10, r.getHeight() - 18).translated(r.getX() + 5, r.getY() + 15)); }
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const auto& n = v.voice[(size_t) v.newest]; const int note = sounding ? n.note : 48; int count = 0; for (const auto& w : v.voice) count += w.amp > .01; for (int i = 0; i < kModels; ++i) cell(g, i);
		text(g, "shape atlas", 70, 81, bahn(14, true), phosphor, 1); text(g, noteName(note) + "   " + S(440 * std::exp2((note + s.transp + s.fine / 100 - 69) / 12), 1) + " Hz   " + S(count) + (count == 1 ? " note" : " notes"), 600, 81, bahn(11.5f), phosphor, -1);
		g.setColour(strongGrid); g.drawRect(waveX, boxY, waveW, boxH, 1.0f); g.drawRect(barX, boxY, barW, boxH, 1.0f); const float x = dotX(s.timbre), y = dotY(s.color); const float dash[] { 2, 4 }; g.setColour(phosphor.withAlpha(.4f)); g.drawDashedLine({ x, boxY + 2, x, boxY + boxH - 2 }, dash, 2); g.drawDashedLine({ waveX + 2, y, waveX + waveW - 2, y }, dash, 2);
		g.setColour(kPlay.withAlpha(sounding ? 1.f : .7f)); g.strokePath(wave, juce::PathStrokeType(1.9f)); node(g, x, y); if (sounding) { g.setColour(kNow); circ(g, dotX(n.timbre), dotY(n.color), 4); }
		g.setColour(phosphor.withAlpha(sounding ? .75f : .5f)); const float w = (barW - 10) / kBars; for (int b = 0; b < kBars; ++b) { const float h = bars[(size_t) b] * (boxH - 14); g.fillRect(barX + 5 + (float) b * w, boxY + boxH - 1 - h, w - .6f, h); } for (const int f : { 100, 1000, 10000 }) text(g, f < 1000 ? S(f) : S(f / 1000) + "k", barAt(f), boxY + 11, bahn(9), dimGreen, 0);
	}
};

// ---------------------------------------------------------------- montaggio
ShapeOscEditor::ShapeOscEditor(ShapeOscProcessor& p) : Panel(p, { { "Model", "model" }, { "Timbre", "timbre" }, { "Color", "color" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Decay", "decay" }, { "Rate", "rate" }, { "Bits", "bits" }, { "Detune", "detune" }, { "Width", "width" }, { "Level", "level" } }, "back to atlas"), shape(p)
{
	face = std::make_unique<Plate>(); preview = std::make_unique<Preview>(); atlas = std::make_unique<Atlas>(*this); assemble(*face, *atlas, false, { 593, 430 });
	const auto say = [this](std::function<S()> s, float x, float y, float w, int just, float px, bool bright = false) { auto* n = notes.add(new Note(std::move(s), just, px, bright)); put(*n, x, y, w, 16); };
	push("<", 44, 430, 26, 26, [this] { step(-1); }); push(">", 242, 430, 26, 26, [this] { step(1); }); say([this] { const int m = choice("model"); return S(m + 1) + S::fromUTF8(" \xc2\xb7 ") + S::fromUTF8(kInfo[m].name); }, 81, 435, 156, 1, 13, true);
	dial("timbre", 98, 506, 24, 74); dial("color", 214, 506, 24, 74); say([this] { return S::fromUTF8(kInfo[choice("model")].timbre); }, 40, 581, 116, 0, 11.5f); say([this] { return S::fromUTF8(kInfo[choice("model")].color); }, 156, 581, 116, 0, 11.5f);
	dial("model", 74, 626, 15, 48); dial("drift", 134, 626, 15, 48); push("Scatter", 182, 606, 82, 26, [this] { scatter(); }); say([this] { return S(familyOf(choice("model")).name) + " family"; }, 172, 638, 102, 0, 11);
	row("voices", { "1", "2", "4", "8" }, 334, 430, 25, 23.5f, 26, 11.5f); push("Chord", 438, 430, 46, 26, [this] { setTo(param("chord"), choice("chord") ? 0.f : 1.f); }, [this] { return choice("chord") == 1; }, 11.5f);
	for (int i = 0; i < 3; ++i) push(S(i + 2), 487 + 23.5f * (float) i, 430, 22.5f, 26, [this, i] { setTo(param("size"), (float) i); setTo(param("chord"), 1); }, [this, i] { return choice("chord") == 1 && choice("size") == i; }, 11.5f);
	int i = 0; for (const char* q : { "transp", "fine", "glide", "bend" }) dial(q, 321 + 68.f * (float) i++, 494); i = 0; for (const char* q : { "scale", "root", "octave", "type", "detune" }) dial(q, 316 + 54.f * (float) i++, 600, 15, 52);
	say([this] { const int k = choice("scale"); return k ? "scale: " + S(cexso::kScaleName[k]) + " on " + param("root").getCurrentValueAsText() : S("scale: all pitches"); }, 290, 674, 268, 0, 11);
	i = 0; for (const char* q : { "attack", "decay", "sustain", "release" }) dial(q, 602 + 53.f * (float) i++, 494, 16, 50); row("mode", { "ADSR" }, 792, 474, 0, 58, 24, 12.5f); push("Strike", 792, 501, 58, 24, [this] { setTo(param("mode"), 1); }, [this] { return choice("mode") == 1; }); push("Drone", 792, 528, 58, 24, [this] { setTo(param("mode"), 2); }, [this] { return choice("mode") == 2; });
	i = 0; for (const char* q : { "rate", "bits", "velo", "width", "level" }) dial(q, 602 + 56.f * (float) i++, 600, 15, 53); say([this] { return S(juce::StringArray { "key and envelope", "the shape rings by itself", "always on, from the first note" }[choice("mode")]); }, 576, 674, 278, 0, 11); finish();
}
ShapeOscEditor::~ShapeOscEditor() = default;
void ShapeOscEditor::advance(bool visible) { for (auto* n : notes) n->refresh(); if (visible) atlas->advance(); }
bool ShapeOscEditor::acts(const S& id) const
{
	const bool chord = choice("chord") == 1; const int mode = choice("mode"); if (id == "root") return choice("scale") > 0; if (id == "octave") return choice("scale") == 0; if (id == "type" || id == "detune" || id == "width") return chord; if (id == "attack" || id == "decay" || id == "sustain") return mode == 0; return true;
}
S ShapeOscEditor::label(const S& id) const { return id == "type" ? "Chord" : ""; }
S ShapeOscEditor::shown(const S& id) const { if (id == "scale") if (const S n(cexso::kScaleName[choice("scale")]); n.length() > 8) return n.substring(0, 7).trimCharactersAtEnd(" .") + S::fromUTF8("\xe2\x80\xa6"); return id == "model" ? S(choice("model") + 1) : S(); }
void ShapeOscEditor::step(int d) { setTo(param("model"), (float) ((choice("model") + d + kModels) % kModels)); }
void ShapeOscEditor::scatter() { auto& q = juce::Random::getSystemRandom(); for (const char* id : { "timbre", "color" }) setTo(param(id), q.nextFloat()); setTo(param("model"), (float) q.nextInt(kModels)); }
