#include "Editor.h"
#include <complex>
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexmv::kBlock;
using cexmv::kInfo;
using cexmv::kModels;

namespace {
constexpr float bx = 262, bw = 338, half = 162, topY = 96, waveH = 88, crossY = 198, gy = 214, gh = 150, mid = gy + 92, reachY = 44; constexpr int kFft = 4096, kBars = 64, kWave = 800; constexpr double kSpan = 2, kGate = 1.2;      // secondi di grafico, tasto tenuto in Hold
const C kBank[] { phosphor, rgb(0xffb347), rgb(0x62c8ff) }, kEnvInk[] { rgb(0xb9a2ff), rgb(0xffb347), rgb(0x62c8ff) }, kNow = rgb(0xff86c8); constexpr const char* kEnvId[] { "fmenv", "timbreenv", "morphenv" };
bool strikes(int m) { return (m >= 11 && m <= 15) || (m >= 18 && m <= 20); }      // modelli che suonano solo dopo il colpo
juce::Rectangle<float> cellOf(int m) { return { 70 + 60 * (float) (m / 8), 96 + 35.2f * (float) (m % 8), 57, 33 }; }
float timeX(double t) { return bx + 44 + (float) (t / kSpan) * (bw - 52); } float crossX(double v) { return bx + 34 + (float) v * (bw - 68); } float decayX(double v) { return bx + 60 + (float) v * (bw - 84); } float dotX(int k) { return bx + 9 + 13 * (float) k; }
using Tone = std::vector<float>;
// da un punto che sale, kWave campioni a 48 kHz
juce::Path waveOf(const Tone& y, double sr, juce::Rectangle<float> r)
{
	juce::Path p; const int n = (int) y.size(), len = juce::jmin(n / 2, juce::roundToInt(kWave * sr / 48000)); int at = 0; float pk = 1e-4f; for (int i = 1; i < n - len; ++i) if (y[(size_t) i - 1] < 0 && y[(size_t) i] >= 0) { at = i; break; } for (int i = 0; i < len; ++i) pk = juce::jmax(pk, std::abs(y[(size_t) (at + i)]));
	const int st = juce::jmax(1, len / 200); for (int i = 0; i < len; i += st) { const juce::Point<float> q { r.getX() + r.getWidth() * (float) i / (float) len, r.getCentreY() - r.getHeight() * .44f * y[(size_t) (at + i)] / pk }; i ? p.lineTo(q) : p.startNewSubPath(q); } return p;
}
// da 40 Hz a 16 kHz, 66 dB
std::array<float, kBars> barsOf(const Tone& y, double sr)
{
	std::vector<std::complex<float>> a(kFft); for (int i = 0; i < kFft; ++i) a[(size_t) i] = y[(size_t) i] * (.5f - .5f * std::cos(2 * kPi * (float) i / kFft)); for (int i = 1, j = 0; i < kFft; ++i) { int b = kFft >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[(size_t) i], a[(size_t) j]); }
	for (int l = 2; l <= kFft; l <<= 1) { const auto w = std::polar(1.0f, -2 * kPi / (float) l); for (int i = 0; i < kFft; i += l) { std::complex<float> k = 1; for (int j = 0; j < l / 2; ++j) { const auto u = a[(size_t) (i + j)], v = a[(size_t) (i + j + l / 2)] * k; a[(size_t) (i + j)] = u + v; a[(size_t) (i + j + l / 2)] = u - v; k *= w; } } }
	std::array<float, kBars> o; for (int b = 0; b < kBars; ++b) { const double f0 = 40 * std::pow(400, (b - .5) / kBars) * kFft / sr, f1 = 40 * std::pow(400, (b + .5) / kBars) * kFft / sr; double s = 0; for (int n = juce::jmax(1, (int) f0); n <= juce::jmin(kFft / 2 - 1, (int) std::ceil(f1)); ++n) s = juce::jmax(s, (double) std::norm(a[(size_t) n]) * juce::jmax(0.0, 1 - juce::jmax(0.0, f0 - n, n - f1))); o[(size_t) b] = clip01((float) ((10 * std::log10(s + 1e-12) - 20 * std::log10(kFft / 4.0) + 66) / 66)); } return o;
}
}

struct MacroVoiceEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "MACROVOICE", "twenty-four models, three controls", false); cex::panel::frame(g, 36, 414, 406, 280, "MODEL"); cex::panel::frame(g, 452, 414, 136, 280, S::fromUTF8("GATE \xc2\xb7 VOICES")); cex::panel::frame(g, 598, 414, 260, 280, S::fromUTF8("PLAY \xc2\xb7 OUT")); lcd(g, { 76, 430, 250, 26 }); }
};
// una scritta che cambia
struct MacroVoiceEditor::Note : juce::Component
{
	std::function<S()> get; S now; int just; float px; bool bright; Note(std::function<S()> f, int j, float p, bool b) : get(std::move(f)), now(get()), just(j), px(p), bright(b) { setInterceptsMouseClicks(false, false); }
	void refresh() { if (const S s = get(); s != now) { now = s; repaint(); } }
	void paint(G& g) override { text(g, now, just > 0 ? 0 : just < 0 ? (float) getWidth() : (float) getWidth() / 2, (float) getHeight() / 2, bahn(px, bright), bright ? phosphor : faint, just); }
};

// ---------------------------------------------------------------- il suono di prova che si vede quando nessuno suona: un Do 3 fatto con lo stesso motore, un pezzo alla volta
struct MacroVoiceEditor::Preview
{
	static constexpr int kBins = 120; static constexpr double rate = 48000; cexmv::Model model, strike; std::array<Tone, 2> tone { Tone((size_t) kFft), Tone((size_t) kFft) }; std::array<float, kBins> env {}, fresh {}; float top = .001f, freshTop = 0; int bin = kBins; cexmv::Settings done; bool ready = false; int thumbs = 0; std::array<juce::Path, kModels> thumb;
	static cexmv::Controls of(const cexmv::Settings& s) { cexmv::Controls c; c.model = s.model; c.note = 48; c.harmonics = s.harmonics; c.timbre = s.timbre; c.morph = s.morph; c.fmEnv = s.fmEnv; c.timbreEnv = s.timbreEnv; c.morphEnv = s.morphEnv; c.decay = s.ring; c.colour = s.colour; return c; }
	static void render(cexmv::Model& m, cexmv::Controls c, int skip, Tone* a, Tone* b, int n) { double o[kBlock], x[kBlock]; c.hold = true; c.level = 1; m.prepare(rate, 0x21); m.render(c, o, x); c.trigger = true; for (int i = 0; i < skip; i += kBlock) m.render(c, o, x); for (int i = 0; i < n; i += kBlock) { m.render(c, o, x); for (int j = 0; j < kBlock && i + j < n; ++j) { (*a)[(size_t) (i + j)] = (float) o[j]; if (b) (*b)[(size_t) (i + j)] = (float) x[j]; } } }
	void advance(const cexmv::Settings& s)
	{
		for (int k = 0; k < 2 && thumbs < kModels; ++k, ++thumbs) { cexmv::Controls c; c.model = thumbs; c.note = 48; if (thumbs == 10) c.timbre = 1; Tone y(2048); render(model, c, strikes(thumbs) ? 480 : 9600, &y, nullptr, 2048); thumb[(size_t) thumbs] = waveOf(y, rate, { 0, 0, 1, 1 }); }
		const auto same = [](const cexmv::Settings& a, const cexmv::Settings& b) { return a.model == b.model && a.harmonics == b.harmonics && a.timbre == b.timbre && a.morph == b.morph; }; const bool sound = ! ready || ! same(s, done), rest = sound || s.fmEnv != done.fmEnv || s.timbreEnv != done.timbreEnv || s.morphEnv != done.morphEnv || s.ring != done.ring || s.colour != done.colour || s.hold != done.hold;
		if (sound) { auto c = of(s); c.fmEnv = c.timbreEnv = c.morphEnv = 0; render(model, c, strikes(s.model) ? 480 : 9600, &tone[0], &tone[1], kFft); } if (rest) { done = s; ready = true; bin = 0; freshTop = 0; strike.prepare(rate, 0x21); double o[kBlock], x[kBlock]; auto c = of(s); c.hold = s.hold; c.level = 0; strike.render(c, o, x); }
		// il colpo: due secondi, otto pezzi da un sessantesimo per volta
		auto c = of(done); c.hold = done.hold; constexpr int blocks = 50; for (int k = 0; k < 8 && bin < kBins; ++k, ++bin) { float p = 0; for (int i = 0; i < blocks; ++i) { const double t = (bin * blocks + i) * kBlock / rate; c.trigger = t < (done.hold ? kGate : kSpan); c.level = t < kGate ? 1 : juce::jmax(0.0, 1 - (t - kGate) / cexmv::releaseOf(done.ring)); double o[kBlock], x[kBlock]; strike.render(c, o, x); for (const double y : o) p = juce::jmax(p, (float) std::abs(y)); } fresh[(size_t) bin] = p; freshTop = juce::jmax(freshTop, p); if (bin == kBins - 1) { env = fresh; top = juce::jmax(.001f, freshTop); } }
	}
};

// ---------------------------------------------------------------- la mappa dei modelli, le due uscite, il colpo
struct MacroVoiceEditor::Scope : juce::Component, juce::SettableTooltipClient
{
	enum What { none, cross, decay, dot }; MacroVoiceProcessor& p; MacroVoiceEditor& ed; Preview& pre; MacroVoiceProcessor::View v; cexmv::Settings s; std::array<Tone, 2> live { Tone((size_t) kFft), Tone((size_t) kFft) }; std::array<juce::Path, 2> wave; std::array<std::array<float, kBars>, 2> bars {}; bool sounding = false; What grab = none; int which = 0; std::unique_ptr<juce::ParameterAttachment> held; juce::Point<float> offset;
	Scope(MacroVoiceEditor& e) : p(e.macro), ed(e), pre(*e.preview), s(p.settings()) { setTitle("Strike"); setTooltip("Click a model to choose it. Drag: out/aux, decay, and the dots FM, T, M (how much the inner envelope moves pitch, Timbre and Morph)"); setOpaque(true); advance(); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	double amount(int k) const { return k == 0 ? s.fmEnv : k == 1 ? s.timbreEnv : s.morphEnv; } juce::Point<float> spot() const { return grab == cross ? juce::Point<float>(crossX(s.aux), crossY) : grab == decay ? juce::Point<float>(decayX(s.ring), gy + gh - 24) : juce::Point<float>(dotX(which), mid - (float) amount(which) * reachY); }
	static const char* idOf(What w, int k) { return w == cross ? "aux" : w == decay ? "decay" : kEnvId[k]; }
	What grip(juce::Point<float> q, int& k) const { if (std::abs(q.y - crossY) < 10 && q.x > crossX(0) - 10 && q.x < crossX(1) + 10) return cross; if (q.x > bx + 2 && q.x < bx + 42 && std::abs(q.y - mid) < reachY + 8) { k = juce::jlimit(0, 2, (int) ((q.x - bx - 2.5f) / 13)); return dot; } return std::abs(q.y - (gy + gh - 24)) < 10 && q.x > bx + 48 && q.x < bx + bw - 10 ? decay : none; }
	static int modelAt(juce::Point<float> q) { for (int i = 0; i < kModels; ++i) if (cellOf(i).contains(q)) return i; return -1; }
	void mouseMove(const juce::MouseEvent& e) override { int k = 0; const auto q = to(e); const auto w = grip(q, k); setMouseCursor(w == dot ? juce::MouseCursor::UpDownResizeCursor : w != none ? juce::MouseCursor::LeftRightResizeCursor : modelAt(q) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; const auto q = to(e); s = p.settings(); if (const int m = modelAt(q); m >= 0) { setTo(ed.param("model"), (float) m); s = p.settings(); repaint(); return; }
		grab = grip(q, which); if (grab == none) return; held = std::make_unique<juce::ParameterAttachment>(ed.param(idOf(grab, which)), [](float) {}); held->beginGesture(); offset = spot() - q; if (offset.getDistanceFromOrigin() > 12) { offset = {}; mouseDrag(e); }
	}
	void mouseDrag(const juce::MouseEvent& e) override { if (held == nullptr) return; const auto q = to(e) + offset; held->setValueAsPartOfGesture(grab == cross ? clip01((q.x - crossX(0)) / (bw - 68)) : grab == decay ? clip01((q.x - decayX(0)) / (bw - 84)) : juce::jlimit(-1.0f, 1.0f, (mid - q.y) / reachY)); s = p.settings(); repaint(); }
	void mouseUp(const juce::MouseEvent&) override { if (held) held->endGesture(); held = nullptr; grab = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { int k = 0; const auto w = grip(to(e), k); if (w == none) return; auto& q = ed.param(idOf(w, k)); setTo(q, q.convertFrom0to1(q.getDefaultValue())); }
	void advance()
	{
		s = p.settings(); v = p.getView(); pre.advance(s); const auto& n = v.voice[(size_t) v.newest]; sounding = v.sounding && n.amp > .002; const auto& t = p.trace();
		if (sounding) { const int h = t.head.load(std::memory_order_acquire); for (size_t c = 0; c < 2; ++c) for (int i = 0; i < kFft; ++i) live[c][(size_t) i] = t.y[c][(size_t) ((h - kFft + i + cexmv::Synth::kTrace) % cexmv::Synth::kTrace)].load(std::memory_order_relaxed); }
		for (size_t c = 0; c < 2; ++c) { const auto& y = sounding ? live[c] : pre.tone[c]; const double sr = sounding ? v.base : Preview::rate; wave[c] = waveOf(y, sr, { bx + 6 + (float) c * (bw - half), topY + 14, half - 12, 68 }); bars[c] = barsOf(y, sr); } repaint();
	}
	static void box(G& g, float x, float y, float w, float h, const char* name) { g.setColour(strongGrid); g.drawRect(x, y, w, h, 1.0f); text(g, name, x + 6, y + 11, bahn(10.5f, true), marker, 1); }
	void cell(G& g, int m) const
	{
		const auto r = cellOf(m); const bool on = s.model == m; bool heard = false; for (const auto& w : v.voice) heard = heard || (w.model == m && w.amp > .02); g.setColour(on ? phosphor : phosphor.withAlpha(.07f)); g.fillRoundedRectangle(r, 3); if (! on) { g.setColour(heard ? marker : strongGrid); g.drawRoundedRectangle(r, 3, 1); } g.setColour(on ? glass : kBank[m / 8]); g.fillRect(r.getX() + 3, r.getY() + 4, 2.0f, 6.0f); text(g, kInfo[m].cell, r.getX() + 8, r.getY() + 9, bahn(9.5f, true), on ? glass : phosphor, 1);
		if (m < pre.thumbs) { g.setColour(on ? glass : dimGreen); g.strokePath(pre.thumb[(size_t) m], juce::PathStrokeType(1.1f), juce::AffineTransform::scale(45, 15).translated(r.getX() + 6, r.getY() + 15)); }
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const auto& n = v.voice[(size_t) v.newest]; const int note = sounding ? n.note : 48; int count = 0; for (const auto& w : v.voice) count += w.amp > .01; for (int i = 0; i < kModels; ++i) cell(g, i);
		text(g, "strike scope", 70, 81, bahn(14, true), phosphor, 1); text(g, noteName(note) + "   " + S(440 * std::exp2((note + s.transp + s.fine / 100 - 69) / 12), 1) + " Hz   " + S(count) + (count == 1 ? " note" : " notes"), 600, 81, bahn(11.5f), phosphor, -1);
		// le due uscite
		const double x = sounding ? n.aux : s.aux; for (int c = 0; c < 2; ++c) { const float a = (.25f + .75f * (float) (c ? x : 1 - x)) * (sounding ? 1 : .7f), left = bx + (float) c * (bw - half); box(g, left, topY, half, waveH, c ? "aux" : "out"); g.setColour(phosphor.withAlpha(.2f * a)); for (int b = 0; b < kBars; ++b) { const float h = bars[(size_t) c][(size_t) b] * 78, w = (half - 8) / kBars; g.fillRect(left + 4 + (float) b * w, topY + 86 - h, w - .6f, h); } g.setColour((c ? colR : colL).withAlpha(a)); g.strokePath(wave[(size_t) c], juce::PathStrokeType(1.9f, juce::PathStrokeType::curved)); }
		g.setColour(strongGrid); g.fillRect(crossX(0), crossY - 1, bw - 68, 2.0f); text(g, "out", bx + 9, crossY, bahn(11, true), colL, 0); text(g, "aux", bx + bw - 10, crossY, bahn(11, true), colR, 0); if (sounding) { g.setColour(kNow); circ(g, crossX(x), crossY, 3); } node(g, crossX(s.aux), crossY);
		// il colpo
		box(g, bx, gy, bw, gh, ""); text(g, s.hold ? "gate: hold" : "gate: ping", bx + bw - 6, gy + 11, bahn(10.5f, true), marker, -1); for (int k = 0; k < 4; ++k) { g.setColour(strongGrid.withMultipliedAlpha(.5f)); g.fillRect(timeX(k * .5), gy + 4, 1.0f, gh - 8); text(g, S(k * .5, k % 2) + " s", timeX(k * .5) + 3, gy + gh - 7, bahn(9), dimGreen, 1); }
		juce::Path e; e.startNewSubPath(timeX(0), mid); for (int i = 0; i < Preview::kBins; ++i) e.lineTo(timeX((i + .5) * kSpan / Preview::kBins), mid - 72 * std::sqrt(pre.env[(size_t) i] / pre.top)); auto area = e; area.lineTo(timeX(kSpan), mid); area.closeSubPath(); g.setColour(phosphor.withAlpha(.14f)); g.fillPath(area); g.setColour(phosphor); g.strokePath(e, juce::PathStrokeType(1.8f)); g.setColour(strongGrid); g.fillRect(bx + 4, mid, bw - 8, 1.0f);
		static constexpr const char* tag[] { "FM", "T", "M" }; for (int k = 0; k < 3; ++k) { const double a = amount(k), d = sounding ? n.ring : s.ring; juce::Path q; for (int j = 0; j <= 120; ++j) { const double t = kSpan * j * j / 14400.0, y = cexmv::innerEnv(d, t); const juce::Point<float> z { timeX(t), mid - (float) (a * std::abs(a) * (k ? y : y * y)) * reachY }; j ? q.lineTo(z) : q.startNewSubPath(z); } g.setColour(kEnvInk[k]); if (std::abs(a) > .005) g.strokePath(q, juce::PathStrokeType(1.8f)); circ(g, dotX(k), mid - (float) a * reachY, 5); text(g, tag[k], dotX(k), gy + gh - 7, bahn(9.5f, true), kEnvInk[k], 0); }
		node(g, decayX(s.ring), gy + gh - 24); const bool flip = s.ring > .8; text(g, "decay", decayX(s.ring) + (flip ? -14.0f : 14.0f), gy + gh - 24, bahn(10.5f, true), marker, flip ? -1 : 1); if (sounding && n.age < kSpan) { g.setColour(kNow); g.fillRect(timeX(n.age), gy + 16, 1.5f, mid - gy - 16); }
	}
};

// ---------------------------------------------------------------- montaggio
MacroVoiceEditor::MacroVoiceEditor(MacroVoiceProcessor& p) : Panel(p, { { "Model", "model" }, { "Harmon", "harmonics" }, { "Timbre", "timbre" }, { "Morph", "morph" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "FM env", "fmenv", .5 }, { "Decay", "decay" }, { "Colour", "colour" }, { "Out/Aux", "aux" }, { "Level", "level" } }, "back to strike"), macro(p)
{
	face = std::make_unique<Plate>(); preview = std::make_unique<Preview>(); scope = std::make_unique<Scope>(*this); assemble(*face, *scope, false, { 607, 430 });
	const auto say = [this](std::function<S()> s, float x, float y, float w, int just, float px, bool bright = false) { auto* n = notes.add(new Note(std::move(s), just, px, bright)); put(*n, x, y, w, 16); };
	push("<", 44, 430, 28, 26, [this] { step(-1); }); push(">", 330, 430, 28, 26, [this] { step(1); }); push("Scatter", 362, 430, 72, 26, [this] { scatter(); }); say([this] { const int m = choice("model"); return S(m + 1) + S::fromUTF8(" \xc2\xb7 ") + kInfo[m].name; }, 86, 435, 160, 1, 14, true); say([this] { return S(juce::StringArray { "pitched", "noise, drums", "bank 2" }[choice("model") / 8]); }, 248, 435, 70, -1, 11);
	dial("harmonics", 112, 506, 24, 74); dial("timbre", 239, 506, 24, 74); dial("morph", 366, 506, 24, 74); say([this] { return S(kInfo[choice("model")].harmonics); }, 57, 581, 110, 0, 12); say([this] { return S(kInfo[choice("model")].timbre); }, 184, 581, 110, 0, 12); say([this] { return S(kInfo[choice("model")].morph); }, 311, 581, 110, 0, 12);
	dial("model", 84, 626, 15, 50); say([] { return S("envelope"); }, 116, 612, 68, 0, 11); say([] { return S("amounts"); }, 116, 625, 68, 0, 11); dial("fmenv", 220, 626, 15, 54); dial("timbreenv", 295, 626, 15, 54); dial("morphenv", 370, 626, 15, 54);
	row("voices", { "1", "2", "4", "8" }, 460, 430, 30, 28, 24, 12.5f); dial("decay", 486, 494); dial("colour", 553, 494); dial("velo", 486, 600); push("Ping", 526, 578, 54, 24, [this] { setTo(param("hold"), 0); }, [this] { return choice("hold") == 0; }); push("Hold", 526, 606, 54, 24, [this] { setTo(param("hold"), 1); }, [this] { return choice("hold") == 1; }); say([this] { return S(choice("hold") ? "while held" : "rings by itself"); }, 518, 634, 69, 0, 10);
	int i = 0; for (const char* q : { "transp", "fine", "glide", "bend" }) dial(q, 631 + 64.5f * (float) i++, 494); dial("aux", 631, 600); dial("level", 695.5f, 600); finish();
}
MacroVoiceEditor::~MacroVoiceEditor() = default;
void MacroVoiceEditor::advance(bool visible) { for (auto* n : notes) n->refresh(); if (visible) scope->advance(); }
S MacroVoiceEditor::label(const S& id) const { return id == "fmenv" ? "FM" : id == "timbreenv" ? "Timbre" : id == "morphenv" ? "Morph" : ""; }
S MacroVoiceEditor::shown(const S& id) const { return id == "model" ? S(choice("model") + 1) : S(); }
void MacroVoiceEditor::step(int d) { setTo(param("model"), (float) ((choice("model") + d + kModels) % kModels)); }
void MacroVoiceEditor::scatter() { auto& q = juce::Random::getSystemRandom(); for (const char* id : { "harmonics", "timbre", "morph" }) setTo(param(id), q.nextFloat()); }
