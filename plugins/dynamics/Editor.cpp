#include "Editor.h"
using namespace cex::panel;

namespace {
enum { Env, Vactrol, Follow, Comp, Filter, Lorenz }; enum { Single, Linked, LR, Series };
juce::String hz(float f) { const float v = 20 * std::pow(2.0f, 10 * f); return v >= 1000 ? juce::String(v / 1000, 1) + " kHz" : juce::String(juce::roundToInt(v)) + " Hz"; }
juce::String gdb(float g) { return g < .002f ? juce::String("-inf") : juce::String(20 * std::log10(g), 1) + " dB"; }
juce::String secs(double s) { return s < 1 ? juce::String(juce::roundToInt(s * 1000)) + " ms" : juce::String(s, 1) + " s"; }
}

// ---------------------------------------------------------------- che cosa fa ogni comando nella funzione scelta (formule del motore)
struct DynamicsEditor::Info
{
	DynamicsProcessor& p; int fn, fn2, mode, src; bool half;
	Info(DynamicsProcessor& q) : p(q), fn(q.value("function")), fn2(q.value("function2")), mode(q.value("mode")), src(q.value("source")), half(fn == Vactrol && q.value("character") == 1) {}
	bool two() const { return mode >= LR; }
	bool linked() const { return mode == Linked && ! half && fn <= Comp; }       // i due comandi del canale 2 completano il canale 1
	static juce::String threshold(float v) { return juce::String(-30.1f + 30.1f * v, 1) + " dB"; }
	static juce::String ratio(float v) { return v < .5f ? juce::String(1 + 24 * (1 - 2 * v) * (1 - 2 * v), 1) + " : 1" : "+" + juce::String((v - .5f) * 40.1f, 1) + " dB"; }
	static juce::String percent(float v) { return juce::String(juce::roundToInt(v * 100)) + "%"; }
	static juce::String one(int f, bool second, float v)
	{
		if (f == Comp) return second ? ratio(v) : threshold(v);
		if (f == Filter) return second ? (v > .505f ? "+" : "") + juce::String(juce::roundToInt((v - .5f) * 200)) + "%" : hz(v);
		return percent(v);
	}
	static juce::String role(int f, bool second)
	{
		static const char* t[6][2] { { "attack / decay", "filter follow" }, { "response", "filter follow" }, { "speed", "brightness" }, { "threshold", "ratio / makeup" }, { "cutoff", "amount" }, { "speed", "filter / volume" } };
		return t[f][second ? 1 : 0];
	}
	float knob(const char* id) const { return p.apvts.getRawParameterValue(id)->load(); }
	const char* thresholdKnob() const { return linked() ? "mod" : "shape"; }
	bool active(const juce::String& id) const
	{
		if (id == "ratio") return src == 2;
		if (id == "attack") return half;
		if (id == "sense") return src == 3 || (src == 0 && (fn != Comp || (two() && fn2 != Comp)));    // Comp con Input misura l'audio cosi' com'e'
		if (id == "shape2") return two() || linked();
		if (id == "mod2") return two() || (linked() && fn == Comp);
		if (id == "function2" || id == "alt2") return two();
		if (id == "character") return fn == Vactrol;
		return true;
	}
	juce::String roleOf(const juce::String& id) const
	{
		if (id == "attack") return half ? "rise time" : ""; if (id == "half") return "level halves in";
		if (id == "shape") return linked() ? "attack" : role(fn, false);
		if (id == "mod") return linked() && fn == Comp ? "threshold" : half ? "filter follow" : role(fn, true);
		if (id == "shape2") return linked() ? (fn == Comp ? "release of Ch 1" : "decay of Ch 1") : role(fn2, false);
		if (id == "mod2") return linked() ? "ratio / makeup" : role(fn2, true);
		return {};
	}
	juce::String text(const juce::String& id, float v, const juce::RangedAudioParameter& q) const
	{
		if (id == "shape") return linked() ? percent(v) : one(fn, false, v);
		if (id == "mod") return linked() && fn == Comp ? threshold(v) : one(fn, true, v);
		if (id == "shape2") return mode == Linked ? percent(v) : one(fn2, false, v);
		if (id == "mod2") return linked() && fn == Comp ? ratio(v) : one(fn2, true, v);
		return q.getText(q.getValue(), 32);
	}
	juce::String hint() const
	{
		if (mode == Linked) return linked() ? "refines channel 1" : "nothing to add";
		return mode == Single ? "off" : mode == LR ? "one per side" : "1 into 2";
	}
};

// ---------------------------------------------------------------- pannello fisso (tenuto in memoria come immagine)
struct DynamicsEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "DYNAMICS", "gate, compressor and filter, two channels"); bezel(g, 372);
		frame(g, 696, 66, 468, 360, "CHANNEL 1"); frame(g, 36, 456, 284, 232, "EXCITE"); frame(g, 338, 456, 440, 232, "CHANNEL 2"); frame(g, 796, 456, 368, 232, "OUTPUT");
		text(g, "CHARACTER", 1092, 304, bahn(12, true, 1), ivory); text(g, "SNAPSHOTS", 1056, 488, bahn(11, true, 1), faint, 1);
		text(g, "IN", 812, 518, bahn(11), ivory, 1); text(g, "OUT", 812, 531, bahn(11), ivory, 1); text(g, "GR", 812, 544, bahn(11), ivory, 1);
	}
};

// ---------------------------------------------------------------- lo schermo: quattro secondi di livello, guadagno e filtro
struct DynamicsEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	static constexpr float x0 = 42, w = 560, ya = 16, ha = 200, yb = 236, hb = 92;
	DynamicsProcessor& proc; std::array<DynamicsProcessor::Channel, 2> ch;
	struct Line { const char* id; bool second; }; std::unique_ptr<juce::ParameterAttachment> drag;
	Screen(DynamicsProcessor& p) : proc(p) { setTitle("History"); setTooltip("Comp: drag the threshold line"); setOpaque(true); }
	static float yOf(float db) { return ya + ha * clip01((12 - db) / 60); }
	static float yHz(float f) { return yb + hb * (1 - clip01(f)); }
	// le soglie dei compressori in uso
	std::vector<Line> lines() const { const Info in(proc); std::vector<Line> v; if (in.fn == Comp) v.push_back({ in.thresholdKnob(), false }); if (in.two() && in.fn2 == Comp) v.push_back({ "shape2", true }); return v; }
	float level(const char* id) const { return -30.1f + 30.1f * proc.apvts.getRawParameterValue(id)->load(); }
	const char* under(float y) const { const char* id = nullptr; float bd = 9; for (const auto& l : lines()) if (const float d = std::abs(y - yOf(level(l.id))); d < bd) { bd = d; id = l.id; } return id; }
	void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(under(e.position.y) != nullptr ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; if (const char* id = under(e.position.y)) { drag = std::make_unique<juce::ParameterAttachment>(*proc.apvts.getParameter(id), [](float) {}); drag->beginGesture(); } }
	void mouseDrag(const juce::MouseEvent& e) override { if (drag != nullptr) drag->setValueAsPartOfGesture(clip01((12 - (e.position.y - ya) / ha * 60 + 30.1f) / 30.1f)); }
	void mouseUp(const juce::MouseEvent&) override { if (drag != nullptr) { drag->endGesture(); drag.reset(); } }
	void advance() { for (size_t c = 0; c < 2; ++c) { const auto n = proc.channel((int) c); auto& q = ch[c]; const float g = q.gain + (n.gain - q.gain) * .7f, f = q.freq + (n.freq - q.freq) * .7f; q = n; q.gain = g; q.freq = f; } repaint(); }
	void paint(G& g) override
	{
		const Info in(proc); const bool two = in.two(); constexpr int n = DynamicsProcessor::numBins; g.fillAll(glass);
		for (int i = 0; i <= 16; ++i) { const float x = x0 + (float) i / 16 * w; g.setColour(i % 4 ? fineGrid : strongGrid); g.fillRect(x, ya, 1.0f, ha); g.fillRect(x, yb, 1.0f, hb); if (i % 4 == 0) text(g, i == 16 ? juce::String("now") : juce::String(i / 4 - 4) + " s", x, yb + hb + 11, bahn(11), dimGreen, i == 0 ? 1 : i == 16 ? -1 : 0); }
		for (int d = 12; d > -49; d -= 12) { g.setColour(d ? fineGrid : strongGrid); g.fillRect(x0, yOf((float) d), w, 1.0f); text(g, (d > 0 ? "+" : "") + juce::String(d), x0 - 7, yOf((float) d), bahn(11), dimGreen, -1); }
		for (const auto& [f, s] : { std::pair { 20.0f, "20" }, { 100.0f, "100" }, { 1000.0f, "1k" }, { 10000.0f, "10k" } }) { const float y = yHz(std::log2(f / 20) / 10); g.setColour(fineGrid); g.fillRect(x0, y, w, 1.0f); text(g, s, x0 - 7, y, bahn(11), dimGreen, -1); }
		{
			const juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(x0, ya, w + 1, yb + hb - ya + 1).toNearestInt());
			std::array<std::array<DynamicsProcessor::Bin, n>, 2> h; for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) h[(size_t) c][(size_t) i] = proc.history(c, i);
			auto px = [](int i) { return x0 + w - (float) i * w / (n - 1); };
			auto area = [&](auto value, float fill, float line) {
				juce::Path p; for (int i = 0; i < n; ++i) { const float y = yOf(dbOf(value((size_t) i))); i ? p.lineTo(px(i), y) : p.startNewSubPath(px(0), y); }
				auto q = p; q.lineTo(x0, ya + ha); q.lineTo(x0 + w, ya + ha); q.closeSubPath(); g.setColour(phosphor.withAlpha(fill)); g.fillPath(q); g.setColour(phosphor.withAlpha(line)); g.strokePath(p, juce::PathStrokeType(1.1f));
			};
			area([&](size_t i) { return h[0][i].input; }, .05f, .34f);
			area([&](size_t i) { return in.mode == Series ? h[1][i].level : in.mode == LR ? juce::jmax(h[0][i].level, h[1][i].level) : h[0][i].level; }, .2f, .75f);
			for (int c = two ? 1 : 0; c >= 0; --c) for (const bool filter : { false, true }) {
				juce::Path p; for (int i = 0; i < n; ++i) { const auto& b = h[(size_t) c][(size_t) i]; const float y = filter ? yHz(b.freq) : yOf(dbOf(b.gain)); i ? p.lineTo(px(i), y) : p.startNewSubPath(px(0), y); }
				glowLine(g, p, c ? colR : colL, 1.8f);
			}
		}
		for (const auto& l : lines()) {
			const float y = yOf(level(l.id)); const C c = l.second ? colR : colL; dashed(g, x0, y, x0 + w, y, c.withAlpha(.9f), 3, 4);
			const juce::Rectangle<float> r(l.second ? x0 + w - 142 : x0 + 6, y - 9, 136, 18); g.setColour(rgb(0x0b1d14)); g.fillRoundedRectangle(r, 3); text(g, (l.second ? "THRESHOLD 2  " : "THRESHOLD  ") + Info::threshold((level(l.id) + 30.1f) / 30.1f), r.getCentreX(), y, bahn(11.5f, true), c);
		}
		text(g, "GAIN dB", x0 + 8, ya + 10, bahn(11, true, 1), dimGreen, 1); text(g, "FILTER Hz", x0 + 8, yb + hb - 9, bahn(11, true, 1), dimGreen, 1);
		for (int c = 0; c < (two ? 2 : 1); ++c) text(g, juce::String(c + 1) + "   " + gdb(ch[(size_t) c].gain) + "   " + hz(ch[(size_t) c].freq), x0 + w - 10, ya + 10 + 17 * (float) c, bahn(13, true), c ? colR : colL, -1);
	}
};

// ---------------------------------------------------------------- che cosa fa la funzione scelta: inviluppo, compressione, filtro o orbita
struct DynamicsEditor::Response : juce::Component
{
	DynamicsProcessor& proc; int c; const Screen& scr;
	Response(DynamicsProcessor& p, int channel, const Screen& s) : proc(p), c(channel), scr(s) { setInterceptsMouseClicks(false, false); setTitle(c ? "Response 2" : "Response"); }
	static double segment(double code) { const double a = std::pow(.0005, .25), b = std::pow(12.0, .25); return std::pow(a + (b - a) * std::floor(code / 256) / 256, 4); }
	static double tau(double idx) { return .001 * std::pow(10.0, idx / 128); }
	// salita e discesa in secondi, con le tabelle del motore. Env: durate; Vactrol e Follow: costanti di tempo
	static std::pair<double, double> times(const Info& in, int fn, double shape, bool linked)
	{
		const double p = std::floor(shape * 65535), g2 = std::floor((double) in.knob("shape2") * 65535);
		if (fn == Env) {
			if (linked) return { segment(p), segment(g2) };
			if (p < 32768) return { segment(0), segment(13 * std::floor(p / 8) + 12288) };
			const double d = segment(65535 - std::floor((p - 32768) / 2) * 3); return p < 49152 ? std::pair { segment((p - 32768) * 2), d } : std::pair { segment(32768 - std::floor((p - 49152) / 4) * 5), d };
		}
		if (fn == Vactrol) {
			if (linked) return { tau(128 + p / 256), tau(128 + g2 * 355 / 65536) };
			if (p < 32768) return { tau(128), tau(227 + p * 196 / 32768) };
			if (p < 49512) return { tau(128 + (p - 32768) * 227 / 32768), tau(423 - 89 * (p - 32768) / 32768) };
			return { tau(355 - (p - 49512) / 128), tau(384 - 128 * (p - 49512) / 32768) };
		}
		if (linked) return { tau(p / 256), tau(128 + g2 / 256) };
		return p < 32768 ? std::pair { tau(p * 39 / 32768), tau(128 + p * 128 / 32768) } : std::pair { tau(39 + (p - 32768) * 128 / 32768), tau(256 + (p - 32768) * 39 / 32768) };
	}
	// uscita del compressore per un livello in ingresso, in dB
	static double squeeze(double lev, double thr, double amount, bool soft)
	{
		double slope, makeup = 0;
		if (amount < .5) slope = 1 / (1 + 24 * (1 - 2 * amount) * (1 - 2 * amount));
		else { makeup = juce::jmin((amount - .5) * 40.1, -thr); const double knee = thr + makeup; slope = knee > -.376 ? 0 : knee / thr; }
		double att = juce::jmax(0.0, lev - thr) * (1 - slope); if (soft && att < 6.02) { const double q = att / 6.02; att = 6.02 * (q + (q * q * q - q) * (1 - q)); }
		return lev - att + makeup;
	}
	static const juce::Path& orbit()
	{
		static const juce::Path p = [] { juce::Path q; double x = 1, y = 1, z = 20; for (int i = 0; i < 4200; ++i) { const double r = .005, dx = 10 * (y - x), dy = x * (28 - z) - y, dz = x * y - 8.0 / 3 * z; x += r * dx; y += r * dy; z += r * dz; if (i < 400) continue; const float u = (float) (x / 44 + .5), v = (float) (1 - z / 50); i > 400 ? q.lineTo(u, v) : q.startNewSubPath(u, v); } return q; }();
		return p;
	}
	void paint(G& g) override
	{
		const Info in(proc); const bool act = c == 0 || in.two(); if (! act) g.beginTransparencyLayer(.35f);
		const int fn = c ? in.fn2 : in.fn; const bool half = c == 0 && in.half, lk = c == 0 && in.linked(), alt = proc.value(c ? "alt2" : "alt") == 1; const float shape = in.knob(c ? "shape2" : "shape"), mod = in.knob(c ? "mod2" : "mod"); const auto& ch = scr.ch[(size_t) c]; const C col = c ? colR : colL;
		const float s = (float) getWidth(), a = s - 12; juce::String caption; lcd(g, { 0, 0, s, s }); g.setColour(strongGrid); g.drawRect(6.0f, 6.0f, a, a, 1.0f);
		juce::Path p; bool first = true; juce::Point<float> dot(-9, -9); auto add = [&](float u, float v) { const juce::Point<float> q(6 + a * u, 6 + a * juce::jlimit(-.02f, 1.02f, 1 - v)); first ? p.startNewSubPath(q) : p.lineTo(q); first = false; };
		if (fn <= Follow) {
			double up, down; if (half) { up = in.knob("attack") * .001; down = in.knob("half") * .005; } else { const auto t = times(in, fn, shape, lk); up = fn == Env ? t.first : alt && fn == Vactrol ? 0 : 3 * t.first; down = fn == Env ? t.second : 4 * t.second; }
			const double total = up + down; constexpr int n = 160; float peakU = 0, lastV = 2; const float now = clip01(ch.gain);
			for (int i = 0; i <= n; ++i) {
				const double t = total * i / n; double v;
				if (t < up) { const double q = t / up; v = fn == Env ? q : half ? (1 - std::pow(10.0, -q)) / .9 : (1 - std::exp(-3 * q)) / (1 - std::exp(-3.0)); peakU = (float) i / n; }
				else { const double q = (t - up) / down; v = half ? std::pow(.5, 5 * q) : fn == Env ? (alt ? 1 - q : 1 - (1 - std::exp(-4 * q)) / (1 - std::exp(-4.0))) : std::exp(-4 * q); }
				if (i == 0 && up < total / n) { add(0, 0); peakU = 0; v = 1; }
				add((float) i / n, (float) v * .92f); if ((float) i / n >= peakU && t >= up && lastV > now && v <= now) dot = { 6 + a * (float) i / n, 6 + a * (1 - now * .92f) }; if (t >= up) lastV = (float) v;
			}
			if (dot.x < 0) dot = now > .5f ? juce::Point<float>(6 + a * peakU, 6 + a * .08f) : juce::Point<float>(6 + a, 6 + a);
			caption = "ENVELOPE  " + secs(total);
		} else if (fn == Comp) {
			const double thr = -30.1 + 30.1 * (lk ? mod : shape), am = lk ? in.knob("mod2") : mod; auto y = [&](double d) { return (float) ((squeeze(d, thr, am, alt) + 48) / 54); };
			for (int i = 0; i <= 108; ++i) add((float) i / 108, y(-48 + i * .5)); const float d = juce::jlimit(-48.0f, 6.0f, dbOf(proc.inputLevel())); dot = { 6 + a * (d + 48) / 54, 6 + a * clip01(1 - y(d)) };
			g.setColour(strongGrid); g.drawLine(6, 6 + a, 6 + a, 6, 1); caption = "TRANSFER";
		} else if (fn == Filter) {
			auto y = [&](float u) { const float w = std::pow(2.0f, (u - ch.freq) * 10), m = 1 / std::sqrt((1 - w * w) * (1 - w * w) + w * w / .5625f); return (dbOf(m) + 42) / 54; };
			for (int i = 0; i <= 100; ++i) add((float) i / 100, y((float) i / 100)); dot = { 6 + a * clip01(ch.freq), 6 + a * (1 - y(ch.freq)) }; caption = hz(ch.freq);
		} else { p = orbit(); p.applyTransform(juce::AffineTransform::scale(a, a).translated(6, 6)); dot = { 6 + a * clip01(ch.x / 44 + .5f), 6 + a * clip01(1 - ch.z / 50) }; caption = "ORBIT"; }
		{ const juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(4, 4, s - 8, s - 8).toNearestInt()); if (fn == Lorenz) { g.setColour(col.withAlpha(.35f)); g.strokePath(p, juce::PathStrokeType(.7f)); } else glowLine(g, p, col, 1.8f); }
		g.setColour(marker); circ(g, dot.x, dot.y, 4); text(g, caption, s / 2, s + 12, bahn(11, true, .6f), faint); if (! act) g.endTransparencyLayer();
	}
};
struct DynamicsEditor::Meters : juce::Component
{
	DynamicsProcessor& proc; float gr = 0; Meters(DynamicsProcessor& p) : proc(p) { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override
	{
		const Info in(proc); float n = in.fn == Comp ? proc.channel(0).reduction : 0; if (in.two() && in.fn2 == Comp) n = in.mode == Series ? n + proc.channel(1).reduction : juce::jmax(n, proc.channel(1).reduction); gr = juce::jmax(n, gr - .4f);
		levelBar(g, 0, 0, proc.inputLevel()); levelBar(g, 0, 13, proc.outputLevel()); for (int i = 0; i < 28; ++i) { g.setColour((float) i < gr / 24 * 28 && gr > .05f ? rgb(0xff7a2a) : offBar); g.fillRect((float) i * 7.2f, 26.0f, 5.4f, 9.0f); }
		text(g, juce::String(gr, 1) + " dB", 216, 30, bahn(11.5f), in.fn == Comp || (in.two() && in.fn2 == Comp) ? rgb(0xff9a5a) : faint.withAlpha(.5f), 1);
	}
};
// scritte che cambiano: a cosa servono i due comandi del canale 2, da dove arriva la sidechain
struct DynamicsEditor::Notes : juce::Component
{
	DynamicsProcessor& proc; bool sc = false; Notes(DynamicsProcessor& p) : proc(p) { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override
	{
		const Info in(proc); const bool side = in.src == 3; text(g, in.hint(), 700 - 238, 32, bahn(12), faint);
		text(g, side ? (sc ? "side input on" : "no side input") : "by hand", 33, 180, bahn(12), side && ! sc ? rgb(0xff9a5a) : faint);
		float y = 110; for (const char* id : { "shape2", "mod2" }) { const bool a = in.active(id); text(g, id[0] == 's' ? "SHAPE 2" : "MOD 2", 322, y, bahn(11, true, .8f), ivory.withAlpha(a ? 1.0f : .4f), 1); text(g, a ? in.roleOf(id) : juce::String("not used"), 322, y + 16, bahn(12), faint.withAlpha(a ? 1.0f : .5f), 1); y += 42; }
	}
};

// ---------------------------------------------------------------- manopole e tasti
struct DynamicsEditor::Dial : cex::panel::Dial
{
	DynamicsProcessor& proc;
	Dial(DynamicsProcessor& p, const char* i, float radius) : cex::panel::Dial(*p.apvts.getParameter(i), i, radius), proc(p) {}
	juce::String shown() const override { return Info(proc).text(id, norm(), param); }
	juce::String role() const override { return id == "shape2" || id == "mod2" ? juce::String() : Info(proc).roleOf(id); }
	bool active() const override { return Info(proc).active(id); }
	void scale()                                             // la scala incisa segue la funzione
	{
		marks.clear(); const Info in(proc); auto big = [this](float u, const juce::String& s) { marks.push_back({ u, s, 11, 2 }); };
		if (id == "half") { for (const float v : { 5.f, 10.f, 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f }) big(std::log(v / 5) / std::log(1000.0f), v < 1000 ? juce::String((int) v) : juce::String((int) (v / 1000)) + " s"); }
		else if (in.fn == Comp && ! in.linked()) for (int d = -30; d <= 0; ++d) { const float u = ((float) d + 30.1f) / 30.1f; if (d % 5 == 0) big(u, juce::String(d)); else marks.push_back({ u, {} }); }
		else if (in.fn == Filter) for (int d = 1; d < 5; ++d) for (int k = 1; k < 10; ++k) { const int f = k * juce::roundToInt(std::pow(10.0, d)); if (f < 20 || f > 20480) continue; const float u = std::log2((float) f / 20) / 10; if (k == 1 || k == 2 || k == 5) big(u, f < 1000 ? juce::String(f) : juce::String(f / 1000) + "k"); else marks.push_back({ u, {} }); }
		else for (int i = 0; i <= 20; ++i) { if (i % 5 == 0) big((float) i / 20, juce::String(i * 5)); else marks.push_back({ (float) i / 20, {} }); }
	}
};
struct DynamicsEditor::Key : cex::panel::Key
{
	DynamicsProcessor& proc;
	Key(DynamicsProcessor& p, const char* i, float v, bool tog, const juce::String& s) : cex::panel::Key(*p.apvts.getParameter(i), i, v, tog, s), proc(p) {}
	bool active() const override { return Info(proc).active(id); }
};
// Trig: tiene aperto finche' e' premuto; il parametro si puo' automatizzare
struct DynamicsEditor::TrigKey : cex::ParamControl
{
	DynamicsProcessor& proc; bool down = false;
	TrigKey(DynamicsProcessor& p) : ParamControl(*p.apvts.getParameter("trig")), proc(p) { setTitle("Trig"); setTooltip("Excites both channels while it is held, with every source"); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (hostMenu(e)) return; down = true; proc.trigOnce(); attach.beginGesture(); setNorm(1); }
	void mouseUp(const juce::MouseEvent&) override { if (down) { down = false; setNorm(0); attach.endGesture(); } }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat(), "Trig", norm() > .5f); }
};

// ---------------------------------------------------------------- montaggio
DynamicsEditor::DynamicsEditor(DynamicsProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p); put(*screen, 48, 68, 616, 344);
	notes = std::make_unique<Notes>(p); put(*notes, 238, 456, 540, 232); meters = std::make_unique<Meters>(p); put(*meters, 840, 514, 280, 36);
	response[0] = std::make_unique<Response>(p, 0, *screen); put(*response[0], 1036, 142, 112, 134); response[1] = std::make_unique<Response>(p, 1, *screen); put(*response[1], 664, 552, 98, 120);
	auto dial = [this](const char* id, int x, int y, float r) { auto* d = dials.add(new Dial(proc, id, r)); content.addAndMakeVisible(d); d->place(x, y); };
	dial("shape", 816, 262, 64); dial("half", 816, 262, 64); dial("mod", 976, 182, 26); dial("attack", 976, 318, 26); dial("sense", 92, 592, 26); dial("ratio", 180, 592, 26);
	dial("shape2", 402, 592, 24); dial("mod2", 502, 592, 24); dial("drywet", 888, 604, 24); dial("level", 1040, 604, 24);
	auto key = [&](const char* id, const juce::String& s, int x, int y, int w, int h, float v, bool tog = false) { auto* k = keys.add(new Key(proc, id, v, tog, s)); put(*k, x, y, w, h); return k; };
	int i = 0; for (const char* s : { "Env", "Vactrol", "Follow", "Comp", "Filter", "Lorenz" }) { key("function", s, 712 + i * 62, 86, 59, 30, (float) i); ++i; }
	key("alt", "Alt", 1090, 86, 58, 30, 1, true)->setTooltip("The second version of the function"); key("character", "Streams", 1040, 316, 104, 28, 0); key("character", "Half-life", 1040, 348, 104, 28, 1);
	i = 0; for (const char* s : { "Input", "Trig", "Sync", "Side" }) { key("source", s, 52 + i * 64, 474, 60, 28, (float) i); ++i; }
	i = 0; for (const char* s : { "Single", "Linked", "L/R", "Series" }) { key("mode", s, 354 + i * 68, 474, 65, 28, (float) i); ++i; }
	i = 0; for (const char* s : { "Env", "Vact", "Foll", "Comp", "Filt", "Lor" }) { key("function2", s, 354 + i * 58, 508, 55, 28, (float) i); ++i; }
	key("alt2", "Alt", 706, 508, 56, 28, 1, true)->setTooltip("The second version of channel 2's function");
	trig = std::make_unique<TrigKey>(p); put(*trig, 238, 560, 66, 54); snaps = std::make_unique<cex::panel::Snaps>(p.snapshots); put(*snaps, 812, 474, 238, 28);
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
DynamicsEditor::~DynamicsEditor() { stopTimer(); }
void DynamicsEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void DynamicsEditor::refresh()
{
	const Info in(proc);
	for (auto* d : dials) { if (d->big) { d->setVisible((d->id == "half") == in.half); d->scale(); } d->repaint(); }
	for (auto* k : keys) k->repaint();
	snaps->repaint(); notes->repaint();
}
void DynamicsEditor::timerCallback()
{
	screen->advance(); meters->repaint(); for (auto& r : response) r->repaint();
	const Info in(proc); notes->sc = proc.sidechainOn();
	const int sig = in.fn + 8 * in.fn2 + 64 * in.mode + 256 * in.src + 1024 * (in.half ? 1 : 0) + 2048 * (proc.snapshots.current() + 1) + 65536 * (notes->sc ? 1 : 0);
	if (sig != lastSig) { lastSig = sig; refresh(); }
}
