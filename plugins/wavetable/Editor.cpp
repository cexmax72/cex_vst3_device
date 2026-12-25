#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexwt::kCopies;

namespace {
constexpr float x0 = 70, yTop = 94, wideW = 326, tall = 190, lowY = 294, lowH = 82, mapX = 408, mapW = 192, mapH = 170, cellW = mapW / 8, cellH = mapH / 8, xyY = 274, xyH = 102, waveW = 212, waveH = 24;
constexpr int kPts = 64, kRows = 30, kCols = 54, kHarm = 24; const C kNow = rgb(0xff86c8), kAmber = rgb(0xffb347), kPath = rgb(0xb9a2ff); const C kCopy[] { rgb(0x7dffb0), rgb(0x62c8ff) }; const char* const kPathName[] { "circle", "line", "square", "eight", "walk" };
using Curve = std::array<float, kPts + 1>;
// un ciclo dell'onda in un punto della mappa, con lo stesso filtro e le stesse pieghe del motore
Curve cycle(int bank, cexwt::Point p, double smooth, double hz)
{
	const double x = juce::jlimit(0.0, 1.0, p.x) * 6.9999, y = juce::jlimit(0.0, 1.0, p.y) * 6.9999; const int i = (int) x, j = (int) y; const double f = x - i, g = y - j; const int16_t *a = cexwt::wave(bank, i, j), *b = cexwt::wave(bank, i + 1, j), *c = cexwt::wave(bank, i, j + 1), *d = cexwt::wave(bank, i + 1, j + 1); constexpr int n = 128; std::array<double, n> w;
	for (int k = 0; k < n; ++k) { const auto q = (size_t) (k * 2); double v = ((a[q] + (b[q] - a[q]) * f) * (1 - g) + (c[q] + (d[q] - c[q]) * f) * g) / 32768; if (smooth > 0) v += (cexwt::foldOf(v) - v) * smooth * smooth; w[(size_t) k] = v; }
	if (smooth < 0) { const double cut = cexwt::cutOf(69 + 12 * std::log2(hz / 440), smooth, hz * n); double p0 = 0, p1 = 0; const int turns = juce::jlimit(2, 40, (int) (6 / (cut * n)) + 2); for (int t = 0; t < turns; ++t) for (auto& v : w) { p0 += cut * (v - p0); p1 += cut * (p0 - p1); if (t == turns - 1) v = p1; } }
	Curve o; for (int k = 0; k <= kPts; ++k) o[(size_t) k] = (float) w[(size_t) (k * 2 % n)]; return o;
}
const std::array<std::array<float, kPts>, kHarm * 2>& waves() { static const auto t = [] { std::array<std::array<float, kPts>, kHarm * 2> r; for (int h = 0; h < kHarm; ++h) for (int k = 0; k < kPts; ++k) { const double a = 6.283185307179586 * ((h + 1) * k % kPts) / kPts; r[(size_t) h * 2][(size_t) k] = (float) std::cos(a); r[(size_t) h * 2 + 1][(size_t) k] = (float) std::sin(a); } return r; }(); return t; }
juce::Path trace(const Curve& c, float x, float y, float w, float h) { juce::Path p; for (int k = 0; k <= kPts; ++k) { const juce::Point<float> q { x + w * (float) k / kPts, y - h * c[(size_t) k] }; if (k == 0) p.startNewSubPath(q); else p.lineTo(q); } return p; }
}

struct WavetableEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		cex::inst::Panel::plate(g, "WAVETABLE", "a walk over 64 waves", false); cex::panel::frame(g, 36, 414, 216, 280, "WAVE"); cex::panel::frame(g, 262, 414, 206, 280, S::fromUTF8("PATH \xc2\xb7 COPIES")); cex::panel::frame(g, 478, 414, 190, 280, "PITCH"); cex::panel::frame(g, 678, 414, 180, 280, S::fromUTF8("ENVELOPE \xc2\xb7 OUT"));
		text(g, "COPIES", 302, 681, bahn(11.5f, true), rgb(0xe9e6da), 0); text(g, "VOICES", 634, 580, bahn(11.5f, true), rgb(0xe9e6da), 0); lcd(g, { 486, 430, 174, 26 });
	}
};
// i cinque disegni sui tasti del percorso, il suo nome e la nota che suona
struct WavetableEditor::Icons : juce::Component
{
	WavetableEditor& ed; int now = -1; S note; Icons(WavetableEditor& e) : ed(e) { setInterceptsMouseClicks(false, false); }
	void refresh(const S& n) { const int p = ed.choice("path"); if (p != now) { now = p; repaint(0, 0, 206, 130); } if (n != note) { note = n; repaint(216, 0, 200, 40); } }
	void paint(G& g) override
	{
		g.setOrigin(-262, -422); static const cexwt::Point w[] { { -.9, -.3 }, { -.2, .8 }, { .1, -.7 }, { .9, .2 } };
		for (int i = 0; i < 5; ++i) { juce::Path p; for (int k = 0; k <= 48; ++k) { cexwt::Point q; if (i == 4) { const int n = juce::jmin(2, k / 16); q = cexwt::pathAt(4, (k - n * 16) / 16.0, { w[n], w[n + 1] }); } else q = cexwt::pathAt(i, juce::jmin(k / 48.0, .9999), {}); const juce::Point<float> z { 288 + 38.4f * (float) i + (float) q.x * 7, (i == now ? 444.f : 442.f) - (float) q.y * 7 }; if (k == 0) p.startNewSubPath(z); else p.lineTo(z); } g.setColour(i == now ? rgb(0x17181a) : ivory); g.strokePath(p, juce::PathStrokeType(1.8f)); }
		text(g, kPathName[juce::jlimit(0, 4, now)], 433, 541, bahn(12), faint, 0); text(g, note, 573, 443.5f, bahn(12.5f, true), phosphor, 0);
	}
};

// ---------------------------------------------------------------- un giro srotolato, le sue armoniche, la mappa, X e Y
struct WavetableEditor::Lap : juce::Component, juce::SettableTooltipClient
{
	enum Grip { none, pace, place, steps };
	WavetableProcessor& p; WavetableEditor& ed; WavetableProcessor::View v; cexwt::Settings s; std::array<Curve, kRows> row {}; std::array<std::array<float, kHarm>, kCols> spec {}; std::array<std::array<juce::Path, 1>, cexwt::kBanks> all; std::array<double, 12> key {}; bool sounding = false; Grip grip = none; std::unique_ptr<juce::ParameterAttachment> held[2]; juce::Point<float> offset, from; float first[2] {};
	Lap(WavetableEditor& e) : p(e.wt), ed(e), s(p.settings())
	{
		for (int b = 0; b < cexwt::kBanks; ++b) for (int j = 0; j < 8; ++j) for (int i = 0; i < 8; ++i) { const auto* w = cexwt::wave(b, i, j); auto& q = all[(size_t) b][0]; for (int k = 0; k <= 64; ++k) { const juce::Point<float> z { mapX + (float) i * cellW + 3 + (cellW - 6) * (float) k / 64, yTop + mapH - ((float) j + .5f) * cellH - (cellH - 6) * .42f * (float) w[k * 4] / 32768 }; if (k == 0) q.startNewSubPath(z); else q.lineTo(z); } }
		setTitle("Path unrolled"); setTooltip("Drag on the lap: Speed from left to right, Orbit upwards. Drag on the map: X and Y. Click on the curves: Snap"); setOpaque(true); advance();
	}
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	static Grip gripAt(juce::Point<float> q) { return juce::Rectangle<float>(x0, yTop, wideW, tall).contains(q) ? pace : juce::Rectangle<float>(mapX, yTop, mapW, mapH).contains(q) ? place : juce::Rectangle<float>(mapX, xyY, mapW, xyH).contains(q) ? steps : none; }
	static float mx(double u) { return mapX + cellW / 2 + (float) u * (mapW - cellW); } static float my(double u) { return yTop + mapH - cellH / 2 - (float) u * (mapH - cellH); }
	const char* speedId() const { return s.sync ? "div" : "speed"; }
	void mouseMove(const juce::MouseEvent& e) override { const auto k = gripAt(to(e)); setMouseCursor(k == pace || k == place ? juce::MouseCursor::CrosshairCursor : k == steps ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
	void take(int i, const char* id) { held[i] = std::make_unique<juce::ParameterAttachment>(ed.param(id), [](float) {}); held[i]->beginGesture(); first[i] = ed.param(id).getValue(); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; const auto q = to(e); s = p.settings(); grip = gripAt(q); offset = {}; from = q;
		if (grip == pace) { take(0, speedId()); take(1, "orbit"); } else if (grip == place) { take(0, "x"); take(1, "y"); offset = juce::Point<float>(mx(s.x), my(s.y)) - q; if (offset.getDistanceFromOrigin() > 12) { offset = {}; mouseDrag(e); } }
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (held[0] == nullptr) return; const auto q = to(e) + offset; if (grip == place) { held[0]->setValueAsPartOfGesture(clip01((q.x - mapX - cellW / 2) / (mapW - cellW))); held[1]->setValueAsPartOfGesture(clip01((yTop + mapH - cellH / 2 - q.y) / (mapH - cellH))); }
		else { auto& a = ed.param(speedId()); held[0]->setValueAsPartOfGesture(a.convertFrom0to1(clip01(first[0] + (q.x - from.x) / (wideW - 20)))); held[1]->setValueAsPartOfGesture(clip01(first[1] - (q.y - from.y) / (tall - 20))); } refresh();
	}
	void mouseUp(const juce::MouseEvent& e) override { for (auto& h : held) { if (h) h->endGesture(); h = nullptr; } if (grip == steps && gripAt(to(e)) == steps && ! e.mods.isPopupMenu() && e.getNumberOfClicks() < 2) { setTo(ed.param("snap"), s.snap ? 0.f : 1.f); refresh(); } grip = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const auto reset = [this](const char* id) { auto& q = ed.param(id); setTo(q, q.convertFrom0to1(q.getDefaultValue())); }; const auto k = gripAt(to(e)); if (k == pace) { reset(speedId()); reset("orbit"); } else if (k == place) { reset("x"); reset("y"); } refresh(); }
	void refresh() { advance(); }
	// il punto del giro con le manopole di adesso, senza modulazioni
	cexwt::Point spot(double q, double side = 0) const { const auto& n = v.voice[(size_t) v.newest]; const auto a = cexwt::pathAt(s.path, juce::jmin(q, .99999), n.walk); return { cexwt::placeOf(2 * s.x - 1 + s.orbit * a.x + side * s.offset, s.snap), cexwt::placeOf(2 * s.y - 1 + s.orbit * a.y, s.snap) }; }
	double side() const { return s.copies == 2 ? -1 : 0; }
	void advance()
	{
		s = p.settings(); v = p.getView(); const auto& n = v.voice[(size_t) v.newest]; sounding = v.sounding && n.amp > .002; const double hz = juce::jlimit(20.0, 6000.0, sounding ? n.hz : 130.8128), sm = std::round((sounding ? n.smooth : s.smooth) * 80) / 80; const bool w = s.path == cexwt::walk;
		const std::array<double, 12> k { (double) s.bank, s.x, s.y, s.orbit, (double) s.path, (double) s.snap, sm, sm < 0 ? hz : 0, w ? n.walk.from.x : 0, w ? n.walk.from.y : 0, w ? n.walk.to.x : 0, w ? n.walk.to.y : 0 };
		if (k != key || row[0][1] == row[0][33]) {
			key = k; for (int i = 0; i < kRows; ++i) row[(size_t) i] = cycle(s.bank, spot((double) i / kRows), sm, hz); const auto& t = waves();
			for (int i = 0; i < kCols; ++i) { const auto c = cycle(s.bank, spot((double) i / kCols), sm, hz); for (int h = 0; h < kHarm; ++h) { float a = 0, b = 0; const auto &q = t[(size_t) h * 2], &z = t[(size_t) h * 2 + 1]; for (size_t j = 0; j < kPts; ++j) { a += c[j] * q[j]; b += c[j] * z[j]; } spec[(size_t) i][(size_t) h] = clip01(1 + std::log10(std::hypot(a, b) * 2 / kPts + 1e-9f) / 2.2f); } }
		}
		repaint();
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const auto& n = v.voice[(size_t) v.newest]; const int note = sounding ? n.note : 48; int count = 0; for (const auto& w : v.voice) count += w.amp > .01; const double lap = sounding ? n.lap : v.lap, at = lap - std::floor(lap), len = 1 / juce::jmax(1e-6, sounding ? n.speed : v.speed);
		text(g, "path unrolled", 70, 81, bahn(14, true), phosphor, 1); text(g, "one lap, " + (len < 1 ? S(juce::roundToInt(len * 1000)) + " ms" : S(len, len < 10 ? 1 : 0) + " s"), 166, 81, bahn(11.5f), dimGreen, 1); text(g, noteName(note) + "   " + S(440 * std::exp2((note + s.transp + s.fine / 100 - 69) / 12), 1) + " Hz   " + S(count) + (count == 1 ? " note" : " notes"), 600, 81, bahn(11.5f), phosphor, -1);
		g.setColour(strongGrid); for (const auto& r : { juce::Rectangle<float>(x0, yTop, wideW, tall), { x0, lowY, wideW, lowH }, { mapX, yTop, mapW, mapH }, { mapX, xyY, mapW, xyH } }) g.drawRect(r, 1);
		// il giro: 30 onde in fila, dalla fine all'inizio; quella di adesso e' il suono vero, con le modulazioni
		const int here = juce::jlimit(0, kRows - 1, (int) (at * kRows)); const Curve live = sounding ? cycle(s.bank, n.place[0], n.smooth, juce::jlimit(20.0, 6000.0, n.hz)) : row[(size_t) here];
		for (int i = kRows - 1; i >= 0; --i) {
			const float d = (float) i / (kRows - 1), x = x0 + 12 + d * 88, y = yTop + tall - 34 - d * (tall - 70); const bool now = i == here; const auto q = trace(now ? live : row[(size_t) i], x, y, waveW, waveH); auto fill = q; fill.lineTo(x + waveW, y + 26); fill.lineTo(x, y + 26); fill.closeSubPath(); g.setColour(glass.withAlpha(.82f)); g.fillPath(fill);
			g.setColour(now ? marker : phosphor.withAlpha(.75f - .45f * d)); g.strokePath(q, juce::PathStrokeType(now ? 2.4f : 1.1f)); if (now) { g.setColour(kNow); circ(g, x + waveW + 8, y, 3.5f); }
		}
		text(g, "start", x0 + wideW - 88, yTop + tall - 30, bahn(10), dimGreen, 1); text(g, "end of the lap", x0 + wideW - 8, yTop + 16, bahn(10), dimGreen, -1); text(g, S::fromUTF8("speed \xe2\x80\xba \xc2\xb7 orbit ^"), x0 + 8, yTop + 12, bahn(10.5f, true), marker, 1);
		// le armoniche lungo il giro
		const float cw = (wideW - 6) / kCols, ch = (lowH - 6) / kHarm; for (int i = 0; i < kCols; ++i) for (int h = 0; h < kHarm; ++h) if (const float a = spec[(size_t) i][(size_t) h]; a > .12f) { g.setColour(a > .8f ? marker : phosphor.withAlpha(a > .55f ? 1.f : a * .8f)); g.fillRect(x0 + 3 + (float) i * cw, lowY + lowH - 3 - (float) (h + 1) * ch, cw - .6f, ch - .6f); }
		g.setColour(kNow); g.fillRect(x0 + 3 + (float) at * (wideW - 6), lowY, 1.5f, lowH); g.setColour(glass.withAlpha(.9f)); g.fillRect(x0 + 4, lowY + 4, 158.f, 13.f); text(g, "24 harmonics along the lap", x0 + 8, lowY + 11, bahn(10, true), marker, 1);
		// la mappa
		g.setColour(phosphor.withAlpha(.3f)); g.strokePath(all[(size_t) s.bank][0], juce::PathStrokeType(1)); { juce::Path q; for (int i = 0; i <= 96; ++i) { const auto z = spot(i / 96.0); const juce::Point<float> t { mx(z.x), my(z.y) }; if (i == 0) q.startNewSubPath(t); else q.lineTo(t); } g.setColour(kPath); g.strokePath(q, juce::PathStrokeType(1.8f)); }
		node(g, mx(s.x), my(s.y)); for (int i = s.copies - 1; i >= 0; --i) { const auto z = sounding ? n.place[(size_t) i] : spot(at, s.copies == 2 ? (i ? 1 : -1) : 0); g.setColour(glass); circ(g, mx(z.x), my(z.y), 6); g.setColour(kCopy[i].withAlpha(sounding ? 1.f : .6f)); circ(g, mx(z.x), my(z.y), 4.5f); }
		// X e Y lungo il giro
		const auto yOf = [](double u) { return xyY + 18 + (float) (1 - u) * (xyH - 26); }; g.setColour(fineGrid); for (int i = 0; i < 8; ++i) g.fillRect(mapX, yOf(i / 7.0), mapW, 1.f);
		for (int k = 1; k >= 0; --k) { juce::Path q; for (int i = 0; i <= 192; ++i) { const auto z = spot(i / 192.0); const juce::Point<float> t { mapX + 3 + (float) i / 192 * (mapW - 6), yOf(k ? z.y : z.x) }; if (i == 0) q.startNewSubPath(t); else q.lineTo(t); } g.setColour(k ? kAmber : phosphor); g.strokePath(q, juce::PathStrokeType(1.8f)); }
		g.setColour(kNow); g.fillRect(mapX + 3 + (float) at * (mapW - 6), xyY + 18, 1.5f, xyH - 18); text(g, "X", mapX + 7, xyY + 10, bahn(10.5f, true), phosphor, 1); text(g, "Y", mapX + 20, xyY + 10, bahn(10.5f, true), kAmber, 1); text(g, s.snap ? "snap: stops on a wave" : "click: snap", mapX + mapW - 6, xyY + 10, bahn(10), dimGreen, -1);
	}
};

// ---------------------------------------------------------------- montaggio
WavetableEditor::WavetableEditor(WavetableProcessor& p) : Panel(p, { { "X", "x" }, { "Y", "y" }, { "Smooth", "smooth" }, { "Orbit", "orbit" }, { "Speed", "speed", 1, false, "div" }, { "Offset", "offset" }, { "Square", "square" }, { "1-bit", "bit" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to path"), wt(p)
{
	face = std::make_unique<Plate>(); screen = std::make_unique<Lap>(*this); assemble(*face, *screen, false, { 685, 429 }, 21.2f, 20);
	row("bank", { "Harm", "PWM", "Map" }, 44, 430, 48, 46, 26, 12); push("Scatter", 190, 430, 54, 26, [this] { scatter(); }); int i = 0; for (const char* q : { "x", "y", "smooth" }) dial(q, 78 + 66.f * (float) i++, 494); i = 0; for (const char* q : { "wave", "square", "bit" }) dial(q, 78 + 66.f * (float) i++, 600);
	row("path", { "", "", "", "", "" }, 270, 430, 38.4f, 36, 26, 12); dial("orbit", 302, 494); dial("speed", 366, 494); dial("div", 366, 494); const auto flip = [this](const char* id) { return std::pair<std::function<void()>, std::function<bool()>>([this, id] { setTo(param(id), choice(id) ? 0.f : 1.f); }, [this, id] { return choice(id) != 0; }); }; { auto [a, b] = flip("snap"); push("Snap", 407, 478, 52, 24, a, b); } { auto [a, b] = flip("sync"); push("Sync", 407, 506, 52, 24, a, b); }
	i = 0; for (const char* q : { "detune", "width", "offset" }) dial(q, 302 + 64.f * (float) i++, 600); row("copies", { "1", "2" }, 337, 671, 34, 32, 20, 11.5f);
	i = 0; for (const char* q : { "transp", "fine", "octave" }) dial(q, 512 + 61.f * (float) i++, 494, 17, 55); i = 0; for (const char* q : { "glide", "bend" }) dial(q, 512 + 61.f * (float) i++, 600, 17, 55); row("voices", { "1", "2" }, 606, 592, 28, 26, 26, 11.5f);
	i = 0; for (const char* q : { "attack", "decay", "sustain", "release", "velo", "level" }) { dial(q, 708 + 60.f * (float) (i % 3), i < 3 ? 494 : 600, 17, 54); ++i; }
	for (int k = 2; k < 4; ++k) push(S(1 << k), 606 + 28.f * (float) (k - 2), 620, 26, 26, [this, k] { setTo(param("voices"), (float) k); }, [this, k] { return choice("voices") == k; }, 11.5f);
	icons = std::make_unique<Icons>(*this); put(*icons, 262, 422, 410, 130); finish();
}
WavetableEditor::~WavetableEditor() = default;
void WavetableEditor::advance(bool visible) { const auto v = wt.getView(); const auto& n = v.voice[(size_t) v.newest]; const bool on = v.sounding && n.amp > .002; icons->refresh(on ? noteName(n.note) + "   " + S(n.hz, 1) + " Hz" : S("no note")); if (visible) screen->advance(); }
bool WavetableEditor::acts(const S& id) const { return (id != "detune" && id != "width" && id != "offset") || choice("copies") == 1; }
bool WavetableEditor::onPage(const S& id) const { return id == "speed" ? choice("sync") == 0 : id == "div" ? choice("sync") != 0 : true; }
S WavetableEditor::label(const S& id) const { return id == "div" ? S("Lap") : S(); }
void WavetableEditor::scatter() { auto& q = juce::Random::getSystemRandom(); setTo(param("x"), q.nextFloat()); setTo(param("y"), q.nextFloat()); setTo(param("smooth"), q.nextFloat() * 1.2f - .5f); setTo(param("orbit"), q.nextFloat() * .7f); setTo(param("path"), (float) q.nextInt(5)); }
