#include "Editor.h"

using namespace cex::panel; using namespace cexcd; using S = juce::String; using P = ConductorProcessor;
namespace {
const C kPart[kParts] { rgb(0x7dffb0), rgb(0x62c8ff), rgb(0xc9a6ff), rgb(0xcfd6d0), rgb(0xffb347) }; const C kDim = rgb(0x6b6b64); constexpr const char* kLong[] { "Melody", "Bass", "Chords", "Ghost", "Perc" }; constexpr const char* kShort[] { "Mel", "Bass", "Chd", "Gho", "Perc" };
const S kLess = S::fromUTF8("\xe2\x80\xb9"), kMore = S::fromUTF8("\xe2\x80\xba"), kDot = S::fromUTF8("\xc2\xb7");
S utf(const std::string& s) { return S::fromUTF8(s.c_str()); }
S clockText(double s) { const int n = juce::jmax(0, juce::roundToInt(s)); return S(n / 60) + ":" + S(n % 60).paddedLeft('0', 2); }
void whole(juce::RangedAudioParameter& p, float real) { p.beginChangeGesture(); const float v = p.convertTo0to1(real); if (std::abs(v - p.getValue()) > 1e-6f) p.setValueNotifyingHost(v); p.endChangeGesture(); }
juce::Font f(float px, bool b = false) { return bahn(px, b); }
float wide(const juce::Font& q, const S& s) { return juce::GlyphArrangement::getStringWidth(q, s); }
constexpr float SX = 112, SW = 960, DX = 1084, DW = 54; constexpr double BACK = 8, SPAN = 48, FAR = 132;
struct Lane { int part; float y, h; int lo, hi; }; constexpr Lane kLanes[kParts] { { Melody, 132, 66, -7, 18 }, { Chords, 203, 46, -10, 17 }, { Bass, 254, 32, -6, 10 }, { Ghost, 291, 30, -6, 14 }, { Perc, 326, 34, 0, 0 } };
}

// ---------------------------------------------------------------- lamiera
struct ConductorEditor::Plate : juce::Component
{
	int page = 0; Plate() { setInterceptsMouseClicks(false, false); setOpaque(true); setBufferedToImage(true); }
	void paint(G& g) override
	{
		background(g, "CONDUCTOR", "five parts composed on chords that move"); bezel(g, 342, 1128);
		if (page == 0) {
			frame(g, 36, 414, 300, 280, "HARMONY"); frame(g, 346, 414, 290, 280, "PARTS"); frame(g, 646, 414, 226, 280, "FLOW"); frame(g, 882, 414, 282, 280, "CLOCK " + kDot + " OUTPUT");
			for (int p = 0; p < kParts; ++p) { g.setColour(kPart[p]); g.fillRect(405 + p * 46, 457, 34, 3); } text(g, "Density", 355, 494, f(11), faint, 1); text(g, "Vel", 355, 611, f(11), faint, 1); text(g, "Oct", 355, 641, f(11), faint, 1); text(g, "Ch", 355, 671, f(11), faint, 1);
			text(g, "Melody", 656, 640, f(11.5f), faint, 1); text(g, "one conducts, others follow", 1056, 533, f(11), faint); text(g, "snapshots", 890, 570, f(11.5f), faint, 1);
		} else {
			frame(g, 36, 414, 200, 280, "LFO"); frame(g, 246, 414, 200, 280, "RANDOM"); frame(g, 456, 414, 200, 280, "ENVELOPE"); frame(g, 666, 414, 498, 280, "CONTROLLERS OUT");
			for (int c = 0; c < 2; ++c) { const float x = 676 + (float) c * 246; text(g, "source", x + 49, 433, f(10.5f), faint); text(g, "CC", x + 122, 433, f(10.5f), faint); text(g, "channel", x + 164, 433, f(10.5f), faint); text(g, "depth", x + 209, 433, f(10.5f), faint); } text(g, "eight movements, sent as MIDI controllers to the instrument that plays the part", 915, 680, f(11), faint);
		}
	}
};

// ---------------------------------------------------------------- schermo
struct ConductorEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	P& proc; juce::String message; juce::uint32 until = 0; int grab = -1; Score past, all; Core core; Composer peek; Settings s; double t = 0; juce::int64 done = -1, lastStep = -1; int keysIn = 0; double from = 0; bool run = false, follows = false, live = false;
	Screen(P& p) : proc(p) { setTitle("Full score"); proc.events([](const Event&) {}); const auto l = proc.now(); l.held(past); if (l.core.c.hasChord) past.chords.push_back({ -1e9, l.core.c.chord }); }
	void advance()
	{
		if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > until) message.clear(); auto l = proc.now(); const auto& c = l.core; bool fresh = ! (s == c.s) || done != c.count || follows != proc.follows() || live != c.live || (! c.live && (keysIn != c.early.n || from != c.pos)); keysIn = c.early.n; from = c.pos;
		s = c.s; follows = proc.follows(); t = c.t; run = proc.shown.run; live = c.live;
		// quello che e' gia' stato composto; il resto lo compone la copia. I tasti (NewKey, Breathe...) si vedono dopo un passo
		proc.events([&](const Event& e) { if (e.step < 0) { past.clear(); lastStep = -1; } else { past.add(e, s.bar); if (e.step > lastStep) lastStep = e.step; } fresh = true; }); if (! follows && ! c.live) past.clear(); past.forget(t - BACK - 1);
		if (fresh) { done = c.count; core = c; peek = c.c; peek.apply(s, [](int) {}); all = past; if (! follows) { auto k = c; for (int i = 0; i < 4096 && k.t + k.ahead() < t + FAR; ++i) k.one([&](const Event& e) { if (! c.live || e.step > lastStep) all.add(e, s.bar); }); } }
		repaint();
	}
	int chordAt(double b) const { int i = -1; for (size_t k = 0; k < all.chords.size() && all.chords[k].t <= b + 1e-6; ++k) i = (int) k; return i; }
	const Score::Breath* breath() const { for (const auto& b : all.breaths) if (b.on <= t + 1e-6 && b.off > t) return &b; return nullptr; }
	double secs(double beats) const { return beats / juce::jmax(.1, s.bps); }
	juce::String breathText() const { if (follows) return {}; const auto* b = breath(); if (b) return "for " + clockText(b->off < Score::open ? secs(b->off - t) : core.c.breathLeft); if (s.breath <= 0) return "no silences"; for (const auto& q : all.breaths) if (q.on > t) return "next in " + clockText(secs(q.on - t)); return "next in " + clockText(core.c.breathIn); }
	juce::String keyText() const
	{
		if (follows) return "the other copy decides"; if (! s.autoKey) return "the key stays"; const int i = chordAt(t); for (size_t k = (size_t) juce::jmax(0, i + 1); k < all.chords.size(); ++k) if (k > 0 && (all.chords[k].c.key != all.chords[k - 1].c.key || all.chords[k].c.scale != all.chords[k - 1].c.scale)) return utf(keyName(all.chords[k].c.key, all.chords[k].c.scale)) + " in " + clockText(secs(all.chords[k].t - t));
		return "a new key in about " + clockText(juce::jmin(core.c.rootIn, core.c.scaleIn));
	}
	float X(double b) const { return SX + (float) ((b - t + BACK) / SPAN) * SW; }
	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(-48, -66)); g.reduceClipRegion(juce::Rectangle<int>(48, 66, 1104, 318)); const int cur = chordAt(t); const auto* br = breath(); const bool here = ! follows || proc.found(), waits = proc.shown.waits;
		S what; if (cur >= 0 || peek.hasChord) { const auto& c = cur >= 0 ? all.chords[(size_t) cur].c : peek.chord; what = utf(keyName(c.key, c.scale)) + "   " + kDot + "   " + utf(nameOf(c)); } if (follows) what = "follows link " + S((proc.value("role") & 3) + 1) + (what.isEmpty() ? S() : "   " + kDot + "   " + what); else if (br) what = "breathing  " + breathText().fromFirstOccurrenceOf(" ", false, false);
		const bool warn = message.isNotEmpty() || ! s.play || waits || ! here || br; text(g, "full score", 60, 81, f(14, true), phosphor, 1); text(g, follows ? "what the other copy sends: it composes, this one plays" : "the next bars, already composed: turn a knob and only what is on the right of the line changes", 190, 81, f(11.5f), dimGreen, 1);
		text(g, message.isNotEmpty() ? message : ! s.play ? S("Play is off") : ! here ? "no copy conducts link " + S((proc.value("role") & 3) + 1) : waits ? S("waiting for the DAW to play") : what, 1140, 81, f(12, true), warn ? colL : phosphor, -1);
		{
			juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<int>((int) SX, 94, (int) SW, 272)); const double b0 = t - BACK, b1 = b0 + SPAN;
			for (const auto& b : all.bars) if (b.t > b0 - 2 && b.t < b1) { g.setColour(phosphor.withAlpha(b.number % 4 == 1 ? .26f : .13f)); g.fillRect(X(b.t), 128.0f, 1.0f, 234.0f); text(g, S(b.number), X(b.t) + 4, 358, f(9.5f), dimGreen.withAlpha(.8f), 1); }
			for (size_t i = 0; i < all.chords.size(); ++i) {
				const auto& c = all.chords[i]; const double end = i + 1 < all.chords.size() ? all.chords[i + 1].t : follows ? t : b1 + 1; const float a = juce::jmax(SX, X(c.t)), e = juce::jmin(SX + SW, X(end)); if (e - a < 2) continue; const bool now = (int) i == cur, key = i > 0 && (all.chords[i - 1].c.key != c.c.key || all.chords[i - 1].c.scale != c.c.scale);
				g.setColour(now ? phosphor.withAlpha(.85f) : kPart[Chords].withAlpha(c.t < t ? .14f : .26f)); g.fillRect(a + 1, 96.0f, e - a - 2, 27.0f);
				{ juce::Graphics::ScopedSaveState in(g); g.reduceClipRegion(juce::Rectangle<float>(a, 94, e - a - 3, 32).toNearestInt()); const auto n = utf(nameOf(c.c)); text(g, n, a + 8, 110, f(13, true), now ? glass : marker, 1); if (key || now || a <= SX) text(g, utf(keyName(c.c.key, c.c.scale)), a + 16 + wide(f(13, true), n), 110.5f, f(10.5f), now ? glass : colL, 1); }
				if (key) { g.setColour(colL.withAlpha(.75f)); g.fillRect(a, 96.0f, 2.5f, 266.0f); }
			}
			for (const auto& l : kLanes) {
				g.setColour(phosphor.withAlpha(.16f)); g.fillRect(SX, l.y + l.h, SW, 1.0f); const int o = s.part[(size_t) l.part].octave * 12, lo = 60 + o + l.lo, hi = 60 + o + l.hi;
				for (const auto& n : all.notes[(size_t) l.part]) {
					if (n.off < b0 || n.on > b1 || n.off <= n.on) continue; const bool gone = n.on <= t, on = gone && n.off > t && run; const float a = X(n.on), w = juce::jmax(2.5f, (float) ((l.part == Perc ? .22 : n.off - n.on) * SW / SPAN) - 1.5f); g.setColour((on ? marker : kPart[l.part]).withAlpha(on ? 1.0f : (gone ? .55f : .85f) * (.45f + .55f * (float) n.vel / 127)));
					if (l.part == Perc) { int d = 0; while (d < 4 && mod(kDrums[d] - n.pitch, 12)) ++d; if (d < 4) g.fillRect(a, l.y + l.h - 3 - (float) (d + 1) * 7.4f, w, 5.6f); } else { const float q = clip01((float) (n.pitch - lo) / (float) (hi - lo)), h = l.part == Melody || l.part == Chords ? 4.0f : 3.6f; g.fillRect(a, l.y + l.h - h - 2 - q * (l.h - h - 4), w, h); }
				}
			}
			for (const auto& b : all.breaths) {
				const float a = juce::jmax(SX, X(b.on)), e = juce::jmin(SX + SW, b.off < Score::open ? X(b.off) : follows ? X(t) : SX + SW); if (e - a < 1) continue; juce::Graphics::ScopedSaveState in(g); g.reduceClipRegion(juce::Rectangle<float>(a, 127, e - a, 235).toNearestInt()); g.setColour(colL.withAlpha(.06f)); g.fillRect(a, 127.0f, e - a, 235.0f); g.setColour(colL.withAlpha(.22f)); for (float x = a - std::fmod(a - X(b.on), 9.0f) - 243; x < e; x += 9) g.drawLine(x, 362, x + 235, 127, 1); if (e - a > 50) text(g, "breath", (a + e) / 2, 244, f(12, true), colL);
			}
		}
		text(g, "density", DX + DW / 2, 113, f(10.5f), dimGreen);
		for (const auto& l : kLanes) {
			const auto& q = s.part[(size_t) l.part]; const float a = q.on && ! follows ? 1.0f : .35f, h = l.h - 3, y = l.y + 2, v = h * (float) q.density; text(g, kLong[l.part], 100, l.y + l.h / 2, f(12, true), kPart[l.part].withAlpha(a), -1); g.setColour(kPart[l.part].withAlpha(.1f)); g.fillRect(DX, y, DW, h); g.setColour(kPart[l.part].withAlpha(.35f * a)); g.fillRect(DX, y + h - v, DW, v);
			if (! follows) { g.setColour(marker.withAlpha(a)); g.fillRect(DX - 5, y + h * (1 - clip01((float) peek.density(l.part))), 14.0f, 2.5f); } text(g, S(juce::roundToInt(q.density * 100)) + "%", DX + DW / 2, l.y + l.h / 2 + 1, f(11, true), marker.withAlpha(a));
		}
		g.setColour(marker); g.fillRect(X(t) - 1, 92.0f, 2.0f, 272.0f); if (follows) return; text(g, "click a chord to come: it starts now", SX, 373, f(10.5f), dimGreen, 1); text(g, "drag a bar on the right: density " + kDot + " the white mark is where Evolve has taken it", 1138, 373, f(10.5f), dimGreen, -1);
	}
	// 0-4 = la densita' di una parte; 10 + i = un accordo che viene
	int zone(const juce::MouseEvent& e) const
	{
		const auto p = e.position + juce::Point<float>(48, 66); if (follows) return -1; if (p.x >= DX - 5 && p.x < DX + DW) for (const auto& l : kLanes) if (p.y >= l.y && p.y < l.y + l.h) return l.part;
		if (p.y >= 94 && p.y < 124 && p.x > X(t) + 3 && p.x < SX + SW) { const int i = chordAt(t + (p.x - X(t)) / SW * SPAN); if (i > chordAt(t)) return 10 + i; } return -1;
	}
	juce::RangedAudioParameter* held = nullptr;
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; grab = zone(e); if (grab >= 10) { const auto& c = all.chords[(size_t) (grab - 10)].c; proc.press(Composer::Jump0 + c.cur); message = "to " + utf(nameOf(c)); until = juce::Time::getMillisecondCounter() + 2000; } else if (grab >= 0) { held = proc.apvts.getParameter("dens" + S(grab + 1)); held->beginChangeGesture(); mouseDrag(e); } }
	void mouseDrag(const juce::MouseEvent& e) override { if (! held) return; for (const auto& l : kLanes) if (l.part == grab) held->setValueNotifyingHost(clip01(1 - (e.position.y + 66 - l.y - 2) / (l.h - 3))); repaint(); }
	void mouseUp(const juce::MouseEvent&) override { if (held) held->endChangeGesture(); held = nullptr; grab = -1; }
	void mouseMove(const juce::MouseEvent& e) override { const int z = zone(e); setTooltip(z >= 10 ? S("Click: this chord starts now") : z >= 0 ? S("Drag: density of ") + kLong[z] : S()); setMouseCursor(z >= 10 ? juce::MouseCursor::PointingHandCursor : z >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }
};

// ---------------------------------------------------------------- comandi
struct ConductorEditor::Button : juce::Component, juce::SettableTooltipClient
{
	juce::String lab; std::function<juce::String()> get; std::function<void()> go; std::function<bool()> use, on; bool was = true, lit = false; Button(const juce::String& s, std::function<void()> q, std::function<bool()> u, const juce::String& tip) : lab(s), go(std::move(q)), use(std::move(u)) { setTitle(s); setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { if (get && get() != lab) { lab = get(); repaint(); } if (use() != was) { was = ! was; repaint(); } if (on && on() != lit) { lit = ! lit; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && use()) go(); }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); drawKey(g, getLocalBounds().toFloat(), lab, lit, true, getWidth() < 70 ? 11.5f : 12.5f); if (! was) g.endTransparencyLayer(); }
};
// tasti e manopole che si sbiadiscono, o spariscono, quando adesso non agiscono
struct ConductorEditor::LiveKey : cex::panel::Key { using Key::Key; std::function<bool()> use; bool was = true; bool active() const override { return was; } void refresh() { if (use && use() != was) { was = ! was; repaint(); } } };
struct ConductorEditor::LiveDial : cex::panel::Dial { using Dial::Dial; std::function<bool()> use; juce::String lab, seen; std::function<juce::String()> val; bool was = true; bool active() const override { return was; } juce::String shown() const override { return val ? val() : Dial::shown(); } juce::String name() const override { return lab.isEmpty() ? Dial::name() : lab; } void refresh() { if (val && val() != seen) { seen = val(); repaint(); } if (use && use() != was) { was = ! was; repaint(); } } };
struct ConductorEditor::Window : juce::Component, juce::SettableTooltipClient
{
	std::function<juce::String()> get; std::function<void(int)> go; std::function<bool()> use; juce::String seen; bool was = true;
	Window(std::function<juce::String()> s, std::function<void(int)> next, const juce::String& tip) : get(std::move(s)), go(std::move(next)) { setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { const auto s = get(); const bool u = ! use || use(); if (s != seen || u != was) { seen = s; was = u; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { go(e.position.x < 24 || e.mods.isShiftDown() ? -1 : 1); refresh(); } }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); const auto r = getLocalBounds().toFloat(); lcd(g, r); g.setFont(f(12.5f, true)); g.setColour(phosphor); g.drawText(get(), r.withTrimmedLeft(22).withTrimmedRight(20), juce::Justification::centredLeft, true); text(g, kLess, 11, r.getCentreY() - 1, f(15, true), phosphor); text(g, kMore, r.getWidth() - 11, r.getCentreY() - 1, f(15, true), phosphor); if (! was) g.endTransparencyLayer(); }
};
struct ConductorEditor::Label : juce::Component
{
	std::function<juce::String()> get; std::function<C()> col; int side; juce::String seen; C was; Label(std::function<juce::String()> s, std::function<C()> c, int a) : get(std::move(s)), col(std::move(c)), side(a) { setInterceptsMouseClicks(false, false); }
	void refresh() { const auto s = get(); const auto c = col(); if (s != seen || c != was) { seen = s; was = c; repaint(); } }
	void paint(G& g) override { text(g, seen, side ? 0.0f : (float) getWidth() / 2, (float) getHeight() / 2, f(11.5f), was, side); }
};
struct ConductorEditor::Slots : juce::Component, juce::SettableTooltipClient
{
	cex::SnapshotBank<16>& s; ConductorEditor& ed; static constexpr float step = 33.4f;
	Slots(cex::SnapshotBank<16>& q, ConductorEditor& e) : s(q), ed(e) { setTitle("Snapshots"); setTooltip("Click: recall, or store in an empty one. Shift+click: store. Alt+click: clear."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const int i = juce::jlimit(0, 7, (int) (e.position.x / step)) + (e.position.y >= 25 ? 8 : 0); if (e.mods.isAltDown()) s.clear(i); else if (e.mods.isShiftDown() || ! s.isFull(i)) { s.store(i); ed.say("stored in " + S(i + 1)); } else s.recall(i); repaint(); }
	void paint(G& g) override { for (int i = 0; i < 16; ++i) { const float x = (float) (i % 8) * step, y = i > 7 ? 25.0f : 0.0f; const bool cur = i == s.current(); drawKey(g, { x, y, 32, 23 }, S(i + 1), cur, true, 11.5f); if (s.isFull(i) && ! cur) { g.setColour(phosphor); circ(g, x + 27, y + 5, 2); } } }
};
// numero in una finestrella: si trascina, o si usa la rotella
struct ConductorEditor::Num : cex::KnobBase
{
	std::function<bool()> use; bool was = true; Num(juce::RangedAudioParameter& p, const juce::String& tip) : KnobBase(p) { setTitle(p.getName(64)); setTooltip(tip); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
	void refresh() { if (use && use() != was) { was = ! was; repaint(); } }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); lcd(g, getLocalBounds().toFloat()); text(g, param.getCurrentValueAsText(), (float) getWidth() / 2, 11.5f, f(12, true), phosphor); if (! was) g.endTransparencyLayer(); }
};
struct ConductorEditor::ClipBox : juce::Component, juce::SettableTooltipClient
{
	ConductorEditor& ed; int part; bool dragging = false; ClipBox(ConductorEditor& e, int p) : ed(e), part(p) { setTitle(p ? S("MIDI clip, ") + kLong[p - 1] : S("MIDI clips, all the parts")); setTooltip(p ? S("Drag to a track: the bars to come of ") + kLong[p - 1] : S("Drag to the tracks: one MIDI clip for each part")); setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (dragging || ed.proc.follows() || e.getDistanceFromDragStart() < 5) return; const auto files = writeClips(ed.proc, part); if (files.isEmpty()) { ed.say("no notes to drag out"); return; }
		juce::Component::SafePointer<ClipBox> me(this); dragging = juce::DragAndDropContainer::performExternalDragDropOfFiles(files, false, this, [me] { if (me != nullptr) me->dragging = false; });
	}
	bool was = true; void refresh() { if (ed.proc.follows() == was) { was = ! was; repaint(); } }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); const auto r = getLocalBounds().toFloat().reduced(1); const auto c = part ? kPart[part - 1] : ivory; g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(r, 3); juce::Path p, q; p.addRoundedRectangle(r, 3); const float ds[] { 4, 3 }; juce::PathStrokeType(1.3f).createDashedStroke(q, p, ds, 2); g.setColour(c); g.fillPath(q); text(g, part ? kShort[part - 1] : "All", (float) getWidth() / 2, (float) getHeight() / 2, f(11.5f, true), c); if (! was) g.endTransparencyLayer(); }
};
juce::StringArray ConductorEditor::writeClips(const ConductorProcessor& p, int part)
{
	juce::StringArray out; const int bars = 4 << p.value("bars"); const auto k = p.clip(bars); const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Cex Conductor"); dir.createDirectory();
	for (int i = 0; i < kParts; ++i) {
		if ((part && part != i + 1) || k.part[(size_t) i].getNumEvents() == 0) continue; const auto file = dir.getChildFile(S(kLong[i]) + " " + k.key.replace(S::fromUTF8("♭"), "b") + " " + S(bars) + " bars take " + S(p.value("take")) + ".mid");
		auto s = k.part[(size_t) i]; s.addEvent(juce::MidiMessage::noteOff(p.value("chan" + S(i + 1)), 0), k.beats * 960); s.addEvent(juce::MidiMessage::endOfTrack(), k.beats * 960);       // il nota-off finale da' la lunghezza giusta alla clip di Live
		juce::MidiFile m; m.setTicksPerQuarterNote(960); m.addTrack(s); file.deleteFile(); juce::FileOutputStream o(file); if (o.openedOk() && m.writeTo(o, 0)) out.add(file.getFullPathName());
	}
	return out;
}
struct ConductorEditor::Bar : juce::Component { P& proc; int i; Bar(P& p, int k) : proc(p), i(k) { setInterceptsMouseClicks(false, false); } void paint(G& g) override { const auto r = getLocalBounds().toFloat(); lcd(g, r); if (proc.value("src" + S(i + 1)) == 0) return; const float v = proc.shown.slot[(size_t) i]; g.setColour(phosphor.withAlpha(.8f)); g.fillRect(1.0f, 1.0f, (r.getWidth() - 2) * v, r.getHeight() - 2); } };
// i tre movimenti: sedici battiti, adesso in mezzo. Quello che si puo' calcolare si vede prima che arrivi
struct ConductorEditor::Scope : juce::Component
{
	P& proc; int kind; std::vector<juce::Point<double>> trail; double beat = 0; juce::uint32 at = juce::Time::getMillisecondCounter(); Scope(P& p, int k) : proc(p), kind(k) { setInterceptsMouseClicks(false, false); setTitle(k == 0 ? "LFO" : k == 1 ? "Random" : "Envelope"); }
	void refresh() { const auto n = juce::Time::getMillisecondCounter(); beat += (n - at) / 1000.0 * proc.shown.bpm / 60; at = n; trail.push_back({ beat, kind == 0 ? proc.shown.lfo : kind == 1 ? proc.shown.chance : proc.shown.envelope }); std::erase_if(trail, [this](auto p) { return p.x < beat - 9; }); repaint(); }
	void paint(G& g) override
	{
		const auto r = getLocalBounds().toFloat(); lcd(g, r); const float w = r.getWidth(), h = r.getHeight(); const auto s = proc.moverSettings(); const double bps = proc.settings().bps; auto y = [h](double v) { return h - 8 - (float) v * (h - 16); }; for (int i = 0; i <= 16; i += 4) { g.setColour(i % 8 ? fineGrid : strongGrid); g.fillRect((float) i / 16 * w, 0.0f, 1.0f, h); } juce::Path p;
		if (kind == 0 || (kind == 1 && s.chance < 2)) for (int i = 0; i <= 184; ++i) { const double b = (i / 184.0 - .5) * 16, rate = kind == 0 ? s.lfoSync ? 1 / cycleBeats(s.lfoRate) : freeRate(s.lfoRate) / bps : s.chanceSync ? 1 / cycleBeats(s.chanceRate) : 2 * freeRate(s.chanceRate) / bps, v = kind == 0 ? cexcd::wave(s.wave, proc.shown.lfoPos + b * rate) : chanceAt(s.chance, proc.shown.chancePos + b * rate, s.smooth); const juce::Point<float> q((float) i / 184 * w, y(v)); i ? p.lineTo(q) : p.startNewSubPath(q); }
		else for (size_t i = 0; i < trail.size(); ++i) { const juce::Point<float> q((float) (.5 + (trail[i].x - beat) / 16) * w, y(trail[i].y)); i ? p.lineTo(q) : p.startNewSubPath(q); }
		g.reduceClipRegion(getLocalBounds()); const auto c = kind == 0 ? phosphor : kind == 1 ? colR : colL; glowLine(g, p, c, 1.6f); const double v = kind == 0 ? proc.shown.lfo : kind == 1 ? proc.shown.chance : proc.shown.envelope; g.setColour(marker.withAlpha(.6f)); g.fillRect(w / 2, 0.0f, 1.0f, h); g.setColour(marker); circ(g, w / 2, y(v), 3.5f);
	}
};

// ---------------------------------------------------------------- montaggio
ConductorEditor::ConductorEditor(ConductorProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H); int pg = -1; auto put = [this, &pg](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); if (pg >= 0) pages[(size_t) pg].push_back(&c); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p); put(*screen, 48, 66, 1104, 318);
	using Is = std::function<bool()>; const Is comp = [this] { return ! proc.follows(); }, yes = [] { return true; };
	auto key = [&](const S& id, const S& s, int x, int y, int w, int h, float v, bool tog, const S& tip = {}, Is use = {}) { auto* k = keys.add(new LiveKey(*p.apvts.getParameter(id), id.toRawUTF8(), v, tog, s)); k->use = std::move(use); k->setTooltip(tip); if (w < 50) k->px = 11.5f; put(*k, x, y, w, h); };
	auto win = [&](std::function<S()> s, std::function<void(int)> go, const S& tip, int x, int y, int w, Is use = {}) { auto* q = windows.add(new Window(std::move(s), std::move(go), tip)); q->use = std::move(use); put(*q, x, y, w, 24); };
	auto pick = [&](const char* id, int n, const S& tip, int x, int y, int w, Is use = {}) { win([this, id] { return proc.apvts.getParameter(id)->getCurrentValueAsText(); }, [this, id, n](int d) { whole(*proc.apvts.getParameter(id), (float) ((proc.value(id) + d + n) % n)); }, tip, x, y, w, std::move(use)); };
	auto dial = [&](const S& id, int x, int y, const S& tip, Is use = {}, const S& lab = {}, float wide = 50, float r = 15) { auto* d = dials.add(new LiveDial(*p.apvts.getParameter(id), id.toRawUTF8(), r)); d->window = wide; d->namePx = r < 14 ? 9.5f : 10.5f; d->valuePx = 11.5f; d->use = std::move(use); d->lab = lab; d->setTooltip(tip); content.addAndMakeVisible(d); d->place(x, y); pages[(size_t) pg].push_back(d); };
	auto label = [&](std::function<S()> s, std::function<C()> c, int side, int x, int y, int w) { put(*labels.add(new Label(std::move(s), std::move(c), side)), x, y - 8, w, 16); };
	auto num = [&](const S& id, int x, int y, int w, const S& tip, Is use = {}) { auto* q = nums.add(new Num(*p.apvts.getParameter(id), tip)); q->use = std::move(use); put(*q, x, y, w, 22); };
	auto button = [&](const S& s, std::function<void()> go, Is use, const S& tip, int x, int y, int w, int h) { auto* b = buttons.add(new Button(s, std::move(go), std::move(use), tip)); put(*b, x, y, w, h); return b; }; auto grey = [] { return faint; };
	for (int i = 0; i < 2; ++i) button(i ? "Controllers" : "Compose", [this, i] { turnTo(i); }, yes, i ? "LFO, random and envelope, sent as MIDI controllers" : "Harmony, parts, flow and output", 964 + i * 100, 21, 97, 26)->on = [this, i] { return page == i; };

	// ---- Compose: armonia
	pg = 0; pick("root", 12, "The key it starts from", 44, 429, 84, comp); pick("scale", kScales, "The scale it starts from", 132, 429, 196, comp); pick("prog", 5, "The order of the four chords", 44, 459, 140, comp); pick("ctype", 8, "How each chord is made", 188, 459, 140, comp);
	dial("color", 84, 520, "Adds notes to the chords", [this] { return ! proc.follows() && proc.value("ctype") == Color; }); win([this] { return "a chord every " + proc.apvts.getParameter("ctime")->getCurrentValueAsText().replace("1 bar", "bar"); }, [this](int d) { whole(*proc.apvts.getParameter("ctime"), (float) ((proc.value("ctime") + d + 6) % 6)); }, "How long a chord lasts", 132, 503, 196, comp); key("autokey", "Auto Key", 132, 535, 196, 27, 1, true, "The key changes by itself: the root every 20-40 s, the scale every 80-120 s", comp);
	label([this] { return screen->keyText(); }, grey, 0, 132, 577, 196); button("Next chord", [this] { proc.press(Composer::Next); say("next chord"); }, comp, "The next chord starts now", 44, 598, 140, 27); button("New key", [this] { proc.press(Composer::NewKey); say("new key"); }, comp, "Another root and another scale, now", 188, 598, 140, 27);
	for (int i = 0; i < 4; ++i) { auto* b = button({}, [this, i] { proc.press(Composer::Jump0 + i); say("to chord " + S(i + 1)); }, comp, "This chord starts now", 44 + juce::roundToInt((float) i * 71.5f), 640, 69, 42); b->get = [this, i] { return utf(nameOf(screen->peek.peek(i))); }; b->on = [this, i] { const int k = screen->chordAt(screen->t); return ! proc.follows() && (k >= 0 ? screen->all.chords[(size_t) k].c.cur : screen->peek.cur) == i; }; b->setTitle("Chord " + S(i + 1)); }
	// parti
	for (int i = 0; i < kParts; ++i) { const S k(i + 1), n = kLong[i]; const int x = 422 + i * 46; key("on" + k, kShort[i], x - 22, 429, 44, 26, 1, true, "Plays " + n, comp); dial("dens" + k, x, 494, "How much " + n + " plays", comp, kShort[i], 42, 11); num("vel" + k, x - 21, 600, 42, "Velocity of " + n, comp); num("oct" + k, x - 21, 630, 42, "Octave of " + n, comp); num("chan" + k, x - 21, 660, 42, "MIDI channel of " + n); }
	label([] { return S("each part has its own channel"); }, grey, 0, 391, 583, 200);
	// andamento
	const char* fd[] { "density", "evolve", "breath", "drift", "length", "human" }; const char* ft[] { "How much all the parts play", "How far density, colour and length wander by themselves", "How often everything stops for a few seconds", "How irregular the percussion is", "How long the notes are", "Small delays, as when hands play" }; for (int i = 0; i < 6; ++i) dial(fd[i], 684 + (i % 3) * 75, i < 3 ? 452 : 546, ft[i], comp);
	pick("melody", 12, "How the melody moves", 706, 628, 156, comp); button("Breathe", [this] { const bool b = screen->breath() != nullptr; proc.press(Composer::Breathe); say(b ? "it plays again" : "a silence, now"); }, comp, "A silence now, or the end of this one", 656, 659, 92, 26)->on = [this] { return ! proc.follows() && screen->breath() != nullptr; }; label([this] { return screen->breathText(); }, grey, 1, 758, 672, 108);
	// orologio e uscita
	key("sync", "Sync", 890, 429, 52, 26, 1, true, "On: follows the DAW. Off: runs by itself at Tempo", comp); pick("step", 3, "The grid of the notes", 946, 430, 72, comp); key("listen", "Listen", 1022, 429, 66, 26, 1, true, "Simple sounds, to hear it without instruments"); key("play", "Play", 1091, 429, 65, 26, 1, true);
	dial("tempo", 918, 492, "Speed when Sync is off", [this] { return ! proc.follows() && ! proc.value("sync"); }, {}, 58); pick("role", 8, "This copy composes, or plays what another copy composes", 956, 464, 200); pick("send", 6, "The parts this copy sends", 956, 494, 200);
	slots = std::make_unique<Slots>(p.snapshots, *this); put(*slots, 890, 580, 268, 48); pick("bars", 6, "How long the clips are", 890, 634, 88, comp); button("New take", [this] { proc.newTake(); say("take " + S(proc.value("take"))); }, comp, "The same settings, another music", 982, 634, 74, 25); label([this] { return "take " + S(proc.value("take")) + " " + kDot + " drag:"; }, grey, 1, 1064, 647, 96);
	for (int i = 0; i <= kParts; ++i) put(*clips.add(new ClipBox(*this, i)), 890 + juce::roundToInt((float) i * 44.8f), 664, 42, 23);

	// ---- Controllers
	pg = 1; pick("lwave", 5, "Shape of the LFO", 44, 429, 124); key("lsync", "Sync", 172, 429, 56, 26, 1, true, "Rate in beats of the DAW, or in Hz"); dial("lrate", 90, 490, "Speed of the LFO", {}, "Rate", 60); dial("lphase", 182, 490, "Where the LFO starts", {}, "Phase");
	pick("rtype", 3, "Walk wanders, Steps jumps, Lorenz turns around two points", 254, 429, 124); key("rsync", "Sync", 382, 429, 56, 26, 1, true, "Rate in beats of the DAW, or in Hz"); dial("rrate", 300, 490, "Speed of the random movement", {}, "Rate", 60); dial("rsmooth", 392, 490, "From jumps to curves", {}, "Smooth");
	for (auto* d : dials) if (d->id == "lrate" || d->id == "rrate") d->val = [this, d] { static const char* c[] { "1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" }; const auto* q = proc.apvts.getParameter(d->id); return proc.value(d->id == "lrate" ? "lsync" : "rsync") ? S(c[juce::jlimit(0, 8, (int) std::floor(q->getValue() * 8 + .5f))]) : q->getCurrentValueAsText(); };
	pick("etrig", 3, "What starts the envelope", 464, 429, 124); key("eloop", "Loop", 592, 429, 56, 26, 1, true, "The envelope starts again by itself"); dial("eatt", 510, 490, "Time to the top", {}, "Attack", 60); dial("edec", 602, 490, "Time to the bottom", {}, "Decay", 60);
	for (int i = 0; i < 3; ++i) put(*scopes.add(new Scope(p, i)), 44 + i * 210, 592, 184, 88);
	for (int i = 0; i < kSlots; ++i) {
		const S k(i + 1); const int x = 676 + (i >> 2) * 246, y = 446 + (i % 4) * 56; const Is on = [this, k] { return proc.value("src" + k) > 0; }; win([this, k] { return proc.apvts.getParameter("src" + k)->getCurrentValueAsText(); }, [this, k](int d) { whole(*proc.apvts.getParameter("src" + k), (float) ((proc.value("src" + k) + d + 9) % 9)); }, "What moves controller " + k, x, y, 98);
		num("cc" + k, x + 102, y + 1, 40, "Number of the MIDI controller", on); num("cch" + k, x + 146, y + 1, 36, "MIDI channel", on); num("depth" + k, x + 186, y + 1, 46, "How far it moves; below zero, upside down", on); put(*bars.add(new Bar(p, i)), x, y + 30, 232, 8);
	}
	turnTo(0); timerCallback(); const int w = p.editorWidth; setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440); setSize(w, w * H / W); startTimerHz(40);
}
ConductorEditor::~ConductorEditor() { stopTimer(); }
void ConductorEditor::turnTo(int q) { page = q; plate->page = q; plate->repaint(); for (int i = 0; i < 2; ++i) for (auto* c : pages[(size_t) i]) c->setVisible(i == q); content.repaint(); }
void ConductorEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void ConductorEditor::say(const juce::String& s) { screen->message = s; screen->until = juce::Time::getMillisecondCounter() + 2000; }
void ConductorEditor::timerCallback()
{
	screen->advance(); for (auto* w : windows) w->refresh(); for (auto* w : labels) w->refresh(); for (auto* k : keys) k->refresh(); for (auto* n : nums) n->refresh(); for (auto* d : dials) d->refresh(); for (auto* b : buttons) b->refresh(); for (auto* c : clips) c->refresh(); for (auto* s : scopes) s->refresh();
	for (auto* b : bars) b->repaint();
}
