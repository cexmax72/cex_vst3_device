#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using View = TableOscProcessor::View; using cexmod::kSources; using cextab::kDests;

namespace {
const C cEnv = rgb(0xffb347), cLfo = rgb(0x62c8ff), cA = rgb(0xff86c8), cB = rgb(0xb9a2ff), offWhite = rgb(0xe9e6da), g1 = rgb(0x7dffb0, .09f), g2 = rgb(0x7dffb0, .26f);
const C kVoiceTint[] { rgb(0x7dffb0), rgb(0xeafff2), rgb(0xc8ff7d), rgb(0x7dffe8), rgb(0xa8ffd0), rgb(0xfff2a8), rgb(0x9fe0c0), rgb(0xd8f0ff) }, kOut[] { rgb(0xffb347), rgb(0x7dffb0), rgb(0xb9a2ff), rgb(0x62c8ff) };
const char* const kDestLabel[] { "Position", "Amount", "Ratio", "Detune", "Width", "Pitch", "Wave", "Sub", "Level" }; const char* const kDestParam[] { "position", "amount", "ratio", "detune", "width", "transp", "wave", "sub", "level" };
C tint(int s) { return s == 0 ? cEnv : s == 1 ? cLfo : s < 6 ? cA : s < 10 ? cB : offWhite; }
double destScale(int d) { return d == cextab::dPitch ? cextab::kPitchSpan / 48 : 1; }
// di quanto un collegamento puo' spostare il comando, in giu' e in su
juce::Range<double> reach(const cexmod::Link& l, const cexmod::Settings& s)
{
	const double a = l.amount; const auto way = [](double v) { return juce::Range<double>(juce::jmin(0.0, v), juce::jmax(0.0, v)); }; if (l.src == cexmod::kLfo) return { -std::abs(a), std::abs(a) }; if (l.src == cexmod::kEnv || l.src >= cexmod::kVel) return way(a);
	const auto& m = s.mod[(size_t) ((l.src - cexmod::kA1) / 4)]; if (m.engine == cexmod::kEuclid || (m.engine == cexmod::kTide && m.tide.cycle != 1)) return way(a); if (m.engine == cexmod::kSegment) return way((l.src - cexmod::kA1) % 4 == 1 ? -a : a); return { -std::abs(a), std::abs(a) };
}
S linkId(int k, const char* w) { return "link" + S(k + 1) + "_" + w; }
void setTo(juce::RangedAudioParameter& p, float v) { const float n = p.convertTo0to1(v); if (std::abs(n - p.getValue()) < 1e-6f) return; p.beginChangeGesture(); p.setValueNotifyingHost(n); p.endChangeGesture(); }
double resp(double v, double r) { return v + ((std::pow(1000, v) - 1) / 999 - v) * r; }
double bend(double t, double curve) { const double cv = curve - .5, a = 128 * cv * cv; if (cv < 0) t = 1 - t; t = (1 + a) * t / (1 + a * t); return cv < 0 ? 1 - t : t; }
double ease(int e, double x)
{
	switch (e) { case 0: return x < .5 ? 0 : 1; case 2: return x * x * x * x; case 3: { const double u = 1 - x; return 1 - u * u * u * u; } case 4: return (1 - std::cos(x * kPi)) / 2;
		case 5: { double u = x; if (u < 1 / 2.75) return 7.5625 * u * u; if (u < 2 / 2.75) { u -= 1.5 / 2.75; return 7.5625 * u * u + .75; } if (u < 2.5 / 2.75) { u -= 2.25 / 2.75; return 7.5625 * u * u + .9375; } u -= 2.625 / 2.75; return 7.5625 * u * u + .984375; } default: return x; }
}
float keyAt(const cexmod::Keys& k, int c, int i) { return k.v[(size_t) (c * cexmod::kKeys + i)]; }
double keyValue(const cexmod::Keys& k, int c, double x, int e) { if (k.n == 0) return .5; if (x < keyAt(k, 0, 0)) return keyAt(k, c, 0); for (int i = 0; i + 1 < k.n; ++i) if (keyAt(k, 0, i + 1) > x) { const double a = keyAt(k, 0, i), b = keyAt(k, 0, i + 1), u = keyAt(k, c, i), v = keyAt(k, c, i + 1); return u + (v - u) * ease(e, juce::jlimit(0.0, 1.0, (x - a) / juce::jmax(1e-6, b - a))); } return keyAt(k, c, k.n - 1); }
bool hits(const cexmod::ModSet::Rhythm& r, int j) { const int f = juce::jmin(r.fill, r.steps), k = ((j - r.rotate) % r.steps + r.steps) % r.steps; return (k * f) % r.steps < f; }
S noteName(int n) { return juce::MidiMessage::getMidiNoteName(n, true, true, 3); }
// quello che e' uscito da una sorgente negli ultimi secondi
void trace(G& g, const TableOscProcessor& p, int s, juce::Rectangle<float> r, double sec, C c, float w, double scale = 1, double zero = .5)
{
	const auto& e = p.engine(); const int n = juce::jlimit(8, cextab::Synth::kHist - 8, (int) (sec * e.histRate())), px = juce::jmax(2, (int) (r.getWidth() / (r.getWidth() > 200 ? 1.5f : 1.0f))), h = e.histHead.load(std::memory_order_acquire); const auto& d = e.hist[(size_t) s]; juce::Path q;
	const auto y = [&](float v) { return r.getBottom() - r.getHeight() * (float) juce::jlimit(0.0, 1.0, zero + scale * v * .5); }; const int per = juce::jmax(1, n / px);
	for (int i = 0; i <= px; ++i) { const int k = h - n + (int) ((juce::int64) i * n / px); float lo = 9, hi = -9; for (int j = 0; j < per; ++j) { const float v = d[(size_t) (((juce::jmin(h, k + j)) % cextab::Synth::kHist + cextab::Synth::kHist) % cextab::Synth::kHist)].load(std::memory_order_relaxed); lo = juce::jmin(lo, v); hi = juce::jmax(hi, v); } const float x = r.getX() + r.getWidth() * (float) i / (float) px; if (i == 0) q.startNewSubPath(x, y(hi)); else q.lineTo(x, y(hi)); if (hi - lo > .3f) q.lineTo(x, y(lo)); }
	g.setColour(c); g.strokePath(q, juce::PathStrokeType(w, juce::PathStrokeType::curved));
}
}

// ---------------------------------------------------------------- pannello fisso
struct TableOscEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "TABLEOSC", "a wavetable oscillator with its own modulators"); bezel(g, 342, 1128); cex::panel::frame(g, 36, 414, 198, 280, "TABLE"); cex::panel::frame(g, 244, 414, 198, 280, S::fromUTF8("WARP \xc2\xb7 UNISON")); cex::panel::frame(g, 452, 414, 136, 280, S::fromUTF8("AMP \xc2\xb7 VOICES")); cex::panel::frame(g, 598, 414, 260, 280, S::fromUTF8("PLAY \xc2\xb7 OUT")); cex::panel::frame(g, 868, 414, 296, 280, "MODULATION");
		text(g, "or drop a WAV", 201, 518, bahn(9.5f), ivory); text(g, "copies", 405, 518, bahn(11), ivory);
	}
};

// ---------------------------------------------------------------- manopola con gli anelli dei collegamenti
struct TableOscEditor::Dial : cex::panel::Dial
{
	int dest = -1; S label, value; bool on = true, target = false; double live = 0; bool moving = false; struct Ring { double lo, hi; C colour; }; std::vector<Ring> rings;
	Dial(juce::RangedAudioParameter& p, const S& i, float radius, float win, float px, int d = -1) : cex::panel::Dial(p, "", radius), dest(d) { id = i; window = win; namePx = px; }
	void mouseDown(const juce::MouseEvent& e) override { if (id.startsWithChar('#') && e.mods.isPopupMenu()) return; cex::panel::Dial::mouseDown(e); }
	juce::String name() const override { return label.isEmpty() ? cex::panel::Dial::name() : label; }
	juce::String shown() const override { return value.isEmpty() ? cex::panel::Dial::shown() : value; }
	bool active() const override { return on; }
	void paint(G& g) override
	{
		cex::panel::Dial::paint(g); const float x = (float) getWidth() / 2; const double a = norm(), sc = dest >= 0 ? destScale(dest) : 1; int j = 0;
		for (const auto& q : rings) { const double b = juce::jlimit(0.0, 1.0, a + q.lo * sc), c = juce::jlimit(0.0, 1.0, a + q.hi * sc); const float rr = r + 4 + 4 * (float) j++; juce::Path p; p.addCentredArc(x, cy, rr, rr, 0, kA0 + kAR * (float) b + kPi / 2, kA0 + kAR * (float) c + kPi / 2, true); g.setColour(q.colour); g.strokePath(p, juce::PathStrokeType(2.6f)); }
		if (! rings.empty() && moving) { const auto p = polar(x, cy, r + 4, kA0 + kAR * (float) juce::jlimit(0.0, 1.0, a + live * sc)); g.setColour(marker); circ(g, p.x, p.y, 3); }
		if (target) { g.setColour(marker); g.drawEllipse(x - r - 9, cy - r - 9, 2 * r + 18, 2 * r + 18, 1.5f); }
	}
	void set(const S& l, const S& v, bool a) { if (l != label || v != value || a != on) { label = l; value = v; on = a; repaint(); } }
};
struct TableOscEditor::Key : cex::panel::Key { bool on = true; Key(juce::RangedAudioParameter& p, float v, bool tog, const S& s, float size = 12.5f) : cex::panel::Key(p, "", v, tog, s) { px = size; } bool active() const override { return on; } void set(bool a) { if (a != on) { on = a; repaint(); } } };
// tasto del pannello, senza parametro
struct TableOscEditor::Push : juce::Component
{
	S lab; std::function<void()> fn; std::function<bool()> lit; C under; bool was = false; float px;
	Push(const S& s, std::function<void()> f, std::function<bool()> l = nullptr, C c = {}, float size = 12.5f) : lab(s), fn(std::move(f)), lit(std::move(l)), under(c), px(size) { setTitle(s); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { fn(); repaint(); } }
	void refresh() { const bool n = lit && lit(); if (n != was) { was = n; repaint(); } }
	void paint(G& g) override { was = lit && lit(); auto b = getLocalBounds().toFloat(); if (! under.isTransparent()) { g.setColour(under); g.fillRect(6.0f, b.getHeight() - 2, b.getWidth() - 12, 2.0f); b.removeFromBottom(3); } drawKey(g, b, lab, was, true, px); }
};
// l'etichetta che segue il mouse mentre si trascina un'uscita, e l'avviso dei collegamenti finiti
struct TableOscEditor::Ghost : juce::Component
{
	int src = -1; juce::Point<float> at; bool full = false; Ghost() { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override
	{
		if (full) { g.setColour(cEnv); g.fillRoundedRectangle(480, 200, 240, 34, 5); text(g, "all 8 connections are in use", 600, 217.5f, bahn(13, true), rgb(0x17181a)); }
		if (src >= 0) { g.setColour(tint(src)); g.fillRoundedRectangle(at.x + 8, at.y - 22, 48, 18, 3); text(g, sourceNames[src], at.x + 32, at.y - 12.5f, bahn(11.5f, true), rgb(0x17181a)); }
	}
};
// un'uscita da trascinare su una manopola o nella griglia
struct TableOscEditor::Chip : juce::Component, juce::SettableTooltipClient
{
	TableOscEditor& ed; int src; S lab; Chip(TableOscEditor& e, int s, const S& l) : ed(e), src(s), lab(l) { setTitle(sourceNames[s]); setTooltip("Drag onto a knob to connect it"); setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) mouseDrag(e); }
	void mouseDrag(const juce::MouseEvent& e) override { auto& h = *ed.ghost; h.src = src; h.at = e.getEventRelativeTo(&ed.content).position; const int d = ed.destAt(h.at); for (auto* k : ed.dials) if (k->dest >= 0 && k->target != (k->dest == d)) { k->target = k->dest == d; k->repaint(); } h.repaint(); }
	void mouseUp(const juce::MouseEvent& e) override { auto& h = *ed.ghost; if (h.src < 0) return; h.src = -1; for (auto* k : ed.dials) if (k->target) { k->target = false; k->repaint(); } if (const int d = ed.destAt(e.getEventRelativeTo(&ed.content).position); d >= 0) ed.link(src, d); h.repaint(); }
	void paint(G& g) override { const auto r = getLocalBounds().toFloat(); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(r, 3); g.setColour(tint(src)); g.drawRoundedRectangle(r.reduced(.7f), 3, 1.4f); text(g, lab, r.getCentreX(), r.getCentreY() + .5f, bahn(11.5f, true), tint(src)); }
};
struct TableOscEditor::Strip : juce::Component { TableOscEditor& ed; Strip(TableOscEditor& e) : ed(e) { setInterceptsMouseClicks(false, false); } void paint(G& g) override { const auto r = getLocalBounds().toFloat(); lcd(g, r); trace(g, ed.proc, ed.tab == 0 ? 0 : 1, r.reduced(4, 3), 4, tint(ed.tab == 0 ? 0 : 1), 1.5f, ed.tab == 0 ? 2 : 1, ed.tab == 0 ? 0 : .5); } };

// ---------------------------------------------------------------- i 64 fotogrammi in prospettiva
constexpr float tx = 74, tw = 330, tdx = 150, ty0 = 330, tdy = 172, tam = 30;
static juce::Point<float> spot(double f) { return { tx + (float) f * tdx, ty0 - (float) f * tdy }; }
struct TableOscEditor::Rows : juce::Component
{
	std::shared_ptr<const cextab::View> t; Rows() { setInterceptsMouseClicks(false, false); setBufferedToImage(true); setOpaque(true); }
	float at(double pos, int i) const { if (! t) return 0; const double q = pos * (t->frames - 1); const int a = (int) q, b = juce::jmin(t->frames - 1, a + 1); const float* v = t->v.data(); const float x = v[a * cextab::kView + i], y = v[b * cextab::kView + i]; return x + (y - x) * (float) (q - a); }
	juce::Path line(double pos) const { juce::Path p; const auto o = spot(pos); for (int i = 0; i <= 128; ++i) { const float x = o.x + (float) i / 128 * tw, y = o.y - at(pos, i * 2 % cextab::kView) * tam; i ? p.lineTo(x, y) : p.startNewSubPath(x, y); } return p; }
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); for (int r = 31; r >= 0; --r) { const double f = r / 31.0; const auto p = line(f); auto q = p; const auto o = spot(f); q.lineTo(o.x + tw, o.y + tam + 4); q.lineTo(o.x, o.y + tam + 4); q.closeSubPath(); g.setColour(glass.withAlpha(.55f)); g.fillPath(q); g.setColour(phosphor.withAlpha(.22f + .3f * (1 - (float) f))); g.strokePath(p, juce::PathStrokeType(1, juce::PathStrokeType::curved)); }
	}
};
struct TableOscEditor::TableView : juce::Component, juce::SettableTooltipClient
{
	TableOscEditor& ed; TableOscProcessor& proc; Rows rows; juce::ParameterAttachment pos; View v; cextab::Settings s; bool grab = false;
	struct Top : juce::Component { TableView& o; Top(TableView& t) : o(t) { setInterceptsMouseClicks(false, false); } void paint(G& g) override { o.front(g); } } top { *this };
	TableView(TableOscEditor& e) : ed(e), proc(e.proc), pos(e.param("position"), [](float) {}), s(proc.settings()) { setTitle("Wavetable"); setTooltip("Drag the ring to move Position"); addAndMakeVisible(rows); addAndMakeVisible(top); }
	void resized() override { rows.setBounds(getLocalBounds()); top.setBounds(getLocalBounds()); }
	bool over(const juce::MouseEvent& e) const { return (e.position + juce::Point<float>(48, 66)).getDistanceFrom(spot(s.pos)) < 16; }
	void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(over(e) ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && over(e)) { grab = true; pos.beginGesture(); } }
	void mouseDrag(const juce::MouseEvent& e) override { if (! grab) return; const auto p = e.position + juce::Point<float>(48, 66); pos.setValueAsPartOfGesture(clip01(((p.x - tx) * tdx + (ty0 - p.y) * tdy) / (tdx * tdx + tdy * tdy))); }
	void mouseUp(const juce::MouseEvent&) override { if (grab) { grab = false; pos.endGesture(); } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (over(e)) pos.setValueAsCompleteGesture(.35f); }
	void advance(const cextab::Settings& n, const View& q) { s = n; v = q; if (auto t = proc.table(); t != rows.t) { rows.t = t; rows.repaint(); } top.repaint(); }
	void front(G& g)
	{
		g.setOrigin(-48, -66); text(g, "the 64 frames", 70, 81, bahn(14, true), marker, 1); text(g, choiceName(), 70, 98, bahn(11), dimGreen, 1); text(g, "after the warp", 70, 122, bahn(11), dimGreen, 1);
		double lo = s.pos, hi = s.pos; for (const auto& l : s.mod.link) if (l.src >= 0 && l.dst == cextab::dPosition) { const auto w = reach(l, s.mod); lo += w.getStart(); hi += w.getEnd(); }
		if (hi - lo > .002) { const auto a = spot(juce::jmax(0.0, lo)), b = spot(juce::jmin(1.0, hi)); juce::Path p; p.addQuadrilateral(a.x, a.y, b.x, b.y, b.x + tw, b.y, a.x + tw, a.y); g.setColour(cA.withAlpha(.10f)); g.fillPath(p); }
		struct Q { double pos; int i; }; std::array<Q, cextab::kVoices> on; int n = 0; for (int i = 0; i < cextab::kVoices; ++i) if (v.voice[(size_t) i].amp > .001) on[(size_t) n++] = { v.voice[(size_t) i].pos, i }; std::sort(on.begin(), on.begin() + n, [](const Q& a, const Q& b) { return a.pos > b.pos; });
		float ly = 1e6f; std::array<float, cextab::kVoices> yy {}; for (int k = n - 1; k >= 0; --k) { ly = juce::jmin(spot(on[(size_t) k].pos).y, ly - 13); yy[(size_t) k] = ly; }
		for (int k = 0; k < n; ++k) { const auto& q = on[(size_t) k]; const auto& w = v.voice[(size_t) q.i]; const auto c = kVoiceTint[q.i].withAlpha(juce::jlimit(.15f, 1.0f, (float) w.amp * 1.5f)); g.setColour(c); g.strokePath(rows.line(q.pos), juce::PathStrokeType(2.3f, juce::PathStrokeType::curved)); const auto o = spot(q.pos); circ(g, o.x + tw + 8, o.y, 3.5f); text(g, noteName(w.note), o.x + tw + 16, yy[(size_t) k], bahn(11), c, 1); }
		const auto o = spot(s.pos); node(g, o.x, o.y);
		// la forma dopo il Warp, per la nota piu' nuova
		const auto& w = v.voice[(size_t) v.newest]; const bool live = v.sounding && w.amp > 0; const double p = live ? w.pos : s.pos, a = live ? w.amount : s.amount, r = live ? w.ratio : s.ratio; juce::Path l; const auto rd = [&](double ph) { ph -= std::floor(ph); return rows.at(p, juce::jmin(cextab::kView - 1, (int) (ph * cextab::kView))); };
		for (int i = 0; i <= 220; ++i) { const double ph = i / 220.0 - (i == 220 ? 1e-6 : 0); double y = 0; switch (s.warp) { case 1: y = rd(ph + a * a * .5 / std::sqrt(r) * std::sin(2 * kPi * r * ph)); break; case 2: { const double k = 1 - .9 * a; y = ph < k ? rd(ph / k) : rd(0); break; } case 3: y = rd(ph * (1 + 7 * a * a)); break; case 4: y = std::asin(std::sin(rd(ph) * (1 + 5 * a * a) * kPi / 2)) * 2 / kPi; break; default: y = rd(ph); } const float x = 70 + (float) i / 2, z = 158 - (float) y * 26; i ? l.lineTo(x, z) : l.startNewSubPath(x, z); }
		g.setColour(phosphor); g.strokePath(l, juce::PathStrokeType(1.6f));
	}
	S choiceName() const { const int b = ed.choice("bank"); if (b < 4) return "front = frame 1"; const auto n = proc.wavName(); return n.isEmpty() ? S("no WAV yet: a sine") : n.substring(0, 24) + (rows.t ? ", " + S(rows.t->frames) + (rows.t->frames == 1 ? " frame" : " frames") : S()); }
};

// ---------------------------------------------------------------- la griglia: sorgenti in riga, comandi in colonna
struct TableOscEditor::Matrix : juce::Component, juce::SettableTooltipClient
{
	static constexpr float mx = 628, lw = 52, sw = 74, cw = 42, cx = mx + lw + sw + 8, my = 104, rh = 22.4f; TableOscEditor& ed; cextab::Settings s; View v; juce::RangedAudioParameter* held = nullptr; float pos = 0, lastY = 0;
	Matrix(TableOscEditor& e) : ed(e), s(e.proc.settings()) { setTitle("Modulation matrix"); setTooltip("Click a cell to connect, drag it for the amount, double-click to remove"); }
	juce::Point<int> cell(juce::Point<float> p) const { p += { 612, 66 }; const int c = (int) std::floor((p.x - cx) / cw), r = (int) std::floor((p.y - my) / rh); return c >= 0 && c < kDests && r >= 0 && r < kSources ? juce::Point<int>(c, r) : juce::Point<int>(-1, -1); }
	int find(int src, int dst) const { for (int k = 0; k < cexmod::kLinks; ++k) if (ed.choice(linkId(k, "src")) == src + 1 && ed.choice(linkId(k, "dst")) == dst) return k; return -1; }
	void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(cell(e.position).x < 0 ? juce::MouseCursor::NormalCursor : juce::MouseCursor::UpDownResizeCursor); }
	void mouseDown(const juce::MouseEvent& e) override { const auto c = cell(e.position); if (c.x < 0 || e.mods.isPopupMenu()) return; if (e.getNumberOfClicks() > 1) return; int k = find(c.y, c.x); if (k < 0) { ed.link(c.y, c.x); k = find(c.y, c.x); } if (k < 0) return; held = &ed.param(linkId(k, "amt")); pos = held->getValue(); lastY = e.position.y; held->beginChangeGesture(); }
	void mouseDrag(const juce::MouseEvent& e) override { if (held == nullptr) return; pos = clip01(pos + (lastY - e.position.y) / (e.mods.isShiftDown() ? 1400.0f : 220.0f)); lastY = e.position.y; held->setValueNotifyingHost(pos); }
	void mouseUp(const juce::MouseEvent&) override { if (held) { held->endChangeGesture(); held = nullptr; } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const auto c = cell(e.position); if (c.x < 0) return; if (const int k = find(c.y, c.x); k >= 0) setTo(ed.param(linkId(k, "src")), 0); }
	void advance(const cextab::Settings& n, const View& q) { s = n; v = q; repaint(); }
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-612, -66); text(g, "sources", mx, 88, bahn(12.5f, true), marker, 1); int used = 0; for (const auto& l : s.mod.link) used += l.src >= 0; text(g, S(used) + " of 8 used", mx + 126, 88, bahn(10.5f), dimGreen, -1); for (int j = 0; j < kDests; ++j) text(g, kDestLabel[j], cx + (float) j * cw + cw / 2, 88, bahn(10.5f), marker);
		for (int r = 0; r < kSources; ++r) {
			const float y = my + (float) r * rh; if (r % 2 == 0) { g.setColour(phosphor.withAlpha(.04f)); g.fillRect(mx - 6, y, 1140 - mx, rh); } const auto c = tint(r); text(g, sourceNames[r], mx, y + rh / 2, bahn(12, true), c, 1);
			if (r < 10) trace(g, ed.proc, r, { mx + lw, y + 2, sw, rh - 4 }, 3, c, 1.4f, r == 0 ? 2 : 1, r == 0 ? 0 : .5); else { g.setColour(c); g.fillRect(mx + lw, y + rh / 2 - 2, sw * (float) v.source[(size_t) r], 4.0f); }
			for (int j = 0; j < kDests; ++j) {
				const juce::Rectangle<float> b(cx + (float) j * cw + 1.5f, y + 2, cw - 3, rh - 4); g.setColour(phosphor.withAlpha(.20f)); g.drawRect(b, 1.0f); const cexmod::Link* l = nullptr; for (const auto& q : s.mod.link) if (q.src == r && q.dst == j) { l = &q; break; } if (l == nullptr) continue;
				g.setColour(c.withAlpha(.25f + .6f * (float) std::abs(l->amount))); g.fillRect(b.reduced(1)); text(g, j == cextab::dPitch ? signedText(l->amount * cextab::kPitchSpan, 1) : signedText(l->amount * 100, 0), b.getCentreX(), y + rh / 2, bahn(11.5f, true), juce::Colours::white);
			}
		}
	}
};

// ---------------------------------------------------------------- l'editor del modulatore, al posto della tabella
struct TableOscEditor::ModEditor : juce::Component
{
	using Synth = cextab::Synth;
	struct Hot { juce::Rectangle<float> r; juce::RangedAudioParameter* knob = nullptr; std::function<void()> down; std::function<float(juce::Point<float>)> place; std::function<void(juce::Point<float>)> move; };
	static constexpr float L0 = 70; TableOscEditor& ed; TableOscProcessor& proc; std::vector<Hot> hot; Hot held; bool grab = false; float pos = 0, lastY = 0; View v; cextab::Settings s;
	ModEditor(TableOscEditor& e) : ed(e), proc(e.proc), s(proc.settings()) { setTitle("Modulator editor"); setOpaque(true); }
	const Hot* find(juce::Point<float> p) const { const Hot* best = nullptr; for (size_t i = hot.size(); i-- > 0;) if (hot[i].r.contains(p)) { const auto& h = hot[i]; if (! h.move) return best ? best : &h; if (best == nullptr || h.r.getCentre().getDistanceFrom(p) < best->r.getCentre().getDistanceFrom(p)) best = &h; } return best; }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	void mouseMove(const juce::MouseEvent& e) override { const auto* h = find(to(e)); setMouseCursor(h == nullptr ? juce::MouseCursor::NormalCursor : h->knob && ! h->place ? juce::MouseCursor::UpDownResizeCursor : h->move || h->place ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { const auto* h = e.mods.isPopupMenu() ? nullptr : find(to(e)); if (h == nullptr) return; held = *h; grab = true; if (held.down) held.down(); if (held.knob) { held.knob->beginChangeGesture(); pos = held.knob->getValue(); lastY = e.position.y; if (held.place) held.knob->setValueNotifyingHost(held.place(to(e))); } repaint(); }
	void mouseDrag(const juce::MouseEvent& e) override { if (! grab) return; if (held.knob) { if (held.place) held.knob->setValueNotifyingHost(held.place(to(e))); else { pos = clip01(pos + (lastY - e.position.y) / (e.mods.isShiftDown() ? 1400.0f : 180.0f)); lastY = e.position.y; held.knob->setValueNotifyingHost(pos); } } else if (held.move) held.move(to(e)); repaint(); }
	void mouseUp(const juce::MouseEvent&) override { if (grab && held.knob) held.knob->endChangeGesture(); grab = false; held = {}; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (const auto* h = find(to(e)); h && h->knob && ! h->place) setTo(*h->knob, h->knob->convertFrom0to1(h->knob->getDefaultValue())); }
	void advance(const cextab::Settings& n, const View& q) { s = n; v = q; if (isVisible()) repaint(); }

	void cell(G& g, juce::RangedAudioParameter& p, const S& t, float x, float y, float w, C c, bool on = true, std::function<void()> sel = nullptr) { const float a = on ? 1.0f : .3f; g.setColour(phosphor.withAlpha(.08f * a)); g.fillRect(x, y, w, 20.0f); g.setColour(phosphor.withAlpha(.22f * a)); g.fillRect(x, y + 18, w * p.getValue(), 2.0f); text(g, t, x + w / 2, y + 9.5f, bahn(11.5f), c.withAlpha(a)); hot.push_back({ { x, y, w, 20 }, &p, std::move(sel), nullptr, nullptr }); }
	void button(G& g, const S& t, float x, float y, float w, bool on, std::function<void()> fn, C c = phosphor, bool act = true) { const float a = act ? 1.0f : .3f; const juce::Rectangle<float> r(x + .5f, y + .5f, w - 1, 19); g.setColour(on ? c.withAlpha(a) : phosphor.withAlpha(.05f * a)); g.fillRoundedRectangle(r, 3); g.setColour(on ? c.withAlpha(a) : phosphor.withAlpha(.35f * a)); g.drawRoundedRectangle(r, 3, 1); text(g, t, x + w / 2, y + 10.5f, bahn(11.5f, true), (on ? glass : marker).withAlpha(a)); hot.push_back({ { x, y, w, 20 }, nullptr, std::move(fn), nullptr, nullptr }); }
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); hot.clear(); const int m = ed.tab == 3 ? 1 : 0; const auto& q = s.mod.mod[(size_t) m]; const auto& w = v.mod[(size_t) m]; const auto col = m ? cB : cA; const S pre = m ? "b_" : "a_";
		text(g, S("Mod ") + (m ? "B" : "A") + S::fromUTF8(" \xc2\xb7 ") + engineNames[q.engine], L0, 81, bahn(14, true), col, 1); button(g, "back to the table", 488, 71, 112, false, [this] { ed.edit = false; });
		if (q.engine == cexmod::kSegment) segments(g, m, q, w, col, pre); else if (q.engine == cexmod::kKeyframe) keyframes(g, m, q, w, col, pre); else if (q.engine == cexmod::kEuclid) rhythms(g, m, q, w, pre); else waves(g, m, q, col, pre);
	}
	// ---- Segment
	void segments(G& g, int, const cexmod::ModSet& q, const Synth::ModView& w, C col, const S& pre)
	{
		const float x0 = 124, cw = 79.3f, y = 108, h = 140; text(g, "click a type or Loop, drag a value", 224, 79, bahn(11), dimGreen, 1); g.setColour(g1); g.fillRect(x0, y, 476.0f, 1.0f); g.fillRect(x0, y + h / 2, 476.0f, 1.0f); g.setColour(g2); g.fillRect(x0, y + h, 476.0f, 1.0f);
		const int L = q.length; double at = 0; const auto Y = [&](double z) { return y + h - 4 - (float) z * (h - 14); }; const bool seq = ed.sequencer(q); int first = -1; for (int i = 0; i < L; ++i) if (first < 0 && q.seg[(size_t) i].type == 0) first = i;
		for (int i = 0; i < 6; ++i) {
			const auto& e = q.seg[(size_t) i]; const S id = pre + "seg" + S(i + 1) + "_"; const float x = x0 + (float) i * cw; const bool on = i < L, now = on && i == w.active; const auto sel = [this, i] { setTo(ed.segment, (float) (i + 1)); };
			if (now) { g.setColour(phosphor.withAlpha(.09f)); g.fillRect(x, y, cw, h); } if (i == ed.segment.get() - 1) { g.setColour(col); g.fillRect(x + 3, y - 2, cw - 6, 2.5f); } g.setColour(g1); g.fillRect(x + cw, y, 1.0f, h); text(g, S(i + 1), x + cw / 2, y - 10, bahn(11.5f, true), on ? marker : dimGreen);
			if (on) {
				const auto& nx = q.seg[(size_t) juce::jmin(5, i + 1)]; const bool byAux = ed.auxIsLevel(q, i); const double goal = e.type ? e.main : i == L - 1 ? 0 : nx.type ? nx.main : byAux ? e.aux : 1, wd = e.type == 0 ? .25 + .75 * e.main : 1; juce::Path p;
				if (! (seq && i == 0)) { for (int j = 0; j <= 40; ++j) { const double u = j / 40.0, f = juce::jlimit(0.0, 1.0, u / wd), z = e.type == 0 ? at + (goal - at) * bend(f, byAux ? .5 : e.aux) : e.type == 1 ? goal + (at - goal) * std::exp(-f * (12 - 10 * e.aux)) : goal; const float px = x + (float) u * cw, py = Y(z); j ? p.lineTo(px, py) : p.startNewSubPath(px, py); } g.setColour(col); g.strokePath(p, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved)); if (e.type) node(g, x + cw / 2, Y(goal)); else { g.setColour(marker); circ(g, x + (float) wd * cw, Y(goal), 4); } at = goal; }
				if (now) { g.setColour(juce::Colours::white); circ(g, x + (float) juce::jlimit(0.0, 1.0, e.type == 0 ? w.pos * wd : .5) * cw, Y(w.raw[0]), 4.5f); }
			}
			if (on) hot.push_back({ { x, y, cw, h }, &ed.param(id + "main"), sel, nullptr, nullptr }); else hot.push_back({ { x, y, cw, h }, nullptr, [this, pre, i] { setTo(ed.param(pre + "length"), (float) (i + 1)); }, nullptr, nullptr });
			button(g, typeNames[e.type], x + 3, 258, cw - 6, false, [this, sel, id, t = e.type] { sel(); setTo(ed.param(id + "type"), (float) ((t + 1) % 3)); }, phosphor, on); button(g, "Loop", x + 3, 283, cw - 6, e.loop, [this, sel, id, t = e.loop] { sel(); setTo(ed.param(id + "loop"), t ? 0.0f : 1.0f); }, phosphor, on);
			text(g, ed.segLabel(q, i, false).toLowerCase(), x + cw / 2, 312, bahn(10.5f), dimGreen); cell(g, ed.param(id + "main"), ed.segText(q, i, false), x + 3, 319, cw - 6, phosphor, on, sel); text(g, ed.segLabel(q, i, true).toLowerCase(), x + cw / 2, 349, bahn(10.5f), dimGreen); cell(g, ed.param(id + "aux"), ed.segText(q, i, true), x + 3, 356, cw - 6, phosphor, on, sel);
		}
		text(g, "type", L0, 268, bahn(11.5f), marker, 1); text(g, "loop", L0, 293, bahn(11.5f), marker, 1); text(g, "outputs", L0, 116, bahn(11), dimGreen, 1); int i = 0; for (const char* t : { "1 level", "2 mirror", "3 phase", "4 step" }) text(g, t, L0, 134 + 17 * (float) i++, bahn(11), marker, 1);
		if (q.sync) { text(g, "starts every", L0 - 6, 212, bahn(10), dimGreen, 1); cell(g, ed.param(pre + "div"), divNames[ed.choice(pre + "div")], L0 - 6, 221, 52, col); }
	}
	// ---- Keyframe
	void keyframes(G& g, int m, const cexmod::ModSet& q, const Synth::ModView& w, C col, const S& pre)
	{
		const float x = L0, wd = 530, y = 108, h = 150; button(g, "Frames", 214, 71, 58, ! q.poly, [this, pre] { setTo(ed.param(pre + "poly"), 0); }, col); button(g, "Poly LFO", 276, 71, 64, q.poly, [this, pre] { setTo(ed.param(pre + "poly"), 1); }, col); g.setColour(g1); for (int i = 0; i <= 4; ++i) g.fillRect(x, y + (float) i * h / 4, wd, 1.0f); const auto Y = [=](double z) { return y + h - 4 - (float) z * (h - 8); };
		if (q.poly) { for (int c = 3; c >= 0; --c) trace(g, proc, cexmod::kA1 + m * 4 + c, { x, y + 4, wd, h - 8 }, 3, kOut[c], 2); text(g, "four waves; the five knobs below shape them", x + wd / 2, 300, bahn(12), dimGreen); return; }
		hot.push_back({ { x, y, wd, h }, &ed.param(pre + "frame"), nullptr, [=](juce::Point<float> p) { return clip01((p.x - x) / wd); }, nullptr });
		const auto all = proc.keyframes(); const auto& k = all[(size_t) m]; const int c0 = ed.channel.get() - 1; for (int c = 3; c >= 0; --c) { juce::Path p; for (int i = 0; i <= 265; ++i) { const float z = Y(resp(keyValue(k, c + 1, i / 265.0, q.ease[(size_t) c]), q.resp[(size_t) c])); i ? p.lineTo(x + (float) i * 2, z) : p.startNewSubPath(x, z); } g.setColour(kOut[c].withAlpha(c == c0 ? 1.0f : .65f)); g.strokePath(p, juce::PathStrokeType(c == c0 ? 2.6f : 1.7f)); }
		const float px = x + (float) w.pos * wd; g.setColour(juce::Colours::white); g.fillRect(px - 1, y, 2.0f, h); for (int c = 0; c < 4; ++c) { g.setColour(kOut[c]); circ(g, px, Y(w.raw[(size_t) c]), 3.5f); }
		for (int i = 0; i < k.n; ++i) {
			const float fx = x + keyAt(k, 0, i) * wd; const bool on = i == ed.frame; g.setColour(on ? marker.withAlpha(.7f) : g2); g.fillRect(fx - .5f, y, 1.0f, h);
			for (int c = 0; c < 4; ++c) { const double rs = q.resp[(size_t) c]; const float fy = Y(resp(keyAt(k, c + 1, i), rs)), r = on ? 6 : 4.5f; g.setColour(glass); circ(g, fx, fy, r); g.setColour(kOut[c]); g.drawEllipse(fx - r, fy - r, 2 * r, 2 * r, 2);
				hot.push_back({ { fx - 9, fy - 9, 18, 18 }, nullptr, [this, i, c] { ed.frame = i; setTo(ed.channel, (float) (c + 1)); }, nullptr, [this, m, i, c, rs, y, h](juce::Point<float> p) { const double z = clip01((y + h - 4 - p.y) / (h - 8)); double lo = 0, hi = 1; for (int n = 0; n < 24; ++n) { const double u = (lo + hi) / 2; (resp(u, rs) < z ? lo : hi) = u; } auto a = proc.keyframes(); if (i >= a[(size_t) m].n) return; a[(size_t) m].v[(size_t) ((c + 1) * cexmod::kKeys + i)] = (float) lo; ed.valueKey = {}; proc.setKeyframes(a); } }); }
			const float hx = juce::jlimit(x + 9, x + wd - 9, fx); g.setColour(on ? col : phosphor.withAlpha(.12f)); g.fillRoundedRectangle(hx - 9, y + h + 4, 18, 16, 3); text(g, S(i + 1), hx, y + h + 12.5f, bahn(11, true), on ? glass : marker);
			hot.push_back({ { hx - 10, y + h + 3, 20, 18 }, nullptr, [this, i] { ed.frame = i; }, nullptr, [this, m, i, x, wd](juce::Point<float> p) { auto a = proc.keyframes(); auto& z = a[(size_t) m]; if (i >= z.n) return; const float lo = i ? keyAt(z, 0, i - 1) + .005f : 0, hi = i < z.n - 1 ? keyAt(z, 0, i + 1) - .005f : 1; if (lo > hi) return; z.v[(size_t) i] = juce::jlimit(lo, hi, (p.x - x) / wd); proc.setKeyframes(a); } });
		}
		button(g, "Add at Frame", L0, 290, 96, false, [this, m] { ed.addFrame(m); }); button(g, "Delete", 170, 290, 56, false, [this, m] { auto a = proc.keyframes(); auto& z = a[(size_t) m]; if (ed.frame >= z.n) return; for (int c = 0; c < 5; ++c) for (int i = ed.frame; i + 1 < z.n; ++i) z.v[(size_t) (c * cexmod::kKeys + i)] = z.v[(size_t) (c * cexmod::kKeys + i + 1)]; --z.n; ed.frame = juce::jmax(0, juce::jmin(ed.frame, z.n - 1)); ed.valueKey = {}; proc.setKeyframes(a); }, phosphor, k.n > 0); button(g, "Clear", 230, 290, 50, false, [this, m] { auto a = proc.keyframes(); a[(size_t) m].n = 0; ed.frame = 0; proc.setKeyframes(a); }, phosphor, k.n > 0);
		text(g, "drive", 404, 300.5f, bahn(11.5f), marker, -1); int i = 0; for (const char* t : { "Manual", "Loop", "Step" }) { button(g, t, 412 + 63 * (float) i, 290, 60, q.drive == i, [this, pre, i] { setTo(ed.param(pre + "drive"), (float) i); }, col); ++i; }
		for (int c = 0; c < 4; ++c) { const float cx = L0 + (float) c * 134; g.setColour(kOut[c]); g.fillRect(cx, 324.0f, 128.0f, 2.5f); text(g, S(m ? "B " : "A ") + S(c + 1), cx + 2, 340, bahn(12, true), kOut[c], 1); const S e = pre + "ease" + S(c + 1), r = pre + "resp" + S(c + 1); button(g, easeNames[q.ease[(size_t) c]], cx + 34, 331, 94, false, [this, e, n = q.ease[(size_t) c]] { setTo(ed.param(e), (float) ((n + 1) % 6)); }); text(g, "response", cx + 2, 366, bahn(11), dimGreen, 1); const double z = q.resp[(size_t) c]; cell(g, ed.param(r), z < .005 ? "Lin" : z > .995 ? S("Exp") : S(juce::roundToInt(z * 100)) + "%", cx + 58, 356, 70, kOut[c], true, [this, c] { setTo(ed.channel, (float) (c + 1)); }); }
	}
	// ---- Euclid
	void rhythms(G& g, int m, const cexmod::ModSet& q, const Synth::ModView& w, const S& pre)
	{
		const float cx[] { 272, 312, 350, 388, 426, 494, 546 }, cw[] { 38, 36, 36, 36, 64, 50, 54 }; int i = 0; for (const char* t : { "rate", "steps", "fill", "rotate", "shape", "chance", "length" }) { text(g, t, cx[i] + cw[i] / 2, 112, bahn(11), dimGreen); ++i; }
		for (int r = 0; r < 4; ++r) {
			const auto& e = q.rhythm[(size_t) r]; const float y = 126 + 64 * (float) r, bw = 164 / 16.0f; const auto c = kOut[r]; const S id = pre + "euc" + S(r + 1) + "_"; const auto sel = [this, r] { setTo(ed.rhythm, (float) (r + 1)); }; if (r == ed.rhythm.get() - 1) { g.setColour(phosphor.withAlpha(.07f)); g.fillRect(L0 - 8, y - 8, 546.0f, 56.0f); } text(g, S(m ? "B " : "A ") + S(r + 1), L0, y + 9, bahn(12.5f, true), c, 1); hot.push_back({ { L0 - 8, y - 8, 200, 56 }, nullptr, sel, nullptr, nullptr });
			for (int j = 0; j < e.steps; ++j) { const float bx = 98 + (float) (j % 16) * bw, by = e.steps > 16 ? y - 3 + (float) (j / 16) * 13 : y; const bool on = hits(e, j), now = j == w.step[(size_t) r]; g.setColour(on ? (now ? juce::Colours::white : c) : now ? marker.withAlpha(.45f) : phosphor.withAlpha(.13f)); g.fillRect(bx, by, bw - 2.5f, e.steps > 16 ? 11.0f : 20.0f); }
			trace(g, proc, cexmod::kA1 + m * 4 + r, { 98, y + 26, 162, 17 }, 3, c, 1.4f, 2, 0);
			const auto p = [&](const char* z) -> juce::RangedAudioParameter& { return ed.param(id + z); }; const auto tx_ = [&](const char* z) { return p(z).getCurrentValueAsText(); }; cell(g, p("rate"), tx_("rate"), cx[0], y, cw[0], c, true, sel); cell(g, p("steps"), S(e.steps), cx[1], y, cw[1], c, true, sel); cell(g, p("fill"), S(juce::jmin(e.fill, e.steps)), cx[2], y, cw[2], c, true, sel); cell(g, p("rotate"), S(e.rotate), cx[3], y, cw[3], c, true, sel); button(g, shapeNames[e.shape], cx[4], y, cw[4], false, [this, sel, id, n = e.shape] { sel(); setTo(ed.param(id + "shape"), (float) ((n + 1) % 5)); }); cell(g, p("chance"), tx_("chance"), cx[5], y, cw[5], c, true, sel); cell(g, p("length"), tx_("length"), cx[6], y, cw[6], c, true, sel);
			text(g, "attack", cx[5] + cw[5] / 2, y + 34, bahn(11), dimGreen); cell(g, p("attack"), tx_("attack"), cx[6], y + 24, cw[6], c, true, sel);
		}
	}
	// ---- Tide e Drunk
	void waves(G& g, int m, const cexmod::ModSet& q, C col, const S& pre)
	{
		const float y = 112, h = 190; g.setColour(g1); for (int i = 0; i <= 4; ++i) g.fillRect(L0, y + (float) i * h / 4, 530.0f, 1.0f); for (int c = 3; c >= 0; --c) trace(g, proc, cexmod::kA1 + m * 4 + c, { L0, y + 5, 530, h - 10 }, 4, kOut[c], 2);
		for (int c = 0; c < 4; ++c) text(g, S(m ? "B " : "A ") + S(c + 1), 230 + 34 * (float) c, 81, bahn(12, true), kOut[c], 1);
		if (q.engine == cexmod::kTide) { text(g, "cycle", L0, 336.5f, bahn(11.5f), marker, 1); int i = 0; for (const char* t : { "AD", "Loop", "AR" }) { button(g, t, 112 + 47 * (float) i, 326, 44, q.tide.cycle == i, [this, pre, i] { setTo(ed.param(pre + "cycle"), (float) i); }, col); ++i; } text(g, "outputs", 318, 336.5f, bahn(11.5f), marker, -1); i = 0; for (const char* t : { "Gates", "Ampl", "Phase", "Freq" }) { button(g, t, 328 + 68 * (float) i, 326, 65, q.tide.outs == i, [this, pre, i] { setTo(ed.param(pre + "outs"), (float) i); }, col); ++i; } }
		else { button(g, "Freeze", L0, 326, 66, q.drunk.freeze, [this, pre, f = q.drunk.freeze] { setTo(ed.param(pre + "freeze"), f ? 0.0f : 1.0f); }, col); text(g, "width", 200, 336.5f, bahn(11.5f), marker, -1); cell(g, ed.param(pre + "width"), S(juce::roundToInt(q.drunk.width * 100)) + "%", 208, 326, 70, phosphor); text(g, "breath", 350, 336.5f, bahn(11.5f), marker, -1); cell(g, ed.param(pre + "breath"), q.drunk.breath < .005 ? S("off") : S(juce::roundToInt(q.drunk.breath * 100)) + "%", 358, 326, 70, phosphor); }
	}
};

// ---------------------------------------------------------------- scritte di Segment
bool TableOscEditor::sequencer(const cexmod::ModSet& q) { if (q.length < 3 || q.seg[0].type == 1 || q.seg[0].loop) return false; for (int i = 1; i < q.length; ++i) if (q.seg[(size_t) i].type != 1) return false; return true; }
bool TableOscEditor::auxIsLevel(const cexmod::ModSet& q, int i) { if (q.seg[(size_t) i].type != 0 || i >= q.length - 1 || q.seg[(size_t) (i + 1)].type != 0) return false; for (int k = 0; k < i; ++k) if (q.seg[(size_t) k].type == 0) return true; return false; }
S TableOscEditor::segLabel(const cexmod::ModSet& q, int i, bool aux) { if (sequencer(q) && i == 0) return aux ? "Order" : q.seg[0].aux * 7 >= 6 ? "Step" : "Reset"; const int t = q.seg[(size_t) i].type; return aux ? (t == 0 ? auxIsLevel(q, i) ? "Level" : "Curve" : t == 1 ? "Slide" : "Hold") : t == 0 ? "Time" : "Level"; }
S TableOscEditor::segText(const cexmod::ModSet& q, int i, bool aux)
{
	static const char* const order[] { "Up", "Down", "Up-down", "Alternate", "Random", "No repeat", "By hand" }; const auto& e = q.seg[(size_t) i]; const S pc = S(juce::roundToInt((aux ? e.aux : e.main) * 100)) + "%";
	if (sequencer(q) && i == 0) { const int k = juce::jlimit(0, 6, (int) (e.aux * 7)); return aux ? S(order[k]) : k == 6 ? pc : e.main > .125 ? S("stopped") : S("running"); }
	if (aux) return e.type == 0 ? auxIsLevel(q, i) ? pc : signedText((e.aux - .5) * 200, 0) : e.type == 1 ? slideTime(e.aux) : segTime(e.aux); return e.type == 0 ? segTime(e.main) : pc;
}
void TableOscEditor::addFrame(int m)
{
	auto a = proc.keyframes(); auto& z = a[(size_t) m]; const auto q = proc.settings().mod.mod[(size_t) m]; const float x = (float) q.frame; if (z.n >= cexmod::kKeys) return; for (int i = 0; i < z.n; ++i) if (std::abs(keyAt(z, 0, i) - x) < .005f) { frame = i; return; }
	float n[5] { x }; for (int c = 1; c < 5; ++c) n[c] = (float) keyValue(z, c, x, q.ease[(size_t) (c - 1)]); int at = 0; while (at < z.n && keyAt(z, 0, at) < x) ++at; for (int c = 0; c < 5; ++c) { float* v = z.v.data() + c * cexmod::kKeys; for (int i = z.n; i > at; --i) v[i] = v[i - 1]; v[at] = n[c]; } ++z.n; frame = at; valueKey = {}; proc.setKeyframes(a);
}

// ---------------------------------------------------------------- montaggio
TableOscEditor::TableOscEditor(TableOscProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H); auto put = [this](juce::Component& c, float x, float y, float w, float h) { content.addAndMakeVisible(c); c.setBounds(juce::roundToInt(x), juce::roundToInt(y), juce::roundToInt(w), juce::roundToInt(h)); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); table = std::make_unique<TableView>(*this); put(*table, 48, 66, 564, 318); editor = std::make_unique<ModEditor>(*this); put(*editor, 48, 66, 564, 318); matrix = std::make_unique<Matrix>(*this); put(*matrix, 612, 66, 540, 318); snaps = std::make_unique<cex::panel::Snaps>(p.snapshots, 30.5f, 28.0f); put(*snaps, 607, 430, 244, 28); strip = std::make_unique<Strip>(*this);
	auto dial = [this](const char* id, float x, int y) { int d = -1; for (int i = 0; i < kDests; ++i) if (S(id) == kDestParam[i]) d = i; auto* k = dials.add(new Dial(param(id), id, 17, 58, 10.5f, d)); content.addAndMakeVisible(k); k->place(juce::roundToInt(x), y); };
	dial("position", 68, 494); dial("fade", 135, 494); dial("stretch", 68, 600); dial("smear", 135, 600); dial("amount", 276, 494); dial("ratio", 343, 494); dial("detune", 276, 600); dial("width", 343, 600); dial("offset", 410, 600); dial("attack", 486, 494); dial("decay", 553, 494); dial("sustain", 486, 600); dial("release", 553, 600);
	int i = 0; for (const char* s : { "transp", "fine", "glide", "bend" }) dial(s, 631 + 64.5f * (float) i++, 494); i = 0; for (const char* s : { "wave", "sub", "velo", "level" }) dial(s, 631 + 64.5f * (float) i++, 600);
	auto row = [&](const char* id, std::initializer_list<const char*> names, float x, float y, float step, float w, float h, float px) { int v = 0; for (const char* s : names) { put(*keys.add(new Key(param(id), (float) v, false, s, px)), x + step * (float) v, y, w, h); ++v; } };
	row("bank", { "Basic", "Harm", "Form", "PWM", "User" }, 44, 430, 37, 35, 24, 10); row("warp", { "Off", "FM", "PW", "Sync", "Fold" }, 252, 430, 37, 35, 24, 11.5f); row("unison", { "1", "2", "4" }, 376, 480, 20, 19, 26, 12); row("voices", { "1", "2", "4", "8" }, 460, 430, 30, 28, 24, 12.5f);
	put(*pushes.add(new Push("Load", [this] { choose(); })), 176, 480, 50, 26); put(*pushes.add(new Push("Reset", [this] { setTo(param("stretch"), 0); setTo(param("smear"), 0); }, [this] { return proc.apvts.getRawParameterValue("stretch")->load() == 0 && proc.apvts.getRawParameterValue("smear")->load() == 0; }, {}, 11.5f)), 176, 586, 50, 26);
	i = 0; for (const char* s : { "Env", "LFO", "Mod A", "Mod B" }) { const int t = i++; put(*pushes.add(new Push(s, [this, t] { tab = t; }, [this, t] { return tab == t; }, tint(t == 0 ? 0 : t == 1 ? 1 : t == 2 ? 2 : 6))), 876 + 71 * (float) t, 430, 68, 28); }
	auto chip = [&](juce::OwnedArray<juce::Component>* to, int s, const S& l, float x, float y, float w, float h) { auto* c = new Chip(*this, s, l); (to ? to : &fixed)->add(c); put(*c, x, y, w, h); }; chip(nullptr, cexmod::kVel, "Vel", 876, 540, 44, 18); chip(nullptr, cexmod::kWheel, "Wheel", 924, 540, 50, 18);
	ghost = std::make_unique<Ghost>(); put(*ghost, 0, 0, W, H); timerCallback();
	const int w = p.editorWidth; setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440); setSize(w, w * H / W); startTimerHz(40);
}
TableOscEditor::~TableOscEditor() { stopTimer(); }
void TableOscEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }

// le cinque manopole e i tasti del modulatore scelto
S TableOscEditor::paramOf(int k) const
{
	if (tab == 0) return k == 1 ? "env_attack" : k == 3 ? "env_decay" : ""; if (tab == 1) return k == 2 ? (choice("lfo_sync") ? "lfo_div" : "lfo_rate") : "";
	const int e = choice(modId("engine")); const S rate = modId(choice(modId("sync")) ? "div" : "rate"); static const char* const tide[] { "", "shape", "slope", "smooth", "shift" }; static const char* const drunk[] { "", "interp", "random", "step", "evolve" }; static const char* const poly[] { "", "pshape", "pshapespread", "pphasespread", "pcouple" };
	if (e == cexmod::kTide) return k ? modId(tide[k]) : rate; if (e == cexmod::kDrunk) return k ? modId(drunk[k]) : rate;
	if (e == cexmod::kSegment) { const S s = modId("seg") + S(segment.get()) + "_"; return k == 0 ? "#seg" : k == 1 ? s + "main" : k == 2 ? s + "aux" : k == 3 ? modId("length") : ""; }
	if (e == cexmod::kKeyframe) return k == 0 ? rate : choice(modId("poly")) ? modId(poly[k]) : k == 1 ? modId("frame") : k == 2 ? "#ch" : k == 3 ? "#val" : modId("resp") + S(channel.get());
	const S s = modId("euc") + S(rhythm.get()) + "_"; return k == 0 ? "#rhy" : k == 1 ? s + "rate" : k == 2 ? s + "steps" : k == 3 ? s + "fill" : s + "rotate";
}
void TableOscEditor::rebuild()
{
	auto put = [this](juce::Component& c, float x, float y, float w, float h) { content.addAndMakeVisible(c); c.setBounds(juce::roundToInt(x), juce::roundToInt(y), juce::roundToInt(w), juce::roundToInt(h)); };
	for (int k = 0; k < 5; ++k) { const S id = paramOf(k); auto& d = slots[(size_t) k]; if (d ? d->id == id : id.isEmpty()) continue; d.reset(); if (id.isEmpty()) continue; auto& q = id == "#seg" ? (juce::RangedAudioParameter&) segment : id == "#ch" ? (juce::RangedAudioParameter&) channel : id == "#rhy" ? (juce::RangedAudioParameter&) rhythm : id == "#val" ? (juce::RangedAudioParameter&) value : param(id); const bool one = tab < 2; d = std::make_unique<Dial>(q, id, one ? 19.0f : 16.0f, one ? 66.0f : 52.0f, 10.5f); content.addAndMakeVisible(*d); d->place(one ? (tab == 1 ? 1016 : k == 1 ? 950 : 1080) : juce::roundToInt(903 + 56.5 * k), 600); }
	if (const S s = S(tab); s != signature) {
		signature = s; parts.clear(); editKey = nullptr; strip->setVisible(tab < 2); auto key = [&](const S& id, float v, bool tog, const S& t, float x, float y, float w, float h, float px = 12.5f) { auto* k = new Key(param(id), v, tog, t, px); parts.add(k); put(*k, x, y, w, h); return k; }; auto chip = [&](int src, const S& l, float x, float w) { auto* c = new Chip(*this, src, l); parts.add(c); put(*c, x, 496, w, 24); };
		if (tab < 2) { put(*strip, 876, 464, 280, 24); strip->repaint(); chip(tab, tab ? "LFO" : "Env", 1102, 54); if (tab == 1) key("lfo_sync", 1, true, "Sync", 876, 496, 44, 24, 11.5f); }
		else { const float x[] { 876, 923, 974, 1035, 1104 }, w[] { 45, 49, 59, 67, 52 }; for (int e = 0; e < 5; ++e) key(modId("engine"), (float) e, false, engineNames[e], x[e], 464, w[e], 24, 11); syncKey = key(modId("sync"), 1, true, "Sync", 876, 496, 44, 24, 11.5f); key(modId("note"), 0, false, "Free", 924, 496, 44, 24, 11.5f); key(modId("note"), 1, false, "Note", 970, 496, 44, 24, 11.5f); for (int o = 0; o < 4; ++o) chip((tab == 3 ? cexmod::kB1 : cexmod::kA1) + o, sourceNames[(tab == 3 ? cexmod::kB1 : cexmod::kA1) + o], 1022 + 34 * (float) o, 31); auto* e = new Push("Edit", [this] { edit = ! edit; }, [this] { return edit; }); parts.add(e); editKey = e; put(*e, 1084, 540, 72, 22); }
		if (tab < 2) syncKey = nullptr; ghost->toFront(false);
	}
}
void TableOscEditor::syncValue()
{
	const int m = tab == 3; if (tab < 2) return; auto a = proc.keyframes(); auto& k = a[(size_t) m]; frame = juce::jlimit(0, juce::jmax(0, k.n - 1), frame); if (k.n == 0) { valueKey = {}; return; }
	const S now = S(m) + ":" + S(frame) + ":" + S(channel.get()); float& x = k.v[(size_t) (channel.get() * cexmod::kKeys + frame)]; if (now != valueKey) { valueKey = now; value.setValueNotifyingHost(x); } else if (std::abs(value.get() - x) > 1e-4f) { x = value.get(); proc.setKeyframes(a); }
}
void TableOscEditor::timerCallback()
{
	rebuild(); syncValue(); const auto s = proc.settings(); const auto v = proc.getView(); const bool ed = edit && tab > 1; table->setVisible(! ed); editor->setVisible(ed); if (ed) editor->advance(s, v); else table->advance(s, v); matrix->advance(s, v); snaps->repaint(); for (auto* p : pushes) p->refresh(); if (editKey) editKey->refresh(); if (tab < 2) strip->repaint();
	for (auto* d : dials) {
		bool on = true; const S& id = d->id; if (id == "ratio") on = s.warp == 1; else if (id == "amount") on = s.warp > 0; else if (id == "detune" || id == "width" || id == "offset") on = s.unison > 1; d->set({}, {}, on); if (d->dest < 0) continue;
		std::vector<Dial::Ring> r; for (const auto& l : s.mod.link) if (l.src >= 0 && l.dst == d->dest) { const auto w = reach(l, s.mod); r.push_back({ w.getStart(), w.getEnd(), tint(l.src) }); } const double live = v.sum[(size_t) d->dest]; const bool same = r.size() == d->rings.size() && std::equal(r.begin(), r.end(), d->rings.begin(), [](const auto& a, const auto& b) { return a.lo == b.lo && a.hi == b.hi && a.colour == b.colour; });
		if (! same || (! r.empty() && (std::abs(live - d->live) > .002 || d->moving != v.sounding))) { d->rings = r; d->live = live; d->moving = v.sounding; d->repaint(); }
	}
	if (tab > 1) {
		const auto& q = s.mod.mod[(size_t) (tab - 2)]; if (syncKey) syncKey->set(q.engine != cexmod::kEuclid); const int g = segment.get() - 1; const auto z = (size_t) (rhythm.get() - 1); const bool held = proc.keyframes()[(size_t) (tab - 2)].n > 0;
		for (int k = 0; k < 5; ++k) if (auto* d = slots[(size_t) k].get()) { S l, t; bool on = true; const S& id = d->id;
			if (id.endsWith("_div") || (id.endsWith("_rate") && ! id.contains("euc"))) l = "Rate"; else if (id.endsWith("_main")) { l = segLabel(q, g, false); t = segText(q, g, false); on = g < q.length; } else if (id.endsWith("_aux")) { l = segLabel(q, g, true); t = segText(q, g, true); on = g < q.length; } else if (id.endsWith("length")) l = "Length"; else if (id.contains("resp")) l = "Resp"; else if (id == "#val") { t = S(juce::roundToInt(value.get() * 100)) + "%"; on = held; } else if (id.endsWith("_fill")) { l = "Fill"; t = S(juce::jmin(q.rhythm[z].fill, q.rhythm[z].steps)); }
			else if (id.endsWith("pshape")) l = "Shape"; else if (id.endsWith("pshapespread")) l = "Sh Spr"; else if (id.endsWith("pphasespread")) l = "Ph Spr"; else if (id.endsWith("pcouple")) l = "Couple"; else if (! id.startsWithChar('#')) l = d->param.getName(64).fromLastOccurrenceOf(" ", false, false); d->set(l, t, on); }
	} else { for (auto& d : slots) if (d) d->set(d->id == "env_attack" ? "Attack" : d->id == "env_decay" ? "Decay" : "Rate", {}, true); }
	if (flash > 0) { flash -= .025; if (flash <= 0) { ghost->full = false; ghost->repaint(); } }
}
int TableOscEditor::destAt(juce::Point<float> p) const
{
	for (auto* d : dials) if (d->dest >= 0) { const auto q = d->getBounds().toFloat(); if (p.getDistanceFrom({ q.getCentreX(), q.getY() + d->cy }) < d->r + 14) return d->dest; }
	if (matrix->getBounds().toFloat().contains(p)) return matrix->cell(p - matrix->getPosition().toFloat()).x; return -1;
}
void TableOscEditor::link(int src, int dst)
{
	int empty = -1; for (int k = 0; k < cexmod::kLinks; ++k) { const int s = choice(linkId(k, "src")); if (s == src + 1 && choice(linkId(k, "dst")) == dst) return; if (s == 0 && empty < 0) empty = k; }
	if (empty < 0) { flash = 1.5; ghost->full = true; ghost->repaint(); return; } setTo(param(linkId(empty, "dst")), (float) dst); setTo(param(linkId(empty, "amt")), .3f); setTo(param(linkId(empty, "src")), (float) (src + 1));
}

// ---------------------------------------------------------------- file
void TableOscEditor::choose() { chooser = std::make_unique<juce::FileChooser>("Load a wavetable (frames of 2048 samples) or a single cycle", juce::File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) { if (c.getResult().existsAsFile()) open(c.getResult()); }); }
void TableOscEditor::open(const juce::File& f) { if (! proc.load(f)) juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Cex TableOsc", "This file cannot be read: " + f.getFileName(), this); }
void TableOscEditor::fileDragEnter(const juce::StringArray&, int, int) { table->setAlpha(.6f); }
void TableOscEditor::fileDragExit(const juce::StringArray&) { table->setAlpha(1); }
void TableOscEditor::filesDropped(const juce::StringArray& f, int, int) { table->setAlpha(1); if (! f.isEmpty()) open(juce::File(f[0])); }
