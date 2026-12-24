#include "Editor.h"
using namespace cex::panel;
using cexcross::Settings;

namespace {
const juce::StringArray kModes { "X-Mod", "Shift", "Doppler", "Cheby", "Bits" }, kSources { "Side", "Sine", "Tri", "Saw" }, kSpaces { "Small", "Mid", "Large" }, kZones { "Xfade", "Fold", "Diode", "Ring", "XOR", "Comp" };
juce::String hzText(double f) { return f >= 1000 ? juce::String(f / 1000, 2) + " kHz" : f < 100 ? juce::String(f, 1) + " Hz" : juce::String(juce::roundToInt(f)) + " Hz"; }
juce::String pct(double v) { return juce::String(juce::roundToInt(v * 100)) + "%"; }
juce::String sign(double v, int d, const char* u) { const auto n = d == 0 ? juce::String(juce::roundToInt(v)) : juce::String(v, d); return (n.getFloatValue() > 0 ? "+" : "") + (n.getFloatValue() == 0 ? n.replace("-", "") : n) + u; }
bool isMap(const Settings& s) { return s.mode == cexcross::Cheby || s.mode == cexcross::Bits || (s.mode == cexcross::XMod && s.algo < .7); }
bool vocoder(const Settings& s) { return s.mode == cexcross::XMod && s.algo >= .7; }
// cosa vogliono dire Algo e Timbre nel modo scelto
juce::String algoText(const Settings& s)
{
	const double v = s.algo; auto side = [](double x, const char* a, const char* b) { return std::abs(x - .5) < .005 ? juce::String("center") : (x < .5 ? a : b) + juce::String(juce::roundToInt(std::abs(x - .5) * 200)); };
	switch (s.mode) {
		case cexcross::Shift: if (s.source == 0) return juce::String(juce::roundToInt(v * 360)) + juce::String::fromUTF8("\xc2\xb0"); { const double f = xmod::shiftHz((float) v); return sign(f, std::abs(f) < 10 ? 1 : 0, " Hz"); }
		case cexcross::Doppler: return side(v, "L ", "R "); case cexcross::Cheby: return juce::String(1 + 15 * v, 1); case cexcross::Bits: return juce::String(16 - 15 * v, 1) + " bit"; default: break;
	}
	if (v >= .7) return v > .98 ? "Freeze" : "Vocoder"; const double a = v * 8; const int i = juce::jmin(5, (int) a); const double q = a - i; return i == 5 ? kZones[5] : q < .06 ? kZones[i] : q > .94 ? kZones[i + 1] : kZones[i] + "/" + kZones[i + 1];
}
juce::String timbreText(const Settings& s)
{
	const double v = s.timbre;
	switch (s.mode) {
		case cexcross::Shift: return v < .02 ? juce::String("down") : v > .98 ? juce::String("up") : pct(v) + " up"; case cexcross::Doppler: return std::abs(v - .5) < .005 ? juce::String("center") : (v < .5 ? "back " : "front ") + juce::String(juce::roundToInt(std::abs(v - .5) * 200));
		case cexcross::Cheby: return sign((v * 2 - 1) * 12.04, 1, " dB"); case cexcross::Bits: return v < .02 ? juce::String("clean") : v < .49 ? pct(v * 2) + " AND" : v < .51 ? juce::String("AND") : v < .98 ? pct(v * 2 - 1) + " XOR" : juce::String("XOR"); default: break;
	}
	return ! vocoder(s) ? pct(v) : std::abs(v - .5) < .01 ? juce::String("no shift") : sign((v - .5) * 200, 0, "%");
}
// nel vocoder l'oscillatore interno ha altre tre forme
juce::String sourceName(const Settings& s, int i) { const char* v[] { "Side", "Saw", "Pulse", "Noise" }; return vocoder(s) ? juce::String(v[i]) : kSources[i]; }
juce::String modName(const Settings& s, bool side) { return s.source == 0 && s.swap ? "side input" : s.mode == cexcross::Shift && s.source && side ? "track + side input" : "track"; }
juce::String carName(const Settings& s, bool side)
{
	if (s.source == 0) return s.swap ? "track" : side ? "side input" : "side input, not connected";
	if (s.mode == cexcross::Doppler) return "not used"; if (vocoder(s) && s.source == 3) return side ? "Noise, or the side input when it plays" : "Noise";
	return sourceName(s, s.source) + " " + hzText(s.mode == cexcross::Shift ? std::abs(xmod::shiftHz((float) s.algo)) : cexcross::hzOf(s.freq + s.fine / 100)) + (side && s.mode == cexcross::XMod ? ", bent by the side input" : "");
}
}

// ---------------------------------------------------------------- pannello fisso (tenuto in memoria come immagine)
struct CrossModEditor::Plate : juce::Component
{
	Plate() { setBufferedToImage(true); setInterceptsMouseClicks(false, false); setOpaque(true); }
	void paint(G& g) override
	{
		background(g, "CROSSMOD", "cross-modulation, vocoder, frequency shifter"); bezel(g, 372, 1128);
		frame(g, 36, 446, 320, 242, "ALGORITHM"); frame(g, 366, 446, 220, 242, "CARRIER"); frame(g, 596, 446, 200, 242, "LEVELS"); frame(g, 806, 446, 140, 242, "DOPPLER"); frame(g, 956, 446, 208, 242, "OUTPUT");
	}
};

// ---------------------------------------------------------------- lo schermo. Coordinate del pannello intero
struct CrossModEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	static constexpr float ox = 48, oy = 66, x0 = 96, y0 = 82, s0 = 296; static constexpr int order = 12, size = 1 << order, points = 281, cells = 96;
	CrossModProcessor& proc; juce::ParameterAttachment algo, timbre, car, mod; Settings s; bool side = false;
	juce::dsp::FFT fft { order }; juce::dsp::WindowingFunction<float> win { (size_t) size, juce::dsp::WindowingFunction<float>::hann, false };
	std::array<std::vector<float>, 3> wave { std::vector<float>((size_t) size), std::vector<float>((size_t) size), std::vector<float>((size_t) size) }; std::vector<float> work = std::vector<float>((size_t) size * 2); std::array<std::array<float, points>, 3> spec {};
	juce::Image heat { juce::Image::RGB, cells, cells, true }; std::array<double, 3> drawn { -1, 0, 0 }; std::vector<juce::Point<float>> trail;
	enum Grab { None, Levels, Head, ShiftLine, Phase } grab = None;

	Screen(CrossModProcessor& p) : proc(p), algo(*p.apvts.getParameter("algo"), [](float) {}), timbre(*p.apvts.getParameter("timbre"), [](float) {}), car(*p.apvts.getParameter("carrier"), [](float) {}), mod(*p.apvts.getParameter("modulator"), [](float) {}), s(p.settings())
	{
		setTitle("Transfer map"); setTooltip("Drag the round marker"); setOpaque(true); for (auto& a : spec) a.fill(-100.0f);
	}
	// ---- il segno da trascinare
	Grab kind() const { return isMap(s) ? Levels : s.mode == cexcross::Doppler ? Head : s.mode == cexcross::Shift ? (s.source ? ShiftLine : Phase) : None; }
	juce::Point<float> marker() const
	{
		const float u = (float) s.algo, v = (float) s.timbre;
		switch (kind()) {
			case Levels: return { x0 + s0 * (.5f + .5f * (float) cexcross::potOf(s.carrier)), y0 + s0 * (.5f - .5f * (float) cexcross::potOf(s.modulator)) };
			case Head: return { x0 + s0 * u, y0 + s0 * (1 - v) }; case Phase: return polar(x0 + s0 / 2, y0 + s0 / 2, s0 * .36f, u * 2 * kPi - kPi / 2);
			case ShiftLine: return { x0 + s0 / 4, y0 + s0 - juce::jlimit(0.0f, 4000.0f, 1000 + xmod::shiftHz(u)) / 4000 * s0 }; default: return { -999, -999 };
		}
	}
	juce::Point<float> at(const juce::MouseEvent& e) const { return e.position + juce::Point<float>(ox, oy); }
	void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(at(e).getDistanceFrom(marker()) < 16 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
	void begin(bool b) { auto go = [b](juce::ParameterAttachment& a) { if (b) a.beginGesture(); else a.endGesture(); }; if (grab == Levels) { go(car); go(mod); } else { go(algo); if (grab == Head) go(timbre); } }
	void mouseDown(const juce::MouseEvent& e) override { s = proc.settings(); if (! e.mods.isPopupMenu() && at(e).getDistanceFrom(marker()) < 16) { grab = kind(); begin(true); } }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (grab == None) return; const auto p = at(e); const float u = clip01((p.x - x0) / s0), v = clip01(1 - (p.y - y0) / s0);
		if (grab == Levels) { car.setValueAsPartOfGesture(-24 + 36 * clip01(2 * u - 1)); mod.setValueAsPartOfGesture(-24 + 36 * clip01(2 * v - 1)); }
		else if (grab == Head) { algo.setValueAsPartOfGesture(u); timbre.setValueAsPartOfGesture(v); }
		else if (grab == Phase) { float a = (std::atan2(p.y - y0 - s0 / 2, p.x - x0 - s0 / 2) + kPi / 2) / (2 * kPi); algo.setValueAsPartOfGesture(clip01(a < 0 ? a + 1 : a)); }
		else { const float f = v * 4000 - 1000; float lo = 0, hi = 1; for (int i = 0; i < 24; ++i) { const float m = (lo + hi) / 2; (xmod::shiftHz(m) < f ? lo : hi) = m; } algo.setValueAsPartOfGesture(lo); }
		s = proc.settings(); repaint();
	}
	void mouseUp(const juce::MouseEvent&) override { if (grab != None) { begin(false); grab = None; } }
	void mouseDoubleClick(const juce::MouseEvent& e) override
	{
		if (at(e).getDistanceFrom(marker()) >= 16) return; const auto k = kind(); if (k == Levels) { car.setValueAsCompleteGesture(0); mod.setValueAsCompleteGesture(0); } else { algo.setValueAsCompleteGesture(.5f); if (k == Head) timbre.setValueAsCompleteGesture(.5f); }
	}

	void advance()
	{
		s = proc.settings(); side = proc.sidechainOn(); const auto end = proc.tapEnd(); const double bin = proc.tapRate() / size;
		for (size_t q = 0; q < 3; ++q) {
			proc.copyTap((int) q, wave[q].data(), size, end); std::fill(work.begin(), work.end(), 0.0f); std::copy(wave[q].begin(), wave[q].end(), work.begin()); win.multiplyWithWindowingTable(work.data(), (size_t) size); fft.performFrequencyOnlyForwardTransform(work.data(), true);
			auto value = [this](double k) { const auto i = (size_t) juce::jlimit(0.0, size / 2 - 1.0, k); return work[i] + (work[i + 1] - work[i]) * juce::jlimit(0.0f, 1.0f, (float) (k - (double) i)); };
			for (int i = 0; i < points; ++i) { const double a = 20 * std::pow(1000.0, (i - .5) / (points - 1)) / bin, z = 20 * std::pow(1000.0, (i + .5) / (points - 1)) / bin; float m = juce::jmax(value(a), value(z)); for (int k = (int) std::ceil(a); k <= (int) z && k < size / 2; ++k) m = juce::jmax(m, work[(size_t) k]); const float d = dbOf(m * 4 / size); auto& v = spec[q][(size_t) i]; v = d > v ? d : juce::jmax(d, v - 3.0f); }
		}
		if (s.mode == cexcross::Doppler) { trail.insert(trail.begin(), { proc.position(0), proc.position(1) }); if (trail.size() > 70) trail.pop_back(); } else trail.clear();
		if (isMap(s) && drawn != std::array<double, 3> { (double) s.mode, s.algo, s.timbre }) { drawn = { (double) s.mode, s.algo, s.timbre }; makeHeat(); }
		repaint();
	}
	float range() const { return s.mode == cexcross::XMod ? 1.6f : 1.0f; }
	void makeHeat()
	{
		juce::Image::BitmapData d(heat, juce::Image::BitmapData::writeOnly); const float r = range(); float m[cells], c[cells], o[cells];
		for (int j = 0; j < cells; ++j) {
			for (int i = 0; i < cells; ++i) { m[i] = (1 - ((float) j + .5f) / 48) * r; c[i] = (((float) i + .5f) / 48 - 1) * r; }
			if (s.mode == cexcross::XMod) xmod::curve((float) s.algo, (float) s.timbre, m, c, o, cells); else for (int i = 0; i < cells; ++i) o[i] = (float) cexcross::transfer(s, m[i], c[i]);
			for (int i = 0; i < cells; ++i) d.setPixelColour(i, j, glass.interpolatedWith(o[i] > 0 ? colL : colR, juce::jmin(1.0f, std::abs(o[i])) * .62f));
		}
	}
	static void upright(G& g, const juce::String& t, float x, float y, const juce::Font& f, C c) { juce::Graphics::ScopedSaveState ss(g); g.addTransform(juce::AffineTransform::rotation(-kPi / 2, x, y)); text(g, t, x, y, f, c); }
	void square(G& g) const { g.setColour(phosphor.withAlpha(.5f)); g.drawRect(x0, y0, s0, s0, 1.0f); }

	void drawMap(G& g) const
	{
		const float cx = x0 + s0 / 2, cy = y0 + s0 / 2, r = range();
		g.setImageResamplingQuality(s.mode == cexcross::Bits ? juce::Graphics::lowResamplingQuality : juce::Graphics::highResamplingQuality); g.drawImage(heat, { x0, y0, s0, s0 }); g.setColour(marker_(.25f)); g.fillRect(cx, y0, 1.0f, s0); g.fillRect(x0, cy, s0, 1.0f); square(g);
		{ juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(x0, y0, s0, s0).toNearestInt()); for (int i = size - 700; i < size; ++i) { g.setColour(marker_(.12f + .6f * (float) (i - size + 700) / 700)); g.fillRect(cx + wave[1][(size_t) i] / r * s0 / 2 - .9f, cy - wave[0][(size_t) i] / r * s0 / 2 - .9f, 1.8f, 1.8f); } }
		text(g, "CARRIER", cx, y0 + s0 + 13, bahn(11, true, 1), colR); upright(g, "MODULATOR", x0 - 13, cy, bahn(11, true, 1), colL);
		const auto p = marker(); const float w = p.x - cx, h = cy - p.y; for (const float k : { -1.0f, 1.0f }) { dashed(g, cx - w, cy + k * h, cx + w, cy + k * h, marker_(1), 3, 4); dashed(g, cx + k * w, cy - h, cx + k * w, cy + h, marker_(1), 3, 4); }
	}
	void drawHead(G& g) const
	{
		const float h = s0 / 2, cx = x0 + h, cy = y0 + h; const auto f = bahn(11); g.setColour(strongGrid); for (const float k : { .33f, .66f, 1.0f }) g.drawEllipse(cx - h * k, cy - h * k, 2 * h * k, 2 * h * k, 1); g.setColour(fineGrid); g.fillRect(cx, y0, 1.0f, s0); g.fillRect(x0, cy, s0, 1.0f);
		text(g, "front", cx + 5, y0 + 8, f, dimGreen, 1); text(g, "back", cx + 5, y0 + s0 - 7, f, dimGreen, 1); text(g, "L", x0 + 7, cy - 9, f, colL); text(g, "R", x0 + s0 - 7, cy - 9, f, colR);
		g.setColour(ivory); g.drawEllipse(cx - 9, cy - 9, 18, 18, 1.5f); g.drawLine(cx - 4, cy - 8, cx, cy - 14, 1.5f); g.drawLine(cx, cy - 14, cx + 4, cy - 8, 1.5f);
		juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(x0, y0, s0, s0).toNearestInt()); const auto m = marker(); const float r = (float) s.radius * h; { juce::Path p, q; p.addEllipse(m.x - r, m.y - r, 2 * r, 2 * r); const float ds[] { 3, 4 }; juce::PathStrokeType(1).createDashedStroke(q, p, ds, 2); g.setColour(phosphor.withAlpha(.5f)); g.fillPath(q); }
		for (size_t i = trail.size(); i-- > 0;) { g.setColour(colL.withAlpha(i ? .5f * (1 - (float) i / 70) : 1.0f)); circ(g, cx + trail[i].x * h, cy - trail[i].y * h, i ? 2.0f : 6.0f); }
		if (s.source == 0 && ! trail.empty()) { g.setColour(colR); circ(g, cx - trail[0].x * h, cy + trail[0].y * h, 5); }
	}
	void drawShift(G& g) const
	{
		const auto f = bahn(11);
		if (s.source == 0) { const float cx = x0 + s0 / 2, cy = y0 + s0 / 2, r = s0 * .36f; g.setColour(strongGrid); g.drawEllipse(cx - r, cy - r, 2 * r, 2 * r, 1.5f); for (int i = 0; i < 12; ++i) { const float a = (float) i * kPi / 6; g.drawLine({ polar(cx, cy, r, a), polar(cx, cy, r + (i % 3 ? 5.0f : 10.0f), a) }, 1.2f); } const auto m = marker(); g.setColour(colR); g.drawLine(cx, cy, m.x, m.y, 2.5f); circ(g, cx, cy, 3); for (int i = 0; i < 4; ++i) { const auto p = polar(cx, cy, r + 24, (float) i * kPi / 2 - kPi / 2); text(g, juce::String(i * 90), p.x, p.y, f, dimGreen); } text(g, "PHASE OF THE CARRIER", cx, y0 + s0 + 13, f, dimGreen); return; }
		g.setColour(fineGrid); for (int i = 0; i <= 4; ++i) { g.fillRect(x0 + (float) i * s0 / 4, y0, 1.0f, s0); g.fillRect(x0, y0 + (float) i * s0 / 4, s0, 1.0f); }
		{
			juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(juce::Rectangle<float>(x0, y0, s0, s0).toNearestInt()); dashed(g, x0, y0 + s0, x0 + s0, y0, phosphor.withAlpha(.5f), 3, 4); const float d = xmod::shiftHz((float) s.algo), t = (float) s.timbre;
			for (int q = 0; q < 2; ++q) { juce::Path p; for (int i = 0; i <= 100; ++i) { const float in = 40.0f * (float) i, y = y0 + s0 - std::abs(in + (q ? -d : d)) / 4000 * s0; i ? p.lineTo(x0 + in / 4000 * s0, y) : p.startNewSubPath(x0, y); } g.setColour((q ? colR : colL).withAlpha(.12f + .88f * (q ? 1 - t : t))); g.strokePath(p, juce::PathStrokeType(2.5f)); }
		}
		text(g, "FREQUENCY IN, 0 to 4 kHz", x0 + s0 / 2, y0 + s0 + 13, f, dimGreen); upright(g, "FREQUENCY OUT", x0 - 13, y0 + s0 / 2, f, dimGreen);
	}
	void drawBands(G& g) const
	{
		const float h = s0 / xmod::kBands; const auto f = bahn(11); auto lv = [](float v) { return clip01((dbOf(v) + 66) / 60); }; const double base = proc.rate() / cexcross::factorFor(proc.rate());
		for (int i = 0; i < xmod::kBands; ++i) {
			const float y = y0 + s0 - (float) (i + 1) * h, a = lv(proc.band(CrossModProcessor::modBand, i)) * 84, b = lv(proc.band(CrossModProcessor::outBand, i)) * 84, from = y0 + s0 - (juce::jmin(xmod::sourceBand(i, (float) s.timbre), 19.0f) + .5f) * h, to = y + h / 2;
			g.setColour(colL.withAlpha(.85f)); g.fillRect(x0 + 84 - a, y + 2, a, h - 4); g.setColour(phosphor); g.fillRect(x0 + s0 - 84, y + 2, b, h - 4);
			juce::Path p; p.startNewSubPath(x0 + 90, from); p.cubicTo(x0 + 130, from, x0 + s0 - 130, to, x0 + s0 - 90, to); g.setColour(phosphor.withAlpha(.15f + .8f * lv(proc.band(CrossModProcessor::gainBand, i)))); g.strokePath(p, juce::PathStrokeType(1.6f));
			if (i % 4 == 0) { const double c = 87.31 * std::pow(1.2599, i) * base / 96000; text(g, c >= 1000 ? juce::String(c / 1000, 1) + "k" : juce::String(juce::roundToInt(c)), x0 - 6, to, f, dimGreen, -1); }
		}
		text(g, "MODULATOR BANDS", x0 + 42, y0 + s0 + 13, f, colL); text(g, "OUTPUT BANDS", x0 + s0 - 42, y0 + s0 + 13, f, phosphor);
	}
	static C marker_(float a) { return cex::panel::marker.withAlpha(a); }
	void paint(G& g) override
	{
		g.fillAll(glass); g.addTransform(juce::AffineTransform::translation(-ox, -oy)); const auto small = bahn(11);
		if (isMap(s)) drawMap(g); else if (s.mode == cexcross::Doppler) drawHead(g); else if (s.mode == cexcross::Shift) drawShift(g); else drawBands(g);
		if (kind() != None) { const auto m = marker(); node(g, m.x, m.y); }
		text(g, s.mode == cexcross::XMod ? algoText(s) : kModes[s.mode] + "  " + algoText(s), 424, 92, bahn(17, true), marker_(1), 1);
		text(g, isMap(s) ? juce::String("Colour = output: orange above zero, blue below") : vocoder(s) ? juce::String("Lines = which band opens which") : s.mode == cexcross::Shift ? juce::String(s.source ? "Orange = upper sideband, blue = lower" : "The carrier shifts the track by its own frequency") : "Orange = track" + juce::String(s.source ? "" : ", blue = side input"), 424, 113, bahn(12), dimGreen, 1);
		// oscilloscopi, fermi sulla portante
		size_t trig = 0; for (size_t i = 1; i < (size_t) size - 1000; ++i) if (wave[1][i - 1] < 0 && wave[1][i] >= 0) { trig = i; break; }
		const char* names[] { "MODULATOR", "CARRIER", "OUTPUT" }; const C cols[] { colL, colR, phosphor }; const juce::String who[] { modName(s, side), carName(s, side), {} };
		for (size_t q = 0; q < 3; ++q) {
			const float x = 424, y = 130 + 84 * (float) q, w = 360, h = 78; g.setColour(phosphor.withAlpha(.12f)); g.fillRect(x, y, w, h); g.setColour(strongGrid); g.fillRect(x, y + h / 2, w, 1.0f); juce::Path p; for (int i = 0; i < 720; ++i) { const float v = y + h / 2 - juce::jlimit(-1.05f, 1.05f, wave[q][trig + (size_t) (i * 900 / 720)]) * h / 2.2f; i ? p.lineTo(x + (float) i / 2, v) : p.startNewSubPath(x, v); }
			g.setColour(cols[q]); g.strokePath(p, juce::PathStrokeType(1.4f)); const auto t = names[q] + (who[q].isEmpty() ? juce::String() : "  " + who[q]); g.setColour(glass.withAlpha(.7f)); g.fillRect(x + 3, y + 2, juce::GlyphArrangement::getStringWidth(small, t) + 6, 14.0f); text(g, t, x + 6, y + 9, small, cols[q], 1);
		}
		const float ax = 816, aw = 316, ay = 130, ah = 246; auto gy = [=](float d) { return ay + ah * clip01(-d / 72); };
		for (const auto& [f, t] : { std::pair<double, const char*>(20, "20"), { 100, "100" }, { 1000, "1k" }, { 10000, "10k" } }) { const float x = ax + aw * (float) (std::log(f / 20) / std::log(1000.0)); g.setColour(strongGrid); g.fillRect(x, ay, 1.0f, ah); text(g, t, x, ay + ah + 11, small, dimGreen, f < 21 ? 1 : 0); }
		g.setColour(fineGrid); for (int d = 0; d <= 72; d += 24) g.fillRect(ax, gy((float) -d), aw, 1.0f);
		for (size_t q = 0; q < 3; ++q) { juce::Path p; for (int i = 0; i < points; ++i) { const float x = ax + aw * (float) i / (points - 1), y = gy(spec[q][(size_t) i]); i ? p.lineTo(x, y) : p.startNewSubPath(x, y); } g.setColour(cols[q].withAlpha(q == 2 ? 1.0f : .6f)); g.strokePath(p, juce::PathStrokeType(q == 2 ? 1.6f : 1.0f)); }
		text(g, "SPECTRUM", ax, 113, bahn(12), dimGreen, 1); text(g, "0 to -72 dB", ax + aw, 113, small, dimGreen, -1);
	}
};

// livelli e scritte dei riquadri di sotto: un solo componente trasparente, coordinate del pannello
struct CrossModEditor::Bars : juce::Component
{
	CrossModProcessor& proc; Settings s;
	Bars(CrossModProcessor& p) : proc(p) { setInterceptsMouseClicks(false, false); }
	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(-510, -500)); const auto f = bahn(11); const C cl[] { colL, colR }; const char* a[] { "MOD", "CAR" }; const char* b[] { "L", "R" };
		for (int i = 0; i < 2; ++i) { const float y = 500 + 13 * (float) i; text(g, a[i], 608, y + 5, f, cl[i], 1); levelBar(g, 642, y, proc.peak(i), 6.4f, 22); text(g, b[i], 966, y + 5, f, cl[i], 1); levelBar(g, 1000, y, proc.peak(2 + i), 7, 22); }
		if (s.mode == cexcross::Doppler) { text(g, s.source == 0 && s.swap ? "side" : "track", 543, 610, bahn(12), colL); text(g, "goes around", 543, 626, f, faint); if (s.source == 0) text(g, s.swap ? "track opposite" : "side opposite", 543, 642, f, colR); return; }
		text(g, s.source == 0 && s.swap ? "side" : "track", 543, 610, bahn(12), colL); text(g, "with", 543, 626, f, faint); text(g, s.source ? sourceName(s, s.source) : s.swap ? juce::String("track") : proc.sidechainOn() ? juce::String("side") : juce::String("no side input"), 543, 642, bahn(12), colR);
	}
};

// ---------------------------------------------------------------- manopole e tasti
struct CrossModEditor::Dial : cex::panel::Dial
{
	juce::String label, val, under; bool on = true; int scale = -1;
	Dial(CrossModProcessor& p, const char* i, float radius, float win) : cex::panel::Dial(*p.apvts.getParameter(i), i, radius) { window = win; if (radius < 20) namePx = 10.5f; }
	juce::String name() const override { return label.isEmpty() ? cex::panel::Dial::name() : label; }
	juce::String shown() const override { return val.isEmpty() ? cex::panel::Dial::shown() : val; }
	juce::String role() const override { return under; }
	bool active() const override { return on; }
	void refresh(const Settings& s)
	{
		using namespace cexcross; bool a = true; juce::String n, v, u; const bool osc = s.source > 0 && (s.mode == XMod || s.mode == Cheby || s.mode == Bits);
		if (id == "algo") { const char* names[] { "Algo", "Shift", "X", "Order", "Bits" }; n = s.mode == Shift && s.source == 0 ? "Phase" : names[s.mode]; v = algoText(s); ticks(s.mode); }
		else if (id == "timbre") { const char* names[] { "Timbre", "Sideband", "Y", "Drive", "Logic" }; n = vocoder(s) ? "Formant" : names[s.mode]; v = timbreText(s); }
		else if (id == "freq") { a = osc; if (a) u = vocoder(s) && s.source == 3 ? "< " + hzText(4 * hzOf(s.freq + s.fine / 100)) : hzText(hzOf(s.freq + s.fine / 100)); } else if (id == "fine") a = osc; else if (id == "noise") a = s.vocoder(); else if (id == "rate" || id == "radius") a = s.mode == Doppler;
		else if (id == "carrier") { a = s.mode != Doppler || s.source == 0; if (s.mode == Shift) { n = "Feedback"; v = pct(potOf(s.carrier)); } } else if (id == "modulator" && s.mode == Shift) { n = "Shift mix"; v = pct(potOf(s.modulator)); }
		if (n != label || v != val || u != under || a != on) { label = n; val = v; under = u; on = a; repaint(); }
	}
	void ticks(int mode)
	{
		if (mode == scale) return; scale = mode; marks.clear(); auto add = [this](double u) { marks.push_back({ (float) u, {}, 6, 1.4f }); };
		if (mode == cexcross::XMod) { for (int i = 0; i < 6; ++i) add(i / 8.0); add(.73); add(1); } else if (mode == cexcross::Cheby || mode == cexcross::Bits) for (int i = 0; i < 16; ++i) add(i / 15.0); else for (int i = 0; i <= 10; ++i) add(i / 10.0);
	}
};
struct CrossModEditor::Key : cex::panel::Key
{
	bool on = true; int index;
	Key(CrossModProcessor& p, const char* i, float v, bool tog, const juce::String& t) : cex::panel::Key(*p.apvts.getParameter(i), i, v, tog, t), index((int) v) {}
	bool active() const override { return on; }
	void refresh(const Settings& s) { const bool a = id == "space" ? s.mode == cexcross::Doppler : id == "swap" ? s.source == 0 : true; const auto t = id == "source" ? sourceName(s, index) : lab; if (a != on || t != lab) { on = a; lab = t; repaint(); } }
};

// ---------------------------------------------------------------- montaggio
CrossModEditor::CrossModEditor(CrossModProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H);
	auto put = [this](juce::Component& c, juce::Rectangle<int> r) { content.addAndMakeVisible(c); c.setBounds(r); };
	plate = std::make_unique<Plate>(); put(*plate, { 0, 0, W, H }); screen = std::make_unique<Screen>(p); put(*screen, { 48, 66, 1104, 348 });
	auto dial = [this](const char* id, int x, int y, float r = 21, float win = 58) { auto* d = dials.add(new Dial(proc, id, r, win)); content.addAndMakeVisible(d); d->place(x, y); };
	dial("algo", 122, 586, 30, 104); dial("timbre", 266, 586, 30, 84); dial("freq", 402, 592); dial("fine", 470, 592); dial("carrier", 631, 592, 18); dial("modulator", 696, 592, 18); dial("noise", 761, 592, 18); dial("rate", 842, 592); dial("radius", 910, 592); dial("drywet", 1010, 592); dial("level", 1110, 592);
	bars = std::make_unique<Bars>(p); put(*bars, { 510, 500, 650, 160 });
	auto key = [&](const char* id, const juce::String& s, float x, int y, float w, float v, bool tog = false, float px = 12.5f) { auto* k = keys.add(new Key(proc, id, v, tog, s)); k->px = px; const int a = juce::roundToInt(x); put(*k, { a, y, juce::roundToInt(x + w) - a, 28 }); };
	for (int i = 0; i < 5; ++i) key("mode", kModes[i], 46 + 60.8f * (float) i, 466, 56.8f, (float) i, false, 12); for (int i = 0; i < 4; ++i) key("source", kSources[i], 376 + 51 * (float) i, 466, 47, (float) i);
	for (int i = 0; i < 3; ++i) key("space", kSpaces[i], 813 + 43.5f * (float) i, 466, 39.5f, (float) i, false, 11); key("swap", "Swap", 510, 564, 66, 1, true);
	snaps = std::make_unique<cex::panel::Snaps>(p.snapshots, 24.2f, 23.5f); put(*snaps, { 964, 466, 194, 28 });
	timerCallback();

	const int w = p.editorWidth;                         // prima dei limiti: resized() la riscrive
	setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440);
	setSize(w, w * H / W);
	startTimerHz(40);
}
CrossModEditor::~CrossModEditor() { stopTimer(); }
void CrossModEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void CrossModEditor::timerCallback()
{
	screen->advance(); snaps->repaint(); const auto s = proc.settings(); bars->s = s; bars->repaint(); for (auto* d : dials) d->refresh(s); for (auto* k : keys) k->refresh(s);
}
