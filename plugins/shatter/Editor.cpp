#include "Editor.h"

using namespace cex::panel; using namespace cexsh; using S = juce::String; using P = ShatterProcessor;
namespace {
const C kTime = rgb(0xffb347), kLevel = rgb(0x62c8ff), kTone = rgb(0xc9a2ff);
const C kCol[kLanes] { kTime, kTime, kTime, kTime, kTime, kLevel, kLevel, kTone, kTone, kTone, rgb(0xe9e6da) };
constexpr int kOrder[kLanes] { kRandom, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };             // Random sta in alto: sceglie per tutti
constexpr float X0 = 112, XW = 1026, Y0 = 94, RH = 21.6f;                         // la griglia dello schermo, 13 righe
juce::Font f(float px, bool b = false) { return bahn(px, b); }
void whole(juce::RangedAudioParameter& p, float real) { p.beginChangeGesture(); p.setValueNotifyingHost(p.convertTo0to1(real)); p.endChangeGesture(); }
float dice() { return juce::Random::getSystemRandom().nextFloat(); }
}

// ---------------------------------------------------------------- lamiera
struct ShatterEditor::Plate : juce::Component
{
	Plate() { setInterceptsMouseClicks(false, false); setOpaque(true); setBufferedToImage(true); }
	void paint(G& g) override
	{
		background(g, "SHATTER", "ten effects that break the sound in time"); bezel(g, 342, 1128);
		frame(g, 36, 414, 470, 280, "EFFECT"); frame(g, 516, 414, 186, 280, "PUNCH"); frame(g, 712, 414, 262, 280, "SCENES"); frame(g, 984, 414, 180, 280, S::fromUTF8("CLOCK \xc2\xb7 OUTPUT"));
		text(g, "hold: the effect plays at once", 609, 638, f(11), faint); text(g, "scene changes", 720, 648, f(11), faint, 1); text(g, S::fromUTF8("notes C1\xe2\x80\x93" "D\xe2\x99\xaf" "2 choose the scene"), 843, 677, f(11), faint);
		text(g, "Steps", 994, 442, f(11.5f), faint, 1); text(g, "of", 1080, 442, f(11.5f), faint); text(g, "In", 994, 652, f(11.5f), faint, 1); text(g, "Out", 994, 672, f(11.5f), faint, 1);
	}
};

// ---------------------------------------------------------------- schermo
struct ShatterEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	P& proc; ShatterEditor& ed; S message; juce::uint32 until = 0;
	Screen(P& p, ShatterEditor& e) : proc(p), ed(e) { setTitle("Stage scope"); }
	int steps() const { return juce::jlimit(1, kSteps, proc.whole("steps")); }
	static float rowY(int r) { return Y0 + (float) r * RH; }
	int cellAt(float x) const { return juce::jlimit(0, steps() - 1, (int) std::floor((x - X0) / XW * (float) steps())); }

	// un'onda: rettangoli raccolti per colore, cosi' il disegno resta leggero
	template <typename Pick> void wave(G& g, int row, float y, float h, Pick&& colour) const
	{
		const auto& w = proc.shown.wave[(size_t) row]; juce::RectangleList<float> part; C now; bool any = false; constexpr int n = 513;
		for (int i = 0; i < n; ++i) {
			const int a = i * P::kBins / n, b = juce::jmax(a + 1, (i + 1) * P::kBins / n); float v = 0; int m = 0; for (int k = a; k < b; ++k) { v = juce::jmax(v, w[(size_t) k].load(std::memory_order_relaxed)); m |= proc.shown.active[(size_t) k].load(std::memory_order_relaxed); }
			const C c = colour(m); if (any && c != now) { g.setColour(now); g.fillRectList(part); part.clear(); } now = c; any = true; const float q = juce::jmax(.5f, juce::jmin(1.0f, v) * h / 2); part.addWithoutMerging({ X0 + (float) i * 2, y + h / 2 - q, 2, 2 * q });
		}
		g.setColour(now); g.fillRectList(part);
	}
	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(-48, -66)); const int s = proc.scene(), sel = proc.effect(), n = steps(), solo = proc.solo; const float cw = XW / (float) n; const double cyc = proc.shown.running ? proc.shown.cycle.load() : 0, seed = proc.whole("seed"), chance = proc.value("chance");
		text(g, "stage scope", 60, 81, f(14, true), phosphor, 1); text(g, "the sound after each effect, from top to bottom: a block changes its own row and everything below", 170, 81, f(11.5f), dimGreen, 1);
		{ S t = message; if (t.isEmpty()) { for (int k = 0; k < kEffects; ++k) if (proc.shown.level[(size_t) k] > .5f) t << (t.isEmpty() ? "now: " : " + ") << kLaneNames[k]; if (t.isEmpty()) t = "now: the sound as it comes in"; if (proc.shown.running && proc.shown.scene != s) t = "scene " + S(proc.shown.scene + 1) + " > " + S(s + 1); } text(g, t, 1140, 81, f(12, true), message.isNotEmpty() ? colL : phosphor, -1); }
		for (int i = 0; i <= n; ++i) { g.setColour(i % 4 ? fineGrid : strongGrid); g.fillRect(X0 + (float) i * cw, Y0, 1.0f, RH * 13); }
		text(g, "Input", 104, rowY(0) + RH / 2, f(11), phosphor, -1); wave(g, 0, rowY(0), RH - 1, [](int) { return phosphor.withAlpha(.75f); });
		for (int r = 0; r < kLanes; ++r) {
			const int l = kOrder[r]; const float y = rowY(r + 1); const bool off = solo >= 0 && solo != l && l < kEffects; const C c = kCol[l];
			if (l == sel) { g.setColour(c.withAlpha(.07f)); g.fillRect(X0, y, XW, RH - 1.5f); } text(g, kLaneNames[l], 104, y + RH / 2, f(11, l == sel), off ? rgb(0x446655) : l == sel ? c : c.withAlpha(.75f), -1);
			for (int i = 0; i < n; ++i) if (proc.bank.cell(s, l, i) == 1) {
				int from; const int len = juce::jmin(proc.bank.span(s, l, i, from), n - i); const juce::Rectangle<float> b(X0 + (float) i * cw + 1.5f, y + .5f, (float) len * cw - 3.5f, RH - 2.5f); const bool on = plays(l, cyc, i, seed, chance) && ! off;       // Chance: in questo giro il blocco tace
				g.setColour(c.withAlpha(on ? .24f : .07f)); g.fillRect(b); g.setColour(c.withAlpha(on ? .95f : .35f)); g.drawRect(b, 1.2f);
				if (l == kRandom) { const int k = on ? chosen(proc.bank, s, cyc, i, seed) : -1; const S name = k < 0 ? S("none") : S(kLaneNames[k]); text(g, b.getWidth() > 54 ? S::fromUTF8("\xe2\x86\x92 ") + name : name, b.getCentreX(), y + RH / 2, f(10.5f, true), c.withAlpha(on ? 1.0f : .5f)); }
			}
			if (l < kEffects) wave(g, l + 1, y, RH - 1.5f, [l, c](int m) { return m >> l & 1 ? c : phosphor.withAlpha(.22f); }); else { g.setColour(phosphor.withAlpha(.2f)); g.fillRect(X0, y + RH - 1.5f, XW, 1.0f); }
		}
		text(g, "Output", 104, rowY(12) + RH / 2, f(11, true), marker, -1); wave(g, P::kRows - 1, rowY(12), RH + 3, [](int m) { for (int k = kEffects - 1; k >= 0; --k) if (m >> k & 1) return kCol[k]; return marker.withAlpha(.8f); });
		g.setColour(marker); g.fillRect(X0 + (float) (proc.shown.pos / n) * XW - 1, Y0, 2.0f, RH * 13 + 2);
	}

	// ---- mouse: disegnare i blocchi
	int lane = -1, start = 0; bool erase = false;
	juce::Point<float> at(const juce::MouseEvent& e) const { return e.position + juce::Point<float>(48, 66); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		lane = -1; if (e.mods.isPopupMenu()) return; const auto p = at(e); const int r = (int) std::floor((p.y - Y0) / RH) - 1; if (r < 0 || r >= kLanes) return; const int l = kOrder[r]; ed.select(l); if (p.x < X0 || p.x > X0 + XW) return;
		proc.keep(); lane = l; start = cellAt(p.x); const int s = proc.scene(); erase = proc.bank.cell(s, l, start) != 0; proc.bank.setCell(s, l, start, erase ? 0 : 1); repaint();
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (lane < 0) return; const int i = cellAt(at(e).x), s = proc.scene(); if (erase) { if (proc.bank.cell(s, lane, i)) proc.bank.setCell(s, lane, i, 0); } else for (int k = start + 1; k <= i; ++k) if (! proc.bank.cell(s, lane, k)) proc.bank.setCell(s, lane, k, 2); repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { lane = -1; }
	void mouseMove(const juce::MouseEvent& e) override { const auto p = at(e); setTooltip(p.y < Y0 + RH || p.y > Y0 + RH * 12 ? S() : p.x < X0 ? S("Click: select the effect") : S("Click: add or remove a step. Drag to the right: a longer block")); }
};

// ---------------------------------------------------------------- manopole
struct ShatterEditor::FxDial : cex::panel::Dial
{
	P& proc; int n; FxDial(P& p, int i) : cex::panel::Dial(*p.apvts.getParameter("q" + S(i)), "", 15), proc(p), n(i) { window = 56; namePx = 10.5f; valuePx = 11; }
	S name() const override { const int l = proc.effect(); constexpr const char* rest[] { "Filter", "Pan", "Volume", "Mix" }; return l == kRandom ? kLaneNames[n] : n < 4 ? kValueNames[l][n] : rest[n - 4]; }
	S shown() const override { return proc.text(proc.effect(), n, norm()); }
	void mouseDoubleClick(const juce::MouseEvent&) override { whole(param, startValue(proc.effect(), n)); }
};
// gli ultimi due pesi di Random: non hanno un parametro
struct ShatterEditor::Weight : juce::Component, juce::SettableTooltipClient
{
	P& proc; int n; float last = 0, seen = -1; bool dragging = false; Weight(P& p, int i) : proc(p), n(i) { setTitle(kLaneNames[i]); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setSize(104, 118); }
	void place(int x, int y) { setTopLeftPosition(x - 52, y - 31); } float get() const { return proc.bank.value(proc.scene(), kRandom, n); } void set(float v) { proc.bank.setValue(proc.scene(), kRandom, n, v); refresh(); } void refresh() { if (get() != seen) { seen = get(); repaint(); } }
	bool hitTest(int x, int y) override { return std::hypot((float) x - 52, (float) y - 31) < 21; }
	void mouseDown(const juce::MouseEvent& e) override { dragging = ! e.mods.isPopupMenu(); last = e.position.y; } void mouseUp(const juce::MouseEvent&) override { dragging = false; } void mouseDoubleClick(const juce::MouseEvent&) override { set(.5f); }
	void mouseDrag(const juce::MouseEvent& e) override { if (dragging) set(get() + (last - e.position.y) / (e.mods.isShiftDown() ? 1400.0f : 180.0f)); last = e.position.y; }
	void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (! dragging) set(get() + (w.isReversed ? -w.deltaY : w.deltaY) * .08f); }
	void paint(G& g) override
	{
		const float a = kA0 + kAR * get(); g.setColour(ivory); for (int i = 0; i <= 20; ++i) { const float q = kA0 + kAR * (float) i / 20; g.drawLine({ polar(52, 31, 20, q), polar(52, 31, i % 5 ? 24.0f : 28.0f, q) }, i % 5 ? 1.0f : 1.6f); }
		knobCap(g, 52, 31, 15, a); text(g, S(kLaneNames[n]).toUpperCase(), 52, 68, bahn(10.5f, true, .8f), ivory); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(24, 78, 56, 18, 2); text(g, S(juce::roundToInt(get() * 100)) + "%", 52, 87.5f, bahn(11), phosphor);
	}
};

// ---------------------------------------------------------------- tasti
struct ShatterEditor::Button : juce::Component, juce::SettableTooltipClient
{
	S lab; std::function<void()> go; std::function<bool()> lit; bool seen = false;
	Button(const S& s, std::function<void()> q, const S& tip) : lab(s), go(std::move(q)) { setTitle(s); setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { if (const bool on = lit && lit(); on != seen) { seen = on; repaint(); } } void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { go(); refresh(); } }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat(), lab, lit && lit(), true, 12); }
};
struct ShatterEditor::EffectKey : cex::panel::Key
{
	int n; ShatterEditor& ed; EffectKey(P& p, int i, ShatterEditor& e) : cex::panel::Key(*p.apvts.getParameter("effect"), "effect", (float) i, false, kLaneNames[i]), n(i), ed(e) {}
	void mouseDown(const juce::MouseEvent& e) override { cex::panel::Key::mouseDown(e); if (! e.mods.isPopupMenu()) ed.select(n); }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat().withHeight(25), lab, lit(), true, 12); g.setColour(kCol[n]); g.fillRect(4, 26, getWidth() - 8, 2); }
};
// tiene l'effetto acceso finche' il tasto del mouse resta giu'
struct ShatterEditor::Punch : cex::ParamControl
{
	P& proc; int n; bool down = false; float glow = 0; Punch(P& p, int i) : ParamControl(*p.apvts.getParameter("punch" + S(i))), proc(p), n(i) { setTitle("Punch " + S(kLaneNames[i])); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	~Punch() override { release(); } void release() { if (down) { down = false; attach.setValueAsPartOfGesture(0); attach.endGesture(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (hostMenu(e)) return; down = true; attach.beginGesture(); attach.setValueAsPartOfGesture(1); } void mouseUp(const juce::MouseEvent&) override { release(); }
	void refresh() { if (const float v = proc.shown.level[(size_t) n]; std::abs(v - glow) > .05f) { glow = v; repaint(); } }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat().withHeight(33), kLaneNames[n], norm() > .5f); g.setColour(kCol[n].withAlpha(.35f + .65f * clip01(glow))); g.fillRect(4.0f, glow > .5f ? 33.5f : 34.0f, (float) getWidth() - 8, glow > .5f ? 3.0f : 2.0f); }
};
struct ShatterEditor::SceneKey : cex::panel::Key
{
	P& proc; int n, seen = -1; SceneKey(P& p, int i) : cex::panel::Key(*p.apvts.getParameter("scene"), "scene", (float) (i + 1), false, S(i + 1)), proc(p), n(i) { setTitle("Scene " + S(i + 1)); setTooltip("MIDI note " + S(P::kNote + i)); }
	int state() const { return (proc.bank.used(n) ? 1 : 0) + (proc.shown.running && proc.shown.scene == n ? 2 : 0); } void refresh() { if (const int s = state(); s != seen) { seen = s; repaint(); } }
	void paint(G& g) override { cex::panel::Key::paint(g); const int s = state(); if (s & 1 && ! lit()) { g.setColour(phosphor); circ(g, (float) getWidth() - 6, 6, 2); } if (s & 2) { g.setColour(phosphor); g.fillRect(6, getHeight() - 5, getWidth() - 12, 2); } }
};
struct ShatterEditor::Selector : cex::ParamControl
{
	Selector(juce::RangedAudioParameter& p) : ParamControl(p) { setTitle(p.getName(64)); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void move(int d) { const int n = param.getNumSteps(), i = juce::roundToInt(value()); attach.setValueAsCompleteGesture((float) ((i + d + n) % n)); }
	void mouseDown(const juce::MouseEvent& e) override { if (! hostMenu(e)) move(e.position.x < 22 ? -1 : 1); }
	void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const float d = w.isReversed ? -w.deltaY : w.deltaY; const int i = juce::roundToInt(value()) + (d > 0 ? 1 : -1); if (d != 0 && i >= 0 && i < param.getNumSteps()) attach.setValueAsCompleteGesture((float) i); }
	void paint(G& g) override { const float w = (float) getWidth(); lcd(g, getLocalBounds().toFloat()); text(g, param.getCurrentValueAsText(), w / 2, 12.5f, f(12, true), phosphor); text(g, S::fromUTF8("\xe2\x80\xb9"), 10, 11.5f, f(15, true), phosphor); text(g, S::fromUTF8("\xe2\x80\xba"), w - 10, 11.5f, f(15, true), phosphor); }
};
struct ShatterEditor::Number : cex::KnobBase
{
	Number(juce::RangedAudioParameter& p) : KnobBase(p) { setTitle(p.getName(64)); setTooltip("Drag up or down"); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
	void paint(G& g) override { lcd(g, getLocalBounds().toFloat()); text(g, param.getCurrentValueAsText(), (float) getWidth() / 2, 12.5f, f(12, true), phosphor); }
};
struct ShatterEditor::Levels : juce::Component
{
	P& proc; float a = 0, b = 0; Levels(P& p) : proc(p) { setInterceptsMouseClicks(false, false); } void refresh() { const float x = proc.shown.in, y = proc.shown.out; if (std::abs(x - a) > .002f || std::abs(y - b) > .002f) { a = x; b = y; repaint(); } }
	void paint(G& g) override { levelBar(g, 0, 1, a, 5.8f, 23); levelBar(g, 0, 21, b, 5.8f, 23); }
};

// ---------------------------------------------------------------- montaggio
ShatterEditor::ShatterEditor(P& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H); auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p, *this); put(*screen, 48, 66, 1104, 318);
	auto btn = [&](const S& s, int x, int y, int w, int h, std::function<void()> go, const S& tip) { auto* b = buttons.add(new Button(s, std::move(go), tip)); put(*b, x, y, w, h); return b; };
	auto key = [&](const char* id, const S& s, int x, int y, int w, int h, float v, bool tog, const char* tip) { auto* k = keys.add(new cex::panel::Key(*p.apvts.getParameter(id), id, v, tog, s)); k->setTooltip(tip); put(*k, x, y, w, h); };
	auto dial = [&](const char* id, int x, int y, float w, const char* tip) { auto* d = dials.add(new cex::panel::Dial(*p.apvts.getParameter(id), id, 15)); d->window = w; d->namePx = 10.5f; d->valuePx = 11; d->setTooltip(tip); content.addAndMakeVisible(d); d->place(x, y); };
	// effetto
	for (int i = 0; i < kLanes; ++i) put(*effects.add(new EffectKey(p, i, *this)), 44 + i % 6 * 76, 428 + i / 6 * 32, 73, 29);
	btn("S", 424, 460, 23, 25, [this] { const int l = proc.effect(); proc.solo = proc.solo == l || l == kRandom ? -1 : l; say(proc.solo < 0 ? S("solo off") : "only " + S(kLaneNames[proc.solo])); }, "Solo: hear only this effect")->lit = [this] { return proc.solo >= 0 && proc.solo == proc.effect(); };
	btn("R", 449, 460, 23, 25, [this] { const int l = proc.effect(); proc.keep(); proc.bank.randomValues(proc.scene(), l, dice); proc.sync(); say("random " + S(kLaneNames[l])); }, "New random values for this effect");
	btn("M", 474, 460, 23, 25, [this] { const int l = proc.effect(); proc.keep(); proc.bank.nudgeValues(proc.scene(), l, dice); proc.sync(); say("small changes to " + S(kLaneNames[l])); }, "Small changes to the values of this effect");
	for (int i = 0; i < 8; ++i) content.addAndMakeVisible(values.add(new FxDial(p, i))); for (int i = 8; i < 10; ++i) { auto* w = weights.add(new Weight(p, i)); content.addChildComponent(w); w->place(90 + (i - 5) * 91, 620); }
	// punch
	for (int k = 0; k < kEffects; ++k) put(*punches.add(new Punch(p, k)), 524 + k % 2 * 87, 429 + k / 2 * 40, 83, 37);
	key("pattern", "Pattern", 524, 652, 170, 30, 1, true, "Off: only the Punch keys play");
	// scene
	for (int i = 0; i < kScenes; ++i) put(*scenes.add(new SceneKey(p, i)), 720 + i % 8 * 31, 429 + i / 8 * 30, 30, 27);
	btn("Rand", 720, 494, 60, 26, [this] { proc.keep(); proc.bank.random(proc.scene(), dice); proc.sync(); say("new scene"); }, "New blocks and values for the scene");
	btn("Mutate", 782, 494, 60, 26, [this] { proc.keep(); proc.bank.mutate(proc.scene(), dice); proc.sync(); say("small changes"); }, "A few blocks and small value changes");
	btn("Clear", 844, 494, 60, 26, [this] { proc.keep(); proc.bank.clear(proc.scene()); say("empty"); }, "Remove every block, keep the values");
	btn("Undo", 906, 494, 60, 26, [this] { say(proc.undo() ? "undone" : "nothing to undo"); }, "Go back before the last edit of the scene; again: redo");
	dial("chance", 750, 554, 54, "How often a block plays"); dial("chaos", 812, 554, 54, "Different values at every block"); dial("filter", 874, 554, 54, "Low-pass filter after all the effects"); dial("mix", 936, 554, 54, "Dry and wet");
	put(*selectors.add(new Selector(*p.apvts.getParameter("quantize"))), 800, 636, 82, 24); selectors.getLast()->setTooltip("When a new scene starts, while the DAW plays");
	{ auto* k = btn("Latch", 886, 635, 80, 26, [this] { whole(*proc.apvts.getParameter("trigger"), proc.whole("trigger") ? 0.0f : 1.0f); }, "Gate: the pattern plays only while a note is held"); k->lit = [this] { return proc.whole("trigger") > 0; }; }
	// orologio e uscita
	steps = std::make_unique<Number>(*p.apvts.getParameter("steps")); put(*steps, 1034, 430, 34, 24); put(*selectors.add(new Selector(*p.apvts.getParameter("rate"))), 1092, 430, 64, 24); selectors.getLast()->setTooltip("Length of a step");
	key("loop", "Loop", 992, 464, 80, 26, 1, true, "Off: a new scene plays once"); btn("Reset", 1076, 464, 80, 26, [this] { proc.reset(); say("from step 1"); }, "Start again from step 1, at the next step");
	dial("seed", 1032, 526, 60, "Another series for Random, Chance and Chaos"); dial("level", 1116, 526, 60, ""); levels = std::make_unique<Levels>(p); put(*levels, 1022, 647, 136, 32);
	timerCallback(); const int w = p.editorWidth; setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440); setSize(w, w * H / W); startTimerHz(30);
}
ShatterEditor::~ShatterEditor() { stopTimer(); }
void ShatterEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void ShatterEditor::say(const S& s) { screen->message = s; screen->until = juce::Time::getMillisecondCounter() + 2000; screen->repaint(); }
void ShatterEditor::select(int l) { if (l != proc.effect()) whole(*proc.apvts.getParameter("effect"), (float) l); proc.sync(); arrange(); }
// Random ha dieci pesi in due file da cinque, gli altri effetti otto valori in due file da quattro
void ShatterEditor::arrange()
{
	const int l = proc.effect(); if (l == laidOut) return; laidOut = l; const bool r = l == kRandom;
	for (int i = 0; i < 8; ++i) { if (r) values[i]->place(90 + i % 5 * 91, i < 5 ? 522 : 620); else values[i]->place(104 + i % 4 * 112, i < 4 ? 522 : 620); values[i]->setTooltip(r ? S("How often Random chooses this effect") : S()); values[i]->repaint(); } for (auto* w : weights) w->setVisible(r);
}
void ShatterEditor::timerCallback()
{
	if (screen->message.isNotEmpty() && juce::Time::getMillisecondCounter() > screen->until) screen->message.clear(); arrange(); screen->repaint(); levels->refresh(); for (auto* k : punches) k->refresh(); for (auto* k : scenes) k->refresh(); for (auto* w : weights) w->refresh();
	for (auto* b : buttons) { if (b->lab == "Latch" || b->lab == "Gate") { const S s = proc.whole("trigger") ? "Gate" : "Latch"; if (s != b->lab) { b->lab = s; b->repaint(); } } b->refresh(); }
}
