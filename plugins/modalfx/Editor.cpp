#include "Editor.h"
using namespace cex::panel;

namespace {
float posOf(double f) { return (float) (std::log(f / 20.0) / std::log(1000.0)); }
double hzAt(float u) { return 20.0 * std::pow(1000.0, (double) u); }
juce::String hzText(double f) { return f >= 10000 ? juce::String(f / 1000, 1) + " kHz" : f >= 1000 ? juce::String(f / 1000, 2) + " kHz" : f < 100 ? juce::String(f, 1) + " Hz" : juce::String(juce::roundToInt(f)) + " Hz"; }
juce::String secondsText(double t) { return t >= 60 ? juce::String("60+ s") : t >= 10 ? juce::String(juce::roundToInt(t)) + " s" : t >= 1 ? juce::String(t, 1) + " s" : juce::String(juce::roundToInt(t * 1000)) + " ms"; }
juce::String noteText(double n) { return juce::MidiMessage::getMidiNoteName(juce::jlimit(0, 127, juce::roundToInt(n)), true, true, 3); }
const std::array<std::pair<float, const char*>, 10> kScale { { { 20.f, "20" }, { 50.f, "50" }, { 100.f, "100" }, { 200.f, "200" }, { 500.f, "500" }, { 1000.f, "1k" }, { 2000.f, "2k" }, { 5000.f, "5k" }, { 10000.f, "10k" }, { 20000.f, "20k" } } };
C ringColour(float r) { return colR.interpolatedWith(colL, clip01(r)); }        // azzurro = breve, arancione = lungo
}

// ---------------------------------------------------------------- pannello fisso (tenuto in memoria come immagine)
struct ModalFxEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "MODALFX", "64 modes and 8 bowed guides"); bezel(g, 372);
		frame(g, 696, 66, 468, 360, "RESONATOR"); frame(g, 36, 456, 196, 232, "TUNING"); frame(g, 248, 456, 206, 232, "MOTION"); frame(g, 470, 456, 196, 232, "INPUT"); frame(g, 682, 456, 196, 232, "MIDI NOTES"); frame(g, 894, 456, 270, 232, "OUTPUT");
		int i = 0; for (const char* s : { "IN", "RES", "OUT" }) text(g, s, 912, 519.0f + 13.0f * (float) i++, bahn(11), ivory, 1);
	}
};

// ---------------------------------------------------------------- lo schermo: i modi alla loro frequenza, sopra lo spettro del suono
struct ModalFxEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	static constexpr float x0 = 48, w = 546, y0 = 22, h = 286; static constexpr int order = 13, size = 1 << order, points = 273;
	struct Mark { float x, level, ring; bool guide; };
	ModalFxProcessor& proc; juce::ParameterAttachment freq, damp; bool grab = false;
	juce::dsp::FFT fft { order }; juce::dsp::WindowingFunction<float> win { (size_t) size, juce::dsp::WindowingFunction<float>::hann, false };
	std::vector<float> work = std::vector<float>((size_t) size * 2); std::array<std::array<float, points>, 2> spec {}; int turn = 0;
	std::vector<Mark> marks; cexmodal::Settings s; double pitch = 36, rings = 1;

	Screen(ModalFxProcessor& p) : proc(p), freq(*p.apvts.getParameter("freq"), [](float) {}), damp(*p.apvts.getParameter("damping"), [](float) {}), s(p.settings())
	{
		setTitle("Modes"); setTooltip("Drag the marker: left and right for Freq, up and down for Damping"); setOpaque(true); for (auto& a : spec) a.fill(-100.0f);
	}
	static float xOf(double f) { return x0 + w * clip01(posOf(f)); }
	static float yOf(float db) { return y0 + h * clip01(-db / 60); }
	bool dampActs() const { return s.mode != cexmodal::Bowed; }
	juce::Point<float> marker() const { return { xOf(cexmodal::hzOf(pitch)), y0 + h * (1 - (float) s.damping) }; }
	void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(e.position.getDistanceFrom(marker()) < 16 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override { s = proc.settings(); if (! e.mods.isPopupMenu() && e.position.getDistanceFrom(marker()) < 16) { grab = true; freq.beginGesture(); damp.beginGesture(); } }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (! grab) return;
		if (! s.midi) freq.setValueAsPartOfGesture((float) juce::jlimit(24, 96, juce::roundToInt(69 + 12 * std::log2(hzAt((e.position.x - x0) / w) / 440))));
		if (dampActs()) damp.setValueAsPartOfGesture(clip01(1 - (e.position.y - y0) / h));
		s = proc.settings(); repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { if (grab) { grab = false; freq.endGesture(); damp.endGesture(); } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (e.position.getDistanceFrom(marker()) < 16) { damp.setValueAsCompleteGesture(.6f); if (! s.midi) freq.setValueAsCompleteGesture(36); } }

	void advance()
	{
		s = proc.settings(); analyse(turn ^= 1);
		// i modi come il motore li suona adesso: nota con Glide, Position con LFO, Damping con inviluppo
		pitch = s.midi && proc.playedNote() >= 0 ? proc.live(ModalFxProcessor::pitch) : s.freq + s.fine / 100; const int F = modal::factorFor(proc.rate()); const double base = proc.rate() / F;
		modal::Tuning t; t.hz = cexmodal::hzOf(pitch); t.geometry = s.geometry; t.bright = s.bright; t.baseDamping = s.damping; t.damping = juce::jlimit(0.0, 1.0, s.damping + s.envDamp * proc.live(ModalFxProcessor::inputLevel)); t.inharm = s.inharm; t.material = s.material; t.custom = &proc.customModes();
		const auto b = modal::tune(t, base); const bool bowed = s.mode != cexmodal::Modal, modes = s.mode != cexmodal::Bowed; const int n = modes ? b.n : juce::jmin(b.n, modal::kBowed);
		modal::Comb c(s.lfoAmt > 0 ? (double) proc.live(ModalFxProcessor::position) : s.position); std::vector<double> e((size_t) n); double top = 1e-12; marks.clear();
		for (size_t i = 0; i < e.size(); ++i) { e[i] = modes ? b.gain[i] * std::sqrt(b.q[i] * b.f[i]) : b.stock ? 1 : b.gain[i]; top = juce::jmax(top, e[i]); }
		for (size_t i = 0; i < e.size(); ++i) { const bool guide = bowed && i < modal::kBowed; const double r = modes ? modal::ringTime(b.f[i], b.q[i], base, F) : modal::guideTime(b.f[i], base, F); marks.push_back({ xOf(b.f[i] * base), (float) (e[i] / top * std::abs(c.next())), (float) (std::log(r / .03) / std::log(200.0)), guide }); }
		t.damping = s.damping; const auto q = modal::tune(t, base); rings = q.n == 0 ? 0 : modes ? modal::ringTime(q.f[0], q.q[0], base, F) : modal::guideTime(q.f[0], base, F);
		repaint();
	}
	// uno spettro a turno: coda e ingresso
	void analyse(int which)
	{
		std::fill(work.begin(), work.end(), 0.0f); proc.copyTap(which, work.data(), size); win.multiplyWithWindowingTable(work.data(), (size_t) size); fft.performFrequencyOnlyForwardTransform(work.data(), true);
		const double bin = proc.tapRate() / size; auto at = [this](double k) { const auto i = (size_t) juce::jlimit(0.0, size / 2 - 1.0, k); const float f = (float) (k - (double) i); return work[i] + (work[i + 1] - work[i]) * juce::jlimit(0.0f, 1.0f, f); };
		for (int i = 0; i < points; ++i) {
			const double a = hzAt(((float) i - .5f) / (points - 1)) / bin, z = hzAt(((float) i + .5f) / (points - 1)) / bin; float m = juce::jmax(at(a), at(z)); for (int k = (int) std::ceil(a); k <= (int) z && k < size / 2; ++k) m = juce::jmax(m, work[(size_t) k]);
			const float d = dbOf(m * 4 / size); auto& v = spec[(size_t) which][(size_t) i]; v = d > v ? d : juce::jmax(d, v - 3.0f);   // sale subito, scende di 60 dB al secondo
		}
	}
	void paint(G& g) override
	{
		g.fillAll(glass); const auto small = bahn(11);
		for (int d = 10; d < 20000; d *= 10) for (int i = 1; i < 10; ++i) { const int f = d * i; if (f <= 20 || f >= 20000) continue; g.setColour(i == 1 ? strongGrid : fineGrid); g.fillRect(xOf(f), y0, 1.0f, h); }
		for (int d = 0; d <= 60; d += 12) { g.setColour(fineGrid); g.fillRect(x0, yOf((float) -d), w, 1.0f); text(g, juce::String(-d), x0 - 8, yOf((float) -d), small, dimGreen, -1); }
		text(g, "dB", x0 - 8, y0 - 11, small, dimGreen, -1); text(g, "Hz", x0 - 8, y0 + h + 13, small, dimGreen, -1); for (const auto& [f, t] : kScale) text(g, t, xOf(f), y0 + h + 13, small, dimGreen, f < 21 ? 1 : f > 19999 ? -1 : 0);
		{
			juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(x0, y0, w, h).toNearestInt());
			for (const int q : { 1, 0 }) { juce::Path p; for (int i = 0; i < points; ++i) { const float x = x0 + w * (float) i / (points - 1), y = yOf(spec[(size_t) q][(size_t) i]); i ? p.lineTo(x, y) : p.startNewSubPath(x, y); } auto a = p; a.lineTo(x0 + w, y0 + h); a.lineTo(x0, y0 + h); a.closeSubPath(); g.setColour(phosphor.withAlpha(q ? .06f : .17f)); g.fillPath(a); g.setColour(phosphor.withAlpha(q ? .3f : .6f)); g.strokePath(p, juce::PathStrokeType(1.0f)); }
			for (const auto& m : marks) { const float y = yOf(dbOf(m.level)), t = m.guide ? 3.0f : 1.6f, r = m.guide ? 3.0f : 2.0f; if (y >= y0 + h) continue; const auto c = ringColour(m.ring); g.setColour(c.withAlpha(.75f)); g.fillRect(m.x - t / 2, y, t, y0 + h - y); g.setColour(c); circ(g, m.x, y, r); }
		}
		const auto m = marker(); dashed(g, m.x, y0, m.x, y0 + h, cex::panel::marker.withAlpha(.5f)); if (dampActs()) dashed(g, x0, m.y, x0 + w, m.y, cex::panel::marker.withAlpha(.5f)); node(g, m.x, m.y);
		const float ty = y0 - 11;                        // letture, sopra il grafico
		text(g, noteText(pitch) + "  " + hzText(cexmodal::hzOf(pitch)), x0 + 14, ty, bahn(14, true), cex::panel::marker, 1); text(g, "rings " + secondsText(rings), x0 + 140, ty, bahn(13), dimGreen, 1);
		for (int i = 0; i < 40; ++i) { g.setColour(ringColour((float) i / 39)); g.fillRect(x0 + w - 110 + (float) i * 2, ty - 2, 2.0f, 5.0f); } text(g, "short", x0 + w - 116, ty, small, dimGreen, -1); text(g, "long", x0 + w, ty, small, dimGreen, -1);
	}
};

// tracciati di LFO e ingresso, e livelli: un solo componente trasparente
struct ModalFxEditor::Traces : juce::Component
{
	ModalFxProcessor& proc; std::array<std::array<float, 160>, 2> past {}; size_t at = 0;
	Traces(ModalFxProcessor& p) : proc(p) { setInterceptsMouseClicks(false, false); }
	void advance() { past[0][at] = proc.live(ModalFxProcessor::position); past[1][at] = proc.live(ModalFxProcessor::inputLevel); at = (at + 1) % past[0].size(); repaint(); }
	void paint(G& g) override
	{
		const juce::Rectangle<float> r[] { { 80, 0, 112, 44 }, { 238, 0, 164, 44 } };        // quattro secondi
		for (size_t k = 0; k < 2; ++k) { lcd(g, r[k]); juce::Path p; const auto n = past[k].size(); for (size_t i = 0; i < n; ++i) { const float x = r[k].getX() + 3 + (r[k].getWidth() - 6) * (float) i / (float) (n - 1), y = r[k].getBottom() - 4 - clip01(past[k][(at + i) % n]) * 36; i ? p.lineTo(x, y) : p.startNewSubPath(x, y); } g.setColour(phosphor); g.strokePath(p, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved)); }
		for (int i = 0; i < 3; ++i) levelBar(g, 694, 40 + (float) i * 13, proc.peak(i), 8.2f, 25);
	}
};
// scritte che cambiano: accordatura e note
struct ModalFxEditor::Notes : juce::Component
{
	juce::String a, b, note; bool lit = false;
	Notes() { setInterceptsMouseClicks(false, false); }
	void say(const juce::String& x, const juce::String& y, const juce::String& n, bool l) { if (x != a || y != b || n != note || l != lit) { a = x; b = y; note = n; lit = l; repaint(); } }
	void paint(G& g) override { g.setFont(bahn(12)); g.setColour(faint); g.drawText(a, 0, 5, 168, 16, juce::Justification::centredLeft); g.drawText(b, 0, 21, 168, 16, juce::Justification::centredLeft); text(g, note, 810, 14, bahn(lit ? 14.0f : 12.0f, lit), lit ? phosphor : faint, -1); }
};
struct ModalFxEditor::Load : juce::Component, juce::SettableTooltipClient
{
	std::function<void()> go;
	Load() { setTitle("Load WAV"); setTooltip("Finds the modes of a sound for Custom. You can also drop a file on the window."); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) go(); }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat(), "Load WAV", false); }
};

// ---------------------------------------------------------------- manopole e tasti
struct ModalFxEditor::Dial : cex::panel::Dial
{
	ModalFxProcessor& proc; juce::String under; bool on = true;
	Dial(ModalFxProcessor& p, const char* i, float radius, float win) : cex::panel::Dial(*p.apvts.getParameter(i), i, radius), proc(p)
	{
		window = win; if (big) for (int n = 24; n <= 96; ++n) if (const int k = n % 12; k == 0) marks.push_back({ (float) (n - 24) / 72, noteText(n), 11, 2 }); else if (k == 2 || k == 4 || k == 5 || k == 7 || k == 9 || k == 11) marks.push_back({ (float) (n - 24) / 72, {}, 5, 1 });
	}
	juce::String name() const override { return id == "division" ? juce::String("Rate") : cex::panel::Dial::name(); }
	juce::String role() const override { return under; }
	bool active() const override { return on; }
	void refresh(const cexmodal::Settings& s, double hz)
	{
		bool a = true; juce::String t; const bool bowed = s.mode == cexmodal::Bowed;
		if (id == "geometry") a = s.material == modal::Morph; else if (id == "inharm") a = s.material != modal::Morph;
		else if (id == "bright" || id == "damping" || id == "envdamp" || id == "width") a = ! bowed;      // le guide non li usano
		else if (id == "blend") a = s.mode == cexmodal::Both; else if (id == "transp" || id == "glide") a = s.midi; else if (id == "rate" || id == "division") a = s.lfoAmt > 0;
		else if (id == "freq") { a = ! s.midi || proc.playedNote() < 0; t = a ? hzText(hz) : juce::String("from MIDI"); }
		if (a != on || t != under) { on = a; under = t; repaint(); }
	}
};
struct ModalFxEditor::Key : cex::panel::Key
{
	Key(ModalFxProcessor& p, const char* i, float v, bool tog, const juce::String& t) : cex::panel::Key(*p.apvts.getParameter(i), i, v, tog, t) {}
};

// ---------------------------------------------------------------- montaggio
ModalFxEditor::ModalFxEditor(ModalFxProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p); put(*screen, 48, 66, 616, 340);
	traces = std::make_unique<Traces>(p); put(*traces, 248, 474, 912, 90); notes = std::make_unique<Notes>(); put(*notes, 52, 474, 820, 40);
	snaps = std::make_unique<cex::panel::Snaps>(p.snapshots); put(*snaps, 910, 474, 238, 28);
	auto dial = [this](const char* id, int x, int y, float r = 25, float win = 74) { auto* d = dials.add(new Dial(proc, id, r, win)); content.addAndMakeVisible(d); d->place(x, y); };
	dial("freq", 806, 284, 56); dial("geometry", 976, 206); dial("bright", 1096, 206); dial("damping", 976, 336); dial("position", 1096, 336);
	dial("fine", 86, 592); dial("inharm", 182, 592); dial("rate", 300, 592); dial("division", 300, 592); dial("lfoamt", 402, 592); dial("input", 520, 592); dial("envdamp", 616, 592); dial("transp", 732, 592); dial("glide", 828, 592);
	int i = 0; for (const char* s : { "blend", "width", "drywet", "level" }) dial(s, 929 + juce::roundToInt(66.6f * (float) i++), 606, 20, 58);
	auto key = [&](const char* id, const char* s, int x, int y, int w, float v, bool tog = false) { put(*keys.add(new Key(proc, id, v, tog, s)), x, y, w, 28); };
	i = 0; for (const char* s : { "Morph", "Bar", "Plate", "Memb.", "Bell", "Tube", "Cust." }) { key("material", s, 710 + 63 * i, 84, 60, (float) i); ++i; }
	i = 0; for (const char* s : { "Both", "Modal", "Bowed" }) { key("mode", s, 710 + 74 * i, 120, 70, (float) i); ++i; }
	key("sync", "Sync", 264, 474, 56, 1, true); key("midi", "On", 698, 474, 56, 1, true);
	loadKey = std::make_unique<Load>(); put(*loadKey, 1040, 120, 109, 28);
	loadKey->go = [this] { chooser = std::make_unique<juce::FileChooser>("Sound for Custom", juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& c) { if (const auto f = c.getResult(); f.existsAsFile()) load(f); }); };
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
ModalFxEditor::~ModalFxEditor() { stopTimer(); }
void ModalFxEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void ModalFxEditor::paintOverChildren(juce::Graphics& g)
{
	if (! dropping) return; const float k = (float) getWidth() / (float) W; g.addTransform(juce::AffineTransform::scale(k)); g.setColour(glass.withAlpha(.8f)); g.fillRect(0, 0, W, H); g.setColour(phosphor); g.drawRoundedRectangle(24, 24, W - 48, H - 48, 12, 3); text(g, "DROP A SOUND", W / 2, H / 2 - 18, bahn(22, true, 2), phosphor); text(g, "its modes become the Custom material", W / 2, H / 2 + 16, bahn(16), phosphor);
}
bool ModalFxEditor::isInterestedInFileDrag(const juce::StringArray& f) { return f.size() == 1 && juce::File(f[0]).hasFileExtension("wav;aif;aiff;flac"); }
void ModalFxEditor::filesDropped(const juce::StringArray& f, int, int) { dropping = false; repaint(); load(juce::File(f[0])); }
void ModalFxEditor::load(const juce::File& f)
{
	message = proc.loadSound(f); messageUntil = juce::Time::getMillisecondCounter() + 3000;
	if (message.isEmpty()) { auto* p = proc.apvts.getParameter("material"); p->beginChangeGesture(); p->setValueNotifyingHost(1.0f); p->endChangeGesture(); }
}
void ModalFxEditor::timerCallback()
{
	screen->advance(); traces->advance(); snaps->repaint(); const auto s = proc.settings(); const int n = proc.playedNote();
	if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > messageUntil) message.clear();
	const auto found = proc.customModes().size(); const bool cust = s.material == modal::Custom;
	const auto a = message.isNotEmpty() ? message : s.material == modal::Morph ? juce::String("Inharm needs a material") : ! cust ? juce::String() : found == 0 ? juce::String("No sound loaded:") : proc.customName();
	notes->say(a, message.isNotEmpty() || ! cust ? juce::String() : found == 0 ? juce::String("16 harmonics") : juce::String(found) + " modes found", ! s.midi ? "plays Freq" : n < 0 ? juce::String("waiting") : noteText(n), s.midi && n >= 0);
	for (auto* d : dials) { if (d->id == "rate") d->setVisible(! s.sync); else if (d->id == "division") d->setVisible(s.sync); d->refresh(s, cexmodal::hzOf(screen->pitch)); }
}
