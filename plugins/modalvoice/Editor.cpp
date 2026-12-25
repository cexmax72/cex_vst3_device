#include "Editor.h"
#include <complex>
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;

namespace {
constexpr float cx = 70, cy = 94, cw = 410, ch = 206, nowY = 374, nowH = 50, keyX = 490, keyW = 64, keyH = 20.5f, keyStep = 23, sliderX = 500, sliderW = 88; constexpr int kFft = 4096, kBars = 56, kRows = 60, kMaps = 31; const C kNow = rgb(0xff86c8);
constexpr const char *kShort[] { "Geometry", "Hand bell", "Lead bell", "Church bell", "Singing bowl", "Glass", "Wood block", "Cedar plate", "Tr. marine" }, *kGeo[] { "plate to bell", "stiffness", "chord", "FM ratio" }, *kSlide[] { "damping", "bright", "position" };
float barOf(double hz) { return (float) (std::log(hz / 60) / std::log(200.0)); } float across(double hz) { return cx + barOf(hz) * cw; } float heightOf(double g) { return cy + ch - 6 - (float) g * (ch - 12); }
juce::Rectangle<float> keyOf(int i) { return { keyX, cy + keyStep * (float) i, keyW, keyH }; } float slideY(int i) { return 322 + 21 * (float) i; }
S secondsText(double t) { return t < 1 ? S(juce::roundToInt(t * 1000)) + " ms" : S(t, 1) + " s"; }
using Bars = std::array<float, kBars>;
struct Spectrum
{
	std::vector<std::complex<float>> a = std::vector<std::complex<float>>((size_t) kFft); float floorDb = -72;
	void of(const std::vector<float>& y)
	{
		for (int i = 0; i < kFft; ++i) a[(size_t) i] = y[(size_t) i] * (.5f - .5f * std::cos(2 * kPi * (float) i / kFft)); for (int i = 1, j = 0; i < kFft; ++i) { int b = kFft >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[(size_t) i], a[(size_t) j]); }
		for (int l = 2; l <= kFft; l <<= 1) { const auto w = std::polar(1.0f, -2 * kPi / (float) l); for (int i = 0; i < kFft; i += l) { std::complex<float> k = 1; for (int j = 0; j < l / 2; ++j) { const auto u = a[(size_t) (i + j)], v = a[(size_t) (i + j + l / 2)] * k; a[(size_t) (i + j)] = u + v; a[(size_t) (i + j + l / 2)] = u - v; k *= w; } } }
	}
	// da 0 a 1 in 72 dB, fra due frequenze
	float between(double lo, double hi) const { const double f0 = lo * kFft / cexmo::kRate, f1 = hi * kFft / cexmo::kRate; double s = 0; for (int n = juce::jmax(1, (int) f0); n <= juce::jmin(kFft / 2 - 1, (int) std::ceil(f1)); ++n) s = juce::jmax(s, (double) std::norm(a[(size_t) n]) * juce::jmax(0.0, 1 - juce::jmax(0.0, f0 - n, n - f1))); return clip01((float) ((10 * std::log10(s + 1e-12) - 20 * std::log10(kFft / 4.0) - floorDb) / -floorDb)); }
	Bars bars() const { Bars o; for (int b = 0; b < kBars; ++b) o[(size_t) b] = between(60 * std::pow(200, (double) b / kBars), 60 * std::pow(200, (b + 1.0) / kBars)); return o; }
};
}

struct ModalVoiceEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "MODALVOICE", "bow, blow or strike a body", false); cex::panel::frame(g, 36, 414, 282, 280, "EXCITER"); cex::panel::frame(g, 328, 414, 268, 280, "BODY"); cex::panel::frame(g, 606, 414, 252, 280, S::fromUTF8("PLAY \xc2\xb7 OUT")); lcd(g, { 126, 430, 184, 26 }); lcd(g, { 361, 574, 104, 24 }); text(g, "VOICES", 794, 580, bahn(11.5f, true), rgb(0xe9e6da)); }
};
// una scritta che cambia
struct ModalVoiceEditor::Note : juce::Component
{
	std::function<std::pair<S, bool>()> get; std::pair<S, bool> now; int just; float px; bool lcd; Note(std::function<std::pair<S, bool>()> f, int j, float p, bool b) : get(std::move(f)), now(get()), just(j), px(p), lcd(b) { setInterceptsMouseClicks(false, false); }
	void refresh() { if (const auto s = get(); s != now) { now = s; repaint(); } }
	void paint(G& g) override { const auto f = bahn(px, lcd && now.second); text(g, now.first, just > 0 ? 0 : just < 0 ? (float) getWidth() : (float) getWidth() / 2, (float) getHeight() / 2, f, lcd ? now.second ? phosphor : dimGreen : faint, just); }
};

// ---------------------------------------------------------------- Ominous non ha formule per i suoi parziali: si fanno suonare 31 valori di Geometry con lo stesso motore, uno alla volta
struct ModalVoiceEditor::Preview
{
	cexmo::Model model; Spectrum fft; cexmo::Settings done; int row = kMaps; bool started = false; std::array<Bars, kMaps> map {};
	bool advance(const cexmo::Settings& s)
	{
		if (! started || s.pot != done.pot) { done = s; started = true; row = 0; } if (row >= kMaps) return false;
		cexmo::Controls c; c.pot = s.pot; c.pot[cexmo::pGeometry] = (double) row / (kMaps - 1); c.pot[cexmo::pSpace] = .1; c.note = 48; c.strength = .8; model.prepare(1); model.load(cexmo::ominous, 0); double a[cexmo::kBlock], b[cexmo::kBlock]; std::vector<float> y; y.reserve(kFft + 16); model.render(c, a, b); c.gate = true;
		for (int i = 0; (int) y.size() < kFft; i += cexmo::kBlock) { model.render(c, a, b); if (i >= 2400) for (int j = 0; j < cexmo::kBlock; ++j) y.push_back((float) (.5 * (a[j] + b[j]))); } fft.of(y); map[(size_t) row++] = fft.bars(); return true;
	}
};

// ---------------------------------------------------------------- i parziali per ogni valore di Geometry, i materiali, lo spettro di adesso
struct ModalVoiceEditor::Chart : juce::Component, juce::SettableTooltipClient
{
	enum Hit { hNone = -1, hChart = 20, hSlide = 30 };
	ModalVoiceProcessor& p; ModalVoiceEditor& ed; Preview& pre; ModalVoiceProcessor::View v; cexmo::Settings s; std::vector<float> live = std::vector<float>((size_t) kFft); Spectrum fft { .floorDb = -86 }; Bars bars {}; bool sounding = false; int mat = 0; std::vector<cexmo::Partial> now; std::array<double, 9> ring {}; juce::Image picture; std::array<double, 7> drawn {}; float scale = 0; std::unique_ptr<juce::ParameterAttachment> held; int grip = hNone; float offset = 0;
	Chart(ModalVoiceEditor& e) : p(e.modal), ed(e), pre(*e.preview), s(p.settings()) { setTitle("Partial chart"); setTooltip("Drag up and down on the chart: Geometry, or Inharm with a material. Click a material to choose it; drag damping, bright and position"); setOpaque(true); drawn.fill(-1); advance(); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	const char* geo() const { return mat ? "inharm" : "geometry"; } static const char* slideId(int i) { return i == 0 ? "damping" : i == 1 ? "bright" : "position"; } double knob(int i) const { return s.pot[i == 0 ? cexmo::pDamping : i == 1 ? cexmo::pBright : cexmo::pPosition]; } double here() const { return mat ? (s.inharm + 1) / 2 : s.geometry; }
	static int hit(juce::Point<float> q) { for (int i = 0; i < 9; ++i) if (keyOf(i).withWidth(104).contains(q)) return i; for (int i = 0; i < 3; ++i) if (juce::Rectangle<float>(sliderX - 10, slideY(i) - 10, sliderW + 20, 20).contains(q)) return hSlide + i; return juce::Rectangle<float>(cx, cy, cw, ch).contains(q) ? (int) hChart : (int) hNone; }
	float place(int h) const { return h == hChart ? heightOf(here()) : sliderX + (float) knob(h - hSlide) * sliderW; }
	const char* idOf(int h) const { return h == hChart ? geo() : slideId(h - hSlide); }
	void mouseMove(const juce::MouseEvent& e) override { const int h = hit(to(e)); setMouseCursor(h == hNone ? juce::MouseCursor::NormalCursor : h == hChart ? juce::MouseCursor::UpDownResizeCursor : h >= hSlide ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; const auto q = to(e); const int h = hit(q); if (h == hNone) return; if (h < 9) { ed.material(h); advance(); return; }
		grip = h; held = std::make_unique<juce::ParameterAttachment>(ed.param(idOf(h)), [](float) {}); held->beginGesture(); offset = place(h) - (h == hChart ? q.y : q.x); if (std::abs(offset) > 12) { offset = 0; mouseDrag(e); }
	}
	void mouseDrag(const juce::MouseEvent& e) override { if (held == nullptr) return; const auto q = to(e); const float u = clip01(grip == hChart ? (cy + ch - 6 - q.y - offset) / (ch - 12) : (q.x + offset - sliderX) / sliderW); held->setValueAsPartOfGesture(ed.param(idOf(grip)).convertFrom0to1(u)); s = p.settings(); repaint(); }
	void mouseUp(const juce::MouseEvent&) override { if (held) held->endGesture(); held = nullptr; grip = hNone; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (const int h = hit(to(e)); h >= hChart) { auto& q = ed.param(idOf(h)); setTo(q, q.convertFrom0to1(q.getDefaultValue())); } }
	double base() const { const auto& n = v.voice[(size_t) v.newest]; return 440 * std::exp2(((sounding ? n.note : 48) + s.transp + s.fine / 100 - 69) / 12); }
	void advance()
	{
		s = p.settings(); v = p.getView(); mat = s.model == cexmo::modal ? s.material : 0; const auto& n = v.voice[(size_t) v.newest]; sounding = v.sounding && n.amp > .0005; const bool mapped = s.model == cexmo::ominous && pre.advance(s);
		if (sounding) { const auto& t = p.trace(); const int h = t.head.load(std::memory_order_acquire); for (int i = 0; i < kFft; ++i) live[(size_t) i] = t.y[(size_t) ((h - kFft + i + cexmo::Synth::kTrace) % cexmo::Synth::kTrace)].load(std::memory_order_relaxed); fft.of(live); bars = fft.bars(); cexmo::partialsOf({ n.model, n.material, n.geometry, n.bright, n.damping, n.position, n.timbre }, n.hz, now); } else { now.clear(); bars.fill(0); }
		const std::array<double, 7> key { (double) s.model, (double) mat, s.pot[cexmo::pBright], s.pot[cexmo::pDamping], s.pot[cexmo::pPosition], s.pot[cexmo::pStrikeT], base() }; if (key != drawn || mapped) { drawn = key; scale = 0; std::vector<cexmo::Partial> z; for (int i = 0; i < 9; ++i) { cexmo::partialsOf({ 0, i, i ? .5 : s.geometry, key[2], key[3], 0, .5 }, 130.8, z); ring[(size_t) i] = cexmo::lengthOf(z); } }
		else if (mat == 0) { std::vector<cexmo::Partial> z; cexmo::partialsOf({ 0, 0, s.geometry, key[2], key[3], 0, .5 }, 130.8, z); ring[0] = cexmo::lengthOf(z); } repaint();
	}
	// il disegno che non si muove: si rifa' solo quando cambiano i comandi o la nota
	void draw(float k)
	{
		scale = k; picture = juce::Image(juce::Image::ARGB, juce::jmax(1, juce::roundToInt(cw * k)), juce::jmax(1, juce::roundToInt(ch * k)), true); G g(picture); g.addTransform(juce::AffineTransform::translation(-cx, -cy).scaled(k)); const double f0 = base();
		if (s.model == cexmo::ominous) { const float shift = barOf(f0) - barOf(130.8), h = (ch - 12) / kMaps; for (int i = 0; i < kMaps; ++i) for (int b = 0; b < kBars; ++b) if (const float a = pre.map[(size_t) i][(size_t) b]; a > .3f) { g.setColour(phosphor.withAlpha(juce::jmin(.9f, (a - .3f) * 1.4f))); g.fillRect(juce::Rectangle<float>::leftTopRightBottom(cx + ((float) b / kBars + shift) * cw, cy + ch - 6 - (float) (i + 1) * h, cx + ((float) (b + 1) / kBars + shift) * cw, cy + ch - 6 - (float) i * h).toNearestIntEdges()); } return; }
		cexmo::Body b { s.model, mat, 0, s.pot[cexmo::pBright], s.pot[cexmo::pDamping], s.pot[cexmo::pPosition], s.pot[cexmo::pStrikeT] };
		if (s.model == cexmo::fiveStrings) { std::vector<cexmo::Partial> z; for (int i = 0; i < 11; ++i) { b.geometry = i / 10.0; cexmo::partialsOf(b, f0, z); const float y = heightOf(juce::jmin(1.0, (i + .45) / 10)); for (const auto& q : z) { g.setColour(phosphor.withAlpha(juce::jlimit(0.f, .95f, .12f + (float) q.level))); g.fillRect(across(q.ratio * f0) - 1, y, 2.f, (ch - 12) * .09f); } } return; }
		std::array<std::vector<cexmo::Partial>, kRows + 1> z; size_t most = 0; for (int i = 0; i <= kRows; ++i) { b.geometry = (double) i / kRows; cexmo::partialsOf(b, f0, z[(size_t) i]); most = juce::jmax(most, z[(size_t) i].size()); }
		for (size_t j = 0; j < most; ++j) for (int i = 0; i < kRows; i += 6) { juce::Path l; float level = 0; bool on = false; for (int r = i; r <= i + 6; ++r) if (z[(size_t) r].size() > j) { const auto& q = z[(size_t) r][j]; const juce::Point<float> at { across(q.ratio * f0), heightOf((double) r / kRows) }; on ? l.lineTo(at) : l.startNewSubPath(at); on = true; level = juce::jmax(level, juce::jmin(1.f, (float) q.level)); } if (on) { g.setColour(phosphor.withAlpha(juce::jmin(.95f, .1f + .9f * level))); g.strokePath(l, juce::PathStrokeType(.8f + 1.8f * level)); } }
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); if (const float k = juce::jlimit(1.f, 3.f, g.getInternalContext().getPhysicalPixelScaleFactor()); std::abs(k - scale) > .01f) draw(k);
		const auto& n = v.voice[(size_t) v.newest]; int count = 0; for (const auto& w : v.voice) count += w.amp > .002; text(g, "partial chart", cx, 81, bahn(14, true), phosphor, 1); text(g, noteName(sounding ? n.note : 48) + "   " + S(sounding ? n.hz : base(), 1) + " Hz   " + S(count) + (count == 1 ? " note" : " notes"), 600, 81, bahn(11.5f), phosphor, -1);
		g.setColour(fineGrid); for (const int f : { 100, 300, 1000, 3000, 10000 }) { g.fillRect(across(f), cy, 1.f, ch); } for (const int f : { 100, 300, 1000, 3000, 10000 }) text(g, f < 1000 ? S(f) : S(f / 1000) + "k", across(f), cy + ch + 9, bahn(9.5f), dimGreen);
		const double u = here(); const float yk = heightOf(u); const bool chord = s.model == cexmo::fiveStrings;
		{ G::ScopedSaveState z(g); g.reduceClipRegion(juce::Rectangle<float>(cx + 1, cy + 1, cw - 2, ch - 2).toNearestInt()); g.drawImage(picture, juce::Rectangle<float>(cx, cy, cw, ch));
			if (chord) for (int i = 0; i < 11; ++i) if (std::abs(i / 10.0 - u) > .13) text(g, cexmo::kChordName[i], cx + cw - 6, heightOf(i / 10.0) + (i == 0 ? -6.f : i == 10 ? 6.f : 0.f), bahn(9), dimGreen, -1);
			const float y = heightOf(sounding ? n.geometry : u); g.setColour(marker.withAlpha(sounding ? .75f : .4f)); g.fillRect(cx, y - .75f, cw, 1.5f); for (const auto& q : now) { const double f = q.ratio * n.hz; const float a = fft.between(f * .995, f * 1.005); if (f > 12000 || a <= .02f) continue; g.setColour(kNow.withAlpha(.35f + .65f * a)); circ(g, across(f), y, 1.5f + 5.5f * a * a); } }
		g.setColour(strongGrid); g.drawRect(cx, cy, cw, ch, 1.0f); node(g, cx + cw - 14, yk); text(g, mat ? S("inharm") : chord ? S::fromUTF8("chord \xc2\xb7 ") + cexmo::kChordName[cexmo::chordAt(u)] : S("geometry"), cx + cw - 28, yk + (u > .88 ? 13.f : -11.f), bahn(11, true), marker, -1);
		g.setColour(phosphor.withAlpha(.6f)); for (int b = 0; b < kBars; ++b) { const float h = bars[(size_t) b] * nowH; g.fillRect(cx + (float) b * cw / kBars, nowY - h, cw / kBars - 1, h); } g.setColour(strongGrid); g.fillRect(cx, nowY, cw, 1.0f); text(g, "now", cx + 4, 329, bahn(10, true), marker, 1);
		const float dim = s.model == cexmo::modal ? 1.f : .4f; for (int i = 0; i < 9; ++i) {
			const auto r = keyOf(i); const bool on = s.model == cexmo::modal && mat == i; g.setColour(on ? phosphor : phosphor.withAlpha(.06f * dim)); g.fillRoundedRectangle(r, 3); if (! on) { g.setColour(strongGrid.withMultipliedAlpha(dim)); g.drawRoundedRectangle(r, 3, 1); } text(g, kShort[i], r.getCentreX(), r.getCentreY() + .5f, bahn(9.2f, true), on ? glass : phosphor.withMultipliedAlpha(dim));
			const double t = ring[(size_t) i]; g.setColour((on ? phosphor : dimGreen).withMultipliedAlpha(dim)); g.fillRect(561.f, r.getY() + 14, 38 * juce::jlimit(.02f, 1.f, (float) (std::log(t / .02) / std::log(5000.0))), 3.f); text(g, secondsText(t), 561, r.getY() + 7, bahn(9), (on ? marker : dimGreen).withMultipliedAlpha(dim), 1);
		}
		for (int i = 0; i < 3; ++i) { const float x = sliderX + (float) knob(i) * sliderW, y = slideY(i); const bool left = knob(i) > .45; g.setColour(strongGrid); g.fillRect(sliderX, y - 1, sliderW, 2.f); node(g, x, y); text(g, kSlide[i], x + (left ? -14.f : 14.f), y, bahn(10.5f, true), marker, left ? -1 : 1); }
	}
};

// ---------------------------------------------------------------- montaggio
ModalVoiceEditor::ModalVoiceEditor(ModalVoiceProcessor& p) : Panel(p, { { "Bow", "bow" }, { "Blow", "blow" }, { "Strike", "strike" }, { "Str T", "striket" }, { "Geom", "geometry", 1, false, "inharm" }, { "Bright", "bright" }, { "Damp", "damping" }, { "Position", "position" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to chart"), modal(p)
{
	face = std::make_unique<Plate>(); preview = std::make_unique<Preview>(); chart = std::make_unique<Chart>(*this); assemble(*face, *chart, false, { 613, 430 });
	const auto say = [this](std::function<std::pair<S, bool>()> f, float x, float y, float w, int just, float px, bool lcd = false) { auto* n = notes.add(new Note(std::move(f), just, px, lcd)); put(*n, x, y, w, 16); }; const auto param01 = [this](const char* id) { return proc.apvts.getRawParameterValue(id)->load(); };
	loadKey = &push("Load WAV", 44, 430, 76, 26, [this] { choose(); }); clearKey = &push("Clear", 44, 430, 76, 26, [this] { modal.clear(); }); say([this] { const S w = modal.wavName(); return w.isEmpty() ? std::pair<S, bool>("no WAV: it would strike too", false) : std::pair<S, bool>(w.length() > 24 ? w.substring(0, 23) + S::fromUTF8("\xe2\x80\xa6") : w, true); }, 134, 435, 172, 1, 12, true);
	int i = 0; for (const char* q : { "bow", "blow", "strike", "wav", "contour" }) dial(q, 68 + 54.5f * (float) i++, 494, 16, 51); i = 0; for (const char* q : { "bowt", "blowt", "striket", "flow", "mallet" }) dial(q, 68 + 54.5f * (float) i++, 600, 16, 51);
	say([param01] { const float c = param01("contour"); return std::pair<S, bool>(c < .4f ? "contour: short" : c < .6f ? "contour: falls, holds" : "contour: holds", false); }, 48, 670, 130, 1, 11); say([param01] { const float m = param01("mallet"); return std::pair<S, bool>(S("mallet: ") + (m < .4f ? "samples" : m < .6f ? "mallet" : m < .8f ? "plectrum" : "particles"), false); }, 176, 670, 132, -1, 11);
	row("model", { "Modal", "String", "Strings", "Ominous" }, 336, 430, 63.5f, 61.5f, 26, 12.5f); dial("geometry", 363, 494, 18); dial("inharm", 363, 494, 18); i = 1; for (const char* q : { "bright", "damping", "position" }) dial(q, 363 + 66.f * (float) i++, 494, 18);
	push("<", 336, 574, 22, 24, [this] { material((choice("material") + 8) % 9); }); push(">", 468, 574, 22, 24, [this] { material((choice("material") + 1) % 9); }); say([this] { return choice("model") ? std::pair<S, bool>("only with Modal", false) : std::pair<S, bool>(choice("material") ? S(cexres::materials()[(size_t) choice("material")].name) : S("Material off"), true); }, 363, 578, 100, 0, 12, true);
	say([this] { const int m = body(); return std::pair<S, bool>(m ? cexres::materials()[(size_t) m].hint : kGeo[choice("model")], false); }, 336, 609, 154, 0, 11); dial("space", 517, 600, 16, 48); dial("buzz", 569, 600, 16, 48); push("Freeze", 336, 643, 72, 26, [this] { setTo(param("freeze"), choice("freeze") ? 0.f : 1.f); }, [this] { return choice("freeze") == 1; }); push("Scatter", 414, 643, 72, 26, [this] { scatter(); });
	i = 0; for (const char* q : { "transp", "fine", "glide", "bend" }) dial(q, 636 + 63.f * (float) i++, 494); dial("velo", 636, 600); dial("level", 699, 600); row("voices", { "1", "2", "4", "8" }, 736, 592, 29, 27, 26, 12.5f); advance(true); finish();
}
ModalVoiceEditor::~ModalVoiceEditor() = default;
void ModalVoiceEditor::advance(bool visible) { for (auto* n : notes) n->refresh(); const bool file = modal.wavName().isNotEmpty(); loadKey->setVisible(! file); clearKey->setVisible(file); if (visible) chart->advance(); }
bool ModalVoiceEditor::acts(const S& id) const { if (id == "wav") return modal.wavName().isNotEmpty(); if (id == "buzz") return body() == 8; return id != "space" || choice("freeze") == 0; }
bool ModalVoiceEditor::onPage(const S& id) const { return id == "geometry" ? body() == 0 : id != "inharm" || body() > 0; }
S ModalVoiceEditor::shown(const S& id) const { return id == "geometry" && choice("model") == cexmo::fiveStrings ? S(cexmo::kChordName[cexmo::chordAt(proc.apvts.getRawParameterValue("geometry")->load())]).replace("maj add", "M add").replace("min add", "m add") : S(); }
void ModalVoiceEditor::material(int m) { setTo(param("material"), (float) m); if (m) setTo(param("model"), 0); }
void ModalVoiceEditor::scatter()
{
	auto& q = juce::Random::getSystemRandom(); const auto put2 = [this](const char* id, float v) { setTo(param(id), v); }; put2("mallet", q.nextFloat()); put2("striket", .2f + .7f * q.nextFloat()); put2("bright", q.nextFloat()); put2("damping", .25f + .6f * q.nextFloat()); put2("position", q.nextFloat());
	if (choice("model") == cexmo::modal) put2("material", (float) q.nextInt(9)); if (body()) put2("inharm", 2 * q.nextFloat() - 1); else put2("geometry", q.nextFloat());
}
void ModalVoiceEditor::choose() { chooser = std::make_unique<juce::FileChooser>("Load a sound: it strikes the body at every note", juce::File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) { if (c.getResult().existsAsFile()) open(c.getResult()); }); }
void ModalVoiceEditor::open(const juce::File& f) { if (! modal.load(f)) juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Cex ModalVoice", "This file cannot be read, or it is silent: " + f.getFileName(), this); }
void ModalVoiceEditor::fileDragEnter(const juce::StringArray&, int, int) { chart->setAlpha(.6f); }
void ModalVoiceEditor::fileDragExit(const juce::StringArray&) { chart->setAlpha(1); }
void ModalVoiceEditor::filesDropped(const juce::StringArray& f, int, int) { chart->setAlpha(1); if (! f.isEmpty()) open(juce::File(f[0])); }
