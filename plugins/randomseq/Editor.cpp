#include "Editor.h"

using namespace cex::panel; using namespace cexrq; using S = juce::String; using P = RandomSeqProcessor;
namespace {
const C kVoice[kVoices] { rgb(0x62c8ff), rgb(0xe6d84e), rgb(0xff8a72) }; const C kFrom[3] { colL, phosphor, colR }; const C kOff = rgb(0x6b6b64);
const S kLess = S::fromUTF8("\xe2\x80\xb9"), kMore = S::fromUTF8("\xe2\x80\xba"), kFlat = S::fromUTF8("\xe2\x99\xad"), kDot = S::fromUTF8("\xc2\xb7"), kTimes = S::fromUTF8("\xc3\x97");
S pitchName(int p) { static const char* n[] { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" }; const S s(n[p % 12]); return s.length() > 1 ? s.substring(0, 1) + kFlat : s; }
void whole(juce::RangedAudioParameter& p, float real) { p.beginChangeGesture(); const float v = p.convertTo0to1(real); if (std::abs(v - p.getValue()) > 1e-6f) p.setValueNotifyingHost(v); p.endChangeGesture(); }
juce::Font f(float px, bool b = false) { return bahn(px, b); }
// il pattern in parole
S describe(const Pattern& p, const Recipe& r)
{
	switch (r.model) {
		case Euclid: case Necklace: return S(p.hits) + " in " + S(p.n);
		case Sieve: return p.m1 == 0 ? S("no sieve") : S(p.m1) + kDot + S(p.s1) + S::fromUTF8(p.both ? " \xe2\x88\xa9 " : " \xe2\x88\xaa ") + S(p.m2) + kDot + S(p.s2);
		case DeBruijn: return "order " + S(p.order) + (p.n == 1 << p.order ? "" : ", cut");
		case Markov: return r.lock ? "locked" : "new every cycle";
		default: { S s; for (int i = 0; i < juce::jmin(p.count, 9); ++i) s << (i ? "+" : "") << (int) p.durations[(size_t) i]; if (p.count > 9) s << "+" << S::fromUTF8("\xe2\x80\xa6"); if (r.model == Composition) s << "   " << S(p.at + 1) << " of " << S(p.total); return s; }
	}
}
constexpr int kBack = 24, kAhead = 12; constexpr float RX = 92, RW = 1048, RY = 98, RH = 170, CW = RW / (kBack + kAhead), NOW = RX + kBack * CW;
}

// ---------------------------------------------------------------- lamiera
struct RandomSeqEditor::Plate : juce::Component
{
	Plate() { setInterceptsMouseClicks(false, false); setOpaque(true); setBufferedToImage(true); }
	void paint(G& g) override
	{
		background(g, "RANDOMSEQ", "random rhythms and notes, with a memory"); bezel(g, 342, 1128); frame(g, 36, 414, 336, 280, "T " + kDot + " RHYTHM"); frame(g, 382, 414, 154, 280, S::fromUTF8("D\xc3\x89J\xc3\x80 VU")); frame(g, 546, 414, 280, 280, "X " + kDot + " NOTES"); frame(g, 836, 414, 328, 280, "OUTPUT");
		text(g, "voices", 1003, 443, f(11.5f), faint, 1); for (int i = 0; i < kVoices; ++i) { g.setColour(kVoice[i]); g.fillRect(1049 + i * 38, 456, 26, 3); } text(g, "snapshots", 844, 576, f(11.5f), faint, 1); text(g, "drag out what", 1090, 660, f(11), faint, 1); text(g, "you just heard", 1090, 675, f(11), faint, 1);
	}
};

// ---------------------------------------------------------------- schermo
struct RandomSeqEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	P& proc; RandomSeqEditor& ed; juce::String message; juce::uint32 until = 0; int grab = 0; bool dragging = false; Screen(P& p, RandomSeqEditor& e) : proc(p), ed(e) { setTitle("Event roll"); }
	void advance() { if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > until) message.clear(); repaint(); }
	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(-48, -66)); g.reduceClipRegion(juce::Rectangle<int>(48, 66, 1104, 318)); const auto s = proc.settings(); const bool pt = s.pattern(), waits = proc.shown.waits; static const char* ck[] { "1/4", "1/8", "1/16", "1/32" };
		text(g, "event roll", 60, 81, f(14, true), phosphor, 1); text(g, "right of the line are the next steps, already drawn: turn a knob and they change", 190, 81, f(11.5f), dimGreen, 1);
		const S what = S(kModelNames[s.recipe.model]) + "  " + (pt ? describe(proc.pattern(), s.recipe) : s.sync ? S(ck[s.clock]) + (s.range == 0 ? S(" /4") : s.range == 2 ? " " + kTimes + "4" : S()) : S(juce::roundToInt(s.rate)) + " BPM");
		text(g, message.isNotEmpty() ? message : ! s.play ? S("Play is off") : waits ? S("waiting for the DAW to play") : what, 1140, 81, f(12, true), message.isNotEmpty() || ! s.play || waits ? colL : phosphor, -1);
		const auto past = proc.recent(kBack + 2), next = proc.coming(kAhead + 1); const int np = (int) past.size(); const float along = (float) juce::jlimit(0.0, 1.0, proc.shown.along.load()); const int span = s.wide ? 60 : 24, low = 60 + (s.octave - 3) * 12 + s.root - 2, rows = span + 5; const float rh = RH / (float) rows;
		const auto scale = scaleOf(s.scale); const int lv = s.fitLevel(1); unsigned allowed = 0; for (int i = 0; i < scale.n; ++i) if (lv && scale.d[(size_t) i].weight >= kWeights[lv - 1]) allowed |= 1u << juce::roundToInt(scale.d[(size_t) i].v * 12) % 12;
		{
			juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(RX, RY - 4, RW, 290).toNearestInt()); g.setColour(colR.withAlpha(.06f)); g.fillRect(NOW, RY, kAhead * CW, 262.0f);
			if (! s.drums) for (int p = low; p < low + rows; ++p) { const int c = (int) mod(p - s.root, 12); if (lv && ! (allowed >> c & 1)) continue; g.setColour(phosphor.withAlpha(c ? .035f : .1f)); g.fillRect(RX, RY + RH - (float) (p - low + 1) * rh, RW, juce::jmax(1.0f, rh - 1)); }
			const int L = pt ? s.recipe.length : s.length;
			auto column = [&](const Step& e, float a, bool ahead, bool cur) {
				g.setColour(mod(e.s, L) ? fineGrid : strongGrid); g.fillRect(a, RY, 1.0f, 262.0f); const float al = ahead ? .42f : cur ? 1.0f : .8f, move = juce::jlimit(-.45f, .45f, e.late); int many[kVoices] {}; for (int i = 0; i < e.n; ++i) ++many[e.hit[(size_t) i].voice]; From from = e.from; if (pt && e.n) from = e.hit[0].from;
				g.setColour(kFrom[from].withAlpha(ahead ? .5f : .9f)); g.fillRect(a + 1, RY + RH + 3, CW - 2, 4.0f);
				for (int v = 0; v < kVoices; ++v) for (int i = 0; i < e.n; ++i) if (const auto& h = e.hit[(size_t) i]; h.voice == v) {
					const bool on = s.on[(size_t) v]; const float at = a + (h.at / e.speed + move) * CW, share = many[v] > 1 ? 1 / ((float) many[v] + .5f) : 1.0f; g.setColour(kVoice[v].withAlpha(on ? al : .12f)); g.fillRect(at + 1, 278.0f + (float) v * 11, juce::jmax(2.0f, CW * share - 3), 8.0f); if (! on) continue;
					const float bw = juce::jmax(3.0f, CW * (float) s.gate / 100 * (many[v] > 1 ? .5f : 1.0f) - 2), by = s.drums ? RY + 20 + (float) v * 52 : RY + RH - (float) (h.pitch - low + 1) * rh, bh = s.drums ? 26.0f : juce::jmax(4.0f, rh - 1);
					if (s.drums || (h.pitch >= low && h.pitch < low + rows)) { if (ahead) { g.setColour(kVoice[v].withAlpha(.25f)); g.fillRect(at, by, bw, bh); g.setColour(kVoice[v].withAlpha(.95f)); g.drawRect(at, by, bw, bh, 1.3f); } else g.fillRect(at, by, bw, bh); }
					g.setColour(kVoice[v].withAlpha(al)); const float vh = (float) h.vel / 127 * 36; g.fillRect(at + (float) v * 3, 356 - vh, 2.5f, vh);
				}
			};
			for (int i = 0; i < np; ++i) column(past[(size_t) i], NOW - (along + (float) (np - 1 - i)) * CW, false, i == np - 1); for (size_t i = 0; i < next.size(); ++i) column(next[i], NOW + (1 - along + (float) i) * CW, true, false);
		}
		g.setColour(strongGrid); g.drawRect(RX, RY, RW, RH, 1.0f); g.setColour(marker); g.fillRect(NOW - 1, RY - 4, 2.0f, 264.0f); text(g, "now", NOW - 6, 92, f(11, true), marker, -1); const bool fixed = (s.recipe.lock || s.deja(true) == .5f) && s.dejaX && (pt || s.dejaT);
		text(g, fixed ? "next, fixed by the loop" : "next, as they stand now", NOW + 8, 92, f(10.5f), colR, 1); text(g, "click here: other notes", RX + RW - 6, 107, f(10), colR, -1);
		if (s.drums) { static const char* n[] { "kick", "snare", "hat" }; for (int i = 0; i < kVoices; ++i) text(g, n[i], 84, RY + 33 + (float) i * 52, f(11, true), kVoice[i], -1); }
		else for (int p = low; p < low + rows; ++p) if (const int c = (int) mod(p - s.root, 12); c == 0 || (c == 7 && span < 30)) text(g, pitchName((int) mod(p, 12)) + S(p / 12 - 2), 84, RY + RH - ((float) (p - low) + .5f) * rh, f(10.5f, true), marker, -1);
		for (int i = 0; i < kVoices; ++i) text(g, "voice " + S(i + 1), 84, 282 + (float) i * 11, f(9.5f), kVoice[i], -1); text(g, "velocity", 84, 340, f(10), dimGreen, -1);
		const float a = NOW - (float) proc.picked * CW; juce::Path br; br.startNewSubPath(a + 1, 366); br.lineTo(a + 1, 361); br.lineTo(NOW - 2, 361); br.lineTo(NOW - 2, 366); g.setColour(phosphor); g.strokePath(br, juce::PathStrokeType(2)); text(g, "drag out the last " + S(proc.picked) + (proc.picked == 1 ? " step  " : " steps  ") + kMore, NOW - 8, 373, f(11, true), phosphor, -1);
		float x = NOW + 8; for (int i = 0; i < 3; ++i) { static const char* n[] { "new", "from the loop", "jump in the loop" }; g.setColour(kFrom[i]); g.fillRect(x, 369.0f, 8.0f, 8.0f); text(g, n[i], x + 13, 373, f(10.5f), dimGreen, 1); x += i ? 90.0f : 48.0f; }
	}
	juce::Point<float> at(const juce::MouseEvent& e) const { return e.position + juce::Point<float>(48, 66); }
	// 1 = la graffa, 2 = la clip da trascinare, 3 = i passi che verranno
	int zone(juce::Point<float> p) const { if (p.x > NOW && p.x < RX + RW && p.y >= RY && p.y < RY + RH) return 3; if (p.x < RX || p.x > NOW) return 0; return p.y >= 356 && p.y < 366 ? 1 : p.y >= 366 && p.y < 382 && p.x > NOW - 190 ? 2 : 0; }
	void mouseDown(const juce::MouseEvent& e) override { grab = e.mods.isPopupMenu() ? 0 : zone(at(e)); if (grab == 3) { proc.otherNotes(); const auto s = proc.settings(); ed.say(s.dejaX || s.dejaT ? "other numbers in the memory" : "the memory is off"); } else if (grab == 1) mouseDrag(e); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (grab == 1) { proc.picked = juce::jlimit(1, kBack, juce::roundToInt((NOW - at(e).x) / CW)); repaint(); }
		else if (grab == 2 && ! dragging && e.getDistanceFromDragStart() > 5) { double b = 0; auto q = proc.lastSteps(proc.picked, b); juce::Component::SafePointer<Screen> me(this); dragging = ed.dragOut(*this, std::move(q), b, "RandomSeq " + S(proc.picked) + " steps", [me] { if (me != nullptr) me->dragging = false; }); grab = dragging ? 2 : 0; }
	}
	void mouseMove(const juce::MouseEvent& e) override { const int z = zone(at(e)); setTooltip(z == 1 ? "Drag: how many steps go into the clip" : z == 2 ? "Drag to a track: these steps as a MIDI clip" : z == 3 ? "Click: other numbers in the memory" : ""); setMouseCursor(z == 1 ? juce::MouseCursor::LeftRightResizeCursor : z == 2 ? juce::MouseCursor::DraggingHandCursor : z == 3 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
};

// ---------------------------------------------------------------- comandi
struct RandomSeqEditor::Button : juce::Component, juce::SettableTooltipClient
{
	juce::String lab; std::function<void()> go; std::function<bool()> use; bool was = true; Button(const juce::String& s, std::function<void()> q, std::function<bool()> u, const juce::String& tip) : lab(s), go(std::move(q)), use(std::move(u)) { setTitle(s); setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { if (use() != was) { was = ! was; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) go(); }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); drawKey(g, getLocalBounds().toFloat(), lab, false); if (! was) g.endTransparencyLayer(); }
};
// tasti e manopole che si sbiadiscono, o spariscono, quando il ritmo scelto non li usa
struct RandomSeqEditor::LiveKey : cex::panel::Key { using Key::Key; std::function<bool()> use; bool was = true; bool active() const override { return was; } void refresh() { if (use && use() != was) { was = ! was; repaint(); } } };
struct RandomSeqEditor::LiveDial : cex::panel::Dial { using Dial::Dial; std::function<bool()> use, here; bool was = true; bool active() const override { return was; } void refresh() { if (use && use() != was) { was = ! was; repaint(); } if (here) setVisible(here()); } };
struct RandomSeqEditor::Window : juce::Component, juce::SettableTooltipClient
{
	std::function<juce::String()> get; std::function<void(int)> go; std::function<bool()> use; juce::String seen; bool was = true;
	Window(std::function<juce::String()> s, std::function<void(int)> next, const juce::String& tip) : get(std::move(s)), go(std::move(next)) { setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { const auto s = get(); const bool u = ! use || use(); if (s != seen || u != was) { seen = s; was = u; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { go(e.position.x < 24 || e.mods.isShiftDown() ? -1 : 1); refresh(); } }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); const auto r = getLocalBounds().toFloat(); lcd(g, r); g.setFont(f(12.5f, true)); g.setColour(phosphor); g.drawText(get(), r.withTrimmedLeft(22).withTrimmedRight(20), juce::Justification::centredLeft, true); text(g, kLess, 11, r.getCentreY() - 1, f(15, true), phosphor); text(g, kMore, r.getWidth() - 11, r.getCentreY() - 1, f(15, true), phosphor); if (! was) g.endTransparencyLayer(); }
};
struct RandomSeqEditor::Label : juce::Component
{
	std::function<juce::String()> get; std::function<C()> col; int side; juce::String seen; C was; Label(std::function<juce::String()> s, std::function<C()> c, int a) : get(std::move(s)), col(std::move(c)), side(a) { setInterceptsMouseClicks(false, false); }
	void refresh() { const auto s = get(); const auto c = col(); if (s != seen || c != was) { seen = s; was = c; repaint(); } }
	void paint(G& g) override { text(g, seen, side ? 0.0f : (float) getWidth() / 2, (float) getHeight() / 2, f(11.5f), was, side); }
};
// Amount: a sinistra passi nuovi, in mezzo sempre lo stesso loop, a destra salti dentro il loop
struct RandomSeqEditor::Curve : juce::Component, juce::SettableTooltipClient
{
	P& proc; float v = -1; bool lock = false; Curve(P& p) : proc(p) { setTitle("Amount curve"); setTooltip("Drag: Amount. In the middle the loop repeats"); }
	void refresh() { const auto s = proc.settings(); if (s.amount != v || s.recipe.lock != lock) { v = s.amount; lock = s.recipe.lock; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { auto& p = *proc.apvts.getParameter("amount"); p.beginChangeGesture(); mouseDrag(e); } }
	void mouseDrag(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { proc.apvts.getParameter("amount")->setValueNotifyingHost(clip01((e.position.x - 8) / (float) (getWidth() - 16))); refresh(); } }
	void mouseUp(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) proc.apvts.getParameter("amount")->endChangeGesture(); }
	void paint(G& g) override
	{
		const float w = (float) getWidth(), h = 78; lcd(g, getLocalBounds().toFloat()); auto s = proc.settings(); s.recipe.lock = false; auto chance = [&](float a) { s.amount = a; const float q = 2 * s.deja(true) - 1; return q * q; }; juce::Path p; for (int i = 0; i <= 60; ++i) { const float a = (float) i / 60, x = 8 + a * (w - 16), y = h - 4 - chance(a) * (h - 22); i ? p.lineTo(x, y) : p.startNewSubPath(x, y); }
		g.setColour(phosphor.withAlpha(.6f)); g.strokePath(p, juce::PathStrokeType(1.8f)); text(g, "new", 20, 10, f(10.5f), colL); text(g, "jump", w - 22, 10, f(10.5f), colR); const float a = lock ? .5f : v, q = chance(a); g.setColour(marker); circ(g, 8 + a * (w - 16), h - 4 - q * (h - 22), 4.5f);
		const bool same = q < .005f; text(g, lock ? S("locked: same loop") : same ? S("same loop") : S(juce::roundToInt(q * 100)) + (a < .5f ? "% new steps" : "% jumps"), w / 2, h + 9, f(11, true), same ? phosphor : a < .5f ? colL : colR);
	}
};
// due ottave: chiari i tasti che Scale fit lascia passare, a colori le note del passo
struct RandomSeqEditor::Keyboard : juce::Component
{
	P& proc; unsigned allow = 1; std::array<int, 12> lit {}; static constexpr int wk[7] { 0, 2, 4, 5, 7, 9, 11 }; Keyboard(P& p) : proc(p) { setInterceptsMouseClicks(false, false); lit.fill(-1); }
	void refresh()
	{
		const auto s = proc.settings(); const auto q = scaleOf(s.scale); const int l = s.fitLevel(1); unsigned a = l ? 0 : 4095; for (int i = 0; i < q.n; ++i) if (l && q.d[(size_t) i].weight >= kWeights[l - 1]) a |= 1u << (juce::roundToInt(q.d[(size_t) i].v * 12) + s.root) % 12; std::array<int, 12> n; n.fill(-1);
		if (proc.shown.run && ! s.drums) for (const auto& e : proc.recent(1)) for (int i = 0; i < e.n; ++i) if (const auto& h = e.hit[(size_t) i]; s.on[h.voice]) n[(size_t) mod(h.pitch, 12)] = h.voice; if (a != allow || n != lit) { allow = a; lit = n; repaint(); }
	}
	void paint(G& g) override
	{
		const float ww = (float) getWidth() / 14; auto col = [&](int c, C on, C off) { return lit[(size_t) c] >= 0 ? kVoice[lit[(size_t) c]] : allow >> c & 1 ? on : off; }; for (int i = 0; i < 14; ++i) { g.setColour(col(wk[i % 7], ivory, rgb(0x77756c))); g.fillRect((float) i * ww + .5f, 0.0f, ww - 1, 58.0f); }
		for (int i = 0; i < 13; ++i) if (i % 7 != 2 && i % 7 != 6) { g.setColour(rgb(0x17181a)); g.fillRect((float) (i + 1) * ww - 6, 0.0f, 12.0f, 36.0f); g.setColour(col(wk[i % 7] + 1, rgb(0x8d8b80), rgb(0x26272a))); g.fillRect((float) (i + 1) * ww - 4, 0.0f, 8.0f, 34.0f); }
	}
};
struct RandomSeqEditor::Slots : juce::Component, juce::SettableTooltipClient
{
	cex::SnapshotBank<16>& s; RandomSeqEditor& ed; static constexpr float step = 39.2f;
	Slots(cex::SnapshotBank<16>& q, RandomSeqEditor& e) : s(q), ed(e) { setTitle("Snapshots"); setTooltip("Click: recall, or store in an empty one. Shift+click: store. Alt+click: clear."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const int i = juce::jlimit(0, 7, (int) (e.position.x / step)) + (e.position.y >= 29 ? 8 : 0); if (e.mods.isAltDown()) s.clear(i); else if (e.mods.isShiftDown() || ! s.isFull(i)) { s.store(i); ed.say("stored in " + S(i + 1)); } else s.recall(i); repaint(); }
	void paint(G& g) override { for (int i = 0; i < 16; ++i) { const float x = (float) (i % 8) * step, y = i > 7 ? 29.0f : 0.0f; const bool cur = i == s.current(); drawKey(g, { x, y, 37, 27 }, S(i + 1), cur, true, 11.5f); if (s.isFull(i) && ! cur) { g.setColour(phosphor); circ(g, x + 31, y + 6, 2); } } }
};
struct RandomSeqEditor::ClipBox : juce::Component, juce::SettableTooltipClient
{
	RandomSeqEditor& ed; int bars; bool dragging = false; ClipBox(RandomSeqEditor& e, int n) : ed(e), bars(n) { setTitle("MIDI clip, last " + S(n) + " bars"); setTooltip("Drag to a track: the last " + S(n) + " whole bars you heard, as a MIDI clip"); setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
	void mouseDrag(const juce::MouseEvent& e) override { if (dragging || e.getDistanceFromDragStart() < 5) return; double b = 0; auto q = ed.proc.lastBars(bars, b); juce::Component::SafePointer<ClipBox> me(this); dragging = ed.dragOut(*this, std::move(q), b, "RandomSeq " + S(bars) + " bars", [me] { if (me != nullptr) me->dragging = false; }); }
	void paint(G& g) override { const auto r = getLocalBounds().toFloat().reduced(1); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(r, 3); juce::Path p, q; p.addRoundedRectangle(r, 3); const float ds[] { 4, 3 }; juce::PathStrokeType(1.3f).createDashedStroke(q, p, ds, 2); g.setColour(phosphor); g.fillPath(q); text(g, "last " + S(bars) + " bars  " + kMore, (float) getWidth() / 2, (float) getHeight() / 2, f(12, true), phosphor); }
};
bool RandomSeqEditor::writeClip(const RandomSeqProcessor& p, juce::MidiMessageSequence s, double beats, const juce::File& file)
{
	if (s.getNumEvents() == 0) return false; s.addEvent(juce::MidiMessage::noteOff(p.value("channel"), 0), beats * 960); s.addEvent(juce::MidiMessage::endOfTrack(), beats * 960);       // il nota-off finale da' la lunghezza giusta alla clip di Live
	juce::MidiFile m; m.setTicksPerQuarterNote(960); m.addTrack(s); file.deleteFile(); juce::FileOutputStream o(file); return o.openedOk() && m.writeTo(o, 0);
}
bool RandomSeqEditor::dragOut(juce::Component& c, juce::MidiMessageSequence s, double beats, const juce::String& name, std::function<void()> done)
{
	if (s.getNumEvents() == 0) { say("nothing played yet"); return false; } const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(name + ".mid"); if (! writeClip(proc, std::move(s), beats, file)) { say("cannot write the MIDI clip"); return false; }
	return juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, &c, std::move(done));
}

// ---------------------------------------------------------------- montaggio
RandomSeqEditor::RandomSeqEditor(RandomSeqProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H); auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p, *this); put(*screen, 48, 66, 1104, 318);
	using Is = std::function<bool()>; const Is pt = [this] { return proc.value("model") > Drum; }, md = [pt] { return ! pt(); }, cm = [this] { return proc.value("model") == Composition; };
	auto key = [&](const char* id, const S& s, int x, int y, int w, int h, float v, bool tog, const S& tip = {}, Is use = {}) { auto* k = keys.add(new LiveKey(*p.apvts.getParameter(id), id, v, tog, s)); k->use = std::move(use); k->setTooltip(tip); if (w < 50) k->px = 11.5f; put(*k, x, y, w, h); };
	auto win = [&](std::function<S()> s, std::function<void(int)> go, const S& tip, int x, int y, int w, Is use = {}) { auto* q = windows.add(new Window(std::move(s), std::move(go), tip)); q->use = std::move(use); put(*q, x, y, w, 24); };
	auto dial = [&](const char* id, int x, int y, const char* tip = "", Is use = {}, Is here = {}) { auto* d = dials.add(new LiveDial(*p.apvts.getParameter(id), id, 15)); d->window = 50; d->namePx = 10.5f; d->valuePx = 11.5f; d->use = std::move(use); d->here = std::move(here); d->setTooltip(tip); content.addAndMakeVisible(d); d->place(x, y); };
	auto label = [&](std::function<S()> s, std::function<C()> c, int side, int x, int y, int w) { put(*labels.add(new Label(std::move(s), std::move(c), side)), x, y - 8, w, 16); };
	auto turn = [this](const char* id, int d, int lo, int n) { whole(*proc.apvts.getParameter(id), (float) (lo + (proc.value(id) - lo + d + n) % n)); }; auto choice = [this](const char* id) { return [this, id] { return proc.apvts.getParameter(id)->getCurrentValueAsText(); }; };
	// ritmo
	win(choice("model"), [turn](int d) { turn("model", d, 0, kModels); }, "How the rhythm is made", 44, 430, 150); const S rg[] { "/4", kTimes + "1", kTimes + "4" }; for (int i = 0; i < 3; ++i) key("range", rg[i], 200 + i * 55, 429, 53, 26, (float) i, false);
	key("sync", "Sync", 44, 461, 72, 26, 1, true, "On: follows the DAW. Off: runs by itself at Rate"); win(choice("clock"), [turn](int d) { turn("clock", d, 0, 4); }, "Length of a step", 121, 462, 73, [this] { return proc.value("sync") > 0; });
	auto* nb = buttons.add(new Button("New pattern", [this, pt] { if (pt()) { proc.newPattern(); say("pattern " + S(proc.value("seed"))); } else say("for the models from Euclid on"); }, pt, "Another pattern of the same kind")); put(*nb, 200, 461, 163, 26);
	dial("rate", 76, 516, "Speed when Sync is off", [this] { return ! proc.value("sync"); }); dial("tbias", 140, 516, "Which voices play more", {}, md); dial("jitter", 204, 516, "How far the steps move from the grid", {}, md); dial("fill", 140, 516, "How many steps are hits", [this] { const int m = proc.value("model"); return m != DeBruijn && ! (m == Composition && proc.value("hits")); }, pt); dial("steps", 204, 516, "Length of the pattern", {}, pt); dial("rotate", 268, 516, "Moves the start of the pattern", pt); dial("gate", 332, 516, "Length of the notes");
	auto dim = [cm] { return cm() ? faint : kOff; }; label([] { return S("Hits"); }, dim, 1, 44, 609, 32); label([] { return S("Walk"); }, dim, 1, 206, 609, 34);
	key("hits", "Fill", 76, 596, 56, 26, 0, false, "As many hits as Fill asks", cm); key("hits", "Free", 134, 596, 56, 26, 1, false, "Any number of hits", cm); const char* wk[] { "Hold", "Next", "Rnd" }; const char* wt[] { "Always the same order", "The next order at every cycle", "Any order at every cycle" }; for (int i = 0; i < 3; ++i) key("walk", wk[i], 240 + juce::roundToInt((float) i * 41.5f), 596, 40, 26, (float) i, false, wt[i], cm);
	label([this, cm] { if (! cm()) return S("Hits, Walk and durations: only for Composition"); const auto q = proc.pattern(); return q.none ? S("none chosen: all of them are allowed") : q.cut ? "no sum fits: the last one is cut to " + S(q.cut) : q.wanted >= 0 ? S(q.wanted) + (q.wanted == 1 ? " hit is" : " hits are") + " not possible: " + S(q.count) : S("durations allowed in the sum"); }, dim, 0, 40, 642, 328);
	for (int i = 0; i < kParts; ++i) key(("part" + S(i + 1)).toRawUTF8(), S(i + 1), 44 + juce::roundToInt((float) i * 40.1f), 660, 38, 26, 1, true, {}, cm);
	// memoria
	key("dejat", "Rhythm", 390, 429, 68, 26, 1, true, "The rhythm uses the memory", md); key("dejax", "Notes", 460, 429, 68, 26, 1, true, "The notes use the memory"); key("lock", "Lock", 390, 461, 138, 26, 1, true, "The loop stays as it is"); dial("amount", 424, 516, "Left: new steps. Middle: the same loop. Right: jumps in the loop"); dial("length", 494, 516, "Steps in the loop"); curve = std::make_unique<Curve>(p); put(*curve, 390, 586, 138, 100);
	// note
	win([this] { return pitchName(proc.value("root")); }, [turn](int d) { turn("root", d, 0, 12); }, "Root", 554, 430, 78); win(choice("scale"), [turn](int d) { turn("scale", d, 0, kScales); }, "Scale", 637, 430, 181); const char* oc[] { "2 oct", "5 oct" }; for (int i = 0; i < 2; ++i) key("xrange", oc[i], 554 + i * 52, 461, 50, 26, (float) i, false, "How wide the notes can go"); const char* xm[] { "Ident", "Bump", "Tilt" }; const char* xt[] { "The three voices alike", "Voice 2 against 1 and 3", "From voice 1 to voice 3, reversed" }; for (int i = 0; i < 3; ++i) key("xmode", xm[i], 662 + juce::roundToInt((float) i * 52.5f), 461, 51, 26, (float) i, false, xt[i]);
	dial("spread", 600, 516, "How far the notes go from X Bias"); dial("xbias", 686, 516, "Low or high notes"); dial("fit", 772, 516, "Below half: any semitone. Above: the scale, then only its main notes", [this] { return ! proc.value("output"); }); auto grey = [] { return faint; };
	label([this] { const auto s = proc.settings(); if (s.drums) return S("drums: the notes are fixed"); const int l = s.fitLevel(1); if (l == 0) return S("below half: any semitone"); const auto q = scaleOf(s.scale); int n = 0; for (int i = 0; i < q.n; ++i) n += q.d[(size_t) i].weight >= kWeights[l - 1]; return S(n) + (n == 1 ? " note" : " notes") + " in each octave"; }, grey, 0, 554, 592, 264);
	label([this, xt] { const int m = proc.value("xmode"); return S(m == 0 ? "the three voices alike" : m == 1 ? "voice 2 against 1 and 3" : "from voice 1 to voice 3, reversed"); }, grey, 0, 554, 610, 264); keyboard = std::make_unique<Keyboard>(p); put(*keyboard, 554, 628, 264, 58);
	// uscita
	key("output", "Melody", 844, 429, 72, 26, 0, false, "Notes of the scale"); key("output", "Drums", 918, 429, 72, 26, 1, false, "C1, D1 and F#1: kick, snare and hat"); for (int i = 0; i < kVoices; ++i) key(("voice" + S(i + 1)).toRawUTF8(), S(i + 1), 1044 + i * 38, 429, 36, 26, 1, true, i == 0 ? "Hits" : i == 1 ? "Every step" : "Rests");
	dial("octave", 880, 496, "", [this] { return ! proc.value("output"); }); dial("yvel", 950, 496, "How much a slow random wave moves the velocity", [this] { return ! proc.value("output"); }); win([this] { return "Channel " + S(proc.value("channel")); }, [turn](int d) { turn("channel", d, 1, 16); }, "MIDI channel of the notes", 1000, 470, 156); key("listen", "Listen", 1000, 502, 76, 40, 1, true, "A simple tone, to hear it without a synth"); key("play", "Play", 1080, 502, 76, 40, 1, true);
	slots = std::make_unique<Slots>(p.snapshots, *this); put(*slots, 844, 586, 314, 56); put(*clips.add(new ClipBox(*this, 2)), 844, 651, 114, 34); put(*clips.add(new ClipBox(*this, 8)), 964, 651, 114, 34);
	timerCallback(); const int w = p.editorWidth; setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440); setSize(w, w * H / W); startTimerHz(40);
}
RandomSeqEditor::~RandomSeqEditor() { stopTimer(); }
void RandomSeqEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void RandomSeqEditor::say(const juce::String& s) { screen->message = s; screen->until = juce::Time::getMillisecondCounter() + 2000; }
void RandomSeqEditor::timerCallback() { screen->advance(); curve->refresh(); keyboard->refresh(); for (auto* w : windows) w->refresh(); for (auto* w : labels) w->refresh(); for (auto* k : keys) k->refresh(); for (auto* d : dials) d->refresh(); for (auto* b : buttons) b->refresh(); }
