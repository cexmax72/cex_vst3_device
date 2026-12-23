#include "Editor.h"
using namespace cex::panel;

namespace {
float posOf(double f) { return (float) (std::log(f / 20.0) / std::log(1000.0)); }
double hzOf(float u) { return 20.0 * std::pow(1000.0, (double) u); }
juce::String secondsText(double t) { return ! std::isfinite(t) ? juce::String("endless") : t >= 60 ? juce::String("60+ s") : t >= 10 ? juce::String(juce::roundToInt(t)) + " s" : juce::String(t, t < 1 ? 2 : 1) + " s"; }
juce::String hzShort(double f) { return f >= 10000 ? juce::String(juce::roundToInt(f / 1000)) + "k" : f >= 1000 ? juce::String(f / 1000, 1) + "k" : juce::String(juce::roundToInt(f)); }
const std::array<std::pair<float, const char*>, 5> kScale { { { 20.0f, "20" }, { 100.0f, "100" }, { 1000.0f, "1k" }, { 10000.0f, "10k" }, { 20000.0f, "20k" } } };
C heat(float a)
{
	auto b = [](float v) { return (juce::uint8) juce::jlimit(0.0f, 255.0f, v); };
	return a < .5f ? C(b(7 + a * 60), b(19 + a * 250), b(13 + a * 150)) : C(b(37 + (a - .5f) * 430), b(144 + (a - .5f) * 222), b(88 + (a - .5f) * 230));
}
const C kIce = rgb(0x8cd7ff);
}

// ---------------------------------------------------------------- pannello fisso (tenuto in memoria come immagine)
struct ReverbEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "REVERB", "two models, one tail"); bezel(g, 372, 1128);
		frame(g, 36, 446, 146, 242, "INPUT"); frame(g, 192, 446, 286, 242, "TAIL"); frame(g, 488, 446, 346, 242, "MOVEMENT AND SPACE"); frame(g, 844, 446, 146, 242, "FREEZE"); frame(g, 1000, 446, 164, 242, "OUTPUT");
		int i = 0; for (const char* s : { "IN", "TAIL", "OUT" }) text(g, s, 1010, 508.0f + 13.0f * (float) i++, bahn(11), ivory, 1);
	}
};

// ---------------------------------------------------------------- lo schermo: spettro della coda nel tempo, e quanto dura ogni frequenza
struct ReverbEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	static constexpr float x0 = 44, w = 700, y0 = 14, h = 292, x1 = 812, w1 = 270;                 // spettrogramma e grafico della durata
	static constexpr int order = 12, size = 1 << order, bands = 97, cols = 240; static constexpr double span = 6;
	enum Grab { none, timeNode, dampLine, cutLine };
	ReverbProcessor& proc; juce::ParameterAttachment time, damp, cut; Grab grab = none;
	juce::dsp::FFT fft { order }; juce::dsp::WindowingFunction<float> win { (size_t) size, juce::dsp::WindowingFunction<float>::hann, false };
	std::vector<float> work = std::vector<float>((size_t) size * 2); juce::Image map { juce::Image::RGB, cols, bands, true, juce::SoftwareImageType() }; juce::int64 column = -1;
	cexreverb::Settings s;

	Screen(ReverbProcessor& p) : proc(p), time(*p.apvts.getParameter("time"), [](float) {}), damp(*p.apvts.getParameter("damping"), [](float) {}), cut(*p.apvts.getParameter("lowcut"), [](float) {}), s(p.settings())
	{
		setTitle("Tail"); setTooltip("Drag the marker for Time, the dashed lines for Damping and Low Cut"); setOpaque(true); map.clear(map.getBounds(), glass);
	}
	static float yOf(double f) { return y0 + h * (1 - clip01(posOf(f))); }
	static float xOf(double t) { return std::isfinite(t) ? x1 + w1 * clip01((float) (std::log(juce::jmax(t, .001) / .1) / std::log(300.0))) : x1 + w1; }
	double fall(double f) const { return cexreverb::fallTime(s, f, proc.rate()); }
	juce::Point<float> marker() const { return { xOf(fall(1000)), yOf(1000) }; }
	float dampY() const { return yOf(cexreverb::dampingCorner(s, proc.rate())); }
	float cutY() const { return yOf(cexreverb::lowCutCorner(s, proc.rate())); }
	Grab at(juce::Point<float> p) const
	{
		if (s.freeze) return none; if (p.getDistanceFrom(marker()) < 16) return timeNode; if (p.x < x0 || p.x > x1 + w1) return none;
		const float a = std::abs(p.y - dampY()), b = std::abs(p.y - cutY()); return juce::jmin(a, b) > 9 ? none : a < b ? dampLine : cutLine;
	}
	juce::ParameterAttachment& attached(Grab g) { return g == timeNode ? time : g == dampLine ? damp : cut; }
	void mouseMove(const juce::MouseEvent& e) override { const auto g = at(e.position); setMouseCursor(g == none ? juce::MouseCursor::NormalCursor : g == timeNode ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::UpDownResizeCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; s = proc.settings(); grab = at(e.position); if (grab != none) attached(grab).beginGesture(); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (grab == none) return;
		// si cerca il valore che porta il segno sotto il mouse: tutte e tre le funzioni sono monotone
		auto q = proc.settings(); double& v = grab == timeNode ? q.time : grab == dampLine ? q.damping : q.lowcut; double lo = 0, hi = grab == timeNode ? 1.25 : 1.0; const double sr = proc.rate();
		const double want = grab == timeNode ? .1 * std::pow(300.0, (double) clip01((e.position.x - x1) / w1)) : hzOf(clip01(1 - (e.position.y - y0) / h));
		for (int i = 0; i < 24; ++i) { v = (lo + hi) / 2; const bool up = grab == timeNode ? cexreverb::fallTime(q, 1000, sr) < want : grab == dampLine ? cexreverb::dampingCorner(q, sr) > want : cexreverb::lowCutCorner(q, sr) < want; (up ? lo : hi) = v; }
		attached(grab).setValueAsPartOfGesture((float) ((lo + hi) / 2)); s = proc.settings(); repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { if (grab != none) { attached(grab).endGesture(); grab = none; } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (const auto g = at(e.position); g != none) { auto* p = proc.apvts.getParameter(g == timeNode ? "time" : g == dampLine ? "damping" : "lowcut"); attached(g).setValueAsCompleteGesture(p->convertFrom0to1(p->getDefaultValue())); } }

	// una colonna ogni 25 ms di suono; se la finestra e' appena aperta riempie anche il passato
	void advance()
	{
		const double hop = proc.tapRate() * span / cols; const auto last = (juce::int64) ((double) proc.tapEnd() / hop); if (last < column) column = -1;
		if (column < 0) { map.clear(map.getBounds(), glass); column = juce::jmax((juce::int64) 0, last - cols); }
		if (last - column > cols) column = last - cols;
		if (const int n = (int) (last - column); n > 0) {
			map.moveImageSection(0, 0, n, 0, cols - n, bands);
			for (int c = 0; c < n; ++c) analyse((juce::int64) ((double) (column + 1 + c) * hop), cols - n + c);
			column = last;
		}
		s = proc.settings(); repaint();
	}
	void analyse(juce::int64 end, int x)
	{
		std::fill(work.begin(), work.end(), 0.0f); proc.copyTap(end, work.data(), size); win.multiplyWithWindowingTable(work.data(), (size_t) size); fft.performFrequencyOnlyForwardTransform(work.data(), true);
		const double bin = proc.tapRate() / size;
		for (int b = 0; b < bands; ++b) {
			// energia della banda, anche quando e' piu' stretta di un punto della FFT
			const double a0 = hzOf((float) b / bands) / bin + .5, a1 = hzOf((float) (b + 1) / bands) / bin + .5; double e = 0;
			for (int k = (int) a0; k <= (int) a1 && k < size / 2; ++k) e += (double) work[(size_t) k] * work[(size_t) k] * (juce::jmin(a1, k + 1.0) - juce::jmax(a0, (double) k));
			const float v = (float) (10 * std::log10(e * 10.7 / size / size + 1e-12) + 72) / 60; map.setPixelAt(x, bands - 1 - b, v <= 0 ? glass : heat(juce::jmin(1.0f, v)));
		}
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality); g.drawImage(map, { x0, y0, w, h }, juce::RectanglePlacement::stretchToFit); const auto small = bahn(11);
		for (int i = 0; i <= 6; ++i) { const float x = x0 + (float) i / 6 * w; g.setColour(strongGrid); g.fillRect(x, y0, 1.0f, h); text(g, i == 6 ? juce::String("now") : "-" + juce::String(6 - i) + " s", x, y0 + h + 13, small, dimGreen, i == 0 ? 1 : i == 6 ? -1 : 0); }
		for (const auto& [f, t] : kScale) { g.setColour(fineGrid); g.fillRect(x0, yOf(f), w, 1.0f); g.fillRect(x1, yOf(f), w1, 1.0f); text(g, t, x0 - 8, yOf(f), small, dimGreen, -1); }
		text(g, "Hz", x0 - 8, y0 + h + 13, small, dimGreen, -1); text(g, "TAIL SPECTRUM", x0 + 8, y0 + 11, bahn(11, true, 1), marker_, 1);
		for (const float t : { .1f, .3f, 1.0f, 3.0f, 10.0f, 30.0f }) { g.setColour(juce::approximatelyEqual(t, 1.0f) || juce::approximatelyEqual(t, 10.0f) ? strongGrid : fineGrid); g.fillRect(xOf(t), y0, 1.0f, h); text(g, t < 1 ? juce::String(t, 1) : juce::String(juce::roundToInt(t)) + (t > 20 ? " s" : ""), xOf(t), y0 + h + 13, small, dimGreen); }
		text(g, "TIME TO FALL 60 dB", x1 + 6, y0 + 11, bahn(11, true, 1), dimGreen, 1);
		juce::Path p; for (int i = 0; i <= 120; ++i) { const float u = (float) i / 120, x = xOf(fall(hzOf(u))), y = y0 + h * (1 - u); i ? p.lineTo(x, y) : p.startNewSubPath(x, y); }
		auto q = p; q.lineTo(x1, y0); q.lineTo(x1, y0 + h); q.closeSubPath(); g.setColour(phosphor.withAlpha(.16f)); g.fillPath(q); glowLine(g, p, phosphor);
		if (! s.freeze) {
			auto line = [&](float y, const juce::String& t, C c) { dashed(g, x0, y, x1 + w1, y, c, 5, 4); g.setColour(rgb(0x0b1d14)); g.fillRoundedRectangle(x0 + w - 124, y - 9, 116, 18, 3); text(g, t, x0 + w - 66, y, bahn(11, true, .6f), c); };
			line(dampY(), "DAMPING  " + hzShort(cexreverb::dampingCorner(s, proc.rate())), colL); line(cutY(), "LOW CUT  " + hzShort(cexreverb::lowCutCorner(s, proc.rate())), colR);
		}
		const auto m = marker(); dashed(g, x1, m.y, x1 + w1, m.y, marker_); if (! s.freeze) node(g, m.x, m.y);
		const bool left = m.x > x1 + w1 - 75; text(g, s.freeze ? juce::String("held") : secondsText(fall(1000)), m.x + (left ? -15.0f : 15.0f), m.y - 15, bahn(13, true), marker_, left ? -1 : 1);
		if (s.freeze) text(g, "FROZEN", x0 + w - 10, y0 + 11, bahn(12, true, 1), kIce, -1);
	}
	const C marker_ = rgb(0xeafff2);
};

struct ReverbEditor::Meters : juce::Component
{
	ReverbProcessor& proc;
	Meters(ReverbProcessor& p) : proc(p) { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override { for (int i = 0; i < 3; ++i) levelBar(g, 0, (float) i * 13, proc.peak(i), 5.8f, 20); }
};
struct ReverbEditor::Note : juce::Component
{
	bool space = false;
	Note() { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override { text(g, space ? "inside the loop" : "only Mod Rate acts with the Classic model", 0, (float) getHeight() / 2, bahn(12), faint, 1); }
};

// ---------------------------------------------------------------- manopole e tasti
struct ReverbEditor::Dial : cex::panel::Dial
{
	ReverbProcessor& proc; juce::String under; bool live = true;
	Dial(ReverbProcessor& p, const char* i, float radius, float win) : cex::panel::Dial(*p.apvts.getParameter(i), i, radius), proc(p) { window = win; }
	juce::String name() const override { return id == "prediv" ? juce::String("Pre-Delay") : cex::panel::Dial::name(); }
	juce::String role() const override { return under; }
	bool active() const override { return live; }
	void refresh()
	{
		const bool space = proc.value("model") == 1, frozen = proc.value("freeze") == 1; juce::String t; bool on = true;
		if (id == "size") on = space;
		else if (id == "pitch" || id == "tone" || id == "modamt") on = space && ! frozen;
		else if (id == "time" || id == "damping" || id == "input" || id == "predelay" || id == "prediv") on = ! frozen;
		else if (id == "lowcut" || id == "modrate") on = ! (space && frozen);      // in Classic agiscono anche sulla coda congelata
		else if (id == "tailmix") on = frozen;
		if (id == "time") { const double v = cexreverb::fallTime(proc.settings(), 1000, proc.rate()); t = frozen ? juce::String("held") : std::isfinite(v) ? secondsText(v) + " at 1k" : juce::String("endless"); }
		if (on != live || t != under) { live = on; under = t; repaint(); }
	}
};
// Freeze con Momentary: congela finche' il tasto resta premuto
struct ReverbEditor::Key : cex::panel::Key
{
	ReverbProcessor& proc; bool held = false;
	Key(ReverbProcessor& p, const char* i, float v, bool tog, const juce::String& t) : cex::panel::Key(*p.apvts.getParameter(i), i, v, tog, t), proc(p) {}
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (id != "freeze" || proc.value("freezemode") == 0 || e.mods.isPopupMenu()) { cex::panel::Key::mouseDown(e); return; }
		held = true; attach.beginGesture(); attach.setValueAsPartOfGesture(1.0f);
	}
	void mouseUp(const juce::MouseEvent&) override { if (held) { held = false; attach.setValueAsPartOfGesture(0.0f); attach.endGesture(); } }
};

// ---------------------------------------------------------------- montaggio
ReverbEditor::ReverbEditor(ReverbProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p); put(*screen, 48, 70, 1104, 340);
	meters = std::make_unique<Meters>(p); put(*meters, 1040, 503, 118, 38); note = std::make_unique<Note>(); put(*note, 502, 471, 300, 20);
	snaps = std::make_unique<cex::panel::Snaps>(p.snapshots, 18.2f, 18.0f); put(*snaps, 1010, 466, 146, 28);
	auto dial = [this](const char* id, int x, int y = 596, float r = 22, float win = 62) { auto* d = dials.add(new Dial(proc, id, r, win)); content.addAndMakeVisible(d); d->place(x, y); };
	dial("input", 74); dial("predelay", 144); dial("prediv", 144); dial("time", 230); dial("diffusion", 300); dial("damping", 370); dial("lowcut", 440);
	int i = 0; for (const char* s : { "modrate", "modamt", "size", "pitch", "tone" }) dial(s, 524 + juce::roundToInt(68.5f * (float) i++));
	dial("duck", 882); dial("tailmix", 952); i = 0; for (const char* s : { "width", "drywet", "level" }) dial(s, 1029 + 53 * i++, 602, 17, 50);
	auto key = [&](const char* id, const char* s, int x, int y, int w, int h, float v, bool tog = false) { put(*keys.add(new Key(proc, id, v, tog, s)), x, y, w, h); };
	key("sync", "Sync", 50, 466, 118, 28, 1, true); key("model", "Classic", 206, 466, 127, 30, 0); key("model", "Space", 337, 466, 127, 30, 1);
	key("freeze", "Freeze", 858, 466, 118, 34, 1, true); key("freezemode", "Latch", 858, 504, 57, 26, 0); key("freezemode", "Moment.", 918, 504, 57, 26, 1);
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
ReverbEditor::~ReverbEditor() { stopTimer(); }
void ReverbEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void ReverbEditor::timerCallback()
{
	screen->advance(); meters->repaint(); snaps->repaint();
	const bool sync = proc.value("sync") == 1, space = proc.value("model") == 1; if (space != note->space) { note->space = space; note->repaint(); }
	for (auto* d : dials) { if (d->id == "predelay") d->setVisible(! sync); else if (d->id == "prediv") d->setVisible(sync); d->refresh(); }
}
