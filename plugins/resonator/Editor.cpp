#include "Editor.h"
using namespace cex::panel;
using cexres::Settings; using cexres::Partial;

namespace {
const C kStrings[] { colL, colR, rgb(0xff7f6a), rgb(0xb7a4ff), rgb(0xffe27a), rgb(0x58e0d0), rgb(0xff9fd0), rgb(0xa9d46a) };
juce::String hzText(double f) { return f >= 1000 ? juce::String(f / 1000, 2) + " kHz" : f < 100 ? juce::String(f, 1) + " Hz" : juce::String(juce::roundToInt(f)) + " Hz"; }
juce::String secondsText(double t) { return t >= 60 ? juce::String("60+ s") : t >= 10 ? juce::String(juce::roundToInt(t)) + " s" : t >= 1 ? juce::String(t, 1) + " s" : juce::String(juce::roundToInt(t * 1000)) + " ms"; }
juce::String noteText(double n) { return juce::MidiMessage::getMidiNoteName(juce::jlimit(0, 127, juce::roundToInt(n)), true, true, 3); }
double noteOf(double hz) { return 69 + 12 * std::log2(hz / 440); }
double noteNow(const ResonatorProcessor& p, const Settings& s, int voice) { const int n = p.note(voice); return (s.midi && n >= 0 ? n + s.transp : s.freq) + s.fine / 100; }
const char* roleOf(const Settings& s, int k)
{
	static const char* const all[8][4] { { "partials", "excitation", "decay", "strike point" }, { "string tuning", "input filter", "decay", "pluck point" }, { "dispersion", "input filter", "decay", "pluck point" }, { "FM ratio", "FM index", "decay", "feedback" }, { "chord", "input filter", "decay", "pluck point" }, { "dispersion", "reverb tone", "string + verb", "stereo, chorus" }, { "chord", "tone", "decay", "burst length" }, { "chord", "harmonics", "decay", "FX amount" } };
	return all[s.usesSynth() ? 7 : s.model][k];
}
juce::String structureText(const Settings& s)
{
	if (s.usesMaterial()) return cexres::materials()[(size_t) s.material].name; if (s.model == cexres::Chords || s.usesSynth()) return cexres::chordName(s);
	if (s.model == cexres::Fm) return "x" + juce::String(cexres::fmRatio(s.structure), 2); if (s.model == cexres::Comb) return juce::String(juce::jmin(16, juce::roundToInt(s.structure * 16)) + 1) + " of 17";
	return juce::String(juce::roundToInt(s.structure * 100)) + "%";
}
// quanto suona adesso un parziale: il motore da' il livello dei modi, della corda intera o della voce
float ringOf(const ResonatorProcessor& p, const Settings& s, int voice, const Partial& q)
{
	const bool one = s.usesSynth() || s.model == cexres::Fm; const int i = one ? 0 : s.model == cexres::Modal ? q.number - 1 : q.string; if (i < 0 || i >= ResonatorProcessor::levels) return 0;
	return p.level(voice, i) * (s.model == cexres::Modal ? 1.0f : juce::jmin(1.0f, q.level));
}
float shown(float level) { return clip01((dbOf(level) + 54) / 54); }      // da -54 dB in su
double baseOf(const ResonatorProcessor& p, const Settings& s) { return s.model == cexres::Comb ? p.rate() : p.baseRate(); }
}

struct ResonatorEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "RESONATOR", "the track makes strings, plates and bells ring"); bezel(g, 372, 1128);
		frame(g, 36, 446, 344, 242, "MODEL"); frame(g, 390, 446, 186, 242, "TUNING"); frame(g, 586, 446, 164, 242, "EXCITER"); frame(g, 960, 446, 204, 242, "OUTPUT");
		text(g, "VOICES", 232, 515, bahn(11), ivory, -1); text(g, "STRUM", 706, 564, bahn(11), ivory);
		int i = 0; for (const char* s : { "IN", "L", "R" }) { text(g, s, 970, 511.0f + 13 * (float) i, bahn(11), i == 0 ? ivory : i == 1 ? colL : colR, 1); ++i; }
	}
};

// ---------------------------------------------------------------- la mappa: le parziali per ogni valore di Structure (o di Inharm, con un materiale)
struct ResonatorEditor::Map : juce::Component, juce::SettableTooltipClient
{
	static constexpr float x0 = 48, w = 500, y0 = 46, h = 262; static constexpr int columns = 140;
	ResonatorProcessor& proc; juce::ParameterAttachment structure, inharm, freq; bool grab = false; Settings s; double pitch = 48;
	std::vector<float> made; juce::Image lines; float scale = 1; juce::ThreadPool pool { 1 }; std::vector<Partial> now;

	Map(ResonatorProcessor& p) : proc(p), structure(*p.apvts.getParameter("structure"), [](float) {}), inharm(*p.apvts.getParameter("inharm"), [](float) {}), freq(*p.apvts.getParameter("freq"), [](float) {}), s(p.settings())
	{
		setTitle("Structure map"); setTooltip("Drag the marker: left and right for Structure (or Inharm), up and down for Freq"); setOpaque(true);
	}
	~Map() override { pool.removeAllJobs(true, 5000); }
	static float yOf(double f) { return y0 + h * (1 - (float) ((std::log2(f) - 5) / 9)); }
	float across() const { return (float) (s.usesMaterial() ? (s.inharm + 1) / 2 : s.structure); }
	juce::Point<float> marker() const { return { x0 + w * across(), yOf(cexres::hzOf(pitch)) }; }
	void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(e.position.getDistanceFrom(marker()) < 16 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override { look(); if (! e.mods.isPopupMenu() && e.position.getDistanceFrom(marker()) < 16) { grab = true; onX().beginGesture(); held = &onX(); freq.beginGesture(); } }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (! grab) return; const float u = clip01((e.position.x - x0) / w); held->setValueAsPartOfGesture(held == &inharm ? u * 2 - 1 : u);
		if (! s.midi) freq.setValueAsPartOfGesture((float) juce::jlimit(24, 96, juce::roundToInt(noteOf(std::exp2(5 + 9 * (1 - (e.position.y - y0) / h))))));
		look(); repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { if (grab) { grab = false; held->endGesture(); freq.endGesture(); } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (e.position.getDistanceFrom(marker()) < 16) { onX().setValueAsCompleteGesture(s.usesMaterial() ? 0.0f : .25f); if (! s.midi) freq.setValueAsCompleteGesture(48); } }
	juce::ParameterAttachment& onX() { return s.usesMaterial() ? inharm : structure; }
	juce::ParameterAttachment* held = nullptr;
	void look() { s = proc.settings(); pitch = noteNow(proc, s, proc.newest()); }

	void advance()
	{
		look(); now = cexres::partialsOf(s, cexres::hzOf(pitch), baseOf(proc, s), cexres::manyStrings(s) ? 3 : 24); scale = juce::jlimit(1.0f, 2.0f, (float) getTopLevelComponent()->getWidth() / W);
		// le linee cambiano solo con questi valori: si disegnano a parte, in un altro thread
		std::vector<float> k { (float) s.model, (float) s.usesSynth(), (float) s.usesMaterial(), (float) s.inside(), (float) pitch, (float) s.bright, (float) s.damping, (float) s.position, (float) s.freeze, (float) proc.rate(), scale };
		if (k != made && pool.getNumJobs() == 0) { made = k; pool.addJob([safe = juce::Component::SafePointer<Map>(this), q = s, hz = cexres::hzOf(pitch), base = baseOf(proc, s), z = scale] { auto im = draw(q, hz, base, z); juce::MessageManager::callAsync([safe, im] { if (safe) { safe->lines = im; safe->repaint(); } }); }); }
		repaint();
	}
	static juce::Image draw(Settings q, double hz, double base, float z)
	{
		juce::Image im(juce::Image::ARGB, juce::roundToInt(w * z), juce::roundToInt(h * z), true, juce::SoftwareImageType()); G g(im); g.addTransform(juce::AffineTransform::translation(-x0, -y0).scaled(z));
		const bool many = cexres::manyStrings(q), material = q.usesMaterial() > 0; const int most = many ? 3 : 24; std::vector<Partial> a, b; auto key = [](const Partial& p) { return p.string * 100 + p.number; };
		for (int c = 0; c <= columns; ++c) {
			const double u = (double) c / columns; (material ? q.inharm : q.structure) = material ? u * 2 - 1 : u; b = cexres::partialsOf(q, hz, base, most); float top = 1e-6f; for (const auto& p : b) top = juce::jmax(top, p.level);
			if (c > 0) for (const auto& p : b) for (const auto& o : a) if (key(o) == key(p)) {
				const float l = juce::jlimit(.08f, 1.0f, (dbOf(p.level / top) + 30) / 34), x = x0 + w * (float) c / columns; g.setColour((many ? kStrings[p.string % 8] : p.string ? colL : phosphor).withAlpha(l * .85f)); g.drawLine(x - w / columns, yOf(o.hz), x + .4f, yOf(p.hz), .7f + l * 1.5f); break; }
			a = b;
		}
		return im;
	}
	void paint(G& g) override
	{
		g.fillAll(glass); const auto small = bahn(11); const bool material = s.usesMaterial() > 0; const juce::String over = material ? "Inharm" : "Structure";
		for (const int f : { 50, 100, 200, 500, 1000, 2000, 5000, 10000 }) { g.setColour(f == 100 || f == 1000 || f == 10000 ? strongGrid : fineGrid); g.fillRect(x0, yOf(f), w, 1.0f); text(g, f >= 1000 ? juce::String(f / 1000) + "k" : juce::String(f), x0 - 8, yOf(f), small, dimGreen, -1); }
		for (int i = 0; i <= 10; ++i) { g.setColour(fineGrid); g.fillRect(x0 + w * (float) i / 10, y0, 1.0f, h); }
		const auto m = marker();
		{
			juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(x0, y0, w, h).toNearestInt()); g.setOpacity(1.0f); if (lines.isValid()) g.drawImage(lines, { x0, y0, w, h });
			g.setColour(cex::panel::marker.withAlpha(.5f)); g.fillRect(m.x - .7f, y0, 1.4f, h);
			for (const auto& p : now) { const float v = shown(ringOf(proc, s, proc.newest(), p)); g.setColour(cex::panel::marker.withAlpha(.35f + .65f * v)); circ(g, m.x, yOf(p.hz), 1.6f + 5 * v); }
		}
		dashed(g, x0, m.y, x0 + w, m.y, cex::panel::marker.withAlpha(.5f)); node(g, m.x, m.y);
		const auto title = material ? juce::String(cexres::materials()[(size_t) s.material].name) : s.usesSynth() ? "Synth, " + juce::String(cexres::kSynthNames[s.model]) : juce::String(cexres::kModelNames[s.model]);
		text(g, title, x0, y0 - 28, bahn(17, true), cex::panel::marker, 1); text(g, "partials in Hz, for every value of " + over, x0, y0 - 10, bahn(12), dimGreen, 1);
		text(g, material ? (s.inharm > .005 ? "+" : "") + juce::String(juce::roundToInt(s.inharm * 100)) + "%" : structureText(s), x0 + w, y0 - 28, bahn(17, true), cex::panel::marker, -1); text(g, material ? "stretch of the partials" : roleOf(s, 0), x0 + w, y0 - 10, bahn(12), dimGreen, -1);
		text(g, material ? "-100%" : "0", x0, y0 + h + 14, small, dimGreen, 1); text(g, over.toUpperCase(), x0 + w / 2, y0 + h + 14, small, dimGreen); text(g, material ? "+100%" : "100%", x0 + w, y0 + h + 14, small, dimGreen, -1);
	}
};

// ---------------------------------------------------------------- le corde (o i parziali) che stanno suonando, voce per voce
struct ResonatorEditor::Board : juce::Component, juce::SettableTooltipClient
{
	static constexpr float left = 14, bx = 76, bw = 330, y0 = 46, h = 262, rh = h / 8; ResonatorProcessor& proc; juce::ParameterAttachment pos; bool grab = false; Settings s; double t = 0;
	struct Row { Partial p; int voice; float level; }; std::vector<Row> rows;
	Board(ResonatorProcessor& p) : proc(p), pos(*p.apvts.getParameter("position"), [](float) {}), s(p.settings()) { setTitle("Position"); setTooltip("Drag the marker for Position"); setOpaque(true); }
	juce::Point<float> marker() const { return { bx + bw * (float) s.position, y0 + h + 8 }; }
	void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(e.position.getDistanceFrom(marker()) < 16 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
	void mouseDown(const juce::MouseEvent& e) override { s = proc.settings(); if (! e.mods.isPopupMenu() && e.position.getDistanceFrom(marker()) < 16) { grab = true; pos.beginGesture(); } }
	void mouseDrag(const juce::MouseEvent& e) override { if (grab) { pos.setValueAsPartOfGesture(clip01((e.position.x - bx) / bw)); s = proc.settings(); repaint(); } }
	void mouseUp(const juce::MouseEvent&) override { if (grab) { grab = false; pos.endGesture(); } }
	void mouseDoubleClick(const juce::MouseEvent& e) override { if (e.position.getDistanceFrom(marker()) < 16) pos.setValueAsCompleteGesture(.25f); }
	void advance()
	{
		s = proc.settings(); t += .025; rows.clear(); const int n = s.voices(), per = 8 / n; const bool many = cexres::manyStrings(s);
		for (int v = 0; v < n; ++v) {
			if (s.midi && proc.note(v) < 0 && v > 0) continue; const auto all = cexres::partialsOf(s, cexres::hzOf(noteNow(proc, s, s.midi ? v : 0)), baseOf(proc, s), many ? 1 : per + 1); int k = 0;
			for (const auto& p : all) { if (k == per) break; if (! many && p.string > 0) continue; rows.push_back({ p, v, shown(many && ! s.usesSynth() ? 4 * proc.level(v, p.string) : ringOf(proc, s, v, p)) }); ++k; }
		}
		repaint();
	}
	void paint(G& g) override
	{
		g.fillAll(glass); const bool many = cexres::manyStrings(s); const auto small = bahn(11), head = bahn(12); const int n = s.voices(), per = 8 / n;
		text(g, many ? "STRINGS" : "PARTIALS", left, y0 - 10, head, dimGreen, 1); text(g, "vibration", bx + bw / 2, y0 - 10, head, dimGreen); text(g, "decay", 512, y0 - 10, head, dimGreen, -1); int q = 0, before = -1;
		for (const auto& r : rows) {
			q = r.voice == before ? q + 1 : r.voice * per; before = r.voice; const float y = y0 + rh * ((float) q + .5f); const auto c = n > 1 ? kStrings[r.voice] : many ? kStrings[r.p.string % 8] : phosphor;
			text(g, many ? noteText(noteOf(r.p.hz)) : juce::String(r.p.number), left, y, bahn(13, true), c, 1); text(g, r.p.hz >= 1000 ? juce::String(r.p.hz / 1000, 2) + "k" : (r.p.hz < 100 ? juce::String(r.p.hz, 1) : juce::String(juce::roundToInt(r.p.hz))), bx - 10, y, small, dimGreen, -1);
			g.setColour(phosphor.withAlpha(.22f)); g.drawLine(bx, y, bx + bw, y); const int m = many ? 1 : q % per + 1;
			for (const float side : { 1.0f, -1.0f }) { juce::Path p; for (int i = 0; i <= 90; ++i) { const float u = (float) i / 90, a = std::sin(kPi * u), z = many ? a * (.75f + .25f * std::sin(2 * kPi * u + (float) t * 3)) : std::sin(kPi * (float) m * u); const juce::Point<float> k(bx + bw * u, y + side * r.level * rh * .42f * z); i ? p.lineTo(k) : p.startNewSubPath(k); } g.setColour(c); g.strokePath(p, juce::PathStrokeType(1.3f)); }
			g.setColour(offBar); g.fillRect(418.0f, y - 3, 50.0f, 6.0f); g.setColour(c); g.fillRect(418.0f, y - 3, 50 * clip01((std::log10(juce::jmax(r.p.seconds, .001f)) + 2) / 3.7f), 6.0f); text(g, secondsText(r.p.seconds), 514, y, bahn(11.5f), ivory, -1);
		}
		const auto m = marker(); dashed(g, m.x, y0, m.x, y0 + h, cex::panel::marker.withAlpha(.9f)); node(g, m.x, m.y); const bool late = s.position > .5; text(g, juce::String("POSITION  ") + roleOf(s, 3), m.x + (late ? -16.0f : 16.0f), y0 + h + 14, small, dimGreen, late ? -1 : 1);
	}
};

// ---------------------------------------------------------------- cio' che si muove nei riquadri in basso
struct ResonatorEditor::Lower : juce::Component
{
	ResonatorProcessor& proc; std::array<float, 160> past {}; size_t at = 0; float lamp = 0; unsigned seen; Settings s;
	Lower(ResonatorProcessor& p) : proc(p), seen(p.strums()), s(p.settings()) { setInterceptsMouseClicks(false, false); }
	void advance() { s = proc.settings(); past[at] = proc.peak(0); at = (at + 1) % past.size(); const auto n = proc.strums(); lamp = n != seen ? 1 : lamp * .8f; seen = n; repaint(); }
	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(0, -436)); const auto small = bahn(11);
		const int n = proc.newest(), k = proc.note(n); text(g, ! s.midi ? hzText(cexres::hzOf(s.freq + s.fine / 100)) : k < 0 ? (s.gate ? "waiting" : "plays Freq") : noteText(k + s.transp), 568, 481, bahn(12, s.midi && k >= 0), s.midi && k >= 0 ? phosphor : ivory, -1);
		lcd(g, { 596, 500, 144, 40 }); juce::Path p; for (size_t i = 0; i < past.size(); ++i) { const float x = 599 + 138 * (float) i / (float) (past.size() - 1), y = 537 - juce::jmin(1.2f, past[(at + i) % past.size()]) / 1.2f * 33; i ? p.lineTo(x, y) : p.startNewSubPath(x, y); } g.setColour(phosphor); g.strokePath(p, juce::PathStrokeType(1.5f));
		g.setColour(rgb(0x1a1b1d)); circ(g, 706, 586, 9); g.setColour(rgb(0xff7a2a, .12f + .88f * lamp)); circ(g, 706, 586, 7); const char* const every[] { "on attacks", "every 1/4", "every 1/8", "every 1/16", "never" }; text(g, s.midi && s.strum == cexres::Auto ? "with the notes" : every[s.strum], 706, 608, small, ivory); if (s.strum >= cexres::Quarter && s.strum <= cexres::Sixteenth) text(g, "while playing", 706, 622, small, faint); else if (s.midi && s.strum == cexres::Never) text(g, "but the notes", 706, 622, small, faint);
		const bool comb = s.model == cexres::Comb, dead = s.model != cexres::Modal || s.synth; frame(g, 760, 446, 190, 242, comb ? "COMB" : "MATERIAL");
		if (comb) {
			const double root = noteNow(proc, s, proc.newest()); juce::String t; for (const double c : cexres::tuningOf(s)) t << noteText(root + c) << "  "; text(g, t.trimEnd(), 772, 482, bahn(12.5f, true), phosphor, 1); text(g, "four strings on two sides:", 772, 512, bahn(12), faint, 1); text(g, "each strum moves to the other", 772, 527, bahn(12), faint, 1);
		} else {
			if (dead) g.beginTransparencyLayer(.4f); const auto& m = cexres::materials()[(size_t) s.material]; lcd(g, { 798, 466, 114, 28 }); text(g, m.name, 855, 481, bahn(13), phosphor); lcd(g, { 770, 500, 170, 40 });
			if (m.modes.empty()) text(g, dead ? "only for Modal" : "the plain Modal sound", 855, 520, bahn(12), dimGreen); float top = .01f; for (const auto& q : m.modes) top = juce::jmax(top, (float) q.level); for (const auto& q : m.modes) { const float y = 34 * (float) q.level / top; g.setColour(colL); g.fillRect(776 + 158 * clip01((float) (std::log2(q.ratio * 2) / 6)), 538 - y, 1.6f, y); } if (dead) g.endTransparencyLayer();
		}
		for (int i = 0; i < 3; ++i) levelBar(g, 996, 506 + 13 * (float) i, proc.peak(i), 7, 22);
	}
};

// ---------------------------------------------------------------- manopole e tasti
struct ResonatorEditor::Dial : cex::panel::Dial
{
	ResonatorProcessor& proc; juce::String under, say; bool on = true;
	Dial(ResonatorProcessor& p, const char* i, float radius, float win, float px) : cex::panel::Dial(*p.apvts.getParameter(i), i, radius), proc(p) { window = win; namePx = px; }
	juce::String shown() const override { return say.isEmpty() ? cex::panel::Dial::shown() : say; }
	juce::String role() const override { return under; }
	bool active() const override { return on; }
	void refresh(const Settings& s)
	{
		bool a = true; juce::String t, v; const bool comb = s.model == cexres::Comb, mat = s.usesMaterial() > 0;
		if (id == "structure") { t = roleOf(s, 0); a = ! mat; v = structureText(s); } else if (id == "bright") t = roleOf(s, 1); else if (id == "damping") { t = roleOf(s, 2); if (comb) { a = ! s.freeze; v = secondsText(cexres::combSeconds(s.damping)); } } else if (id == "position") t = roleOf(s, 3);
		else if (id == "inharm") a = mat; else if (id == "buzz") a = mat && cexres::materials()[(size_t) s.material].buzz; else if (id == "transp") a = s.midi; else if (id == "freq") a = ! s.midi || proc.note(proc.newest()) < 0; else if (id == "width") a = ! comb;
		if (a != on || t != under || v != say) { on = a; under = t; say = v; repaint(); }
	}
};
struct ResonatorEditor::Key : cex::panel::Key
{
	bool on = true;
	Key(ResonatorProcessor& p, const char* i, float v, bool tog, const juce::String& t) : cex::panel::Key(*p.apvts.getParameter(i), i, v, tog, t) {}
	bool active() const override { return on; }
	void refresh(const Settings& s) { const bool a = id == "synth" || id == "poly" ? s.model != cexres::Comb : id == "gate" ? s.midi : true; if (a != on) { on = a; repaint(); } }
};
// frecce del materiale: uno avanti, uno indietro, in tondo
struct ResonatorEditor::Step : juce::Component, juce::SettableTooltipClient
{
	juce::RangedAudioParameter& param; int by; bool on = true;
	Step(juce::RangedAudioParameter& p, int d) : param(p), by(d) { setTitle(d > 0 ? "Next material" : "Previous material"); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; const int n = param.getNumSteps(), k = juce::roundToInt(param.convertFrom0to1(param.getValue())); param.beginChangeGesture(); param.setValueNotifyingHost(param.convertTo0to1((float) ((k + by + n) % n))); param.endChangeGesture(); }
	void refresh(const Settings& s) { setVisible(s.model != cexres::Comb); const bool a = s.model == cexres::Modal && ! s.synth; if (a != on) { on = a; repaint(); } }
	void paint(G& g) override { if (! on) g.beginTransparencyLayer(.4f); drawKey(g, getLocalBounds().toFloat(), by > 0 ? ">" : "<", false); if (! on) g.endTransparencyLayer(); }
};

// ---------------------------------------------------------------- montaggio
ResonatorEditor::ResonatorEditor(ResonatorProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); map = std::make_unique<Map>(p); put(*map, 48, 66, 576, 344); board = std::make_unique<Board>(p); put(*board, 624, 66, 526, 344); lower = std::make_unique<Lower>(p); put(*lower, 0, 436, W, 260);
	snaps = std::make_unique<cex::panel::Snaps>(p.snapshots, 23.6f, 22.8f); put(*snaps, 968, 466, 189, 28);
	auto dial = [this](const char* id, int x, float r, float win, float px) { auto* d = dials.add(new Dial(proc, id, r, win, px)); content.addAndMakeVisible(d); d->place(x, 592); };
	int i = 0; for (const char* s : { "structure", "bright", "damping", "position" }) dial(s, 82 + 84 * i++, 23, 76, 11);
	i = 0; for (const char* s : { "freq", "fine", "transp" }) dial(s, 421 + 62 * i++, 16, 56, 10.5f); dial("input", 632, 21, 62, 11); dial("inharm", 807, 21, 62, 11); dial("buzz", 902, 21, 62, 11);
	i = 0; for (const char* s : { "scatter", "harm", "drive", "stereo" }) { dial(s, juce::roundToInt(760 + 190 * ((float) i + .5f) / 4), 15, 44, 9.5f); ++i; }
	i = 0; for (const char* s : { "drywet", "width", "level" }) dial(s, 994 + 68 * i++, 20, 60, 10.5f);
	auto key = [&](const char* id, const char* s, float x, int y, float w, float v, bool tog = false, float px = 12.5f) { auto* k = keys.add(new Key(proc, id, v, tog, s)); k->px = px; put(*k, juce::roundToInt(x), y, juce::roundToInt(w), 28); };
	i = 0; for (const char* s : { "Modal", "Sympa", "Inharm", "FM", "Chords", "Verb", "Comb" }) { key("model", s, 45 + 47.5f * (float) i, 466, 45, (float) i, false, 11.5f); ++i; }
	key("synth", "Synth", 45, 500, 58, 1, true); i = 0; for (const char* s : { "1", "2", "4" }) { key("poly", s, 240.0f + 44 * (float) i, 500, 41, (float) i); ++i; }
	key("midi", "MIDI", 400, 466, 52, 1, true); key("gate", "Gate", 456, 466, 52, 1, true); key("freeze", "Freeze", 888, 466, 52, 1, true);
	i = 0; for (const char* s : { "Auto", "1/4", "1/8", "1/16", "Off" }) { key("strum", s, 593 + 30.6f * (float) i, 466, 28, (float) i, false, 11); ++i; }
	for (const int d : { -1, 1 }) put(*steps.add(new Step(*p.apvts.getParameter("material"), d)), d < 0 ? 770 : 916, 466, 24, 28);
	for (auto* k : keys) if (k->id == "gate") k->setTooltip("The track is heard only while a note is held"); else if (k->id == "synth") k->setTooltip("A chord synth: each strum starts it. The model chooses its effect."); else if (k->id == "midi") k->setTooltip("The notes sent to the plug-in tune and strum the voices");
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
ResonatorEditor::~ResonatorEditor() { stopTimer(); }
void ResonatorEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void ResonatorEditor::timerCallback()
{
	map->advance(); board->advance(); lower->advance(); snaps->repaint(); const auto s = proc.settings(); const bool comb = s.model == cexres::Comb;
	for (auto* d : dials) { if (d->id == "inharm" || d->id == "buzz") d->setVisible(! comb); else if (d->id == "scatter" || d->id == "harm" || d->id == "drive" || d->id == "stereo") d->setVisible(comb); d->refresh(s); }
	for (auto* k : keys) { if (k->id == "freeze") k->setVisible(comb); k->refresh(s); } for (auto* k : steps) k->refresh(s);
}
