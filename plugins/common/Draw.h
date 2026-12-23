// Piccoli aiuti di disegno, con le stesse abitudini dei mockup in canvas
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace cex::draw {
using G = juce::Graphics; using C = juce::Colour;
using Stops = std::initializer_list<std::pair<double, C>>;
inline C rgb(juce::uint32 v, float a = 1.0f) { return C(0xff000000u | v).withAlpha(a); }
inline juce::ColourGradient grad(float x0, float y0, float x1, float y1, bool radial, Stops s)
{
	juce::ColourGradient g; g.point1 = { x0, y0 }; g.point2 = { x1, y1 }; g.isRadial = radial;
	for (const auto& [o, c] : s) g.addColour(o, c);
	return g;
}
inline juce::ColourGradient lin(float x0, float y0, float x1, float y1, Stops s) { return grad(x0, y0, x1, y1, false, s); }
inline juce::ColourGradient rad(float x, float y, float r, Stops s) { return grad(x, y, x + r, y, true, s); }
inline void circ(G& g, float x, float y, float r) { g.fillEllipse(x - r, y - r, 2 * r, 2 * r); }
// ombra morbida senza DropShadow: qualche rettangolo trasparente uno dentro l'altro
inline void shadow(G& g, juce::Rectangle<float> r, float corner, float size, float dy, float alpha)
{
	constexpr int n = 7;
	for (int i = 0; i < n; ++i) { const float e = size * (1.0f - (float) i / n); g.setColour(juce::Colours::black.withAlpha(alpha / n)); g.fillRoundedRectangle(r.expanded(e).translated(0, dy), corner + e); }
}
inline juce::Font narrow(float px, float spacing = 0.0f)
{
	// Windows chiama questo carattere in due modi, secondo la versione
	static const juce::FontOptions base = [] {
		const auto all = juce::Font::findAllTypefaceNames();
		if (all.contains("Franklin Gothic Medium")) return juce::FontOptions().withName("Franklin Gothic Medium");
		if (all.contains("Franklin Gothic")) return juce::FontOptions().withName("Franklin Gothic").withStyle("Medium");
		return juce::FontOptions().withName(all.contains("Arial Narrow") ? juce::String("Arial Narrow") : juce::Font::getDefaultSansSerifFontName());
	}();
	juce::Font f(base.withPointHeight(px));
	if (spacing != 0.0f) f.setExtraKerningFactor(spacing / f.getHeight());
	return f;
}
// il carattere delle targhe tecniche (Windows 10 e 11)
inline juce::Font bahn(float px, bool bold = false, float spacing = 0.0f)
{
	static const juce::String face = juce::Font::findAllTypefaceNames().contains("Bahnschrift") ? "Bahnschrift" : "Segoe UI";
	juce::Font f(juce::FontOptions().withName(face).withStyle(bold ? "SemiBold" : "Regular").withPointHeight(px));
	if (spacing != 0.0f) f.setExtraKerningFactor(spacing / f.getHeight());
	return f;
}
inline juce::Font serifItalic(float px)
{
	static const juce::String face = juce::Font::findAllTypefaceNames().contains("Georgia") ? "Georgia" : juce::Font::getDefaultSerifFontName();
	return juce::Font(juce::FontOptions().withName(face).withStyle("Bold Italic").withPointHeight(px));
}
// testo centrato in verticale su y; al: 0 centro, -1 a sinistra di x (finisce in x), 1 comincia in x
inline void text(G& g, const juce::String& s, float x, float y, const juce::Font& f, C c, int al = 0)
{
	g.setFont(f); g.setColour(c); constexpr float w = 600.0f;
	const juce::Rectangle<float> r(al == 0 ? x - w / 2 : al > 0 ? x : x - w, y - f.getHeight() / 2, w, f.getHeight());
	g.drawText(s, r, al == 0 ? juce::Justification::centred : al > 0 ? juce::Justification::centredLeft : juce::Justification::centredRight, false);
}
}
