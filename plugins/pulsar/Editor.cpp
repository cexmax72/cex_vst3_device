#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexpls::kLog;

namespace {
constexpr float px = 70, pw = 530, step8 = pw / 8, kx = 130, kStepX = 58.75f, kw = 54.75f, kh = 26, waveY = 320, envY = 351, maskX = 130, maskY = 276, maskW = 470;      // otto impulsi, i tasti di onde e inviluppi, la maschera
constexpr int kShow = 8; constexpr const char *kWave[] { "Sine", "Tri", "Saw", "Sqr", "Sinc", "Fold", "Noise", "User" }, *kEnv[] { "Rect", "Gauss", "Decay", "Attack", "Tri", "FOF" };
const C kTint[] { phosphor, colR, colL };
float lineY(int i) { return 119 + 48 * (float) i; }
S hertzText(double f) { return f < 999.5 ? S(juce::roundToInt(f)) + " Hz" : S(f / 1000, 2) + " kHz"; }
}

struct PulsarEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "PULSAR", "trains of tiny sounds, three formants"); cex::panel::frame(g, 36, 414, 198, 280, "PULSE"); cex::panel::frame(g, 244, 414, 198, 280, "FORMANTS"); for (int i = 0; i < 3; ++i) { g.setColour(kTint[i]); g.fillRect(257 + 36 * i, 455, 23, 2); } }
};

struct PulsarEditor::Note : juce::Component { Note() { setInterceptsMouseClicks(false, false); } void paint(G& g) override { text(g, "repeats the last 16", 0, 8, bahn(9.5f), ivory, 1); } };

// ---------------------------------------------------------------- otto impulsi dei tre treni, la maschera, onde e inviluppi
struct PulsarEditor::Scope : juce::Component, juce::SettableTooltipClient
{
	enum What { none, handle, burst, rest }; enum Hit { hNone, hWave = 10, hEnv = 20, hLoad = 30, hForm = 40, hCell = 50 };
	PulsarProcessor& p; PulsarEditor& ed; PulsarProcessor::View v; cexpls::Settings s; cexpls::Train t; std::shared_ptr<const PulsarProcessor::Drawn> user; bool live = false, was = false; int ticks = 0, note = 60, newest = -1; long long first = 0; double origin = 0, period = 1, ratio = 1, lastNow = 0; What grab = none; std::unique_ptr<juce::ParameterAttachment> held;
	Scope(PulsarEditor& e) : p(e.pulsar), ed(e), s(p.settings()) { setTitle("Pulse trains"); setTooltip("Drag the ring to set Cycles, the edges of the mask to set Burst and Rest; click a formant, a wave or an envelope to choose it"); setOpaque(true); advance(); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	int cells() const { return juce::jmax(16, s.burst + s.rest); } float cell(float i) const { return maskX + maskW / (float) cells() * i; }
	const cexpls::Pulse* at(int i, long long n) const { if (n < 0) return nullptr; const auto& q = t.log[(size_t) i][(size_t) (n % kLog)]; return q.n == n ? &q : nullptr; }
	double zoom(double d) const { return s.rhythm ? juce::jmax(d, juce::jmin(.8, d * 8)) : d; }      // in Rhythm gli impulsi sono corti: si disegnano piu' lunghi
	double lengthOf(int i) const { for (long long n = first; n < first + kShow; ++n) if (const auto* q = at(i, n)) return q->len / period; return 0; }
	juce::Point<float> ring() const { return { px + (float) juce::jlimit(0.0, 8.0, zoom(lengthOf(ed.sel))) * step8, lineY(ed.sel) + 14 }; }
	What grip(juce::Point<float> q) const { if (q.getDistanceFrom(ring()) < 11) return handle; if (q.y > maskY - 6 && q.y < maskY + 28) { if (s.rest > 0 && std::abs(q.x - cell((float) (s.burst + s.rest))) < 7) return rest; if (std::abs(q.x - cell((float) s.burst)) < 7) return burst; } return none; }
	int hit(juce::Point<float> q) const
	{
		for (int i = 0; i < 8; ++i) if (key(i, waveY).contains(q)) return hWave + i; for (int i = 0; i < 6; ++i) if (key(i, envY).contains(q)) return hEnv + i; if (loadKey().contains(q)) return hLoad; for (int i = 0; i < 3; ++i) if (juce::Rectangle<float>(px + pw - 76, lineY(i) - 25, 76, 16).contains(q)) return hForm + i;
		if (q.y >= maskY && q.y <= maskY + 18 && q.x >= maskX) { const int k = (int) ((q.x - maskX) / (maskW / (float) cells())); if (k >= s.burst && k < juce::jmin(cells(), s.burst + 16)) return hCell + k; } return hNone;
	}
	static juce::Rectangle<float> key(int i, float y) { return { kx + kStepX * (float) i, y, kw, kh }; } static juce::Rectangle<float> loadKey() { return key(6, envY).withWidth(kStepX + kw); }
	void mouseMove(const juce::MouseEvent& e) override { const auto q = to(e); setMouseCursor(grip(q) != none ? juce::MouseCursor::LeftRightResizeCursor : hit(q) != hNone ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isPopupMenu()) return; const auto q = to(e); s = p.settings(); grab = grip(q);
		if (grab != none) { held = std::make_unique<juce::ParameterAttachment>(ed.param(grab == handle ? "cycles" : grab == burst ? "burst" : "rest"), [](float) {}); held->beginGesture(); ratio = std::pow(128, live ? v.sum[cexpls::dCycles] : 0); return; }
		const int h = hit(q); if (h == hNone) return; if (h >= hCell) setTo(ed.param("rest"), (float) (h - hCell + 1 - s.burst)); else if (h >= hForm) ed.sel = h - hForm; else if (h == hLoad) ed.choose(); else if (h >= hEnv) setTo(ed.param("envelope"), (float) (h - hEnv)); else { setTo(ed.param("wave"), (float) (h - hWave)); if (h == hWave + cexpls::kUser && p.wavName().isEmpty()) ed.choose(); } s = p.settings(); repaint();
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (held == nullptr) return; const auto q = to(e); s = p.settings();
		if (grab == handle) { double d = juce::jmax(0.0, (double) (q.x - px) / step8); if (s.rhythm && d < 6.4) d = juce::jmin(d / 8, .8); const double cyc = d * period / t.sr * t.hz[(size_t) ed.sel]; held->setValueAsPartOfGesture((float) juce::jlimit(.5, 64.0, cyc / ratio)); return; }
		const int k = juce::roundToInt((q.x - maskX) / (maskW / (float) cells())); held->setValueAsPartOfGesture((float) (grab == burst ? juce::jlimit(1, 16, k) : juce::jlimit(0, 16, k - s.burst)));
	}
	void mouseUp(const juce::MouseEvent&) override { if (held) held->endGesture(); held = nullptr; grab = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { switch (grip(to(e))) { case handle: setTo(ed.param("cycles"), 2); break; case burst: setTo(ed.param("burst"), 4); break; case rest: setTo(ed.param("rest"), 0); break; default: break; } }
	void advance()
	{
		s = p.settings(); v = p.getView(); user = p.userWave(); const auto& q = v.voice[(size_t) v.newest]; live = v.sounding && q.amp > .0005 && v.now.n > 0;
		if (! live) { note = 60; t = cexpls::Synth::sketch(s, note, 48000, 2); first = 0; }
		else if (s.rhythm || ticks % 10 == 0 || ! was || v.newest != newest || v.now.now < lastNow || grab == handle) {      // in Tone gli impulsi sono centinaia al secondo: si fermano quattro volte al secondo
			t = v.now; note = q.note; const long long n = t.n - 9, c = juce::jmax(1, s.burst + s.rest); first = s.rhythm ? t.n / kShow * kShow : n < 0 ? 0 : t.n - n / c * c > kLog - 4 ? n : n / c * c;
		}
		lastNow = v.now.now; newest = v.newest; was = live; ++ticks; period = t.sr / juce::jmax(t.rate, .01); if (const auto *a = at(1, first), *b = at(1, first + kShow - 1); a && b && ! s.rhythm) period = juce::jmax(1.0, (b->at - a->at) / (kShow - 1)); if (const auto* a = at(1, first)) origin = a->at; repaint();
	}
	float wave(double x) const { x -= std::floor(x); const auto k = juce::jmin(cexpls::N - 1, (int) (x * cexpls::N)); const float* w = s.wave == cexpls::kUser && user ? user->data() : cexpls::shared().wave.data() + s.wave * cexpls::kBank + 4 * cexpls::M; return w[k]; }
	float envelope(double u, double len) const { const double pk = .5 + .45 * t.skew, x = u < pk ? .5 * u / pk : .5 + .5 * (u - pk) / (1 - pk), e = juce::jmin(u, 1 - u) * len / (6 * t.sr / 48000); return cexpls::shared().env[(size_t) (s.env * cexpls::M + juce::jlimit(0, cexpls::N, (int) (x * cexpls::N)))] * (float) (e < 1 ? juce::jmax(0.0, e * e * (3 - 2 * e)) : 1); }
	void pulse(G& g, int i, const cexpls::Pulse& q) const
	{
		const float x = px + (float) ((q.at - origin) / period) * step8, w = (float) zoom(q.len / period) * step8, y = lineY(i), am = 20 * std::sqrt(q.gain); if (x > px + pw || x + w < px) return; const double bd = .95 * t.warp; const int m = juce::jlimit(24, 300, (int) std::ceil(q.cycles * 10)); const float a = (1 - .75f * (float) s.channel * (float) (q.n & 1)) * (live ? 1.0f : .55f);
		juce::Path l, up, dn; for (int j = 0; j <= m; ++j) { const double u = (double) j / m; const juce::Point<float> z { x + (float) u * w, y - wave(q.cycles * (u + bd * u * (1 - u)) + 1e-6) * envelope(u, q.len) * am }; j ? l.lineTo(z) : l.startNewSubPath(z); }
		for (int j = 0; j <= 24; ++j) { const double u = (double) j / 24; const float z = envelope(u, q.len) * am, k = x + (float) u * w; if (j) { up.lineTo(k, y - z); dn.lineTo(k, y + z); } else { up.startNewSubPath(k, y - z); dn.startNewSubPath(k, y + z); } }
		g.setColour(kTint[i].withAlpha(a * .3f)); g.strokePath(up, juce::PathStrokeType(1)); g.strokePath(dn, juce::PathStrokeType(1)); g.setColour(kTint[i].withAlpha(a)); g.strokePath(l, juce::PathStrokeType(ed.sel == i ? 1.9f : 1.2f, juce::PathStrokeType::curved));
	}
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const double d = lengthOf(ed.sel); const auto ms = [this](double x) { x *= period / t.sr * 1000; return S(x, x < 100 ? 1 : 0) + " ms"; };
		const auto what = s.rhythm ? s.sync ? ed.param("div").getCurrentValueAsText() : S(t.rate, t.rate < 9.95 ? 1 : 0) + " Hz" : noteName(note); text(g, "train of " + what + ", eight pulses", px, 81, bahn(14, true), phosphor, 1); text(g, "period " + ms(1) + "   pulse " + ms(d) + "   " + S(juce::roundToInt(d * 100)) + "%", px + pw, 81, bahn(11.5f), phosphor, -1);
		g.setColour(fineGrid); for (int i = 0; i <= kShow; ++i) g.fillRect(px + step8 * (float) i, 96.0f, 1.0f, 144.0f);
		for (int i = 0; i < 3; ++i) {
			const float y = lineY(i); g.setColour(strongGrid); g.fillRect(px, y, pw, 1.0f); { juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<float>(px, y - 24, pw, 48).toNearestInt()); for (long long n = first - 4; n < first + kShow + 1; ++n) if (const auto* q = at(i, n); q && q->on) pulse(g, i, *q); }
			const auto name = S(i + 1) + "  " + hertzText(t.hz[(size_t) i]); const auto f = bahn(10.5f, true); g.setColour(glass.withAlpha(.75f)); g.fillRect(px + pw - 8 - juce::GlyphArrangement::getStringWidth(f, name), y - 24, juce::GlyphArrangement::getStringWidth(f, name) + 8, 14.0f); text(g, name, px + pw - 4, y - 17, f, kTint[i], -1);
		}
		{ const auto r = ring(); g.setColour(marker); g.fillRect(r.x - .8f, r.y - 36, 1.6f, 44.0f); node(g, r.x, r.y); }
		if (s.rhythm) { if (live) { const float x = px + (float) ((t.now - origin) / period) * step8; if (x >= px && x <= px + pw) { g.setColour(marker); g.fillRect(x - .8f, 96.0f, 1.6f, 144.0f); } } text(g, "pulses drawn longer, up to 8 times", px, 250, bahn(9.5f), dimGreen, 1); }
		// la maschera: accesa la casella dell'impulso di adesso
		text(g, "mask", px, 283, bahn(11), dimGreen, 1); text(g, "drag edges", px, 298, bahn(9), dimGreen, 1); const int n = cells(); const float cw = maskW / (float) n; const float rn = 1 - .8f * (float) juce::jlimit(0.0, 1.0, s.random + (live ? v.sum[cexpls::dRandom] : 0)); const bool two = s.channel > .01;
		for (int i = 0; i < n; ++i) { const float x = cell((float) i); g.setColour(strongGrid.withMultipliedAlpha(i < s.burst + s.rest ? 1.0f : .35f)); g.drawRect(x + 1, maskY, cw - 2, 18.0f, 1.0f); if (i < s.burst) { g.setColour((two ? (i % 2 ? colR : colL) : phosphor).withMultipliedAlpha((live && i == v.now.cell ? 1 : .5f) * (two ? .4f + .6f * (float) s.channel : 1))); g.fillRect(x + 2, maskY + 1, cw - 4, 16 * rn); } }
		g.setColour(marker); for (int k = 0; k < (s.rest > 0 ? 2 : 1); ++k) { const float x = cell((float) (s.burst + (k ? s.rest : 0))); g.fillRect(x - 1.2f, maskY - 4, 2.4f, 26.0f); circ(g, x, maskY + 22, 3.5f); } text(g, S(s.burst) + " on, " + S(s.rest) + " off", px + pw, maskY - 9, bahn(10), dimGreen, -1);
		// onde e inviluppi
		text(g, "wave", px, waveY + 13, bahn(11.5f), marker, 1); text(g, "envelope", px, envY + 13, bahn(11.5f), marker, 1); for (int i = 0; i < 8; ++i) draw(g, key(i, waveY), kWave[i], s.wave == i, waves[(size_t) i], i == 7 && user ? user->data() : nullptr); for (int i = 0; i < 6; ++i) draw(g, key(i, envY), kEnv[i], s.env == i, envs[(size_t) i], nullptr);
		{ const auto k = loadKey(); g.setColour(phosphor.withAlpha(.07f)); g.fillRoundedRectangle(k, 3); g.setColour(strongGrid); g.drawRoundedRectangle(k, 3, 1); const auto name = p.wavName(); text(g, name.isEmpty() ? S("Load or drop WAV") : name.substring(0, 16), k.getCentreX(), k.getCentreY() + .5f, bahn(11), phosphor); }
	}
	using Small = std::array<float, 21>;
	static void draw(G& g, juce::Rectangle<float> k, const char* name, bool lit, const Small& f, const float* table)
	{
		const C ink = lit ? glass : phosphor; g.setColour(lit ? phosphor : phosphor.withAlpha(.07f)); g.fillRoundedRectangle(k, 3); if (! lit) { g.setColour(strongGrid); g.drawRoundedRectangle(k, 3, 1); } text(g, name, k.getX() + 4, k.getCentreY() + .5f, bahn(10, true), ink, 1);
		juce::Path q; for (int j = 0; j < 21; ++j) { const float y = table ? juce::jlimit(-1.1f, 1.1f, table[j * 51] * .7f) : f[(size_t) j]; const juce::Point<float> z { k.getX() + 33.5f + (float) j * .88f, k.getCentreY() - y * 8 }; j ? q.lineTo(z) : q.startNewSubPath(z); } g.setColour(ink); g.strokePath(q, juce::PathStrokeType(1.2f, juce::PathStrokeType::curved));
	}
	const std::array<Small, 8> waves = [] { std::array<Small, 8> o; for (int w = 0; w < 8; ++w) for (int j = 0; j < 21; ++j) o[(size_t) w][(size_t) j] = juce::jlimit(-1.1f, 1.1f, cexpls::shared().wave[(size_t) (w * cexpls::kBank + 4 * cexpls::M + j * 51)] * .7f); return o; }();
	const std::array<Small, 6> envs = [] { std::array<Small, 6> o; for (int e = 0; e < 6; ++e) for (int j = 0; j < 21; ++j) o[(size_t) e][(size_t) j] = juce::jlimit(0.0f, 1.0f, (float) cexpls::envAt(e, j / 20.0)) * 1.8f - .9f; return o; }();
};

// ---------------------------------------------------------------- montaggio
PulsarEditor::PulsarEditor(PulsarProcessor& p) : Panel(p, { { "Shift", "shift" }, { "Spread", "spread" }, { "Vowel", "vowel" }, { "Cycles", "cycles" }, { "Overlap", "overlap" }, { "Bend", "warp" }, { "Rate", "rate" }, { "Random", "random" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to pulses"), pulsar(p)
{
	face = std::make_unique<Plate>(); scope = std::make_unique<Scope>(*this); assemble(*face, *scope);
	{ int i = 0; for (const auto& [n, x, w] : { std::tuple<const char*, float, float> { "Pulsaret", 44.f, 64.f }, { "Train", 111.f, 56.f }, { "Mask", 170.f, 56.f } }) { const int k = i++; push(n, x, 430, w, 24, [this, k] { page = k; }, [this, k] { return page == k; }); } }
	for (int k = 0; k < 3; ++k) push(S(k + 1), 252 + 36 * (float) k, 430, 33, 24, [this, k] { sel = k; }, [this, k] { return sel == k; }); push("Scatter", 366, 430, 68, 24, [this] { scatter(); });
	const auto toggle = [this](const char* id, const char* name, float x, float y, float w) { return &push(name, x, y, w, 24, [this, id] { setTo(param(id), choice(id) ? 0.0f : 1.0f); }, [this, id] { return choice(id) == 1; }); };
	trainKeys = { &push("Tone", 174, 574, 56, 24, [this] { setTo(param("train"), 0); }, [this] { return choice("train") == 0; }), &push("Rhythm", 174, 601, 56, 24, [this] { setTo(param("train"), 1); }, [this] { return choice("train") == 1; }), toggle("sync", "Sync", 174, 628, 56) }; note = std::make_unique<Note>(); put(*note, 108, 616, 118, 16); maskKeys = { toggle("freeze", "Freeze", 108, 586, 54), note.get() };
	dial("cycles", 68, 494); dial("overlap", 135, 494); dial("skew", 202, 494); dial("warp", 68, 600); dial("track", 135, 600); dial("tone", 202, 600);
	dial("rate", 68, 494); dial("div", 68, 494); dial("sweep", 135, 494); dial("time", 202, 494); dial("jitter", 68, 600); dial("detune", 135, 600);
	dial("burst", 68, 494); dial("rest", 135, 494); dial("random", 202, 494); dial("channel", 68, 600);
	for (const char* k : { "1", "2", "3" }) { dial((S("freq") + k).toRawUTF8(), 276, 494); dial((S("level") + k).toRawUTF8(), 343, 494); dial((S("pan") + k).toRawUTF8(), 410, 494); } dial("shift", 276, 600); dial("spread", 343, 600); dial("vowel", 410, 600);
	dial("velo", 631, 600); dial("level", 695.5f, 600); finish();
}
PulsarEditor::~PulsarEditor() = default;
void PulsarEditor::advance(bool visible) { for (auto* k : trainKeys) k->setVisible(page == 1); for (auto* k : maskKeys) k->setVisible(page == 2); if (visible) scope->advance(); }
bool PulsarEditor::acts(const S& id) const { if (id == "rate") return choice("train") == 1; if (id == "div") return choice("train") == 1; if (id == "time") return std::abs(proc.apvts.getRawParameterValue("sweep")->load()) >= .05f; return id != "track" || choice("train") == 0; }
bool PulsarEditor::onPage(const S& id) const
{
	static const juce::StringArray pages[] { { "cycles", "overlap", "skew", "warp", "track", "tone" }, { "sweep", "time", "jitter", "detune" }, { "burst", "rest", "random", "channel" } }; if (id == "rate" || id == "div") return page == 1 && (id == "div") == (choice("sync") == 1);
	for (int i = 0; i < 3; ++i) if (pages[i].contains(id)) return page == i; for (const char* f : { "freq", "level", "pan" }) if (id.startsWith(f) && id.getLastCharacter() >= '1' && id.getLastCharacter() <= '3') return id.getLastCharacter() == '1' + sel; return true;
}
S PulsarEditor::label(const S& id) const { return id == "rate" || id == "div" ? "Rate" : id == "time" ? "Time" : id == "warp" ? "Bend" : ""; }
// un timbro a caso, con le regole di Scatter del device
void PulsarEditor::scatter()
{
	auto& q = juce::Random::getSystemRandom(); const auto r = [&q](float a, float b) { return a + (b - a) * q.nextFloat(); }; const auto put2 = [this](const char* id, float v) { setTo(param(id), v); }; const auto maybe = [&q](float none, float v) { return q.nextFloat() < none ? 0.0f : v; };
	put2("freq1", std::exp2(r(7.5f, 10))); put2("freq2", std::exp2(r(9, 11.5f))); put2("freq3", std::exp2(r(10.5f, 13))); put2("level1", r(.6f, 1)); put2("level2", r(.2f, 1)); put2("level3", r(0, .8f)); put2("pan2", r(-.7f, .7f)); put2("pan3", r(-.7f, .7f)); put2("wave", (float) q.nextInt(7)); put2("envelope", (float) q.nextInt(6)); put2("cycles", std::exp2(r(-.5f, 4)));
	put2("skew", maybe(.6f, r(-.8f, .8f))); put2("warp", maybe(.6f, r(-.8f, .8f))); put2("vowel", maybe(.7f, r(.5f, 5))); put2("burst", (float) (1 + q.nextInt(8))); put2("rest", maybe(.65f, (float) (1 + q.nextInt(4)))); put2("random", maybe(.7f, r(0, .4f))); put2("channel", maybe(.5f, r(.2f, 1)));
}

// ---------------------------------------------------------------- file
void PulsarEditor::choose() { chooser = std::make_unique<juce::FileChooser>("Load a sound: one cycle of it becomes the User wave", juce::File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) { if (c.getResult().existsAsFile()) open(c.getResult()); }); }
void PulsarEditor::open(const juce::File& f) { if (pulsar.load(f)) setTo(param("wave"), (float) cexpls::kUser); else juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Cex Pulsar", "This file cannot be read, or it is silent: " + f.getFileName(), this); }
void PulsarEditor::fileDragEnter(const juce::StringArray&, int, int) { scope->setAlpha(.6f); }
void PulsarEditor::fileDragExit(const juce::StringArray&) { scope->setAlpha(1); }
void PulsarEditor::filesDropped(const juce::StringArray& f, int, int) { scope->setAlpha(1); if (! f.isEmpty()) open(juce::File(f[0])); }
