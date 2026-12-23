#include "Editor.h"
using namespace cex::draw;

namespace {
constexpr float kPi = juce::MathConstants<float>::pi, kA0 = 0.75f * kPi, kAR = 1.5f * kPi;
const C ivory = rgb(0xe9e6da), faint = rgb(0xa9a798), phosphor = rgb(0x7dffb0), dimGreen = rgb(0x6fae8c), glass = rgb(0x07130d), colL = rgb(0xffb347), colR = rgb(0x62c8ff), offBar = rgb(0x1f2123);
juce::Point<float> polar(float x, float y, float r, float a) { return { x + std::cos(a) * r, y + std::sin(a) * r }; }
float clip01(float v) { return juce::jlimit(0.0f, 1.0f, v); }
float posOf(float f) { return std::log(f / 20.0f) / std::log(1000.0f); }
double hzOf(float u) { return 20.0 * std::pow(1000.0, (double) u); }
juce::String hzText(float u) { const double v = hzOf(u); return v >= 9995 ? juce::String(v / 1000, 1) + " kHz" : v >= 1000 ? juce::String(v / 1000, 2) + " kHz" : v >= 20 ? juce::String(juce::roundToInt(v)) + " Hz" : juce::String(v, 1) + " Hz"; }
float dbOf(float v) { return 20.0f * std::log10(juce::jmax(v, 1.0e-6f)); }
const std::array<std::pair<float, const char*>, 10> kScale { { { 20.0f, "20" }, { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" }, { 500.0f, "500" }, { 1000.0f, "1k" }, { 2000.0f, "2k" }, { 5000.0f, "5k" }, { 10000.0f, "10k" }, { 20000.0f, "20k" } } };
}

// ---------------------------------------------------------------- pannello fisso (tenuto in memoria come immagine)
struct FilterEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		g.setGradientFill(lin(0, 0, 0, H, { { 0, rgb(0x3f4347) }, { 1, rgb(0x303337) } })); g.fillAll();
		for (int i = 0; i < 180; ++i) { g.setColour(rgb(0xffffff, .008f + .008f * std::sin((float) i * 5.7f))); g.fillRect(0, i * 4, W, 1); }
		for (const auto& p : { juce::Point<float>(16, 16), { 1184, 16 }, { 16, 704 }, { 1184, 704 } }) { g.setColour(rgb(0x8d8f90)); circ(g, p.x, p.y, 7); g.setColour(rgb(0x3a3c3e)); g.drawLine(p.x - 4, p.y - 3, p.x + 4, p.y + 3, 2); }
		text(g, "CEX", 40, 34, bahn(15, true, 2), ivory, 1); text(g, "FILTER", 82, 34, bahn(15, false, 2), ivory, 1); text(g, "variable, two channels", 164, 34, bahn(13), faint, 1);
		g.setColour(rgb(0x1a1b1d)); g.fillRoundedRectangle(36, 54, 640, 372, 14); g.setColour(glass); g.fillRoundedRectangle(48, 66, 616, 348, 8);
		frame(g, 696, 66, 468, 360, "FILTER", 60); frame(g, 36, 456, 398, 232, "LFO", 38); frame(g, 452, 456, 430, 232, "ENVELOPE", 86); frame(g, 900, 456, 264, 232, "OUTPUT", 66);
		text(g, "L", 980, 102, bahn(12, true), colL); text(g, "R", 980, 117, bahn(12, true), colR);
		text(g, "IN", 920, 519, bahn(11), ivory, 1); text(g, "OUT", 920, 533, bahn(11), ivory, 1);
	}
	static void frame(G& g, float x, float y, float w, float h, const char* s, float tw)
	{
		g.setColour(ivory.withAlpha(.55f)); g.drawRoundedRectangle(x, y, w, h, 5, 1.3f); g.setColour(rgb(y < 100 ? 0x3e4246 : 0x363a3e)); g.fillRect(x + 14, y - 8, tw, 16.0f); text(g, s, x + 21, y + .5f, bahn(12.5f, true, 1.5f), ivory, 1);
	}
};

// ---------------------------------------------------------------- lo schermo: spettro prima e dopo, curva vera dei due canali
struct FilterEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	static constexpr float gx = 42, gy = 14, gw = 560, gh = 302, top = 24, range = 78;      // dB dall'alto al basso
	static constexpr int points = 220, order = 13, size = 1 << order;
	FilterProcessor& proc; juce::ParameterAttachment cut, res; bool dragging = false;
	juce::dsp::FFT fft { order }; juce::dsp::WindowingFunction<float> win { (size_t) size, juce::dsp::WindowingFunction<float>::hann, false };
	std::vector<float> work = std::vector<float>((size_t) size * 2); std::array<std::array<float, points>, 2> spec; std::array<float, 2> shown { .6f, .6f }; float resShown = .3f;
	Screen(FilterProcessor& p) : proc(p), cut(*p.apvts.getParameter("cutoff"), [](float) {}), res(*p.apvts.getParameter("res"), [](float) {})
	{
		for (auto& s : spec) s.fill(-120); setTitle("Response"); setTooltip("Drag the marker: Cutoff across, Res up"); setMouseCursor(juce::MouseCursor::CrosshairCursor); setOpaque(true);
	}
	static float xOf(float u) { return gx + u * gw; }
	static float yOf(float db) { return gy + gh * (top - db) / range; }
	float knob(const char* id) const { return proc.apvts.getParameter(id)->getValue(); }
	juce::Point<float> marker() const { return { xOf(knob("cutoff")), gy + gh * (.62f - .5f * knob("res")) }; }
	bool hitTest(int x, int y) override { return x >= gx - 8 && x <= gx + gw + 8 && y >= gy && y <= gy + gh; }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; dragging = true; cut.beginGesture(); res.beginGesture(); mouseDrag(e); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (! dragging) return;
		cut.setValueAsPartOfGesture(proc.apvts.getParameter("cutoff")->convertFrom0to1(clip01((e.position.x - gx) / gw))); res.setValueAsPartOfGesture(clip01((.62f - (e.position.y - gy) / gh) / .5f));
	}
	void mouseUp(const juce::MouseEvent&) override { if (dragging) { dragging = false; cut.endGesture(); res.endGesture(); } }
	void mouseDoubleClick(const juce::MouseEvent&) override { for (const char* id : { "cutoff", "res" }) { auto* p = proc.apvts.getParameter(id); (id[0] == 'c' ? cut : res).setValueAsCompleteGesture(p->convertFrom0to1(p->getDefaultValue())); } }
	void advance()
	{
		const float bin = (float) (proc.rate() / size);
		for (size_t k = 0; k < 2; ++k) {
			std::fill(work.begin(), work.end(), 0.0f); proc.copyTap((int) k, work.data(), size); win.multiplyWithWindowingTable(work.data(), (size_t) size); fft.performFrequencyOnlyForwardTransform(work.data(), true);
			for (int i = 0; i < points; ++i) {
				// lo spettro si legge a confronto (prima e dopo), non sulla scala della curva: e' alzato di 18 dB e inclinato di 3 dB per ottava attorno a 1 kHz
				const float f0 = (float) hzOf(((float) i - .5f) / (points - 1)) / bin, f1 = (float) hzOf(((float) i + .5f) / (points - 1)) / bin; float m = 0;
				if (f1 - f0 < 2) { const float c = juce::jlimit(1.0f, (float) size / 2 - 2, (f0 + f1) / 2); const int a = (int) c; m = juce::jmap(c - (float) a, work[(size_t) a], work[(size_t) a + 1]); }
				else for (int b = (int) f0; b <= (int) f1 && b < size / 2; ++b) m = juce::jmax(m, work[(size_t) b]);
				const float f = (f0 + f1) / 2 * bin, d = f > (float) proc.rate() * .49f ? -120.0f : dbOf(m * 4 / (float) size) + 18 + 3 * std::log2(f / 1000.0f); auto& s = spec[k][(size_t) i]; s = d > s ? s + (d - s) * .6f : juce::jmax(d, s - 1.6f);
			}
		}
		for (int c = 0; c < 2; ++c) shown[(size_t) c] = proc.cutoffNow(c);
		resShown = proc.resNow(); repaint();
	}
	juce::Path curve(int mode, float u) const
	{
		juce::Path p; const double c = juce::jlimit(1.0, 22000.0, hzOf(juce::jmin(u, mode == cexfilter::Moog ? 1.02f : 1.0f)));
		for (int i = 0; i <= 280; ++i) { const float v = (float) i / 280, y = juce::jlimit(gy - 20, gy + gh + 20, yOf(dbOf((float) cexfilter::response(mode, hzOf(v), c, resShown)))); i ? p.lineTo(xOf(v), y) : p.startNewSubPath(xOf(v), y); }
		return p;
	}
	void paint(G& g) override
	{
		g.fillAll(glass); const C fine = phosphor.withAlpha(.09f), strong = phosphor.withAlpha(.26f);
		for (int d = 1; d < 5; ++d) for (int i = 1; i < 10; ++i) { const float f = (float) i * std::pow(10.0f, (float) d); if (f > 20 && f < 20000) { g.setColour(i == 1 ? strong : fine); g.fillRect(xOf(posOf(f)), gy, 1.0f, gh); } }
		for (int d = 12; d > -54; d -= 12) { g.setColour(d == 0 ? strong : fine); g.fillRect(gx, yOf((float) d), gw, 1.0f); text(g, (d > 0 ? "+" : "") + juce::String(d), gx - 7, yOf((float) d), bahn(11), dimGreen, -1); }
		for (const auto& [f, s] : kScale) text(g, s, xOf(posOf(f)), gy + gh + 13, bahn(11), dimGreen, f == 20 ? 1 : f == 20000 ? -1 : 0);
		text(g, "dB", 24, 22, bahn(11), dimGreen); text(g, "Hz", 24, gy + gh + 13, bahn(11), dimGreen);
		const int mode = proc.value("mode");
		{
			const juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(gx, gy, gw, gh).toNearestInt());
			for (size_t k = 0; k < 2; ++k) {
				juce::Path p; for (int i = 0; i < points; ++i) { const float x = xOf((float) i / (points - 1)), y = juce::jmin(gy + gh + 4, yOf(spec[k][(size_t) i])); i ? p.lineTo(x, y) : p.startNewSubPath(x, y); }
				auto q = p; q.lineTo(gx + gw, gy + gh + 5); q.lineTo(gx, gy + gh + 5); q.closeSubPath(); g.setColour(phosphor.withAlpha(k ? .2f : .05f)); g.fillPath(q); g.setColour(phosphor.withAlpha(k ? .7f : .3f)); g.strokePath(p, juce::PathStrokeType(1.2f));
			}
			for (int c = std::abs(shown[0] - shown[1]) > .002f ? 1 : 0; c >= 0; --c) {
				const auto p = curve(mode, shown[(size_t) c]); const C col = c ? colR : colL;
				g.setColour(col.withAlpha(.12f)); g.strokePath(p, juce::PathStrokeType(8, juce::PathStrokeType::curved)); g.setColour(col.withAlpha(.2f)); g.strokePath(p, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved)); g.setColour(col); g.strokePath(p, juce::PathStrokeType(2, juce::PathStrokeType::curved));
			}
		}
		const auto m = marker(); const C white = rgb(0xeafff2); g.setColour(white.withAlpha(.4f)); constexpr float ds[] { 2, 4 };
		g.drawDashedLine({ m.x, gy, m.x, gy + gh }, ds, 2, 1); g.drawDashedLine({ gx, m.y, gx + gw, m.y }, ds, 2, 1);
		for (int c = 1; c >= 0; --c) { const float x = xOf(clip01(shown[(size_t) c])); juce::Path t; t.addTriangle(x - 6, gy + gh, x + 6, gy + gh, x, gy + gh - 9); g.setColour(c ? colR : colL); g.fillPath(t); }
		g.setColour(glass); circ(g, m.x, m.y, 9); g.setColour(white); g.drawEllipse(m.x - 9, m.y - 9, 18, 18, 2.5f); circ(g, m.x, m.y, 3);
		text(g, "L  " + hzText(juce::jmin(1.0f, shown[0])), 592, 30, bahn(14, true), colL, -1); text(g, "R  " + hzText(juce::jmin(1.0f, shown[1])), 592, 48, bahn(14, true), colR, -1); text(g, "RES " + juce::String(juce::roundToInt(clip01(resShown) * 100)) + "%", 592, 66, bahn(14), white, -1);
		if (cexfilter::loopGain(mode, resShown) >= 4) text(g, "SELF-OSCILLATION", 592, 84, bahn(11.5f, true, 1), rgb(0xff8a4a), -1);
	}
};

// ---------------------------------------------------------------- tracciati di LFO e inviluppo
struct FilterEditor::Trace : juce::Component
{
	FilterProcessor& proc; bool lfo;
	Trace(FilterProcessor& p, bool l) : proc(p), lfo(l) { setInterceptsMouseClicks(false, false); setTitle(l ? "LFO" : "Envelope"); }
	void paint(G& g) override
	{
		const float w = (float) getWidth(), h = (float) getHeight(); g.setColour(glass); g.fillRoundedRectangle(getLocalBounds().toFloat(), 4); if (lfo) { g.setColour(phosphor.withAlpha(.2f)); g.fillRect(0.0f, h / 2, w, 1.0f); }
		const int n = lfo ? 200 : FilterProcessor::numBins;
		for (int c = lfo ? 1 : 0; c >= 0; --c) {
			juce::Path p; for (int i = 0; i < n; ++i) { const auto b = proc.history(i); const float x = w - 2 - (float) i * (w - 4) / (float) (n - 1), y = lfo ? h / 2 - b.lfo[c] * h * .42f : h - 3 - clip01(b.env) * (h - 7); i ? p.lineTo(x, y) : p.startNewSubPath(x, y); }
			g.setColour(lfo ? (c ? colR : colL) : phosphor); g.strokePath(p, juce::PathStrokeType(1.5f));
		}
	}
};
// barre a segmenti: cutoff dei due canali, livelli in ingresso e in uscita
struct FilterEditor::Meters : juce::Component
{
	FilterProcessor& proc; bool level;
	Meters(FilterProcessor& p, bool l) : proc(p), level(l) { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override
	{
		for (int c = 0; c < 2; ++c) {
			if (level) { const float v = dbOf(c ? proc.peakOut() : proc.peakIn()); for (int i = 0; i < 28; ++i) { const float d = -48 + (float) i * 54 / 28; g.setColour(v > d ? rgb(d >= 0 ? 0xff5a3a : d > -9 ? 0xffc23a : 0x5fe08e) : offBar); g.fillRect((float) i * 7.2f, (float) c * 14, 5.4f, 9.0f); } }
			else for (int i = 0; i < 24; ++i) { g.setColour((float) i / 24 < proc.cutoffNow(c) ? (c ? colR : colL) : offBar); g.fillRect((float) i * 6.6f, (float) c * 15, 5.0f, 9.0f); }
		}
	}
};

// ---------------------------------------------------------------- manopole
struct FilterEditor::Dial : cex::KnobBase
{
	FilterProcessor& proc; juce::String id; float r, cy; bool big; std::array<float, 2> live { .6f, .6f };
	Dial(FilterProcessor& p, const char* i, float radius) : KnobBase(*p.apvts.getParameter(i)), proc(p), id(i), r(radius), cy(radius + (radius > 40 ? 40.0f : 16.0f)), big(radius > 40) { setTitle(param.getName(64)); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setSize(big ? 216 : 90, (int) (cy + r + 54)); }
	void place(int x, int y) { setTopLeftPosition(x - getWidth() / 2, y - (int) cy); }
	bool hitTest(int x, int y) override { return std::hypot((float) x - (float) getWidth() / 2, (float) y - cy) < r + 6; }
	// i comandi che adesso non agiscono sono sbiaditi
	bool active() const
	{
		auto on = [this](const char* i) { return std::abs(proc.apvts.getRawParameterValue(i)->load()) > .004f; };
		if (id == "rate" || id == "div" || id == "phase") return on("lfocut"); if (id == "attack" || id == "release") return on("envcut") || on("envres"); return true;
	}
	void paint(G& g) override
	{
		const bool act = active(); if (! act) g.beginTransparencyLayer(.45f);
		const float x = (float) getWidth() / 2, y = cy, a = kA0 + kAR * norm(); auto tick = [&](float q, float l, float w) { g.drawLine({ polar(x, y, r + 5, q), polar(x, y, r + 5 + l, q) }, w); };
		g.setColour(ivory);
		if (big) {
			for (int d = 1; d < 5; ++d) for (int i = 1; i < 10; ++i) { const float f = (float) i * std::pow(10.0f, (float) d); if (f >= 20 && f <= 20000) tick(kA0 + kAR * posOf(f), i == 1 ? 11.0f : i == 2 || i == 5 ? 8.0f : 5.0f, i == 1 ? 2.0f : 1.0f); }
			for (const auto& [f, s] : kScale) { const auto p = polar(x, y, r + 26, kA0 + kAR * posOf(f)); text(g, s, p.x, p.y, bahn(12), ivory); }
			for (int c = 1; c >= 0; --c) { const auto p = polar(x, y, r + 2, kA0 + kAR * clip01(live[(size_t) c])); g.setColour(c ? colR : colL); circ(g, p.x, p.y, 3.4f); }
		} else for (int i = 0; i <= 20; ++i) tick(kA0 + kAR * (float) i / 20, i % 5 ? 4.0f : 8.0f, i % 5 ? 1.0f : 1.6f);
		shadow(g, { x - r, y - r, 2 * r, 2 * r }, r, 6, 5, .5f); g.setColour(rgb(0x17181a)); circ(g, x, y, r);
		juce::Path p; for (int i = 0; i < 60; ++i) { const auto q = polar(x, y, r * (i % 2 ? 1.0f : .955f), (float) i * 2 * kPi / 60 + a); i ? p.lineTo(q) : p.startNewSubPath(q); } p.closeSubPath(); g.setGradientFill(lin(x, y - r, x, y + r, { { 0, rgb(0x4b4d50) }, { 1, rgb(0x1b1c1e) } })); g.fillPath(p);
		g.setGradientFill(lin(x - r, y - r, x + r, y + r, { { 0, rgb(0xd8d8d4) }, { .5, rgb(0x9c9c98) }, { 1, rgb(0x6e6e6a) } })); circ(g, x, y, r * .72f);
		g.setColour(rgb(0x17181a)); g.drawLine({ polar(x, y, r * .2f, a), polar(x, y, r * .72f, a) }, 3); g.setColour(ivory); g.drawLine({ polar(x, y, r * .74f, a), polar(x, y, r * .97f, a) }, 3);
		text(g, param.getName(64).toUpperCase(), x, y + r + 22, bahn(12, true, .8f), ivory); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(x - 34, y + r + 32, 68, 18, 2); text(g, param.getText(param.getValue(), 32), x, y + r + 41.5f, bahn(12.5f), phosphor);
		if (! act) g.endTransparencyLayer();
	}
};

// ---------------------------------------------------------------- tasti
namespace {
void drawKey(G& g, juce::Rectangle<float> b, const juce::String& s, bool on, bool lamp)
{
	g.setColour(rgb(0x141516)); g.fillRoundedRectangle(b, 3); const auto c = juce::Rectangle<float>(b.getX() + 2, b.getY() + (on ? 3.0f : 1.0f), b.getWidth() - 4, b.getHeight() - 5);
	g.setGradientFill(on ? lin(0, b.getY(), 0, b.getBottom(), { { 0, rgb(0xc9c6ba) }, { 1, rgb(0xe9e6da) } }) : lin(0, b.getY(), 0, b.getBottom(), { { 0, rgb(0x5b5d60) }, { 1, rgb(0x3b3d40) } })); g.fillRoundedRectangle(c, 2);
	text(g, s, b.getCentreX(), b.getCentreY() + (on ? 1.0f : -1.0f), bahn(12.5f, true), on ? rgb(0x17181a) : lamp ? ivory : ivory.withAlpha(.45f)); if (on) { g.setColour(rgb(0xff7a2a)); circ(g, b.getX() + 7.5f, b.getY() + 8, 2.5f); }
}
}
struct FilterEditor::Key : cex::KeyBase
{
	juce::String lab;
	Key(FilterProcessor& q, const char* i, float v, bool tog, const juce::String& s) : KeyBase(*q.apvts.getParameter(i), v, tog), lab(s) { setTitle(s); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat(), lab, lit(), true); }
};
struct FilterEditor::Snaps : juce::Component, juce::SettableTooltipClient
{
	cex::Snapshots& s;
	Snaps(cex::Snapshots& q) : s(q) { setTitle("Snapshots"); setTooltip("Click: recall, or store in an empty one. Shift+click: store. Alt+click: clear."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		const int i = juce::jlimit(0, 7, (int) (e.position.x / 30)); if (e.mods.isPopupMenu()) return;
		if (e.mods.isAltDown()) s.clear(i); else if (e.mods.isShiftDown() || ! s.isFull(i)) s.store(i); else s.recall(i);
		repaint();
	}
	void paint(G& g) override { for (int i = 0; i < 8; ++i) drawKey(g, { (float) i * 30, 0, 28, 28 }, juce::String(i + 1), i == s.current(), s.isFull(i)); }
};

// ---------------------------------------------------------------- montaggio
FilterEditor::FilterEditor(FilterProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p); put(*screen, 48, 70, 616, 340);
	lfoTrace = std::make_unique<Trace>(p, true); put(*lfoTrace, 296, 474, 124, 62); envTrace = std::make_unique<Trace>(p, false); put(*envTrace, 468, 474, 398, 40);
	cutBars = std::make_unique<Meters>(p, false); put(*cutBars, 992, 97, 160, 26); levelBars = std::make_unique<Meters>(p, true); put(*levelBars, 948, 514, 204, 26);
	snaps = std::make_unique<Snaps>(p.snapshots); put(*snaps, 914, 474, 238, 28);
	auto dial = [this](const char* id, int x, int y, float r) { auto* d = dials.add(new Dial(proc, id, r)); content.addAndMakeVisible(d); d->place(x, y); };
	dial("cutoff", 836, 262, 66); dial("res", 1034, 192, 27); dial("drive", 1034, 320, 27); dial("spread", 1118, 256, 27);
	dial("rate", 104, 588, 26); dial("div", 104, 588, 26); dial("phase", 226, 588, 26); dial("lfocut", 348, 588, 26);
	int i = 0; for (const char* s : { "attack", "release", "envcut", "envres" }) dial(s, 514 + 102 * i++, 578, 26);
	dial("drywet", 972, 592, 26); dial("level", 1092, 592, 26);
	auto key = [&](const char* id, const juce::String& s, int x, int y, int w, int h, float v, bool tog = false) { put(*keys.add(new Key(proc, id, v, tog, s)), x, y, w, h); };
	i = 0; for (const char* s : { "BP2", "LP2", "LP4", "Moog" }) { key("mode", s, 712 + i * 62, 86, 58, 30, (float) i); ++i; }
	i = 0; for (const char* s : { "Sine", "Tri", "S&H" }) { key("shape", s, 52 + i * 56, 474, 52, 28, (float) i); ++i; }
	key("sync", "Sync", 228, 474, 56, 28, 1, true);
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
FilterEditor::~FilterEditor() { stopTimer(); }
void FilterEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void FilterEditor::timerCallback()
{
	screen->advance(); for (juce::Component* c : { (juce::Component*) lfoTrace.get(), (juce::Component*) envTrace.get(), (juce::Component*) cutBars.get(), (juce::Component*) levelBars.get(), (juce::Component*) snaps.get() }) c->repaint();
	const bool sync = proc.value("sync") == 1;
	for (auto* d : dials) {
		if (d->id == "rate") d->setVisible(! sync); else if (d->id == "div") d->setVisible(sync);
		if (d->big) { d->live = { proc.cutoffNow(0), proc.cutoffNow(1) }; d->repaint(); }
		else if (const float a = d->active() ? 1.0f : 0.0f; a != d->live[0]) { d->live[0] = a; d->repaint(); }
	}
}
