// L'orologio di Cex RandomSeq: passi agganciati alla DAW o liberi, note precise al campione.
#pragma once
#include "Chance.h"
#include "../permute/Player.h"

namespace cexrq {
using Clock = cexpm::Clock; using Tone = cexpm::Tone;
constexpr double kClock[4] { 1, .5, .25, .125 }, kRange[3] { 4, 1, .25 };
inline double stepBeats(const Settings& s) { return (s.sync ? kClock[s.clock] : 1.0) * kRange[s.range]; }

class Player
{
public:
	void prepare(double rate) { sr = rate; live = false; own = pos = 0; queued = 0; }
	Brain brain; Builder builder; bool running = false; double pos = 0, beats = 0;       // pos: passi dall'inizio del brano; beats: battiti suonati in tutto

	// n campioni da c.ppq in poi. note(campione, voce, altezza, velocity, durata), step(Step), halt() = ferma tutto subito
	template <typename Note, typename Log, typename Halt> void run(Clock c, int n, const Settings& s, Note&& note, Log&& log, Halt&& halt)
	{
		if (! s.sync) c.bpm = s.rate; const double sb = stepBeats(s), ps = c.bpm / 60 / sr; const bool on = s.play && (! s.sync || c.playing); running = on;
		if (! on || synced != s.sync) { if (live) halt(); live = false; queued = 0; own = 0; synced = s.sync; if (! on) { pos = (s.sync ? c.ppq : 0) / sb; if (s.sync || pos == 0) brain.jump((int64_t) std::ceil(pos - 1e-3)); return; } }
		double b = own; const double ll = c.loopEnd - c.loopStart; const bool lp = s.sync && c.loop && ll > 1e-6; bool fresh = ! live;
		if (s.sync) {
			b = c.ppq; if (lp && live && last < c.loopEnd && b >= c.loopEnd - 1e-9 && b < c.loopEnd + c.block) b -= ll;
			if (live) { const double p = pos * sb; if (std::abs(b - p) < .02) b = p + (b - p) * .05; else { fresh = true; queued = 0; halt(); } }
		}
		if (std::abs(sb - was) > 1e-9) { if (live) { fresh = true; if (! s.sync) b = own = 0; } was = sb; }
		if (fresh) brain.jump((int64_t) std::ceil(b / sb - 1e-3)); live = true; last = b; int guard = 0;
		for (int i = 0; i < n;) {
			const bool in = lp && b < c.loopEnd - 1e-9; const int m = in ? std::clamp((int) std::ceil((c.loopEnd - b) / ps - 1e-6), 1, n - i) : n - i; const double end = std::min(b + m * ps, in ? c.loopEnd : 1e18);
			for (double t; (t = ((double) brain.next + brain.late) * sb) < end - 1e-9 && guard < 256; ++guard) {
				const double at = i + std::max(0.0, (t - b) / ps); Step q = brain.tick(s, builder); q.beat = beats + at * ps; q.length = sb; log(q);
				for (int k = 0; k < q.n; ++k) { const auto& h = q.hit[(size_t) k]; if (s.on[h.voice] && h.pitch >= 0 && h.pitch < 128 && queued < (int) queue.size()) queue[(size_t) queued++] = { at + h.at / q.speed * sb / ps, std::max(.01 * sr, sb / ps * s.gate / 100), h.voice, h.pitch, h.vel }; }
			}
			i += m; b += m * ps;
			if (in && b >= c.loopEnd - 1e-9) {
				b = c.loopStart + std::max(0.0, b - c.loopEnd); last = b; const double k = ll / sb;       // un loop di passi interi non perde lo spostamento di Jitter
				if (std::abs(k - std::round(k)) < 1e-6 && std::abs(c.loopStart / sb - std::round(c.loopStart / sb)) < 1e-6) brain.next -= (int64_t) std::llround(k); else brain.jump((int64_t) std::ceil(c.loopStart / sb - 1e-3));
			}
		}
		for (;;) { int k = -1; for (int i = 0; i < queued; ++i) if (std::floor(queue[(size_t) i].at + .5) < n && (k < 0 || queue[(size_t) i].at < queue[(size_t) k].at)) k = i; if (k < 0) break; const auto q = queue[(size_t) k]; note(std::clamp((int) std::floor(q.at + .5), 0, n - 1), q.voice, q.pitch, q.vel, q.len); for (int i = k; i < queued - 1; ++i) queue[(size_t) i] = queue[(size_t) i + 1]; --queued; }
		for (int i = 0; i < queued; ++i) queue[(size_t) i].at -= n; beats += n * ps; pos = b / sb; if (! s.sync) own = b;
	}
private:
	struct Q { double at, len; int voice, pitch, vel; }; std::array<Q, 256> queue {}; int queued = 0; double sr = 48000, own = 0, last = 0, was = 0; bool live = false, synced = true;
};
}
