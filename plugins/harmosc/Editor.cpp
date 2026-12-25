#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexho::kMost;

namespace {
constexpr float x0 = 70, yTop = 94, wideW = 326, h1 = 138, barW = wideW / kMost, base = yTop + h1 - 12, tall = h1 - 30, wireY = yTop + h1, wireH = 52, permY = wireY + wireH, permH = 376 - permY, mixX = 408, mixW = 192, mixH = 37, outY = 266, outH = 110;
constexpr int kPts = 256; const C kNow = rgb(0xff86c8), kOne = rgb(0xffb347), kTwo = rgb(0x62c8ff), kPerm = rgb(0xb9a2ff); const char* const kModes[] { "odd", "all", "octaves" };
using Curve = std::array<float, kPts>;
float cx(int h) { return x0 + ((float) h + .5f) * barW; }
float at(const Curve& c, double p) { p = (p - std::floor(p)) * kPts; const int i = juce::jmin(kPts - 1, (int) p); return c[(size_t) i] + (c[(size_t) ((i + 1) % kPts)] - c[(size_t) i]) * (float) (p - i); }
template <class F> juce::Path trace(F&& f, float x, float y, float w, float h, int n) { juce::Path p; for (int i = 0; i <= n; ++i) { const float u = (float) i / (float) n; const juce::Point<float> q { x + w * u, y + h / 2 - h / 2 * juce::jlimit(-1.f, 1.f, f(juce::jmin(u, .9999f))) }; if (i == 0) p.startNewSubPath(q); else p.lineTo(q); } return p; }
}

struct HarmOscEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		cex::inst::Panel::plate(g, "HARMOSC", "sixteen harmonics, two bumps", false); cex::panel::frame(g, 36, 414, 216, 280, "HARMONICS"); cex::panel::frame(g, 262, 414, 206, 280, S::fromUTF8("MIX \xc2\xb7 MOTION")); cex::panel::frame(g, 478, 414, 190, 280, "PITCH"); cex::panel::frame(g, 678, 414, 180, 280, S::fromUTF8("ENVELOPE \xc2\xb7 OUT"));
		text(g, "QUALITY", 44, 588, bahn(11.5f, true), rgb(0xe9e6da), 1); text(g, "SHUFFLE", 44, 626, bahn(11.5f, true), rgb(0xe9e6da), 1); text(g, "auto", 44, 661, bahn(11.5f), faint, 1); text(g, "COPIES", 296, 443, bahn(11.5f, true), rgb(0xe9e6da), 0); text(g, "VOICES", 512, 681, bahn(11.5f, true), rgb(0xe9e6da), 0); lcd(g, { 486, 430, 174, 26 });
	}
};
// la nota che suona
struct HarmOscEditor::Note : juce::Component
{
	S note; Note() { setInterceptsMouseClicks(false, false); }
	void refresh(const S& n) { if (n != note) { note = n; repaint(); } }
	void paint(G& g) override { text(g, note, (float) getWidth() / 2, 13.5f, bahn(12.5f, true), phosphor, 0); }
};

// ---------------------------------------------------------------- lo spettro con i due dossi, i fili di Shuffle, il secondo spettro, le quattro uscite
struct HarmOscEditor::Bench : juce::Component, juce::SettableTooltipClient
{
	enum Grip { none, one, two, form, wires, mix0 };
	HarmOscProcessor& p; HarmOscEditor& ed; HarmOscProcessor::View v; cexho::Settings s; bool sounding = false; Grip grip = none; std::unique_ptr<juce::ParameterAttachment> held; float flash = 0; int seen = -1;
	cexho::Levels lev {}; cexho::Order order {}; double b1 = .25, b2 = .6, sh = -.6; std::array<double, 4> mix {}; Curve main {}, perm {}; std::array<std::array<float, kMost>, kPts> wave {}; int waveOf = -1;
	Bench(HarmOscEditor& e) : p(e.ho), ed(e), s(p.settings()) { setTitle("Spectrum bench"); setTooltip("Drag 1 and 2 to move the bumps, below them up and down for Shape. Click on the wires: Shuffle. Drag the four levels on the right"); setOpaque(true); advance(); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	static Grip gripAt(juce::Point<float> q)
	{
		if (juce::Rectangle<float>(x0, yTop, wideW, h1).contains(q)) return q.y < yTop + 45 ? one : q.y < yTop + 74 ? two : form; if (juce::Rectangle<float>(x0, wireY, wideW, wireH).contains(q)) return wires;
		for (int i = 0; i < 4; ++i) if (juce::Rectangle<float>(mixX, yTop + 42.f * (float) i, mixW, mixH).contains(q)) return (Grip) (mix0 + i); return none;
	}
	static const char* idOf(Grip g) { static const char* const q[] { "", "b1", "b2", "shape", "", "main", "perm", "bit", "sub" }; return q[g]; }
	float span() const { return wideW * (float) cexho::countOf(s.mode) / kMost; }
	float xOf(double b) const { return x0 + barW / 2 + (float) b * span(); }
	float knobX(double b) const { return juce::jmin(x0 + wideW - 9, xOf(b)); }
	void mouseMove(const juce::MouseEvent& e) override { const auto k = gripAt(to(e)); setMouseCursor(k == none ? juce::MouseCursor::NormalCursor : k == wires ? juce::MouseCursor::PointingHandCursor : k == form ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::LeftRightResizeCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; s = p.settings(); grip = gripAt(to(e)); if (grip == none || grip == wires) return; held = std::make_unique<juce::ParameterAttachment>(ed.param(idOf(grip)), [](float) {}); held->beginGesture(); mouseDrag(e); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (held == nullptr) return; const auto q = to(e); float u; if (grip == form) u = (float) cexho::kShapeMin + (float) cexho::kShapeSpan * clip01((yTop + h1 - 6 - q.y) / (h1 - 86)); else if (grip >= mix0) u = clip01((q.x - mixX - mixW * .66f) / (mixW * .3f)); else u = q.x >= x0 + wideW - 9 ? 1.f : clip01((q.x - x0 - barW / 2) / span()); held->setValueAsPartOfGesture(u); advance();
	}
	void mouseUp(const juce::MouseEvent& e) override { if (held) held->endGesture(); held = nullptr; if (grip == wires && gripAt(to(e)) == wires) ed.shuffle(); grip = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const auto k = gripAt(to(e)); if (k == none || k == wires) return; auto& q = ed.param(idOf(k)); setTo(q, q.convertFrom0to1(q.getDefaultValue())); advance(); }
	void advance()
	{
		s = p.settings(); v = p.getView(); const auto& n = v.voice[(size_t) v.newest]; sounding = v.sounding && n.amp > .002; if (v.shuffles != seen) { flash = seen < 0 ? 0.f : 1.f; seen = v.shuffles; } else flash = juce::jmax(0.f, flash - .08f);
		b1 = sounding ? n.b1 : s.b1; b2 = sounding ? n.b2 : s.b2; sh = sounding ? n.shape : s.shape; mix = sounding ? std::array<double, 4> { n.main, n.perm, n.bit, n.sub } : std::array<double, 4> { s.main, s.perm, s.bit, s.sub }; order = sounding ? n.order : v.order;
		if (const int key = s.mode * 3 + s.quality; key != waveOf) { waveOf = key; for (int k = 0; k < kPts; ++k) { wave[(size_t) k] = {}; cexho::harmonics(s.mode, s.quality, (double) k / kPts, wave[(size_t) k].data()); } }
		lev = cexho::levels(s.mode, b1, b2, sh); const double g = cexho::volume(lev); for (size_t k = 0; k < kPts; ++k) { double a = 0, b = 0; for (size_t h = 0; h < (size_t) cexho::countOf(s.mode); ++h) { a += wave[k][h] * lev[h]; b += wave[k][h] * lev[order[h]]; } main[k] = (float) (a * g); perm[k] = (float) (b * g); }
		repaint();
	}
	// un dosso, o la buca che gli corrisponde quando Shape va a destra
	void bump(G& g, double c, double w, float top, C col) const
	{
		const bool hole = sh > 0; const auto y = [&](float u) { return hole ? base - tall * (1 - u) : base - tall * u; }; juce::Path q, d; q.startNewSubPath(x0, y(0)); q.lineTo(xOf(c - w), y(0)); q.lineTo(xOf(c), y(top)); q.lineTo(xOf(c + w), y(0)); q.lineTo(juce::jmax(x0 + wideW, xOf(c + w)), y(0));
		const float dash[] { 4, 3 }; juce::PathStrokeType(1.6f).createDashedStroke(d, q, dash, 2); g.setColour(col); g.fillPath(d);
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const auto& n = v.voice[(size_t) v.newest]; const int note = sounding ? n.note : 48, count = cexho::countOf(s.mode); int heard = 0; for (const auto& w : v.voice) heard += w.amp > .01;
		text(g, "spectrum bench", 70, 81, bahn(14, true), phosphor, 1); text(g, S(sh < -.13 ? "two bumps" : sh > .13 ? "two holes" : "in between") + ", " + kModes[s.mode], 182, 81, bahn(11.5f), dimGreen, 1); text(g, noteName(note) + "   " + S(440 * std::exp2((note + s.transp + s.fine / 100 - 69) / 12), 1) + " Hz   " + S(heard) + (heard == 1 ? " note" : " notes"), 600, 81, bahn(11.5f), phosphor, -1);
		g.setColour(strongGrid); g.drawRect(x0, yTop, wideW, h1, 1.f); g.drawRect(x0, permY, wideW, permH, 1.f); g.drawRect(mixX, outY, mixW, outH, 1.f);
		// main: le barre e i due dossi sopra
		for (int h = 0; h < count; ++h) { const float a = (float) lev[(size_t) h] * tall; g.setColour(phosphor.withAlpha(.85f)); g.fillRect(cx(h) - barW * .36f, base - juce::jmax(1.f, a), barW * .72f, juce::jmax(1.f, a)); text(g, S(cexho::ratioOf(s.mode, h)), cx(h), base + 6.5f, bahn(s.mode == 2 && h > 7 ? 7.5f : 9.f), dimGreen, 0); }
		{ juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<float>(x0, yTop, wideW, h1).toNearestInt()); const double w = cexho::widthOf(sh); bump(g, b1, w / 2, 1, kOne); bump(g, b2, w, .5f, kTwo); }
		const auto grab = [&](double b, float y, C c, const char* l) { g.setColour(glass); circ(g, knobX(b), y, 8); g.setColour(c); g.drawEllipse(knobX(b) - 8, y - 8, 16, 16, 2.5f); text(g, l, knobX(b), y + .5f, bahn(10, true), c, 0); }; grab(s.b1, yTop + 32, kOne, "1"); grab(s.b2, yTop + 58, kTwo, "2");
		text(g, "main", x0 + wideW - 6, yTop + 9, bahn(10, true), marker, -1); text(g, S::fromUTF8("1 \xc2\xb7 2 \xe2\x80\xba  shape ^"), x0 + 6, yTop + 10, bahn(10.5f, true), marker, 1);
		// i fili: ogni armonica di Perm prende il livello di un'altra
		for (int h = 0; h < count; ++h) { const float l = (float) lev[order[(size_t) h]], a = cx(order[(size_t) h]), b = cx(h); juce::Path q; q.startNewSubPath(a, wireY + 2); q.cubicTo(a, wireY + wireH / 2, b, wireY + wireH / 2, b, permY - 2); g.setColour(kPerm.interpolatedWith(kNow, flash).withAlpha(.2f + .8f * juce::jmin(1.f, l))); g.strokePath(q, juce::PathStrokeType(1 + 2 * l)); }
		g.setColour(glass.withAlpha(.88f)); g.fillRect(x0 + wideW / 2 - 42, wireY + wireH / 2 - 7, 84.f, 14.f); text(g, "click: shuffle", x0 + wideW / 2, wireY + wireH / 2, bahn(10.5f, true), kPerm, 0);
		g.setColour(kPerm); for (int h = 0; h < count; ++h) { const float a = juce::jmax(1.f, (float) lev[order[(size_t) h]] * (permH - 16)); g.fillRect(cx(h) - barW * .36f, 373 - a, barW * .72f, a); } text(g, "perm", x0 + wideW - 6, permY + 9, bahn(10, true), kPerm, -1);
		// le quattro uscite e i loro livelli
		static const char* const name[] { "main", "perm", "1-bit", "sub" }; const C col[] { marker, kPerm, kNow, kOne }; const double knob[] { s.main, s.perm, s.bit, s.sub };
		for (int i = 0; i < 4; ++i) {
			const float y = yTop + 42.f * (float) i, a = mixX + mixW * .66f, b = mixW * .3f; const auto k = (size_t) i; g.setColour(strongGrid); g.drawRect(mixX, y, mixW, mixH, 1.f); g.setColour(col[i].withAlpha(.3f + .7f * (float) mix[k]));
			g.strokePath(trace([&](float u) { return i == 0 ? at(main, u) * 1.2f : i == 1 ? at(perm, u) * 1.2f : i == 2 ? (at(main, u) > 0 ? .8f : -.8f) : u < .5f ? -.8f : .8f; }, mixX + 4, y + 3, mixW * .42f, mixH - 6, 160), juce::PathStrokeType(1.5f)); text(g, name[i], mixX + mixW * .55f, y + mixH / 2, bahn(10.5f, true), col[i], 0);
			g.setColour(strongGrid); g.fillRect(a, y + mixH / 2 - 1, b, 2.f); g.setColour(col[i]); g.fillRect(a, y + mixH / 2 - 1, b * (float) knob[i], 2.f); g.setColour(marker); circ(g, a + b * (float) knob[i], y + mixH / 2, 5); if (std::abs(mix[k] - knob[i]) > .01) { g.setColour(kNow); circ(g, a + b * (float) mix[k], y + mixH / 2, 3.5f); }
		}
		// la somma, due cicli: il secondo ha la sub dall'altra parte
		g.setColour(fineGrid); g.fillRect(mixX, outY + outH / 2 + 6, mixW, 1.f); g.setColour(marker); g.strokePath(trace([&](float u) { const float w = u * 2, y = at(main, w); return .62f * ((float) mix[0] * y + (float) mix[1] * at(perm, w) + (float) mix[2] * (y > 0 ? .5f : -.5f) + (float) mix[3] * (w < 1 ? -.5f : .5f)); }, mixX + 3, outY + 14, mixW - 6, outH - 16, 320), juce::PathStrokeType(2)); text(g, "out, two cycles", mixX + 6, outY + 9, bahn(10, true), marker, 1);
	}
};

// ---------------------------------------------------------------- montaggio
HarmOscEditor::HarmOscEditor(HarmOscProcessor& p) : Panel(p, { { "Bump 1", "b1" }, { "Bump 2", "b2" }, { "Shape", "shape" }, { "Main", "main" }, { "Perm", "perm" }, { "1-bit", "bit" }, { "Sub", "sub" }, { "Width", "width" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to spectrum"), ho(p)
{
	face = std::make_unique<Plate>(); screen = std::make_unique<Bench>(*this); assemble(*face, *screen, false, { 685, 429 }, 21.2f, 20);
	row("harm", { "Odd", "All", "Oct" }, 44, 430, 48, 46, 26, 12); push("Scatter", 190, 430, 54, 26, [this] { scatter(); }); int i = 0; for (const char* q : { "b1", "b2", "shape" }) dial(q, 78 + 66.f * (float) i++, 494);
	row("quality", { "Hi", "Mid", "Lo" }, 108, 576, 45, 43, 24, 12); push("Shuffle", 108, 612, 133, 28, [this] { shuffle(); }); row("auto", { "Off", "Note", "1/1", "1/2", "1/4", "1/8", "1/16" }, 70, 650, 25.6f, 22, 22, 9.8f);
	row("copies", { "1", "2" }, 326, 430, 36, 34, 26, 12); push("Sync", 412, 430, 46, 26, [this] { setTo(param("sync"), choice("sync") ? 0.f : 1.f); }, [this] { return choice("sync") != 0; }); i = 0; for (const char* q : { "main", "perm", "bit", "sub" }) dial(q, 290 + 50.f * (float) i++, 496, 15, 46); i = 0; for (const char* q : { "orbit", "walk", "speed", "width" }) dial(q, 290 + 50.f * (float) i++, 602, 15, 46); dial("div", 390, 602, 15, 46);
	i = 0; for (const char* q : { "transp", "fine", "octave" }) dial(q, 512 + 61.f * (float) i++, 494, 17, 55); i = 0; for (const char* q : { "glide", "bend", "detune" }) dial(q, 512 + 61.f * (float) i++, 600, 17, 55); row("voices", { "1", "2", "4", "8" }, 542, 671, 29, 27, 20, 11.5f);
	i = 0; for (const char* q : { "attack", "decay", "sustain", "release", "velo", "level" }) { dial(q, 708 + 60.f * (float) (i % 3), i < 3 ? 494 : 600, 17, 54); ++i; }
	readout = std::make_unique<Note>(); put(*readout, 486, 430, 174, 26); finish();
}
HarmOscEditor::~HarmOscEditor() = default;
void HarmOscEditor::advance(bool visible) { const auto v = ho.getView(); const auto& n = v.voice[(size_t) v.newest]; const bool on = v.sounding && n.amp > .002; readout->refresh(on ? noteName(n.note) + "   " + S(n.hz, 1) + " Hz" : S("no note")); if (visible) screen->advance(); }
bool HarmOscEditor::acts(const S& id) const { return id == "detune" ? choice("copies") == 1 : id == "speed" || id == "div" ? param("orbit").getValue() > 0 || param("walk").getValue() > 0 : true; }
bool HarmOscEditor::onPage(const S& id) const { return id == "speed" ? choice("sync") == 0 : id == "div" ? choice("sync") != 0 : true; }
S HarmOscEditor::label(const S& id) const { return id == "div" ? S("Lap") : S(); }
void HarmOscEditor::shuffle() { auto& q = param("seed"); const int old = juce::roundToInt(q.convertFrom0to1(q.getValue())); setTo(q, (float) ((old + 1 + juce::Random::getSystemRandom().nextInt(cexho::kSeeds - 1)) % cexho::kSeeds)); }
void HarmOscEditor::scatter() { auto& q = juce::Random::getSystemRandom(); setTo(param("b1"), q.nextFloat()); setTo(param("b2"), q.nextFloat()); setTo(param("shape"), q.nextFloat() < .7f ? -.85f + q.nextFloat() * .6f : .1f + q.nextFloat() * .7f); setTo(param("harm"), (float) q.nextInt(3)); shuffle(); }
