#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexgendy::N;

namespace {
constexpr float px = 70, pw = 530, mid = 182, hh = 74, cycle = 400, bx = 130, bw = 458, by = 287, kx = 130, kStepX = 58.75f, kw = 54.75f, kh = 26, ky[] { 320, 351 };      // il poligono, la riga dell'intonazione, i tasti delle leggi
constexpr const char* kLaw[] { "Uni", "Cau", "Log", "Hyp", "Asn", "Exp", "Poi" };
float pitchX(double st) { return bx + bw / 2 * (1 + (float) (st < 0 ? -std::sqrt(juce::jmin(-st, 24.0) / 24) : std::sqrt(juce::jmin(st, 24.0) / 24))); }
}

struct GendyEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "GENDY", "a waveform that rewrites itself at every cycle"); cex::panel::frame(g, 36, 414, 198, 280, "POLYGON"); cex::panel::frame(g, 244, 414, 198, 280, "MIX"); text(g, "polygon", 202, 624, bahn(11), ivory); }
};

// ---------------------------------------------------------------- un ciclo dell'onda, l'intonazione delle voci, le due leggi
struct GendyEditor::Scope : juce::Component, juce::SettableTooltipClient
{
	GendyProcessor& p; GendyEditor& ed; juce::ParameterAttachment spread; GendyProcessor::View v; cexgendy::Settings s; std::array<cexgendy::Polygon, 14> past; int count = 0, ticks = 0, newest = -1; double age = 0, shown = 0; bool dragging = false;
	Scope(GendyEditor& e) : p(e.gendy), ed(e), spread(e.param("spread"), [](float) {}), s(p.settings()) { setTitle("Polygon"); setTooltip("Drag a ring on the pitch line to set Spread; click a law to choose how the points move"); setOpaque(true); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	bool ring(juce::Point<float> q) const { return q.getDistanceFrom({ pitchX(s.spread * s.mirror), by }) < 11 || q.getDistanceFrom({ pitchX(-s.spread * s.mirror), by }) < 11; }
	static juce::Rectangle<float> cell(int r, int i) { return { kx + kStepX * (float) i, ky[r], kw, kh }; }      // la prima colonna, solo per i tempi, e' "same"
	static int law(juce::Point<float> q) { for (int r = 0; r < 2; ++r) for (int i = r == 0; i < 8; ++i) if (cell(r, i).contains(q)) return r * 8 + i; return -1; }
	void mouseMove(const juce::MouseEvent& e) override { const auto q = to(e); setMouseCursor(ring(q) ? juce::MouseCursor::LeftRightResizeCursor : law(q) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const auto q = to(e); if (ring(q)) { dragging = true; spread.beginGesture(); } else if (const int k = law(q); k >= 0) { setTo(ed.param(k < 8 ? "alaw" : "dlaw"), (float) (k < 8 ? k - 1 : k - 8)); s = p.settings(); repaint(); } }
	void mouseDrag(const juce::MouseEvent& e) override { if (! dragging) return; const double z = (to(e).x - bx - bw / 2) / (bw / 2); spread.setValueAsPartOfGesture((float) juce::jlimit(0.0, cexgendy::kSpreadSpan, juce::jmin(1.0, z * z) * 24 / s.mirror)); }
	void mouseUp(const juce::MouseEvent&) override { if (dragging) spread.endGesture(); dragging = false; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (ring(to(e))) spread.setValueAsCompleteGesture(2); }
	void advance()
	{
		s = p.settings(); v = p.getView(); const auto& q = v.voice[(size_t) v.newest]; if (v.newest != newest || q.age < age || v.now.n != past[0].n) count = 0; newest = v.newest; age = q.age;
		if (v.sounding || count == 0) { std::move_backward(past.begin(), past.end() - 1, past.end()); past[0] = v.now; count = juce::jmin(count + 1, (int) past.size()); } if (ticks++ % 10 == 0) shown = q.drift; repaint();
	}
	// i vertici sullo schermo; l'ultimo e' l'inizio del ciclo dopo
	static std::array<juce::Point<float>, N + 1> place(const cexgendy::Polygon& q) { std::array<juce::Point<float>, N + 1> a; float x = px; for (int i = 0; i <= q.n; ++i) { a[(size_t) i] = { x, mid - q.height[(size_t) (i % q.n)] * hh }; if (i < q.n) x += juce::jmin(2000.0f, cycle / (float) q.n * std::exp2(q.semi[(size_t) i] / 12)); } return a; }
	static void lines(G& g, const std::array<juce::Point<float>, N + 1>& a, int n, float w) { juce::Path q; q.startNewSubPath(a[0]); for (int i = 1; i <= n; ++i) q.lineTo(a[(size_t) i]); g.strokePath(q, juce::PathStrokeType(w, juce::PathStrokeType::curved)); }
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const auto& nv = v.voice[(size_t) v.newest]; const bool live = v.sounding && nv.amp > .0005; const float on = live ? 1.0f : .5f; const auto level = [&](double b, int d) { return clip01((float) (b + (live ? v.sum[(size_t) d] : 0))); }; const float ln = level(s.line, cexgendy::dLine), cu = level(s.curve, cexgendy::dCurve), sp = level(s.step, cexgendy::dStep);
		text(g, "one cycle of " + noteName(live ? nv.note : 60), px, 81, bahn(14, true), phosphor, 1); { float x = 210; for (const auto& [n, c, k] : { std::tuple<const char*, C, float> { "Line", phosphor, ln }, { "Curve", colR, cu }, { "Step", colL, sp } }) { const C z = c.withAlpha(k > .01f ? 1.0f : .3f); g.setColour(z); g.fillRect(x, 81.0f, 10.0f, 2.0f); text(g, n, x + 14, 82, bahn(10.5f), z, 1); x += 52; } }
		text(g, S(s.points) + " points   " + signedText((float) shown, 2) + " st", px + pw, 81, bahn(12), phosphor, -1);
		g.setColour(fineGrid); for (const float q : { -.5f, 0.0f, .5f }) g.fillRect(px, mid - q * hh, pw, 1.0f); g.setColour(ivory.withAlpha(.55f)); g.fillRect(px, mid - hh - 2, pw, 2.0f); g.fillRect(px, mid + hh, pw, 2.0f); text(g, "mirror", px + pw, mid - hh - 8, bahn(9.5f), dimGreen, -1); text(g, "mirror", px + pw, mid + hh + 9, bahn(9.5f), dimGreen, -1); dashed(g, px + cycle, mid - hh, px + cycle, mid + hh, marker.withAlpha(.7f)); text(g, "end of the cycle, if in tune", px + cycle, mid + hh + 9, bahn(9.5f), dimGreen);
		if (const int n = v.now.n; n > 1) {
			juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<float>(px - 6, mid - hh - 6, pw + 12, 2 * hh + 12).toNearestInt()); for (int i = count - 1; i > 0; --i) { g.setColour(phosphor.withAlpha((.05f + .022f * (float) (14 - i)) * on)); lines(g, place(past[(size_t) i]), n, 1); }
			const auto a = place(v.now); if (ln > .01f) { g.setColour(phosphor.withAlpha((.35f + .65f * ln) * on)); lines(g, a, n, 2); }
			if (cu > .01f) { juce::Path q; q.startNewSubPath(a[0]); for (size_t i = 0; i < (size_t) n; ++i) for (int j = 1; j <= 10; ++j) { const float f = (float) j / 10; q.lineTo(a[i].x + (a[i + 1].x - a[i].x) * f, a[i].y + (a[i + 1].y - a[i].y) * (.5f - .5f * std::cos(kPi * f))); } g.setColour(colR.withAlpha((.3f + .7f * cu) * on)); g.strokePath(q, juce::PathStrokeType(2)); }
			if (sp > .01f) { juce::Path q; q.startNewSubPath(a[0]); for (size_t i = 0; i < (size_t) n; ++i) { q.lineTo(a[i + 1].x, a[i].y); if (i + 1 < (size_t) n) q.lineTo(a[i + 1]); } g.setColour(colL.withAlpha((.3f + .7f * sp) * on)); g.strokePath(q, juce::PathStrokeType(2)); }
			g.setColour(marker.withAlpha(on)); for (size_t i = 0; i < (size_t) n; ++i) circ(g, a[i].x, a[i].y, 3.6f); g.fillRect(a[(size_t) n].x - .8f, mid - hh, 1.6f, 2 * hh);
		}
		// l'intonazione: la fascia fra i due specchi di Spread, una tacca per voce
		const double b = s.spread * s.mirror; text(g, "pitch", px, by, bahn(11), dimGreen, 1); g.setColour(strongGrid); g.fillRect(bx, by - 1, bw, 2.0f); const float x0 = pitchX(s.low ? -24 : -b); g.setColour(phosphor.withAlpha(.22f)); g.fillRect(x0, by - 4, pitchX(b) - x0, 8.0f);
		for (const int k : { -12, -5, -1, 0, 1, 5, 12 }) { const float x = pitchX(k); g.setColour(strongGrid); g.fillRect(x, by - 7, 1.0f, 14.0f); text(g, k == 0 ? S("note") : signedText((float) k, 0), x, by + 15, bahn(9.5f), dimGreen); }
		for (int i = 0; i < cexmod::kVoices; ++i) if (const auto& q = v.voice[(size_t) i]; q.amp > .001) { g.setColour(voiceTint(i).withAlpha(juce::jlimit(.15f, 1.0f, (float) q.amp * 1.5f))); g.fillRect(pitchX(q.drift) - 1.3f, by - 9, 2.6f, 18.0f); }
		for (const double z : { -b, b }) { const float x = pitchX(z); g.setColour(glass); circ(g, x, by, 6); g.setColour(marker); g.drawEllipse(x - 6, by - 6, 12, 12, 2); }
		for (int r = 0; r < 2; ++r) {
			text(g, r ? "time law" : "height law", px, ky[r] + 13, bahn(11.5f), marker, 1);
			for (int i = r == 0; i < 8; ++i) { const auto k = cell(r, i); const bool lit = r ? s.dlaw == i : s.alaw == i - 1; const C ink = lit ? glass : phosphor; g.setColour(lit ? phosphor : phosphor.withAlpha(.07f)); g.fillRoundedRectangle(k, 3); if (! lit) { g.setColour(strongGrid); g.drawRoundedRectangle(k, 3, 1); } if (i == 0) { text(g, "same", k.getCentreX(), k.getCentreY() + .5f, bahn(11.5f), ink); continue; } text(g, kLaw[i - 1], k.getX() + 5, k.getCentreY() + .5f, bahn(11), ink, 1); g.setColour(ink.withAlpha(.8f)); for (int j = 0; j < 25; ++j) { const float z = chart[(size_t) (i - 1)][(size_t) j] * 17; g.fillRect(k.getX() + 27 + (float) j, k.getBottom() - 4 - z, 1.0f, z); } }
		}
	}
	const std::array<std::array<float, 25>, cexgendy::kLaws> chart = [] { std::array<std::array<float, 25>, cexgendy::kLaws> t {}; for (int d = 0; d < cexgendy::kLaws; ++d) { auto& h = t[(size_t) d]; for (int i = 0; i < 20000; ++i) h[(size_t) juce::jlimit(0, 24, (int) ((cexgendy::law(d, (i + .5) / 20000) + 1) * 12.5))] += 1; const float m = *std::max_element(h.begin(), h.end()); for (auto& x : h) x /= m; } return t; }();
};

// ---------------------------------------------------------------- montaggio
GendyEditor::GendyEditor(GendyProcessor& p) : Panel(p, { { "Amp St", "astep" }, { "Dur St", "dstep" }, { "Spread", "spread" }, { "Mirror", "mirror" }, { "Line", "line" }, { "Curve", "curve" }, { "Step", "step" }, { "Saw", "saw" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to polygon"), gendy(p)
{
	face = std::make_unique<Plate>(); scope = std::make_unique<Scope>(*this); assemble(*face, *scope);
	const auto toggle = [this](const char* id, const char* name, float x, float w) { push(name, x, 430, w, 24, [this, id] { setTo(param(id), choice(id) ? 0.0f : 1.0f); }, [this, id] { return choice(id) == 1; }); };
	row("order", { "1st", "2nd" }, 44, 430, 48, 46, 24, 12.5f); toggle("low", "Low 3 Hz", 142, 84); toggle("sawsync", "Restart Saw every cycle", 252, 182); push("New", 177, 586, 50, 26, [this] { gendy.renew(); });
	dial("astep", 68, 494); dial("dstep", 135, 494); dial("spread", 202, 494); dial("points", 68, 600); dial("mirror", 135, 600); dial("line", 276, 494); dial("curve", 343, 494); dial("step", 410, 494); dial("saw", 276, 600); dial("sub", 343, 600); dial("velo", 631, 600); dial("level", 695.5f, 600);
	finish();
}
GendyEditor::~GendyEditor() = default;
void GendyEditor::advance(bool visible) { if (visible) scope->advance(); }
