#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexter::Ground;

namespace {
constexpr float cx = 335, cy = 217, wide = 222, lean = 38, deep = 68, tall = 34;      // la prospettiva: x si stringe verso il fondo
constexpr int left = 60, top = 90, iw = 545, ih = 222; constexpr float kx = 130, kStepX = 58.75f, kw = 54.75f, kh = 26, fromY = 320, toY = 351, slideX = 113, slideY = 322, slideH = 54;
constexpr const char* kName[] { "Waves", "Ripples", "Hills", "Cells", "Ridges", "Facets", "Folds", "User" };
juce::Point<float> place(double x, double y, double z) { return { cx + (float) x * (wide - lean * (float) y), cy - (float) y * deep - (float) z * tall }; }
// colore di un'altezza, con la luce di lato
struct Ink { float r, g, b; }; Ink ink(double z, double light, float k) { const float u = clip01((float) z * .8f + .5f), m = (1 + (float) light) * k; return { (8 + u * u * 150) * m, (30 + u * 205) * m, (24 + u * 140) * m }; }
juce::PixelARGB pixel(Ink c, float mix = 0) { const auto q = [mix](float v, float to) { return (juce::uint8) juce::jlimit(0.0f, 255.0f, v + (to - v) * mix); }; return { 255, q(c.r, 125), q(c.g, 255), q(c.b, 176) }; }
}

struct TerrainEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "TERRAIN", "a point that runs on a surface"); cex::panel::frame(g, 36, 414, 198, 280, "ORBIT"); cex::panel::frame(g, 244, 414, 198, 280, S::fromUTF8("TERRAIN \xc2\xb7 FILTER")); }
};
struct TerrainEditor::Note : juce::Component { S s; Note(const char* t) : s(t) { setInterceptsMouseClicks(false, false); } void paint(G& g) override { text(g, s, (float) getWidth() * .5f, 8, bahn(9.5f), faint); } };

// ---------------------------------------------------------------- la superficie in prospettiva, le orbite, le due file di superfici
struct TerrainEditor::Relief : juce::Component, juce::SettableTooltipClient
{
	enum What { none, centre, ring, slide };
	TerrainProcessor& p; TerrainEditor& ed; TerrainProcessor::View v; cexter::Settings s; std::shared_ptr<const std::vector<float>> user; juce::Image image { juce::Image::ARGB, iw, ih, true }; std::array<double, 7> drawn { -1 }; const void* drawnUser = nullptr; bool live = false; double run = 0;
	What grab = none; std::array<std::unique_ptr<juce::ParameterAttachment>, 2> held; juce::Point<float> offset; std::array<juce::Image, 8> thumb; const void* thumbUser = &thumb;
	Relief(TerrainEditor& e) : p(e.terrain), ed(e), s(p.settings()) { setTitle("Terrain"); setTooltip("Drag the centre of the orbit to set X and Y, the R ring to set Radius; click a surface to choose where Morph starts (from) and ends (to)"); setOpaque(true); advance(); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	juce::Point<float> hub() const { return place(s.x, s.y, 0); } juce::Point<float> rim() const { const auto q = place(s.x + s.radius, s.y, 0); return { juce::jlimit(70.0f, 598.0f, q.x), q.y }; }
	static juce::Rectangle<float> key(int i, float y) { return { kx + kStepX * (float) i, y, kw, kh }; }
	What grip(juce::Point<float> q) const { const float a = q.getDistanceFrom(rim()), b = q.getDistanceFrom(hub()); if (juce::jmin(a, b) < 12) return a <= b ? ring : centre; return std::abs(q.x - slideX) < 9 && q.y > slideY - 7 && q.y < slideY + slideH + 7 ? slide : none; }
	int hit(juce::Point<float> q) const { for (int i = 0; i < 8; ++i) { if (key(i, fromY).contains(q)) return i; if (key(i, toY).contains(q)) return 8 + i; } return -1; }
	void mouseMove(const juce::MouseEvent& e) override { const auto q = to(e); const auto w = grip(q); setMouseCursor(w == centre ? juce::MouseCursor::UpDownLeftRightResizeCursor : w == ring ? juce::MouseCursor::LeftRightResizeCursor : w == slide ? juce::MouseCursor::UpDownResizeCursor : hit(q) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
	void hold(size_t i, const char* id) { held[i] = std::make_unique<juce::ParameterAttachment>(ed.param(id), [](float) {}); held[i]->beginGesture(); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; const auto q = to(e); s = p.settings(); grab = grip(q); offset = {};
		if (grab == centre) { hold(0, "x"); hold(1, "y"); offset = hub() - q; return; } if (grab == ring) { hold(0, "radius"); offset = rim() - q; return; } if (grab == slide) { hold(0, "morph"); mouseDrag(e); return; }
		const int h = hit(q); if (h < 0) return; setTo(ed.param(h < 8 ? "from" : "to"), (float) (h % 8)); if (h % 8 == cexter::kUser && p.wavName().isEmpty()) ed.choose(h / 8); s = p.settings(); repaint();
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (held[0] == nullptr) return; const auto q = to(e) + offset; s = p.settings();
		if (grab == centre) { const float y = juce::jlimit(-1.0f, 1.0f, (cy - q.y) / deep); held[0]->setValueAsPartOfGesture(juce::jlimit(-1.0f, 1.0f, (q.x - cx) / (wide - lean * y))); held[1]->setValueAsPartOfGesture(y); }
		else if (grab == ring) held[0]->setValueAsPartOfGesture(clip01((q.x - cx) / (wide - lean * (float) s.y) - (float) s.x)); else held[0]->setValueAsPartOfGesture(clip01((q.y - slideY) / slideH));
	}
	void mouseUp(const juce::MouseEvent&) override { for (auto& h : held) { if (h) h->endGesture(); h = nullptr; } grab = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const auto back = [this](const char* id) { auto& q = ed.param(id); setTo(q, q.convertFrom0to1(q.getDefaultValue())); }; switch (grip(to(e))) { case centre: back("x"); back("y"); break; case ring: back("radius"); break; case slide: back("morph"); break; default: break; } }
	const float* sheet(int k) const { return cexter::Synth::sheetOf(k, user ? user->data() : nullptr); }
	Ground ground(double morph, double warp, double lod) const { return { sheet(s.from), sheet(s.to), s.detail, warp, morph, lod }; }
	void advance()
	{
		s = p.settings(); v = p.getView(); user = p.userMap(); const auto& q = v.voice[(size_t) v.newest]; live = v.sounding && q.amp > .0005; run += .01; run -= std::floor(run);
		const double m = live ? q.morph : s.morph, w = live ? q.warp : s.warp; const std::array<double, 7> now { (double) s.from, (double) s.to, std::round(m * 400) / 400, s.detail, std::round(w * 400) / 400, s.smooth, 1 }; if (now != drawn || user.get() != drawnUser) { drawn = now; drawnUser = user.get(); relief(ground(m, w, floorLod())); } if (thumbUser != user.get()) { thumbUser = user.get(); for (int i = thumb[0].isValid() ? 7 : 0; i < 8; ++i) thumb[(size_t) i] = small(i); } repaint();
	}
	double floorLod() const { return juce::jmax(1.0, 5 * s.smooth); }
	// il rilievo, colonna per colonna dal davanti al fondo: quello che sta dietro un'altura non si disegna
	void relief(const Ground& g)
	{
		constexpr int rows = 90, lines = 34; image.clear(image.getBounds()); juce::Image::BitmapData d(image, juce::Image::BitmapData::readWrite); std::array<int, iw> low; low.fill(ih); std::array<float, iw + 1> z {}, was {}; 
		for (int j = 0; j <= rows; ++j) {
			const float y = -1 + 2.0f * (float) j / rows, k = wide - lean * y; const auto x = [&](int c) { return ((float) (left + c) + .5f - cx) / k; }; for (int c = 0; c <= iw; c += 2) z[(size_t) c] = (float) g.at(juce::jlimit(-1.0f, 1.0f, x(c)), y); for (int c = 1; c < iw; c += 2) z[(size_t) c] = .5f * (z[(size_t) c - 1] + z[(size_t) juce::jmin(iw - 1, c + 1)]);
			const bool rowLine = j > 0 && j * lines / rows != (j - 1) * lines / rows; const float shade = .62f - .2f * (float) j / rows;
			for (int c = 0; c < iw; ++c) {
				const float u = x(c); if (u < -1 || u > 1) continue; const auto i = (size_t) c; const float h = z[i]; const int at = juce::jlimit(0, ih, (int) std::lround(cy - y * deep - h * tall) - top); if (j == 0) { for (int r = at; r < ih; ++r) put(d, c, r, { 255, 12, 42, 27 }); for (int r = at; r < juce::jmin(ih, at + 2); ++r) put(d, c, r, { 255, 125, 255, 176 }); low[i] = at; continue; }
				if (at < low[i]) { const float dx = (z[(size_t) juce::jmin(iw - 1, c + 4)] - z[(size_t) juce::jmax(0, c - 4)]) * 1.63f, dy = (h - was[i]) * rows / (float) lines; const bool colLine = (int) ((u + 1) * lines / 2) != (int) ((x(c - 1) + 1) * lines / 2); const auto q = pixel(ink(h * .8, juce::jlimit(-.5f, .5f, (dx + dy) * .8f), shade), (rowLine ? .22f : 0) + (colLine ? .2f : 0)); for (int r = at; r < low[i]; ++r) put(d, c, r, q); low[i] = at; }
			}
			was = z;
		}
	}
	static void put(juce::Image::BitmapData& d, int x, int y, juce::PixelARGB c) { *reinterpret_cast<juce::PixelARGB*>(d.getPixelPointer(x, y)) = c; }
	juce::Image small(int k) const { juce::Image m(juce::Image::ARGB, 30, 30, false); juce::Image::BitmapData d(m, juce::Image::BitmapData::writeOnly); const float* t = sheet(k) + cexter::kSheet; for (int y = 0; y < 30; ++y) for (int x = 0; x < 30; ++x) put(d, x, y, pixel(ink(t[(29 - y) * cexter::N / 30 * cexter::M + x * cexter::N / 30] * 1.3, 0, 1))); return m; }
	struct Track { cexter::Form form; double x, y, radius, turn; }; using Points = std::vector<std::array<double, 2>>;
	static Points orbit(const Track& t, int n, double side) { Points o((size_t) n); const double c = std::cos(cexter::kTau * t.turn) * t.radius, q = std::sin(cexter::kTau * t.turn) * t.radius; for (int i = 0; i < n; ++i) { const auto a = cexter::orbitAt(t.form, cexter::kTau * i / n); o[(size_t) i] = { t.x + side + a[0] * c - a[1] * q, t.y + .6 * side + a[0] * q + a[1] * c }; } return o; }
	static void strokeLoop(G& g, const std::vector<juce::Point<float>>& q, C c, float w) { juce::Path l; l.startNewSubPath(q[0]); for (size_t i = 1; i < q.size(); ++i) l.lineTo(q[i]); l.closeSubPath(); g.setColour(c); g.strokePath(l, juce::PathStrokeType(w, juce::PathStrokeType::curved)); }
	void lay(G& g, const Track& t, const Ground& f, float alpha, bool main) const
	{
		const double w = main ? .25 * s.width : 0; for (int k = 0; k < (w > .005 ? 2 : 1); ++k) { const auto o = orbit(t, 160, k ? w : -w); std::vector<juce::Point<float>> q; for (const auto& a : o) q.push_back(place(a[0], a[1], f.at(a[0], a[1]) + .06)); const C c = main && w > .005 ? (k ? colR : colL) : marker; strokeLoop(g, q, glass.withAlpha(alpha * .4f), main ? 5.0f : 3.0f); strokeLoop(g, q, c.withAlpha(alpha), main ? 2.2f : 1.2f); if (main && live) { g.setColour(marker); circ(g, q[(size_t) (run * 160) % 160].x, q[(size_t) (run * 160) % 160].y, 4.5f); } }
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); g.drawImageAt(image, left, top); const auto& q = v.voice[(size_t) v.newest]; const Track plain { s.form, s.x, s.y, s.radius, v.turn }, t = live ? Track { q.form, q.x, q.y, q.radius, v.turn } : plain; const double lod = floorLod(), hz = live ? q.hz : 440 * std::exp2((60 + s.transp + s.fine / 100 - 69) / 12);
		{ juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(left, top, iw, ih); for (int i = 0; i < cexmod::kVoices; ++i) if (const auto& o = v.voice[(size_t) i]; live && i != v.newest && o.amp > .02) lay(g, { o.form, o.x, o.y, o.radius, v.turn }, ground(o.morph, o.warp, lod), .2f + .4f * (float) juce::jmin(1.0, o.amp), false); lay(g, t, live ? ground(q.morph, q.warp, lod) : ground(s.morph, s.warp, lod), live ? 1.0f : .6f, true);
			juce::Path c, dash; for (int i = 0; i <= 60; ++i) { const double a = cexter::kTau * i / 60; const auto z = place(s.x + s.radius * std::cos(a), s.y + s.radius * std::sin(a), 0); i ? c.lineTo(z) : c.startNewSubPath(z); } const float gaps[] { 3, 4 }; juce::PathStrokeType(1).createDashedStroke(dash, c, gaps, 2); g.setColour(marker); g.fillPath(dash); }
		{ const auto h = hub(), r = rim(); node(g, h.x, h.y); node(g, r.x, r.y); text(g, "R", r.x + (r.x > 580 ? -14 : 14), r.y, bahn(10.5f, true), marker, r.x > 580 ? -1 : 1); }
		const auto name = p.wavName(); const bool file = name.isNotEmpty() && (s.from == cexter::kUser || s.to == cexter::kUser); text(g, "relief", 70, 81, bahn(14, true), phosphor, 1); if (file) text(g, "User: " + name.substring(0, 28), 118, 82, bahn(11), dimGreen, 1);
		text(g, noteName(live ? q.note : 60) + "   " + S(hz, 1) + " Hz   radius " + S(juce::roundToInt(t.radius * 100)) + "%", 600, 81, bahn(11.5f), phosphor, -1);
		// un ciclo, a sinistra e a destra
		g.setColour(glass.withAlpha(.86f)); g.fillRoundedRectangle(468, 92, 132, 40, 4); g.setColour(strongGrid); g.drawRoundedRectangle(468, 92, 132, 40, 4, 1); text(g, "one cycle", 473, 100, bahn(9.5f), dimGreen, 1);
		for (int k = 1; k >= 0; --k) { const auto y = cycle(t, hz, k ? .25 * s.width : -.25 * s.width); juce::Path l; for (size_t i = 0; i <= y.size(); ++i) { const juce::Point<float> z { 474 + 116 * (float) i / (float) y.size(), 120 - 13 * (float) juce::jlimit(-1.1, 1.1, y[i % y.size()]) }; i ? l.lineTo(z) : l.startNewSubPath(z); } g.setColour((k ? colR : colL).withAlpha(live ? 1.0f : .6f)); g.strokePath(l, juce::PathStrokeType(k ? 1.2f : 1.6f, juce::PathStrokeType::curved)); }
		// le superfici, con il cursore di Morph
		text(g, "from", 70, fromY + 13, bahn(11.5f, true), marker, 1); text(g, "to", 70, toY + 13, bahn(11.5f, true), marker, 1); for (int i = 0; i < 8; ++i) { cell(g, i, fromY, s.from == i); cell(g, i, toY, s.to == i); }
		g.setColour(strongGrid); g.fillRect(slideX - 1, slideY, 2.0f, slideH); if (live) { g.setColour(tint(cexmod::kA1)); circ(g, slideX, slideY + slideH * (float) q.morph, 3); } g.setColour(marker); g.drawEllipse(slideX - 5, slideY + slideH * (float) s.morph - 5, 10, 10, 2);
	}
	std::vector<double> cycle(const Track& t, double hz, double side) const
	{
		constexpr int n = 192; const auto o = orbit(t, n, side); double fast = 0, mean = 0; for (size_t i = 1; i < o.size(); ++i) fast = juce::jmax(fast, std::hypot(o[i][0] - o[i - 1][0], o[i][1] - o[i - 1][1])); const auto& q = v.voice[(size_t) v.newest]; const double sr = p.getSampleRate() > 0 ? p.getSampleRate() : 48000, w = live ? q.warp : s.warp; const auto f = ground(live ? q.morph : s.morph, w, cexter::lodOf(s.smooth, 1, fast * n, s.detail, w, hz, sr, s.eco));
		std::vector<double> y; for (const auto& a : o) { y.push_back(f.at(a[0], a[1])); mean += y.back() / n; } const double k = cexter::gainOf(t.radius, s.detail); for (auto& a : y) a = (a - mean) * k; return y;
	}
	void cell(G& g, int i, float y, bool lit) const { const auto k = key(i, y); g.setColour(lit ? phosphor : phosphor.withAlpha(.07f)); g.fillRoundedRectangle(k, 3); if (! lit) { g.setColour(strongGrid); g.drawRoundedRectangle(k, 3, 1); } text(g, kName[i], k.getX() + 3, k.getCentreY() + .5f, bahn(9.5f, true), lit ? glass : phosphor, 1); g.setOpacity(1); g.drawImage(thumb[(size_t) i], juce::Rectangle<float>(k.getRight() - 16.5f, k.getY() + 5.5f, 15, 15)); }
};

// ---------------------------------------------------------------- montaggio
TerrainEditor::TerrainEditor(TerrainProcessor& p) : Panel(p, { { "X", "x" }, { "Y", "y" }, { "Radius", "radius" }, { "Morph", "morph" }, { "Sides", "sides" }, { "Star", "star" }, { "Warp", "warp" }, { "Cutoff", "cutoff" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to relief"), terrain(p)
{
	face = std::make_unique<Plate>(); relief = std::make_unique<Relief>(*this); assemble(*face, *relief);
	push("Shape", 44, 430, 56, 24, [this] { orbitPage = 0; }, [this] { return orbitPage == 0; }); push("Place", 103, 430, 54, 24, [this] { orbitPage = 1; }, [this] { return orbitPage == 1; }); push("Scatter", 164, 430, 62, 24, [this] { scatter(); });
	push("Terrain", 250, 430, 62, 24, [this] { soundPage = 0; }, [this] { return soundPage == 0; }); push("Filter", 315, 430, 48, 24, [this] { soundPage = 1; }, [this] { return soundPage == 1; }); push("Load WAV", 366, 430, 71, 24, [this] { choose(choice("to") == cexter::kUser && choice("from") != cexter::kUser ? 1 : 0); });
	const auto toggle = [this](const char* id, const char* name, float x, float y, float w) { return &push(name, x, y, w, 26, [this, id] { setTo(param(id), choice(id) ? 0.0f : 1.0f); }, [this, id] { return choice(id) == 1; }); }; const auto say = [this](const char* s, float x, float w) { auto* n = notes.add(new Note(s)); put(*n, x - w / 2, 617, w, 16); return n; };
	placeKeys = { toggle("freeze", "Freeze", 174, 586, 54), say("rotation, A, B", 201, 64) }; terrainKeys = { toggle("eco", "Eco", 316, 586, 54), say("less CPU, a bit darker", 363, 110) };
	for (int k = 0; k < 3; ++k) filterKeys.push_back(&push(juce::StringArray { "LP", "BP", "HP" }[k], 322 + 37 * (float) k, 588, 34, 24, [this, k] { setTo(param("filter"), (float) k); }, [this, k] { return choice("filter") == k; })); filterKeys.push_back(say("12 dB per octave", 376, 90));
	dial("sides", 68, 494); dial("star", 135, 494); dial("petals", 202, 494); dial("stretch", 68, 600); dial("shear", 135, 600); dial("radius", 68, 494); dial("x", 135, 494); dial("y", 202, 494); dial("rotate", 68, 600); dial("width", 135, 600);
	dial("morph", 276, 494); dial("detail", 343, 494); dial("warp", 410, 494); dial("smooth", 276, 600); dial("cutoff", 276, 494); dial("reso", 343, 494); dial("fenv", 410, 494); dial("key", 276, 600); dial("velo", 631, 600); dial("level", 695.5f, 600); finish();
}
TerrainEditor::~TerrainEditor() = default;
void TerrainEditor::advance(bool visible) { for (auto* k : placeKeys) k->setVisible(orbitPage == 1); for (auto* k : terrainKeys) k->setVisible(soundPage == 0); for (auto* k : filterKeys) k->setVisible(soundPage == 1); if (visible) relief->advance(); }
bool TerrainEditor::onPage(const S& id) const
{
	static const juce::StringArray shape { "sides", "star", "petals", "stretch", "shear" }, where { "radius", "x", "y", "rotate", "width" }, ground { "morph", "detail", "warp", "smooth" }, filter { "cutoff", "reso", "fenv", "key" };
	return shape.contains(id) ? orbitPage == 0 : where.contains(id) ? orbitPage == 1 : ground.contains(id) ? soundPage == 0 : filter.contains(id) ? soundPage == 1 : true;
}
S TerrainEditor::label(const S& id) const { return id == "fenv" ? "Env" : id == "key" ? "Key" : ""; }
// un'orbita a caso, con le regole di Scatter del device
void TerrainEditor::scatter()
{
	auto& q = juce::Random::getSystemRandom(); const auto r = [&q](float a, float b) { return a + (b - a) * q.nextFloat(); }; const auto maybe = [&q](float none, float v) { return q.nextFloat() < none ? 0.0f : v; }; const auto set = [this](const char* id, float v) { setTo(param(id), v); };
	set("sides", q.nextFloat() < .3f ? 12.0f : (float) juce::roundToInt(r(3, 9))); set("star", maybe(.4f, r(0, .9f))); set("radius", r(.12f, .8f)); set("x", r(-.9f, .9f)); set("y", r(-.8f, .8f)); set("petals", maybe(.65f, r(.1f, .8f))); set("stretch", maybe(.5f, r(-1, 1))); set("rotate", maybe(.4f, r(-.4f, .4f)));
}

// ---------------------------------------------------------------- file
void TerrainEditor::choose(int slot) { chooser = std::make_unique<juce::FileChooser>("Load a sound: it becomes the User surface", juce::File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, slot](const juce::FileChooser& c) { if (c.getResult().existsAsFile()) open(c.getResult(), slot); }); }
void TerrainEditor::open(const juce::File& f, int slot) { if (terrain.load(f)) setTo(param(slot ? "to" : "from"), (float) cexter::kUser); else juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Cex Terrain", "This file cannot be read, or it is silent: " + f.getFileName(), this); }
void TerrainEditor::fileDragEnter(const juce::StringArray&, int, int) { relief->setAlpha(.6f); }
void TerrainEditor::fileDragExit(const juce::StringArray&) { relief->setAlpha(1); }
void TerrainEditor::filesDropped(const juce::StringArray& f, int, int) { relief->setAlpha(1); if (! f.isEmpty()) open(juce::File(f[0]), choice("to") == cexter::kUser && choice("from") != cexter::kUser ? 1 : 0); }
