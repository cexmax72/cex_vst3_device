#include "Editor.h"

using namespace cex::panel; using namespace cexam; using S = juce::String; using P = AmenBreakProcessor;
namespace {
const C kRowCol[kRows] { rgb(0xff8a72), rgb(0xd8d8d0), rgb(0x7cbcf0), rgb(0xffb347) }, kCol[kSounds] { rgb(0xffb347), rgb(0x7cbcf0), rgb(0x5f8fc0), rgb(0xd8d8d0), rgb(0xff8a72) }, kBar[4] { rgb(0x62c8ff), rgb(0xb9a2ff), rgb(0xffb347), rgb(0xff86c8) };
constexpr int kRowSound[kRows] { Crash, Ride, Snare, Kick };
constexpr const char* kLetters = "ABCDEFGH"; S letter(int i) { return S::charToString((juce::juce_wchar) kLetters[i]); }
void setParam(juce::RangedAudioParameter& p, float real) { const float v = p.convertTo0to1(real); if (std::abs(v - p.getValue()) > 1e-6f) p.setValueNotifyingHost(v); }
void whole(juce::RangedAudioParameter& p, float real) { p.beginChangeGesture(); setParam(p, real); p.endChangeGesture(); }
juce::Font f(float px, bool b = false) { return bahn(px, b); }
constexpr float X0 = 104, GW = 1044, CW = GW / 64, Y1 = 104, RH = 22, Y2 = Y1 + 4 * RH, Y3 = 270;           // le due griglie e le fasce in mezzo
constexpr float KX = 556, KS = 16;                                                                             // la fila delle 16 variazioni
constexpr float BW = 212, BY = 98, BH = 150; constexpr float boxX(int i) { return 60 + (float) i * (BW + 5); }       // i riquadri dei suoni
constexpr float GY = 262, GH = 116, DX = 590, DW = 272, TX = 872, TW = 276;
}

// ---------------------------------------------------------------- lamiera
struct AmenBreakEditor::Plate : juce::Component
{
	Plate() { setInterceptsMouseClicks(false, false); setOpaque(true); setBufferedToImage(true); }
	void paint(G& g) override
	{
		background(g, "AMENBREAK", "one break, cut and put together again"); bezel(g, 342, 1128);
		frame(g, 36, 414, 226, 280, "PATTERN"); frame(g, 272, 414, 256, 280, "CHOP"); frame(g, 538, 414, 216, 280, "KIT"); frame(g, 764, 414, 150, 280, "GROOVE"); frame(g, 924, 414, 240, 280, "OUT");
		text(g, "Speed", 46, 596, f(11.5f), faint, 1); text(g, "Notes", 46, 626, f(11.5f), faint, 1); text(g, "Slice", 282, 574, f(11.5f), faint, 1); text(g, "Repeat", 282, 603, f(11.5f), faint, 1); text(g, "late like the drummer", 839, 442, f(11.5f), faint); text(g, "at the tempo of the DAW", 839, 582, f(11.5f), faint);
	}
};

// ---------------------------------------------------------------- schermo
struct AmenBreakEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	P& proc; AmenBreakEditor& ed; int page = 0; juce::String message; juce::uint32 until = 0; std::array<Cooked, kSteps> now; std::array<std::array<float, 200>, kSounds> wave {}; int waveVersion = -1;
	Screen(P& p, AmenBreakEditor& e) : proc(p), ed(e) { setTitle("Cut map"); setOpaque(false); now = p.heard(); }
	juce::RangedAudioParameter& par(const S& id) const { return *proc.apvts.getParameter(id); }
	float val(const S& id) const { return proc.apvts.getRawParameterValue(id)->load(); }
	bool muted(int t) const { return val(P::soundId(t, P::Mute)) > .5f; }
	int step() const { return juce::jlimit(0, 63, (int) proc.shown.pos.load()); }

	void advance()
	{
		if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > until) message.clear(); now = proc.heard();
		if (waveVersion != proc.soundVersion()) {
			waveVersion = proc.soundVersion();
			for (int t = 0; t < kSounds; ++t) { const auto& s = proc.sound(t); auto& w = wave[(size_t) t]; const int n = s.size(); float top = 1e-6f; w.fill(0); for (int c = 0; c < (s.stereo ? 2 : 1); ++c) for (int i = 0; i < n; ++i) { auto& q = w[(size_t) ((juce::int64) i * 200 / n)]; q = juce::jmax(q, std::abs(s.ch[c][(size_t) i])); top = juce::jmax(top, q); } for (auto& q : w) q /= top; }
		}
		repaint();
	}
	static void tab(G& g, const S& s, float x, float y, float w, bool on, C c) { if (on) { g.setColour(c); g.fillRect(x, y, w, 17.0f); } else { g.setColour(strongGrid); g.drawRect(x, y, w, 17.0f, 1.0f); } text(g, s, x + w / 2, y + 8.5f, f(11, true), on ? glass : marker); }
	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(-48, -66)); g.reduceClipRegion(juce::Rectangle<int>(48, 66, 1104, 318)); header(g); if (page == 0) cutMap(g); else soundPage(g);
	}
	void header(G& g) const
	{
		text(g, page ? "sounds and groove" : "cut map", 60, 81, f(14, true), phosphor, 1); if (page == 0) text(g, "pattern " + letter(proc.pattern()) + ": click for hit, light, off", 130, 81, f(11.5f), dimGreen, 1);
		const int keep = proc.value("variation"), v = proc.shown.on ? proc.shown.variation.load() : -1; text(g, "keep a variation", KX - 8, 81, f(11), dimGreen, -1);
		for (int i = 0; i < kVariations; ++i) { const juce::Rectangle<float> r(KX + (float) i * KS, 73, KS - 2, 16); const bool k = keep == i + 1, p = v == i; g.setColour(k ? colL : phosphor.withAlpha(p ? .85f : .1f)); g.fillRect(r); if (k && p) { g.setColour(marker); g.drawRect(r, 1.5f); } text(g, S(i + 1), r.getCentreX(), 81, f(9.5f, true), k || p ? glass : dimGreen); }
		const int bar = proc.shown.bar; text(g, S(bar + 1) + " . " + S((step() >> 2 & 3) + 1), 856, 81, f(11.5f), phosphor, -1);
		text(g, message.isNotEmpty() ? message : S(proc.shown.bpm.load(), 1).replace(".0", "") + " bpm   " + (v == kPlain ? S("slice ") + S((step() >> 2) + 1) : v == kFill || (v < 0 && proc.value("fill")) ? S("Fill") : "variation " + S((v < 0 ? juce::jmax(0, keep - 1) : v) + 1)), 1020, 81, f(11.5f), message.isNotEmpty() ? colL : dimGreen, -1);
		tab(g, "Break", 1032, 72, 56, page == 0, phosphor); tab(g, "Sound", 1090, 72, 56, page == 1, phosphor);
	}
	static void box(G& g, float x, float y, float w, float h, C c = strongGrid) { g.setColour(c); g.drawRect(x, y, w, h, 1.0f); }
	void cutMap(G& g) const
	{
		const int pat = proc.pattern(); const auto st = proc.settings(); const bool run = proc.shown.on, fill = st.play.fill; const int L = fill ? 2 : kSliceSteps[st.play.chop.slice], at = step(); std::array<bool, kSounds> mu; for (int t = 0; t < kSounds; ++t) mu[(size_t) t] = muted(t);
		const auto fb = f(11.5f, true), fs = f(10); for (int i = 0; i < 4; ++i) { text(g, "bar " + S(i + 1), X0 + (float) i * GW / 4 + 4, 96, fs, dimGreen, 1); if (i) { g.setColour(strongGrid); g.fillRect(X0 + (float) i * GW / 4, 91.0f, 1.0f, 10.0f); } }
		// il pattern com'e' scritto; i passi che nessuno usa sono scuri
		for (int b = 0; b < 16; ++b) { g.setColour(phosphor.withAlpha(b % 2 ? .035f : .085f)); g.fillRect(X0 + (float) b * 4 * CW, Y1, 4 * CW, 4 * RH); }
		std::array<bool, kSteps> used {}; for (const auto& q : now) used[(size_t) q.src] = true; if (run) { g.setColour(marker.withAlpha(.2f)); g.fillRect(X0 + (float) now[(size_t) at].src * CW, Y1, CW, 4 * RH); }
		for (int r = 0; r < kRows; ++r) {
			text(g, kRowNames[r], X0 - 8, Y1 + ((float) r + .5f) * RH, fb, kRowCol[r], -1); g.setColour(fineGrid); g.fillRect(X0, Y1 + (float) r * RH, GW, 1.0f);
			for (int s = 0; s < kSteps; ++s) if (const int v = bank().get(pat, r, s)) { const float h = (RH - 4) * (v > 1 ? 1.0f : .42f); g.setColour(kRowCol[r].withAlpha((mu[(size_t) (r == 2 && v == 1 ? (int) Ghost : kRowSound[r])] ? .25f : 1.0f) * (v > 1 ? .95f : .6f))); g.fillRect(X0 + (float) s * CW + .8f, Y1 + (float) (r + 1) * RH - 2 - h, CW - 1.6f, h); }
		}
		g.setColour(glass.withAlpha(.62f)); for (int s = 0; s < kSteps; ++s) if (! used[(size_t) s]) g.fillRect(X0 + (float) s * CW, Y1, CW, 4 * RH); box(g, X0, Y1, GW, 4 * RH);
		// una fascia per pezzo, dal punto da cui viene
		int moved = 0; const float m = (Y2 + Y3) / 2, ww = (float) L * CW;
		for (int j = 0; j < 64 / L; ++j) {
			const int src = now[(size_t) (j * L)].src; const bool mv = src != j * L, lit = run && at / L == j; moved += mv; const float a = X0 + (float) src * CW, b = X0 + (float) (j * L) * CW; const C c = mv ? kBar[src >> 4] : phosphor;
			juce::Path p; p.startNewSubPath(a + 1, Y2 + 2); p.cubicTo(a + 1, m, b + 1, m, b + 1, Y3 - 2); p.lineTo(b + ww - 1, Y3 - 2); p.cubicTo(b + ww - 1, m, a + ww - 1, m, a + ww - 1, Y2 + 2); p.closeSubPath(); g.setColour(c.withAlpha(lit ? .75f : mv ? .34f : .08f)); g.fillPath(p); if (mv) { g.setColour(c.withAlpha(.7f)); g.strokePath(p, juce::PathStrokeType(1)); }
		}
		// quello che si sente
		for (int s = 0; s < kSteps; ++s) { const auto& q = now[(size_t) s]; g.setColour(q.src != s ? kBar[q.src >> 4].withAlpha(.13f) : phosphor.withAlpha((s >> 2) % 2 ? .03f : .07f)); g.fillRect(X0 + (float) s * CW, Y3, CW, 4 * RH); }
		for (int r = 0; r < kRows; ++r) {
			text(g, kRowNames[r], X0 - 8, Y3 + ((float) r + .5f) * RH, fb, kRowCol[r], -1); g.setColour(fineGrid); g.fillRect(X0, Y3 + (float) r * RH, GW, 1.0f);
			for (int s = 0; s < kSteps; ++s) {
				const auto& q = now[(size_t) s]; const auto& o = q.row[(size_t) r]; if (o.dropped) { box(g, X0 + (float) s * CW + 2, Y3 + (float) r * RH + 4, CW - 4, RH - 7, kRowCol[r].withAlpha(.55f)); continue; } if (o.vel <= 0) continue;
				for (int i = 0; i < o.hits; ++i) { const float len = (float) (1 - q.late) / (float) o.hits * CW, x = X0 + ((float) s + (float) q.late) * CW + (float) i * len, h = (RH - 4) * (o.cell > 1 ? 1 - .14f * (float) i : .42f); g.setColour((o.added ? phosphor : kRowCol[r]).withAlpha((mu[(size_t) o.sound] ? .25f : 1.0f) * (o.cell > 1 ? .95f : .75f))); g.fillRect(x + .8f, Y3 + (float) (r + 1) * RH - 2 - h, juce::jmax(1.4f, len - 1.4f), h); }
			}
		}
		if (run) { g.setColour(marker); g.fillRect(X0 + (float) (proc.shown.pos.load() / 64) * GW - .7f, Y3, 1.4f, 4 * RH); } box(g, X0, Y3, GW, 4 * RH);
		const float y = Y3 + 4 * RH + 11; text(g, "what you hear", 60, y, f(11.5f, true), phosphor, 1); text(g, "from:", 150, y, f(10.5f), dimGreen, 1); for (int i = 0; i < 4; ++i) { g.setColour(kBar[i]); g.fillRect(184 + (float) i * 52, y - 4, 8.0f, 8.0f); text(g, "bar " + S(i + 1), 196 + (float) i * 52, y, f(10.5f), marker, 1); }
		text(g, S(moved) + " of " + S(64 / L) + " slices moved", 560, y, f(11.5f), colL); text(g, "green: added ghost   outline: dropped hit   narrow: roll", 1148, y, f(10.5f), dimGreen, -1);
	}
	const Bank& bank() const { return proc.bank; }
	double lateMs(int i) const { const auto s = proc.settings(); return (kFeel[i] * s.play.chop.feel + (i & 1 ? s.play.chop.swing / 50 - 1 : 0)) * 60000 / proc.shown.bpm / kStepsPerBeat[s.play.speed]; }
	void soundPage(G& g) const
	{
		const float my = BY + BH / 2 + 6, hh = BH / 2 - 24;
		for (int t = 0; t < kSounds; ++t) {
			const float x = boxX(t); const C c = kCol[t]; const bool se = proc.selected == t, mu = muted(t); if (se) { g.setColour(c.withAlpha(.09f)); g.fillRect(x, BY, BW, BH); } box(g, x, BY, BW, BH, se ? c : strongGrid); text(g, kSoundNames[t], x + 7, BY + 11, f(12.5f, true), c, 1);
			g.setFont(f(10.5f)); g.setColour(dimGreen); g.drawText(proc.soundName(t), juce::Rectangle<float>(x + 50, BY + 3, BW - 56, 16), juce::Justification::centredLeft, true); const float dec = val(P::soundId(t, P::Decay)), len = (float) proc.sound(t).seconds();
			for (int k = 0; k < 200; ++k) { const float v = wave[(size_t) t][(size_t) k] * hh, d = v * (dec < .995f ? std::exp(-6.9f * (float) k / 200 / (dec * dec)) : 1.0f); g.setColour(ivory.withAlpha(.13f)); g.fillRect(x + 6 + (float) k, my - v, 1.0f, 2 * v + .5f); g.setColour(c.withAlpha(mu ? .25f : .85f)); g.fillRect(x + 6 + (float) k, my - d, 1.0f, 2 * d + .5f); }
			if (dec < .995f) { const float a = x + 6 + 200 * dec * dec; dashed(g, a, BY + 20, a, BY + BH - 16, colL); } if (const float h = proc.shown.heard[(size_t) t]; h >= 0 && h < (float) proc.sound(t).size()) { g.setColour(marker); g.fillRect(x + 6 + 200 * h / (float) proc.sound(t).size(), BY + 22, 1.2f, BH - 44); }
			text(g, S(len / std::pow(2.0f, val(P::soundId(t, P::Tune)) / 12), 2) + " s", x + 7, BY + BH - 9, f(10.5f), marker, 1); text(g, "drop a WAV here", x + BW - 46, BY + BH - 9, f(10), dimGreen, -1); tab(g, "mute", x + BW - 40, BY + BH - 18, 37, mu, c);
		}
		box(g, 60, GY, 520, GH); text(g, "groove: how late each sixteenth is", 68, GY + 11, f(11, true), marker, 1); text(g, "ms", 572, GY + 11, f(10.5f), dimGreen, -1); double top = 12; for (int i = 0; i < 16; ++i) top = juce::jmax(top, lateMs(i));
		for (int i = 0; i < 16; ++i) { const double l = lateMs(i); const float x = 70 + (float) i * 31.4f, h = (float) (l / top) * 56; g.setColour(phosphor.withAlpha(i % 4 ? .55f : .95f)); g.fillRect(x, GY + GH - 18 - h, 24.0f, h + 1); text(g, S(juce::roundToInt(l)), x + 12, GY + GH - 26 - h, f(9.5f, true), marker); text(g, i % 4 ? S::fromUTF8("\xc2\xb7") : S(i / 4 + 1), x + 12, GY + GH - 9, f(10), dimGreen); }
		{ box(g, DX, GY, DW, GH); text(g, "Drive and Crush", DX + 8, GY + 11, f(11, true), marker, 1); const float drv = val("drive"), crs = val("crush"), d = 1 + drv * drv * 20, nd = juce::jmin(1.0f, drv * 4), mk = std::pow(d, -.55f), q = std::pow(2.0f, 15 - 12 * std::sqrt(crs)); g.setColour(fineGrid); g.fillRect(DX, GY + 66, DW, 1.0f); g.fillRect(DX + DW / 2, GY + 20, 1.0f, GH - 22);
		  juce::Path p; for (int i = 0; i <= 260; ++i) { float v = (float) i / 130 - 1; v += (std::tanh(v * d) * mk - v) * nd; if (crs > .001f) v = std::round(v * q) / q; const juce::Point<float> a(DX + 6 + (float) i, GY + 66 - v * 44); i ? p.lineTo(a) : p.startNewSubPath(a); } g.setColour(phosphor); g.strokePath(p, juce::PathStrokeType(2)); text(g, crs > .001f ? S(44.1f * std::pow(2.0f, -4 * crs), 1) + " kHz" : S("clean"), DX + DW - 8, GY + GH - 10, f(10.5f), dimGreen, -1); }
		{ box(g, TX, GY, TW, GH); text(g, "Tone", TX + 8, GY + 11, f(11, true), marker, 1); for (const auto& [q, n] : { std::pair<float, const char*> { 100.0f, "100" }, { 1000.0f, "1k" }, { 10000.0f, "10k" } }) { const float u = std::log(q / 30) / std::log(20000.0f / 30) * TW; g.setColour(fineGrid); g.fillRect(TX + u, GY, 1.0f, GH); text(g, n, TX + u, GY + GH - 9, f(9.5f), dimGreen); }
		  const float t = val("tone"), lo = std::pow(10.0f, -9 * t / 20), hi = 1 / lo; juce::Path p; for (int i = 0; i <= (int) TW - 2; ++i) { const float w = 30 * std::pow(20000.0f / 30, (float) i / TW) / 900; const juce::Point<float> a(TX + 1 + (float) i, GY + 60 - 80 * std::log10(std::hypot(lo, hi * w) / std::hypot(1.0f, w))); i ? p.lineTo(a) : p.startNewSubPath(a); } g.setColour(phosphor); g.strokePath(p, juce::PathStrokeType(2)); }
	}

	// ---- mouse
	enum What { none, chop, decay, feel, dirt, tone, paintCells } what = none; int hs = 0, lastCell = -1, brush = 0; std::vector<juce::RangedAudioParameter*> held;
	juce::Point<float> at(const juce::MouseEvent& e) const { return e.position + juce::Point<float>(48, 66); }
	void grab(What w, std::initializer_list<S> ids) { what = w; held.clear(); for (const auto& i : ids) { held.push_back(&par(i)); held.back()->beginChangeGesture(); } }
	void mouseDown(const juce::MouseEvent& e) override
	{
		what = none; held.clear(); if (e.mods.isPopupMenu()) return; const auto p = at(e);
		if (p.y < 92) { if (p.x >= 1032 && p.x < 1146) page = p.x >= 1090; else if (const int i = (int) std::floor((p.x - KX) / KS); i >= 0 && i < kVariations) whole(par("variation"), proc.value("variation") == i + 1 ? 0.0f : (float) (i + 1)); repaint(); return; }
		if (page == 0) {
			if (p.x < X0 || p.x >= X0 + GW) return;
			if (p.y >= Y1 && p.y < Y2) { const int r = (int) ((p.y - Y1) / RH), s = (int) ((p.x - X0) / CW), v = bank().get(proc.pattern(), r, s); brush = v == 0 ? 2 : v - 1; hs = r; lastCell = s; what = paintCells; proc.bank.put(proc.pattern(), r, s, brush); }
			else if (p.y > Y2 && p.y < Y3) { grab(chop, { "chop" }); mouseDrag(e); } return;
		}
		if (p.y >= BY && p.y < BY + BH) {
			const int t = (int) std::floor((p.x - 60) / (BW + 5)); if (t < 0 || t >= kSounds || p.x > boxX(t) + BW) return; ed.select(t);
			if (p.y < BY + 20) proc.hear(t); else if (p.y >= BY + BH - 18) { if (p.x >= boxX(t) + BW - 40) whole(par(P::soundId(t, P::Mute)), muted(t) ? 0.0f : 1.0f); } else { hs = t; grab(decay, { P::soundId(t, P::Decay) }); mouseDrag(e); }
		}
		else if (p.y >= GY + 18 && p.y < GY + GH) { if (p.x >= 60 && p.x < 580) grab(feel, { "feel" }); else if (p.x >= DX && p.x < DX + DW) grab(dirt, { "drive", "crush" }); else if (p.x >= TX && p.x < TX + TW) grab(tone, { "tone" }); if (what != none) mouseDrag(e); }
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		const auto p = at(e);
		if (what == paintCells) { const int s = juce::jlimit(0, 63, (int) std::floor((p.x - X0) / CW)); if (s != lastCell) { for (int i = juce::jmin(s, lastCell); i <= juce::jmax(s, lastCell); ++i) proc.bank.put(proc.pattern(), hs, i, brush); lastCell = s; } }
		else if (what == chop) setParam(*held[0], clip01(1 - (p.y - Y2 - 8) / (Y3 - Y2 - 16)));
		else if (what == decay) setParam(*held[0], juce::jlimit(.05f, 1.0f, std::sqrt(juce::jlimit(.0025f, 1.0f, (p.x - boxX(hs) - 6) / 200))));
		else if (what == feel) setParam(*held[0], clip01(1 - (p.y - GY - 24) / (GH - 44)));
		else if (what == dirt) { setParam(*held[0], clip01((p.x - DX) / DW)); setParam(*held[1], clip01(1 - (p.y - GY - 24) / (GH - 34))); }
		else if (what == tone) { float v = juce::jlimit(-1.0f, 1.0f, -(p.y - GY - 60) / 38); if (std::abs(v) < .04f) v = 0; setParam(*held[0], v); }
	}
	void mouseUp(const juce::MouseEvent&) override { for (auto* q : held) q->endChangeGesture(); held.clear(); what = none; }
	void mouseMove(const juce::MouseEvent& e) override
	{
		const auto p = at(e); S t; if (p.y < 92) t = p.x >= KX && p.x < KX + KS * 16 ? "Click: always play this variation. Click again: back to Repeat" : ""; else if (page == 0) t = p.y < Y2 ? "Click: hit, light, off. Drag sideways to write more steps" : p.y < Y3 ? "Drag up or down: Chop" : ""; else if (p.y < BY + BH) t = p.y < BY + 20 ? "Click: hear the sound" : p.y < BY + BH - 18 ? "Drag sideways: Decay" : ""; else if (p.y > GY + 18) t = p.x < 580 ? "Drag up or down: Feel" : p.x < DX + DW ? "Drag: Drive and Crush" : "Drag up or down: Tone"; setTooltip(t);
	}
};

// ---------------------------------------------------------------- tasti e finestrelle
struct AmenBreakEditor::Button : juce::Component, juce::SettableTooltipClient
{
	juce::String lab; std::function<void(const juce::MouseEvent&)> go; std::function<bool()> lit, dim; int sound = -1, seen = -1;
	Button(const juce::String& s, std::function<void(const juce::MouseEvent&)> q, const juce::String& tip = {}) : lab(s), go(std::move(q)) { setTitle(s); setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	int state() const { return (lit && lit() ? 1 : 0) + (dim && dim() ? 2 : 0); }
	void refresh() { if (state() != seen) { seen = state(); repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { go(e); refresh(); } }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat().withHeight(sound < 0 ? (float) getHeight() : 28.0f), lab, lit && lit(), true, sound < 0 ? 12.5f : 11.0f); if (sound >= 0) { g.setColour(kCol[sound].withAlpha(dim() ? .2f : 1.0f)); g.fillRect(5, 29, getWidth() - 10, 2); } }
};
struct AmenBreakEditor::PatternKey : cex::panel::Key
{
	P& proc; int n, seen = -1; PatternKey(P& p, int i) : cex::panel::Key(*p.apvts.getParameter("pattern"), "pattern", (float) i, false, letter(i)), proc(p), n(i) {}
	int state() const { return (proc.bank.empty(n) ? 0 : 1) + (proc.shown.on && proc.shown.pattern == n ? 2 : 0); }
	void refresh() { if (const int s = state(); s != seen) { seen = s; repaint(); } }
	void paint(G& g) override { cex::panel::Key::paint(g); const int s = state(); if (s & 1) { g.setColour(lit() ? rgb(0x17181a) : phosphor); circ(g, 43, 7, 2); } if (s & 2) { g.setColour(phosphor); g.fillRect(10, 22, 30, 2); } }
};
struct AmenBreakEditor::Window : juce::Component, juce::SettableTooltipClient
{
	std::function<juce::String()> get; std::function<C()> col; std::function<void(int)> go; juce::String seen; C was;
	Window(std::function<juce::String()> s, std::function<C()> c, std::function<void(int)> next, const juce::String& tip) : get(std::move(s)), col(std::move(c)), go(std::move(next)) { setTooltip(tip); if (go) setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { const auto s = get(); const auto c = col(); if (s != seen || c != was) { seen = s; was = c; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (go && ! e.mods.isPopupMenu()) { go(e.position.x < 24 || e.mods.isShiftDown() ? -1 : 1); refresh(); } }
	void paint(G& g) override { const auto r = getLocalBounds().toFloat(); lcd(g, r); g.setFont(f(12.5f, go != nullptr)); g.setColour(col()); g.drawText(get(), r.withTrimmedLeft(go ? 24.0f : 10.0f).withTrimmedRight(go ? 24.0f : 6.0f), juce::Justification::centredLeft, true); if (go) { text(g, S::fromUTF8("\xe2\x80\xb9"), 12, r.getCentreY() - 1, f(15, true), phosphor); text(g, S::fromUTF8("\xe2\x80\xba"), r.getWidth() - 12, r.getCentreY() - 1, f(15, true), phosphor); } }
};
struct AmenBreakEditor::Meter : juce::Component
{
	P& proc; float v = -1; Meter(P& p) : proc(p) { setInterceptsMouseClicks(false, false); }
	void refresh() { const float n = clip01((dbOf(proc.shown.peak) + 48) / 54); if (std::abs(n - v) > .01f) { v = n; repaint(); } }
	void paint(G& g) override { for (int i = 0; i < 26; ++i) { g.setColour((float) i / 26 < v ? rgb(i > 22 ? 0xff5a3a : 0x5fe08e) : offBar); g.fillRect((float) i * 8.4f, 0.0f, 6.0f, 10.0f); } }
};
struct AmenBreakEditor::ClipBox : juce::Component, juce::SettableTooltipClient
{
	AmenBreakEditor& ed; bool dragging = false;
	ClipBox(AmenBreakEditor& e) : ed(e) { setTitle("MIDI clip"); setTooltip("Drag to a track: the four bars you hear, as a MIDI clip. Notes 36-40: kick, snare, ghost, ride, crash."); setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (dragging || e.getDistanceFromDragStart() < 5) return; const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Cex AmenBreak " + letter(ed.proc.pattern()) + ".mid"); if (! writeClip(ed.proc, file)) { ed.say("cannot write the MIDI clip"); return; }
		dragging = true; juce::Component::SafePointer<ClipBox> me(this); juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this, [me] { if (me != nullptr) me->dragging = false; });
	}
	void paint(G& g) override { const auto r = getLocalBounds().toFloat().reduced(1); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(r, 3); juce::Path p, q; p.addRoundedRectangle(r, 3); const float ds[] { 4, 3 }; juce::PathStrokeType(1.3f).createDashedStroke(q, p, ds, 2); g.setColour(phosphor); g.fillPath(q); text(g, S::fromUTF8("drag the 4 bars out as MIDI  \xe2\x80\xba"), (float) getWidth() / 2, (float) getHeight() / 2, f(12, true), phosphor); }
};
bool AmenBreakEditor::writeClip(const AmenBreakProcessor& p, const juce::File& file)
{
	double beats = 0; auto s = p.clip(beats); s.addEvent(juce::MidiMessage::endOfTrack(), beats * 960); juce::MidiFile m; m.setTicksPerQuarterNote(960); m.addTrack(s); file.deleteFile(); juce::FileOutputStream o(file); return o.openedOk() && m.writeTo(o);
}

// ---------------------------------------------------------------- montaggio
namespace { struct Clip { bool full = false; int which = 0; std::array<int, kRows * kSteps> cell {}; }; Clip clipboard; }        // vale per tutte le finestre aperte

AmenBreakEditor::AmenBreakEditor(AmenBreakProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H); auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p, *this); put(*screen, 48, 66, 1104, 318);
	auto btn = [&](const S& s, int x, int y, int w, int h, std::function<void(const juce::MouseEvent&)> go, const S& tip = {}) { auto* b = buttons.add(new Button(s, std::move(go), tip)); put(*b, x, y, w, h); return b; };
	auto key = [&](const char* id, const char* s, int x, int y, int w, int h, float v, bool tog, const char* tip = "") { auto* k = keys.add(new cex::panel::Key(*p.apvts.getParameter(id), id, v, tog, s)); k->setTooltip(tip); put(*k, x, y, w, h); };
	auto win = [&](std::function<S()> s, std::function<C()> c, std::function<void(int)> go, const S& tip, int x, int y, int w, int h) { put(*windows.add(new Window(std::move(s), std::move(c), std::move(go), tip)), x, y, w, h); };
	auto green = [] { return phosphor; }; auto turn = [this](const char* id, float v) { whole(*proc.apvts.getParameter(id), v); };
	// pattern
	for (int i = 0; i < kPatterns; ++i) put(*keys.add(new PatternKey(p, i)), 44 + i % 4 * 53, 430 + i / 4 * 29, 50, 26);
	win([this] { return S(kBreakNames[proc.bank.which(proc.pattern())]); }, green, [this](int d) { const int q = proc.pattern(), b = proc.bank.which(q); proc.bank.load(q, b == kEdited ? (d > 0 ? 0 : kEmpty) : (b + d + 7) % 7); }, "Click: load the next break in this pattern", 44, 493, 210, 24);
	btn("Copy", 44, 523, 68, 26, [this](const auto&) { auto& c = clipboard; const int q = proc.pattern(); c.full = true; c.which = proc.bank.which(q); for (int r = 0; r < kRows; ++r) for (int s = 0; s < kSteps; ++s) c.cell[(size_t) (r * kSteps + s)] = proc.bank.get(q, r, s); say("pattern copied"); });
	btn("Paste", 115, 523, 68, 26, [this](const auto&) { const auto& c = clipboard; if (! c.full) { say("nothing to paste"); return; } const int q = proc.pattern(); for (int r = 0; r < kRows; ++r) for (int s = 0; s < kSteps; ++s) proc.bank.put(q, r, s, c.cell[(size_t) (r * kSteps + s)]); proc.bank.setWhich(q, c.which); say("pattern pasted"); });
	btn("Clear", 186, 523, 68, 26, [this](const auto&) { proc.bank.load(proc.pattern(), kEmpty); say("pattern cleared"); });
	btn("Save what you hear", 44, 553, 210, 26, [this, turn](const auto&) { const int q = proc.save(); if (q < 0) { say("no empty pattern"); return; } turn("pattern", (float) q); say("saved in " + letter(q)); }, "The four bars you hear go into the first empty pattern. Turn Chop off to play them as they are");
	const char* sp[] { "1/2x", "1x", "2x" }; for (int i = 0; i < 3; ++i) key("speed", sp[i], 94 + i * 54, 583, 51, 26, (float) i, false); key("notes", "Sounds", 94, 613, 78, 26, 0, false, "Notes 36-40 (C1-E1) play the five sounds"); key("notes", "16 slices", 175, 613, 78, 26, 1, false, "Notes 36-51 (C1-D#2) play the sixteen quarters of the break while held");
	clipBox = std::make_unique<ClipBox>(*this); put(*clipBox, 44, 650, 210, 30);
	// chop
	auto dial = [&](const char* id, int x, int y, const char* tip = "") { auto* d = dials.add(new cex::panel::Dial(*p.apvts.getParameter(id), id, 15)); d->window = 50; d->namePx = 10.5f; d->valuePx = 11.5f; d->setTooltip(tip); content.addAndMakeVisible(d); d->place(x, y); };
	key("chopon", "Chop", 280, 430, 118, 26, 1, true, "Off: the pattern as it is written"); btn("New", 402, 430, 118, 26, [this, turn](const auto&) { proc.seed = 1 + juce::Random::getSystemRandom().nextInt(1000000); turn("variation", 0); say("new variations"); }, "Sixteen new variations");
	dial("chop", 307, 486, "How many slices are moved"); dial("ghost", 369, 486, "Light snares added"); dial("roll", 431, 486, "Hits that become rolls"); dial("drop", 493, 486, "Hits taken away");
	const char* sl[] { "1/8", "1/4", "1/2" }; for (int i = 0; i < 3; ++i) key("slice", sl[i], 330 + i * 64, 561, 62, 26, (float) i, false);
	const char* rp[] { "1", "2", "4", "8", "Hold" }; for (int i = 0; i < 5; ++i) { auto* b = btn(rp[i], 330 + i * 38, 590, i == 4 ? 38 : 36, 26, [turn, i](const auto&) { turn("repeat", (float) i); turn("variation", 0); }, i == 4 ? "Always the first variation" : "Bars before the next variation"); b->lit = [this, i] { return proc.value("repeat") == i && proc.value("variation") == 0; }; }
	key("fill", "Fill", 280, 624, 118, 56, 1, true, "Short slices, almost all moved, and many rolls"); key("stutter", "Stutter", 402, 624, 118, 56, 1, true, "Repeats the slice that is playing");
	// kit
	win([this] { return S(P::kKitNames[proc.kit()]); }, green, [this](int d) { const int k = (proc.kit() + d + P::kKits) % P::kKits; if (! proc.setKit(k)) say(S(P::kKitNames[k]) + ": samples not found"); }, "Click: next kit. User: the WAVs you loaded", 546, 430, 200, 24);
	for (int t = 0; t < kSounds; ++t) { auto* b = btn(kSoundNames[t], 546 + juce::roundToInt((float) t * 40.2f), 460, 39, 31, [this, t](const auto&) { select(t); }, "MIDI note " + S(P::kNote + t)); b->sound = t; b->lit = [this, t] { return proc.selected == t; }; b->dim = [this, t] { return screen->muted(t); }; }
	struct SoundDial : cex::panel::Dial { using cex::panel::Dial::Dial; juce::String name() const override { return param.getName(64).fromFirstOccurrenceOf(" ", false, false); } };
	for (int t = 0; t < kSounds; ++t) { for (int i = 0; i < 3; ++i) { auto* d = sounds.add(new SoundDial(*p.apvts.getParameter(P::soundId(t, i)), P::kSoundIds[i], 15)); d->window = 50; d->namePx = 10.5f; d->valuePx = 11.5f; content.addAndMakeVisible(d); d->place(580 + i * 66, 520); } auto* k = mutes.add(new cex::panel::Key(*p.apvts.getParameter(P::soundId(t, P::Mute)), "mute", 1, true, "Mute")); put(*k, 682, 622, 64, 58); }
	win([this] { return proc.soundName(proc.selected); }, [this] { return kCol[proc.selected]; }, nullptr, "The selected sound", 546, 592, 200, 22);
	btn("Load", 546, 622, 64, 58, [this](const juce::MouseEvent& e) {
		const int t = proc.selected; if (e.mods.isAltDown()) { proc.dropSound(t); say("your WAV is removed"); return; }
		chooser = std::make_unique<juce::FileChooser>("Sound for " + S(kSoundNames[t]), juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, t](const juce::FileChooser& c) { if (const auto q = c.getResult(); q.existsAsFile()) if (const auto m = proc.loadSound(t, q); m.isNotEmpty()) say(m); });
	}, "Choose a file. Alt+click: remove your file");
	btn("Hear", 614, 622, 64, 58, [this](const auto&) { proc.hear(proc.selected); }, "Play the sound once");
	// groove e uscita
	dial("feel", 804, 494, "The delays of the original drummer"); dial("swing", 874, 494); key("sync", "Sync", 772, 592, 134, 24, 1, true, "On: follows the DAW. Off: runs by itself at the same tempo"); key("play", "Play", 772, 622, 134, 58, 1, true, "Off: only the notes play");
	int i = 0; for (const char* s : { "punch", "drive", "crush", "tone", "room", "out" }) { dial(s, 968 + i % 3 * 76, i < 3 ? 494 : 606); ++i; } meter = std::make_unique<Meter>(p); put(*meter, 936, 437, 220, 10);
	select(p.selected); timerCallback(); const int w = p.editorWidth; setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440); setSize(w, w * H / W); startTimerHz(40);
}
AmenBreakEditor::~AmenBreakEditor() { stopTimer(); }
void AmenBreakEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void AmenBreakEditor::showPage(int p) { screen->page = p; screen->repaint(); }
void AmenBreakEditor::say(const juce::String& s) { screen->message = s; screen->until = juce::Time::getMillisecondCounter() + 2000; }
void AmenBreakEditor::select(int t) { proc.selected = t; for (int i = 0; i < sounds.size(); ++i) sounds[i]->setVisible(i / 3 == t); for (int i = 0; i < mutes.size(); ++i) mutes[i]->setVisible(i == t); }
int AmenBreakEditor::soundAt(int x, int y) const { const float k = (float) W / (float) juce::jmax(1, getWidth()), px = (float) x * k, py = (float) y * k; if (screen->page == 1 && py >= BY && py < BY + BH && px >= 60 && px < 1145) return juce::jlimit(0, kSounds - 1, (int) ((px - 60) / (BW + 5))); if (px >= 546 && px < 747 && py >= 460 && py < 492) return juce::jlimit(0, kSounds - 1, (int) ((px - 546) / 40.2f)); return proc.selected; }
bool AmenBreakEditor::isInterestedInFileDrag(const juce::StringArray& q) { return ! q.isEmpty() && juce::File(q[0]).hasFileExtension("wav;aif;aiff;flac"); }
void AmenBreakEditor::filesDropped(const juce::StringArray& q, int x, int y)
{
	const int t = soundAt(x, y); dropAt = -1; repaint(); int n = 0;                         // piu' file insieme: uno per suono, da quello in poi
	for (const auto& s : q) { if (t + n >= kSounds) break; if (const auto m = proc.loadSound(t + n, juce::File(s)); m.isNotEmpty()) { say(m); return; } ++n; } select(t); say(n == 1 ? S(kSoundNames[t]) + " loaded" : S(n) + " sounds loaded");
}
void AmenBreakEditor::paintOverChildren(juce::Graphics& g)
{
	if (dropAt < 0) return; g.addTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); const auto c = kCol[dropAt]; const auto r = screen->page == 1 ? juce::Rectangle<float>(boxX(dropAt), BY, BW, BH) : juce::Rectangle<float>(420, 186, 360, 90); g.setColour(glass.withAlpha(.92f)); g.fillRoundedRectangle(r, 3); g.setColour(c); g.drawRoundedRectangle(r, 3, 2); text(g, "drop: new " + S(kSoundNames[dropAt]).toLowerCase(), r.getCentreX(), r.getCentreY(), f(14, true), c);
}
void AmenBreakEditor::timerCallback()
{
	screen->advance(); meter->refresh(); for (auto* b : buttons) b->refresh(); for (auto* w : windows) w->refresh(); for (auto* k : keys) if (auto* q = dynamic_cast<PatternKey*>(k)) q->refresh(); if (! sounds[proc.selected * 3]->isVisible()) select(proc.selected);
}
