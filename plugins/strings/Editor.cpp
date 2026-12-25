#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexstr::kBlock;
using cexstr::kInfo;

namespace {
constexpr float x0 = 84, x1 = 586, midY = 178, railY = 248, boxY = 270, boxH = 104, boxW = 170, forceX = 70, soundX = 250, bodyX = 430; constexpr int kWave = 800, kCols = 158;
const C kForce = rgb(0xffb347), kBodyInk = rgb(0xb9a2ff);
float railX(double u) { return x0 + (x1 - x0) * (.03f + .47f * (float) u); } float timeX(double u) { return forceX + 10 + 150 * (float) u; } float toneY(double u) { return boxY + 14 + (1 - (float) u) * (boxH - 28); }
juce::Path waveOf(const std::vector<float>& y, double sr, juce::Rectangle<float> r)
{
	juce::Path p; const int n = (int) y.size(), len = juce::jmin(n / 2, juce::roundToInt(kWave * sr / 48000)); int at = 0; float pk = 1e-4f; for (int i = 1; i < n - len; ++i) if (y[(size_t) i - 1] < 0 && y[(size_t) i] >= 0) { at = i; break; } for (int i = 0; i < len; ++i) pk = juce::jmax(pk, std::abs(y[(size_t) (at + i)]));
	const int st = juce::jmax(1, len / 200); for (int i = 0; i < len; i += st) { const juce::Point<float> q { r.getX() + r.getWidth() * (float) i / (float) len, r.getCentreY() - r.getHeight() * .46f * y[(size_t) (at + i)] / pk }; i ? p.lineTo(q) : p.startNewSubPath(q); } return p;
}
bool wide(const cexstr::Settings& s) { return ! s.synth && s.exciter >= cexstr::bow; }
}

struct StringsEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "STRINGS", "every note plucks, strikes, bows or blows a string", false); cex::panel::frame(g, 36, 414, 274, 280, "STRING"); cex::panel::frame(g, 320, 414, 268, 280, S::fromUTF8("EXCITER \xc2\xb7 BODY")); cex::panel::frame(g, 598, 414, 260, 280, S::fromUTF8("PLAY \xc2\xb7 OUT")); lcd(g, { 44, 600, 258, 26 }); text(g, "VOICES", 52, 656, bahn(11.5f, true), ivory, 1); }
};
// una scritta che cambia
struct StringsEditor::Note : juce::Component
{
	std::function<S()> get; S now; int just; float px; bool bright; Note(std::function<S()> f, int j, float p, bool b) : get(std::move(f)), now(get()), just(j), px(p), bright(b) { setInterceptsMouseClicks(false, false); }
	void refresh() { if (const S s = get(); s != now) { now = s; repaint(); } }
	void paint(G& g) override { text(g, now, just > 0 ? 0 : (float) getWidth() / 2, (float) getHeight() / 2, bahn(px, bright), bright ? phosphor : faint, just); }
};

// ---------------------------------------------------------------- quello che si vede quando nessuno suona: un Do fatto con lo stesso motore, e la forza dell'eccitatore
struct StringsEditor::Preview
{
	static constexpr double rate = 48000; cexstr::Core core; cexstr::Exciter exciter; std::vector<float> tone = std::vector<float>(2 * kWave); std::array<float, kCols> lo {}, hi {}; float peak = 1e-4f; double window = .008, pulse = 0; cexstr::Settings done; bool ready = false;
	static cexstr::Controls of(const cexstr::Settings& s) { cexstr::Controls c; c.model = s.model; c.exciter = s.exciter; c.body = s.body; c.synth = s.synth; c.key = true; c.structure = s.structure; c.brightness = s.brightness; c.damping = s.damping; c.position = s.position; c.tone = s.tone; c.time = s.time; c.noise = s.noise; c.amount = s.amount; c.note = 48; return c; }
	void advance(const cexstr::Settings& s)
	{
		const auto key = [](const cexstr::Settings& a) { return std::array<double, 12> { (double) a.model, (double) a.exciter, (double) a.body, (double) a.synth, a.structure, a.brightness, a.damping, a.position, a.tone, a.time, a.noise, a.amount }; }; if (ready && key(s) == key(done)) return; done = s; ready = true; const auto c = of(s);
		core.prepare(rate, 1); core.strike(c, true); double o[kBlock], x[kBlock]; const int skip = wide(s) ? 14400 : 4800; for (int i = 0; i < skip; i += kBlock) core.render(c, o, x); for (int i = 0; i < 2 * kWave; i += kBlock) { core.render(c, o, x); for (int j = 0; j < kBlock; ++j) tone[(size_t) (i + j)] = (float) (.5 * (o[j] + x[j])); }
		window = wide(s) ? juce::jlimit(.06, 2.0, 1.3e-3 * cexstr::attackOf(s.time)) : s.synth || s.noise < .005 ? .008 : juce::jlimit(.008, .32, 1e-3 * cexstr::burstOf(s.time)); lo.fill(0); hi.fill(0); peak = 1e-4f; auto e = c; e.exciter = s.synth ? (int) cexstr::pluck : s.exciter; if (s.synth) e.noise = 0; exciter.prepare(rate, 1); exciter.strike(e);
		const int n = (int) (window * rate); for (int i = 0; i < n; i += kBlock) { exciter.render(e, cexstr::gainOf(e.exciter, s.model, 48), o); for (int j = 0; j < kBlock && i + j < n; ++j) { const auto k = (size_t) juce::jmin(kCols - 1, (i + j) * kCols / n); lo[k] = juce::jmin(lo[k], (float) o[j]); hi[k] = juce::jmax(hi[k], (float) o[j]); peak = juce::jmax(peak, (float) std::abs(o[j])); } }
		pulse = e.exciter != cexstr::pluck ? 0 : s.synth || s.model == 0 || s.model == 3 ? .0002 : (s.position * .9 + .05) / 130.8;      // il colpo interno: un campione, o un soffio lungo quanto il tratto di corda pizzicato
	}
};

// ---------------------------------------------------------------- la corda, la forza, il suono, la cassa
struct StringsEditor::Bench : juce::Component, juce::SettableTooltipClient
{
	enum What { none, place, force }; StringsProcessor& p; StringsEditor& ed; Preview& pre; StringsProcessor::View v; cexstr::Settings s; std::vector<float> live = std::vector<float>(2 * kWave); juce::Path wave; bool sounding = false; What grab = none; std::array<std::unique_ptr<juce::ParameterAttachment>, 2> held; juce::Point<float> offset; double clock = 0;
	Bench(StringsEditor& e) : p(e.strings), ed(e), pre(*e.preview), s(p.settings()) { setTitle("String bench"); setTooltip("Drag: position along the string; in the force box, Time sideways and Tone up and down"); setOpaque(true); advance(); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	juce::Point<float> spot(What w) const { return w == place ? juce::Point<float>(railX(s.position), railY) : juce::Point<float>(timeX(s.time), toneY(s.tone)); }
	What grip(juce::Point<float> q) const { return std::abs(q.y - railY) < 11 && q.x > railX(0) - 10 && q.x < railX(1) + 10 ? place : ! s.synth && juce::Rectangle<float>(forceX, boxY, boxW, boxH).contains(q) ? force : none; }
	void mouseMove(const juce::MouseEvent& e) override { const auto w = grip(to(e)); setMouseCursor(w == place ? juce::MouseCursor::LeftRightResizeCursor : w == force ? juce::MouseCursor::UpDownLeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; const auto q = to(e); s = p.settings(); grab = grip(q); if (grab == none) return; const char* ids[] { grab == place ? "position" : "exctime", "exctone" }; for (size_t i = 0; i < (grab == place ? 1u : 2u); ++i) { held[i] = std::make_unique<juce::ParameterAttachment>(ed.param(ids[i]), [](float) {}); held[i]->beginGesture(); } offset = spot(grab) - q; if (offset.getDistanceFromOrigin() > 12) { offset = {}; mouseDrag(e); }
	}
	void mouseDrag(const juce::MouseEvent& e) override { if (held[0] == nullptr) return; const auto q = to(e) + offset; if (grab == place) held[0]->setValueAsPartOfGesture(clip01((q.x - railX(0)) / (railX(1) - railX(0)))); else { held[0]->setValueAsPartOfGesture(clip01((q.x - timeX(0)) / 150)); held[1]->setValueAsPartOfGesture(clip01(1 - (q.y - boxY - 14) / (boxH - 28))); } s = p.settings(); repaint(); }
	void mouseUp(const juce::MouseEvent&) override { for (auto& h : held) { if (h) h->endGesture(); h = nullptr; } grab = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const auto w = grip(to(e)); const auto back = [this](const char* id) { auto& q = ed.param(id); setTo(q, q.convertFrom0to1(q.getDefaultValue())); }; if (w == place) back("position"); else if (w == force) { back("exctime"); back("exctone"); } }
	void advance()
	{
		s = p.settings(); v = p.getView(); pre.advance(s); const auto& n = v.voice[(size_t) v.newest]; sounding = v.sounding && n.amp > .002; clock += .025; const auto& t = p.trace(); constexpr int K = cexstr::Synth::kTrace;
		if (sounding) { const int h = t.head.load(std::memory_order_acquire); for (int i = 0; i < 2 * kWave; ++i) live[(size_t) i] = t.y[(size_t) ((h - 2 * kWave + i + K) % K)].load(std::memory_order_relaxed); } wave = waveOf(sounding ? live : pre.tone, sounding ? v.base : Preview::rate, { soundX + 6, boxY + 18, boxW - 12, boxH - 26 }); repaint();
	}
	static void box(G& g, float x, const S& name) { g.setColour(strongGrid); g.drawRect(x, boxY, boxW, boxH, 1.0f); text(g, name, x + 6, boxY + 11, bahn(10.5f, true), marker, 1); }
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const auto& n = v.voice[(size_t) v.newest]; const int note = sounding ? n.note : 48; int count = 0; for (const auto& w : v.voice) count += w.amp > .01;
		text(g, "string bench", 70, 81, bahn(14, true), phosphor, 1); text(g, noteName(note) + "   " + S(440 * std::exp2((note + s.transp + s.fine / 100 - 69) / 12), 1) + " Hz   " + S(count) + (count == 1 ? " note" : " notes"), 600, 81, bahn(11.5f), phosphor, -1);
		// la corda fra capotasto e ponte: le parziali pesate dal punto in cui e' toccata. E' uno schema, non la forma vera
		const int model = sounding ? n.model : s.model, type = sounding ? n.exciter : s.exciter; const bool syn = sounding ? n.synth : s.synth; const double pos = sounding ? n.position : s.position, bright = sounding ? n.brightness : s.brightness, amp = sounding ? std::sqrt(juce::jmin(1.0, n.amp)) : 0; const float ex = railX(pos); const int lines = syn || model == 1 || model == 4 ? 8 : 1;
		g.setColour(rgb(0x8d8f90)); g.fillRect(x0 - 7, midY - 48, 5.0f, 96.0f); g.fillRect(x1 + 2, midY - 48, 5.0f, 96.0f); text(g, "nut", x0 - 4, 236, bahn(10), dimGreen, 0); text(g, "bridge", x1 - 2, 236, bahn(10), dimGreen, 0);
		const double u0 = (ex - x0) / (x1 - x0); for (int k = lines; --k >= 0;) { const float yy = midY + ((float) k - (float) (lines - 1) / 2) * 11.5f; double a[8]; for (int m = 1; m < 9; ++m) a[m - 1] = std::sin(3.14159265 * m * u0) / std::pow(m, 1.9 - bright * .9) * std::cos(clock * (1.1 + .31 * k) * m * 2.3 + k) * (sounding ? std::exp(-n.age * m * m * .03) : 1); juce::Path up, down; for (int i = 0; i <= 80; ++i) { double y = 0; for (int m = 1; m < 9; ++m) y += a[m - 1] * std::sin(3.14159265 * m * i / 80); const float x = x0 + (x1 - x0) * (float) i / 80, d = (float) (y * amp) * (lines > 1 ? 15.0f : 38.0f); if (i) { up.lineTo(x, yy - d); down.lineTo(x, yy + d); } else { up.startNewSubPath(x, yy); down.startNewSubPath(x, yy); } } g.setColour(phosphor.withAlpha(.35f)); if (amp > .01) g.strokePath(down, juce::PathStrokeType(1.4f)); g.setColour(phosphor); g.strokePath(up, juce::PathStrokeType(model == 0 && ! syn ? 2.6f : 1.5f)); }
		static constexpr const char* what[] { "pluck", "mallet", "bow", "blow" }; g.setColour(kForce.withAlpha(.6f)); for (float y = 104; y < railY - 10; y += 6) g.fillRect(ex - .5f, y, 1.0f, 2.0f); const bool flip = ex > 540; text(g, syn ? "chord" : what[type], ex + (flip ? -8.0f : 8.0f), 104, bahn(11.5f, true), kForce, flip ? -1 : 1); g.setColour(kForce); circ(g, ex, midY, 5 + (sounding ? 6 * (float) std::exp(-n.age * 6) : 0));
		g.setColour(strongGrid); g.fillRect(railX(0), railY - .5f, railX(1) - railX(0), 1.0f); node(g, railX(s.position), railY); text(g, syn ? "effect" : model == 5 ? "stereo" : model == 3 ? "feedback" : "position", railX(s.position) + 14, railY, bahn(10.5f, true), marker, 1);
		// la forza
		box(g, forceX, "force on the string"); const double end = pre.window * 1000; text(g, "0", forceX + 6, boxY + boxH - 7, bahn(9), dimGreen, 1); text(g, end < 1000 ? S(juce::roundToInt(end)) + " ms" : S(end / 1000, 1) + " s", forceX + boxW - 6, boxY + boxH - 7, bahn(9), dimGreen, -1); { juce::Path f; const bool both = wide(s) || s.noise > .005; const float zero = both ? boxY + 56 : boxY + 86, tall = both ? 32.0f : 60.0f; if (pre.peak > 2e-4f) for (int i = 0; i < kCols; ++i) { const float x = forceX + 6 + (float) i, a = zero - pre.hi[(size_t) i] / pre.peak * tall, b = zero - pre.lo[(size_t) i] / pre.peak * tall; if (i == 0) f.startNewSubPath(x, a); else f.lineTo(x, a); if (b > a + .5f) f.lineTo(x, b); }
			else { f.startNewSubPath(forceX + 6, zero); f.lineTo(forceX + 6 + kCols, zero); } g.setColour(s.synth ? kForce.withAlpha(.35f) : kForce); g.strokePath(f, juce::PathStrokeType(1.5f)); if (pre.pulse > 0) { const float w = juce::jlimit(2.0f, (float) kCols, (float) (pre.pulse / pre.window) * kCols); g.setColour(kForce.withAlpha(.22f)); g.fillRect(forceX + 7, zero - tall, w, tall); g.setColour(kForce); g.drawRect(forceX + 7, zero - tall, w, tall, 1.5f); } } if (! s.synth) node(g, timeX(s.time), toneY(s.tone));
		box(g, soundX, sounding ? "sound" : "sound of a C2"); g.setColour(sounding ? phosphor : phosphor.withAlpha(.6f)); g.strokePath(wave, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved));
		// la cassa: da 60 Hz a 12 kHz, 24 dB sopra e sotto
		static constexpr const char* names[] { "off", "guitar", "violin", "box" }; box(g, bodyX, S::fromUTF8("body \xc2\xb7 ") + names[s.body]); const auto fx = [](double f) { return bodyX + 4 + (float) (std::log(f / 60) / std::log(200.0)) * (boxW - 8); }; for (const int f : { 100, 1000, 10000 }) { g.setColour(strongGrid.withMultipliedAlpha(.5f)); g.fillRect(fx(f), boxY + 18, 1.0f, boxH - 22); text(g, f < 1000 ? S(f) : S(f / 1000) + "k", fx(f) + (f > 9999 ? -3.0f : 3.0f), boxY + boxH - 7, bahn(9), dimGreen, f > 9999 ? -1 : 1); }
		const float zero = boxY + 62; g.setColour(strongGrid); g.fillRect(bodyX + 4, zero, boxW - 8, 1.0f); juce::Path b; const double amount = sounding ? n.amount : s.amount; for (int i = 0; i <= 120; ++i) { const juce::Point<float> q { bodyX + 4 + (boxW - 8) * (float) i / 120, zero - (float) juce::jlimit(-20.0, 20.0, cexstr::Body::response(s.body, amount, 60 * std::pow(200, i / 120.0))) * 2 }; i ? b.lineTo(q) : b.startNewSubPath(q); } g.setColour(s.body ? kBodyInk : dimGreen); g.strokePath(b, juce::PathStrokeType(1.8f));
	}
};

// ---------------------------------------------------------------- montaggio
StringsEditor::StringsEditor(StringsProcessor& p) : Panel(p, { { "Struct", "structure" }, { "Bright", "brightness" }, { "Damp", "damping" }, { "Position", "position" }, { "Tone", "exctone" }, { "Time", "exctime" }, { "Noise", "noise" }, { "Body", "body" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to bench"), strings(p)
{
	face = std::make_unique<Plate>(); preview = std::make_unique<Preview>(); bench = std::make_unique<Bench>(*this); assemble(*face, *bench, false, { 607, 430 });
	const auto say = [this](std::function<S()> s, float x, float y, float w, int just, float px, bool bright = false) { auto* n = notes.add(new Note(std::move(s), just, px, bright)); put(*n, x, y, w, 16); };
	static constexpr float kx[] { 42, 80, 121, 165, 190, 235 }, kw[] { 37, 40, 43, 24, 44, 31 }; for (int i = 0; i < cexstr::kModels; ++i) push(kInfo[i].cell, kx[i], 430, kw[i], 26, [this, i] { setTo(param("model"), (float) i); }, [this, i] { return choice("model") == i; }, 10.5f); push("Synth", 267, 430, 38, 26, [this] { setTo(param("synth"), choice("synth") ? 0.0f : 1.0f); }, [this] { return choice("synth") == 1; }, 11.5f);
	dial("structure", 71, 494, 18); dial("brightness", 139, 494, 18); dial("damping", 207, 494, 18); dial("position", 275, 494, 18); const auto role = [this](int k) { const auto& i = kInfo[choice("model")]; return choice("synth") ? S(k == 0 ? "chord" : k == 1 ? "harmonics" : "effect") : S(k == 0 ? i.structure : k == 1 ? i.brightness : i.position); };
	say([role] { return role(0); }, 38, 564, 66, 0, 11.5f); say([role] { return role(1); }, 106, 564, 66, 0, 11.5f); say([this] { return S(choice("synth") ? "envelope" : "decay"); }, 174, 564, 66, 0, 11.5f); say([role] { return role(2); }, 242, 564, 66, 0, 11.5f);
	say([this] { const int m = choice("model"); return choice("synth") ? S::fromUTF8("Synth \xc2\xb7 ") + cexstr::kSynths[m] : S(m + 1) + S::fromUTF8(" \xc2\xb7 ") + kInfo[m].name; }, 54, 605, 240, 1, 14, true); row("voices", { "1", "2", "4", "8" }, 102, 643, 30, 28, 26, 12.5f); push("Scatter", 230, 643, 72, 26, [this] { scatter(); });
	static constexpr const char* ex[] { "Pluck", "Mallet", "Bow", "Blow" }; for (int i = 0; i < 4; ++i) push(ex[i], 328 + 63.5f * (float) i, 430, 61.5f, 26, [this, i] { setTo(param("exciter"), (float) i); if (choice("synth")) setTo(param("synth"), 0); }, [this, i] { return choice("exciter") == i && ! choice("synth"); });
	int i = 0; for (const char* q : { "exctone", "exctime", "noise", "velo" }) dial(q, 355 + 66.0f * (float) i++, 494); row("bodytype", { "Off", "Guitar", "Violin", "Box" }, 328, 592, 40, 39, 26, 10.5f); dial("body", 553, 600); say([] { return S("resonances that do"); }, 328, 632, 158, 0, 11); say([] { return S("not follow the note"); }, 328, 646, 158, 0, 11);
	i = 0; for (const char* q : { "transp", "fine", "glide", "bend" }) dial(q, 631 + 64.5f * (float) i++, 494); i = 0; for (const char* q : { "strum", "width", "level" }) dial(q, 631 + 64.5f * (float) i++, 600); finish();
}
StringsEditor::~StringsEditor() = default;
void StringsEditor::advance(bool visible) { for (auto* n : notes) n->refresh(); if (visible) bench->advance(); }
bool StringsEditor::acts(const S& id) const { return id == "body" ? choice("bodytype") > 0 : ! choice("synth") || (id != "exctone" && id != "exctime" && id != "noise"); }
S StringsEditor::label(const S& id) const { return id == "exctone" ? "Tone" : id == "exctime" ? "Time" : id == "brightness" ? "Bright" : ""; }
S StringsEditor::shown(const S& id) const { return id == "exctime" ? cexstr::timeText(param("exctime").convertFrom0to1(param("exctime").getValue()), choice("exciter"), choice("synth") == 1) : id == "strum" && choice("strum") == 0 ? S("off") : S(); }
void StringsEditor::scatter() { auto& q = juce::Random::getSystemRandom(); for (const char* id : { "structure", "brightness", "position" }) setTo(param(id), q.nextFloat()); setTo(param("damping"), .25f + .65f * q.nextFloat()); setTo(param("exciter"), (float) q.nextInt(4)); }
