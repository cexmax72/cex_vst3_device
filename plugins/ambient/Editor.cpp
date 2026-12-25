#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;

namespace {
using Box = juce::Rectangle<float>;
const Box kCloud { 70, 96, 206, 196 }, kStringBox { 286, 96, 150, 196 }, kRings { 446, 96, 154, 196 }, kDelay { 70, 318, 530, 58 }, kNew { 496, 295, 54, 16 };
constexpr float ringX = 523, ringY = 192, zeroX = 114, delayW = 476, delayY = 347, kSpan = 8;      // il delay si vede per otto battiti
constexpr const char* kDrum[] { "Low", "Mid", "Tick", "Air" };
C panColour(double p) { return p < 0 ? marker.interpolatedWith(colL, (float) juce::jmin(1.0, -p * 1.4)) : marker.interpolatedWith(colR, (float) juce::jmin(1.0, p * 1.4)); }
float waveX(double w) { return kCloud.getX() + 8 + (float) w * (kCloud.getWidth() - 16); }
float sizeU(double seconds) { return (float) std::pow(juce::jlimit(0.0, 1.0, (seconds - .05) / 7.95), 1 / 2.5); }
float sizeY(double u) { return kCloud.getBottom() - 10 - (float) u * (kCloud.getHeight() - 30); }
float beatX(double b) { return zeroX + (float) b / kSpan * delayW; }
Box field(int j, bool steps) { return { 449.0f + (float) j * 37.5f + (steps ? 18.0f : 0.0f), 274, 17, 16 }; }
bool isHit(int i, int k, int n) { return (i * k) % n < k; }
}

struct AmbientEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "AMBIENT", "a cloud, strings and four rhythms in one space", false); text(g, "snapshots", 912, 34, bahn(11.5f), faint, -1); cex::panel::frame(g, 36, 414, 268, 280, "GRAINS"); cex::panel::frame(g, 314, 414, 216, 280, "STRINGS"); cex::panel::frame(g, 540, 414, 124, 280, "RHYTHM"); cex::panel::frame(g, 674, 414, 184, 280, S::fromUTF8("SPACE \xc2\xb7 OUT")); }
};
struct AmbientEditor::Note : juce::Component { std::function<S()> s; int just; float px; Note(std::function<S()> f, int j, float size) : s(std::move(f)), just(j), px(size) { setInterceptsMouseClicks(false, false); } void paint(G& g) override { text(g, s(), just > 0 ? 0 : (float) getWidth() * .5f, (float) getHeight() * .5f, bahn(px), faint, just); } };
// il canale MIDI di una parte: clic per il prossimo, trascinare per sceglierlo
struct AmbientEditor::Channel : juce::Component, juce::SettableTooltipClient
{
	juce::RangedAudioParameter& p; int from = 0; bool moved = false; std::unique_ptr<juce::ParameterAttachment> held;
	Channel(juce::RangedAudioParameter& q) : p(q) { setTitle(q.getName(40)); setTooltip("MIDI channel of this part: click for the next one, drag up or down, double-click for all"); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
	int now() const { return juce::roundToInt(p.convertFrom0to1(p.getValue())); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; from = now(); moved = false; held = std::make_unique<juce::ParameterAttachment>(p, [](float) {}); held->beginGesture(); }
	void mouseDrag(const juce::MouseEvent& e) override { if (! held) return; const int d = -juce::roundToInt((float) e.getDistanceFromDragStartY() / 6); if (d != 0) moved = true; if (moved) held->setValueAsPartOfGesture((float) juce::jlimit(0, 16, from + d)); repaint(); }
	void mouseUp(const juce::MouseEvent& e) override { if (! held) return; if (! moved && e.getNumberOfClicks() < 2) held->setValueAsPartOfGesture((float) ((from + 1) % 17)); held->endGesture(); held = nullptr; repaint(); }
	void mouseDoubleClick(const juce::MouseEvent&) override { setTo(p, 0); repaint(); }
	void paint(G& g) override { g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 2); text(g, p.getText(p.getValue(), 8), (float) getWidth() * .5f, (float) getHeight() * .5f + .5f, bahn(12.5f), phosphor); }
};

// ---------------------------------------------------------------- uno strumento di misura per ogni parte
struct AmbientEditor::Gauges : juce::Component, juce::SettableTooltipClient
{
	enum What { none, cloud, strike, left, right, number, fresh };
	AmbientProcessor& p; AmbientEditor& ed; AmbientProcessor::View v; cexam::Settings s; double time = 0, last = 0; std::array<float, 4> glow {};
	What grab = none; int which = 0; float start = 0; std::array<std::unique_ptr<juce::ParameterAttachment>, 2> held;
	Gauges(AmbientEditor& e) : p(e.ambient), ed(e), s(p.settings()) { setTitle("Ambient"); setTooltip("Drag in the cloud to set Wave and Size, on the strings to set Position, the numbers to set hits and steps, L and R to set the delay times"); setOpaque(true); setBufferedToImage(false); last = now(); }
	static double now() { return juce::Time::getMillisecondCounterHiRes() * .001; }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	juce::Point<float> handle(bool r) const { return { beatX(r ? s.right : s.left), delayY + (r ? 22.0f : -22.0f) }; }
	What at(juce::Point<float> q, int& index) const
	{
		for (int i = 0; i < 8; ++i) if (field(i / 2, i % 2).contains(q)) { index = i; return number; } if (kNew.contains(q)) return fresh; if (kCloud.withTrimmedTop(18).contains(q)) return cloud; if (kStringBox.withTrimmedTop(18).contains(q)) return strike;
		const float a = q.getDistanceFrom(handle(false)), b = q.getDistanceFrom(handle(true)); return juce::jmin(a, b) > 12 ? none : a <= b ? left : right;
	}
	static S numberId(int i) { return S(i % 2 ? "steps" : "hits") + S(i / 2 + 1); }
	void mouseMove(const juce::MouseEvent& e) override { int i = 0; const auto w = at(to(e), i); using M = juce::MouseCursor; setMouseCursor(w == cloud ? M::UpDownLeftRightResizeCursor : w == strike || w == left || w == right ? M::LeftRightResizeCursor : w == number ? M::UpDownResizeCursor : w == fresh ? M::PointingHandCursor : M::NormalCursor); }
	void hold(size_t i, const S& id) { held[i] = std::make_unique<juce::ParameterAttachment>(ed.param(id), [](float) {}); held[i]->beginGesture(); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; s = p.settings(); grab = at(to(e), which); switch (grab) { case cloud: hold(0, "wave"); hold(1, "size"); break; case strike: hold(0, "position"); break; case left: hold(0, "left"); break; case right: hold(0, "right"); break; case number: hold(0, numberId(which)); start = (float) ed.choice(numberId(which)); return; case fresh: ed.newRhythm(); return; default: return; } if (grab != left && grab != right) mouseDrag(e);
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (! held[0]) return; const auto q = to(e);
		if (grab == cloud) { held[0]->setValueAsPartOfGesture(clip01((q.x - kCloud.getX() - 8) / (kCloud.getWidth() - 16))); held[1]->setValueAsPartOfGesture(ed.param("size").convertFrom0to1(clip01((kCloud.getBottom() - 10 - q.y) / (kCloud.getHeight() - 30)))); }
		else if (grab == strike) held[0]->setValueAsPartOfGesture(juce::jlimit(.02f, .5f, (q.x - kStringBox.getX() - 10) / (kStringBox.getWidth() - 20)));
		else if (grab == number) held[0]->setValueAsPartOfGesture(juce::jlimit(which % 2 ? 2.0f : 0.0f, 16.0f, start - std::round((float) e.getDistanceFromDragStartY() / 7)));
		else if (e.getDistanceFromDragStart() > 0) { const double b = (q.x - zeroX) / delayW * kSpan; int best = 0; for (int i = 1; i < 10; ++i) if (std::abs(cexam::timeBeats[i] - b) < std::abs(cexam::timeBeats[best] - b)) best = i; held[0]->setValueAsPartOfGesture((float) best); }
		s = p.settings(); repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { for (auto& h : held) { if (h) h->endGesture(); h = nullptr; } grab = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const auto back = [this](const S& id) { auto& q = ed.param(id); setTo(q, q.convertFrom0to1(q.getDefaultValue())); }; int i = 0; switch (at(to(e), i)) { case cloud: back("wave"); back("size"); break; case strike: back("position"); break; case left: back("left"); break; case right: back("right"); break; case number: back(numberId(i)); break; default: break; } }
	void advance() { s = p.settings(); v = p.getView(); const double t = now(); time += juce::jmin(.1, t - last); last = t; for (size_t j = 0; j < 4; ++j) glow[j] = juce::jmax((float) v.drum[j], glow[j] * .8f); repaint(); }

	static void box(G& g, Box b, const S& name) { g.setColour(strongGrid); g.drawRect(b, 1); text(g, name, b.getX() + 6, b.getY() + 11, bahn(10.5f, true), marker, 1); }
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); text(g, "four gauges", 70, 81, bahn(14, true), phosphor, 1); text(g, S(v.grains) + " grains   " + S(v.strings) + (s.modal ? " bars   " : " strings   ") + S(juce::roundToInt(v.bps * 60)) + " BPM", 600, 81, bahn(11.5f), phosphor, -1); paintCloud(g); paintStrings(g); paintRhythm(g); paintDelay(g);
	}
	// i grani: posizione nell'onda in orizzontale, durata in verticale; il colore e' il lato
	void paintCloud(G& g) const
	{
		box(g, kCloud, "grains"); g.setColour(fineGrid); for (int i = 1; i < 8; ++i) g.fillRect(waveX(i / 8.0), kCloud.getY() + 20, 1.0f, kCloud.getHeight() - 22); for (const double z : { .1, .5, 1.0, 2.0, 4.0 }) { const float y = sizeY(sizeU(z)); g.setColour(fineGrid); g.fillRect(kCloud.getX(), y, kCloud.getWidth(), 1.0f); text(g, z < 1 ? S(juce::roundToInt(z * 1000)) + " ms" : S((int) z) + " s", kCloud.getRight() - 4, y - 6, bahn(9), dimGreen, -1); }
		{ const Box r = Box::leftTopRightBottom(waveX(juce::jmax(0.0, s.wave - .5 * s.spray)), sizeY(sizeU(s.size * std::exp2(.6 * s.spray))), waveX(juce::jmin(1.0, s.wave + .5 * s.spray)), sizeY(sizeU(s.size * std::exp2(-.6 * s.spray)))); for (const auto& l : { juce::Line<float>(r.getTopLeft(), r.getTopRight()), { r.getTopRight(), r.getBottomRight() }, { r.getBottomRight(), r.getBottomLeft() }, { r.getBottomLeft(), r.getTopLeft() } }) dashed(g, l.getStartX(), l.getStartY(), l.getEndX(), l.getEndY(), dimGreen, 3, 4); }
		{ juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(kCloud.toNearestInt()); for (const auto& q : v.grain) if (q.on && q.level > .01) { const float l = (float) juce::jmin(1.0, q.level * 1.4), x = waveX(q.wave), y = sizeY(sizeU(q.size)), r = 3 + 11 * l; const auto c = panColour(q.pan); g.setColour(c.withAlpha(.15f + .4f * l)); circ(g, x, y, r); g.setColour(c.withAlpha(.8f * l)); g.drawEllipse(x - r, y - r, 2 * r, 2 * r, 1); } }
		node(g, waveX(s.wave), sizeY(sizeU(s.size))); text(g, "wave", kCloud.getCentreX(), kCloud.getBottom() + 9, bahn(10), dimGreen); text(g, "size", kCloud.getX() + 34, kCloud.getY() + 29, bahn(10), dimGreen, -1);
	}
	// le otto voci, percosse in Position
	void paintStrings(G& g) const
	{
		const float x0 = kStringBox.getX() + 10, w = kStringBox.getWidth() - 20, px = x0 + (float) s.position * w; box(g, kStringBox, s.modal ? "bars" : "strings");
		for (int i = 0; i < 8; ++i) {
			const auto& q = v.string[(size_t) i]; const float y = kStringBox.getY() + 30 + (float) i * 19.5f, l = (float) juce::jlimit(0.0, 1.0, q.level); const bool on = l > .004f; juce::Path path; const double pi = juce::MathConstants<double>::pi;
			for (int k = 0; k <= (on ? 40 : 1); ++k) { const double u = on ? k / 40.0 : k; double z = 0; if (on) for (int h = 1; h < 6; ++h) z += std::sin(pi * h * q.position) * std::sin(pi * h * u) / std::pow(h, 1.1 + 1.4 * (1 - q.bright)) * std::cos(time * (9 + i) * h); const juce::Point<float> a { x0 + (float) u * w, y + juce::jlimit(-9.0f, 9.0f, 20 * std::sqrt(l) * (float) z) }; k ? path.lineTo(a) : path.startNewSubPath(a); }
			g.setColour(on ? marker : phosphor.withAlpha(.35f)); g.strokePath(path, juce::PathStrokeType(s.modal ? 3.0f : 1.4f)); if (l > .01f) text(g, noteName(q.note), kStringBox.getRight() - 5, y - 7, bahn(9.5f, true), panColour(q.pan), -1);
		}
		const float y = kStringBox.getBottom() - 9; dashed(g, px, kStringBox.getY() + 20, px, y - 9, phosphor, 3, 4); node(g, px, y); text(g, "strike position", kStringBox.getCentreX(), kStringBox.getBottom() + 9, bahn(10), dimGreen);
	}
	void paintRhythm(G& g) const
	{
		box(g, kRings, "rhythm"); text(g, s.notes ? "by notes" : "hits / steps", kRings.getRight() - 5, kRings.getY() + 11, bahn(9.5f), dimGreen, -1);
		for (int j = 0; j < 4; ++j) {
			const float r = 68 - 15 * (float) j, hot = s.rhythm ? juce::jmin(1.0f, glow[(size_t) j]) : 0; const int k = s.hits[(size_t) j], n = s.steps[(size_t) j]; g.setColour(s.notes ? strongGrid.interpolatedWith(marker, hot) : fineGrid); g.drawEllipse(ringX - r, ringY - r, 2 * r, 2 * r, s.notes ? 1 + 3 * hot : 1);
			if (! s.notes) for (int i = 0; i < n; ++i) { const auto a = polar(ringX, ringY, r, -kPi / 2 + (float) i / (float) n * 2 * kPi); const bool h = isHit(i, k, n), on = s.rhythm && v.playing && v.step[(size_t) j] == i; g.setColour(! s.rhythm ? strongGrid : on ? marker : h ? phosphor : phosphor.withAlpha(.4f)); circ(g, a.x, a.y, h ? (on ? 6.0f : 4.0f) : on ? 2.6f : 1.8f); }
			const float x = 448 + (float) j * 37.5f; text(g, kDrum[j], x + 18, 267, bahn(9.5f, true), marker); for (const bool st : { false, true }) { const auto b = field(j, st); g.setColour(rgb(0x0e2418)); g.fillRoundedRectangle(b, 2); text(g, S(st ? n : k), b.getCentreX(), b.getCentreY() + .5f, bahn(11, true), s.notes ? dimGreen : st ? marker : phosphor); }
		}
		g.setColour(phosphor.withAlpha(.4f)); g.drawRoundedRectangle(kNew, 3, 1); text(g, "New", kNew.getCentreX(), kNew.getCentreY() + .5f, bahn(10.5f, true), phosphor);
	}
	// le ripetizioni di un suono: si contano in dodicesimi di battito
	void paintDelay(G& g) const
	{
		constexpr int n = 97; box(g, kDelay, "delay"); g.setColour(strongGrid); g.fillRect(kDelay.getX() + 40, delayY, kDelay.getWidth() - 46, 1.0f); g.setColour(fineGrid); for (int b = 1; b < 8; ++b) g.fillRect(beatX(b), kDelay.getY() + 4, 1.0f, kDelay.getHeight() - 8); g.setColour(marker); g.fillRect(beatX(0) - 1.5f, kDelay.getY() + 8, 3.0f, kDelay.getHeight() - 16);
		const int l = juce::roundToInt(s.left * 12), r = juce::roundToInt(s.right * 12); std::array<double, n> inL {}, inR {}; inL[0] = inR[0] = 1; const float alpha = .35f + .65f * (float) v.mix;
		for (int t = 1; t < n; ++t) { const double a = t >= l ? inL[(size_t) (t - l)] : 0, b = t >= r ? inR[(size_t) (t - r)] : 0; inL[(size_t) t] = s.feedback * (a + (b - a) * s.cross); inR[(size_t) t] = s.feedback * (b + (a - b) * s.cross); const float x = beatX(t / 12.0); if (a > .02) { const float h = 24 * (float) std::pow(juce::jmin(1.0, a), .6); g.setColour(colL.withAlpha(alpha)); g.fillRect(x - 1.5f, delayY - h, 3.0f, h); } if (b > .02) { const float h = 24 * (float) std::pow(juce::jmin(1.0, b), .6); g.setColour(colR.withAlpha(alpha)); g.fillRect(x - 1.5f, delayY, 3.0f, h); } }
		for (const bool k : { false, true }) { const auto h = handle(k); g.setColour(k ? colR : colL); circ(g, h.x, h.y, 5); text(g, S(k ? "R " : "L ") + ed.param(k ? "right" : "left").getCurrentValueAsText(), h.x + 9, h.y, bahn(10, true), k ? colR : colL, 1); }
	}
};

// ---------------------------------------------------------------- montaggio
AmbientEditor::AmbientEditor(AmbientProcessor& p) : Panel(p, { { "Wave", "wave" }, { "Size", "size" }, { "Density", "density" }, { "Tone", "tone" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Bright", "bright" }, { "Position", "position" }, { "Soft", "soft" }, { "Drums", "tune", .5, true }, { "Delay", "mix" } }, "back to gauges"), ambient(p)
{
	face = std::make_unique<Plate>(); gauges = std::make_unique<Gauges>(*this); assemble(*face, *gauges, false);
	const auto toggle = [this](const char* id, const char* name, float x, float y, float w, float h) { return &push(name, x, y, w, h, [this, id] { setTo(param(id), choice(id) ? 0.0f : 1.0f); }, [this, id] { return choice(id) == 1; }, w < 34 ? 11.0f : 12.5f); };
	const auto knobs = [this](std::initializer_list<const char*> l, float x, float step, int y) { int i = 0; for (const char* id : l) dial(id, x + step * (float) i++, y, 15, 50); };
	const auto say = [this](std::function<S()> s, float x, float y, float w, int just, float px) { auto* n = notes.add(new Note(std::move(s), just, px)); put(*n, x, y, w, 16); return n; };
	toggle("grains", "On", 42, 430, 32, 24); row("bank", { "Glass", "Choir", "Organ", "Soft", "Air" }, 77, 430, 44.5f, 42, 24, 11.5f); knobs({ "wave", "size", "density", "spray", "detune" }, 66, 52, 494); knobs({ "tone", "glide", "attack", "release" }, 66, 52, 600); toggle("freeze", "Freeze", 250, 572, 50, 26); push("Scatter", 250, 604, 50, 26, [this] { scatter(); }, nullptr, 11.5f);
	toggle("strings", "On", 320, 430, 32, 24); row("modal", { "Pluck", "Modal" }, 356, 430, 60, 57, 24, 12.5f); knobs({ "decay", "bright", "position", "soft" }, 344, 52, 494); knobs({ "body", "bodysize", "spread" }, 344, 52, 600);
	toggle("rhythm", "On", 544, 430, 30, 24); row("notes", { "Euclid", "Notes" }, 576, 430, 43, 41, 24, 11.5f); knobs({ "step", "drift" }, 571, 62, 494); knobs({ "tune", "drumdecay" }, 571, 62, 600);
	{ int i = 0; for (const char* n : { "Delay", "Mixer", "Play" }) { push(n, 681 + 58 * (float) i, 430, 56, 24, [this, i] { page = i; }, [this, i] { return page == i; }); ++i; } }
	knobs({ "left", "right", "feedback" }, 706, 60, 494); knobs({ "cross", "damp", "mix" }, 706, 60, 600); knobs({ "glevel", "slevel", "rlevel" }, 706, 60, 494); knobs({ "width", "level" }, 706, 60, 600); knobs({ "transp", "fine", "bend" }, 706, 60, 494);
	delayParts = { toggle("sync", "Sync", 681, 666, 48, 22), say([this] { return S(choice("sync") ? "times follow the host" : "times at 120 BPM"); }, 736, 670, 118, 1, 10.5f) };
	playParts = { say([] { return S("voices"); }, 684, 571, 44, 1, 11.5f), say([] { return S("MIDI channel"); }, 684, 600, 90, 1, 11.5f) }; for (int i = 0; i < 4; ++i) playParts.push_back(&push(S(2 * i + 2), 732 + 30 * (float) i, 566, 28, 24, [this, i] { setTo(param("voices"), (float) i); }, [this, i] { return choice("voices") == i; }));
	{ int i = 0; for (const char* id : { "chg", "chs", "chr" }) { const S name(juce::StringArray { "Grains", "Strings", "Rhythm" }[i]); playParts.push_back(say([name] { return name; }, 684 + 56 * (float) i, 620, 50, 0, 11)); auto* c = channels.add(new Channel(param(id))); put(*c, 684 + 56 * (float) i, 638, 50, 20); playParts.push_back(c); ++i; } } playParts.push_back(say([] { return S("click or drag to change"); }, 684, 664, 162, 0, 10.5f)); finish();
}
AmbientEditor::~AmbientEditor() = default;
void AmbientEditor::advance(bool visible) { for (auto* k : delayParts) k->setVisible(page == 0); for (auto* k : playParts) k->setVisible(page == 2); for (auto* n : notes) if (n->isVisible()) n->repaint(); for (auto* c : channels) c->repaint(); if (visible) gauges->advance(); }
bool AmbientEditor::onPage(const S& id) const
{
	static const juce::StringArray delay { "left", "right", "feedback", "cross", "damp", "mix" }, mixer { "glevel", "slevel", "rlevel", "width", "level" }, play { "transp", "fine", "bend" }; return delay.contains(id) ? page == 0 : mixer.contains(id) ? page == 1 : play.contains(id) ? page == 2 : true;
}
bool AmbientEditor::acts(const S& id) const { return (id != "step" && id != "drift") || choice("notes") == 0; }
S AmbientEditor::label(const S& id) const
{
	static const std::map<S, S> names { { "decay", "Decay" }, { "bodysize", "B Size" }, { "tune", "Tune" }, { "drumdecay", "Decay" }, { "left", "Left" }, { "right", "Right" }, { "feedback", "Feedb" }, { "mix", "Mix" }, { "glevel", "Grains" }, { "slevel", "Strings" }, { "rlevel", "Rhythm" } }; const auto i = names.find(id); return i == names.end() ? S() : i->second;
}
void AmbientEditor::scatter()
{
	auto& q = juce::Random::getSystemRandom(); const auto r = [&q](float a, float b) { return a + (b - a) * q.nextFloat(); }; const auto set = [this](const char* id, float v) { setTo(param(id), v); };
	set("wave", q.nextFloat()); set("size", 150 * std::pow(40.0f, q.nextFloat())); set("density", r(4, 26)); set("spray", r(.1f, .9f)); set("detune", q.nextFloat() < .8f ? r(0, 20) : r(20, 70));
}
void AmbientEditor::newRhythm()
{
	auto& q = juce::Random::getSystemRandom(); static constexpr int range[4][2] { { 3, 7 }, { 3, 9 }, { 5, 11 }, { 1, 5 } }; for (int j = 0; j < 4; ++j) { const int n = 7 + q.nextInt(10), k = juce::jmin(n - 1, range[j][0] + q.nextInt(range[j][1] - range[j][0] + 1)); setTo(param("steps" + S(j + 1)), (float) n); setTo(param("hits" + S(j + 1)), (float) k); }
}
