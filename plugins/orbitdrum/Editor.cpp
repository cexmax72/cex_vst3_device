#include "Editor.h"
#include <numeric>

using namespace cex::panel; using namespace cexod; using S = juce::String; using P = OrbitDrumProcessor;
namespace {
const C kCol[kTracks] { rgb(0x5fd9ae), rgb(0xffb347), rgb(0xb9a2ff), rgb(0xff9a7a), rgb(0x7cbcf0), rgb(0xa6d85c), rgb(0xff86c8), rgb(0xd8d8d0) }, kSrc[kSources] { rgb(0x62c8ff), rgb(0xb9a2ff), rgb(0xff86c8), rgb(0xe9e6da) };
constexpr const char* kLaneNames[kLanes] { "Vel", "Prob", "Time", "Ratch", "Pitch", "Cut", "Pan", "Cond" };
constexpr const char* kRateNames[9] { "1/4x", "1/3x", "1/2x", "2/3x", "1x", "3/2x", "2x", "3x", "4x" };
constexpr const char* kPairs[4] { "1/2", "3/4", "5/6", "7/8" };
constexpr float RX = 628, RW = 516;                             // la parte destra dello schermo
constexpr int kTrace = 90;
S signedInt(int v) { return (v > 0 ? "+" : "") + S(v); }
S laneText(const Step& s, int l) { if (l == Cond) return kCondNames[(int) std::lround(s[l])]; if (l == Ratchet) return S((int) std::lround(s[l])); if (l == Pitch) return signedInt((int) std::lround(s[l])); const int v = (int) std::lround(s[l] * 100); return l < Time ? S(v) : signedInt(v); }
void setParam(juce::RangedAudioParameter& p, float real) { const float v = p.convertTo0to1(real); if (std::abs(v - p.getValue()) > 1e-6f) p.setValueNotifyingHost(v); }
void whole(juce::RangedAudioParameter& p, float real) { p.beginChangeGesture(); setParam(p, real); p.endChangeGesture(); }
juce::Font f(float px, bool b = false) { return bahn(px, b); }
}

// ---------------------------------------------------------------- lamiera
struct OrbitDrumEditor::Plate : juce::Component
{
	Plate() { setInterceptsMouseClicks(false, false); setOpaque(true); setBufferedToImage(true); }
	void paint(G& g) override
	{
		background(g, "ORBITDRUM", "eight rings, eight lengths"); bezel(g, 342, 1128);
		frame(g, 36, 414, 226, 280, "TRACK"); frame(g, 272, 414, 256, 280, "SOUND"); frame(g, 538, 414, 196, 280, "PATTERN"); frame(g, 744, 414, 200, 280, "PERFORM"); frame(g, 954, 414, 210, 280, "EFFECTS");
		text(g, "all tracks together", 844, 443, f(11.5f), faint); text(g, "delay, reverb", 962, 443, f(11.5f), faint, 1); lcd(g, { 280, 430, 166, 26 });
	}
};

// ---------------------------------------------------------------- schermo
struct OrbitDrumEditor::Screen : juce::Component, juce::SettableTooltipClient
{
	P& proc; OrbitDrumEditor& ed; int page = 0, lane = 0; juce::String message; juce::uint32 until = 0; double meet = 1; int meetWait = 0;
	std::array<std::array<float, kTrace>, kSources> trace {}; std::array<float, 260> wave {}; int waveVersion = -1, waveTrack = -1;
	Screen(P& p, OrbitDrumEditor& e) : proc(p), ed(e) { setTitle("Orbit map"); setOpaque(false); }

	// ---- dati del pattern scelto
	int sel() const { return proc.track; } int pat() const { return proc.pattern(); } bool fill() const { return proc.fill(); }
	Step step(int t, int i) const { return proc.bank.get(pat(), fill(), t, i); }
	void put(int t, int i, const Step& s) { proc.bank.put(pat(), fill(), t, i, s); }
	juce::RangedAudioParameter& tp(int t, int i) const { return *proc.apvts.getParameter(P::trackId(t, i)); }
	float tv(int t, int i) const { return tp(t, i).convertFrom0to1(tp(t, i).getValue()); }
	bool muted(int t) const { return tv(t, P::Mute) > .5f; }
	struct Where { Ring r; double spb, pos; int64_t k; int off; };
	Where where(int t) const { Where w; w.r = proc.bank.ring(pat(), t); w.spb = stepsPerBeat(w.r, proc.value("divide") > 0, proc.barLen); w.pos = proc.beatNow * w.spb; w.k = (int64_t) std::floor(w.pos); w.off = turnOffset(w.r, proc.value("mrotate"), (int64_t) std::floor((double) w.k / w.r.steps)); return w; }
	float mod(int d) const { float s = 0; for (size_t j = 0; j < kSources; ++j) s += proc.mods[(size_t) sel()].amount[j][(size_t) d].load() * proc.shown[(size_t) sel()].source[j].load(); return s; }

	void advance()
	{
		for (size_t j = 0; j < kSources; ++j) { auto& t = trace[j]; std::copy(t.begin() + 1, t.end(), t.begin()); t.back() = proc.shown[(size_t) sel()].source[j]; }
		if (--meetWait < 0) { meetWait = 12; meet = proc.meet(pat(), fill(), 9999, false); }
		if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > until) message.clear();
		if (waveVersion != proc.soundVersion() || waveTrack != sel()) {
			waveVersion = proc.soundVersion(); waveTrack = sel(); const auto& s = proc.sound(sel()); const int n = s.size(); float top = 1e-6f; wave.fill(0);
			for (int c = 0; c < (s.stereo ? 2 : 1); ++c) for (int i = 0; i < n; ++i) { auto& w = wave[(size_t) ((juce::int64) i * 260 / n)]; w = juce::jmax(w, std::abs(s.ch[c][(size_t) i])); top = juce::jmax(top, w); } for (auto& w : wave) w /= top;
		}
		repaint();
	}

	// ---- geometria della mappa
	static constexpr float CX = 202, CY = 236; static float radius(int t) { return 136 - 15.4f * (float) t; }
	juce::Point<float> dot(int t, int i, const Where& w) const { return polar(CX, CY, radius(t), (float) wrap(i + w.off, w.r.steps) / (float) w.r.steps * 2 * kPi - kPi / 2); }

	void paint(G& g) override
	{
		g.addTransform(juce::AffineTransform::translation(-48, -66)); g.reduceClipRegion(juce::Rectangle<int>(48, 66, 1104, 318));
		std::array<Where, kTracks> w; for (int t = 0; t < kTracks; ++t) w[(size_t) t] = where(t);
		text(g, "orbit map", 70, 81, f(14, true), phosphor, 1);
		text(g, message.isNotEmpty() ? message : "all rings meet every " + (meet < 0 ? S("9999+ bars") : S(juce::roundToInt(meet)) + (meet > 1 ? " bars" : " bar")), 600, 81, f(11.5f), message.isNotEmpty() ? colL : phosphor, -1);
		map(g, w); list(g, w); tabs(g); if (page == 0) lanes(g, w[(size_t) sel()]); else if (page == 1) grid(g); else outputs(g); sample(g); filter(g);
	}
	void map(G& g, const std::array<Where, kTracks>& w) const
	{
		const bool run = proc.running;
		for (int q = 0; q < 4; ++q) { const auto a = polar(CX, CY, 18, (float) q * kPi / 2), b = polar(CX, CY, 144, (float) q * kPi / 2); dashed(g, a.x, a.y, b.x, b.y, phosphor.withAlpha(.25f)); }
		text(g, "1", CX, CY - 146, f(9), dimGreen);
		for (int t = 0; t < kTracks; ++t) {
			const auto& e = w[(size_t) t]; const float r = radius(t); const int L = e.r.steps; const bool on = t == sel(), mu = muted(t); const float d = juce::jmin(6.4f, kPi * r / (float) L * .8f);
			g.setColour(on ? kCol[t].withAlpha(.7f) : phosphor.withAlpha(.2f)); g.drawEllipse(CX - r, CY - r, 2 * r, 2 * r, on ? 1.6f : 1.0f);
			const float ph = (float) (std::fmod(std::fmod(e.pos, L) + L, L) / L) * 2 * kPi - kPi / 2; juce::Path arc; arc.addCentredArc(CX, CY, r, r, 0, ph - .5f + kPi / 2, ph + kPi / 2, true); g.setColour(kCol[t].withAlpha(mu ? .08f : .3f)); g.strokePath(arc, juce::PathStrokeType(4));
			const int now = wrap((int) ((e.k - e.off) % L), L);
			for (int i = 0; i < L; ++i) {
				const auto p = dot(t, i, e); const auto s = step(t, i);
				if (! s.on) { g.setColour(ivory.withAlpha(on ? .55f : .28f)); circ(g, p.x, p.y, juce::jmax(.9f, d * .26f)); continue; }
				const bool lit = run && i == now; const float q = d * (.45f + .55f * s[Vel]) + (lit ? 1.5f : 0.0f); g.setColour(glass); circ(g, p.x, p.y, d + .8f); g.setColour(kCol[t].withAlpha((.3f + .7f * s[Prob]) * (mu ? .3f : 1.0f))); circ(g, p.x, p.y, q);
				if (lit) { g.setColour(marker); g.drawEllipse(p.x - q, p.y - q, 2 * q, 2 * q, 1.5f); } if (s[Cond] > .5f) { g.setColour(glass); circ(g, p.x, p.y, juce::jmin(1.5f, d * .4f)); }
			}
			const auto p = polar(CX, CY, r, ph); g.setColour(marker); circ(g, p.x, p.y, 1.6f);
		}
	}
	void list(G& g, const std::array<Where, kTracks>& w) const
	{
		constexpr float x = 366; text(g, "ring", x + 16, 98, f(10.5f), dimGreen, 1); text(g, "position", x + 90, 98, f(10.5f), dimGreen, 1); text(g, "drift from kick", x + 234, 98, f(10.5f), dimGreen, -1);
		auto turn = [&](size_t t) { const double c = proc.beatNow * w[t].spb / w[t].r.steps; return c - std::floor(c); };
		for (int t = 0; t < kTracks; ++t) {
			const auto& e = w[(size_t) t]; const float y = 108 + (float) t * 33.5f, bx = x + 90, bw = 100; const int L = e.r.steps; const bool on = t == sel();
			if (on) { g.setColour(kCol[t].withAlpha(.12f)); g.fillRect(x - 4, y, 242.0f, 31.0f); } g.setColour(kCol[t]); g.drawEllipse(x, y + 10.5f, 10, 10, 1.5f); if (! muted(t)) circ(g, x + 5, y + 15.5f, 5);
			text(g, kTrackNames[t], x + 16, y + 10, f(12, true), on ? kCol[t] : marker, 1); text(g, S(L) + S::fromUTF8(" \xc2\xb7 ") + kRateNames[e.r.rate], x + 16, y + 23, f(10.5f), dimGreen, 1);
			const double at = turn((size_t) t) * L; for (int i = 0; i < L; ++i) { const bool hit = step(t, wrap(i - e.off, L)).on; g.setColour(i <= at ? kCol[t].withAlpha(hit ? 1.0f : .4f) : ivory.withAlpha(hit ? .55f : .16f)); g.fillRect(bx + (float) i * bw / (float) L, y + 6, juce::jmax(.7f, bw / (float) L - 1), 9.0f); }
			g.setColour(phosphor.withAlpha(.1f)); g.fillRect(bx, y + 20, bw, 4.0f); g.setColour(kCol[t]); g.fillRect(bx, y + 20, bw * clip01(std::sqrt(proc.shown[(size_t) t].level.load())), 4.0f);
			double dr = turn((size_t) t) - turn(0); dr -= std::floor(dr + .5); const int deg = juce::roundToInt(dr * 360); text(g, (t && deg > 0 ? "+" : "") + S(t ? deg : 0) + S::fromUTF8("\xc2\xb0"), x + 234, y + 15.5f, f(12, true), t ? marker : dimGreen, -1);
		}
	}
	static void tab(G& g, const S& s, float x, float y, float w, bool on, C c) { if (on) { g.setColour(c); g.fillRect(x, y, w, 17.0f); } else { g.setColour(strongGrid); g.drawRect(x, y, w, 17.0f, 1.0f); } text(g, s, x + w / 2, y + 8.5f, f(11, true), on ? glass : marker); }
	void tabs(G& g) const
	{
		int i = 0; for (const char* s : { "Steps", "Mod", "Outs" }) { tab(g, s, RX + (float) i * 56, 72, 54, page == i, phosphor); ++i; }
		const auto r = proc.bank.ring(pat(), sel()); text(g, kTrackNames[sel()], RX + 184, 81, f(13, true), kCol[sel()], 1); text(g, S(r.steps) + " steps, " + kRateNames[r.rate] + (proc.value("divide") ? ", divide" : ", meter"), RX + 230, 81, f(11.5f), dimGreen, 1);
		const double b = proc.beatNow, bar = proc.barLen, n = std::floor(b / bar + 1e-6); const int now = proc.running ? proc.patternNow.load() : pat(); text(g, "P" + S(now + 1) + (now != pat() ? " > P" + S(pat() + 1) : S()) + (fill() ? " Fill" : "") + "   " + S((int) n + 1) + " . " + S((int) std::floor(b - n * bar + 1e-6) + 1), RX + RW, 81, f(11.5f), phosphor, -1);
	}
	static constexpr float LY = 121, LH = 153;                     // il riquadro dei valori dei passi
	void lanes(G& g, const Where& w) const
	{
		for (int l = 0; l < kLanes; ++l) tab(g, kLaneNames[l], RX + (float) l * 64.6f, 98, 62, lane == l, kCol[sel()]);
		const int L = w.r.steps, now = wrap((int) ((w.k - w.off) % L), L); const float cw = RW / (float) L; const auto q = kLane[lane]; const float zero = q.lo < 0 ? LY + LH / 2 : LY + LH; const C c = kCol[sel()]; const bool run = proc.running;
		for (int i = 0; i < L; ++i) {
			const auto s = step(sel(), i); const float x = RX + (float) i * cw, vy = LY + LH - (s[lane] - q.lo) / (q.hi - q.lo) * (LH - 4); g.setColour(phosphor.withAlpha(i % 4 ? .04f : .09f)); g.fillRect(x + .5f, LY, cw - 1, LH);
			g.setColour(s.on ? c.withAlpha(run && now == i ? 1.0f : .72f) : ivory.withAlpha(.14f)); g.fillRect(x + 1, juce::jmin(vy, zero) - 1.5f, juce::jmax(1.0f, cw - 2), std::abs(zero - vy) + 3); if (run && now == i) { g.setColour(marker); g.fillRect(x + 1, LY + LH - 2, juce::jmax(1.0f, cw - 2), 2.0f); }
			if (s.on && cw > 19) { const bool inside = q.lo >= 0 && vy < LY + 16; text(g, laneText(s, lane), x + cw / 2, inside ? vy + 10 : juce::jmax(LY + 8, juce::jmin(vy, zero) - 8), f(9.5f, true), inside ? glass : marker); }
		}
		g.setColour(strongGrid); g.drawRect(RX, LY, RW, LH, 1.0f);
	}
	static juce::Rectangle<float> cell(int s, int d) { return { RX + 229.5f + (float) d * 36, 119 + (float) s * 36, 33, 30 }; }
	static juce::Rectangle<float> rateBox(int s) { return { RX + 122, 120 + (float) s * 36, 48, 28 }; }
	static juce::Rectangle<float> shapeBox(int s) { return { RX + 173, 125.5f + (float) s * 36, 46, 17 }; }
	void grid(G& g) const
	{
		const auto& m = proc.mods[(size_t) sel()]; text(g, "each track has its own four sources", RX, 106, f(10.5f), dimGreen, 1); for (int d = 0; d < kTargets; ++d) text(g, kTargetNames[d], cell(0, d).getCentreX(), 106, f(10), marker);
		for (int s = 0; s < kSources; ++s) {
			const float y = 116 + (float) s * 36, cy = y + 18; if (s % 2 == 0) { g.setColour(phosphor.withAlpha(.05f)); g.fillRect(RX - 6, y, RW + 6, 36.0f); } text(g, kSourceNames[s], RX, cy, f(12, true), kSrc[s], 1);
			juce::Path p; for (int i = 0; i < kTrace; ++i) { const juce::Point<float> q(RX + 54 + (float) i / (kTrace - 1) * 62, cy - trace[(size_t) s][(size_t) i] * 13); i ? p.lineTo(q) : p.startNewSubPath(q); } g.setColour(kSrc[s]); g.strokePath(p, juce::PathStrokeType(1.4f));
			if (s < 2) { const auto r = rateBox(s); g.setColour(phosphor.withAlpha(.1f)); g.fillRect(r); text(g, kLfoRates[m.rate[(size_t) s]], r.getCentreX(), cy, f(11, true), phosphor); const auto b = shapeBox(s); tab(g, kShapes[m.shape[(size_t) s]], b.getX(), b.getY(), b.getWidth(), false, phosphor); }
			else text(g, s == 2 ? "new at every hit" : "of the hit", RX + 122, cy, f(10.5f), dimGreen, 1);
			for (int d = 0; d < kTargets; ++d) { const auto r = cell(s, d); const float v = m.amount[(size_t) s][(size_t) d]; g.setColour(phosphor.withAlpha(.22f)); g.drawRect(r, 1); if (std::abs(v) > .004f) { g.setColour(kSrc[s].withAlpha(.25f + .6f * std::abs(v))); g.fillRect(r.reduced(1)); text(g, signedInt(juce::roundToInt(v * 100)), r.getCentreX(), r.getCentreY(), f(11.5f, true), juce::Colours::white); } }
		}
	}
	void outputs(G& g) const
	{
		for (int k = 0; k < 4; ++k) text(g, kPairs[k], RX + 86 + (float) k * 62, 105, f(10.5f, true), proc.getBus(false, k) != nullptr && proc.getBus(false, k)->isEnabled() ? marker : dimGreen);
		text(g, "level", RX + 326, 105, f(10.5f, true), marker, 1); text(g, "effects return on 1/2", RX + RW, 105, f(10.5f), dimGreen, -1);
		for (int t = 0; t < kTracks; ++t) { const float y = 114 + (float) t * 20; text(g, kTrackNames[t], RX, y + 10, f(11.5f, true), t == sel() ? kCol[t] : marker, 1); for (int k = 0; k < 4; ++k) { g.setColour(proc.mods[(size_t) t].pair == k ? kCol[t].withAlpha(muted(t) ? .35f : .85f) : phosphor.withAlpha(.07f)); g.fillRect(RX + 57 + (float) k * 62, y + 1.5f, 58.0f, 17.0f); }
			g.setColour(phosphor.withAlpha(.07f)); g.fillRect(RX + 326, y + 7, 190.0f, 6.0f); g.setColour(kCol[t]); g.fillRect(RX + 326, y + 7, 190 * clip01(std::sqrt(proc.shown[(size_t) t].level.load())), 6.0f); }
	}
	static constexpr float SY = 282, SH = 94, SW = 300, FX = RX + SW + 10, FW = RW - SW - 10;
	void sample(G& g) const
	{
		const auto& snd = proc.sound(sel()); const C c = kCol[sel()]; const float st = tv(sel(), P::Start), dec = tv(sel(), P::Decay) / 1000, my = SY + SH / 2 + 4, hh = SH / 2 - 10; const double len = snd.seconds(); g.setColour(strongGrid); g.drawRect(RX, SY, SW, SH, 1.0f);
		for (int i = 0; i < 260; ++i) { const float u = ((float) i / 260 - st) * (float) len, v = wave[(size_t) i] * hh * (u < 0 ? 1.0f : std::exp(-6.9f * u / dec)); g.setColour(u < 0 ? ivory.withAlpha(.18f) : c.withAlpha(.85f)); g.fillRect(RX + 4 + (float) i / 260 * (SW - 8), my - v, 1.1f, 2 * v + .8f); }
		const float sx = RX + 4 + st * (SW - 8), ex = RX + SW - 4; juce::Path p; for (int i = 0; i <= 80; ++i) { const float u = (float) i / 80; const juce::Point<float> q(sx + u * (ex - sx), my - hh * std::exp(-6.9f * u * (float) len * (1 - st) / dec)); i ? p.lineTo(q) : p.startNewSubPath(q); } g.setColour(colL); g.strokePath(p, juce::PathStrokeType(1.4f)); dashed(g, sx, SY + 16, sx, SY + SH, marker.withAlpha(.8f));
		if (const float h = proc.shown[(size_t) sel()].heard; h >= 0 && h < (float) snd.size()) { g.setColour(marker); g.fillRect(RX + 4 + h / (float) snd.size() * (SW - 8), SY + 16, 1.2f, SH - 18); }
		text(g, S(len, 2) + " s", RX + 6, SY + 9, f(10, true), marker, 1); text(g, "drop a WAV here", RX + SW - 6, SY + 9, f(10), dimGreen, -1);
	}
	static float cutU(float hz) { return std::log(hz / 30) / std::log(20000.0f / 30); }
	void filter(G& g) const
	{
		g.setColour(strongGrid); g.drawRect(FX, SY, FW, SH, 1.0f); const float cut = tv(sel(), P::Cutoff), res = tv(sel(), P::Reso), base = cutU(cut), macro = proc.apvts.getRawParameterValue("mcutoff")->load(), moved = juce::jlimit(0.0f, 1.02f, base + 4 * (mod(3) + macro) / std::log2(20000.0f / 30)), kk = 2 - 1.8f * clip01(res + mod(4));
		auto db = [&](float u) { return -20 * std::log10(std::hypot(1 - u * u, kk * u)); }; auto gy = [&](float d) { return SY + SH * .42f - d * SH * .022f; };
		{ juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(juce::Rectangle<float>(FX + 1, SY + 1, FW - 2, SH - 2).toNearestInt());
			for (float q : { 100.0f, 1000.0f, 10000.0f }) { g.setColour(fineGrid); g.fillRect(FX + cutU(q) * FW, SY, 1.0f, SH); } auto draw = [&](float q, C c, float lw) { juce::Path p; for (int i = 0; i <= 120; ++i) { const float u = (float) i / 120; const juce::Point<float> a(FX + u * FW, juce::jlimit(SY - 9, SY + SH + 9, gy(db(std::pow(20000.0f / 30, u - q))))); i ? p.lineTo(a) : p.startNewSubPath(a); } g.setColour(c); g.strokePath(p, juce::PathStrokeType(lw)); };
			draw(base, kCol[sel()].withAlpha(.4f), 1.3f); draw(moved, marker, 2); }
		text(g, "filter", FX + 6, SY + 9, f(10, true), marker, 1); for (const auto& [q, n] : { std::pair<float, const char*> { 100.0f, "100" }, { 1000.0f, "1k" }, { 10000.0f, "10k" } }) text(g, n, FX + cutU(q) * FW, SY + SH - 8, f(9), dimGreen); node(g, FX + juce::jlimit(.05f, .95f, base) * FW, juce::jlimit(SY + 12, SY + SH - 12, gy(-20 * std::log10(2 - 1.8f * res))));
	}

	// ---- mouse
	enum What { none, laneEdit, soundEdit, filterEdit, amount, rate } what = none; int hs = 0, hd = 0; float from = 0, startY = 0;
	juce::Point<float> at(const juce::MouseEvent& e) const { return e.position + juce::Point<float>(48, 66); }
	void mouseDown(const juce::MouseEvent& e) override
	{
		what = none; if (e.mods.isPopupMenu()) return; const auto p = at(e); startY = p.y;
		if (p.x < 356) {                                       // la mappa: il punto piu' vicino
			float best = 11; int bt = -1, bi = 0; for (int t = 0; t < kTracks; ++t) { const auto w = where(t); for (int i = 0; i < w.r.steps; ++i) if (const float d = dot(t, i, w).getDistanceFrom(p); d < best) { best = d; bt = t; bi = i; } }
			if (bt >= 0) { ed.select(bt); auto s = step(bt, bi); s.on = ! s.on; if (s.on && s[Vel] < .02f) s.set(Vel, .8f); put(bt, bi, s); } meetWait = 0; return;
		}
		if (p.x < 612) { const int t = (int) std::floor((p.y - 108) / 33.5f); if (t < 0 || t >= kTracks) return; if (p.x < 380) whole(tp(t, P::Mute), muted(t) ? 0.0f : 1.0f); else ed.select(t); return; }
		if (p.y >= 72 && p.y < 90) { if (const int i = (int) std::floor((p.x - RX) / 56); i >= 0 && i < 3) page = i; return; }
		if (p.y >= SY) { if (p.x < RX + SW) { what = soundEdit; tp(sel(), P::Start).beginChangeGesture(); tp(sel(), P::Decay).beginChangeGesture(); } else if (p.x >= FX) { what = filterEdit; tp(sel(), P::Cutoff).beginChangeGesture(); tp(sel(), P::Reso).beginChangeGesture(); } hs = sel(); mouseDrag(e); return; }
		if (page == 0) { if (p.y >= 98 && p.y < 116) lane = juce::jlimit(0, kLanes - 1, (int) ((p.x - RX) / 64.6f)); else if (p.y >= LY && p.y < LY + LH) { what = laneEdit; mouseDrag(e); } }
		else if (page == 1) {
			auto& m = proc.mods[(size_t) sel()];
			for (int s = 0; s < kSources; ++s) { for (int d = 0; d < kTargets; ++d) if (cell(s, d).contains(p)) { what = amount; hs = s; hd = d; from = m.amount[(size_t) s][(size_t) d]; return; }
				if (s < 2 && rateBox(s).contains(p)) { what = rate; hs = s; from = (float) m.rate[(size_t) s]; return; } if (s < 2 && shapeBox(s).contains(p)) { m.shape[(size_t) s] = (m.shape[(size_t) s] + 1) % 6; return; } }
		}
		else { const int t = (int) std::floor((p.y - 114) / 20), k = (int) std::floor((p.x - RX - 57) / 62); if (t < 0 || t >= kTracks) return; if (p.x < RX + 55) ed.select(t); else if (k >= 0 && k < 4) proc.mods[(size_t) t].pair = k; }
	}
	void mouseDrag(const juce::MouseEvent& e) override
	{
		const auto p = at(e); auto& m = proc.mods[(size_t) sel()];
		if (what == laneEdit) {
			const int L = proc.bank.ring(pat(), sel()).steps, i = juce::jlimit(0, L - 1, (int) std::floor((p.x - RX) / RW * (float) L)); const auto q = kLane[lane]; float v = juce::jlimit(q.lo, q.hi, q.lo + (q.hi - q.lo) * (LY + LH - p.y) / (LH - 4)); if (lane == Ratchet || lane == Pitch || lane == Cond) v = std::round(v); if (q.lo < 0 && std::abs(v) < (q.hi - q.lo) * .03f) v = 0;
			auto s = step(sel(), i); s.set(lane, v); if (lane == Vel) s.on = v > .02f; else if (lane == Cond) s.on = true; put(sel(), i, s); meetWait = 0;
		}
		else if (what == soundEdit) { setParam(tp(hs, P::Start), juce::jlimit(0.0f, .98f, (p.x - RX - 4) / (SW - 8))); auto& d = tp(hs, P::Decay); setParam(d, d.convertFrom0to1(clip01(1 - (p.y - SY - 16) / (SH - 22)))); }
		else if (what == filterEdit) { auto& c = tp(hs, P::Cutoff); setParam(c, c.convertFrom0to1(clip01((p.x - FX) / FW))); setParam(tp(hs, P::Reso), clip01(1 - (p.y - SY - 10) / (SH - 20))); }
		else if (what == amount) { float v = juce::jlimit(-1.0f, 1.0f, from + (startY - p.y) / (e.mods.isShiftDown() ? 600.0f : 120.0f)); if (std::abs(v) < .02f) v = 0; m.amount[(size_t) hs][(size_t) hd] = v; }
		else if (what == rate) m.rate[(size_t) hs] = juce::jlimit(0, 10, juce::roundToInt(from + (startY - p.y) / 14));
	}
	void mouseUp(const juce::MouseEvent&) override { if (what == soundEdit) { tp(hs, P::Start).endChangeGesture(); tp(hs, P::Decay).endChangeGesture(); } else if (what == filterEdit) { tp(hs, P::Cutoff).endChangeGesture(); tp(hs, P::Reso).endChangeGesture(); } what = none; }
	void mouseDoubleClick(const juce::MouseEvent& e) override { const auto p = at(e); if (page == 1) for (int s = 0; s < kSources; ++s) for (int d = 0; d < kTargets; ++d) if (cell(s, d).contains(p)) proc.mods[(size_t) sel()].amount[(size_t) s][(size_t) d] = 0.0f; }
	void mouseMove(const juce::MouseEvent& e) override
	{
		const auto p = at(e); S t;
		if (p.x < 356) t = "Click a dot: turn the step on or off"; else if (p.x < 380) t = "Click: mute"; else if (p.x < 612) t = "Click: select the ring. Drop a WAV here to change its sound"; else if (p.y >= SY) t = p.x < RX + SW ? "Drag sideways: Start. Drag up or down: Decay" : "Drag: Cutoff and Reso"; else if (page == 0 && p.y >= LY) t = "Drag: draw the values of the steps"; else if (page == 1 && p.y > 116) t = "Drag: amount or rate. Double-click: zero";
		setTooltip(t);
	}
};

// ---------------------------------------------------------------- manopole
struct OrbitDrumEditor::SoundDial : cex::panel::Dial
{
	P& proc; int t, target;                                      // target < 0 = nessuna modulazione
	SoundDial(P& p, int track, int which) : cex::panel::Dial(*p.apvts.getParameter(P::trackId(track, which)), P::kTrackIds[which], 15), proc(p), t(track), target(which < kTargets ? which : -1) { window = 46; namePx = 10.5f; valuePx = 11; }
	juce::String name() const override { return param.getName(64).fromFirstOccurrenceOf(" ", false, false); }
	void paint(G& g) override
	{
		cex::panel::Dial::paint(g); if (target < 0) return; int n = 0;
		for (size_t s = 0; s < kSources; ++s) if (const float a = proc.mods[(size_t) t].amount[s][(size_t) target]; std::abs(a) > .004f) { const float u = norm(), v = clip01(u + a * .5f), q = 19 + 3.5f * (float) n++; juce::Path p; p.addCentredArc((float) getWidth() / 2, cy, q, q, 0, kA0 + kAR * juce::jmin(u, v) + kPi / 2, kA0 + kAR * juce::jmax(u, v) + kPi / 2, true); g.setColour(kSrc[s]); g.strokePath(p, juce::PathStrokeType(2.4f)); }
	}
};
// le manopole dell'anello: il loro valore sta nel pattern, non in un parametro
struct OrbitDrumEditor::RingDial : juce::Component, juce::SettableTooltipClient
{
	P& proc; int which; float pos = 0, last = 0; bool dragging = false; static constexpr float r = 15, cy = 31; juce::String seen;
	RingDial(P& p, int w) : proc(p), which(w) { setTitle(names[w]); setTooltip("Saved in the pattern, for the selected ring"); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setSize(104, 118); }
	static constexpr const char* names[5] { "Steps", "Rate", "Rotate", "Auto rot", "Swing" }; static constexpr float lo[5] { 1, 0, -32, -16, 0 }, hi[5] { 64, 8, 32, 16, .5f }, def[5] { 16, 4, 0, 0, 0 };
	void place(int x, int y) { setTopLeftPosition(x - 52, y - (int) cy); }
	float get() const { const auto q = proc.bank.ring(proc.pattern(), proc.track); return which == 0 ? (float) q.steps : which == 1 ? (float) q.rate : which == 2 ? (float) q.rotate : which == 3 ? (float) q.autoRot : q.swing; }
	void set(float v) { v = juce::jlimit(lo[which], hi[which], v); auto q = proc.bank.ring(proc.pattern(), proc.track); const int i = juce::roundToInt(v); if (which == 0) q.steps = i; else if (which == 1) q.rate = i; else if (which == 2) q.rotate = i; else if (which == 3) q.autoRot = i; else q.swing = v; proc.bank.setRing(proc.pattern(), proc.track, q); repaint(); }
	juce::String shown() const { const float v = get(); return which == 1 ? S(kRateNames[juce::roundToInt(v)]) : which == 4 ? S(juce::roundToInt(v * 100)) + "%" : which == 0 ? S(juce::roundToInt(v)) : signedInt(juce::roundToInt(v)); }
	void refresh() { const auto s = shown(); if (s != seen) { seen = s; repaint(); } }
	bool hitTest(int x, int y) override { return std::hypot((float) x - 52, (float) y - cy) < r + 6; }
	void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) return; dragging = true; pos = get(); last = e.position.y; }
	void mouseDrag(const juce::MouseEvent& e) override { if (! dragging) return; pos = juce::jlimit(lo[which], hi[which], pos + (last - e.position.y) / (e.mods.isShiftDown() ? 1400.0f : 180.0f) * (hi[which] - lo[which])); last = e.position.y; set(pos); }
	void mouseUp(const juce::MouseEvent&) override { dragging = false; }
	void mouseDoubleClick(const juce::MouseEvent&) override { set(def[which]); }
	void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const float d = w.isReversed ? -w.deltaY : w.deltaY; if (! dragging && d != 0) set(get() + (which < 4 ? (d > 0 ? 1.0f : -1.0f) : d * .04f)); }
	void paint(G& g) override
	{
		const float x = 52, u = (get() - lo[which]) / (hi[which] - lo[which]), a = kA0 + kAR * u; g.setColour(ivory); for (int i = 0; i <= 20; ++i) { const float q = kA0 + kAR * (float) i / 20; g.drawLine({ polar(x, cy, r + 5, q), polar(x, cy, r + 5 + (i % 5 ? 4.0f : 8.0f), q) }, i % 5 ? 1.0f : 1.6f); }
		knobCap(g, x, cy, r, a); text(g, S(names[which]).toUpperCase(), x, cy + r + 22, bahn(10.5f, true, .8f), ivory); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(x - 23, cy + r + 32, 46, 18, 2); text(g, shown(), x, cy + r + 41.5f, bahn(11), phosphor);
	}
};

// ---------------------------------------------------------------- tasti
struct OrbitDrumEditor::Button : juce::Component, juce::SettableTooltipClient
{
	juce::String lab; std::function<void(const juce::MouseEvent&)> go; std::function<bool()> lit; int track = -1; std::function<bool()> dim; int seen = -1;
	Button(const juce::String& s, std::function<void(const juce::MouseEvent&)> f, const juce::String& tip = {}) : lab(s), go(std::move(f)) { setTitle(s); setTooltip(tip); setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	int state() const { return (lit && lit() ? 1 : 0) + (dim && dim() ? 2 : 0); }
	void refresh() { if (state() != seen) { seen = state(); repaint(); } }
	void mouseDown(const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { go(e); refresh(); } }
	void paint(G& g) override { drawKey(g, getLocalBounds().toFloat().withHeight(track < 0 ? (float) getHeight() : 26.0f), lab, lit && lit(), true, 12); if (track >= 0) { g.setColour(kCol[track].withAlpha(dim() ? .2f : 1.0f)); g.fillRect(6, 27, 38, 2); } }
};
struct OrbitDrumEditor::PatternKey : cex::panel::Key
{
	P& proc; int n, seen = -1;
	PatternKey(P& p, int i) : cex::panel::Key(*p.apvts.getParameter("pattern"), "pattern", (float) (i + 1), false, S(i + 1)), proc(p), n(i) {}
	int state() const { return (proc.bank.used(n) ? 1 : 0) + (proc.running && proc.patternNow == n ? 2 : 0); }
	void refresh() { if (const int s = state(); s != seen) { seen = s; repaint(); } }
	void paint(G& g) override { cex::panel::Key::paint(g); const int s = state(); if (s & 1) { g.setColour(lit() ? rgb(0x17181a) : phosphor); circ(g, 37, 7, 2); } if (s & 2) { g.setColour(phosphor); g.fillRect(8, 22, 27, 2); } }
};
struct OrbitDrumEditor::Meter : juce::Component
{
	P& proc; float v = -1; Meter(P& p) : proc(p) { setInterceptsMouseClicks(false, false); }
	void refresh() { const float n = clip01((dbOf(proc.fxPeak) + 48) / 54); if (std::abs(n - v) > .01f) { v = n; repaint(); } }
	void paint(G& g) override { for (int i = 0; i < 14; ++i) { g.setColour((float) i / 14 < v ? rgb(i > 11 ? 0xff5a3a : 0x5fe08e) : offBar); g.fillRect(i * 8, 0, 6, 10); } }
};
struct OrbitDrumEditor::Name : juce::Component
{
	juce::String s; C c; Name() { setInterceptsMouseClicks(false, false); }
	void set(const juce::String& n, C k) { if (n != s || k != c) { s = n; c = k; repaint(); } }
	void paint(G& g) override { g.setFont(f(12.5f, true)); g.setColour(c); g.drawText(s, getLocalBounds(), juce::Justification::centredLeft, true); }
};
struct OrbitDrumEditor::ClipBox : juce::Component, juce::SettableTooltipClient
{
	OrbitDrumEditor& ed; bool dragging = false;
	ClipBox(OrbitDrumEditor& e) : ed(e) { setTitle("MIDI clip"); setTooltip("Drag to a track: the pattern as a MIDI clip, up to 16 bars. Notes 36-43, one for each ring."); setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (dragging || e.getDistanceFromDragStart() < 5) return; const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Cex OrbitDrum P" + S(ed.proc.pattern() + 1) + (ed.proc.fill() ? " Fill" : "") + ".mid"); if (! writeClip(ed.proc, file)) { ed.say("cannot write the MIDI clip"); return; }
		dragging = true; juce::Component::SafePointer<ClipBox> me(this); juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this, [me] { if (me != nullptr) me->dragging = false; });
	}
	void paint(G& g) override { const auto r = getLocalBounds().toFloat().reduced(1); g.setColour(rgb(0x0b0f0c)); g.fillRoundedRectangle(r, 3); juce::Path p, q; p.addRoundedRectangle(r, 3); const float ds[] { 4, 3 }; juce::PathStrokeType(1.3f).createDashedStroke(q, p, ds, 2); g.setColour(phosphor); g.fillPath(q); text(g, S::fromUTF8("drag the MIDI clip out  \xe2\x80\xba"), (float) getWidth() / 2, (float) getHeight() / 2, f(12, true), phosphor); }
};
bool OrbitDrumEditor::writeClip(const OrbitDrumProcessor& p, const juce::File& file)
{
	double beats = 0; auto s = p.clip(beats); s.addEvent(juce::MidiMessage::endOfTrack(), beats * 960); juce::MidiFile m; m.setTicksPerQuarterNote(960); m.addTrack(s); file.deleteFile(); juce::FileOutputStream o(file); return o.openedOk() && m.writeTo(o);
}

// ---------------------------------------------------------------- montaggio
namespace { struct Clip { bool full = false, fill = false; std::array<uint64_t, 2 * kTracks * kSteps> cell {}; std::array<Ring, kTracks> ring; }; Clip clipboard; }        // vale per tutte le finestre aperte

OrbitDrumEditor::OrbitDrumEditor(OrbitDrumProcessor& p) : AudioProcessorEditor(p), proc(p)
{
	setOpaque(true); addAndMakeVisible(content); content.setSize(W, H); auto put = [this](juce::Component& c, int x, int y, int w, int h) { content.addAndMakeVisible(c); c.setBounds(x, y, w, h); };
	plate = std::make_unique<Plate>(); put(*plate, 0, 0, W, H); screen = std::make_unique<Screen>(p, *this); put(*screen, 48, 66, 1104, 318);
	auto btn = [&](const S& s, int x, int y, int w, int h, std::function<void(const juce::MouseEvent&)> go, const S& tip = {}) { auto* b = buttons.add(new Button(s, std::move(go), tip)); put(*b, x, y, w, h); return b; };
	// anello
	for (int t = 0; t < kTracks; ++t) { auto* b = btn(kTrackNames[t], 44 + t % 4 * 53, 430 + t / 4 * 29, 50, 29, [this, t](const auto&) { select(t); }, "MIDI note " + S(P::kNote + t)); b->track = t; b->lit = [this, t] { return proc.track == t; }; b->dim = [this, t] { return screen->muted(t); }; }
	for (int i = 0; i < 5; ++i) { auto* d = rings.add(new RingDial(p, i)); content.addAndMakeVisible(d); d->place(78 + i % 3 * 71, i < 3 ? 524 : 622); }
	auto key = [&](const char* id, const char* s, int x, int y, int w, int h, float v, bool tog, const char* tip = "") { auto* k = keys.add(new cex::panel::Key(*p.apvts.getParameter(id), id, v, tog, s)); k->setTooltip(tip); put(*k, x, y, w, h); };
	key("divide", "Meter", 192, 606, 56, 24, 0, false, "Every ring counts sixteenths"); key("divide", "Divide", 192, 632, 56, 24, 1, false, "Every ring fills one bar with its steps");
	for (int t = 0; t < kTracks; ++t) { const auto id = P::trackId(t, P::Mute); auto* k = mutes.add(new cex::panel::Key(*p.apvts.getParameter(id), P::kTrackIds[P::Mute], 1, true, "Mute")); put(*k, 192, 658, 56, 24); }
	// suono
	name = std::make_unique<Name>(); put(*name, 290, 430, 152, 26);
	btn("Load", 450, 430, 34, 26, [this](const juce::MouseEvent& e) {
		const int t = proc.track; if (e.mods.isAltDown()) { proc.resetSound(t); say("built-in sound"); return; }
		chooser = std::make_unique<juce::FileChooser>("Sound for " + S(kTrackNames[t]), juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, t](const juce::FileChooser& c) { if (const auto q = c.getResult(); q.existsAsFile()) if (const auto m = proc.loadSound(t, q); m.isNotEmpty()) say(m); });
	}, "Choose a file. Alt+click: back to the built-in sound");
	btn("Hear", 486, 430, 36, 26, [this](const auto&) { proc.hear(proc.track); }, "Play the track once");
	constexpr int order[9] { P::Tune, P::Start, P::Decay, P::Level, P::Pan, P::Cutoff, P::Reso, P::Drive, P::Send };
	for (int t = 0; t < kTracks; ++t) for (int i = 0; i < 9; ++i) { auto* d = sounds.add(new SoundDial(p, t, order[i])); content.addAndMakeVisible(d); d->place(304 + i % 5 * 48, i < 5 ? 498 : 606); }
	// pattern
	for (int i = 0; i < kPatterns; ++i) put(*keys.add(new PatternKey(p, i)), 546 + juce::roundToInt((float) (i % 4) * 45.5f), 430 + i / 4 * 30, 43, 27);
	key("fill", "Fill", 546, 558, 88, 30, 1, true, "The other version of the pattern, at once. Edit it while Fill is on"); key("rec", "Rec", 638, 558, 88, 30, 1, true, "While playing, notes 36-43 write steps");
	btn("Copy", 546, 592, 58, 26, [this](const auto&) { auto& c = clipboard; const int q = proc.pattern(); c.full = true; c.fill = proc.bank.hasFill(q); for (int v = 0; v < 2; ++v) for (int t = 0; t < kTracks; ++t) for (int i = 0; i < kSteps; ++i) c.cell[(size_t) ((v * kTracks + t) * kSteps + i)] = proc.bank.raw(q, v > 0, t, i); for (int t = 0; t < kTracks; ++t) c.ring[(size_t) t] = proc.bank.ring(q, t); say("pattern copied"); }, "The whole pattern");
	btn("Paste", 607, 592, 58, 26, [this](const auto&) { const auto& c = clipboard; if (! c.full) { say("nothing to paste"); return; } const int q = proc.pattern(); for (int v = 0; v < 2; ++v) for (int t = 0; t < kTracks; ++t) for (int i = 0; i < kSteps; ++i) proc.bank.putRaw(q, v > 0, t, i, c.cell[(size_t) ((v * kTracks + t) * kSteps + i)]); proc.bank.setFill(q, c.fill); for (int t = 0; t < kTracks; ++t) proc.bank.setRing(q, t, c.ring[(size_t) t]); say("pattern pasted"); }, "The whole pattern");
	auto clear = [this] { for (int i = 0; i < kSteps; ++i) proc.bank.put(proc.pattern(), proc.fill(), proc.track, i, {}); };
	btn("Clear", 668, 592, 58, 26, [this, clear](const auto&) { clear(); say("ring cleared"); }, "The selected ring");
	btn("Random", 546, 622, 88, 26, [this, clear](const auto&) { clear(); auto& r = juce::Random::getSystemRandom(); const float d = .2f + r.nextFloat() * .35f; for (int i = 0; i < proc.bank.ring(proc.pattern(), proc.track).steps; ++i) if (r.nextFloat() < d * (i % 4 ? 1.0f : 1.5f)) { Step s; s.on = true; s.set(Vel, .4f + r.nextFloat() * .6f); s.set(Prob, r.nextFloat() < .25f ? .6f : 1.0f); s.set(Ratchet, r.nextFloat() < .08f ? 2.0f : 1.0f); proc.bank.put(proc.pattern(), proc.fill(), proc.track, i, s); } }, "New steps in the selected ring");
	btn("Even", 638, 622, 88, 26, [this](const auto&) { const int q = proc.pattern(), t = proc.track, L = proc.bank.ring(q, t).steps; std::vector<Step> a; for (int i = 0; i < L; ++i) if (const auto s = proc.bank.get(q, proc.fill(), t, i); s.on) a.push_back(s); if (a.empty()) return; const int n = (int) a.size(); for (int i = 0, j = 0; i < L; ++i) proc.bank.put(q, proc.fill(), t, i, i * n % L < n && j < n ? a[(size_t) j++] : Step()); }, "Spread the hits of the ring as evenly as possible");
	clipBox = std::make_unique<ClipBox>(*this); put(*clipBox, 546, 654, 180, 28);
	// macro ed effetti
	auto dial = [&](const char* id, int x, int y, const char* tip = "") { struct D : cex::panel::Dial { using cex::panel::Dial::Dial; juce::String name() const override { return param.getName(64).replace("FX ", ""); } }; auto* d = dials.add(new D(*p.apvts.getParameter(id), id, 15)); d->window = 46; d->namePx = 10.5f; d->valuePx = 11; d->setTooltip(tip); content.addAndMakeVisible(d); d->place(x, y); };
	int i = 0; for (const char* s : { "mswing", "chance", "mrotate", "mcutoff", "mdecay", "out" }) { dial(s, 779 + i % 3 * 65, i < 3 ? 498 : 606); ++i; } i = 0; for (const char* s : { "fxtime", "fxfeedbk", "fxdelay", "fxreverb", "fxsize", "fxduck" }) { dial(s, 991 + i % 3 * 68, i < 3 ? 498 : 606, i == 5 ? "The effects step back while the rings on 1/2 play" : ""); ++i; }
	meter = std::make_unique<Meter>(p); put(*meter, 1046, 438, 112, 10);
	select(p.track); timerCallback(); const int w = p.editorWidth; setResizable(true, true); getConstrainer()->setFixedAspectRatio((double) W / H); setResizeLimits(720, 432, 2400, 1440); setSize(w, w * H / W); startTimerHz(40);
}
OrbitDrumEditor::~OrbitDrumEditor() { stopTimer(); }
void OrbitDrumEditor::resized() { content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); proc.editorWidth = getWidth(); }
void OrbitDrumEditor::showPage(int p) { screen->page = p; screen->repaint(); }
void OrbitDrumEditor::say(const juce::String& s) { screen->message = s; screen->until = juce::Time::getMillisecondCounter() + 2000; }
void OrbitDrumEditor::select(int t) { proc.track = t; for (int i = 0; i < sounds.size(); ++i) sounds[i]->setVisible(i / 9 == t); for (int i = 0; i < mutes.size(); ++i) mutes[i]->setVisible(i == t); }
int OrbitDrumEditor::trackAt(int x, int y) const { const float k = (float) W / (float) juce::jmax(1, getWidth()), px = (float) x * k, py = (float) y * k; if (px > 362 && px < 612 && py >= 108 && py < 376) return juce::jlimit(0, kTracks - 1, (int) ((py - 108) / 33.5f)); if (px > 44 && px < 256 && py >= 430 && py < 488) return juce::jlimit(0, 7, (int) ((px - 44) / 53) + (py >= 459 ? 4 : 0)); return proc.track; }
bool OrbitDrumEditor::isInterestedInFileDrag(const juce::StringArray& q) { return ! q.isEmpty() && juce::File(q[0]).hasFileExtension("wav;aif;aiff;flac"); }
void OrbitDrumEditor::filesDropped(const juce::StringArray& q, int x, int y)
{
	const int t = trackAt(x, y); dropTrack = -1; repaint(); int n = 0;                     // piu' file insieme: uno per traccia, da quella in poi
	for (const auto& s : q) { if (t + n >= kTracks) break; if (const auto m = proc.loadSound(t + n, juce::File(s)); m.isNotEmpty()) { say(m); return; } ++n; } select(t); say(n == 1 ? S(kTrackNames[t]) + " loaded" : S(n) + " sounds loaded");
}
void OrbitDrumEditor::paintOverChildren(juce::Graphics& g)
{
	if (dropTrack < 0) return; g.addTransform(juce::AffineTransform::scale((float) getWidth() / (float) W)); const auto c = kCol[dropTrack]; g.setColour(c); g.drawRoundedRectangle(362, 107 + (float) dropTrack * 33.5f, 242, 33, 3, 2); g.setColour(glass.withAlpha(.9f)); g.fillRoundedRectangle(RX, Screen::SY, Screen::SW, Screen::SH, 3); g.setColour(c); g.drawRoundedRectangle(RX, Screen::SY, Screen::SW, Screen::SH, 3, 2); text(g, "drop: new sound for " + S(kTrackNames[dropTrack]), RX + Screen::SW / 2, Screen::SY + Screen::SH / 2, f(14, true), c);
}
void OrbitDrumEditor::timerCallback()
{
	screen->advance(); meter->refresh(); for (auto* r : rings) r->refresh(); for (auto* b : buttons) b->refresh(); for (auto* k : keys) if (auto* q = dynamic_cast<PatternKey*>(k)) q->refresh();
	const int t = proc.track; if (sounds[t * 9]->isVisible() == false) select(t); for (int i = 0; i < 9; ++i) sounds[t * 9 + i]->repaint(); const auto& n = proc.soundName(t); name->set(proc.sound(t).builtin ? S(kTrackNames[t]).toLowerCase() + ", built-in" : n, kCol[t]);
}
