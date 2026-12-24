#include "Editor.h"
using namespace cex::panel;
using cexspec::Settings; using View = SpectralProcessor::View; using Tape = cexspec::Tape;

namespace {
const C ice = rgb(0x8cd7ff), orange = rgb(0xff9a5a);
const char* const kGlitch[] { "hold and blow", "shift with aliasing", "second harmonic", "broken high-pass" };
float unitOf(double hz) { return (float) (std::log(hz / 20) / std::log(1000.0)); }
}

// ---------------------------------------------------------------- pannello fisso (tenuto in memoria come immagine)
struct SpectralEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "SPECTRAL", "a spectrum taken apart and rebuilt"); bezel(g, 372, 1128);
		frame(g, 36, 446, 390, 242, "SPECTRUM"); frame(g, 436, 446, 182, 242, "HOLD"); frame(g, 628, 446, 226, 242, "SCRUB"); frame(g, 864, 446, 300, 242, "OUTPUT");
		text(g, "IN", 876, 511, bahn(11), ivory, 1); text(g, "L", 876, 524, bahn(11), colL, 1); text(g, "R", 876, 537, bahn(11), colR, 1); text(g, "A and B are the two spectra in memory", 231, 660, bahn(12), faint);
	}
};

// la registrazione come immagine: una colonna per fotogramma, la piu' nuova a destra
struct SpectralEditor::Sonogram
{
	SpectralProcessor& proc; juce::Image img { juce::Image::RGB, Tape::kFrames, Tape::kBands, true }; std::array<juce::Colour, 256> tint; int head = 0; unsigned turn = ~0u;
	Sonogram(SpectralProcessor& p) : proc(p)
	{
		const C a = rgb(0x07130d), b = rgb(0x43a962), c = rgb(0xf7ffee); for (int i = 0; i < 256; ++i) { const float v = juce::jlimit(0.0f, 1.0f, ((float) i / 255 - .1f) / .85f); tint[(size_t) i] = v < .5f ? a.interpolatedWith(b, v * 2) : b.interpolatedWith(c, v * 2 - 1); }
	}
	void advance(const View& v)
	{
		const unsigned t = proc.heatTurn(); int k = head, n = (v.head - head + Tape::kFrames) % Tape::kFrames; if (t != turn) { turn = t; n = Tape::kFrames; k = v.head; } if (n == 0) return;
		if (n < Tape::kFrames) img.moveImageSection(0, 0, n, 0, Tape::kFrames - n, Tape::kBands); juce::Image::BitmapData d(img, juce::Image::BitmapData::readWrite); for (int i = Tape::kFrames - n; i < Tape::kFrames; ++i) { k = (k + 1) % Tape::kFrames; for (int b = 0; b < Tape::kBands; ++b) d.setPixelColour(i, Tape::kBands - 1 - b, tint[proc.heat(k, b)]); } head = v.head;
	}
	void paint(G& g, juce::Rectangle<float> r) const
	{
		juce::Graphics::ScopedSaveState s(g); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.drawImage(img, r);
	}
};

// trascinare sulla registrazione: accende Scrub e sposta Scan. Con Mom. Scrub si spegne al rilascio
struct SpectralEditor::Scanner
{
	SpectralProcessor& proc; juce::ParameterAttachment scrub, scan; bool on = false;
	Scanner(SpectralProcessor& p) : proc(p), scrub(*p.apvts.getParameter("scrub"), [](float) {}), scan(*p.apvts.getParameter("scan"), [](float) {}) {}
	void begin(float u) { on = true; scrub.beginGesture(); scan.beginGesture(); move(u); scrub.setValueAsPartOfGesture(1); }
	void move(float u) { if (on) scan.setValueAsPartOfGesture(clip01(u)); }
	void end() { if (! on) return; on = false; if (proc.momentary("scrubmode")) scrub.setValueAsPartOfGesture(0); scan.endGesture(); scrub.endGesture(); }
	// 0 = il piu' vecchio registrato: finche' il nastro non e' pieno sta piu' a destra
	static float place(const View& v, double u) { return 1 - (float) ((1 - u) * juce::jmax(1, v.filled) / Tape::kFrames); }
	static float value(const View& v, float x) { return clip01(1 - (1 - x) * (float) Tape::kFrames / (float) juce::jmax(1, v.filled)); }
};

// ---------------------------------------------------------------- lo schermo: quattro secondi di spettro, i due in memoria, quello ricostruito
struct SpectralEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	static constexpr float x0 = 48, y0 = 38, w = 640, h = 272, mx = 708, mw = 188, ox = 918, ow = 164;
	SpectralProcessor& proc; Sonogram& sono; Scanner scanner; juce::ParameterAttachment pos, pitch; Settings s; View v; int grab = 0; std::array<std::array<float, cexspec::Engine::kBands>, 3> level {};
	Screen(SpectralProcessor& p, Sonogram& i) : proc(p), sono(i), scanner(p), pos(*p.apvts.getParameter("position"), [](float) {}), pitch(*p.apvts.getParameter("pitch"), [](float) {}), s(p.settings()), v(p.getView()) { setTitle("Sonogram"); setTooltip("Drag on the recording to scrub it; drag the rings for Position and Pitch (Shift: fine pitch)"); setOpaque(true); }
	juce::Point<float> posNode() const { return { mx + mw * (float) s.position, 29 }; }
	juce::Point<float> pitchNode() const { return { ox + ow - 6, y0 + h * (1 - unitOf(1000 * std::pow(2, s.pitch / 12))) }; }
	int hit(juce::Point<float> p) const { if (p.getDistanceFrom(posNode()) < 14) return 1; if (p.getDistanceFrom(pitchNode()) < 14) return 2; return juce::Rectangle<float>(x0, y0, w, h + 8).contains(p) ? 3 : 0; }
	void mouseMove(const juce::MouseEvent& e) override { const int k = hit(e.position); setMouseCursor(k == 0 ? juce::MouseCursor::NormalCursor : k == 3 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; s = proc.settings(); grab = hit(e.position); if (grab == 1) pos.beginGesture(); else if (grab == 2) pitch.beginGesture(); else if (grab == 3) scanner.begin(Scanner::value(v, (e.position.x - x0) / w)); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (grab == 1) pos.setValueAsPartOfGesture(clip01((e.position.x - mx) / mw)); else if (grab == 3) scanner.move(Scanner::value(v, (e.position.x - x0) / w));
		else if (grab == 2) { const double hz = 20 * std::pow(1000.0, 1 - (e.position.y - y0) / h), st = juce::jlimit(-24.0, 24.0, 12 * std::log2(hz / 1000)); pitch.setValueAsPartOfGesture((float) (e.mods.isShiftDown() ? st : std::round(st))); }
		s = proc.settings(); repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { if (grab == 1) pos.endGesture(); else if (grab == 2) pitch.endGesture(); else if (grab == 3) scanner.end(); grab = 0; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const int k = hit(e.position); if (k == 1) pos.setValueAsCompleteGesture(0); else if (k == 2) pitch.setValueAsCompleteGesture(0); }
	void advance(const Settings& n, const View& q) { s = n; v = q; for (int k = 0; k < 3; ++k) for (int i = 0; i < cexspec::Engine::kBands; ++i) { float& a = level[(size_t) k][(size_t) i]; const float t = proc.band(k, i); a = t > a ? t : a + (t - a) * (k == 2 ? .35f : 1.0f); } repaint(); }
	void side(G& g, int k, float x, float width, C c, float near)
	{
		constexpr int n = cexspec::Engine::kBands; juce::Path l; for (int i = 0; i < n; ++i) { const float px = x + width * clip01(1 + dbOf(level[(size_t) k][(size_t) i]) / 72), py = y0 + h * (1 - ((float) i + .5f) / n); i ? l.lineTo(px, py) : l.startNewSubPath(px, py); }
		auto a = l; a.lineTo(x, y0); a.lineTo(x, y0 + h); a.closeSubPath(); const float t = .35f + .65f * near; g.setColour(c.withAlpha(.2f * t)); g.fillPath(a); g.setColour(c.withAlpha(t)); g.strokePath(l, juce::PathStrokeType(1.3f)); g.setColour(strongGrid); g.fillRect(x, y0, 1.0f, h);
	}
	void paint(G& g) override
	{
		g.fillAll(glass); const auto small = bahn(11); const auto mark = cex::panel::marker; const double len = proc.seconds();
		text(g, v.scrubbing ? "Scrub reads the recording" : v.refilling ? "recording first, then Scrub" : "recording", x0, 18, bahn(17, true), mark, 1); text(g, v.scrubbing ? proc.apvts.getParameter("speed")->getCurrentValueAsText() + " speed" : "the last " + juce::String(len, 1) + " seconds", x0 + w, 18, bahn(12.5f), v.scrubbing ? orange : dimGreen, -1);
		sono.paint(g, { x0, y0, w, h }); g.setColour(phosphor.withAlpha(.25f)); g.drawRect(x0, y0, w, h, 1.0f);
		for (const auto& [f, t] : { std::pair { 20, "20" }, { 100, "100" }, { 500, "500" }, { 1000, "1k" }, { 5000, "5k" }, { 10000, "10k" }, { 20000, "20k" } }) { const float y = y0 + h * (1 - unitOf(f)); g.setColour(phosphor.withAlpha(.13f)); g.fillRect(x0, y, w, 1.0f); text(g, t, x0 - 8, juce::jlimit(y0 + 5, y0 + h - 5, y), small, dimGreen, -1); }
		for (int i = 0; i <= (int) len; ++i) text(g, i ? "-" + juce::String(i) + " s" : juce::String(v.scrubbing ? "newest" : "now"), x0 + w - w * (float) (i / len), y0 + h + 15, small, dimGreen, i ? 0 : -1);
		const float sx = x0 + w * Scanner::place(v, s.scan), rx = x0 + w * Scanner::place(v, v.pos);
		if (v.scrubbing) { g.setColour(orange.withAlpha(.12f)); g.fillRect(juce::jmin(sx, rx), y0, std::abs(rx - sx), h); g.setColour(orange); g.fillRect(rx - 1.2f, y0, 2.4f, h); dashed(g, sx, y0, sx, y0 + h - 9, mark.withAlpha(.8f)); }
		node(g, sx, y0 + h);
		const float p = (float) s.position; const auto c = v.frozen ? ice : phosphor; side(g, 0, mx, 86, c, 1 - p); side(g, 1, mx + 102, 86, c, p); side(g, 2, ox, ow, phosphor, 1);
		text(g, "memory", mx, 11, bahn(13, true), v.frozen ? ice : mark, 1); text(g, v.frozen ? "FROZEN" : v.waiting ? "filling first" : "", mx + mw, 11, bahn(12), ice, -1); text(g, "out", ox, 11, bahn(13, true), mark, 1); text(g, proc.apvts.getParameter("pitch")->getCurrentValueAsText(), ox + ow, 11, bahn(13), phosphor, -1);
		text(g, "A  " + juce::String(100 - juce::roundToInt(p * 100)) + "%", mx, y0 + h + 15, bahn(12, true), p < .6f ? mark : dimGreen, 1); text(g, "B  " + juce::String(juce::roundToInt(p * 100)) + "%", mx + 102, y0 + h + 15, bahn(12, true), p > .4f ? mark : dimGreen, 1); text(g, "rebuilt", ox, y0 + h + 15, bahn(12, true), mark, 1);
		g.setColour(strongGrid); g.fillRect(mx, 28.0f, mw, 2.0f); node(g, posNode().x, posNode().y); const auto q = pitchNode(); dashed(g, ox, q.y, q.x - 9, q.y, mark.withAlpha(.6f)); node(g, q.x, q.y); text(g, "1 kHz", q.x - 16, q.y - 11, small, mark, -1);
	}
};

// la registrazione in piccolo
struct SpectralEditor::Strip : juce::Component, juce::SettableTooltipClient
{
	Sonogram& sono; Scanner scanner; View v;
	Strip(SpectralProcessor& p, Sonogram& i) : sono(i), scanner(p), v(p.getView()) { setTitle("Recording"); setTooltip("Click or drag to scrub from there"); setMouseCursor(juce::MouseCursor::LeftRightResizeCursor); }
	float at(const juce::MouseEvent& e) const { return Scanner::value(v, (e.position.x - 3) / (float) (getWidth() - 6)); }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) scanner.begin(at(e)); }
	void mouseDrag(const juce::MouseEvent& e) override { scanner.move(at(e)); }
	void mouseUp(const juce::MouseEvent&) override { scanner.end(); }
	void advance(const View& q) { v = q; repaint(); }
	void paint(G& g) override { const auto r = getLocalBounds().toFloat(); lcd(g, r); sono.paint(g, r.reduced(3)); if (v.scrubbing) { g.setColour(orange); g.fillRect(3 + (r.getWidth() - 6) * Scanner::place(v, v.pos) - 1.2f, 1.0f, 2.4f, r.getHeight() - 2); } }
};

// tipo di Glitch e livelli: un solo componente trasparente, origine in 446, 500 del pannello
struct SpectralEditor::Traces : juce::Component
{
	SpectralProcessor& proc; View v;
	Traces(SpectralProcessor& p) : proc(p), v(p.getView()) { setInterceptsMouseClicks(false, false); }
	void advance(const View& q) { v = q; repaint(); }
	void paint(G& g) override
	{
		if (! v.glitching) text(g, "four kinds, picked at random", 81, 152, bahn(12), faint); else if (v.glitch[0] == v.glitch[1]) text(g, kGlitch[v.glitch[0] & 3], 81, 152, bahn(12), orange); else for (int c = 0; c < 2; ++c) text(g, (c ? "R  " : "L  ") + juce::String(kGlitch[v.glitch[c] & 3]), 81, 144 + 16 * (float) c, bahn(12), c ? colR : colL);
		for (int i = 0; i < 3; ++i) levelBar(g, 456, 6 + (float) i * 13, proc.peak(i), 7.8f, 31);
	}
};

// ---------------------------------------------------------------- manopole e tasti
struct SpectralEditor::Dial : cex::panel::Dial
{
	juce::String under, value; bool on = true;
	Dial(SpectralProcessor& p, const char* i, float radius, float win, float px) : cex::panel::Dial(*p.apvts.getParameter(i), i, radius) { window = win; namePx = px; }
	juce::String shown() const override { return value.isEmpty() ? cex::panel::Dial::shown() : value; }
	juce::String role() const override { return under; }
	bool active() const override { return on; }
	void refresh(const Settings& s, const View& v, double seconds)
	{
		bool a = true; juce::String t, x;
		if (id == "position") t = s.freeze ? "plays A to B" : "stores A, B"; else if (id == "warp") t = std::abs(s.warp - .5) < .02 ? "straight" : s.warp < .5 ? "folds lows" : "bends highs"; else if (id == "pitch") t = "moves all";
		else if (id == "refresh") { t = std::abs(s.refresh - .5) < .005 ? "every frame" : s.refresh < .5 ? "random bins" : "smears"; a = ! s.freeze || cexspec::blurOf(s.refresh) > .05; }
		else if (id == "quant") t = s.quant <= .48 ? "level steps" : s.quant >= .52 ? "folds peaks" : "untouched";
		else if (id == "speed" || id == "scan") { a = s.scrub; if (id == "scan" && s.scan <= .995) x = "-" + juce::String((1 - s.scan) * seconds * juce::jmax(1, v.filled) / Tape::kFrames, 1) + " s"; }
		if (a != on || t != under || x != value) { on = a; under = t; value = x; repaint(); }
	}
};
// con Mom. il tasto vale finche' si tiene premuto
struct SpectralEditor::Key : cex::panel::Key
{
	SpectralProcessor& proc; bool held = false;
	Key(SpectralProcessor& p, const char* i, float v, bool tog, const juce::String& t) : cex::panel::Key(*p.apvts.getParameter(i), i, v, tog, t), proc(p) {}
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (id.endsWith("mode") || ! proc.momentary((id + "mode").toRawUTF8()) || e.mods.isPopupMenu()) { cex::panel::Key::mouseDown(e); return; }
		held = true; attach.beginGesture(); attach.setValueAsPartOfGesture(1.0f);
	}
	void mouseUp(const juce::MouseEvent&) override { if (held) { held = false; attach.setValueAsPartOfGesture(0.0f); attach.endGesture(); } }
};

// ---------------------------------------------------------------- montaggio
SpectralEditor::SpectralEditor(SpectralProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); sono = std::make_unique<Sonogram>(p); screen = std::make_unique<Screen>(p, *sono); put(*screen, 48, 66, 1104, 348); traces = std::make_unique<Traces>(p); put(*traces, 446, 500, 712, 184);
	strip = std::make_unique<Strip>(p, *sono); put(*strip, 638, 502, 206, 34); snaps = std::make_unique<cex::panel::Snaps>(p.snapshots, 35.5f, 31.5f); put(*snaps, 874, 466, 284, 28);
	auto dial = [this](const char* id, float x, int y, float r, float win, float px) { auto* d = dials.add(new Dial(proc, id, r, win, px)); content.addAndMakeVisible(d); d->place(juce::roundToInt(x), y); };
	int i = 0; for (const char* s : { "position", "warp", "pitch", "refresh", "quant" }) dial(s, 78 + 76.5f * (float) i++, 542, 27, 72, 11.5f); i = 0; for (const char* s : { "speed", "scan" }) dial(s, 692 + 98.0f * (float) i++, 584, 21, 64, 11); i = 0; for (const char* s : { "input", "drywet", "level" }) dial(s, 914 + 100.0f * (float) i++, 590, 21, 68, 11.5f);
	auto key = [&](const char* id, const char* s, int x, int y, int w, int h, float v, bool tog = false) { put(*keys.add(new Key(proc, id, v, tog, s)), x, y, w, h); };
	key("freeze", "Freeze", 446, 466, 162, 34, 1, true); key("freezemode", "Latch", 446, 506, 79, 28, 0); key("freezemode", "Mom.", 529, 506, 79, 28, 1); key("glitch", "Glitch", 446, 560, 162, 34, 1, true); key("glitchmode", "Latch", 446, 600, 79, 28, 0); key("glitchmode", "Mom.", 529, 600, 79, 28, 1);
	key("scrub", "Scrub", 638, 466, 82, 28, 1, true); key("scrubmode", "Latch", 728, 466, 56, 28, 0); key("scrubmode", "Mom.", 788, 466, 56, 28, 1);
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
SpectralEditor::~SpectralEditor() { stopTimer(); }
void SpectralEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void SpectralEditor::timerCallback()
{
	const auto s = proc.settings(); const auto v = proc.getView(); sono->advance(v); screen->advance(s, v); strip->advance(v); traces->advance(v); for (auto* d : dials) d->refresh(s, v, proc.seconds()); snaps->repaint();
}
