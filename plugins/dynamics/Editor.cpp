#include "Editor.h"
using namespace cex::draw;

namespace {
constexpr float kPi = juce::MathConstants<float>::pi, kA0 = 0.75f * kPi, kAR = 1.5f * kPi;
const C gold = rgb(0xffd98a), paleGold = rgb(0xffe9bd), dimText = rgb(0x9b9284), label = rgb(0xb8ae9b);
juce::Point<float> polar(float x, float y, float r, float a) { return { x + std::cos(a) * r, y + std::sin(a) * r }; }
juce::ColourGradient brass(float x0, float y0, float x1, float y1) { return lin(x0, y0, x1, y1, { { 0, rgb(0xfff3c4) }, { .3, rgb(0xd9ac55) }, { .55, rgb(0x8f6424) }, { .8, rgb(0xe0b863) }, { 1, rgb(0x6d4a18) } }); }
C spec(float u, float a) { return C::fromHSL(275.0f * u / 360.0f, 1.0f, .52f + .1f * u, a); }
float clip01(float v) { return juce::jlimit(0.0f, 1.0f, v); }
juce::String hz(float f) { const float v = 20 * std::pow(2.0f, 10 * f); return v >= 1000 ? juce::String(v / 1000, 1) + " kHz" : juce::String(juce::roundToInt(v)) + " Hz"; }
juce::String gdb(float g) { return g < .002f ? juce::String("-inf") : juce::String(20 * std::log10(g), 1) + " dB"; }
void tag(G& g, const juce::String& s, float x) { g.setGradientFill(lin(0, 376, 0, 396, { { 0, rgb(0x4c473d) }, { 1, rgb(0x191713) } })); g.fillRoundedRectangle(x - 34, 376, 68, 20, 3); text(g, s, x, 386, bahn(11.5f, true), gold); }
constexpr float axis = 208, xLamp = 110, xI1 = 330, xI2 = 520, xPr = 700, R = 78, sx = 892, sw = 268, st = 96, sb = 322;
enum { Env, Vactrol, Follow, Comp, Filter, Lorenz }; enum { Single, Linked, LR, Series };

// il cappuccio tornito: riflessi a raggiera, calcolati una volta sola
const juce::Image& cap()
{
	static const juce::Image im = [] {
		constexpr int n = 200; juce::Image q(juce::Image::ARGB, n, n, true, juce::SoftwareImageType()); juce::Image::BitmapData d(q, juce::Image::BitmapData::writeOnly);
		for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
			const float dx = (float) x - 99.5f, dy = (float) y - 99.5f, r = std::hypot(dx, dy); if (r > 99.5f) continue;
			const float a = (std::atan2(dy, dx) + kPi) / (2 * kPi) * 8, f = std::abs(a - 2 * std::floor(a / 2 + .5f));
			d.setPixelColour(x, y, rgb(0xf6dd9b).interpolatedWith(rgb(0xa87a34), clip01(f)).interpolatedWith(rgb(0x5a3b10), .10f + .10f * std::sin(r * 1.9f)).withAlpha(clip01(99.5f - r)));
		}
		return q;
	}();
	return im;
}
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
	juce::String thresholdNow() const { return threshold(p.apvts.getRawParameterValue(linked() ? "mod" : "shape")->load()); }
	float thresholdNorm() const { return p.apvts.getRawParameterValue(linked() ? "mod" : "shape")->load(); }
	bool active(const juce::String& id) const
	{
		if (id == "ratio") return src == 2;
		if (id == "sense") return src == 3 || (src == 0 && (fn != Comp || (two() && fn2 != Comp)));    // Comp con Input misura l'audio cosi' com'e'
		if (id == "shape2") return two() || linked();
		if (id == "mod2") return two() || (linked() && fn == Comp);
		if (id == "function2" || id == "alt2") return two();
		if (id == "character") return fn == Vactrol;
		return true;
	}
	juce::String roleOf(const juce::String& id) const
	{
		if (id == "attack") return "rise time"; if (id == "half") return "level halves in";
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
		if (mode == Linked) return ! linked() ? "nothing to add in this function" : fn == Comp ? "two more controls for channel 1" : "Shape 2 = decay of channel 1";
		return mode == Single ? "channel 1 alone" : mode == LR ? "one channel per side" : "channel 1 into channel 2";
	}
};

// ---------------------------------------------------------------- fondo fisso (tenuto in memoria come immagine)
struct DynamicsEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		g.fillAll(rgb(0x0e0d0c)); g.setGradientFill(rad(520, 190, 760, { { 0, rgb(0x26221d) }, { .6, rgb(0x131110) }, { 1, rgb(0x090808) } })); g.fillRect(0, 0, W, 412);
		g.setGradientFill(brass(103, 0, 117, 0)); g.fillRect(103.0f, axis + 44, 14.0f, 142.0f);
		g.setGradientFill(brass(xPr - 7, 0, xPr + 7, 0)); g.fillRect(xPr - 7, axis + 56, 14.0f, 130.0f);
		g.setGradientFill(lin(0, 394, 0, 414, { { 0, rgb(0x6b665b) }, { .25, rgb(0xc8c1b0) }, { .5, rgb(0x4b463d) }, { 1, rgb(0x1a1814) } })); g.fillRect(0, 394, W, 20);
		g.setColour(rgb(0, .55f)); for (int i = 0; i < 120; ++i) g.fillRect(10 + i * 10, 394, 1, i % 5 ? 5 : 9);
		tag(g, "SOUND IN", xLamp); tag(g, "FILTER", xPr);
		g.setGradientFill(brass(0, st - 10, 0, sb + 10)); g.fillRoundedRectangle(sx - 8, st - 10, sw + 16, sb - st + 20, 4); g.setColour(rgb(0x050505)); g.fillRect(sx, st, sw, sb - st);
		text(g, "now", sx, 344, bahn(12), label, 1); text(g, "4 s ago", sx + sw, 344, bahn(12), label, -1);
		text(g, "Dynamics", 40, 40, bahn(32, true, .5f), paleGold, 1); text(g, juce::String::fromUTF8("CEX  \xc2\xb7  OPTICAL BENCH"), 202, 46, bahn(12.5f, false, 2.5f), rgb(0xa79f90), 1);

		g.setGradientFill(lin(0, 414, 0, H, { { 0, rgb(0x2a2722) }, { 1, rgb(0x141210) } })); g.fillRect(0, 414, W, H - 414);
		for (int i = 0; i < 90; ++i) { g.setColour(rgb(0xfff0d2, .012f + .012f * std::sin((float) i * 7.3f))); g.fillRect(0.0f, 416 + (float) i * 3.4f, (float) W, 1.0f); }
		auto panel = [&g](float x, float w, const char* s, float tw) {
			g.setColour(rgb(0, .28f)); g.fillRoundedRectangle(x, 428, w, 278, 8); g.setColour(rgb(0x5a503c)); g.drawRoundedRectangle(x, 428, w, 278, 8, 1);
			g.setGradientFill(brass(x + 14, 0, x + 14 + tw, 0)); g.fillRoundedRectangle(x + 14, 419, tw, 18, 2); text(g, s, x + 14 + tw / 2, 428, bahn(12, true, 1), rgb(0x241804));
		};
		panel(22, 622, "CHANNEL 1", 99); panel(656, 306, "CHANNEL 2", 99); panel(974, 204, "OUTPUT", 74);
		text(g, "LIGHT FROM", 38, 670, bahn(12, true, 1), label, 1); text(g, "SNAPSHOTS", 1076, 606, bahn(12, true, 1.5f), label);
	}
};

// ---------------------------------------------------------------- il banco: lampada, diaframmi, prisma, lastra
struct DynamicsEditor::Bench : juce::Component
{
	DynamicsProcessor& proc; std::array<DynamicsProcessor::Channel, 2> ch; float light = 0, run = 0; bool scOn = false;
	std::array<juce::Image, 2> film; std::array<std::array<float, 4>, 60> dust;
	Bench(DynamicsProcessor& p) : proc(p)
	{
		setInterceptsMouseClicks(false, false); setTitle("Optical bench");
		for (auto& f : film) f = juce::Image(juce::Image::ARGB, 120, 60, true, juce::SoftwareImageType());
		juce::Random q(5); for (auto& d : dust) for (auto& v : d) v = q.nextFloat();
	}
	void advance(float dt)
	{
		run += dt; const float k = std::pow(clip01(proc.inputLevel()), .6f); light += (k - light) * (k > light ? .8f : .35f); scOn = proc.sidechainOn();
		for (size_t c = 0; c < 2; ++c) { auto n = proc.channel((int) c); auto& q = ch[c]; q.gain += (n.gain - q.gain) * .7f; q.freq += (n.freq - q.freq) * .7f; q.reduction = n.reduction; }
		repaint();
	}
	static float opening(float gain) { return juce::jlimit(.02f, 1.0f, std::pow(juce::jmax(0.0f, gain), .6f)); }
	static void beam(G& g, float xa, float ha, float xb, float hb, float al, int side = 0)
	{
		juce::Path p; p.startNewSubPath(xa, side > 0 ? axis : axis - ha); p.lineTo(xb, side > 0 ? axis : axis - hb); p.lineTo(xb, side < 0 ? axis : axis + hb); p.lineTo(xa, side < 0 ? axis : axis + ha); p.closeSubPath();
		const float m = juce::jmax(ha, hb); g.setGradientFill(lin(0, axis - m, 0, axis + m, { { 0, rgb(0xffecbe, al * .45f) }, { .5, rgb(0xfff6de, al) }, { 1, rgb(0xffecbe, al * .45f) } })); g.fillPath(p);
	}
	static void iris(G& g, float x, float gain, float B, const char* lab, bool dim)
	{
		const float y = axis, op = dim ? 1.0f : opening(gain), r0 = R * .76f * op;
		if (dim) g.beginTransparencyLayer(.4f);
		g.setGradientFill(brass(x - 7, 0, x + 7, 0)); g.fillRect(x - 7, y + R - 4, 14.0f, 394 - y - R); tag(g, lab, x);
		g.setGradientFill(brass(x - R * .8f, y - R * .8f, x + R * .8f, y + R * .8f)); circ(g, x, y, R); g.setColour(rgb(0x0b0a09)); circ(g, x, y, R * .84f);
		{
			const juce::Graphics::ScopedSaveState ss(g); juce::Path c; c.addEllipse(x - R * .84f, y - R * .84f, R * 1.68f, R * 1.68f); g.reduceClipRegion(c);
			constexpr int n = 9; const float tw = 1.15f * (1 - op), step = 2 * kPi / n;
			for (int i = 0; i < n; ++i) {
				const float a = (float) i * step + tw, b = a + step; const auto p0 = polar(x, y, r0, a), p1 = polar(x, y, r0, b);
				juce::Path q; q.startNewSubPath(p0); q.lineTo(p1); q.lineTo(polar(x, y, R, b + .55f)); q.lineTo(polar(x, y, R * 1.1f, a + .05f)); q.closeSubPath();
				const auto e = polar(x, y, R, b); g.setGradientFill(lin(p0.x, p0.y, e.x, e.y, { { 0, rgb(0x6a665d) }, { .5, rgb(0x34312c) }, { 1, rgb(0x1a1815) } })); g.fillPath(q);
				g.setColour(rgb(0x0c0b0a)); g.strokePath(q, juce::PathStrokeType(1)); g.setColour(rgb(0xffe6b4, .22f)); g.strokePath(q, juce::PathStrokeType(.8f));
			}
		}
		if (! dim) {
			g.setGradientFill(rad(x, y, r0 + 1, { { 0, rgb(0xfffaeb, juce::jmin(1.0f, .2f + B * 1.2f)) }, { .7, rgb(0xffe2a5, .1f + B * .85f) }, { 1, rgb(0xffbe64, .05f + B * .6f) } })); circ(g, x, y, r0 * .97f);
			g.setGradientFill(rad(x, y, R * 1.7f, { { 0, rgb(0xffd78c, B * .3f * op) }, { .3, rgb(0xffd78c, B * .26f * op) }, { 1, rgb(0xffd78c, 0) } })); circ(g, x, y, R * 1.7f);
		}
		g.setColour(rgb(0x281804, .75f)); for (int i = 0; i < 40; ++i) { const float a = (float) i * 2 * kPi / 40; g.drawLine({ polar(x, y, R * .88f, a), polar(x, y, R * (i % 5 ? .93f : .97f), a) }, 1); }
		const float la = op * 4.2f - kPi * .95f; juce::Path lv; lv.addRoundedRectangle(-4, -4, 26, 8, 4); const auto e = polar(x, y, R, la); g.setColour(rgb(0xd9ac55)); g.fillPath(lv, juce::AffineTransform::rotation(la).translated(e.x, e.y));
		if (dim) g.endTransparencyLayer();
	}
	static void fan(G& g, float f, float h, float ya, float yb, float B)
	{
		constexpr int n = 46;
		for (int i = 0; i < n; ++i) {
			const float u = (float) i / n, a = clip01((f - u) * 9 + .5f) * juce::jlimit(.03f, 1.0f, h / 50) * B; if (a < .006f) continue;
			const float s0 = axis - 12 + 24 * u; juce::Path p; p.startNewSubPath(xPr + 22, s0); p.lineTo(sx - 8, ya + (yb - ya) * u); p.lineTo(sx - 8, ya + (yb - ya) * juce::jmin(1.0f, u + 1.4f / n)); p.lineTo(xPr + 22, s0 + 1.2f); p.closeSubPath();
			g.setColour(spec(u, a * .9f)); g.fillPath(p);
		}
	}
	// la lastra: una colonna ogni due caselle di storia, i gravi in alto
	void plate(G& g, int c, float ya, float yb)
	{
		auto& im = film[(size_t) c]; constexpr int cols = 120, rows = 30; std::array<float, cols> fr;
		{
			juce::Image::BitmapData d(im, juce::Image::BitmapData::writeOnly);
			for (int x = 0; x < cols; ++x) {
				const auto a = proc.history(c, x * 2), b = proc.history(c, x * 2 + 1); const float f = (a.freq + b.freq) / 2, l = std::pow(clip01(juce::jmax(a.level, b.level)), .6f); fr[(size_t) x] = f;
				for (int j = 0; j < rows; ++j) {
					const float u = (float) j / rows, z = std::sin((float) j * 2.7f), q = clip01((f - u) * 9 + .5f) * juce::jmin(1.0f, l * 1.35f) * (.7f + .3f * z * z) * (1 - (float) x / cols * .45f);
					const auto k = spec(u, 1).interpolatedWith(rgb(0x050505), 1 - q); d.setPixelColour(x, j * 2, k); d.setPixelColour(x, j * 2 + 1, k.darker(.25f));
				}
			}
		}
		const juce::Graphics::ScopedSaveState ss(g); g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality); g.setOpacity(1); g.drawImage(im, { sx, ya, sw, yb - ya });
		juce::Path p; for (int x = 0; x < cols; ++x) { const float px = sx + ((float) x + .5f) * sw / cols, py = ya + 1 + fr[(size_t) x] * (yb - ya - 2); x ? p.lineTo(px, py) : p.startNewSubPath(px, py); }
		g.setColour(rgb(0xffffff, .75f)); g.strokePath(p, juce::PathStrokeType(1.8f));
	}
	void paint(G& g) override
	{
		const Info in(proc); const bool two = in.two(), lr = in.mode == LR, ser = in.mode == Series; const auto &c1 = ch[0], &c2 = ch[1]; const float I = light, y = axis, B = juce::jlimit(0.0f, .9f, .12f + I * .85f);
		g.setGradientFill(rad(xLamp, y, 200, { { 0, rgb(0xffd68c, .18f + .75f * I) }, { .3, rgb(0xffaa46, .05f + .25f * I) }, { 1, rgb(0xffaa46, 0) } })); circ(g, xLamp, y, 200);
		g.setColour(C::fromFloatRGBA(1, (200 + 40 * I) / 255, (130 + 90 * I) / 255, .12f + .35f * I)); circ(g, xLamp, y, 45); g.setColour(rgb(0xfff0d2, .5f)); g.drawEllipse(xLamp - 45, y - 45, 90, 90, 1.5f);
		juce::Path fil; for (int i = 0; i <= 40; ++i) { const juce::Point<float> p(90 + (float) i, y + std::sin((float) i * .95f) * 8 - (i < 3 || i > 37 ? -18.0f : 0.0f)); i ? fil.lineTo(p) : fil.startNewSubPath(p); }
		g.setColour(rgb(0xffb04a, .25f + .3f * I)); g.strokePath(fil, juce::PathStrokeType(7)); g.setColour(C::fromFloatRGBA(1, (150 + 105 * I) / 255, (50 + 180 * I) / 255, 1)); g.strokePath(fil, juce::PathStrokeType(2.6f));
		g.setGradientFill(brass(90, 0, 130, 0)); g.fillRoundedRectangle(90, y + 38, 40, 28, 4);

		const float r1 = R * .76f * opening(c1.gain), r2 = R * .76f * opening(c2.gain); float e1 = r1, e2 = r2;
		beam(g, 150, 34, xI1, R * .8f, B);
		if (lr) { beam(g, xI1, r1, xPr - 34, r1 * .62f, B, -1); beam(g, xI1, R * .7f, xI2, R * .7f, B * .6f, 1); beam(g, xI2, r2, xPr - 34, r2 * .62f, B, 1); }
		else { beam(g, xI1, r1, xI2, r1 * .9f, B); e1 = ser ? juce::jmin(r1 * .9f, r2) : r1 * .9f; beam(g, xI2, e1, xPr - 34, e1 * .62f, B); }
		for (const auto& d : dust) { const float z = .5f + d[3], x = 160 + std::fmod(d[0] * 500 + run * 14 * z, xPr - 200), h = x < xI1 ? 34 + (R * .8f - 34) * (x - 150) / (xI1 - 150) : e1 * .8f; g.setColour(rgb(0xfff5dc, B * .9f * d[2])); circ(g, x, y + (d[1] * 2 - 1) * h, z * .8f); }
		iris(g, xI1, c1.gain, B, "IRIS 1", false); iris(g, xI2, c2.gain, B, "IRIS 2", ! two);
		if (lr) { fan(g, c1.freq, e1, st, 206, B); fan(g, c2.freq, e2, 212, sb, B); } else fan(g, ser ? juce::jmin(c1.freq, c2.freq) : c1.freq, e1, st, sb, B);
		juce::Path pr; pr.addTriangle(xPr, y - 66, xPr + 62, y + 48, xPr - 62, y + 48); g.setGradientFill(lin(xPr - 60, y - 60, xPr + 60, y + 50, { { 0, rgb(0xdcf0ff, .5f) }, { .5, rgb(0x96bedc, .14f) }, { 1, rgb(0xe6f5ff, .42f) } })); g.fillPath(pr); g.setColour(rgb(0xebf8ff, .8f)); g.strokePath(pr, juce::PathStrokeType(1.6f));
		g.setGradientFill(brass(xPr - 52, 0, xPr + 52, 0)); g.fillRoundedRectangle(xPr - 52, y + 48, 104, 10, 2);
		if (lr) { plate(g, 0, st, 206); plate(g, 1, 212, sb); text(g, "L", sx + sw - 12, 110, bahn(14, true), rgb(0xffffff)); text(g, "R", sx + sw - 12, 226, bahn(14, true), rgb(0xffffff)); }
		else { plate(g, ser ? 1 : 0, st, sb); text(g, "high", sx - 14, sb - 4, bahn(12), rgb(0xb38cff), -1); text(g, "low", sx - 14, st + 4, bahn(12), rgb(0xff7a6a), -1); }
		text(g, "IRIS " + gdb(c1.gain) + "     FILTER " + hz(c1.freq) + (in.fn == Comp ? "     REDUCTION " + juce::String(c1.reduction, 1) + " dB" : ""), 1160, 40, bahn(14, true), paleGold, -1);
		if (two) text(g, "IRIS 2  " + gdb(c2.gain) + "     " + hz(c2.freq) + (in.fn2 == Comp ? "     " + juce::String(c2.reduction, 1) + " dB" : ""), 1160, 62, bahn(13), rgb(0xc9bfa9), -1);
		if (in.fn == Comp) {
			const float h = 34 + (R * .8f - 34) * .5f, q = std::pow(std::pow(10.0f, (-30.1f + 30.1f * in.thresholdNorm()) / 20), .6f) * h; g.setColour(rgb(0xff6a4a)); constexpr float ds[] { 5, 5 };
			for (const float s : { -1.0f, 1.0f }) g.drawDashedLine({ 160, y + s * q, xI1 - R, y + s * q }, ds, 2, 1.6f);
			text(g, "threshold " + in.thresholdNow(), 204, y - h - 14, bahn(12), rgb(0xff8a6a));
		}
	}
};

// ---------------------------------------------------------------- manopole
struct DynamicsEditor::Knob : cex::KnobBase
{
	DynamicsProcessor& proc; juce::String id; float r;
	Knob(DynamicsProcessor& p, const char* i, float radius) : KnobBase(*p.apvts.getParameter(i)), proc(p), id(i), r(radius) { setTitle(param.getName(64)); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
	bool hitTest(int x, int y) override { return juce::Point<int>(x, y).getDistanceFrom({ getWidth() / 2, 46 }) < (int) r + 7; }
	void paint(G& g) override
	{
		const Info in(proc); const bool on = in.active(id); if (! on) g.beginTransparencyLayer(.3f);
		const float x = (float) getWidth() / 2, y = 46, v = norm(), a = kA0 + kAR * v;
		for (int i = 0; i <= 30; ++i) { const float q = kA0 + kAR * (float) i / 30, l = i % 5 ? 4.0f : 8.0f; g.setColour((float) i / 30 <= v + .001f ? gold : rgb(0x6b6458)); g.drawLine({ polar(x, y, r + 4, q), polar(x, y, r + 4 + l, q) }, i % 5 ? 1.0f : 1.8f); }
		shadow(g, { x - r, y - r, 2 * r, 2 * r }, r, 5, 5, .7f); g.setColour(rgb(0x1a140a)); circ(g, x, y, r);
		juce::Path p; for (int i = 0; i < 72; ++i) { const auto q = polar(x, y, r * (i % 2 ? 1.0f : .955f), (float) i * 2 * kPi / 72 + a); i ? p.lineTo(q) : p.startNewSubPath(q); } p.closeSubPath();
		g.setGradientFill(brass(x - r * .8f, y - r * .8f, x + r * .8f, y + r * .8f)); g.fillPath(p);
		const float c = r * .78f; g.setOpacity(1); g.drawImageTransformed(cap(), juce::AffineTransform::translation(-100, -100).scaled(c / 100).rotated(a).translated(x, y)); g.setColour(rgb(0x321e05, .6f)); g.drawEllipse(x - c, y - c, 2 * c, 2 * c, 1);
		juce::Path l; l.startNewSubPath(polar(x, y, r * .3f, a)); l.lineTo(polar(x, y, r * .72f, a)); g.setColour(rgb(0x2a1c08)); g.strokePath(l, juce::PathStrokeType(3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
		text(g, param.getName(64).toUpperCase(), x, y + r + 20, bahn(13, true, .8f), rgb(0xefe6d2)); text(g, in.text(id, v, param), x, y + r + 36, bahn(13.5f), gold); text(g, in.roleOf(id), x, y + r + 51, bahn(12), dimText);
		if (! on) g.endTransparencyLayer();
	}
};

// ---------------------------------------------------------------- tasti, Trig, lampade
struct DynamicsEditor::Key : cex::KeyBase
{
	DynamicsProcessor& proc; juce::String lab, id;
	Key(DynamicsProcessor& q, const char* i, float v, bool tog, const juce::String& s) : KeyBase(*q.apvts.getParameter(i), v, tog), proc(q), lab(s), id(i) { setTitle(s); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void paint(G& g) override
	{
		const bool on = lit(), act = Info(proc).active(id); if (! act) g.beginTransparencyLayer(.32f);
		const auto b = getLocalBounds().toFloat().reduced(.5f); g.setGradientFill(lin(0, 0, 0, b.getBottom(), { { 0, rgb(0x34302a) }, { 1, rgb(0x1c1a17) } })); g.fillRoundedRectangle(b, 3); g.setColour(on ? gold : rgb(0x57503f)); g.drawRoundedRectangle(b, 3, 1);
		if (on) { const juce::Rectangle<float> u(7, b.getBottom() - 4, b.getWidth() - 13, 2); for (int i = 4; i > 0; --i) { g.setColour(rgb(0xffb63e, .10f)); g.fillRoundedRectangle(u.expanded((float) i, (float) i * .9f), (float) i); } g.setColour(rgb(0xffcf73)); g.fillRect(u); }
		text(g, lab, b.getCentreX(), b.getCentreY() - .5f, bahn(13, on), on ? paleGold : rgb(0xa79f90)); if (! act) g.endTransparencyLayer();
	}
};
// Trig: tiene aperto finche' e' premuto; il parametro si puo' automatizzare
struct DynamicsEditor::TrigButton : cex::ParamControl
{
	DynamicsProcessor& proc; bool down = false;
	TrigButton(DynamicsProcessor& p) : ParamControl(*p.apvts.getParameter("trig")), proc(p) { setTitle("Trig"); setTooltip("Opens the iris while it is held, with every source"); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (hostMenu(e)) return; down = true; proc.trigOnce(); attach.beginGesture(); setNorm(1); }
	void mouseUp(const juce::MouseEvent&) override { if (down) { down = false; setNorm(0); attach.endGesture(); } }
	void paint(G& g) override
	{
		const bool on = norm() > .5f; constexpr float x = 50, y = 50;
		if (on) { g.setGradientFill(rad(x, y, 50, { { 0, rgb(0xffce70, .9f) }, { .7, rgb(0xffce70, .5f) }, { 1, rgb(0xffce70, 0) } })); circ(g, x, y, 50); }
		g.setGradientFill(brass(x - 34, y - 34, x + 34, y + 34)); circ(g, x, y, 42); g.setColour(rgb(0x16110a)); circ(g, x, y, 34);
		g.setGradientFill(rad(x - 6, y - 8, 38, { { 0, rgb(on ? 0xffffff : 0xffe2a2) }, { .5, rgb(on ? 0xffd46e : 0xd98a2a) }, { 1, rgb(0x7a3e08) } })); circ(g, x, y, 30); text(g, "TRIG", x, y, bahn(15, true, 1), rgb(0x2a1804));
	}
};
struct DynamicsEditor::Lamps : juce::Component, juce::SettableTooltipClient
{
	cex::Snapshots& s;
	Lamps(cex::Snapshots& q) : s(q) { setTitle("Snapshots"); setTooltip("Click: recall, or store in an empty one. Shift+click: store. Alt+click: clear."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		const int i = juce::jlimit(0, 3, (int) (e.position.x / 46)) + 4 * juce::jlimit(0, 1, (int) (e.position.y / 38));
		if (e.mods.isAltDown()) s.clear(i); else if (e.mods.isShiftDown() || ! s.isFull(i)) s.store(i); else s.recall(i);
		repaint();
	}
	void paint(G& g) override
	{
		for (int i = 0; i < 8; ++i) {
			const float x = 23 + (float) (i % 4) * 46, y = 19 + (float) (i / 4) * 38; const bool on = i == s.current(), full = s.isFull(i);
			if (on) { g.setGradientFill(rad(x, y, 19, { { 0, rgb(0xffc75a, .9f) }, { .7, rgb(0xffc75a, .5f) }, { 1, rgb(0xffc75a, 0) } })); circ(g, x, y, 19); }
			g.setGradientFill(brass(x - 11, y - 11, x + 11, y + 11)); circ(g, x, y, 14); g.setColour(rgb(on ? 0xffe9a8 : full ? 0x7a4f14 : 0x1b1813)); circ(g, x, y, 11); text(g, juce::String(i + 1), x, y, bahn(13, true), rgb(on ? 0x2a1804 : 0xf0dcb0));
		}
	}
};
// le scritte che cambiano sotto i comandi
namespace {
struct Note : juce::Component { juce::String s; int al = 0; Note() { setInterceptsMouseClicks(false, false); } void set(const juce::String& t) { if (t != s) { s = t; repaint(); } } void paint(G& g) override { text(g, s, al ? 0 : (float) getWidth() / 2, (float) getHeight() / 2, bahn(12.5f), dimText, al); } };
}
struct Notes { Note hint, side, flash; };

// ---------------------------------------------------------------- montaggio
DynamicsEditor::DynamicsEditor(DynamicsProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	plate = std::make_unique<Plate>(); content.addAndMakeVisible(*plate); plate->setBounds(0, 0, W, H);
	bench = std::make_unique<Bench>(p); content.addAndMakeVisible(*bench); bench->setBounds(0, 0, W, 398);
	notes = std::make_unique<Notes>(); for (auto* n : { &notes->hint, &notes->side, &notes->flash }) content.addAndMakeVisible(*n);
	notes->hint.setBounds(664, 482, 290, 18); notes->side.setBounds(130, 687, 320, 16); notes->side.al = 1; notes->flash.setBounds(527, 646, 100, 18); notes->flash.set("flash");
	auto knob = [this](const char* id, int x, int y, float r) { auto* k = knobs.add(new Knob(proc, id, r)); k->setBounds(x - 50, y - 46, 100, 146); content.addAndMakeVisible(k); };
	for (const char* id : { "shape", "attack", "half", "mod", "sense", "ratio" }) knob(id, 84, 538, 30);
	knob("shape2", 724, 586, 28); knob("mod2", 822, 586, 28); knob("drywet", 1030, 498, 30); knob("level", 1122, 498, 30);
	auto key = [this](const char* id, const juce::String& s, int x, int y, int w, int h, float v, bool tog = false) { auto* k = keys.add(new Key(proc, id, v, tog, s)); k->setBounds(x, y, w, h); content.addAndMakeVisible(k); return k; };
	int i = 0; for (const char* s : { "Env", "Vactrol", "Follow", "Comp", "Filter", "Lorenz" }) { key("function", s, 38 + i * 70, 448, 66, 28, (float) i); ++i; }
	key("alt", "Alt", 462, 448, 48, 28, 1, true)->setTooltip("The second version of the function"); key("character", "Streams", 526, 448, 102, 28, 0); key("character", "Half-life", 526, 480, 102, 28, 1);
	i = 0; for (const char* s : { "Input", "Trig", "Sync", "Side" }) { key("source", s, 130 + i * 76, 656, 72, 28, (float) i); ++i; }
	i = 0; for (const char* s : { "Single", "Linked", "L/R", "Series" }) { key("mode", s, 672 + i * 69, 448, 65, 28, (float) i); ++i; }
	i = 0; for (const char* s : { "Env", "Vact", "Foll", "Comp", "Filt", "Lor" }) { key("function2", s, 672 + i * 46, 506, 43, 26, (float) i); ++i; }
	key("alt2", "Alt 2", 884, 572, 62, 28, 1, true);
	trig = std::make_unique<TrigButton>(p); content.addAndMakeVisible(*trig); trig->setBounds(527, 550, 100, 100);
	lamps = std::make_unique<Lamps>(p.snapshots); content.addAndMakeVisible(*lamps); lamps->setBounds(984, 613, 184, 76);
	refresh();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
DynamicsEditor::~DynamicsEditor() { stopTimer(); }
void DynamicsEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void DynamicsEditor::refresh()
{
	const Info in(proc); int n = 0; const int step = in.half ? 84 : 102;
	for (auto* k : knobs) {
		if (k->id == "shape") k->setVisible(! in.half); else if (k->id == "attack" || k->id == "half") k->setVisible(in.half);
		if (k->getY() == 538 - 46 && k->getX() < 600 && k->isVisible()) k->setTopLeftPosition(84 - 50 + step * n++, 538 - 46);
		k->repaint();
	}
	for (auto* k : keys) k->repaint();
	lamps->repaint(); notes->hint.set(in.hint());
}
void DynamicsEditor::timerCallback()
{
	bench->advance(.025f);
	const Info in(proc); notes->side.set(in.src == 3 ? (proc.sidechainOn() ? "driven by the sidechain input" : "no sidechain: choose one in the host") : juce::String());
	const int sig = in.fn + 8 * in.fn2 + 64 * in.mode + 256 * in.src + 1024 * (in.half ? 1 : 0) + 2048 * (proc.snapshots.current() + 1);
	if (sig != lastSig) { lastSig = sig; refresh(); }
}
