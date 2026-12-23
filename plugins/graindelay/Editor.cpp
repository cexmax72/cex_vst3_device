#include "Editor.h"
using namespace cex::draw;

namespace {
constexpr float kPi = juce::MathConstants<float>::pi, kA0 = 0.75f * kPi, kAR = 1.5f * kPi;
const C ink = rgb(0x2a2620), pale = rgb(0xbfe0d6);
juce::Point<float> polar(float x, float y, float r, float a) { return { x + std::cos(a) * r, y + std::sin(a) * r }; }

// il percorso del nastro fra i rulli; u = 0 il suono di adesso, 1 quattro secondi fa. Coordinate del pannello intero
struct Path {
	static constexpr int n = 14; static constexpr float g = 62, xa = 197, yt = 150, yb = 300, r = g / 2;
	std::vector<juce::Point<float>> a; std::vector<float> L;
	Path()
	{
		for (int i = 0; i < n; ++i) {
			const float x = xa + (float) i * g; const bool up = i % 2 == 0;
			for (int q = 0; q <= 20; ++q) { const float f = (float) q / 20.0f; a.push_back({ x, up ? yb + (yt - yb) * f : yt + (yb - yt) * f }); }
			if (i < n - 1) for (int q = 1; q < 12; ++q) { const float an = kPi - (float) q / 12.0f * kPi; a.push_back({ x + r + std::cos(an) * r, up ? yt - std::sin(an) * r : yb + std::sin(an) * r }); }
		}
		L.push_back(0); for (size_t i = 1; i < a.size(); ++i) L.push_back(L.back() + a[i].getDistanceFrom(a[i - 1]));
	}
	struct P { float x, y, nx, ny; juce::Point<float> xy() const { return { x, y }; } };
	P at(float u) const
	{
		const float d = juce::jlimit(0.0f, 1.0f, u) * L.back();
		const size_t i = (size_t) juce::jlimit<long long>(1, (long long) L.size() - 1, std::lower_bound(L.begin(), L.end(), d) - L.begin());
		const auto p = a[i - 1], q = a[i]; const float len = juce::jmax(1.0e-4f, L[i] - L[i - 1]), f = (d - L[i - 1]) / len, dx = (q.x - p.x) / len, dy = (q.y - p.y) / len;
		return { p.x + (q.x - p.x) * f, p.y + (q.y - p.y) * f, -dy, dx };
	}
};
const Path& tape() { static const Path p; return p; }
}

// ---------------------------------------------------------------- fondo fisso (tenuto in memoria come immagine)
struct GrainDelayEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	static void screw(G& g, float x, float y, float a)
	{
		g.setGradientFill(rad(x - 2, y - 3, 9, { { 0, rgb(0xffffff) }, { .5, rgb(0xb9b4a4) }, { 1, rgb(0x6e6a5e) } })); circ(g, x, y, 7);
		g.setColour(rgb(0x4a463c)); g.drawLine({ polar(x, y, -5, a), polar(x, y, 5, a) }, 2);
	}
	void paint(G& g) override
	{
		g.setGradientFill(lin(0, 0, 0, H, { { 0, rgb(0x1d8178) }, { .5, rgb(0x14665f) }, { 1, rgb(0x0c4641) } })); g.fillAll();
		g.setGradientFill(lin(0, 0, W, H, { { 0, rgb(0xffffff, .22f) }, { .28, rgb(0xffffff, 0) }, { .7, rgb(0, 0) }, { 1, rgb(0, .25f) } })); g.fillAll();
		text(g, "GrainDelay", 40, 38, serifItalic(32), rgb(0xfdf3d8), 1);
		text(g, juce::String::fromUTF8("CEX  \xc2\xb7  TAPE MACHINE"), 262, 43, narrow(13, 1.5f), pale, 1);
		text(g, "FEEDBACK", 842, 42, narrow(12, 1), pale, -1); text(g, "OUTPUT", 1028, 42, narrow(12, 1), pale, -1);
		const juce::Rectangle<float> bez(28, 72, 1144, 316);
		shadow(g, bez, 20, 14, 0, .8f);
		g.setGradientFill(lin(0, 72, 0, 388, { { 0, rgb(0xfbf7ea) }, { .5, rgb(0xa8a18d) }, { 1, rgb(0xe6dfca) } })); g.fillRoundedRectangle(bez, 20);
		const juce::Rectangle<float> pl(28, 404, 1144, 206);
		shadow(g, pl, 12, 12, 0, .7f);
		g.setGradientFill(lin(0, 404, 0, 610, { { 0, rgb(0xfbf5e3) }, { 1, rgb(0xdfd2b2) } })); g.fillRoundedRectangle(pl, 12);
		screw(g, 46, 422, .4f); screw(g, 1154, 422, 1.5f); screw(g, 46, 592, 2.6f); screw(g, 1154, 592, 3.7f);
		auto sec = [&g](const char* s, float x, float w) { g.setColour(rgb(0x14665f)); g.fillRoundedRectangle(x, 416, w, 18, 3); text(g, s, x + w / 2, 425, narrow(12, 2), rgb(0xfdf3d8)); };
		sec("READ HEAD", 72, 440); sec("SEED", 532, 250); sec("OUTPUT", 802, 328);
		text(g, "ONE GRAIN", 738, 559, narrow(12, .5f), ink);
		text(g, "MODE", 40, 699, narrow(12, 1.5f), pale, 1); text(g, "MEDIA", 200, 699, narrow(12, 1.5f), pale, 1); text(g, "TRANSPORT  (brake = freeze)", 576, 699, narrow(12, 1), pale, 1);
		text(g, "SPLICING", 802, 699, narrow(12, 1.5f), pale, 1); text(g, "SNAPSHOTS", 982, 699, narrow(12, 1.5f), pale, -1);
	}
};

// ---------------------------------------------------------------- la finestra di vetro con il nastro
struct GrainDelayEditor::Window : cex::ParamControl
{
	GrainDelayProcessor& proc; GrainDelayProcessor::View view; float run = 0; bool frozen = false; bool dragging = false;
	struct Glow { GrainDelayProcessor::View::Grain g; bool fed = false; }; std::vector<Glow> glow;   // scia: i grani corti durano meno di un fotogramma
	Window(GrainDelayProcessor& p) : ParamControl(*p.apvts.getParameter("time")), proc(p) { setTitle("Tape"); setTooltip("Drag the read head along the tape: Time"); }
	void advance(float dt) { frozen = proc.apvts.getRawParameterValue("freeze")->load() > .5f; if (! frozen) run += dt; view = proc.getView();
		for (auto& q : glow) { q.fed = false; q.g.level *= .86f; }
		for (int i = 0; i < view.num; ++i) {
			const auto& n = view.grain[(size_t) i]; Glow* best = nullptr; float bd = .02f;
			for (auto& q : glow) if (const float d = std::abs(q.g.age - n.age) + (q.g.speed * n.speed < 0 ? 1.0f : 0.0f); ! q.fed && d < bd) { bd = d; best = &q; }
			if (best == nullptr) { if (glow.size() >= 48) continue; glow.push_back({ n, true }); }
			else { const float l = juce::jmax(best->g.level, n.level); best->g = n; best->g.level = l; best->fed = true; }
		}
		std::erase_if(glow, [](const Glow& q) { return q.g.level < .03f; }); repaint(); }

	juce::Point<float> toPanel(juce::Point<float> p) const { return p + getPosition().toFloat(); }
	bool overHead(juce::Point<float> q) const { const auto h = tape().at(norm()); return juce::Rectangle<float>(h.x - 34, h.y - 28, 68, 74).contains(q); }
	void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(overHead(toPanel(e.position)) ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (hostMenu(e)) return;
		const auto q = toPanel(e.position); float d; const float u = nearest(q, d);
		if (overHead(q) || d < 24) { dragging = true; attach.beginGesture(); if (! overHead(q)) setNorm(u); }
	}
	void mouseDrag(const juce::MouseEvent& e) override { if (dragging) { float d; setNorm(nearest(toPanel(e.position), d)); } }
	void mouseUp(const juce::MouseEvent&) override { if (dragging) { dragging = false; attach.endGesture(); } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (overHead(toPanel(e.position))) attach.setValueAsCompleteGesture(param.convertFrom0to1(param.getDefaultValue())); }
	static float nearest(juce::Point<float> q, float& best)
	{
		float u = 0; best = 1.0e9f;
		for (int i = 0; i <= 600; ++i) { const float t = (float) i / 600.0f, d = tape().at(t).xy().getDistanceFrom(q); if (d < best) { best = d; u = t; } }
		return u;
	}

	void head(G& g, float u, C col, const juce::String& lab) const
	{
		const auto p = tape().at(u); constexpr float s = 20;
		{
			const juce::Graphics::ScopedSaveState ss(g);
			g.addTransform((std::abs(p.nx) > .7f ? juce::AffineTransform() : juce::AffineTransform::rotation(std::atan2(p.ny, p.nx))).translated(p.x, p.y));
			for (const float x : { -26.0f, 10.0f }) {
				shadow(g, { x, -s, 16, 2 * s }, 4, 6, 0, .7f);
				g.setGradientFill(lin(x, 0, x + 16, 0, { { 0, rgb(0xffffff) }, { .4, rgb(0xc4bca8) }, { 1, rgb(0x6a6354) } })); g.fillRoundedRectangle(x, -s, 16, 2 * s, 4);
				g.setColour(col); g.fillRect(x, -s + 5, 16.0f, 5.0f);
			}
			g.setColour(col); g.fillRect(-10.0f, -2.0f, 20.0f, 4.0f);
		}
		g.setColour(col); g.fillRoundedRectangle(p.x - 36, p.y + s + 5, 72, 18, 3); text(g, lab, p.x, p.y + s + 14, narrow(12), rgb(0xffffff));
	}

	void paint(G& g) override
	{
		const auto& T = tape(); g.setOrigin(-getX(), -getY());
		const juce::Rectangle<float> glass(38, 82, 1124, 296);
		juce::Path clip; clip.addRoundedRectangle(glass, 13); g.reduceClipRegion(clip);
		g.setGradientFill(rad(600, 230, 700, { { 0, frozen ? rgb(0x24465a) : rgb(0x4a2c16) }, { 1, frozen ? rgb(0x0c1a24) : rgb(0x150c07) } })); g.fillRect(glass);
		const float E = Path::xa + (Path::n - 1) * Path::g;
		juce::Path back; back.startNewSubPath(Path::xa, Path::yb); back.lineTo(Path::xa, Path::yb + 20); back.quadraticTo(Path::xa, 356, Path::xa + 36, 356); back.lineTo(E - 36, 356); back.quadraticTo(E, 356, E, Path::yb + 20); back.lineTo(E, Path::yb);
		g.setColour(rgb(0x1d0f09)); g.strokePath(back, juce::PathStrokeType(10)); g.setColour(rgb(0x5b311d)); g.strokePath(back, juce::PathStrokeType(7.5f));
		juce::Path fwd; fwd.startNewSubPath(T.a[0]); for (size_t i = 1; i < T.a.size(); ++i) fwd.lineTo(T.a[i]);
		const juce::PathStrokeType wide(17, juce::PathStrokeType::curved), band(14, juce::PathStrokeType::curved);
		g.setColour(rgb(0x1d0f09)); g.strokePath(fwd, wide); g.setColour(rgb(0x7a4528)); g.strokePath(fwd, band);

		// suono registrato: a gruppi della stessa tinta, un solo tracciato per gruppo
		constexpr int bars = 600, groups = 12;
		for (int k = 0; k < groups; ++k) {
			juce::Path w; const float um = ((float) k + .5f) / groups;
			for (int i = k * bars / groups; i < (k + 1) * bars / groups; ++i) {
				const float u = (float) i / bars, h = 1 + std::sqrt(juce::jlimit(0.0f, 1.0f, juce::jmax(proc.tapePeak(u), proc.tapePeak(u + .5f / bars)))) * 6; const auto p = T.at(u);
				w.startNewSubPath(p.x - p.nx * h, p.y - p.ny * h); w.lineTo(p.x + p.nx * h, p.y + p.ny * h);
			}
			g.setColour((frozen ? rgb(0xa0e1ff) : C::fromFloatRGBA(1, (205 - 55 * um) / 255, (120 - 40 * um) / 255, 1)).withAlpha(1 - um * .45f)); g.strokePath(w, juce::PathStrokeType(1.6f));
		}
		for (int i = 0; i < Path::n - 1; ++i) {
			const float x = Path::xa + Path::r + (float) i * Path::g, y = i % 2 ? Path::yb : Path::yt, s = i % 2 ? -1.0f : 1.0f;
			g.setGradientFill(lin(x - 22, y - 22, x + 22, y + 22, { { 0, rgb(0xffffff) }, { .4, rgb(0xb6ae9b) }, { 1, rgb(0x5f594c) } })); circ(g, x, y, 22); g.setColour(rgb(0x2d2822)); circ(g, x, y, 16);
			g.setColour(rgb(0xb6ae9b)); for (int j = 0; j < 3; ++j) { const auto q = polar(x, y, 9, s * run * 2.6f + (float) j * 2 * kPi / 3 + (float) i); circ(g, q.x, q.y, 4); }
			g.setColour(rgb(0xf0641e)); circ(g, x, y, 3);
		}
		// grani: luce sul nastro e scintille
		const juce::PathStrokeType::EndCapStyle rnd = juce::PathStrokeType::rounded;
		for (int i = 0; i < (int) glow.size(); ++i) {
			const auto& q = glow[(size_t) i].g; const float e = juce::jlimit(0.0f, 1.0f, q.level), l = juce::jlimit(.003f, .02f, q.length * .12f);
			const C c = frozen ? rgb(0x78c8ff) : q.pan < 0 ? rgb(0xffaa3c) : rgb(0xff6e32);
			juce::Path s; for (int k = 0; k <= 14; ++k) { const auto p = T.at(q.age - l + 2 * l * (float) k / 14.0f).xy(); k ? s.lineTo(p) : s.startNewSubPath(p); }
			for (const auto& [w, al, white] : { std::tuple { 24.0f, .16f, false }, { 14.0f, .45f, false }, { 5.0f, .95f, true } }) { g.setColour((white ? rgb(0xfff5d7) : c).withAlpha(al * e)); g.strokePath(s, juce::PathStrokeType(w, juce::PathStrokeType::curved, rnd)); }
			const auto p = T.at(q.age);
			g.setGradientFill(rad(p.x, p.y, 58, { { 0, c.withAlpha(.5f * e) }, { 1, c.withAlpha(0.0f) } })); circ(g, p.x, p.y, 58);
			const float up = 12.0f * std::log2(juce::jmax(.06f, std::abs(q.speed)));
			g.setColour(rgb(0xffdc96, e)); for (int j = 0; j < 5; ++j) { const auto z = polar(p.x, p.y, 16 + 30 * (1 - e) + 3 * (float) j, (float) (i * 7 + j) * 1.3f + run * .6f); circ(g, z.x, z.y - up * (1.2f - e), 1.7f); }
		}
		g.setGradientFill(lin(38, 82, 520, 378, { { 0, rgb(0xffffff, .16f) }, { .5, rgb(0xffffff, .03f) }, { .51, rgb(0xffffff, 0) }, { 1, rgb(0xffffff, 0) } })); g.fillRect(glass);
		head(g, .012f, rgb(0xd0281a), frozen ? "HOLD" : "REC");
		head(g, norm(), rgb(0x0f8a80), label(proc, "time", norm()));
		const C lt = rgb(0xf3d7a8); text(g, "NEW", 88, 300, narrow(13, 1.5f), lt); text(g, "0 s", 88, 318, narrow(13), lt); text(g, "OLD", 1106, 300, narrow(13, 1.5f), lt); text(g, "4 s", 1106, 318, narrow(13), lt);
	}

	// cosa vuol dire davvero ogni valore, nei due modi (formule del motore)
	static juce::String label(GrainDelayProcessor& p, const juce::String& id, float v)
	{
		auto on = [&p](const char* k) { return p.apvts.getRawParameterValue(k)->load() > .5f; };
		auto secs = [](float s) { return s < 1 ? juce::String(juce::roundToInt(s * 1000)) + " ms" : juce::String(s, 2) + " s"; };
		if (on("mode")) {
			if (id == "time") return on("freeze") ? "slice " + juce::String(juce::roundToInt(v * 100)) + "%" : juce::String::fromUTF8("\xc3\x97") + juce::String(1 + v * 15, 1);
			if (id == "size") return v < .47f ? "low-pass" : v > .53f ? "high-pass" : "open";
			if (id == "density" && ! on("sync")) return secs(juce::jmax(.0015f, 4 * std::pow(2.0f, -std::abs(v - .5f) * 18)));
		} else {
			if (id == "time") return juce::String(v * 4, 2) + " s";
			if (id == "size") { const bool rev = v < 1.0f / 3; const float cs = rev ? v * 3 * (2 - v * 3) : 1 - 1.5f * (v - 1.0f / 3); return (rev ? "rev " : "") + secs(4 * std::pow(2.0f, -9 * juce::jmin(1.0f, 1.025f * cs))); }
			if (id == "density") {
				if (v >= .48f && v <= .52f) return "by hand";
				const bool r = v > .52f; if (on("sync")) return r ? "random" : "steady";
				const float f = 130.81278f * std::pow(2.0f, -16 * (r ? 1 - v : v)) * (r ? .5f : 1.0f); return (r ? "~" : "") + (f >= 1 ? juce::String(f, f < 10 ? 1 : 0) + " /s" : juce::String(1 / f, 1) + " s");
			}
		}
		auto* q = p.apvts.getParameter(id); return q->getText(v, 32);
	}
};

// ---------------------------------------------------------------- strumenti a lancetta
struct GrainDelayEditor::Vu : juce::Component
{
	float v = 0; Vu() { setInterceptsMouseClicks(false, false); }
	void set(float peak) { const float n = juce::jlimit(0.0f, 1.05f, (juce::Decibels::gainToDecibels(peak, -60.0f) + 42.0f) / 45.0f), q = v + (n - v) * .3f; if (std::abs(q - v) > .001f) { v = q; repaint(); } }
	void paint(G& g) override
	{
		const float w = (float) getWidth(), h = (float) getHeight(), cx = w / 2, cy = h + 16, R = h * .92f;
		g.setColour(rgb(0x17140f)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 6);
		const juce::Rectangle<float> f(5, 5, w - 10, h - 10); g.setGradientFill(rad(w / 2, h, w * .8f, { { 0, rgb(0xfff3c4) }, { 1, rgb(0xe9bb5e) } })); g.fillRoundedRectangle(f, 3);
		const juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(f.toNearestInt());
		for (int i = 0; i <= 10; ++i) { const float a = -kPi / 2 + ((float) i / 10 - .5f) * 1.35f; g.setColour(i > 7 ? rgb(0xc0281a) : ink); g.drawLine({ polar(cx, cy, R, a), polar(cx, cy, R + 7, a) }, i > 7 ? 3.0f : 1.4f); }
		const float a = -kPi / 2 + (v - .5f) * 1.35f; g.setColour(rgb(0x17140f)); g.drawLine({ { cx, cy }, polar(cx, cy, R + 4, a) }, 2);
		juce::Path p; p.addQuadrilateral(5, 5, w * .6f, 5, w * .3f, h - 5, 5, h - 5); g.setColour(rgb(0xffffff, .16f)); g.fillPath(p);
	}
};

// ---------------------------------------------------------------- manopole
struct GrainDelayEditor::Knob : cex::KnobBase
{
	GrainDelayProcessor& proc; juce::String id; C cap;
	Knob(GrainDelayProcessor& p, const char* i, C c) : KnobBase(*p.apvts.getParameter(i)), proc(p), id(i), cap(c) { setTitle(param.getName(64)); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
	juce::String name() const
	{
		if (proc.apvts.getRawParameterValue("mode")->load() > .5f) { if (id == "time") return "Taps"; if (id == "size") return "Tone"; if (id == "shape") return "Env"; if (id == "density") return "Time"; }
		return param.getName(64);
	}
	bool inactive() const { return id == "gliss" && proc.apvts.getRawParameterValue("mode")->load() > .5f; }
	bool hitTest(int x, int y) override { return juce::Point<int>(x, y).getDistanceFrom({ getWidth() / 2, 44 }) < 36; }
	void paint(G& g) override
	{
		if (inactive()) g.setOpacity(.4f);
		const float x = (float) getWidth() / 2, y = 44, r = 30, a = kA0 + kAR * norm(), al = inactive() ? .35f : 1.0f;
		g.setColour(ink.withAlpha(al)); for (int i = 0; i <= 20; ++i) { const float q = kA0 + kAR * (float) i / 20, l = i % 5 ? 4.0f : 8.0f; g.drawLine({ polar(x, y, r + 5, q), polar(x, y, r + 5 + l, q) }, i % 5 ? 1.0f : 1.8f); }
		shadow(g, { x - r, y - r, 2 * r, 2 * r }, r, 6, 5, .6f * al);
		juce::Path p; for (int i = 0; i < 48; ++i) { const auto q = polar(x, y, r * (i % 2 ? 1.0f : .95f), (float) i * 2 * kPi / 48 + a); i ? p.lineTo(q) : p.startNewSubPath(q); } p.closeSubPath();
		g.setGradientFill(lin(x, y - r, x, y + r, { { 0, rgb(0x4b453b) }, { 1, rgb(0x120f0b) } })); g.fillPath(p);
		g.setGradientFill(lin(x - r, y - r, x + r, y + r, { { 0, rgb(0xffffff) }, { .25, cap }, { 1, rgb(0x1c0d06) } })); circ(g, x, y, r * .7f); g.setColour(inactive() ? cap.withSaturation(.15f) : cap); circ(g, x, y, r * .63f);
		juce::Path l; l.startNewSubPath(polar(x, y, r * .35f, a)); l.lineTo(polar(x, y, r * .93f, a)); g.setColour(rgb(0xfff8e6)); g.strokePath(l, juce::PathStrokeType(3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
		text(g, name().toUpperCase(), x, y + r + 17, narrow(13, .6f), ink.withAlpha(al)); text(g, Window::label(proc, id, norm()), x, y + r + 32, narrow(13), rgb(0xa03c17, al));
	}
};
struct GrainDelayEditor::MiniKnob : cex::KnobBase
{
	GrainDelayProcessor& proc; bool grainOnly;
	MiniKnob(GrainDelayProcessor& p, const juce::String& id) : KnobBase(*p.apvts.getParameter(id)), proc(p), grainOnly(id == "srnd" || id == "prnd") { setTitle(param.getName(64)); setTooltip(param.getName(64) + ": random amount for each grain"); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
	void paint(G& g) override
	{
		const float x = 12, y = 12, a = kA0 + kAR * norm(), al = grainOnly && proc.apvts.getRawParameterValue("mode")->load() > .5f ? .35f : 1.0f; const C te = rgb(0x0f5a55, al);
		g.setGradientFill(lin(x, y - 9, x, y + 9, { { 0, rgb(0xf5f1e4, al) }, { 1, rgb(0x8c8677, al) } })); circ(g, x, y, 9.5f);
		juce::Path p; p.addCentredArc(x, y, 10.5f, 10.5f, 0, kA0 + kPi / 2, a + kPi / 2, true); g.setColour(rgb(0xe2581a, al)); g.strokePath(p, juce::PathStrokeType(1.6f));
		g.setColour(te); g.drawLine({ { x, y }, polar(x, y, 8, a) }, 2); text(g, "RND", x + 13, y - 1, narrow(10.5f), te, 1);
	}
};

// ---------------------------------------------------------------- tasti, Seed, lampade
struct GrainDelayEditor::Key : cex::KeyBase
{
	juce::String lab; C col; int hold = 0;
	Key(juce::RangedAudioParameter& p, float v, bool tog, const juce::String& s, C c) : KeyBase(p, v, tog), lab(s), col(c) { setTitle(s); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void paint(G& g) override
	{
		const bool on = lit(); const float w = (float) getWidth() - 4, h = (float) getHeight() - 8, o = on ? 6.0f : 2.0f;
		g.setColour(rgb(0x100d09)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 4);
		g.setGradientFill(lin(0, o, 0, o + h, { { 0, on ? rgb(0xff9a4d) : rgb(0xfffdf3) }, { .15, on ? rgb(0xf0641e) : col }, { 1, on ? rgb(0xc04510) : rgb(0xcbbf9f) } })); g.fillRoundedRectangle(2, o, w, h, 3);
		text(g, lab.toUpperCase(), 2 + w / 2, o + h / 2, narrow(12.5f, .5f), on ? rgb(0xffffff) : ink);
	}
};
struct GrainDelayEditor::SeedButton : juce::Component, juce::SettableTooltipClient
{
	GrainDelayProcessor& proc; bool down = false;
	SeedButton(GrainDelayProcessor& p) : proc(p) { setTitle("Seed"); setTooltip("Plays one grain"); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent&) override { proc.seedOnce(); down = true; repaint(); }
	void mouseUp(const juce::MouseEvent&) override { down = false; repaint(); }
	void paint(G& g) override
	{
		const float x = 40, y = 38; shadow(g, { x - 32, y - 32, 64, 64 }, 32, 6, 3, .6f); g.setColour(rgb(0xc9c2ae)); circ(g, x, y, 32);
		const float r = down ? 25.0f : 27.0f; g.setGradientFill(rad(x - 8, y - 10, 36, { { 0, rgb(down ? 0xffd0b0 : 0xff9a7a) }, { .4, rgb(down ? 0xf04a2a : 0xd0281a) }, { 1, rgb(0x7c0f08) } })); circ(g, x, y, r);
		text(g, "SEED", x, y, narrow(13, 1), rgb(0xffffff));
	}
};
struct GrainDelayEditor::Lamps : juce::Component, juce::SettableTooltipClient
{
	cex::Snapshots& s; static constexpr float step = 21.5f;
	Lamps(cex::Snapshots& q) : s(q) { setTitle("Snapshots"); setTooltip("Click: recall, or store in an empty one. Shift+click: store. Alt+click: clear."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		const int i = juce::jlimit(0, 7, (int) (e.position.x / step));
		if (e.mods.isAltDown()) s.clear(i); else if (e.mods.isShiftDown() || ! s.isFull(i)) s.store(i); else s.recall(i);
		repaint();
	}
	void paint(G& g) override
	{
		for (int i = 0; i < 8; ++i) {
			const float x = 11 + (float) i * step, y = 11; const bool on = i == s.current(), full = s.isFull(i);
			if (on) { g.setGradientFill(rad(x, y, 12, { { 0, rgb(0xffb347, .8f) }, { 1, rgb(0xffb347, 0) } })); circ(g, x, y, 12); }
			g.setColour(rgb(0x0a2f2c)); circ(g, x, y, 7.5f); g.setColour(rgb(on ? 0xffb347 : full ? 0x8a5a24 : 0x23423e)); circ(g, x, y, 5.9f);
			text(g, juce::String(i + 1), x, y, narrow(9), rgb(on ? 0x2a1400 : 0xf3e4c4));
		}
	}
};

// ---------------------------------------------------------------- montaggio
void GrainDelayEditor::knob(const char* id, int x, juce::uint32 cap, const char* rnd)
{
	auto* k = knobs.add(new Knob(proc, id, rgb(cap))); k->setBounds(x - 45, 468, 90, 118); content.addAndMakeVisible(k);
	if (rnd != nullptr) { auto* m = minis.add(new MiniKnob(proc, rnd)); m->setBounds(x + 31, 450, 48, 24); content.addAndMakeVisible(m); }
}

GrainDelayEditor::GrainDelayEditor(GrainDelayProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	plate = std::make_unique<Plate>(); content.addAndMakeVisible(*plate); plate->setBounds(0, 0, W, H);
	window = std::make_unique<Window>(p); content.addAndMakeVisible(*window); window->setBounds(38, 82, 1124, 296);
	vuFb = std::make_unique<Vu>(); vuOut = std::make_unique<Vu>(); content.addAndMakeVisible(*vuFb); content.addAndMakeVisible(*vuOut); vuFb->setBounds(850, 16, 122, 50); vuOut->setBounds(1036, 16, 122, 50);
	constexpr juce::uint32 orange = 0xe2581a, teal = 0x17877d, cream = 0xe9b23c;
	knob("time", 116, teal, "trnd"); knob("size", 206, orange, "srnd"); knob("shape", 296, orange, "shrnd"); knob("pitch", 386, cream, "prnd"); knob("gliss", 472, cream);
	knob("density", 576, orange); knob("ratio", 658, teal);
	knob("feedback", 850, orange); knob("drywet", 932, teal); knob("reverb", 1014, cream); knob("level", 1096, teal);
	for (auto* m : minis) m->toFront(false);
	seed = std::make_unique<SeedButton>(p); content.addAndMakeVisible(*seed); seed->setBounds(698, 474, 80, 78);

	auto key = [this](const char* id, const juce::String& s, int x, int w, float v, bool tog, juce::uint32 col = 0xf4ecd6) { auto* k = keys.add(new Key(par(id), v, tog, s, rgb(col))); k->setBounds(x - 2, 634, w + 4, 46); content.addAndMakeVisible(k); return k; };
	key("mode", "Grain", 40, 66, 0, false); key("mode", "Delay", 110, 66, 1, false);
	int i = 0; for (const char* m : { "Dirty tape", "Clean tape", "Vintage", "Digital" }) { key("media", m, 200 + i * 88, 84, (float) i, false); ++i; }
	key("freeze", "Brake", 576, 72, 1, true)->setTooltip("Freeze: stops recording and holds the last four seconds"); key("latch", "Latch", 652, 62, 1, true)->setTooltip("Grains keep coming without Seed"); key("sync", "Sync", 718, 62, 1, true)->setTooltip("Follows the tempo of the host");
	int x = 802; const int bw[] { 70, 84, 56, 72, 60 }; const char* ids[] { "reverse", "normalize", "fade", "shuffle", "undo" }; const char* nm[] { "Reverse", "Normalize", "Fade", "Shuffle", "Undo" };
	for (int k = 0; k < 5; ++k) { key(ids[k], nm[k], x, bw[k], 1, false, 0xc8dfd6)->setTooltip(k < 4 ? "Edits the tape (turns the brake on)" : "Undoes the last splice, while the brake is on"); x += bw[k] + 5; }
	lamps = std::make_unique<Lamps>(p.snapshots); content.addAndMakeVisible(*lamps); lamps->setBounds(989, 688, 176, 22);

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
GrainDelayEditor::~GrainDelayEditor() { stopTimer(); }
void GrainDelayEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void GrainDelayEditor::timerCallback()
{
	window->advance(.025f); vuFb->set(window->view.feedback); vuOut->set(window->view.output);
	// le scritte delle manopole dipendono da questi tasti
	auto v = [this](const char* id) { return proc.apvts.getRawParameterValue(id)->load() > .5f ? 1.0f : 0.0f; };
	const float sig = v("mode") + 2 * v("sync") + 4 * v("freeze") + 8 * (float) proc.snapshots.current();
	if (sig != lastSig) { lastSig = sig; for (auto* k : knobs) k->repaint(); for (auto* k : minis) k->repaint(); lamps->repaint(); }
}
