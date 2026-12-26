#include "Editor.h"

using namespace cex::panel; using namespace cexdm; using S = juce::String; using P = DrumMapProcessor;
namespace {
const C kPart[kParts] { rgb(0x62c8ff), rgb(0xe6d84e), rgb(0xff8a72) }; const C kOff = rgb(0x6b6b64); constexpr const char* kShort[] { "BD", "SD", "HH" }; constexpr const char* kLong[] { "kick", "snare", "hat" };
const S kLess = S::fromUTF8("\xe2\x80\xb9"), kMore = S::fromUTF8("\xe2\x80\xba"), kDot = S::fromUTF8("\xc2\xb7"), kEither = S::fromUTF8("\xe2\x88\xaa"), kBoth = S::fromUTF8("\xe2\x88\xa9");
void whole(juce::RangedAudioParameter& p, float real) { p.beginChangeGesture(); const float v = p.convertTo0to1(real); if (std::abs(v - p.getValue()) > 1e-6f) p.setValueNotifyingHost(v); p.endChangeGesture(); }
juce::Font f(float px, bool b = false) { return bahn(px, b); }
constexpr float MX = 62, MY = 98, MQ = 272, GX = 430, GW = 708, CW = GW / kBar, RING[kParts] { 122, 88, 54 }, MCX = MX + MQ / 2, MCY = MY + MQ / 2;
}

// ---------------------------------------------------------------- lamiera
struct DrumMapEditor::Plate : juce::Component
{
	Plate() { setInterceptsMouseClicks(false, false); setOpaque(true); setBufferedToImage(true); }
	void paint(G& g) override
	{
		background(g, "DRUMMAP", "kick, snare and hat from a map of rhythms"); bezel(g, 342, 1128); frame(g, 36, 414, 262, 280, "PATTERN"); frame(g, 308, 414, 236, 280, "PARTS"); frame(g, 554, 414, 250, 280, "DRIFT"); frame(g, 814, 414, 350, 280, "CLOCK " + kDot + " OUTPUT");
		for (int p = 0; p < kParts; ++p) { g.setColour(kPart[p]); g.fillRect(363 + p * 60, 457, 42, 3); } text(g, "Note", 318, 671, f(11.5f), faint, 1); text(g, "parts", 564, 641, f(11.5f), faint, 1); text(g, "repeat bars", 564, 672, f(11.5f), faint, 1);
		text(g, "snapshots", 822, 575, f(11.5f), faint, 1); text(g, "drag out,", 1070, 660, f(11), faint, 1); text(g, "Drift included", 1070, 675, f(11), faint, 1);
	}
};

// ---------------------------------------------------------------- schermo
struct DrumMapEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	P& proc; DrumMapEditor& ed; juce::String message; juce::uint32 until = 0; int grab = 0; Screen(P& p, DrumMapEditor& e) : proc(p), ed(e) { setTitle("Rhythm map"); }
	void advance() { if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > until) message.clear(); repaint(); }

	// la mappa: per ogni punto e parte i 32 passi; una linea dove cambiano
	static constexpr int N = 256; std::array<std::vector<uint32_t>, kParts> bits; std::array<int, kParts> seen { -2, -2, -2 }; juce::Image land;
	void survey(const Settings& s)
	{
		bool changed = ! land.isValid(); for (int p = 0; p < kParts; ++p) {
			const auto& q = s.part[(size_t) p]; const int d = q.on ? byteOf(q.density) : -1; if (d == seen[(size_t) p]) continue; seen[(size_t) p] = d; changed = true; auto& b = bits[(size_t) p]; b.assign((size_t) (N * N), 0); if (d < 0) continue;
			for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) { uint32_t w = 0; for (int k = 0; k < kBar; ++k) w |= (uint32_t) (levelAt(k, p, x, y) > 255 - d) << k; b[(size_t) (y * N + x)] = w; }
		}
		if (! changed) return; land = juce::Image(juce::Image::RGB, N, N, false); juce::Image::BitmapData px(land, juce::Image::BitmapData::writeOnly);
		for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) {
			float r = 7, v = 19, b = 13; for (int p = 0; p < kParts; ++p) { const auto& w = bits[(size_t) p]; const auto i = (size_t) (y * N + x); const float e = ((x && w[i] != w[i - 1]) || (y && w[i] != w[i - N])) ? .46f : (float) juce::BigInteger((juce::uint32) w[i]).countNumberOfSetBits() / 16 * .3f; r += (float) kPart[p].getRed() * e * .6f; v += (float) kPart[p].getGreen() * e * .6f; b += (float) kPart[p].getBlue() * e * .6f; }
			auto c = [](float q) { return (juce::uint8) juce::jmin(255.0f, q); }; px.setPixelColour(x, N - 1 - y, C(c(r), c(v), c(b)));
		}
	}
	static void mark(G& g, const Hit& h, C c, float x, float y, float w, float tall, float a)
	{
		if (h.kind == None) return; const float q = x + (float) h.t * w, high = juce::jmax(3.0f, tall * (float) juce::jmin(127.0, h.vel) / 127), top = y + tall - high, w1 = juce::jmax(2.0f, w - 2);
		if (h.kind == Dropped) { g.setColour(c.withAlpha(.75f * a)); g.drawRect(x + 1, top, w1, high, 1.2f); return; }
		if (h.kind == Roll) { const float gap = 2 * w / (float) h.n; g.setColour(c.withAlpha(a)); for (int i = 0; i < h.n; ++i) { const float z = high * (1 - .5f * (float) i / (float) (h.n - 1)); g.fillRect(q + 1 + (float) i * gap, y + tall - z, juce::jmax(2.0f, gap - 2), z); } return; }
		g.setColour(c.withAlpha(h.kind == Ghost ? .5f * a : a)); g.fillRect(q + 1, top, w1, high); g.setColour(marker.withAlpha(.8f * a)); if (h.kind == Late) g.fillRect(x + 1, y + tall - 2, juce::jmax(2.0f, q - x), 2.0f); if (h.accent) g.fillRect(q + 1, top, w1, 2.5f);
	}
	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(-48, -66)); g.reduceClipRegion(juce::Rectangle<int>(48, 66, 1104, 318)); const auto s = proc.settings(); const Rhythm r(s, proc.shown.shift.load()); const double pos = proc.here(); const auto k0 = proc.bar(); const auto org = proc.shown.origin.load(); const bool waits = proc.shown.waits;
		static const char* hint[] { "a line is where one hit comes or goes: between the lines the rhythm stays the same", "one ring for each part: the hits as far apart as they can be", "one ring for each part: the steps the two grids let through" };
		S what; if (s.mode == Map) what = "Map  " + S(byteOf(s.x)) + " " + kDot + " " + S(byteOf(s.y)); else if (s.mode == Euclid) { what = "Euclid"; for (int p = 0; p < kParts; ++p) what << "   " << r.hits(p) << " in " << s.part[(size_t) p].length; } else { what = "Sieve"; for (const auto& q : s.part) what << "   " << q.m1 << kDot << q.s1 << " " << (q.both ? kBoth : kEither) << " " << q.m2 << kDot << q.s2; }
		const bool warn = message.isNotEmpty() || ! s.play || waits; text(g, "rhythm map", 60, 81, f(14, true), phosphor, 1); text(g, hint[s.mode], 190, 81, f(11.5f), dimGreen, 1); text(g, message.isNotEmpty() ? message : ! s.play ? S("Play is off") : waits ? S("waiting for the DAW to play") : what, 1140, 81, f(12, true), warn ? colL : phosphor, -1);
		if (s.mode == Map) {
			survey(s); g.drawImage(land, { MX, MY, MQ, MQ }); g.setColour(fineGrid); for (int i = 1; i < 4; ++i) { g.fillRect(MX + (float) i * MQ / 4, MY, 1.0f, MQ); g.fillRect(MX, MY + (float) i * MQ / 4, MQ, 1.0f); } g.setColour(strongGrid); g.drawRect(MX, MY, MQ, MQ, 1.0f);
			const float x = MX + (float) s.x * MQ, y = MY + (1 - (float) s.y) * MQ, ds[] { 2, 4 }; g.setColour(marker.withAlpha(.5f)); g.drawDashedLine({ x, MY, x, MY + MQ }, ds, 2); g.drawDashedLine({ MX, y, MX + MQ, y }, ds, 2); g.setColour(glass); circ(g, x, y, 9); g.setColour(marker); g.drawEllipse(x - 9, y - 9, 18, 18, 2.5f); circ(g, x, y, 3); text(g, "drag: Map X and Map Y", MCX, 377, f(10.5f), dimGreen);
		} else {
			for (int p = 0; p < kParts; ++p) {
				const auto& q = s.part[(size_t) p]; const int n = q.length, now = (int) mod(floorDiv((int64_t) std::floor(pos + 1e-6), 2), n); const float R = RING[p], a = q.on ? 1.0f : .3f; auto spot = [&](int i) { return polar(MCX, MCY, R, ((float) i / (float) n - .25f) * 2 * kPi); };
				g.setColour(kPart[p].withAlpha(.3f * a)); g.drawEllipse(MCX - R, MCY - R, 2 * R, 2 * R, 1); juce::Path path; int m = 0; for (int i = 0; i < n; ++i) if (r.cycle(p, (int) mod(i - q.rotate, n))) { const auto z = spot(i); if (m++) path.lineTo(z); else path.startNewSubPath(z); } if (m > 1) { path.closeSubPath(); g.setColour(kPart[p].withAlpha(.7f * a)); g.strokePath(path, juce::PathStrokeType(1.4f)); }
				for (int i = 0; i < n; ++i) { const int v = r.cycle(p, (int) mod(i - q.rotate, n)); const auto z = spot(i); const bool here = proc.shown.run && i == now; g.setColour(v ? (here ? marker : kPart[p]).withAlpha(a) : kPart[p].withAlpha(.45f * a)); circ(g, z.x, z.y, v == 2 && s.accents ? 6.0f : v ? 4.5f : 2.0f); if (here) { g.setColour(marker); g.drawEllipse(z.x - 9, z.y - 9, 18, 18, 1.5f); } }
			}
			text(g, "drag a ring: Rotate", MCX, 377, f(10.5f), dimGreen);
		}
		const double along = pos - (double) k0;
		for (int b = 0; b < 2; ++b) {
			const float y0 = b ? 246.0f : 112.0f; text(g, b ? "next bar" : "this bar", GX, y0 - 13, f(11, true), b ? colR : marker, 1); if (b) { g.setColour(colR.withAlpha(.05f)); g.fillRect(GX, y0 - 4, GW, 114.0f); } for (int i = 0; i <= kBar; i += 2) { g.setColour(i % 8 ? fineGrid : strongGrid); g.fillRect(GX + (float) i * CW, y0, 1.0f, 104.0f); } for (int i = 1; i < 4; ++i) text(g, S(i + 1), GX + (float) i * GW / 4 + 3, y0 - 13, f(10), dimGreen, 1);
			for (int p = 0; p < kParts; ++p) { const float y = y0 + (float) p * 37; const bool on = s.part[(size_t) p].on; text(g, kLong[p], GX - 12, y + 17, f(11, true), kPart[p].withAlpha(on ? 1.0f : .4f), -1); g.setColour(phosphor.withAlpha(.18f)); g.fillRect(GX, y + 30, GW, 1.0f); for (int i = 0; i < kBar; ++i) mark(g, r.at(p, k0 + b * kBar + i), kPart[p], GX + ((float) i + (float) swung(s, k0 + i + org)) * CW, y, CW, 30, (b ? .45f : i <= along ? 1.0f : .6f) * (on ? 1.0f : .2f)); }
		}
		g.setColour(marker); g.fillRect(GX + (float) along * CW - 1, 104.0f, 2.0f, 120.0f);
		float x = GX; for (int i = 0; i < 5; ++i) { static const char* n[] { "accent", "dropped", "ghost", "late", "roll" }; static const float step[] { 66, 72, 58, 50, 0 }; Hit h; h.vel = i == 2 ? 50 : 127; h.kind = i == 1 ? Dropped : i == 2 ? Ghost : i == 3 ? Late : i == 4 ? Roll : Written; h.accent = i == 0; h.t = i == 3 ? .5 : 0; h.n = 3; mark(g, h, phosphor, x - 1, 367, i == 4 ? 6.0f : i == 3 ? 8.0f : 10.0f, 10, 1); text(g, n[i], x + 16, 372, f(10.5f), dimGreen, 1); x += step[i]; }
	}
	juce::Point<float> at(const juce::MouseEvent& e) const { return e.position + juce::Point<float>(48, 66); }
	// 1 = il punto sulla mappa, 2-4 = un anello
	int zone(juce::Point<float> p) const { if (proc.value("mode") == Map) return p.x >= MX && p.x <= MX + MQ && p.y >= MY && p.y <= MY + MQ ? 1 : 0; const float d = std::hypot(p.x - MCX, p.y - MCY); for (int i = 0; i < kParts; ++i) if (std::abs(d - RING[i]) < 16) return 2 + i; return 0; }
	std::vector<juce::RangedAudioParameter*> held; float from = 0; int start = 0;
	float angle(juce::Point<float> p) const { return std::atan2(p.y - MCY, p.x - MCX) / (2 * kPi); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		grab = e.mods.isPopupMenu() ? 0 : zone(at(e)); held.clear(); if (grab == 1) held = { proc.apvts.getParameter("mapx"), proc.apvts.getParameter("mapy") }; else if (grab) { held = { proc.apvts.getParameter("rot" + S(grab - 1)) }; from = angle(at(e)); start = proc.value("rot" + S(grab - 1)); } for (auto* p : held) p->beginChangeGesture(); if (grab == 1) mouseDrag(e);
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		const auto p = at(e); if (grab == 1) { held[0]->setValueNotifyingHost(clip01((p.x - MX) / MQ)); held[1]->setValueNotifyingHost(clip01(1 - (p.y - MY) / MQ)); }
		else if (grab) { const int n = proc.value("len" + S(grab - 1)); float d = angle(p) - from; d -= std::round(d); int v = start + juce::roundToInt(d * (float) n); if (v > 16) v -= n; if (v < -16) v += n; held[0]->setValueNotifyingHost(held[0]->convertTo0to1((float) juce::jlimit(-16, 16, v))); } repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { for (auto* p : held) p->endChangeGesture(); held.clear(); grab = 0; }
	void mouseMove(const juce::MouseEvent& e) override { const int z = zone(at(e)); setTooltip(z == 1 ? "Drag: the point of the map" : z ? S("Drag: Rotate, ") + kLong[z - 2] : S()); setMouseCursor(z == 1 ? juce::MouseCursor::CrosshairCursor : z ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
};

// ---------------------------------------------------------------- comandi
struct DrumMapEditor::Button : juce::Component, juce::SettableTooltipClient
{
	juce::String lab; std::function<juce::String()> get; std::function<void()> go; std::function<bool()> use; bool was = true; Button(const juce::String& s, std::function<void()> q, std::function<bool()> u, const juce::String& tip) : lab(s), go(std::move(q)), use(std::move(u)) { setTitle(s); setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { if (get && get() != lab) { lab = get(); repaint(); } if (use() != was) { was = ! was; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) go(); }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); drawKey(g, getLocalBounds().toFloat(), lab, false); if (! was) g.endTransparencyLayer(); }
};
// tasti e manopole che si sbiadiscono, o spariscono, quando il ritmo scelto non li usa
struct DrumMapEditor::LiveKey : cex::panel::Key { using Key::Key; std::function<bool()> use; bool was = true; bool active() const override { return was; } void refresh() { if (use && use() != was) { was = ! was; repaint(); } } };
struct DrumMapEditor::LiveDial : cex::panel::Dial { using Dial::Dial; std::function<bool()> use; juce::String lab; bool was = true; bool active() const override { return was; } juce::String name() const override { return lab.isEmpty() ? Dial::name() : lab; } void refresh() { if (use && use() != was) { was = ! was; repaint(); } } };
struct DrumMapEditor::Window : juce::Component, juce::SettableTooltipClient
{
	std::function<juce::String()> get; std::function<void(int)> go; std::function<bool()> use; juce::String seen; bool was = true;
	Window(std::function<juce::String()> s, std::function<void(int)> next, const juce::String& tip) : get(std::move(s)), go(std::move(next)) { setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void refresh() { const auto s = get(); const bool u = ! use || use(); if (s != seen || u != was) { seen = s; was = u; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { go(e.position.x < 24 || e.mods.isShiftDown() ? -1 : 1); refresh(); } }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); const auto r = getLocalBounds().toFloat(); lcd(g, r); g.setFont(f(12.5f, true)); g.setColour(phosphor); g.drawText(get(), r.withTrimmedLeft(22).withTrimmedRight(20), juce::Justification::centredLeft, true); text(g, kLess, 11, r.getCentreY() - 1, f(15, true), phosphor); text(g, kMore, r.getWidth() - 11, r.getCentreY() - 1, f(15, true), phosphor); if (! was) g.endTransparencyLayer(); }
};
struct DrumMapEditor::Label : juce::Component
{
	std::function<juce::String()> get; std::function<C()> col; int side; juce::String seen; C was; Label(std::function<juce::String()> s, std::function<C()> c, int a) : get(std::move(s)), col(std::move(c)), side(a) { setInterceptsMouseClicks(false, false); }
	void refresh() { const auto s = get(); const auto c = col(); if (s != seen || c != was) { seen = s; was = c; repaint(); } }
	void paint(G& g) override { text(g, seen, side ? 0.0f : (float) getWidth() / 2, (float) getHeight() / 2, f(11.5f), was, side); }
};
struct DrumMapEditor::Slots : juce::Component, juce::SettableTooltipClient
{
	cex::SnapshotBank<16>& s; DrumMapEditor& ed; static constexpr float step = 41.9f;
	Slots(cex::SnapshotBank<16>& q, DrumMapEditor& e) : s(q), ed(e) { setTitle("Snapshots"); setTooltip("Click: recall, or store in an empty one. Shift+click: store. Alt+click: clear."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const int i = juce::jlimit(0, 7, (int) (e.position.x / step)) + (e.position.y >= 29 ? 8 : 0); if (e.mods.isAltDown()) s.clear(i); else if (e.mods.isShiftDown() || ! s.isFull(i)) { s.store(i); ed.say("stored in " + S(i + 1)); } else s.recall(i); repaint(); }
	void paint(G& g) override { for (int i = 0; i < 16; ++i) { const float x = (float) (i % 8) * step, y = i > 7 ? 29.0f : 0.0f; const bool cur = i == s.current(); drawKey(g, { x, y, 40, 27 }, S(i + 1), cur, true, 11.5f); if (s.isFull(i) && ! cur) { g.setColour(phosphor); circ(g, x + 34, y + 6, 2); } } }
};
// numero in una finestrella: si trascina, o si usa la rotella
struct DrumMapEditor::Num : cex::KnobBase
{
	std::function<bool()> use; bool was = true; Num(juce::RangedAudioParameter& p, const juce::String& tip) : KnobBase(p) { setTitle(p.getName(64)); setTooltip(tip); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
	void refresh() { if (use && use() != was) { was = ! was; repaint(); } }
	void paint(G& g) override { if (! was) g.beginTransparencyLayer(.4f); lcd(g, getLocalBounds().toFloat()); text(g, param.getCurrentValueAsText(), (float) getWidth() / 2, 11.5f, f(12, true), phosphor); if (! was) g.endTransparencyLayer(); }
};
struct DrumMapEditor::ClipBox : juce::Component, juce::SettableTooltipClient
{
	DrumMapEditor& ed; int bars; juce::String lab; bool dragging = false; ClipBox(DrumMapEditor& e, int n) : ed(e), bars(n), lab(n == 1 ? "this bar  " + kMore : S(n) + " bars  " + kMore) { setTitle("MIDI clip, " + S(n) + (n == 1 ? " bar" : " bars")); setTooltip(n == 1 ? "Drag to a track: this bar as a MIDI clip" : "Drag to a track: this bar and the next three as a MIDI clip"); setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (dragging || e.getDistanceFromDragStart() < 5) return; const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("DrumMap " + S(bars) + (bars == 1 ? " bar.mid" : " bars.mid")); if (! writeClip(ed.proc, bars, file)) { ed.say("no hits to drag out"); return; }
		juce::Component::SafePointer<ClipBox> me(this); dragging = juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this, [me] { if (me != nullptr) me->dragging = false; });
	}
	void paint(G& g) override { const auto r = getLocalBounds().toFloat().reduced(1); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(r, 3); juce::Path p, q; p.addRoundedRectangle(r, 3); const float ds[] { 4, 3 }; juce::PathStrokeType(1.3f).createDashedStroke(q, p, ds, 2); g.setColour(phosphor); g.fillPath(q); text(g, lab, (float) getWidth() / 2, (float) getHeight() / 2, f(12, true), phosphor); }
};
bool DrumMapEditor::writeClip(const DrumMapProcessor& p, int bars, const juce::File& file)
{
	double beats = 0; auto s = p.clip(bars, beats); if (s.getNumEvents() == 0) return false; s.addEvent(juce::MidiMessage::noteOff(p.value("channel"), 0), beats * 960); s.addEvent(juce::MidiMessage::endOfTrack(), beats * 960);       // il nota-off finale da' la lunghezza giusta alla clip di Live
	juce::MidiFile m; m.setTicksPerQuarterNote(960); m.addTrack(s); file.deleteFile(); juce::FileOutputStream o(file); return o.openedOk() && m.writeTo(o, 0);
}

// ---------------------------------------------------------------- montaggio
DrumMapEditor::DrumMapEditor(DrumMapProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H); auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p, *this); put(*screen, 48, 66, 1104, 318);
	using Is = std::function<bool()>; const Is map = [this] { return proc.value("mode") == Map; }, cyc = [this] { return proc.value("mode") != Map; }, sv = [this] { return proc.value("mode") == Sieve; };
	auto key = [&](const S& id, const S& s, int x, int y, int w, int h, float v, bool tog, const S& tip = {}, Is use = {}) { auto* k = keys.add(new LiveKey(*p.apvts.getParameter(id), id.toRawUTF8(), v, tog, s)); k->use = std::move(use); k->setTooltip(tip); if (w < 50) k->px = 11.5f; put(*k, x, y, w, h); };
	auto win = [&](std::function<S()> s, std::function<void(int)> go, const S& tip, int x, int y, int w, Is use = {}) { auto* q = windows.add(new Window(std::move(s), std::move(go), tip)); q->use = std::move(use); put(*q, x, y, w, 24); };
	auto dial = [&](const S& id, int x, int y, const char* tip = "", Is use = {}, const S& lab = {}, float wide = 50) { auto* d = dials.add(new LiveDial(*p.apvts.getParameter(id), id.toRawUTF8(), 15)); d->window = wide; d->namePx = 10.5f; d->valuePx = 11.5f; d->use = std::move(use); d->lab = lab; d->setTooltip(tip); content.addAndMakeVisible(d); d->place(x, y); };
	auto label = [&](std::function<S()> s, std::function<C()> c, int side, int x, int y, int w) { put(*labels.add(new Label(std::move(s), std::move(c), side)), x, y - 8, w, 16); };
	auto num = [&](const S& id, int x, int y, int w, const S& tip, Is use = {}) { auto* q = nums.add(new Num(*p.apvts.getParameter(id), tip)); q->use = std::move(use); put(*q, x, y, w, 22); };
	auto turn = [this](const char* id, int d, int lo, int n) { whole(*proc.apvts.getParameter(id), (float) (lo + (proc.value(id) - lo + d + n) % n)); }; auto grey = [] { return faint; };
	// ritmo
	const char* md[] { "Map", "Euclid", "Sieve" }; const char* mt[] { "Rhythms read from a map", "Hits spread evenly", "Two grids for each part" }; for (int i = 0; i < 3; ++i) key("mode", md[i], 44 + i * 83, 429, 80, 26, (float) i, false, mt[i]);
	dial("mapx", 84, 494, "Point of the map, left and right", map); dial("mapy", 167, 494, "Point of the map, down and up", map); dial("chaos", 250, 494, "Raises the levels at random, once a bar", map);
	label([this] { const int m = proc.value("mode"); return S(m == Map ? "X and Y choose the rhythm, Chaos varies it" : m == Euclid ? "hits spread evenly over Length" : "every n steps, from step s"); }, grey, 0, 40, 583, 254);
	for (int i = 0; i < kParts; ++i) {
		const S k(i + 1); const int y = 600 + i * 30, x = 384 + i * 60; label([i] { return S(kShort[i]); }, [sv, i] { return sv() ? kPart[i] : faint; }, 1, 46, y + 11, 24); num("ma" + k, 72, y, 40, "First grid: every n steps", sv); num("sa" + k, 115, y, 40, "First grid: from this step", sv); num("mb" + k, 204, y, 40, "Second grid: every n steps", sv); num("sb" + k, 247, y, 40, "Second grid: from this step", sv);
		auto* j = buttons.add(new Button({}, [this, k] { const S id = "op" + k; whole(*proc.apvts.getParameter(id), (float) (1 - proc.value(id))); }, sv, "Steps of either grid, or only of both")); j->get = [this, k] { return proc.value("op" + k) ? kBoth : kEither; }; put(*j, 160, y, 38, 23);
		key("on" + k, kShort[i], x - 26, 429, 52, 26, 1, true, "Plays this part"); dial("dens" + k, x, 494, "How many hits", {}, kShort[i]); num("len" + k, x - 24, 600, 48, "Length of the cycle, in sixteenths", cyc); num("rot" + k, x - 24, 630, 48, "Moves the cycle later or earlier", cyc); num("note" + k, x - 24, 660, 48, "Note of the drum rack");
		key("drifts" + k, kShort[i], 624 + i * 58, 628, 55, 26, 1, true, "Drift acts on this part");
	}
	label([this] { return S(proc.value("mode") == Euclid ? "Fill" : "Density"); }, grey, 1, 318, 494, 44); auto dim = [cyc] { return cyc() ? faint : kOff; }; label([] { return S("Length"); }, dim, 1, 318, 611, 40); label([] { return S("Rotate"); }, dim, 1, 318, 641, 40); label([cyc] { return S(cyc() ? "Length and Rotate in sixteenths" : "Length and Rotate: Euclid and Sieve"); }, grey, 0, 312, 583, 228);
	// irregolarita'
	dial("drift", 596, 452, "How irregular, for all of them"); dial("drop", 679, 452, "Hits that do not play"); dial("ghost", 762, 452, "Soft hits in the gaps"); dial("late", 596, 546, "Hits that come late"); dial("roll", 679, 546, "Hits that become rolls of 2 to 4 notes");
	put(*buttons.add(new Button("New", [this] { proc.newTake(); say("take " + S(proc.value("take"))); }, [] { return true; }, "Other irregularities")), 735, 540, 56, 26); label([this] { return "take " + S(proc.value("take")); }, grey, 0, 733, 580, 60); const char* rp[] { "Off", "1", "2", "4" }; for (int i = 0; i < 4; ++i) key("repeat", rp[i], 632 + juce::roundToInt((float) i * 41.7f), 660, 40, 26, (float) i, false, i ? "The same irregularities come back" : "The irregularities always change");
	// orologio e uscita
	key("sync", "Sync", 822, 429, 62, 26, 1, true, "On: follows the DAW. Off: runs by itself at Rate"); win([this] { return proc.apvts.getParameter("div")->getCurrentValueAsText(); }, [turn](int d) { turn("div", d, 0, 3); }, "Length of a step", 888, 430, 80, [this] { return proc.value("sync") > 0; });
	put(*buttons.add(new Button("Reset", [this] { proc.restart(); say("from step 1"); }, [] { return true; }, "Starts again from step 1")), 972, 429, 62, 26); key("accents", "Accents", 1038, 429, 118, 26, 1, true, "Accented hits play with the Accent velocity");
	dial("rate", 848, 492, "Speed when Sync is off", [this] { return ! proc.value("sync"); }, {}, 54); dial("swing", 906, 492, "Delays every other sixteenth", {}, {}, 46); dial("vel", 964, 492, "Velocity of the hits", {}, {}, 46); dial("acc", 1022, 492, "Velocity of the accents", [this] { return proc.value("accents") > 0; }, {}, 46);
	key("listen", "Listen", 1052, 462, 51, 36, 1, true, "Three simple sounds, to hear it without a drum rack"); key("play", "Play", 1105, 462, 51, 36, 1, true); win([this] { return "Ch " + S(proc.value("channel")); }, [turn](int d) { turn("channel", d, 1, 16); }, "MIDI channel of the notes", 1052, 506, 104);
	slots = std::make_unique<Slots>(p.snapshots, *this); put(*slots, 822, 585, 336, 56); put(*clips.add(new ClipBox(*this, 1)), 822, 651, 114, 34); put(*clips.add(new ClipBox(*this, 4)), 942, 651, 114, 34);
	timerCallback(); const int w = p.editorWidth; setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440); setSize(w, w * H / W); startTimerHz(40);
}
DrumMapEditor::~DrumMapEditor() { stopTimer(); }
void DrumMapEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void DrumMapEditor::say(const juce::String& s) { screen->message = s; screen->until = juce::Time::getMillisecondCounter() + 2000; }
void DrumMapEditor::timerCallback() { screen->advance(); for (auto* w : windows) w->refresh(); for (auto* w : labels) w->refresh(); for (auto* k : keys) k->refresh(); for (auto* n : nums) n->refresh(); for (auto* d : dials) d->refresh(); for (auto* b : buttons) b->refresh(); }
