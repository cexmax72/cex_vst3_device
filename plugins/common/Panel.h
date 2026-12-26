// Test Instrument: i pezzi del pannello da laboratorio, comuni a tutti i plug-in
#pragma once
#include "Controls.h"
#include "Snapshots.h"

namespace cex::panel {
using namespace cex::draw;
constexpr int W = 1200, H = 720;
constexpr float kPi = juce::MathConstants<float>::pi, kA0 = 0.75f * kPi, kAR = 1.5f * kPi;
inline const C ivory = rgb(0xe9e6da), faint = rgb(0xa9a798), phosphor = rgb(0x7dffb0), dimGreen = rgb(0x6fae8c), glass = rgb(0x07130d), marker = rgb(0xeafff2),
	colL = rgb(0xffb347), colR = rgb(0x62c8ff), offBar = rgb(0x1f2123), fineGrid = rgb(0x7dffb0, .09f), strongGrid = rgb(0x7dffb0, .26f);
inline juce::Point<float> polar(float x, float y, float r, float a) { return { x + std::cos(a) * r, y + std::sin(a) * r }; }
inline float clip01(float v) { return juce::jlimit(0.0f, 1.0f, v); }
inline float dbOf(float v) { return 20.0f * std::log10(juce::jmax(v, 1.0e-6f)); }

// ---- parti fisse
inline void background(G& g, const juce::String& name, const juce::String& sub)
{
	g.setGradientFill(lin(0, 0, 0, H, { { 0, rgb(0x3f4347) }, { 1, rgb(0x303337) } })); g.fillAll();
	for (int i = 0; i < 180; ++i) { g.setColour(rgb(0xffffff, .008f + .008f * std::sin((float) i * 5.7f))); g.fillRect(0, i * 4, W, 1); }
	for (const auto& p : { juce::Point<float>(16, 16), { 1184, 16 }, { 16, 704 }, { 1184, 704 } }) { g.setColour(rgb(0x8d8f90)); circ(g, p.x, p.y, 7); g.setColour(rgb(0x3a3c3e)); g.drawLine(p.x - 4, p.y - 3, p.x + 4, p.y + 3, 2); }
	const auto f = bahn(15, false, 2); text(g, "CEX", 40, 34, bahn(15, true, 2), ivory, 1); text(g, name, 82, 34, f, ivory, 1); text(g, sub, 100 + juce::GlyphArrangement::getStringWidth(f, name), 34, bahn(13), faint, 1);
}
inline void frame(G& g, float x, float y, float w, float h, const juce::String& s)
{
	const auto f = bahn(12.5f, true, 1.5f); g.setColour(ivory.withAlpha(.55f)); g.drawRoundedRectangle(x, y, w, h, 5, 1.3f);
	g.setColour(rgb(y < 100 ? 0x3e4246 : 0x363a3e)); g.fillRect(x + 14, y - 8, juce::GlyphArrangement::getStringWidth(f, s) + 14, 16.0f); text(g, s, x + 21, y + .5f, f, ivory, 1);
}
// la cornice dello schermo grande, alta h
inline void bezel(G& g, float h, float w = 640) { g.setColour(rgb(0x1a1b1d)); g.fillRoundedRectangle(36, 54, w, h, 14); g.setColour(glass); g.fillRoundedRectangle(48, 66, w - 24, h - 24, 8); }
inline void lcd(G& g, juce::Rectangle<float> r) { g.setColour(glass); g.fillRoundedRectangle(r, 4); }
// barra a 28 segmenti da -48 a +6 dB
inline void levelBar(G& g, float x, float y, float peak, float step = 7.2f, int n = 28)
{
	const float v = dbOf(peak);
	for (int i = 0; i < n; ++i) { const float d = -48 + (float) i * 54 / (float) n; g.setColour(v > d ? rgb(d >= 0 ? 0xff5a3a : d > -9 ? 0xffc23a : 0x5fe08e) : offBar); g.fillRect(x + (float) i * step, y, step * .75f, 9.0f); }
}
inline void glowLine(G& g, const juce::Path& p, C c, float w = 2)
{
	const auto j = juce::PathStrokeType::curved; g.setColour(c.withAlpha(.12f)); g.strokePath(p, juce::PathStrokeType(w * 4, j)); g.setColour(c.withAlpha(.2f)); g.strokePath(p, juce::PathStrokeType(w * 2.2f, j)); g.setColour(c); g.strokePath(p, juce::PathStrokeType(w, j));
}
inline void node(G& g, float x, float y) { g.setColour(glass); circ(g, x, y, 9); g.setColour(marker); g.drawEllipse(x - 9, y - 9, 18, 18, 2.5f); circ(g, x, y, 3); }
inline void dashed(G& g, float x0, float y0, float x1, float y1, C c, float on = 2, float off = 4) { const float ds[] { on, off }; g.setColour(c); g.drawDashedLine({ x0, y0, x1, y1 }, ds, 2, 1); }

// il cappuccio zigrinato, girato all'angolo a
inline void knobCap(G& g, float x, float y, float r, float a)
{
	shadow(g, { x - r, y - r, 2 * r, 2 * r }, r, 6, 5, .5f); g.setColour(rgb(0x17181a)); circ(g, x, y, r);
	juce::Path p; for (int i = 0; i < 60; ++i) { const auto q = polar(x, y, r * (i % 2 ? 1.0f : .955f), (float) i * 2 * kPi / 60 + a); i ? p.lineTo(q) : p.startNewSubPath(q); } p.closeSubPath(); g.setGradientFill(lin(x, y - r, x, y + r, { { 0, rgb(0x4b4d50) }, { 1, rgb(0x1b1c1e) } })); g.fillPath(p);
	g.setGradientFill(lin(x - r, y - r, x + r, y + r, { { 0, rgb(0xd8d8d4) }, { .5, rgb(0x9c9c98) }, { 1, rgb(0x6e6e6a) } })); circ(g, x, y, r * .72f);
	g.setColour(rgb(0x17181a)); g.drawLine({ polar(x, y, r * .2f, a), polar(x, y, r * .72f, a) }, 3); g.setColour(ivory); g.drawLine({ polar(x, y, r * .74f, a), polar(x, y, r * .97f, a) }, 3);
}

// ---- manopola: piccola con venti tacche, grande con la scala incisa
struct Dial : cex::KnobBase
{
	struct Mark { float u; juce::String label; float len = 5, width = 1; };
	struct Dot { float u; C colour; };
	juce::String id; float r, cy, window = 74, namePx = 12, valuePx = 12.5f; bool big; std::vector<Mark> marks; std::vector<Dot> dots;
	Dial(juce::RangedAudioParameter& p, const char* i, float radius) : KnobBase(p), id(i), r(radius), cy(radius + (radius > 40 ? 40.0f : 16.0f)), big(radius > 40)
	{
		setTitle(param.getName(64)); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setSize(big ? 216 : 104, (int) (cy + r + 72));
	}
	void place(int x, int y) { setTopLeftPosition(x - getWidth() / 2, y - (int) cy); }
	bool hitTest(int x, int y) override { return std::hypot((float) x - (float) getWidth() / 2, (float) y - cy) < r + 6; }
	virtual juce::String name() const { return param.getName(64); }
	virtual juce::String shown() const { return param.getText(param.getValue(), 32); }
	virtual juce::String role() const { return {}; }
	virtual bool active() const { return true; }           // i comandi che adesso non agiscono sono sbiaditi
	void paint(G& g) override
	{
		const bool act = active(); if (! act) g.beginTransparencyLayer(.45f);
		const float x = (float) getWidth() / 2, y = cy, a = kA0 + kAR * norm(); auto tick = [&](float q, float l, float w) { g.drawLine({ polar(x, y, r + 5, q), polar(x, y, r + 5 + l, q) }, w); };
		g.setColour(ivory);
		if (marks.empty()) for (int i = 0; i <= 20; ++i) tick(kA0 + kAR * (float) i / 20, i % 5 ? 4.0f : 8.0f, i % 5 ? 1.0f : 1.6f);
		for (const auto& m : marks) { tick(kA0 + kAR * m.u, m.len, m.width); if (m.label.isNotEmpty()) { const auto p = polar(x, y, r + 26, kA0 + kAR * m.u); text(g, m.label, p.x, p.y, bahn(12), ivory); } }
		for (const auto& d : dots) { const auto p = polar(x, y, r + 2, kA0 + kAR * clip01(d.u)); g.setColour(d.colour); circ(g, p.x, p.y, 3.4f); }
		knobCap(g, x, y, r, a);
		text(g, name().toUpperCase(), x, y + r + 22, bahn(namePx, true, .8f), ivory); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(x - window / 2, y + r + 32, window, 18, 2); text(g, shown(), x, y + r + 41.5f, bahn(valuePx), phosphor);
		if (const auto s = role(); s.isNotEmpty()) text(g, s, x, y + r + 60, bahn(12), faint);
		if (! act) g.endTransparencyLayer();
	}
};

// ---- tasti
inline void drawKey(G& g, juce::Rectangle<float> b, const juce::String& s, bool on, bool lamp = true, float px = 12.5f)
{
	const bool dot = b.getWidth() > 22;
	g.setColour(rgb(0x141516)); g.fillRoundedRectangle(b, 3); const auto c = juce::Rectangle<float>(b.getX() + 2, b.getY() + (on ? 3.0f : 1.0f), b.getWidth() - 4, b.getHeight() - 5);
	g.setGradientFill(on ? lin(0, b.getY(), 0, b.getBottom(), { { 0, rgb(0xc9c6ba) }, { 1, rgb(0xe9e6da) } }) : lin(0, b.getY(), 0, b.getBottom(), { { 0, rgb(0x5b5d60) }, { 1, rgb(0x3b3d40) } })); g.fillRoundedRectangle(c, 2);
	text(g, s, b.getCentreX(), b.getCentreY() + (on ? 1.0f : -1.0f), bahn(px, true), on ? rgb(0x17181a) : lamp ? ivory : ivory.withAlpha(.45f)); if (on && dot) { g.setColour(rgb(0xff7a2a)); circ(g, b.getX() + 7.5f, b.getY() + 8, 2.5f); }
}
struct Key : cex::KeyBase
{
	juce::String lab, id; float px = 12.5f;
	Key(juce::RangedAudioParameter& p, const char* i, float v, bool tog, const juce::String& s) : KeyBase(p, v, tog), lab(s), id(i) { setTitle(s); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	virtual bool active() const { return true; }
	void paint(G& g) override { const bool act = active(); if (! act) g.beginTransparencyLayer(.4f); drawKey(g, getLocalBounds().toFloat(), lab, lit(), true, px); if (! act) g.endTransparencyLayer(); }
};
// gli otto snapshot in fila: 238 x 28, o piu' stretti
struct Snaps : juce::Component, juce::SettableTooltipClient
{
	cex::Snapshots& s; float step, keyW;
	Snaps(cex::Snapshots& q, float pitch = 30, float width = 28) : s(q), step(pitch), keyW(width) { setTitle("Snapshots"); setTooltip("Click: recall, or store in an empty one. Shift+click: store. Alt+click: clear."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		const int i = juce::jlimit(0, 7, (int) (e.position.x / step)); if (e.mods.isPopupMenu()) return;
		if (e.mods.isAltDown()) s.clear(i); else if (e.mods.isShiftDown() || ! s.isFull(i)) s.store(i); else s.recall(i);
		repaint();
	}
	void paint(G& g) override { for (int i = 0; i < 8; ++i) drawKey(g, { (float) i * step, 0, keyW, 28 }, juce::String(i + 1), i == s.current(), s.isFull(i)); }
};
}
