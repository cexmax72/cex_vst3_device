#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using View = TableOscProcessor::View;

struct TableOscEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "TABLEOSC", "a wavetable oscillator with its own modulators"); cex::panel::frame(g, 36, 414, 198, 280, "TABLE"); cex::panel::frame(g, 244, 414, 198, 280, S::fromUTF8("WARP \xc2\xb7 UNISON")); text(g, "or drop a WAV", 201, 518, bahn(9.5f), ivory); text(g, "copies", 405, 518, bahn(11), ivory); }
};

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
	TableView(TableOscEditor& e) : ed(e), proc(e.osc), pos(e.param("position"), [](float) {}), s(proc.settings()) { setTitle("Wavetable"); setTooltip("Drag the ring to move Position"); addAndMakeVisible(rows); addAndMakeVisible(top); }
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
		if (hi - lo > .002) { const auto a = spot(juce::jmax(0.0, lo)), b = spot(juce::jmin(1.0, hi)); juce::Path p; p.addQuadrilateral(a.x, a.y, b.x, b.y, b.x + tw, b.y, a.x + tw, a.y); g.setColour(tint(cexmod::kA1).withAlpha(.10f)); g.fillPath(p); }
		struct Q { double pos; int i; }; std::array<Q, cexmod::kVoices> on; int n = 0; for (int i = 0; i < cexmod::kVoices; ++i) if (v.voice[(size_t) i].amp > .001) on[(size_t) n++] = { v.voice[(size_t) i].pos, i }; std::sort(on.begin(), on.begin() + n, [](const Q& a, const Q& b) { return a.pos > b.pos; });
		float ly = 1e6f; std::array<float, cexmod::kVoices> yy {}; for (int k = n - 1; k >= 0; --k) { ly = juce::jmin(spot(on[(size_t) k].pos).y, ly - 13); yy[(size_t) k] = ly; }
		for (int k = 0; k < n; ++k) { const auto& q = on[(size_t) k]; const auto& w = v.voice[(size_t) q.i]; const auto c = voiceTint(q.i).withAlpha(juce::jlimit(.15f, 1.0f, (float) w.amp * 1.5f)); g.setColour(c); g.strokePath(rows.line(q.pos), juce::PathStrokeType(2.3f, juce::PathStrokeType::curved)); const auto o = spot(q.pos); circ(g, o.x + tw + 8, o.y, 3.5f); text(g, noteName(w.note), o.x + tw + 16, yy[(size_t) k], bahn(11), c, 1); }
		const auto o = spot(s.pos); node(g, o.x, o.y);
		// la forma dopo il Warp, per la nota piu' nuova
		const auto& w = v.voice[(size_t) v.newest]; const bool live = v.sounding && w.amp > 0; const double p = live ? w.pos : s.pos, a = live ? w.amount : s.amount, r = live ? w.ratio : s.ratio; juce::Path l; const auto rd = [&](double ph) { ph -= std::floor(ph); return rows.at(p, juce::jmin(cextab::kView - 1, (int) (ph * cextab::kView))); };
		for (int i = 0; i <= 220; ++i) { const double ph = i / 220.0 - (i == 220 ? 1e-6 : 0); double y = 0; switch (s.warp) { case 1: y = rd(ph + a * a * .5 / std::sqrt(r) * std::sin(2 * kPi * r * ph)); break; case 2: { const double k = 1 - .9 * a; y = ph < k ? rd(ph / k) : rd(0); break; } case 3: y = rd(ph * (1 + 7 * a * a)); break; case 4: y = std::asin(std::sin(rd(ph) * (1 + 5 * a * a) * kPi / 2)) * 2 / kPi; break; default: y = rd(ph); } const float x = 70 + (float) i / 2, z = 158 - (float) y * 26; i ? l.lineTo(x, z) : l.startNewSubPath(x, z); }
		g.setColour(phosphor); g.strokePath(l, juce::PathStrokeType(1.6f));
	}
	S choiceName() const { const int b = ed.choice("bank"); if (b < 4) return "front = frame 1"; const auto n = proc.wavName(); return n.isEmpty() ? S("no WAV yet: a sine") : n.substring(0, 24) + (rows.t ? ", " + S(rows.t->frames) + (rows.t->frames == 1 ? " frame" : " frames") : S()); }
};

// ---------------------------------------------------------------- montaggio
TableOscEditor::TableOscEditor(TableOscProcessor& p) : Panel(p, { { "Position", "position" }, { "Amount", "amount" }, { "Ratio", "ratio" }, { "Detune", "detune" }, { "Width", "width" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Wave", "wave" }, { "Sub", "sub" }, { "Level", "level" } }, "back to the table"), osc(p)
{
	face = std::make_unique<Plate>(); table = std::make_unique<TableView>(*this); assemble(*face, *table);
	dial("position", 68, 494); dial("fade", 135, 494); dial("stretch", 68, 600); dial("smear", 135, 600); dial("amount", 276, 494); dial("ratio", 343, 494); dial("detune", 276, 600); dial("width", 343, 600); dial("offset", 410, 600); int i = 0; for (const char* s : { "wave", "sub", "velo", "level" }) dial(s, 631 + 64.5f * (float) i++, 600);
	row("bank", { "Basic", "Harm", "Form", "PWM", "User" }, 44, 430, 37, 35, 24, 10); row("warp", { "Off", "FM", "PW", "Sync", "Fold" }, 252, 430, 37, 35, 24, 11.5f); row("unison", { "1", "2", "4" }, 376, 480, 20, 19, 26, 12);
	push("Load", 176, 480, 50, 26, [this] { choose(); }); push("Reset", 176, 586, 50, 26, [this] { setTo(param("stretch"), 0); setTo(param("smear"), 0); }, [this] { return proc.apvts.getRawParameterValue("stretch")->load() == 0 && proc.apvts.getRawParameterValue("smear")->load() == 0; }, 11.5f);
	finish();
}
TableOscEditor::~TableOscEditor() = default;
void TableOscEditor::advance(bool visible) { if (visible) table->advance(osc.settings(), osc.getView()); }
bool TableOscEditor::acts(const S& id) const { if (id == "ratio") return choice("warp") == 1; if (id == "amount") return choice("warp") > 0; return ! (id == "detune" || id == "width" || id == "offset") || choice("unison") > 0; }

// ---------------------------------------------------------------- file
void TableOscEditor::choose() { chooser = std::make_unique<juce::FileChooser>("Load a wavetable (frames of 2048 samples) or a single cycle", juce::File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) { if (c.getResult().existsAsFile()) open(c.getResult()); }); }
void TableOscEditor::open(const juce::File& f) { if (! osc.load(f)) juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Cex TableOsc", "This file cannot be read: " + f.getFileName(), this); }
void TableOscEditor::fileDragEnter(const juce::StringArray&, int, int) { table->setAlpha(.6f); }
void TableOscEditor::fileDragExit(const juce::StringArray&) { table->setAlpha(1); }
void TableOscEditor::filesDropped(const juce::StringArray& f, int, int) { table->setAlpha(1); if (! f.isEmpty()) open(juce::File(f[0])); }
