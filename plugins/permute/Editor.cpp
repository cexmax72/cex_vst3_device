#include "Editor.h"

using namespace cex::panel; using namespace cexpm; using S = juce::String; using P = PermuteProcessor;
namespace {
const C kNote[kMax] { rgb(0x62c8ff), rgb(0x5fd9ae), rgb(0xa6d85c), rgb(0xe6d84e), rgb(0xffb347), rgb(0xff8a72), rgb(0xff86c8), rgb(0xb9a2ff) };
const S kUp = S::fromUTF8("\xe2\x86\x91"), kFlat = S::fromUTF8("\xe2\x99\xad"), kLess = S::fromUTF8("\xe2\x80\xb9"), kMore = S::fromUTF8("\xe2\x80\xba"), kMinus = S::fromUTF8("\xe2\x88\x92");
S pitchName(int p) { static const char* n[] { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" }; const S s(n[p % 12]); return s.length() > 1 ? s.substring(0, 1) + kFlat : s; }
// una freccia quando lo stesso nome torna un'ottava sopra
std::array<S, kMax> namesOf(const Notes& q) { std::array<S, kMax> r; int seen[12] {}; for (int i = 0; i < q.n; ++i) { const int c = q.pitch[(size_t) i] % 12; r[(size_t) i] = pitchName(c) + S::repeatedString(kUp, juce::jmin(2, seen[c]++)); } return r; }
S spaced(int n) { S s(n); for (int i = s.length() - 3; i > 0; i -= 3) s = s.substring(0, i) + " " + s.substring(i); return s; }
void setParam(juce::RangedAudioParameter& p, float real) { const float v = p.convertTo0to1(real); if (std::abs(v - p.getValue()) > 1e-6f) p.setValueNotifyingHost(v); }
void whole(juce::RangedAudioParameter& p, float real) { p.beginChangeGesture(); setParam(p, real); p.endChangeGesture(); }
juce::Font f(float px, bool b = false) { return bahn(px, b); }
constexpr float BX = 250, BW = 640, RY = 112, RH = 26; constexpr int kRows = 10;                     // i fili: una riga per ciclo, la seconda e' adesso
}

// ---------------------------------------------------------------- lamiera
struct PermuteEditor::Plate : juce::Component
{
	Plate() { setInterceptsMouseClicks(false, false); setOpaque(true); setBufferedToImage(true); }
	void paint(G& g) override
	{
		background(g, "PERMUTE", "every order of the notes has a number"); bezel(g, 342, 1128); frame(g, 36, 414, 300, 280, "NOTES"); frame(g, 346, 414, 300, 280, "ORDER"); frame(g, 656, 414, 240, 280, "RHYTHM"); frame(g, 906, 414, 258, 280, "OUTPUT");
		text(g, "Walk", 356, 588, f(11.5f), faint, 1); text(g, "Every", 356, 618, f(11.5f), faint, 1); text(g, "snapshots", 914, 440, f(11.5f), faint, 1); text(g, "a simple tone, to", 1040, 563, f(11), faint, 1); text(g, "hear it without routing", 1040, 577, f(11), faint, 1); text(g, "drag out as MIDI clips", 914, 602, f(11.5f), faint, 1); text(g, "notes go out as MIDI: put it before a synth", 1035, 670, f(11.5f), faint);
	}
};

// ---------------------------------------------------------------- schermo
struct PermuteEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	P& proc; juce::String message; juce::uint32 until = 0; int bead = -1; Screen(P& p) : proc(p) { setTitle("Braid chart"); }
	void advance() { if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > until) message.clear(); repaint(); }
	static float rowY(int i) { return RY + (float) i * RH; }
	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(-48, -66)); g.reduceClipRegion(juce::Rectangle<int>(48, 66, 1104, 318));
		const auto q = proc.notes(); const auto st = proc.settings(); const auto& m = st.melody; const int n = q.n, T = total(n); text(g, "braid chart", 60, 81, f(14, true), phosphor, 1);
		text(g, "drag a bead to another step; click a row below to jump there", 190, 81, f(11.5f), dimGreen, 1); const bool waits = proc.shown.waits;
		text(g, message.isNotEmpty() ? message : ! st.play ? S("Play is off") : waits ? S("waiting for the DAW to play") : n ? "number " + spaced(proc.number() + 1) + " of " + spaced(T) : S(), 1140, 81, f(12, true), message.isNotEmpty() || waits || ! st.play ? colL : phosphor, -1);
		if (n == 0) { text(g, st.keys ? "play some keys" : "choose some notes", 600, 230, f(16), dimGreen); return; }
		const auto names = namesOf(q); const auto c0 = proc.cycle(); const float cw = BW / (float) n; const int L = n + st.rests, mv = moving(m, n), at = proc.shown.run && proc.shown.step >= 0 ? (int) (proc.shown.step % L) : -1;
		std::array<Order, kRows + 1> o; std::array<int, kRows + 1> num {}; for (int i = 0; i <= kRows; ++i) if (c0 - 1 + i >= 0) { num[(size_t) i] = numberAt(m, n, changeOf(m, c0 - 1 + i)); o[(size_t) i] = unrank(num[(size_t) i], n); } const int first = c0 > 0 ? 0 : 1;
		auto where = [&](int row, int v) { const auto& r = o[(size_t) row]; int i = 0; while (r[(size_t) i] != v) ++i; return BX + ((float) i + .5f) * cw; };
		// le ultime note, quelle che Walk puo' cambiare
		g.setColour(colR.withAlpha(.06f)); g.fillRect(BX + (float) (n - mv) * cw, RY - 12, (float) mv * cw, 10 * RH + 24); text(g, "step", BX - 14, 98, f(10.5f), dimGreen, -1);
		for (int i = 0; i < n; ++i) { const float x = BX + ((float) i + .5f) * cw; text(g, S(i + 1), x, 98, f(10.5f, true), i == at ? marker : dimGreen); g.setColour(fineGrid); g.fillRect(x, RY - 10, 1.0f, 10 * RH + 20); } g.setColour(phosphor.withAlpha(.13f)); g.fillRect(60.0f, rowY(1) - 13, 1080.0f, 26.0f);
		for (int v = 0; v < n; ++v) for (int i = first; i < kRows; ++i) { const float a = where(i, v), b = where(i + 1, v), y = rowY(i); juce::Path p; p.startNewSubPath(a, y); p.cubicTo(a, y + RH * .6f, b, y + RH * .4f, b, y + RH); g.setColour(kNote[v].withAlpha(i < 1 ? .3f : a == b ? .55f : .95f)); g.strokePath(p, juce::PathStrokeType(a == b ? 2.4f : 3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
		for (int i = first; i <= kRows; ++i) {
			const float y = rowY(i); const bool cur = i == 1; const auto& r = o[(size_t) i]; text(g, cur ? S("now") : "cycle " + S(c0 + i), 68, y, f(11.5f, cur), cur ? phosphor : dimGreen, 1); text(g, "no. " + spaced(num[(size_t) i] + 1), 226, y, f(11.5f, true), cur ? marker : dimGreen, -1);
			S s; for (int k = 0; k < n; ++k) s << names[(size_t) r[(size_t) k]] << " "; text(g, s.trimEnd(), 914, y, f(12, cur), cur ? marker : dimGreen, 1);
			if (i > first) { int w = 0; for (int k = 0; k < n; ++k) w += o[(size_t) i - 1][(size_t) k] != r[(size_t) k]; text(g, w ? S(w) + " moved" : S("same"), 1132, y, f(11), w ? colR : dimGreen, -1); }
			for (int k = 0; k < n; ++k) {
				const float x = BX + ((float) k + .5f) * cw; const int v = r[(size_t) k]; g.setColour(kNote[v].withAlpha(i < 1 ? .4f : cur ? 1.0f : .9f)); circ(g, x, y, cur ? 10.5f : 3.4f);
				if (cur) { if (k == at || (bead == v)) { g.setColour(marker); g.drawEllipse(x - 12.5f, y - 12.5f, 25, 25, 2); } text(g, names[(size_t) v], x, y + .5f, f(names[(size_t) v].length() > 2 ? 9.0f : 11.0f, true), glass); }
			}
		}
	}
	juce::Point<float> at(const juce::MouseEvent& e) const { return e.position + juce::Point<float>(48, 66); }
	int stepAt(float x, int n) const { return juce::jlimit(0, n - 1, (int) std::floor((x - BX) / (BW / (float) n))); }
	int rowAt(juce::Point<float> p) const { const int i = (int) std::floor((p.y - RY + RH / 2) / RH); return p.x >= 60 && p.x < 1140 && i >= 0 && i <= kRows ? i : -1; }
	void mouseDown(const juce::MouseEvent& e) override
	{
		bead = -1; const int n = proc.notes().n; if (e.mods.isPopupMenu() || n == 0) return; const auto p = at(e); const int i = rowAt(p);
		if (i == 1) { if (p.x >= BX && p.x < BX + BW) bead = unrank(proc.number(), n)[(size_t) stepAt(p.x, n)]; }
		else if (i > 1) { const auto m = proc.settings().melody; proc.setNumber(numberAt(m, n, changeOf(m, proc.cycle() - 1 + i))); }
		repaint();
	}
	void mouseDrag(const juce::MouseEvent& e) override { const int n = proc.notes().n; if (bead >= 0 && bead < n) { proc.put(bead, stepAt(at(e).x, n)); repaint(); } }
	void mouseUp(const juce::MouseEvent&) override { bead = -1; repaint(); }
	void mouseMove(const juce::MouseEvent& e) override { const int i = rowAt(at(e)); setTooltip(i == 1 ? "Drag a note to another step: the two notes change places" : i > 1 ? "Click: play this order now. Index moves there" : ""); }
};

// ---------------------------------------------------------------- tasti e finestrelle
struct PermuteEditor::Button : juce::Component, juce::SettableTooltipClient
{
	juce::String lab; std::function<void()> go; Button(const juce::String& s, const juce::String& title, std::function<void()> q, const juce::String& tip) : lab(s), go(std::move(q)) { setTitle(title); setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) go(); }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat(), lab, false); }
};
struct PermuteEditor::NoteKey : cex::panel::Key
{
	P& proc; int n, colour = -1; NoteKey(P& p, int i) : cex::panel::Key(*p.apvts.getParameter("note" + S(i + 1)), "note", 1, true, "C"), proc(p), n(i) { setTitle("Note " + S(i + 1)); }
	bool active() const override { return proc.value("source") == 0; }
	void refresh() { const auto s = proc.settings(); const int d = degree(s.scale, n); const S t = pitchName(s.root + d) + S::repeatedString(kUp, juce::jmin(2, d / 12)); int j = -1; if (! s.keys && s.on[(size_t) n]) { j = 0; for (int i = 0; i < n; ++i) j += s.on[(size_t) i]; } if (t != lab || j != colour || active() != wasActive) { lab = t; colour = j; wasActive = active(); repaint(); } }
	void paint(G& g) override { const bool act = active(); if (! act) g.beginTransparencyLayer(.4f); drawKey(g, getLocalBounds().toFloat().withHeight(38), lab, act && lit()); if (! act) g.endTransparencyLayer(); if (colour >= 0) { g.setColour(kNote[colour]); g.fillRect(5.0f, 40.0f, 24.0f, 2.5f); } }
	bool wasActive = true;
};
struct PermuteEditor::Window : juce::Component, juce::SettableTooltipClient
{
	std::function<juce::String()> get; std::function<C()> col; std::function<void(int)> go; juce::String seen; C was; float px = 12.5f; juce::String tail;
	Window(std::function<juce::String()> s, std::function<C()> c, std::function<void(int)> next, const juce::String& tip) : get(std::move(s)), col(std::move(c)), go(std::move(next)) { setTooltip(tip); if (go) setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { const auto s = get(); const auto c = col(); if (s != seen || c != was) { seen = s; was = c; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (go && ! e.mods.isPopupMenu()) { go(e.position.x < 24 || e.mods.isShiftDown() ? -1 : 1); refresh(); } }
	void paint(G& g) override
	{
		const auto r = getLocalBounds().toFloat(); lcd(g, r); const auto s = get(); g.setFont(f(px, go != nullptr || px > 13)); g.setColour(col()); g.drawText(s.upToFirstOccurrenceOf("|", false, false), r.withTrimmedLeft(go ? 24.0f : 10.0f).withTrimmedRight(go ? 24.0f : 6.0f), juce::Justification::centredLeft, true);
		if (s.containsChar('|')) text(g, s.fromFirstOccurrenceOf("|", false, false), r.getWidth() - 8, r.getCentreY() + 1, f(12), dimGreen, -1); if (go) { text(g, kLess, 12, r.getCentreY() - 1, f(15, true), phosphor); text(g, kMore, r.getWidth() - 12, r.getCentreY() - 1, f(15, true), phosphor); }
	}
};
// tre ottave: le note scelte con il loro colore; con Keys un clic ne tiene o ne lascia una
struct PermuteEditor::Keyboard : juce::Component, juce::SettableTooltipClient
{
	P& proc; PermuteEditor& ed; Notes q; int base = 60, now = -1; static constexpr float ww = 284.0f / 21; static constexpr int wk[7] { 0, 2, 4, 5, 7, 9, 11 };
	Keyboard(P& p, PermuteEditor& e) : proc(p), ed(e) { setTitle("Keyboard"); }
	int white(int i) const { return base + 12 * (i / 7) + wk[i % 7]; }
	void refresh()
	{
		const auto s = proc.settings(); const auto n = proc.notes(); int b = 12 * (s.octave + 2); if (s.keys) b = n.n == 0 ? 48 : n.pitch[0] >= base && n.pitch[(size_t) n.n - 1] < base + 36 ? base : n.pitch[0] / 12 * 12; const int w = proc.shown.run ? proc.shown.pitch.load() : -1; if (! (n == q) || b != base || w != now) { q = n; base = b; now = w; repaint(); }
		setTooltip(s.keys ? "Click: hold a key. Click again: release it" : "The notes of the melody. Choose Keys to play here");
	}
	int pitchAt(juce::Point<float> p) const { const int i = juce::jlimit(0, 20, (int) (p.x / ww)); if (p.y < 28) for (int k = juce::jmax(0, i - 1); k <= i; ++k) if (k % 7 != 2 && k % 7 != 6 && std::abs(p.x - (float) (k + 1) * ww) <= 4) return white(k) + 1; return white(i); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const int p = pitchAt(e.position); if (! proc.value("source")) { ed.say("choose Keys to play here"); return; } if (p > 127) return; bool has = false; for (int i = 0; i < q.n; ++i) has |= q.pitch[(size_t) i] == p; if (! has && q.n == kMax) { ed.say("8 notes at most"); return; } proc.click(p); }
	int indexOf(int p) const { for (int i = 0; i < q.n; ++i) if (q.pitch[(size_t) i] == p) return i; return -1; }
	void paint(G& g) override
	{
		for (int i = 0; i < 21; ++i) { const int p = white(i), j = indexOf(p); g.setColour(p > 127 ? rgb(0x55565a) : j >= 0 ? kNote[j] : rgb(0xcfccc0)); g.fillRect((float) i * ww + .5f, 0.0f, ww - 1, 46.0f); if (j >= 0 && p == now) { g.setColour(rgb(0x17181a)); circ(g, ((float) i + .5f) * ww, 37, 3); } }
		for (int i = 0; i < 21; ++i) if (i % 7 != 2 && i % 7 != 6) { const int p = white(i) + 1, j = indexOf(p); g.setColour(rgb(0x17181a)); g.fillRect((float) (i + 1) * ww - 4, 0.0f, 8.0f, 28.0f); if (j >= 0) { g.setColour(kNote[j]); g.fillRect((float) (i + 1) * ww - 3, 0.0f, 6.0f, 27.0f); if (p == now) { g.setColour(rgb(0x17181a)); circ(g, (float) (i + 1) * ww, 21, 2.4f); } } }
	}
};
// un ciclo: i passi con le note, poi le pause
struct PermuteEditor::Steps : juce::Component
{
	P& proc; int seen = -1; Steps(P& p) : proc(p) { setInterceptsMouseClicks(false, false); }
	int at() const { const int L = proc.notes().n + proc.value("rests"); return proc.shown.run && proc.shown.step >= 0 && L > 0 ? (int) (proc.shown.step % L) : -1; }
	void refresh() { const int k = (at() + 1) + 100 * proc.notes().n + 1000 * proc.value("rests") + 100000 * proc.value("accent"); if (k != seen) { seen = k; repaint(); } }
	void paint(G& g) override { const int n = proc.notes().n, L = juce::jmax(1, n + proc.value("rests")), a = at(); const float cw = (float) getWidth() / (float) L; for (int i = 0; i < L; ++i) { g.setColour((i < n ? phosphor : ivory).withAlpha(i == a ? 1.0f : i < n ? .4f : .1f)); g.fillRect((float) i * cw, 4.0f, cw - 2, 16.0f); } if (n > 0) { g.setColour(colL.withAlpha(juce::jlimit(.1f, 1.0f, (float) proc.value("accent") / 40))); g.fillRect(0.0f, 0.0f, cw - 2, 3.0f); } }
};
struct PermuteEditor::Slots : juce::Component, juce::SettableTooltipClient
{
	cex::SnapshotBank<16>& s; PermuteEditor& ed; static constexpr float step = 30.4f;
	Slots(cex::SnapshotBank<16>& q, PermuteEditor& e) : s(q), ed(e) { setTitle("Snapshots"); setTooltip("Click: recall, or store in an empty one. Shift+click: store. Alt+click: clear."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const int i = juce::jlimit(0, 7, (int) (e.position.x / step)) + (e.position.y >= 30 ? 8 : 0); if (e.mods.isAltDown()) s.clear(i); else if (e.mods.isShiftDown() || ! s.isFull(i)) { s.store(i); ed.say("stored in " + S(i + 1)); } else s.recall(i); repaint(); }
	void paint(G& g) override { for (int i = 0; i < 16; ++i) { const float x = (float) (i % 8) * step, y = i > 7 ? 30.0f : 0.0f; const bool cur = i == s.current(); drawKey(g, { x, y, 28.5f, 28 }, S(i + 1), cur, true, 11.5f); if (s.isFull(i) && ! cur) { g.setColour(phosphor); circ(g, x + 23, y + 6, 2); } } }
};
struct PermuteEditor::ClipBox : juce::Component, juce::SettableTooltipClient
{
	PermuteEditor& ed; int cycles; bool dragging = false; juce::String lab;
	ClipBox(PermuteEditor& e, int n, const juce::String& s) : ed(e), cycles(n), lab(s) { setTitle(n > 1 ? "MIDI clip, 8 melodies" : "MIDI clip, this melody"); setTooltip(n > 1 ? "Drag to a track: this melody and the seven after it, as a MIDI clip" : "Drag to a track: the melody that plays now, as a MIDI clip"); setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (dragging || e.getDistanceFromDragStart() < 5) return; const int n = ed.proc.notes().n; if (n == 0) { ed.say("no notes"); return; }
		const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Permute " + S(ed.proc.number() + 1) + " of " + S(total(n)) + (cycles > 1 ? " x8" : "") + ".mid"); if (! writeClip(ed.proc, cycles, file)) { ed.say("cannot write the MIDI clip"); return; }
		dragging = true; juce::Component::SafePointer<ClipBox> me(this); juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this, [me] { if (me != nullptr) me->dragging = false; });
	}
	void paint(G& g) override { const auto r = getLocalBounds().toFloat().reduced(1); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(r, 3); juce::Path p, q; p.addRoundedRectangle(r, 3); const float ds[] { 4, 3 }; juce::PathStrokeType(1.3f).createDashedStroke(q, p, ds, 2); g.setColour(phosphor); g.fillPath(q); text(g, lab + "  " + kMore, (float) getWidth() / 2, (float) getHeight() / 2, f(12, true), phosphor); }
};
bool PermuteEditor::writeClip(const PermuteProcessor& p, int cycles, const juce::File& file)
{
	double beats = 0; auto s = p.clip(cycles, beats); if (s.getNumEvents() == 0) return false;
	s.addEvent(juce::MidiMessage::noteOff(p.value("channel"), 0), beats * 960); s.addEvent(juce::MidiMessage::endOfTrack(), beats * 960);        // Live taglia la clip all'ultimo evento: questo nota-off da' la lunghezza giusta
	juce::MidiFile m; m.setTicksPerQuarterNote(960); m.addTrack(s); file.deleteFile(); juce::FileOutputStream o(file); return o.openedOk() && m.writeTo(o, 0);
}

// ---------------------------------------------------------------- montaggio
PermuteEditor::PermuteEditor(PermuteProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H); auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p); put(*screen, 48, 66, 1104, 318);
	auto btn = [&](const S& s, const S& title, int x, int y, int w, int h, std::function<void()> go, const S& tip = {}) { put(*buttons.add(new Button(s, title, std::move(go), tip)), x, y, w, h); };
	auto key = [&](const char* id, const S& s, int x, int y, int w, int h, float v, bool tog, const S& tip = {}) { auto* k = keys.add(new cex::panel::Key(*p.apvts.getParameter(id), id, v, tog, s)); k->setTooltip(tip); put(*k, x, y, w, h); };
	auto win = [&](std::function<S()> s, std::function<C()> c, std::function<void(int)> go, const S& tip, int x, int y, int w, int h) { auto* q = windows.add(new Window(std::move(s), std::move(c), std::move(go), tip)); put(*q, x, y, w, h); return q; };
	auto dial = [&](const char* id, int x, int y, int w = 50, const char* tip = "") { auto* d = dials.add(new cex::panel::Dial(*p.apvts.getParameter(id), id, 15)); d->window = (float) w; d->namePx = 10.5f; d->valuePx = 11.5f; d->setTooltip(tip); content.addAndMakeVisible(d); d->place(x, y); };
	auto green = [] { return phosphor; }; auto turn = [this](const char* id, int d, int lo, int n) { whole(*proc.apvts.getParameter(id), (float) (lo + (proc.value(id) - lo + d + n) % n)); };
	// note
	key("source", "Scale", 44, 430, 92, 26, 0, false, "The degrees of the scale you choose here"); key("source", "Keys", 139, 430, 92, 26, 1, false, "The keys you hold, up to 8. The first key starts the cycle"); key("latch", "Latch", 234, 430, 94, 26, 1, true, "Keys stay when you release them; the next first key starts again");
	win([this] { return pitchName(proc.value("root")); }, green, [turn](int d) { turn("root", d, 0, 12); }, "Root", 44, 462, 86, 24); win([this] { return S(kScale[proc.value("scale")].name); }, green, [turn](int d) { turn("scale", d, 0, kScales); }, "Scale", 136, 462, 192, 24);
	for (int i = 0; i < kMax; ++i) put(*keys.add(new NoteKey(p, i)), 44 + juce::roundToInt((float) i * 35.7f), 494, 34, 43);
	dial("octave", 84, 572); auto* w1 = win([this] { const int n = proc.notes().n; return S(n) + (n == 1 ? " note, " : " notes, ") + spaced(total(n)) + (total(n) == 1 ? " order" : " orders"); }, [] { return ivory; }, nullptr, "", 130, 570, 198, 24); w1->px = 13; keyboard = std::make_unique<Keyboard>(p, *this); put(*keyboard, 44, 640, 284, 46);
	// ordine
	auto* w2 = win([this] { const int n = proc.notes().n; return n ? spaced(proc.number() + 1) + "|of " + spaced(total(n)) : S("-"); }, green, nullptr, "The number of the order that plays now", 354, 430, 186, 34); w2->px = 20;
	auto by = [this](int d) { const int T = total(proc.notes().n); if (T) proc.setNumber((int) mod(proc.number() + d, T)); }; btn(kMinus, "Minus", 544, 430, 45, 34, [by] { by(-1); }, "The order before"); btn("+", "Plus", 592, 430, 46, 34, [by] { by(1); }, "The order after");
	btn("New", "New", 540, 478, 98, 60, [this, by] { const int T = total(proc.notes().n); if (T > 1) by(1 + juce::Random::getSystemRandom().nextInt(T - 1)); }, "Any other order"); dial("index", 400, 508, 58, "Which order the walk starts from"); dial("change", 484, 508, 58, "How many notes at the end may change");
	const char* tip[] { "Always the same order", "The number after", "Two neighbours change places, as bell ringers do", "Any order, never the same twice in a row" }; for (int i = 0; i < 4; ++i) { const int x = 394 + juce::roundToInt((float) i * 61.5f); key("walk", kWalkNames[i], x, 575, 59, 26, (float) i, false, tip[i]); key("every", S(kEvery[i]), x, 605, 59, 26, (float) i, false, "Cycles before the next change"); }
	win([this] { const auto q = proc.notes(); if (q.n == 0) return S("-"); const auto m = proc.settings().melody; if (m.walk == Hold) return S("Hold: always this one"); const auto n = namesOf(q); const auto o = unrank(numberAt(m, q.n, proc.change() + 1), q.n); S s("next:"); for (int i = 0; i < q.n; ++i) s << " " << n[(size_t) o[(size_t) i]]; return s; }, [] { return colR; }, nullptr, "The order after the next change", 354, 640, 284, 24);
	// ritmo
	dial("rate", 700, 486); dial("gate", 776, 486, 50, "Length of the notes"); dial("rests", 852, 486, 50, "Empty steps at the end of each cycle"); dial("velocity", 700, 590); dial("accent", 776, 590, 50, "More velocity on the first note"); key("sync", "Sync", 820, 574, 68, 28, 1, true, "On: follows the DAW. Off: runs by itself at the same tempo"); key("play", "Play", 820, 606, 68, 40, 1, true); steps = std::make_unique<Steps>(p); put(*steps, 664, 660, 224, 24);
	// uscita
	slots = std::make_unique<Slots>(p.snapshots, *this); put(*slots, 914, 450, 244, 58); win([this] { return "Channel " + S(proc.value("channel")); }, green, [turn](int d) { turn("channel", d, 1, 16); }, "MIDI channel of the notes", 914, 522, 118, 24);
	auto colour = [this] { const auto q = proc.notes(); if (proc.shown.run) for (int i = 0; i < q.n; ++i) if (q.pitch[(size_t) i] == proc.shown.pitch) return kNote[i]; return dimGreen; };
	win([this] { const int k = proc.shown.pitch; return ! proc.shown.run || k < 0 ? S("-") : pitchName(k) + S(k / 12 - 2) + "   " + S(proc.shown.vel.load()); }, colour, nullptr, "The last note and its velocity", 1038, 522, 118, 24);
	key("listen", "Listen", 914, 554, 118, 30, 1, true, "Off when the notes go to a synth"); put(*clips.add(new ClipBox(*this, 1, "this melody")), 914, 612, 118, 34); put(*clips.add(new ClipBox(*this, 8, "8 in a row")), 1038, 612, 118, 34);
	timerCallback(); const int w = p.editorWidth; setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440); setSize(w, w * H / W); startTimerHz(40);
}
PermuteEditor::~PermuteEditor() { stopTimer(); }
void PermuteEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void PermuteEditor::say(const juce::String& s) { screen->message = s; screen->until = juce::Time::getMillisecondCounter() + 2000; }
void PermuteEditor::timerCallback() { screen->advance(); keyboard->refresh(); steps->refresh(); for (auto* w : windows) w->refresh(); for (auto* k : keys) if (auto* q = dynamic_cast<NoteKey*>(k)) q->refresh(); }
