// Il sequencer di Cex OrbitDrum: otto anelli indipendenti, colpi precisi al campione.
// Stesse regole di sequencer.genexpr del device M4L, ma a eventi: ogni pezzo di blocco cerca i colpi che ci cadono dentro.
#pragma once
#include "Pattern.h"

namespace cexod {
struct Clock { double ppq = 0, bpm = 120, bar = 4, barStart = 0; bool playing = false, loop = false; double loopStart = 0, loopEnd = 0, block = .5; };      // block = durata del blocco in battiti
struct Hit { int at = 0, track = 0; float vel = 0, pitch = 0, cut = 0, pan = 0; bool fromStep = true; };
struct Rand { uint32_t s = 0x9E3779B9u; double next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s * (1.0 / 4294967296.0); } };

class Sequencer
{
public:
	struct Play { int pattern = 0; bool fill = false, divide = false; double swing = 0, chance = 1; int rotate = 0; std::array<bool, kTracks> mute {}; };
	struct Shown { int step = -1, offset = 0; double frac = 0; int64_t k = 0; };
	void prepare(double rate) { sr = rate; stop(); }
	void stop() { running = false; barNow = -1e18; for (auto& t : tr) { t.fresh = true; t.left = 0; t.shown.step = -1; } }
	int playing() const { return pat; }
	const Shown& shown(int t) const { return tr[(size_t) t].shown; }
	double beat() const { return pos; }

	// n <= 64 campioni. I colpi vanno in out, in ordine di tempo per ogni traccia
	template <typename Out> void run(Clock c, int n, const Bank& bank, const Play& q, Out&& out)
	{
		if (! c.playing) { stop(); pat = q.pattern; pos = c.ppq; return; }
		const double ps = c.bpm / 60 / sr; double p = c.ppq; const double ll = c.loopEnd - c.loopStart; const bool lp = c.loop && ll > 1e-6;
		if (running && std::abs(p - pos) < .02) p = pos + (p - pos) * .05;      // l'incertezza dell'host non sposta i colpi
		if (lp && running && last < c.loopEnd && p >= c.loopEnd - 1e-9 && p < c.loopEnd + c.block) p -= ll;
		running = true;
		for (int i = 0; i < n;) {
			int m = n - i; const bool in = lp && p < c.loopEnd - 1e-9; if (in) m = std::min(m, std::max(1, (int) std::ceil((c.loopEnd - 1e-9 - p) / ps)));
			const auto b = (int64_t) std::floor((p - c.barStart) / c.bar + 1e-7); const double at = c.barStart + (double) b * c.bar;
			if (std::abs(at - barNow) > .001 || p < last - .01) { barNow = at; pat = q.pattern; }      // battuta nuova, o la stessa ripresa da capo in un loop
			m = std::min(m, std::max(1, (int) std::ceil((c.barStart + ((double) b + 1) * c.bar - p) / ps - 1e-6)));
			for (int t = 0; t < kTracks; ++t) track(t, i, m, p, ps, c, in, bank, q, out);
			last = p; p += m * ps; i += m; if (in && p >= c.loopEnd - 1e-9) p -= ll;
		}
		pos = p;
	}
private:
	struct Track { bool fresh = true, cond = true; double at = 0; int left = 0; double next = 0, every = 1; float vel = 0; Hit hit; int64_t first = 0; Shown shown; };
	template <typename Out> void track(int t, int i0, int m, double beats, double ps, const Clock& c, bool inLoop, const Bank& bank, const Play& q, Out&& out)
	{
		auto& s = tr[(size_t) t]; const auto r = bank.ring(pat, t); const int L = r.steps; const double spb = stepsPerBeat(r, q.divide, c.bar), bps = c.bpm / 60, dp = ps * spb, p0 = beats * spb, p1 = p0 + (m - 1) * dp, lb = c.loopStart * spb, le = c.loopEnd * spb, sw = std::min(.75, r.swing + q.swing);
		double pl = s.at; bool first = false; auto from = (int64_t) std::floor(pl);
		if (s.fresh) { pl = p0 - .03 * spb * bps; first = true; s.first = (int64_t) std::floor(p0 / L); s.cond = true; s.fresh = false; s.left = 0; from = (int64_t) std::floor(p0); }       // da Play in poi: niente coda del passo prima
		else if (const double d = p0 - pl; d < 0 || d > .5) {
			pl = p0 - .003 * spb * bps; from = (int64_t) std::floor(p0);
			if (inLoop && d < 0 && std::abs(d + le - lb) < .1) { pl = std::max(pl, lb - 1e-6); s.next -= le - lb; }     // salto del loop: i colpi in anticipo dell'inizio sono gia' passati
			else s.left = 0;
		}
		auto offset = [&](double te) { return i0 + std::clamp((int) std::ceil((te - p0) / dp - 1e-6), 0, m - 1); };
		auto ratchets = [&](double until) { while (s.left > 0 && s.next <= until) { s.hit.at = offset(s.next); s.hit.vel = s.vel; if (! q.mute[(size_t) t]) out(s.hit); s.vel *= .88f; --s.left; s.next += s.every; } };
		// i passi che cadono in questo pezzo, in ordine di tempo
		struct Cand { double te; int64_t k; }; Cand list[24]; int count = 0;
		for (auto kt = from; kt <= (int64_t) std::floor(p1) + 1 && count < 24; ++kt) {
			auto k = kt; if (inLoop && std::abs((double) kt - le) < .001) k = (int64_t) std::floor(lb + .5); else if (inLoop && (double) kt > le) break;
			const auto st = step(bank, q, r, t, k); if (! st.on) continue;
			const double o = stepOffset(st[Time], k, sw), te = (double) kt + o; const bool late = first && o < 0 && kt == (int64_t) std::floor(p0) && p0 - (double) kt < std::clamp(.06 * spb * bps, .25, .5);
			if ((te > pl || late) && te <= p1) { int j = count++; while (j > 0 && list[j - 1].te > te) { list[j] = list[j - 1]; --j; } list[j] = { te, k }; }
		}
		for (int j = 0; j < count; ++j) {
			const auto [te, k] = list[j]; ratchets(te - 1e-9); const auto st = step(bank, q, r, t, k); const int cd = (int) std::lround(st[Cond]); bool good = meets(cd, floorDiv(k, L), s.first, s.cond);
			if (rnd.next() >= st[Prob] * q.chance) good = false; if (cd > 0 || st[Prob] < .995f) s.cond = good;
			if (! good || q.mute[(size_t) t]) continue;
			const int rat = (int) std::lround(st[Ratchet]); s.hit = { offset(te), t, std::max(.001f, st[Vel]), st[Pitch], st[Cut], st[Pan], true }; out(s.hit);
			s.left = rat - 1; s.every = 1.0 / rat; s.next = te + s.every; s.vel = s.hit.vel * .88f;
		}
		ratchets(p1); s.at = p1;
		const auto k = (int64_t) std::floor(p1); s.shown = { wrap((int) ((k - turnOffset(r, q.rotate, floorDiv(k, L))) % L), L), turnOffset(r, q.rotate, floorDiv(k, L)), p1 - (double) k, k };
	}
	static int64_t floorDiv(int64_t a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
	Step step(const Bank& bank, const Play& q, const Ring& r, int t, int64_t k) const { const int L = r.steps; return bank.get(pat, q.fill, t, wrap((int) ((k - turnOffset(r, q.rotate, floorDiv(k, L))) % L), L)); }
	double sr = 48000, pos = 0, last = 0; bool running = false; double barNow = -1e18; int pat = 0; Rand rnd; std::array<Track, kTracks> tr;
};
}
