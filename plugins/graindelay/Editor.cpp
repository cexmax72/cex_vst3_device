#include "Editor.h"
using namespace cex::panel;

namespace {
using Grain = GrainDelayProcessor::View::Grain;
const C ice = rgb(0x8cd7ff);
float raw(const GrainDelayProcessor& p, const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
bool on(const GrainDelayProcessor& p, const char* id) { return raw(p, id) > .5f; }
juce::String secs(float s) { return s < 1 ? juce::String(juce::roundToInt(s * 1000)) + " ms" : juce::String(s, 2) + " s"; }

// cosa vuol dire davvero ogni valore, nei due modi (formule del motore)
juce::String valueText(const GrainDelayProcessor& p, const juce::String& id, float v)
{
	if (on(p, "mode")) {
		if (id == "time") return on(p, "freeze") ? "slice " + juce::String(juce::roundToInt(v * 100)) + "%" : juce::String::fromUTF8("\xc3\x97") + juce::String(1 + v * 15, 1);
		if (id == "size") return v < .47f ? "low-pass" : v > .53f ? "high-pass" : "open";
		if (id == "density" && ! on(p, "sync")) return secs(juce::jmax(.0015f, 4 * std::pow(2.0f, -std::abs(v - .5f) * 18)));
	} else {
		if (id == "time") return juce::String(v * 4, 2) + " s";
		if (id == "size") { const bool rev = v < 1.0f / 3; const float cs = rev ? v * 3 * (2 - v * 3) : 1 - 1.5f * (v - 1.0f / 3); return (rev ? "rev " : "") + secs(4 * std::pow(2.0f, -9 * juce::jmin(1.0f, 1.025f * cs))); }
		if (id == "density") {
			if (v >= .48f && v <= .52f) return "by hand";
			const bool r = v > .52f; if (on(p, "sync")) return r ? "random" : "steady";
			const float f = 130.81278f * std::pow(2.0f, -16 * (r ? 1 - v : v)) * (r ? .5f : 1.0f); return (r ? "~" : "") + (f >= 10 ? juce::String(juce::roundToInt(f)) + " /s" : f >= 1 ? juce::String(f, 1) + " /s" : juce::String(1 / f, 1) + " s");
		}
	}
	return p.apvts.getParameter(id)->getText(v, 32);
}
// inviluppo di un grano per Shape, come GrainEnvelope nel motore; t = 0..1
float envelope(float shape, float t)
{
	const float sus = juce::jmax(1 - 3 * shape, 0.0f); float a = juce::jmax(0.0f, (shape - 1.0f / 3) * 1.5f); if (a < .5f) a = a * a * a * 4;
	const float rel = (1 - a) * (1 - sus), smooth = a < .5f ? 2 * a : 2 - 2 * a; float q, b;
	if (t < a) { q = t / a; b = q; } else if (t < a + sus) return 1; else { q = clip01((1 - t) / juce::jmax(1.0e-4f, rel)); b = q * q * q * q; }
	return b + (q * q * (3 - 2 * q) - b) * smooth;
}
// valori possibili con RND: il motore si sposta verso un punto a caso della corsa intera
std::pair<float, float> reach(const GrainDelayProcessor& p, int i)
{
	static constexpr const char* ids[] { "time", "size", "shape", "pitch" }; static constexpr const char* rn[] { "trnd", "srnd", "shrnd", "prnd" };
	const float v = p.apvts.getParameter(ids[i])->getValue(), r = raw(p, rn[i]);
	if (i == 3) return { clip01(v - r / 2), clip01(v + r / 2) };
	if (on(p, "mode")) return { clip01(v - r), clip01(v + r) };
	return { v * (1 - r), v + (1 - v) * r };
}
float pitchOf(const Grain& g) { return 12 * std::log2(juce::jmax(.01f, std::abs(g.speed))); }
// Size di partenza di un grano, dalla sua durata
float sizeOf(const Grain& g) { const float c = clip01(-std::log2(juce::jmax(1.0e-4f, g.length)) / 9 / 1.025f); return g.speed < 0 ? (1 - std::sqrt(1 - c)) / 3 : clip01(1.0f / 3 + (1 - c) / 1.5f); }
}

// ---------------------------------------------------------------- pannello fisso (tenuto in memoria come immagine)
struct GrainDelayEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "GRAINDELAY", "four seconds of sound, read by grains"); bezel(g, 334); text(g, "BUFFER", 40, 410, bahn(12, true, 1.2f), ivory, 1);
		frame(g, 696, 66, 468, 360, "READ"); frame(g, 36, 456, 260, 232, "SEED"); frame(g, 314, 456, 368, 232, "RANDOM"); frame(g, 700, 456, 464, 232, "OUTPUT");
		text(g, "IN", 966, 478, bahn(11), ivory, 1); text(g, "FB", 966, 491, bahn(11), ivory, 1); text(g, "OUT", 966, 504, bahn(11), ivory, 1);
	}
};

// ---------------------------------------------------------------- lo schermo: sotto il suono registrato, sopra i grani che lo leggono
struct GrainDelayEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	static constexpr float x0 = 42, w = 560, ya = 16, ha = 196, yc = ya + ha / 2, yw = 260, hw = 32;
	GrainDelayProcessor& proc; juce::ParameterAttachment time, pitch; bool dragging = false, frozen = false, delay = false; GrainDelayProcessor::View view;
	struct Glow { Grain g; bool fed = false; }; std::vector<Glow> glow;   // scia: i grani corti durano meno di un fotogramma
	Screen(GrainDelayProcessor& p) : proc(p), time(*p.apvts.getParameter("time"), [](float) {}), pitch(*p.apvts.getParameter("pitch"), [](float) {})
	{
		setTitle("Grains"); setTooltip("Drag the marker: Time across, Pitch up. Shift: fine pitch"); setMouseCursor(juce::MouseCursor::CrosshairCursor); setOpaque(true);
	}
	static float xOf(float u) { return x0 + clip01(u) * w; }
	static float yOf(float st) { return yc - juce::jlimit(-28.0f, 28.0f, st) / 28 * (ha / 2); }
	float knob(const char* id) const { return proc.apvts.getParameter(id)->getValue(); }
	bool multitap() const { return delay && ! frozen; }
	// tempo di una ripetizione, in frazioni di quattro secondi; il motore lo sa solo quando ha finito di passare a Delay
	float base() const { return view.delayMode ? view.base : std::pow(2.0f, -std::abs(knob("density") - .5f) * 18); }
	// nel modo Delay il segno sta sulla ripetizione che si sente: tempo base per Taps
	float across() const { return multitap() ? clip01(base() * (1 + knob("time") * 15)) : knob("time"); }
	bool hitTest(int x, int y) override { return x >= x0 - 8 && x <= x0 + w + 8 && y >= ya && y <= yw + hw; }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; dragging = true; time.beginGesture(); pitch.beginGesture(); mouseDrag(e); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (! dragging) return;
		float u = clip01((e.position.x - x0) / w); if (multitap()) u = clip01((u / juce::jmax(1.0e-4f, base()) - 1) / 15);
		time.setValueAsPartOfGesture(u);
		if (e.position.y > ya + ha + 8) return;                               // sulla forma d'onda si muove solo Time
		const float st = juce::jlimit(-24.0f, 24.0f, (yc - e.position.y) / (ha / 2) * 28); pitch.setValueAsPartOfGesture(e.mods.isShiftDown() ? st : std::round(st));
	}
	void mouseUp(const juce::MouseEvent&) override { if (dragging) { dragging = false; time.endGesture(); pitch.endGesture(); } }
	void mouseDoubleClick(const juce::MouseEvent&) override { for (const char* id : { "time", "pitch" }) { auto* p = proc.apvts.getParameter(id); (id[0] == 't' ? time : pitch).setValueAsCompleteGesture(p->convertFrom0to1(p->getDefaultValue())); } }
	void advance()
	{
		frozen = on(proc, "freeze"); delay = on(proc, "mode"); view = proc.getView();
		for (auto& q : glow) { q.fed = false; q.g.level *= .86f; }
		for (int i = 0; i < view.num; ++i) {
			const auto& n = view.grain[(size_t) i]; Glow* best = nullptr; float bd = .02f;
			for (auto& q : glow) if (const float d = std::abs(q.g.age - n.age) + (q.g.speed * n.speed < 0 ? 1.0f : 0.0f) + .01f * std::abs(pitchOf(q.g) - pitchOf(n)); ! q.fed && d < bd) { bd = d; best = &q; }
			if (best == nullptr) { if (glow.size() >= 48) continue; glow.push_back({ n, true }); }
			else { const float l = juce::jmax(best->g.level, n.level); best->g = n; best->g.level = l; best->fed = true; }
		}
		std::erase_if(glow, [](const Glow& q) { return q.g.level < .03f; }); repaint();
	}
	void paint(G& g) override
	{
		g.fillAll(glass);
		for (int i = 0; i <= 16; ++i) {
			const float x = x0 + (float) i / 16 * w; g.setColour(i % 4 ? fineGrid : strongGrid); g.fillRect(x, ya, 1.0f, ha); g.fillRect(x, yw - hw, 1.0f, 2 * hw);
			if (i % 4 == 0) text(g, i ? juce::String(i / 4) + " s ago" : "now", x, yw + hw + 9, bahn(11), dimGreen, i == 0 ? 1 : i == 16 ? -1 : 0);
		}
		for (const int p : { 24, 12, 0, -12, -24 }) { g.setColour(p ? fineGrid : strongGrid); g.fillRect(x0, yOf((float) p), w, 1.0f); text(g, (p > 0 ? "+" : "") + juce::String(p), x0 - 7, yOf((float) p), bahn(11), dimGreen, -1); }
		text(g, "st", x0 - 7, ya - 5, bahn(11), dimGreen, -1);
		const float nx = xOf(across()), ny = yOf(raw(proc, "pitch"));
		{
			const juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(x0, 0, w + 1, yw + hw).toNearestInt());
			constexpr int n = 560; juce::Path top, all; std::array<float, n + 1> pk;
			for (int i = 0; i <= n; ++i) pk[(size_t) i] = std::sqrt(clip01(juce::jmax(proc.tapePeak((float) i / n), proc.tapePeak(juce::jmin(1.0f, ((float) i + .5f) / n))))) * (hw - 2) + .6f;
			for (int i = 0; i <= n; ++i) { const float x = x0 + (float) i * w / n; i ? all.lineTo(x, yw - pk[(size_t) i]) : all.startNewSubPath(x, yw - pk[0]); } for (int i = n; i >= 0; --i) all.lineTo(x0 + (float) i * w / n, yw + pk[(size_t) i]); all.closeSubPath();
			const C wave = frozen ? ice : phosphor; g.setColour(wave.withAlpha(.28f)); g.fillPath(all); g.setColour(wave.withAlpha(.75f)); g.strokePath(all, juce::PathStrokeType(1));
			if (! delay) if (const auto t = reach(proc, 0), p = reach(proc, 3); t.second - t.first > .004f || p.second - p.first > .004f) {
				const juce::Rectangle<float> r = juce::Rectangle<float>::leftTopRightBottom(xOf(t.first), yOf(p.second * 48 - 24), xOf(t.second), yOf(p.first * 48 - 24)).expanded(0, 2);
				g.setColour(marker.withAlpha(.055f)); g.fillRect(r); juce::Path b, d; b.addRectangle(r); constexpr float ds[] { 5, 5 }; juce::PathStrokeType(1).createDashedStroke(d, b, ds, 2); g.setColour(marker.withAlpha(.28f)); g.fillPath(d);
			}
			const float shape = raw(proc, "shape"), gliss = raw(proc, "gliss");
			for (const auto& q : glow) {
				const auto& k = q.g; const float e = clip01(k.level * (delay ? 1.0f : 1.6f)), x = xOf(k.age), y = yOf(pitchOf(k)); const C c = delay ? marker : k.pan < 0 ? colL : colR;
				juce::Path b; constexpr int m = 20;
				if (delay) b.addEllipse(x - 5, y - 4 - 9 * e, 10, 8 + 18 * e);
				else {
					// lungo quanto dura, con il suo inviluppo; se va all'indietro si legge da destra a sinistra
					const float len = juce::jlimit(20.0f, 150.0f, k.length * w), dir = k.speed < 0 ? -1.0f : 1.0f; auto pt = [&](int i, float s) { const float t = (float) i / m; return juce::Point<float>(x + dir * len * (t - k.phase), yOf(pitchOf(k) + gliss * t) + s * (1 + 6 * envelope(shape, t))); };
					b.startNewSubPath(pt(0, -1)); for (int i = 1; i <= m; ++i) b.lineTo(pt(i, -1)); for (int i = m; i >= 0; --i) b.lineTo(pt(i, 1)); b.closeSubPath();
				}
				g.setColour(c.withAlpha(.12f + .6f * e)); g.fillPath(b); g.setColour(c.withAlpha(.3f + .65f * e)); g.strokePath(b, juce::PathStrokeType(1));
				g.setColour(c.withAlpha(.65f * e)); g.fillRect(x - .8f, yw - hw, 1.6f, 2 * hw);
			}
		}
		dashed(g, nx, ya, nx, yw + hw, marker.withAlpha(.5f)); dashed(g, x0, ny, x0 + w, ny, marker.withAlpha(.3f)); node(g, nx, ny);
		const auto big = bahn(14, true); const float r = x0 + w - 10;
		if (multitap()) { text(g, "TIME " + secs(base() * 4), r, 26, big, marker, -1); text(g, "TAP " + valueText(proc, "time", knob("time")) + "  =  " + secs(across() * 4), r, 44, big, marker, -1); }
		else { text(g, delay ? valueText(proc, "time", knob("time")).toUpperCase() : "TIME " + valueText(proc, "time", knob("time")), r, 26, big, marker, -1); if (! delay) text(g, juce::String((int) glow.size()) + (glow.size() == 1 ? " GRAIN" : " GRAINS"), r, 62, bahn(13), dimGreen, -1); }
		text(g, "PITCH " + valueText(proc, "pitch", knob("pitch")), r, multitap() ? 62.0f : 44.0f, big, marker, -1); if (frozen) text(g, "FROZEN", r, 80, bahn(12, true, 1), ice, -1);
	}
};

// ---------------------------------------------------------------- i valori casuali: fin dove arrivano e dove sono caduti i grani
struct GrainDelayEditor::Spread : juce::Component
{
	GrainDelayProcessor& proc; int which; const Screen& scr;
	Spread(GrainDelayProcessor& p, int i, const Screen& s) : proc(p), which(i), scr(s) { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override
	{
		const bool dm = scr.delay, act = ! dm || which == 0 || which == 2; if (! act) g.beginTransparencyLayer(.4f);
		static constexpr const char* ids[] { "time", "size", "shape", "pitch" }; const float w = (float) getWidth() - 4, h = (float) getHeight(); lcd(g, getLocalBounds().toFloat());
		const auto [a, b] = reach(proc, which); g.setColour(phosphor.withAlpha(.2f)); g.fillRect(2 + w * a, 4.0f, w * (b - a), h - 8); g.setColour(marker); g.fillRect(2 + w * proc.apvts.getParameter(ids[which])->getValue() - .75f, 2.0f, 1.5f, h - 4);
		if (! dm && which != 2) for (int i = 0; i < (int) scr.glow.size(); ++i) { const auto& q = scr.glow[(size_t) i].g; const float v = which == 0 ? q.age : which == 1 ? sizeOf(q) : (pitchOf(q) + 24) / 48; g.setColour((q.pan < 0 ? colL : colR).withAlpha(clip01(.35f + q.level))); g.fillRect(2 + w * clip01(v) - 1.25f, 8 + (float) (i * 7 % 22), 2.5f, 2.5f); }
		if (! act) g.endTransparencyLayer();
	}
};
struct GrainDelayEditor::Meters : juce::Component
{
	const Screen& scr; Meters(const Screen& s) : scr(s) { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override { levelBar(g, 0, 0, scr.view.input, 5.6f); levelBar(g, 0, 13, scr.view.feedback, 5.6f); levelBar(g, 0, 26, scr.view.output, 5.6f); }
};

// ---------------------------------------------------------------- manopole e tasti
struct GrainDelayEditor::Dial : cex::panel::Dial
{
	GrainDelayProcessor& proc;
	Dial(GrainDelayProcessor& p, const char* i, float radius) : cex::panel::Dial(*p.apvts.getParameter(i), i, radius), proc(p) {}
	juce::String name() const override
	{
		if (id == "trnd") return "Time"; if (id == "srnd") return "Size"; if (id == "shrnd") return "Shape"; if (id == "prnd") return "Pitch";
		if (on(proc, "mode")) { if (id == "time") return on(proc, "freeze") ? "Slice" : "Taps"; if (id == "size") return "Tone"; if (id == "shape") return "Env"; if (id == "density") return "Time"; }
		return param.getName(64);
	}
	juce::String shown() const override { return valueText(proc, id, norm()); }
	bool active() const override { if (id == "ratio") return on(proc, "sync"); return ! ((id == "gliss" || id == "srnd" || id == "prnd") && on(proc, "mode")); }
	void scale()                                             // secondi, moltiplicatore o posizione nel suono fermo
	{
		marks.clear(); const bool dm = on(proc, "mode"), fz = on(proc, "freeze");
		if (dm && ! fz) for (int i = 1; i <= 16; ++i) { const bool l = i == 1 || i % 4 == 0; marks.push_back({ (float) (i - 1) / 15, l ? juce::String::fromUTF8("\xc3\x97") + juce::String(i) : juce::String(), l ? 11.0f : 5.0f, l ? 2.0f : 1.0f }); }
		else for (int i = 0; i <= 20; ++i) { const bool l = i % 5 == 0; marks.push_back({ (float) i / 20, ! l ? juce::String() : dm ? juce::String(i * 5) : juce::String(i / 5) + " s", l ? 11.0f : 5.0f, l ? 2.0f : 1.0f }); }
	}
};
struct GrainDelayEditor::Key : cex::panel::Key
{
	GrainDelayProcessor& proc;
	Key(GrainDelayProcessor& p, const char* i, float v, bool tog, const juce::String& s) : cex::panel::Key(*p.apvts.getParameter(i), i, v, tog, s), proc(p) {}
	bool active() const override { return id != "undo" || (proc.canUndo() && ::on(proc, "freeze")); }
};
struct GrainDelayEditor::SeedKey : juce::Component, juce::SettableTooltipClient
{
	GrainDelayProcessor& proc; bool down = false;
	SeedKey(GrainDelayProcessor& p) : proc(p) { setTitle("Seed"); setTooltip("Plays one grain; taps the tempo in Delay with Latch off"); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; proc.seedOnce(); down = true; repaint(); }
	void mouseUp(const juce::MouseEvent&) override { down = false; repaint(); }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat(), "Seed", down); }
};

// ---------------------------------------------------------------- montaggio
GrainDelayEditor::GrainDelayEditor(GrainDelayProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p); put(*screen, 48, 68, 616, 306);
	auto dial = [this](const char* id, int x, int y, float r) { auto* d = dials.add(new Dial(proc, id, r)); content.addAndMakeVisible(d); d->place(x, y); };
	dial("time", 824, 264, 64); dial("size", 998, 182, 26); dial("shape", 1104, 182, 26); dial("pitch", 998, 320, 26); dial("gliss", 1104, 320, 26);
	dial("density", 106, 592, 26); dial("ratio", 226, 592, 26);
	int i = 0; for (const char* s : { "trnd", "srnd", "shrnd", "prnd" }) { const int x = 362 + i * 181 / 2; put(*spreads.add(new Spread(proc, i, *screen)), x - 38, 474, 76, 40); dial(s, x, 592, 26); ++i; }
	i = 0; for (const char* s : { "feedback", "drywet", "reverb", "level" }) dial(s, 764 + 112 * i++, 592, 26);
	auto key = [&](const char* id, const juce::String& s, int x, int y, int w, int h, float v, bool tog, const char* tip = "") { auto* k = keys.add(new Key(proc, id, v, tog, s)); put(*k, x, y, w, h); k->setTooltip(tip); };
	key("mode", "Grain", 712, 86, 56, 30, 0, false); key("mode", "Delay", 772, 86, 56, 30, 1, false);
	i = 0; for (const char* s : { "Dirty tape", "Clean tape", "Vintage", "Digital" }) { key("media", s, 846 + i * 77, 86, 74, 30, (float) i, false); ++i; }
	key("freeze", "Freeze", 104, 396, 90, 28, 1, true, "Stops recording and holds the last four seconds");
	const char* ids[] { "reverse", "normalize", "fade", "shuffle", "undo" }; const char* nm[] { "Reverse", "Normalize", "Fade", "Shuffle", "Undo" };
	for (int k = 0; k < 5; ++k) key(ids[k], nm[k], 206 + k * 94, 396, 90, 28, 1, false, k < 4 ? "Edits the recorded sound (turns Freeze on)" : "Undoes the last edit, while Freeze is on");
	seed = std::make_unique<SeedKey>(p); put(*seed, 52, 474, 72, 28); key("latch", "Latch", 130, 474, 72, 28, 1, true, "Grains keep coming without Seed"); key("sync", "Sync", 208, 474, 72, 28, 1, true, "Follows the tempo of the host");
	snaps = std::make_unique<cex::panel::Snaps>(p.snapshots); put(*snaps, 716, 474, 238, 28); meters = std::make_unique<Meters>(*screen); put(*meters, 994, 474, 158, 36);
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
GrainDelayEditor::~GrainDelayEditor() { stopTimer(); }
void GrainDelayEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void GrainDelayEditor::timerCallback()
{
	screen->advance(); meters->repaint(); for (auto* s : spreads) s->repaint();
	// scritte, scale e comandi sbiaditi dipendono da questi tasti
	const int sig = (on(proc, "mode") ? 1 : 0) + (on(proc, "sync") ? 2 : 0) + (on(proc, "freeze") ? 4 : 0) + (proc.canUndo() ? 8 : 0) + 16 * (proc.snapshots.current() + 1);
	if (sig != lastSig) { lastSig = sig; dials[0]->scale(); for (auto* d : dials) d->repaint(); for (auto* k : keys) k->repaint(); snaps->repaint(); }
	auto& big = *dials[0]; const bool had = ! big.dots.empty(); big.dots.clear();
	if (! screen->delay) for (const auto& q : screen->glow) big.dots.push_back({ q.g.age, (q.g.pan < 0 ? colL : colR).withAlpha(clip01(.2f + q.g.level * 1.6f)) });
	if (had || ! big.dots.empty()) big.repaint();
}
