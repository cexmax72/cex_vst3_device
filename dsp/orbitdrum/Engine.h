// Cex OrbitDrum: sequencer, otto voci, effetti, quattro uscite stereo.
#pragma once
#include "Space.h"
#include "Voice.h"

namespace cexod {
struct Settings { Sequencer::Play play; std::array<VoiceSet, kTracks> voice; std::array<int, kTracks> pair {}; Space::Set space; double out = -6; };
struct Note { int at, track; float vel; };

class Engine
{
public:
	void prepare(double rate) { sr = rate; seq.prepare(rate); space.prepare(rate); for (size_t t = 0; t < kTracks; ++t) voice[t].prepare(rate, 0x9E3779B9u * (uint32_t) (t + 1)); gain = -1; kGain = 1 - std::pow(.999, 44100 / rate); free = 0; count.fill(0); }
	void use(int t, const Sound* s) { voice[(size_t) t].use(s); }
	// outs: 8 canali. Le coppie mancanti (nullptr) finiscono nella prima. notes in ordine di tempo
	void process(double* const* outs, int n, Clock c, const Bank& bank, const Settings& s, const Note* notes, int numNotes)
	{
		const double ps = c.bpm / 60 / sr, target = s.out <= -59.9 ? 0 : std::pow(10, s.out / 20); if (gain < 0) gain = target; int next = 0;
		for (int i = 0; i < n; i += 64) {
			const int m = std::min(64, n - i); Hit hits[128]; int nh = 0; auto add = [&](const Hit& h) { if (nh < 128) { hits[nh++] = h; } };
			seq.run(c, m, bank, s.play, add); while (next < numNotes && notes[next].at < i + m) { const auto& e = notes[next++]; if (! s.play.mute[(size_t) e.track]) add({ std::max(0, e.at - i), e.track, e.vel, 0, 0, 0, false }); }
			// gli LFO seguono il brano; da fermi continuano da soli
			const double beat = c.playing ? seq.beat() - m * ps : free; free = c.playing ? seq.beat() : free + m * ps; c.ppq += m * ps;
			double dry[4][2][64] {}, send[2][64] {};
			for (int t = 0; t < kTracks; ++t) {
				auto& v = voice[(size_t) t]; const auto& vs = s.voice[(size_t) t]; auto& d = dry[pairOf(outs, s, t)]; int at = 0;
				auto to = [&](int e) { if (e > at) { v.render(d[0] + at, d[1] + at, send[0] + at, send[1] + at, e - at, vs, beat + at * ps, ps); at = e; } };
				for (;;) { int best = -1; for (int j = 0; j < nh; ++j) if (hits[j].track == t && (best < 0 || hits[j].at < hits[best].at)) best = j; if (best < 0) break; auto h = hits[best]; hits[best].track = -1; to(std::min(h.at, m)); v.hit(h.vel, h.pitch, h.cut, h.pan, vs, beat + at * ps); ++count[(size_t) t]; }
				to(m);
			}
			double fx[2][64] {}; space.process(send[0], send[1], dry[0][0], dry[0][1], fx[0], fx[1], m, s.space, c.bpm / 60);
			for (int j = 0; j < m; ++j) { gain += (target - gain) * kGain; for (int k = 0; k < 4; ++k) for (int q = 0; q < 2; ++q) if (auto* o = outs[k * 2 + q]) o[i + j] = (dry[k][q][j] + (k == 0 ? fx[q][j] : 0)) * gain; }
		}
	}
	Sequencer seq; std::array<Voice, kTracks> voice; Space space; std::array<int, kTracks> count {};
private:
	static size_t pairOf(double* const* outs, const Settings& s, int t) { const int p = std::clamp(s.pair[(size_t) t], 0, 3); return outs[p * 2] != nullptr && outs[p * 2 + 1] != nullptr ? (size_t) p : 0; }
	double sr = 48000, gain = -1, kGain = .001, free = 0;
};
}
