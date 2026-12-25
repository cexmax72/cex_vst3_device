#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexto::kLanes;

namespace {
constexpr float x0 = 70, yTop = 94, wideW = 440, tall = 172, smX = 524, smW = 76, lowY = 288, lowH = 88, barW = 215, outX = 295, outW = 305; constexpr int kPoints = 256, kHarm = 40, kThumbs = 7; const C kNow = rgb(0xff86c8), kPlay = rgb(0xeafff2), kAmber = rgb(0xffb347); const C kLane[] { rgb(0x7dffb0), rgb(0x62c8ff), rgb(0xffb347), rgb(0xff86c8) };
const char* const kOutName[] { "Off", "Chord", "Phase" }; struct Preset { const char* name; float shape, slope, smooth; }; constexpr Preset kPreset[] { { "Saw", .5f, 0, .5f }, { "Tri", .5f, .5f, .5f }, { "Pulse", 1, .5f, .5f }, { "Fold", .5f, .5f, .85f } };
S deg(int v) { return S(v) + S::fromUTF8("\xc2\xb0"); }
S ratioText(double r) { for (int d = 1; d < 111; ++d) { const double n = std::round(r * d); if (std::abs(n / d - r) < 1e-9) return S((int) n) + (d > 1 ? "/" + S(d) : S()); } return S(r, 2); }
// un ciclo, fatto con lo stesso motore: rampa, curva, filtro o pieghe
struct Cycle
{
	std::array<float, kPoints + 1> y {}; std::array<float, kHarm> bar {}; double key[4] { -1, -1, -1, -1 };
	float at(double p) const { p -= std::floor(p); const double q = p * kPoints; const int i = juce::jlimit(0, kPoints - 1, (int) q); return y[(size_t) i] + (y[(size_t) i + 1] - y[(size_t) i]) * (float) (q - i); }
	bool make(cexto::Model& m, std::vector<float>& tmp, double shape, double slope, double smooth, double hz, bool harmonics = false)
	{
		const double k[] { shape, slope, smooth, juce::jlimit(20.0, 6000.0, hz) }; bool same = true; for (int i = 0; i < 4; ++i) { same = same && std::abs(key[i] - k[i]) < 1e-6; key[i] = k[i]; } if (same) return false;
		cexto::Controls c; c.freq = k[3] / cexto::kRate; c.shape = shape; c.slope = slope; c.smooth = smooth; const int before = smooth < .5 ? 10 : 3, need = (int) ((before + 1) / c.freq) + 4; tmp.resize((size_t) (need + cexto::kBlock)); float x[cexto::kOuts][cexto::kBlock]; m.prepare(); for (int i = 0; i < need; i += cexto::kBlock) { m.render(c, x); std::copy_n(x[0], cexto::kBlock, tmp.begin() + i); }
		const double early = 3.5 * (.01 - c.freq);      // nel primo blocco la frequenza parte da .01 e scivola a quella chiesta
		for (int i = 0; i <= kPoints; ++i) { const double q = (before + (double) i / kPoints - early) / c.freq; const auto j = (size_t) q; y[(size_t) i] = tmp[j] + (tmp[j + 1] - tmp[j]) * (float) (q - (double) j); }
		if (harmonics) for (int n = 1; n <= kHarm; ++n) { double a = 0, b = 0; for (int i = 0; i < kPoints; ++i) { const double w = 6.283185307179586 * ((n * i) % kPoints) / kPoints; a += y[(size_t) i] * std::cos(w); b += y[(size_t) i] * std::sin(w); } bar[(size_t) n - 1] = n * k[3] > 22000 ? 0 : clip01((float) (1 + std::log10(std::hypot(a, b) * 2 / kPoints + 1e-9) / 2.8)); } return true;
	}
	juce::Path path(juce::Rectangle<float> r, double turns = 1, double ratio = 1, double turn = 0, int n = kPoints) const { juce::Path p; for (int i = 0; i <= n; ++i) { const double u = (double) i / n; const float v = turns == 1 && turn == 0 && ratio == 1 ? y[(size_t) juce::jmin(kPoints, i * kPoints / n)] : at(u * turns * ratio + turn); const juce::Point<float> q { r.getX() + r.getWidth() * (float) u, r.getCentreY() - r.getHeight() * .44f * v }; if (i == 0) p.startNewSubPath(q); else p.lineTo(q); } return p; }
};
}

struct TideOscEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "TIDEOSC", "one wave between two slopes", false); cex::panel::frame(g, 36, 414, 240, 280, "WAVE"); cex::panel::frame(g, 286, 414, 276, 280, S::fromUTF8("OUTPUT \xc2\xb7 PITCH")); cex::panel::frame(g, 572, 414, 286, 280, S::fromUTF8("ENVELOPE \xc2\xb7 OUT")); lcd(g, { 448, 430, 106, 26 }); text(g, "VOICES", 785, 580, bahn(11.5f, true), rgb(0xe9e6da), 0); }
};
// una scritta che cambia
struct TideOscEditor::Note : juce::Component
{
	std::function<S()> get; S now; float px; bool bright; Note(std::function<S()> f, float p, bool b) : get(std::move(f)), now(get()), px(p), bright(b) { setInterceptsMouseClicks(false, false); }
	void refresh() { if (const S s = get(); s != now) { now = s; repaint(); } }
	void paint(G& g) override { text(g, now, (float) getWidth() / 2, (float) getHeight() / 2, bahn(px, bright), bright ? phosphor : faint, 0); }
};

// ---------------------------------------------------------------- un ciclo in grande, Smooth a lato, armoniche e copie
struct TideOscEditor::Slopes : juce::Component, juce::SettableTooltipClient
{
	enum Grip { none, wave, smooth, shift };
	TideOscProcessor& p; TideOscEditor& ed; TideOscProcessor::View v; cexto::Settings s; cexto::Model model; std::vector<float> tmp; Cycle sound, shaped; std::array<Cycle, kThumbs> thumb; std::array<juce::Path, kThumbs> small; juce::Path big, amber; bool sounding = false; Grip grip = none; std::unique_ptr<juce::ParameterAttachment> held[2]; juce::Point<float> offset;
	Slopes(TideOscEditor& e) : p(e.tide), ed(e), s(p.settings()) { setTitle("Slope scope"); setTooltip("Drag on the wave: Slope from left to right, Shape upwards. Beside it, Smooth. Below, Shift"); setOpaque(true); advance(); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	static juce::Rectangle<float> outKey(int i) { return { outX + 6 + 42.f * (float) i, lowY + 5, 39, 16 }; } static int keyAt(juce::Point<float> q) { for (int i = 0; i < 3; ++i) if (outKey(i).contains(q)) return i; return -1; }
	static Grip gripAt(juce::Point<float> q) { return juce::Rectangle<float>(x0, yTop, wideW, tall).contains(q) ? wave : juce::Rectangle<float>(smX, yTop, smW, tall).contains(q) ? smooth : juce::Rectangle<float>(outX, lowY + 24, outW, lowH - 24).contains(q) ? shift : none; }
	static float dotX(double u) { return x0 + 12 + (float) u * (wideW - 24); } static float dotY(double u) { return yTop + tall - 14 - (float) u * (tall - 28); } static float smY(double u) { return yTop + 12 + (float) (1 - u) * (tall - 24); }
	void mouseMove(const juce::MouseEvent& e) override { const auto q = to(e); const auto k = gripAt(q); setMouseCursor(keyAt(q) >= 0 ? juce::MouseCursor::PointingHandCursor : k == wave ? juce::MouseCursor::CrosshairCursor : k == smooth ? juce::MouseCursor::UpDownResizeCursor : k == shift && s.out != cexto::single ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
	void take(int i, const char* id) { held[i] = std::make_unique<juce::ParameterAttachment>(ed.param(id), [](float) {}); held[i]->beginGesture(); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; const auto q = to(e); s = p.settings(); if (const int k = keyAt(q); k >= 0) { setTo(ed.param("out"), (float) k); refresh(); return; } grip = gripAt(q); offset = {};
		if (grip == wave) { take(0, "slope"); take(1, "shape"); offset = juce::Point<float>(dotX(s.slope), dotY(s.shape)) - q; if (offset.getDistanceFromOrigin() > 12) { offset = {}; mouseDrag(e); } } else if (grip == smooth) { take(0, "smooth"); offset = { 0, smY(s.smooth) - q.y }; if (std::abs(offset.y) > 12) { offset = {}; mouseDrag(e); } } else if (grip == shift && s.out != cexto::single) { take(0, "shift"); mouseDrag(e); } else grip = none;
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (held[0] == nullptr) return; const auto q = to(e) + offset; if (grip == wave) { held[0]->setValueAsPartOfGesture(clip01((q.x - x0 - 12) / (wideW - 24))); held[1]->setValueAsPartOfGesture(clip01((yTop + tall - 14 - q.y) / (tall - 28))); } else if (grip == smooth) held[0]->setValueAsPartOfGesture(clip01(1 - (q.y - yTop - 12) / (tall - 24))); else held[0]->setValueAsPartOfGesture(std::round(clip01((q.x - outX - 6) / (outW - 52)) * 20 - 10)); refresh();
	}
	void mouseUp(const juce::MouseEvent&) override { for (auto& h : held) { if (h) h->endGesture(); h = nullptr; } grip = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const auto reset = [this](const char* id) { auto& q = ed.param(id); setTo(q, q.convertFrom0to1(q.getDefaultValue())); }; const auto k = gripAt(to(e)); if (k == wave) { reset("slope"); reset("shape"); } else if (k == smooth) reset("smooth"); else if (k == shift) reset("shift"); refresh(); }
	void refresh() { advance(); }
	void advance()
	{
		s = p.settings(); v = p.getView(); const auto& n = v.voice[(size_t) v.newest]; sounding = v.sounding && n.amp > .002; const double hz = sounding ? n.hz : 130.8128 * std::exp2((s.transp + s.fine / 100) / 12); const juce::Rectangle<float> r { x0, yTop, wideW, tall };
		if (sound.make(model, tmp, sounding ? n.shape : s.shape, sounding ? n.slope : s.slope, sounding ? n.smooth : s.smooth, hz, true)) big = sound.path(r); if (shaped.make(model, tmp, s.shape, s.slope, .5, 130.8128)) amber = shaped.path(r);
		for (int i = 0; i < kThumbs; ++i) if (thumb[(size_t) i].make(model, tmp, s.shape, s.slope, 1 - i / 6.0, 130.8128)) small[(size_t) i] = thumb[(size_t) i].path({ smX + 24, yTop + 4 + (float) i * (tall - 8) / kThumbs, smW - 30, (tall - 8) / kThumbs - 3 }, 1, 1, 0, 64); repaint();
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const auto& n = v.voice[(size_t) v.newest]; const int note = sounding ? n.note : 48; int count = 0; for (const auto& w : v.voice) count += w.amp > .01; const float dash[] { 2, 4 };
		text(g, "slope scope", 70, 81, bahn(14, true), phosphor, 1); text(g, noteName(note) + "   " + S(440 * std::exp2((note + s.transp + s.fine / 100 - 69) / 12), 1) + " Hz   " + S(count) + (count == 1 ? " note" : " notes"), 600, 81, bahn(11.5f), phosphor, -1);
		// l'onda: triangolo, curva, suono
		g.setColour(fineGrid); for (int i = 1; i < 8; ++i) g.fillRect(x0 + (float) i * wideW / 8, yTop, 1.0f, tall); g.fillRect(x0, yTop + tall / 2, wideW, 1.0f); g.setColour(strongGrid); g.drawRect(x0, yTop, wideW, tall, 1.0f); g.drawRect(smX, yTop, smW, tall, 1.0f); g.drawRect(x0, lowY, barW, lowH, 1.0f); g.drawRect(outX, lowY, outW, lowH, 1.0f);
		{ const float a = yTop + tall * .94f, b = yTop + tall * .06f; juce::Path t; t.startNewSubPath(x0, a); t.lineTo(x0 + (float) s.slope * wideW, b); t.lineTo(x0 + wideW, a); g.setColour(phosphor.withAlpha(.35f)); g.strokePath(t, juce::PathStrokeType(1.2f)); } g.setColour(kAmber.withAlpha(.6f)); g.strokePath(amber, juce::PathStrokeType(1.3f)); g.setColour(kPlay.withAlpha(sounding ? 1.f : .75f)); g.strokePath(big, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved));
		text(g, "triangle", x0 + 8, yTop + 12, bahn(10), dimGreen, 1); text(g, "shaped", x0 + 58, yTop + 12, bahn(10), kAmber, 1); text(g, "sound", x0 + 102, yTop + 12, bahn(10, true), kPlay, 1);
		const float x = dotX(s.slope), y = dotY(s.shape); g.setColour(phosphor.withAlpha(.4f)); g.drawDashedLine({ x, yTop, x, yTop + tall }, dash, 2); g.drawDashedLine({ x0, y, x0 + wideW, y }, dash, 2); node(g, x, y); if (sounding) { g.setColour(kNow); circ(g, dotX(n.slope), dotY(n.shape), 4); } text(g, S::fromUTF8("slope \xe2\x80\xba \xc2\xb7 shape ^"), x + (s.slope > .6 ? -15.f : 15.f), y + (s.shape > .65 ? 14.f : -13.f), bahn(10.5f, true), kPlay, s.slope > .6 ? -1 : 1);
		// Smooth, dal filtro alle pieghe
		for (int i = 0; i < kThumbs; ++i) { const bool near = std::abs(1 - i / 6.0 - s.smooth) < .09; g.setColour(near ? kPlay : dimGreen); g.strokePath(small[(size_t) i], juce::PathStrokeType(near ? 1.7f : 1)); } g.setColour(strongGrid); g.fillRect(smX + 12, yTop + 12, 2.0f, tall - 24); node(g, smX + 13, smY(s.smooth)); if (sounding) { g.setColour(kNow); circ(g, smX + 13, smY(n.smooth), 4); } text(g, s.smooth < .495 ? "smooth: filter" : s.smooth > .505 ? "smooth: fold" : "smooth: off", smX + smW / 2, yTop + tall + 10, bahn(10), dimGreen, 0);
		// armoniche
		g.setColour(phosphor.withAlpha(sounding ? .8f : .55f)); const float w = (barW - 12) / kHarm; for (int i = 0; i < kHarm; ++i) { const float h = sound.bar[(size_t) i] * 70; g.fillRect(x0 + 6 + (float) i * w, lowY + lowH - 4 - h, w - 1.5f, h); } text(g, "40 harmonics", x0 + 6, lowY + 9, bahn(10, true), kPlay, 1);
		// quello che l'uscita fa dell'onda
		for (int i = 0; i < 3; ++i) { const auto k = outKey(i); const bool on = s.out == i; g.setColour(on ? phosphor : phosphor.withAlpha(.06f)); g.fillRoundedRectangle(k, 3); if (! on) { g.setColour(strongGrid); g.drawRoundedRectangle(k, 3, 1); } text(g, kOutName[i], k.getCentreX(), k.getCentreY() + .5f, bahn(10, true), on ? glass : phosphor, 0); }
		const int set = sounding ? n.set : juce::roundToInt(s.shift) + 10; const double sh = sounding ? n.shift : s.shift, ct = sounding ? n.detune : s.detune; text(g, s.out == cexto::single ? "one wave" : s.out == cexto::chord ? S(cexto::kSet[set].name) : S::fromUTF8("4 copies, ") + deg(std::abs(juce::roundToInt(sh * 6))) + " apart", outX + outW - 7, lowY + 13, bahn(10.5f, true), kPlay, -1);
		const int lanes = s.out == cexto::single ? 1 : kLanes; const float lh = 56.f / (float) lanes; for (int j = 0; j < lanes; ++j) { const double ratio = s.out == cexto::chord ? cexto::kSet[set].ratio[j] * std::exp2(cexto::kSpread[j] * ct / 1200) : 1, turn = s.out == cexto::phase ? cexto::turnOf(sh, j) : 0; const juce::Rectangle<float> r { outX + 6, lowY + 26 + (float) j * lh, outW - 52, lh }; g.setColour(kLane[j]); g.strokePath(sound.path(r, 2, ratio, turn, 254), juce::PathStrokeType(1.3f)); text(g, s.out == cexto::chord ? ratioText(cexto::kSet[set].ratio[j]) : s.out == cexto::phase ? deg(juce::roundToInt(-turn * 360)) : S("1"), outX + outW - 7, r.getCentreY(), bahn(10, true), kLane[j], -1); }
	}
};

// ---------------------------------------------------------------- montaggio
TideOscEditor::TideOscEditor(TideOscProcessor& p) : Panel(p, { { "Shape", "shape" }, { "Slope", "slope" }, { "Smooth", "smooth" }, { "Shift", "shift" }, { "Detune", "detune" }, { "Width", "width" }, { "Attack", "attack" }, { "Decay", "decay" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to scope"), tide(p)
{
	face = std::make_unique<Plate>(); slopes = std::make_unique<Slopes>(*this); assemble(*face, *slopes, false, { 593, 430 });
	const auto say = [this](std::function<S()> s, float x, float y, float w, float px, bool bright = false) { auto* n = notes.add(new Note(std::move(s), px, bright)); put(*n, x, y, w, 16); };
	for (int i = 0; i < 4; ++i) push(kPreset[i].name, 44 + 56.5f * (float) i, 430, 54.5f, 26, [this, i] { preset(i); }, [this, i] { return isPreset(i); });
	dial("shape", 98, 496, 22, 74); dial("slope", 214, 496, 22, 74); dial("smooth", 98, 624, 17, 74); say([this] { const float v = raw("shape"); return S(v < .15f ? "flat middle" : v < .42f ? "steep ends" : v < .6f ? "straight" : v < .88f ? "round" : "double"); }, 40, 570, 116, 12); say([this] { const int v = juce::roundToInt(raw("slope") * 100); return v < 2 ? S("falls") : v > 98 ? S("rises") : S(v) + " up, " + S(100 - v) + " down"; }, 156, 570, 116, 12);
	say([this] { const float v = raw("smooth"); return S(std::abs(v - .5f) < .005f ? "untouched" : v < .5f ? "low-pass" : "folding"); }, 150, 608, 82, 12); push("Scatter", 150, 632, 82, 26, [this] { scatter(); });
	row("out", { "Off", "Chord", "Phase" }, 294, 430, 50, 48, 26, 12.5f); say([this] { const int o = choice("out"); return o == 0 ? S("one wave") : o == 1 ? S(cexto::kSet[choice("shift") + 10].name) : S("4 copies"); }, 449, 435, 104, 11.5f, true);
	int i = 0; for (const char* q : { "shift", "detune", "width", "octave" }) dial(q, 321 + 68.f * (float) i++, 494); i = 0; for (const char* q : { "transp", "fine", "glide", "bend" }) dial(q, 321 + 68.f * (float) i++, 600);
	i = 0; for (const char* q : { "attack", "decay", "sustain", "release" }) dial(q, 610 + 70.f * (float) i++, 494); i = 0; for (const char* q : { "velo", "level" }) dial(q, 610 + 70.f * (float) i++, 600); row("voices", { "1", "2", "4", "8" }, 726, 592, 30, 28, 26, 11.5f); finish();
}
TideOscEditor::~TideOscEditor() = default;
void TideOscEditor::advance(bool visible) { for (auto* n : notes) n->refresh(); if (visible) slopes->advance(); }
bool TideOscEditor::acts(const S& id) const { const int o = choice("out"); if (id == "shift" || id == "width") return o != 0; return id != "detune" || o == 1; }
S TideOscEditor::shown(const S& id) const { return id == "shift" && choice("out") == 2 ? deg(choice("shift") * 6) : S(); }
bool TideOscEditor::isPreset(int i) const { const auto& q = kPreset[i]; return std::abs(raw("shape") - q.shape) + std::abs(raw("slope") - q.slope) + std::abs(raw("smooth") - q.smooth) < .01f; }
void TideOscEditor::preset(int i) { const auto& q = kPreset[i]; setTo(param("shape"), q.shape); setTo(param("slope"), q.slope); setTo(param("smooth"), q.smooth); }
void TideOscEditor::scatter() { auto& q = juce::Random::getSystemRandom(); setTo(param("shape"), q.nextFloat()); setTo(param("slope"), q.nextFloat()); setTo(param("smooth"), .2f + .75f * q.nextFloat()); setTo(param("shift"), (float) (q.nextInt(21) - 10)); }
