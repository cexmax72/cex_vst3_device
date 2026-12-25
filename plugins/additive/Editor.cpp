#include "Editor.h"
using namespace cex::panel;
using namespace cex::modp;
using namespace cex::inst;
using cexadd::N;

namespace {
const C violet = rgb(0xb9a2ff);
constexpr float bx = 70, bw = 530.0f / N, by = 104, bh = 180, mx = 88, mw = 494, my = 314, kSpan = 48;      // le barre e la riga di Morph
float height(float v) { return clip01(1 + dbOf(v) / kSpan); }
float levelAt(float h) { return h < .01f ? 0 : std::pow(10.0f, (juce::jmin(h, 1.0f) - 1) * kSpan / 20); }
}

struct AdditiveEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override { cex::inst::Panel::plate(g, "ADDITIVE", "32 harmonics to draw, with their own modulators"); cex::panel::frame(g, 36, 414, 198, 280, "SPECTRUM"); cex::panel::frame(g, 244, 414, 198, 280, S::fromUTF8("SHAPE \xc2\xb7 MOTION")); text(g, "draw", 112, 520, bahn(11), ivory, 1); text(g, "or drop a WAV", 139, 624, bahn(9.5f), ivory); text(g, "root", 199, 624, bahn(11), ivory); }
};
struct AdditiveEditor::Root : juce::Component { S t; Root() { setInterceptsMouseClicks(false, false); } void set(const S& s) { if (s != t) { t = s; repaint(); } } void paint(G& g) override { const auto r = getLocalBounds().toFloat(); lcd(g, r); text(g, t.isEmpty() ? S("-") : t, r.getCentreX(), r.getCentreY() + .5f, bahn(12.5f), phosphor); } };

// ---------------------------------------------------------------- i due spettri, le armoniche che suonano, Morph, l'onda e le frequenze vere
struct AdditiveEditor::Spectrum : juce::Component, juce::SettableTooltipClient
{
	AdditiveProcessor& p; AdditiveEditor& ed; juce::ParameterAttachment morph; AdditiveProcessor::View v; cexadd::Settings s; int over = 0, last = -1; float lastV = 0; enum { none, bars, ring } grab = none;
	Spectrum(AdditiveEditor& e) : p(e.add), ed(e), morph(e.param("morph"), [](float) {}), s(p.settings()) { setTitle("Harmonics"); setTooltip("Drag across the bars to draw the spectrum; drag the ring to move Morph"); setOpaque(true); }
	int slot() const { return ed.choice("edit"); }
	static juce::Point<float> to(const juce::MouseEvent& e) { return e.position + juce::Point<float>(48, 66); }
	int spot(juce::Point<float> q) const { return q.getDistanceFrom({ mx + (float) s.morph * mw, my }) < 15 ? ring : q.x >= bx && q.x < bx + bw * N && q.y > by - 8 && q.y < by + bh + 4 ? bars : none; }
	void mouseMove(const juce::MouseEvent& e) override { const auto q = to(e); const int k = spot(q); setMouseCursor(k == bars ? juce::MouseCursor::CrosshairCursor : k == ring ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); if (k == bars) over = (int) ((q.x - bx) / bw); }
	void draw(juce::Point<float> q)
	{
		const int k = juce::jlimit(0, N - 1, (int) std::floor((q.x - bx) / bw)); const float z = levelAt((by + bh - q.y) / bh); if (last >= 0 && last != k) for (int j = juce::jmin(k, last) + 1; j < juce::jmax(k, last); ++j) p.setLevel(slot(), j, lastV + (z - lastV) * (float) (j - last) / (float) (k - last)); p.setLevel(slot(), k, z); last = over = k; lastV = z; repaint();
	}
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const auto q = to(e); const int k = spot(q); if (k == ring) { grab = ring; morph.beginGesture(); } else if (k == bars) { grab = bars; last = -1; draw(q); } }
	void mouseDrag(const juce::MouseEvent& e) override { const auto q = to(e); if (grab == bars) draw(q); else if (grab == ring) morph.setValueAsPartOfGesture(clip01((q.x - mx) / mw)); }
	void mouseUp(const juce::MouseEvent&) override { if (grab == ring) morph.endGesture(); else if (grab == bars) p.changed(); grab = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (spot(to(e)) == ring) morph.setValueAsCompleteGesture(0); }
	void advance() { s = p.settings(); v = p.getView(); repaint(); }
	void paint(G& g) override
	{
		g.fillAll(glass); g.setOrigin(-48, -66); const int a = slot(), b = 1 - a; const C ca = a ? violet : phosphor, cb = a ? phosphor : violet; const auto w = p.spectra(); const auto at = [&](int z, int k) { return w[(size_t) (z * N + k)]; };
		const auto& nv = v.voice[(size_t) v.newest]; const bool live = v.sounding && nv.amp > .0005; const double sr = p.getSampleRate() > 0 ? p.getSampleRate() : 48000; const auto now = live ? v.now : cexadd::still(w, s, 440 * std::exp2((60 + s.transp - 69) / 12), sr); const double count = juce::jlimit(1.0, 32.0, s.partials + (live ? 31 * v.sum[cexadd::dPartials] : 0));
		text(g, S("spectrum ") + (a ? "B" : "A"), bx, 81, bahn(14, true), ca, 1); text(g, "drag across the bars to draw", bx + 92, 82, bahn(11), dimGreen, 1); { const float z = at(a, over); text(g, "harmonic " + S(over + 1) + "   " + (z > 0 ? S(dbOf(z), 1) + " dB" : S("off")), bx + bw * N, 81, bahn(12), phosphor, -1); }
		for (int i = 0; i <= 4; ++i) { const float y = by + (float) i * bh / 4; g.setColour(fineGrid); g.fillRect(bx, y, bw * N, 1.0f); text(g, S(-12 * i), bx - 4, y, bahn(9.5f), dimGreen, -1); }
		for (int k = 0; k < N; ++k) {
			const float x = bx + (float) k * bw, h = height(at(a, k)) * bh, o = height(at(b, k)) * bh, n = height(now.level[(size_t) k]) * bh; const bool dead = k >= std::ceil(count) || now.freq[(size_t) k] > .45 * sr; g.setColour(dead ? faint.withAlpha(.25f) : ca.withAlpha(.55f)); g.fillRect(x + 1.5f, by + bh - h, bw - 3, h); g.setColour(cb); g.fillRect(x + 1.5f, by + bh - o - 1, bw - 3, 2.0f);
			if (live && n > 0) { g.setColour(juce::Colours::white.withAlpha(juce::jlimit(.25f, 1.0f, (float) nv.amp * 2))); g.fillRect(x + bw / 2 - 1.5f, by + bh - n, 3.0f, n); circ(g, x + bw / 2, by + bh - n, 3); } const bool big = k % 8 == 0 || k == N - 1; text(g, S(k + 1), x + bw / 2, by + bh + 10, bahn(big ? 11.0f : 9.0f), big || k == over ? marker : dimGreen);
		}
		// Morph: la fascia dei collegamenti, le voci, il punto
		text(g, "A", bx - 2, my, bahn(12.5f, true), phosphor); text(g, "B", bx + bw * N + 1, my, bahn(12.5f, true), violet); g.setColour(strongGrid); g.fillRect(mx, my - 1, mw, 2.0f);
		double lo = s.morph, hi = s.morph; for (const auto& l : s.mod.link) if (l.src >= 0 && l.dst == cexadd::dMorph) { const auto z = reach(l, s.mod); lo += z.getStart(); hi += z.getEnd(); } lo = juce::jmax(0.0, lo); hi = juce::jmin(1.0, hi); if (hi - lo > .002) { g.setColour(tint(cexmod::kA1).withAlpha(.3f)); g.fillRect(mx + (float) lo * mw, my - 3, (float) (hi - lo) * mw, 6.0f); }
		for (int i = 0; i < cexmod::kVoices; ++i) if (const auto& q = v.voice[(size_t) i]; q.amp > .001) { g.setColour(voiceTint(i).withAlpha(juce::jlimit(.15f, 1.0f, (float) q.amp * 1.5f))); g.fillRect(mx + (float) q.morph * mw - 1.2f, my - 9, 2.5f, 18.0f); } node(g, mx + (float) s.morph * mw, my);
		// l'onda: due periodi, con le armoniche in fase come all'inizio della nota
		const C dim = live ? phosphor : phosphor.withAlpha(.5f); text(g, "wave", bx, 337, bahn(10.5f), dimGreen, 1); { float s2 = 0, s1 = 0; for (const float z : now.level) { s2 += z * z; s1 += z; } const float k0 = 1 / (juce::jmax(std::sqrt(s2), s1 / 2, .25f) * 1.5f); juce::Path q; for (int i = 0; i <= 160; ++i) { float y = 0; for (int k = 0; k < N; ++k) if (now.level[(size_t) k] > 0) y += now.level[(size_t) k] * sine[(size_t) ((i * (k + 1)) % 80)]; const float px = 102 + (float) i * 118 / 160, py = 354 - y * k0 * 21; i ? q.lineTo(px, py) : q.startNewSubPath(px, py); } g.setColour(dim); g.strokePath(q, juce::PathStrokeType(1.6f)); }
		// le frequenze vere, con Stretch, Drift e il lato
		const float x0 = 240, wd = 360, base = 370; const auto X = [&](double f) { return x0 + (float) (std::log(f / 20) / std::log(1000.0)) * wd; }; for (const auto& [f, t] : { std::pair<double, const char*> { 100, "100" }, { 1000, "1k" }, { 10000, "10k" } }) { g.setColour(strongGrid); g.fillRect(X(f), 332.0f, 1.0f, 38.0f); text(g, t, X(f) + 3, 336, bahn(9.5f), dimGreen, 1); } g.setColour(strongGrid); g.fillRect(x0, base, wd, 1.0f);
		const float side = (float) juce::jlimit(0.0, 1.0, s.width + (live ? v.sum[cexadd::dWidth] : 0)); for (int k = 0; k < N; ++k) if (const float f = now.freq[(size_t) k], h = height(now.level[(size_t) k]) * 36; h > 0 && f > 20 && f < 20000) { g.setColour((k == 0 ? marker : phosphor.interpolatedWith(k % 2 ? colR : colL, side)).withAlpha(live ? 1.0f : .5f)); g.fillRect(X(f) - .8f, base - h, 1.8f, h); }
		text(g, "left", x0, 378, bahn(9.5f), colL, 1); text(g, "right", x0 + wd, 378, bahn(9.5f), colR, -1); text(g, "Hz, note " + noteName(live ? nv.note : 60), x0 + wd / 2, 378, bahn(9.5f), dimGreen);
	}
	const std::array<float, 80> sine = [] { std::array<float, 80> t {}; for (size_t i = 0; i < 80; ++i) t[i] = std::sin((float) i / 80 * 2 * kPi); return t; }();
};

// ---------------------------------------------------------------- montaggio
AdditiveEditor::AdditiveEditor(AdditiveProcessor& p) : Panel(p, { { "Morph", "morph" }, { "Tilt", "tilt" }, { "Odd/Ev", "oddeven" }, { "Stretch", "stretch" }, { "Partials", "partials" }, { "Damp", "damp" }, { "Width", "width" }, { "Drift", "drift" }, { "Pitch", "transp", cexmod::kPitchSpan / 48, true }, { "Level", "level" } }, "back to spectrum"), add(p)
{
	face = std::make_unique<Plate>(); spectrum = std::make_unique<Spectrum>(*this); assemble(*face, *spectrum); root = std::make_unique<Root>(); put(*root, 172, 588, 54, 22);
	int i = 0; for (const char* s : { "Saw", "Sqr", "Tri", "Organ", "Bell" }) { push(s, 44 + 37 * (float) i, 430, 35, 24, [this, i] { add.shape(choice("edit"), i); }, nullptr, i == 3 ? 10.0f : 11.5f); ++i; } push("Rand", 112, 472, 54, 24, [this] { add.shape(choice("edit"), 5); }); push("Clear", 169, 472, 54, 24, [this] { add.shape(choice("edit"), 6); });
	row("edit", { "A", "B" }, 141, 508, 27, 25, 24, 11.5f); i = 0; for (const char* s : { "A>B", "B>A" }) { copyKey[i] = &push(s, 195, 508, 31, 24, [this, i] { add.copy(i); }, nullptr, 11); ++i; } push("Load", 112, 586, 54, 26, [this] { choose(); });
	dial("morph", 68, 494); dial("partials", 68, 600); dial("tilt", 276, 494); dial("oddeven", 343, 494); dial("stretch", 410, 494); dial("damp", 276, 600); dial("width", 343, 600); dial("drift", 410, 600); dial("octave", 631, 600); dial("velo", 695.5f, 600); dial("level", 760, 600);
	static const char* const six[] { "tilt", "oddeven", "stretch", "damp", "width", "drift" }; push("Set the six to zero", 252, 430, 182, 24, [this] { for (const char* s : six) setTo(param(s), 0); }, [this] { for (const char* s : six) if (std::abs(proc.apvts.getRawParameterValue(s)->load()) > 1e-4f) return false; return true; });
	finish();
}
AdditiveEditor::~AdditiveEditor() = default;
void AdditiveEditor::advance(bool visible) { const int e = choice("edit"); for (int i = 0; i < 2; ++i) copyKey[i]->setVisible(i == e); root->set(add.root(e)); if (visible) spectrum->advance(); }

// ---------------------------------------------------------------- file
void AdditiveEditor::choose() { chooser = std::make_unique<juce::FileChooser>("Load a sound with one clear note", juce::File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) { if (c.getResult().existsAsFile()) open(c.getResult()); }); }
void AdditiveEditor::open(const juce::File& f) { if (const auto why = add.load(f, choice("edit")); why.isNotEmpty()) juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Cex Additive", why + ": " + f.getFileName(), this); }
void AdditiveEditor::fileDragEnter(const juce::StringArray&, int, int) { spectrum->setAlpha(.6f); }
void AdditiveEditor::fileDragExit(const juce::StringArray&) { spectrum->setAlpha(1); }
void AdditiveEditor::filesDropped(const juce::StringArray& f, int, int) { spectrum->setAlpha(1); if (! f.isEmpty()) open(juce::File(f[0])); }
