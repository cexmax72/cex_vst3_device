#include "Editor.h"
using namespace cex::panel;
using cexgran::Settings; using View = GranularProcessor::View;

namespace {
const C ice = rgb(0x8cd7ff);
const char* const kModes[] { "Granular", "Stretch", "Looping", "Spectral" }; const char* const kSync[] { "Free", "1/4", "1/8", "1/16", "1/32" };
juce::String secs(double t) { return t >= 1 ? juce::String(t, 2) + " s" : juce::String(juce::roundToInt(t * 1000)) + " ms"; }

// la finestra dei grani, con le formule del motore
struct Shape
{
	float slope = 0, bias = 1, smooth = 0; bool ramps = false;
	static Shape of(double texture, bool ramps)
	{
		Shape s; const float w = texture < .75 ? (float) texture * 1.333f : 1.0f; s.ramps = ramps; using GR = grainlib::Grain;
		if (ramps) { s.slope = std::pow(GR::InterpolatePlateau(grainlib::slope_response, juce::jmin(w, .9999f), 3), 27.0f); s.bias = GR::InterpolatePlateau(grainlib::bias_response, juce::jmin(w, .9999f), 3); }
		else if (w >= .5f) s.smooth = (w - .5f) * 2; else s.slope = .5f / (w + .01f);
		return s;
	}
	float operator()(float a) const
	{
		if (a <= 0 || a >= 1) return 0; const float p = a * 2; if (ramps) return juce::jmin(1.0f, p <= bias ? p * slope / bias : (2 - p) * slope / (2 - bias));
		const float g = p >= 1 ? 2 - p : p; return smooth > 0 ? g + smooth * (.5f - .5f * std::cos(kPi * g) - g) : juce::jmin(1.0f, g * slope);
	}
	juce::String name() const { if (! ramps) return smooth > .3f ? "smooth" : smooth > 0 || slope < 2 ? "triangle" : "box"; return slope > 2 ? "box" : bias > 1.5f ? "rise" : bias < .5f ? "fall" : bias > .9f && bias < 1.1f ? "triangle" : "ramp"; }
};

// dove legge ogni modo, in secondi: Position sposta `near` di `span`, Size fa la lunghezza `len`
struct Place
{
	double near = 0, span = 1, len = 0, offset = 0;
	Place(const Settings& s, const View& v, double base)
	{
		const double r = base / (v.lofi ? 2 : 1), n = v.seconds * r, ratio = std::pow(2, s.pitch / 12); if (n < 1) return;
		if (s.mode == cexgran::Granular) { double g = cexgran::Engine::grainSamples(s.size); if (ratio > 1) g = juce::jmin(g, n * .25 / ratio); span = juce::jmax(1.0, n - g * ratio - g) / r; len = g * ratio / r; }
		else if (s.mode == cexgran::Stretch) { const double w = 4096 * std::pow(2, (s.size - 1) * 5); span = juce::jmax(1.0, n - 2 * w / ratio - 2 * w) / r; len = w / r; offset = .5 * w / r; }
		else if (s.mode == cexgran::Looping) { const double m = n - 64; if (v.state == cexgran::Frozen) { len = (v.tapped ? v.loopLength : (.01 + .99 * s.size * s.size * s.size) * m / r); span = m * 15 / 16 / r; near = juce::jmin(s.position * span + 64 / r, m / r - len); return; } span = m / r; if (v.tapped) { near = v.delay; return; } }
		near = offset + s.position * span;
	}
	// il valore di Size che da' una lunghezza
	static double sizeFor(double l, const Settings& s, const View& v, double base)
	{
		const double r = base / (v.lofi ? 2 : 1), n = juce::jmax(1.0, l * r); if (s.mode == cexgran::Granular) return std::log2(n / std::pow(2, s.pitch / 12) / 1024) / 4;
		if (s.mode == cexgran::Stretch) return std::log2(n / 4096) / 5 + 1; return std::cbrt(juce::jmax(0.0, (l / v.seconds - .01) / .99));
	}
};
bool posActs(const Settings& s, const View& v) { return ! (s.mode == cexgran::Looping && v.tapped && v.state != cexgran::Frozen); }
bool sizeActs(const Settings& s, const View& v) { return ! (s.mode == cexgran::Looping && v.tapped && v.state == cexgran::Frozen); }
juce::Path areaOf(float x0, float x1, float y, float h, const std::function<float(float)>& f, int n = 30) { juce::Path p; p.startNewSubPath(x0, y); for (int i = 0; i <= n; ++i) { const float q = (float) i / (float) n; p.lineTo(x0 + (x1 - x0) * q, y - h * f(juce::jlimit(.001f, .999f, q))); } p.lineTo(x1, y); p.closeSubPath(); return p; }
}

// ---------------------------------------------------------------- pannello fisso (tenuto in memoria come immagine)
struct GranularEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "GRANULAR", "four seconds of sound, taken apart"); bezel(g, 372, 1128);
		frame(g, 36, 446, 424, 242, "READ"); frame(g, 470, 446, 134, 242, "WINDOW"); frame(g, 614, 446, 220, 242, "BUFFER"); frame(g, 844, 446, 320, 242, "OUTPUT");
		text(g, "IN", 856, 508, bahn(11), ivory, 1); text(g, "L", 856, 521, bahn(11), colL, 1); text(g, "R", 856, 534, bahn(11), colR, 1);
	}
};

// ---------------------------------------------------------------- lo schermo: la memoria e quello che ogni grano legge
struct GranularEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	static constexpr float x0 = 36, w = 1032, yl = 50, hl = 150, yw = 272, hw = 42, yb = yw - hw - 13, fy = 56, fh = 256;
	GranularProcessor& proc; juce::ParameterAttachment pos, size; Settings s; View v; int grab = 0; float top = 1e-6f; std::array<int, cexgran::Engine::kGrains> lane {}; std::array<float, cexgran::Engine::kBins> level {};
	Screen(GranularProcessor& p) : proc(p), pos(*p.apvts.getParameter("position"), [](float) {}), size(*p.apvts.getParameter("size"), [](float) {}), s(p.settings()), v(p.getView()) { setTitle("Memory"); setTooltip("Drag the round handle for Position, the end of the bracket for Size"); setOpaque(true); lane.fill(-1); }

	bool spectral() const { return v.mode == cexgran::Spectral; }
	Place place() const { return { s, v, proc.baseRate() }; }
	float xOf(double ago) const { return x0 + w * (float) (ago / juce::jmax(.1f, v.seconds)); }
	bool bracket() const { return v.mode != cexgran::Looping || v.state == cexgran::Frozen; }
	float rowOf(double p) const { return fy + fh * (float) (p * (v.frames - 1) + 1) / v.frames - 4; }
	juce::Point<float> node1() const { return spectral() ? juce::Point<float>(x0 + w - 14, rowOf(s.position)) : juce::Point<float>(xOf(place().near), yb); }
	float edge() const { const auto p = place(); return xOf(p.near + p.len); }
	int hit(juce::Point<float> p) const
	{
		if (p.getDistanceFrom(node1()) < 14 && posActs(s, v)) return 1; if (spectral() || ! bracket() || ! sizeActs(s, v)) return 0; return std::abs(p.y - yb) < 13 && std::abs(p.x - edge()) < 10 ? 2 : 0;
	}
	void mouseMove(const juce::MouseEvent& e) override { const int h = hit(e.position); setMouseCursor(h == 0 ? juce::MouseCursor::NormalCursor : h == 2 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { s = proc.settings(); if (e.mods.isPopupMenu()) return; grab = hit(e.position); if (grab) (grab == 1 ? pos : size).beginGesture(); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (! grab) return; const auto p = place(); const double ago = (e.position.x - x0) / w * v.seconds;
		if (grab == 2) size.setValueAsPartOfGesture(clip01((float) Place::sizeFor(ago - p.near, s, v, proc.baseRate())));
		else pos.setValueAsPartOfGesture(clip01(spectral() ? ((e.position.y + 4 - fy) * v.frames / fh - 1) / (v.frames - 1) : (float) ((ago - p.offset) / p.span)));
		s = proc.settings(); repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { if (grab) { (grab == 1 ? pos : size).endGesture(); grab = 0; } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (const int h = hit(e.position)) (h == 1 ? pos : size).setValueAsCompleteGesture(h == 1 ? .3f : .55f); }

	void advance()
	{
		s = proc.settings(); v = proc.getView(); s.mode = v.mode; for (size_t i = 0; i < level.size(); ++i) level[i] = proc.bin((int) i);      // insieme alla posizione di scrittura, se no il bordo sfarfalla
		// ogni grano tiene la sua riga finche' suona
		for (size_t i = 0; i < lane.size(); ++i) if (! v.grain[i].on) lane[i] = -1;
		for (size_t i = 0; i < lane.size(); ++i) if (v.grain[i].on && lane[i] < 0) { int l = 0; while (std::find(lane.begin(), lane.end(), l) != lane.end()) ++l; lane[i] = l; }
		repaint();
	}
	void titles(G& g, const juce::String& sub)
	{
		const bool f = v.state == cexgran::Frozen; const auto p = place(); text(g, kModes[(size_t) v.mode], x0, 18, bahn(17, true), cex::panel::marker, 1); text(g, sub, x0, 36, bahn(12), dimGreen, 1);
		const juce::String n = v.mode == cexgran::Granular ? juce::String(v.grains) + (v.grains == 1 ? " grain" : " grains") : v.mode == cexgran::Stretch ? juce::String("2 windows") : v.mode == cexgran::Looping ? (f ? "loop " + secs(p.len) : "delay " + secs(v.delay)) : juce::String(v.frames) + " stored frames";
		text(g, n, x0 + w, 18, bahn(17, true), cex::panel::marker, -1); text(g, f ? "FROZEN" : v.state == cexgran::WaitingHit ? "waiting for a hit" : v.state == cexgran::Refilling ? "filling, then freeze" : "recording", x0 + w, 36, bahn(12), v.state == cexgran::Recording ? dimGreen : ice, -1);
	}
	void paint(G& g) override
	{
		g.fillAll(glass); if (spectral()) { titles(g, v.state == cexgran::Frozen ? "Position moves from one stored spectrum to the next" : "the sound is stored at Position; sweep it to fill the others"); spectra(g); return; }
		const bool frozen = v.state == cexgran::Frozen; const auto small = bahn(11); titles(g, v.mode == cexgran::Granular ? "each shape is a grain: where it reads, for how long, with which window" : v.mode == cexgran::Stretch ? "two windows read around Position and overlap" : frozen ? "the part of the sound that repeats" : "one head reads the sound back later");
		const int unit = v.seconds > 8 ? 4 : 1; for (int i = 0; i <= 16; ++i) { const double a = i * .25 * unit; const float x = juce::jmin(x0 + w, xOf(a)); g.setColour(i % 4 ? fineGrid : strongGrid); g.fillRect(x, yl, 1.0f, yw + hw - yl); if (i % 4 == 0) text(g, i ? juce::String((int) a) + " s ago" : frozen ? "end" : "now", x, yw + hw + 13, small, dimGreen, i == 0 ? 1 : i == 16 ? -1 : 0); }
		const auto p = place();
		{
			juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(x0 - 4, yl - 4, w + 8, yw + hw - yl + 5).toNearestInt()); wave(g, frozen ? ice : phosphor);
			if (v.mode == cexgran::Granular) {
				if (s.rndPos > 0) { g.setColour(cex::panel::marker.withAlpha(.05f)); const float a = xOf(p.near - s.rndPos * p.span), b = xOf(p.near + p.len + s.rndPos * p.span); g.fillRect(a, yl, b - a, yw + hw - yl); }
				int most = 4; for (const int l : lane) most = juce::jmax(most, l + 1); const float lh = juce::jmin(34.0f, hl / (float) most);
				for (size_t i = 0; i < lane.size(); ++i) if (const auto& q = v.grain[i]; q.on) {
					const Shape f { q.slope, q.bias, q.smooth, q.ramps }; const float y = yl + hl - (float) lane[i] * lh - 2, h = lh - (lh > 12 ? 5.0f : 1.0f), a = xOf(q.to), b = xOf(q.from), k = juce::jlimit(0.0f, 1.0f, q.at), hx = q.reverse ? a + (b - a) * k : b - (b - a) * k, e = f(k); const auto c = q.pan < -.02f ? colL : q.pan > .02f ? colR : cex::panel::marker;
					const auto shape = areaOf(a, b, y, h, [&](float u) { return f(q.reverse ? u : 1 - u); }); g.setColour(c.withAlpha(.2f)); g.fillPath(shape); g.setColour(c.withAlpha(.9f)); g.strokePath(shape, juce::PathStrokeType(1.2f)); g.setColour(c.withAlpha(.25f + .75f * e)); g.fillRect(hx - 1, y - h - 1, 2.0f, h + 2); g.setColour(c.withAlpha(.55f * e)); g.fillRect(hx - .75f, yw - hw, 1.5f, 2 * hw);
				}
			}
			else if (v.mode == cexgran::Stretch) { for (int i = 0; i < 2; ++i) if (const auto& q = v.window[i]; q.on) {
				const float y = yl + hl - 24 - (float) i * 62, a = xOf(q.to), b = xOf(q.from), hx = b - (b - a) * clip01(q.at); const auto shape = areaOf(a, b, y, 46, [](float u) { return u < .5f ? 2 * u : 2 - 2 * u; }); g.setColour(phosphor.withAlpha(.2f)); g.fillPath(shape); g.setColour(phosphor); g.strokePath(shape, juce::PathStrokeType(1.4f)); g.setColour(cex::panel::marker); g.fillRect(hx - 1, y - 46, 2.0f, 46.0f); g.setColour(cex::panel::marker.withAlpha(.6f)); g.fillRect(hx - .75f, yw - hw, 1.5f, 2 * hw);
			} }
			else if (v.mode == cexgran::Looping) {
				const float hx = xOf(frozen ? v.loopStart + juce::jmax(0.0f, v.loopLength - v.loopAt) : v.delay);
				if (frozen) { const float a = xOf(v.loopStart), b = xOf(v.loopStart + v.loopLength); g.setColour(ice.withAlpha(.14f)); g.fillRect(a, yl + 20, b - a, yw + hw - yl - 20); g.setColour(ice); g.drawRect(a, yl + 20, b - a, yw + hw - yl - 20, 1.5f); }
				else { juce::Path q, d; q.startNewSubPath(x0, yw - hw - 20); q.quadraticTo((x0 + hx) / 2, yl + 10, hx, yw - hw - 20); const float ds[] { 5, 5 }; juce::PathStrokeType(1.4f).createDashedStroke(d, q, ds, 2); g.setColour(phosphor); g.fillPath(d); text(g, secs(v.delay) + " later", juce::jmax((x0 + hx) / 2, x0 + 50), yl + 26, bahn(13, true), phosphor); }
				g.setColour(cex::panel::marker); g.fillRect(hx - 1, yw - hw - 20, 2.0f, 2 * hw + 20);
			}
		}
		g.setColour(cex::panel::marker); const float a = xOf(p.near), b = xOf(p.near + p.len); if (bracket()) { g.drawLine(a, yb, b, yb, 2); g.drawLine(b, yb - 7, b, yb + 7, 2); } if (posActs(s, v)) node(g, a, yb);
	}
	void wave(G& g, C c)
	{
		constexpr int n = cexgran::Engine::kBins; const float h = v.head * n; const int first = (int) h; juce::Path p; std::array<float, n> y; auto x = [&](int i) { return x0 + w * clip01(i ? (h - (float) first + (float) i - .5f) / n : 0.0f); };
		for (int i = 0; i < n; ++i) y[(size_t) i] = juce::jmax(.6f, hw * std::pow(juce::jmin(1.0f, level[(size_t) ((first - i + 2 * n) % n)]), .7f));
		p.startNewSubPath(x(0), yw - y[0]); for (int i = 1; i < n; ++i) p.lineTo(x(i), yw - y[(size_t) i]); p.lineTo(x0 + w, yw - y[n - 1]); p.lineTo(x0 + w, yw + y[n - 1]); for (int i = n; --i >= 0;) p.lineTo(x(i), yw + y[(size_t) i]); p.closeSubPath(); g.setColour(c.withAlpha(.24f)); g.fillPath(p); g.setColour(c.withAlpha(.75f)); g.strokePath(p, juce::PathStrokeType(1));
	}
	void spectra(G& g)
	{
		const int rows = v.frames; constexpr int n = cexgran::Engine::kBands; const auto small = bahn(11); float peak = 1e-6f; for (int k = 0; k < rows; ++k) for (int i = 0; i < n; ++i) peak = juce::jmax(peak, proc.band(k, i)); top = juce::jmax(peak, top * .97f);
		for (int k = 0; k < rows; ++k) {
			const float y = fy + fh * (float) (k + 1) / rows, near = clip01(1 - std::abs((float) s.position * (rows - 1) - (float) k)); juce::Path l; for (int i = 0; i < n; ++i) { const float q = y - (fh / rows + 6) * clip01(1 + dbOf(proc.band(k, i) / top) / 60), x = x0 + w * (float) i / (n - 1); i ? l.lineTo(x, q) : l.startNewSubPath(x, q); }
			auto a = l; a.lineTo(x0 + w, y); a.lineTo(x0, y); a.closeSubPath(); g.setColour(glass); g.fillPath(a); g.setColour(phosphor.withAlpha(.06f + .3f * near)); g.fillPath(a); g.setColour(near > .02f ? cex::panel::marker.withAlpha(.3f + .7f * near) : phosphor.withAlpha(.4f)); g.strokePath(l, juce::PathStrokeType(1 + near)); text(g, juce::String(k + 1), x0 - 10, y - 4, small, near > .4f ? cex::panel::marker : dimGreen, -1);
		}
		for (const auto& [f, t] : { std::pair { 100, "100" }, { 1000, "1k" }, { 10000, "10k" } }) { const float x = x0 + w * std::log((float) f / 20) / std::log(1000.0f); g.setColour(fineGrid); g.fillRect(x, fy, 1.0f, fh); text(g, t, x, fy + fh + 14, small, dimGreen); } text(g, "Hz", x0, fy + fh + 14, small, dimGreen, 1);
		const auto m = node1(); dashed(g, x0, m.y, m.x - 9, m.y, cex::panel::marker.withAlpha(.5f)); node(g, m.x, m.y);
	}
};

// finestra dei grani, livelli, file e nota: un solo componente trasparente
struct GranularEditor::Traces : juce::Component
{
	GranularProcessor& proc; Settings s; juce::String file; bool lit = false;
	Traces(GranularProcessor& p) : proc(p), s(p.settings()) { setInterceptsMouseClicks(false, false); }
	void advance(const Settings& n, const juce::String& f, bool l) { s = n; file = f; lit = l; repaint(); }
	void paint(G& g) override       // l'origine e' in 478, 500 del pannello
	{
		const bool on = s.mode == cexgran::Granular; if (! on) g.beginTransparencyLayer(.4f); lcd(g, { 0, 0, 118, 40 }); const auto f = Shape::of(s.texture, s.ramps); const auto p = areaOf(6, 112, 36, 30, f, 80); g.setColour(phosphor.withAlpha(.2f)); g.fillPath(p); g.setColour(phosphor); g.strokePath(p, juce::PathStrokeType(1.6f));
		if (s.reverse > 0) { const auto c = cex::panel::marker; if (s.reverse < .995) dashed(g, 104, 30, 20, 30, c, 4, 3); else { g.setColour(c); g.drawLine(104, 30, 20, 30, 1.2f); } juce::Path a; a.addTriangle(12, 30, 19, 26, 19, 34); g.setColour(c); g.fillPath(a); } if (! on) g.endTransparencyLayer();
		g.setFont(bahn(11)); g.setColour(lit ? phosphor : faint); g.drawText(file, 284, 6, 64, 16, juce::Justification::centredRight, true);
		text(g, on ? "for tempo and Trig grains" : "only for Granular", 246, 170, bahn(11.5f), faint); for (int i = 0; i < 3; ++i) levelBar(g, 404, 3 + (float) i * 13, proc.peak(i), 8.6f, 31);
	}
};

// ---------------------------------------------------------------- manopole e tasti
struct GranularEditor::Dial : cex::panel::Dial
{
	juce::String under, label, value; bool on = true;
	Dial(GranularProcessor& p, const char* i, float radius, float win, float px) : cex::panel::Dial(*p.apvts.getParameter(i), i, radius) { window = win; namePx = px; }
	juce::String name() const override { return label.isEmpty() ? cex::panel::Dial::name() : label; }
	juce::String shown() const override { return value.isEmpty() ? cex::panel::Dial::shown() : value; }
	juce::String role() const override { return under; }
	bool active() const override { return on; }
	void refresh(const Settings& s, const View& v, double base)
	{
		using namespace cexgran; bool a = true; juce::String t, l, x; const bool frozen = v.state == Frozen, gran = s.mode == Granular; const Place p(s, v, base); const Shape f = Shape::of(s.texture, s.ramps); const double rate = Engine::freeRate(s.density, s.size, base, v.lofi);
		if (id == "position") { a = posActs(s, v); t = s.mode == Looping ? frozen ? "loop start" : "time" : s.mode == Spectral ? "stored frame" : "how far back"; if (s.mode == Looping && ! frozen) l = "Delay"; x = s.mode == Spectral ? juce::String(1 + s.position * (v.frames - 1), 1) + " of " + juce::String(v.frames) : secs(p.near); }
		else if (id == "size") { a = sizeActs(s, v); t = gran ? "grain length" : s.mode == Stretch ? "window size" : s.mode == Looping ? frozen ? "loop length" : "pitch window" : "spectral warp"; if (gran) x = secs(p.len / std::pow(2, s.pitch / 12)); else if (s.mode == Stretch || (s.mode == Looping && frozen)) x = secs(p.len); }
		else if (id == "pitch") t = gran ? "grain pitch" : "pitch"; else if (id == "density") { t = gran ? rate < .05 ? "no free grains" : s.density < .5 ? "regular" : "random" : s.mode == Spectral ? "refresh, blur" : "diffusion"; if (gran) x = rate < .05 ? "Trig only" : (rate < 10 ? juce::String(rate, 1) : juce::String(juce::roundToInt(rate))) + " /s"; }
		else if (id == "texture") { t = gran ? f.name() + (s.texture > .75 ? " + diffus." : "") : s.mode == Spectral ? "quantize" : "filter"; if (! gran && s.mode != Spectral) x = s.texture < .48 ? "low-pass" : s.texture > .52 ? "high-pass" : "open"; }
		else if (id == "reverse" || id == "rndpos" || id == "rndpitch") a = gran; else if (id == "scale") a = gran && s.rndPitch >= .5; else if (id == "feedback") a = ! s.freeze;
		if (a != on || t != under || l != label || x != value) { on = a; under = t; label = l; value = x; repaint(); }
	}
};
struct GranularEditor::Key : cex::panel::Key
{
	bool on = true;
	Key(GranularProcessor& p, const char* i, float v, bool tog, const juce::String& t) : cex::panel::Key(*p.apvts.getParameter(i), i, v, tog, t) {}
	bool active() const override { return on; }
	void refresh(const Settings& s) { const bool a = id == "sync" ? s.mode != cexgran::Spectral : id == "window" ? s.mode == cexgran::Granular : true; if (a != on) { on = a; repaint(); } }
};
// Trig: vale finche' si tiene premuto, e lampeggia a ogni grano a tempo
struct GranularEditor::Trig : cex::ParamControl
{
	unsigned seen = 0; float glow = 0; bool on = true;
	Trig(GranularProcessor& p) : ParamControl(*p.apvts.getParameter("trig")), seen(p.triggers()) { setTitle("Trig"); setTooltip("Plays one grain now. In Looping, two presses set the time."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (hostMenu(e)) return; held = true; attach.beginGesture(); setNorm(1); }
	void mouseUp(const juce::MouseEvent&) override { if (held) { held = false; setNorm(0); attach.endGesture(); } }
	void advance(unsigned n, bool act) { const float was = glow; glow = n != seen ? 1.0f : glow * .7f; seen = n; if ((glow > .3f) != (was > .3f) || act != on) { on = act; repaint(); } }
	void paint(G& g) override { if (! on) g.beginTransparencyLayer(.4f); drawKey(g, getLocalBounds().toFloat(), "Trig", held || glow > .3f); if (! on) g.endTransparencyLayer(); }
	bool held = false;
};
struct GranularEditor::Action : juce::Component, juce::SettableTooltipClient
{
	std::function<void()> go; juce::String lab; bool on = true;
	Action(const juce::String& s, const juce::String& tip) : lab(s) { setTitle(s); setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void allow(bool a) { if (a != on) { on = a; repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (on && ! e.mods.isPopupMenu()) go(); }
	void paint(G& g) override { if (! on) g.beginTransparencyLayer(.4f); drawKey(g, getLocalBounds().toFloat(), lab, false); if (! on) g.endTransparencyLayer(); }
};

// ---------------------------------------------------------------- montaggio
GranularEditor::GranularEditor(GranularProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p); put(*screen, 48, 66, 1104, 348); traces = std::make_unique<Traces>(p); put(*traces, 478, 500, 680, 184);
	snaps = std::make_unique<cex::panel::Snaps>(p.snapshots, 37.6f, 34.0f); put(*snaps, 854, 466, 300, 28);
	auto dial = [this](const char* id, int x, float r, float win, float px) { auto* d = dials.add(new Dial(proc, id, r, win, px)); content.addAndMakeVisible(d); d->place(x, 592); };
	int i = 0; for (const char* s : { "position", "size", "pitch", "density", "texture" }) dial(s, 80 + 84 * i++, 23, 76, 11); dial("reverse", 537, 21, 62, 11);
	i = 0; for (const char* s : { "rndpos", "rndpitch", "scale" }) dial(s, 653 + 71 * i++, 18, 60, 10.5f); i = 0; for (const char* s : { "input", "feedback", "spread", "reverb", "drywet", "level" }) dial(s, 874 + 52 * i++, 14, 48, 9.5f);
	auto key = [&](const char* id, const char* s, int x, int y, int w, float v, bool tog = false) { put(*keys.add(new Key(proc, id, v, tog, s)), x, y, w, 28); };
	for (i = 0; i < 4; ++i) key("mode", kModes[i], 46 + 102 * i, 466, 98, (float) i); for (i = 0; i < 5; ++i) key("sync", kSync[i], 120 + 65 * i, 500, 62, (float) i);
	key("window", "Round", 478, 466, 57, 0); key("window", "Ramps", 539, 466, 57, 1); key("freeze", "Freeze", 622, 466, 65, 1, true); key("peak", "Peak", 691, 466, 65, 1, true); key("lofi", "Lo-fi", 760, 466, 65, 1, true);
	trig = std::make_unique<Trig>(p); put(*trig, 46, 500, 66, 28);
	loadKey = std::make_unique<Action>("Load", "Fills the memory with a sound and freezes it. You can also drop a file on the window."); put(*loadKey, 622, 500, 65, 28); saveKey = std::make_unique<Action>("Save", "Writes the frozen memory to a WAV file"); put(*saveKey, 691, 500, 65, 28);
	loadKey->go = [this] { chooser = std::make_unique<juce::FileChooser>("Sound for the memory", juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) { if (const auto f = c.getResult(); f.existsAsFile()) say(proc.loadSound(f)); }); };
	saveKey->go = [this] { chooser = std::make_unique<juce::FileChooser>("Save the frozen memory", juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Granular buffer.wav"), "*.wav"); chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this](const juce::FileChooser& c) { if (const auto f = c.getResult(); f != juce::File()) { const auto e = proc.saveSound(f); say(e.isEmpty() ? "Saved" : e); } }); };
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
GranularEditor::~GranularEditor() { stopTimer(); }
void GranularEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void GranularEditor::say(const juce::String& s) { message = s; messageUntil = juce::Time::getMillisecondCounter() + 4000; }
bool GranularEditor::isInterestedInFileDrag(const juce::StringArray& f) { return f.size() == 1 && juce::File(f[0]).hasFileExtension("wav;aif;aiff;flac"); }
void GranularEditor::filesDropped(const juce::StringArray& f, int, int) { dropping = false; repaint(); say(proc.loadSound(juce::File(f[0]))); }
void GranularEditor::paintOverChildren(juce::Graphics& g)
{
	if (! dropping) return; const float k = (float) getWidth() / (float) W; g.addTransform(juce::AffineTransform::scale(k)); g.setColour(glass.withAlpha(.8f)); g.fillRect(0, 0, W, H); g.setColour(phosphor); g.drawRoundedRectangle(24, 24, W - 48, H - 48, 12, 3); text(g, "DROP A SOUND", W / 2, H / 2 - 18, bahn(22, true, 2), phosphor); text(g, "its first four seconds fill the memory, frozen", W / 2, H / 2 + 16, bahn(16), phosphor);
}
void GranularEditor::timerCallback()
{
	const auto s = proc.settings(); auto v = proc.getView(); screen->advance(); for (auto* d : dials) d->refresh(s, v, proc.baseRate()); for (auto* k : keys) k->refresh(s);
	trig->advance(proc.triggers(), s.mode != cexgran::Spectral); loadKey->allow(s.keepsSound()); saveKey->allow(s.keepsSound() && v.state == cexgran::Frozen);
	const bool told = message.isNotEmpty() && juce::Time::getMillisecondCounter() < messageUntil; const auto name = proc.soundName(); traces->advance(s, told ? message : name.isEmpty() ? "no file" : name, told || name.isNotEmpty()); snaps->repaint();
}
