// Il sequencer di Cex AmenBreak: i 64 passi della variazione giusta, precisi al campione.
// Stesse regole di sequencer.genexpr del device M4L, ma a eventi.
#pragma once
#include "Break.h"

namespace cexam {
struct Clock { double ppq = 0, bpm = 120; bool playing = false, loop = false; double loopStart = 0, loopEnd = 0, block = .5; };      // block = durata del blocco in battiti
struct Hit { int at = 0, sound = 0; float vel = 0; };
struct Play { bool run = true, sync = true, fill = false, stutter = false; int pattern = 0, speed = 1, repeat = 2, keep = 0; std::array<bool, kSounds> mute {}; Chop chop; };      // keep 1-16 = sempre quella variazione

inline int variationOf(const Play& q, int64_t bar) { if (q.fill) return kFill; if (q.keep > 0) return std::min(q.keep, kVariations) - 1; const int n = kRepeatBars[q.repeat]; return n ? mod(floorDiv(bar, n), kVariations) : 0; }

class Player
{
public:
	void prepare(double rate) { sr = rate; stop(); own = 0; slice = -1; }
	void setSlice(int i) { if (i != slice) { slice = i; inSlice = 0; fresh = true; } }      // il quarto del break suonato da una nota; -1 = nessuno
	struct Shown { bool on = false; double pos = 0; int64_t bar = 0; int variation = 0, pattern = 0; };
	const Shown& shown() const { return sh; }

	// n <= 256 campioni; i colpi escono in ordine di tempo per ogni suono
	template <typename Out> void run(Clock c, int n, const Bank& bank, const Play& q, Out&& out)
	{
		const double ps = c.bpm / 60 / sr; const int spb = kStepsPerBeat[q.speed], L = kSliceSteps[q.chop.slice]; const bool notes = slice >= 0, on = notes || (q.run && (! q.sync || c.playing));
		if (! (q.run && ! q.sync)) own = 0;
		if (! on) { stop(); pat = q.pattern; sh.on = false; sh.pattern = pat; pos = c.ppq; return; }
		double b = own; const double ll = c.loopEnd - c.loopStart; const bool lp = q.sync && c.loop && ll > 1e-6 && ! notes;
		if (q.sync) {
			b = c.ppq; if (live && std::abs(b - pos) < .02) b = pos + (b - pos) * .05;                 // l'incertezza dell'host non sposta i colpi
			if (lp && live && last < c.loopEnd && b >= c.loopEnd - 1e-9 && b < c.loopEnd + c.block) b -= ll;
		}
		live = true; const double st = ps * spb;
		for (int i = 0; i < n;) {
			int m = n - i; double cut = 1e18, p; const bool in = lp && b < c.loopEnd - 1e-9; if (in) cut = (c.loopEnd - b) * spb;
			if (notes) { if (inSlice >= 4 - 1e-9) inSlice = std::max(0.0, inSlice - 4); p = slice * 4 + inSlice; cut = 4 - inSlice; stut = false; }
			else {
				p = b * spb; if (q.stutter && ! stut) { stut = true; from = L * std::floor(p / L + 1e-9); } if (! q.stutter) stut = false;
				if (stut) { double r = std::fmod(p - from, (double) L); if (r < 0) r += L; if (r > L - 1e-9) r = 0; p = from + r; cut = std::min(cut, L - r); }
				cut = std::min(cut, 16 * (std::floor(p / 16 + 1e-9) + 1) - p);
			}
			const bool whole = cut <= m * st; if (whole) m = std::clamp((int) std::ceil(cut / st - 1e-6), 1, m);
			const auto bar = (int64_t) std::floor(p / 16 + 1e-9); if (bar != barNow || notes || b < last - .01) { barNow = bar; pat = q.pattern; }
			piece(i, m, p, whole ? p + cut - 1e-9 : p + (m - 1) * st, st, notes ? kPlain : variationOf(q, bar), spb * c.bpm / 60, bank, q, out);
			last = b; b += m * ps; if (notes) inSlice += m * st; i += m; if (in && b >= c.loopEnd - 1e-9) b -= ll;
		}
		pos = b; if (! q.sync) own = b;
	}
private:
	void stop() { live = false; fresh = true; stut = false; barNow = INT64_MIN; }
	template <typename Out> void piece(int i0, int m, double p0, double p1, double st, int v, double stepsPerSecond, const Bank& bank, const Play& q, Out&& out)
	{
		double pl = at; auto k = (int64_t) std::floor(pl); if (const double d = p0 - at; fresh || d < 0 || d > .5) { pl = p0 - .004 * stepsPerSecond; k = (int64_t) std::floor(p0 + 1e-9); fresh = false; }
		for (; k <= (int64_t) std::floor(p1); ++k) {
			const auto w = cook(bank, pat, q.chop, v, mod(k, kSteps));
			for (const auto& r : w.row) if (r.vel > 0 && ! q.mute[(size_t) r.sound]) for (int h = 0; h < r.hits; ++h) {
				const double te = (double) k + w.late + h * (1 - w.late) / r.hits; if (te <= pl || te > p1) continue;
				out(Hit { i0 + std::clamp((int) std::ceil((te - p0) / st - 1e-6), 0, m - 1), r.sound, (float) (r.vel * (1 - .12 * h)) });
			}
		}
		at = p1; sh.on = true; sh.pos = p1 - 64 * std::floor(p1 / 64); sh.bar = (int64_t) std::floor(p1 / 16); sh.variation = v; sh.pattern = pat;
	}
	double sr = 48000, own = 0, pos = 0, last = 0, at = 0, from = 0, inSlice = 0; bool live = false, fresh = true, stut = false; int slice = -1, pat = 0; int64_t barNow = INT64_MIN; Shown sh;
};
}
