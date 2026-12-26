// Cex AmenBreak: cinque voci, Punch, Drive, Crush, Tone, Room. Stessi calcoli di voice.genexpr e fx.genexpr del device M4L.
#pragma once
#include "../orbitdrum/Sound.h"
#include "Player.h"

namespace cexam {
using cexod::Sound;
inline Sound kit(int t)                                    // i suoni interni
{
	Sound s; constexpr double R = 48000, TP = 6.283185307179586; constexpr double dur[] { .4, .35, .16, 1.1, 2.2 }, metal[] { 2768, 4145, 4982, 6102, 7331, 10814 };
	const int n = (int) (R * dur[t]); std::vector<double> x((size_t) n); cexod::Rand r; r.s += (uint32_t) t * 7919u; double ph = 0, l1 = 0, l2 = 0, pk = 0;
	for (int i = 0; i < n; ++i) {
		const double q = i / R, w = r.next() * 2 - 1; l1 += (w - l1) * .35; const double hi = w - l1; double y;
		if (t == Kick) { ph += (58 + 120 * std::exp(-q * 45)) / R; y = std::sin(TP * ph) * std::exp(-q * 13) + hi * .2 * std::exp(-q * 300); }
		else if (t < Ride) { ph += (205 + 70 * std::exp(-q * 70)) / R; y = std::sin(TP * ph) * .5 * std::exp(-q * (t == Snare ? 26 : 45)) + (hi * .6 + l1 * .3) * std::exp(-q * (t == Snare ? 15 : 38)); }
		else { double m = 0; for (double f : metal) m += std::sin(TP * f * (t == Ride ? 1 : .83) * q); const double v = m / 6 * (t == Ride ? .7 : .35) + hi * (t == Ride ? .35 : .8); l2 += (v - l2) * .5; y = (v - l2) * (std::exp(-q * (t == Ride ? 5 : 2.4)) + (t == Ride ? .8 * std::exp(-q * 60) : 0)); }
		x[(size_t) i] = y * std::min(1.0, (n - i) / 400.0); pk = std::max(pk, std::abs(x[(size_t) i]));
	}
	s.ch[0].resize((size_t) n); for (int i = 0; i < n; ++i) s.ch[0][(size_t) i] = (float) (x[(size_t) i] * .88 / pk); s.rate = R; s.finish(); return s;
}
struct VoiceSet { double tune = 0, decay = 1, level = 0; };

class Voice
{
public:
	void prepare(double rate) { sr = rate; k = 1 - std::pow(.99, 44100 / rate); fade = std::exp(-1 / (.0015 * sr)); ph = pho = far; env = go = 0; sg = -1; }
	void use(const Sound* s) { if (s != snd) { snd = s; ph = pho = far; go = 0; } }
	void hit(float vel, const VoiceSet& v) { if (snd == nullptr || snd->size() < 2) return; pho = ph; inco = inc; go = env * g; inc = std::exp2(v.tune / 12) * snd->rate / sr; ph = 0; env = 1; g = vel * vel; }
	double heard() const { return ph < far ? ph : -1; }
	void render(double* L, double* R, int n, const VoiceSet& v)
	{
		const double gain = v.level <= -69.9 ? 0 : std::pow(10, v.level / 20), len = snd ? snd->size() - 1 : 0; if (sg < 0) sg = gain;
		if (ph >= len && pho >= len) { ph = pho = far; sg += (gain - sg) * (1 - std::pow(1 - k, n)); return; }
		const bool st = snd->stereo; const double ec = v.decay < .995 ? std::exp(-6.9 / std::max(.008 * sr, v.decay * v.decay * (len + 1) / std::max(.01, inc))) : 1;
		int q0 = 0, q1 = 0; double wm = 0; if (snd->levels > 0 && inc > 1.14) { const double oc = std::log2(inc), fl = std::floor(oc); wm = std::clamp((oc - fl - .2) / .3, 0.0, 1.0); q1 = (int) std::min(fl + 1, (double) snd->levels); q0 = (int) std::min(fl, (double) snd->levels); }
		for (int i = 0; i < n; ++i) {
			double x[2] {}; for (size_t c = 0; c < (st ? 2u : 1u); ++c) {
				if (ph < len) { x[c] = read(q0, c, ph); if (wm > 0) x[c] += (read(q1, c, ph) - x[c]) * wm; x[c] *= env * g; }
				if (pho < len && go > 1e-5) x[c] += lin(snd->ch[c], pho) * go;
			}
			if (! st) x[1] = x[0]; ph = std::min(ph + inc, far); pho = std::min(pho + inco, far); env *= ec; go *= fade; sg += (gain - sg) * k; L[i] += x[0] * sg; R[i] += x[1] * sg; peak = std::max(peak, std::max(std::abs(x[0]), std::abs(x[1])) * sg);
		}
	}
	double peak = 0;
private:
	static constexpr double far = 1e9;
	static double lin(const std::vector<float>& d, double p) { const auto i = (size_t) p; if (i >= d.size()) return 0; const double a = d[i], b = i + 1 < d.size() ? d[i + 1] : 0.0f; return a + (b - a) * (p - (double) i); }
	double read(int q, size_t c, double p) const
	{
		if (q == 0) return lin(snd->ch[c], p); const auto& x = snd->dark[(size_t) q - 1][c]; p = std::ldexp(p, -q); const auto i = (int64_t) p, n = (int64_t) x.size(); auto at = [&](int64_t j) { return j < 0 || j >= n ? 0.0 : (double) x[(size_t) j]; };
		const double f = p - (double) i, a = at(i - 1), b = at(i), e = at(i + 1), d = at(i + 2), k0 = (d - a) / 6 + .5 * (b - e), k1 = .5 * (a + e) - b, k2 = e - a / 3 - .5 * b - d / 6; return ((k0 * f + k1) * f + k2) * f + b;
	}
	const Sound* snd = nullptr; double sr = 48000, k = .01, fade = .98, ph = far, pho = far, inc = 1, inco = 1, env = 0, go = 0, g = 0, sg = -1;
};

struct FxSet { double punch = .3, drive = .2, crush = 0, tone = 0, room = .15; };
class Fx
{
public:
	void prepare(double rate)
	{
		sr = rate; const double q = 44100 / rate, tp = 6.283185307179586; auto up = [&](double s) { return 1 - std::exp(-1 / (s * sr)); }; fa = up(.0005); fr = up(.03); sa = up(.02); srr = up(.06); ks = 1 - std::pow(.999, q); kt = 1 - std::exp(-tp * 900 / sr); kd = 1 - std::pow(.55, q); held = q; fresh = true;
		for (auto& l : line) l.assign((size_t) (.04 * sr) + 8); ef = es = h0 = h1 = t0 = t1 = 0; cph = 1; f = {}; quiet = 1 << 30;
	}
	double held = 1;                                    // passo di Crush: 44,1 kHz a zero, a tutte le frequenze
	void process(double* L, double* R, int n, const FxSet& s)
	{
		if (fresh) { fresh = false; c = s; } auto glide = [&](double& a, double b) { a += (b - a) * ks; }; const double ms = sr * .001;
		double in = 0; for (int i = 0; i < n; ++i) in = std::max(in, std::max(std::abs(L[i]), std::abs(R[i]))); if (in > 1e-7) quiet = 0; else if (quiet > (int) sr) { c = s; return; } else quiet += n;
		for (int i = 0; i < n; ++i) {
			glide(c.drive, s.drive); glide(c.crush, s.crush); glide(c.tone, s.tone); glide(c.punch, s.punch); glide(c.room, s.room);
			if ((i & 15) == 0) { d = 1 + c.drive * c.drive * 20; mk = std::pow(d, -.55); step = std::exp2(-4 * c.crush) * held; bits = std::exp2(15 - 12 * std::sqrt(std::max(0.0, c.crush))); gh = std::pow(10, 9 * c.tone / 20); gl = 1 / gh; }
			double x = L[i], y = R[i]; const double l = std::max(std::abs(x), std::abs(y)); ef += (l - ef) * (l > ef ? fa : fr); es += (l - es) * (l > es ? sa : srr); const double gp = 1 + c.punch * 1.2 * std::clamp((ef - es) / (ef + .001), 0.0, 1.0); x *= gp; y *= gp;
			const double nd = std::min(1.0, c.drive * 4); if (nd > 0) { x += (std::tanh(x * d) * mk - x) * nd; y += (std::tanh(y * d) * mk - y) * nd; }
			cph += step; if (cph >= 1) { cph -= std::floor(cph); h0 = std::floor(x * bits + .5) / bits; h1 = std::floor(y * bits + .5) / bits; } const double mc = std::min(1.0, c.crush * 50); x += (h0 - x) * mc; y += (h1 - y) * mc;
			t0 += (x - t0) * kt; t1 += (y - t1) * kt; x = t0 * gl + (x - t0) * gh; y = t1 * gl + (y - t1) * gh;
			const double p1 = pass(4, 3.7 * ms, x), p2 = pass(5, 5.3 * ms, y); constexpr double tm[4] { 17.3, 23.9, 29.1, 35.7 }, fb[4] { .78, .75, .71, .67 };
			for (size_t j = 0; j < 4; ++j) f[j] += (line[j].read(tm[j] * ms) - f[j]) * kd; const double hh = (f[0] + f[1] + f[2] + f[3]) * .5; for (size_t j = 0; j < 4; ++j) line[j].write((j & 1 ? p2 : p1) + fb[j] * (f[j] - hh));
			L[i] = x + (f[0] - f[2]) * c.room; R[i] = y + (f[1] - f[3]) * c.room;
		}
	}
private:
	struct Line { std::vector<float> d; size_t w = 0; void assign(size_t n) { d.assign(n, 0.0f); w = 0; } double at(size_t b) const { return d[w >= b ? w - b : w + d.size() - b]; } double read(double t) const { const auto i = (size_t) t; return at(i) + (at(i + 1) - at(i)) * (t - (double) i); } void write(double x) { d[w] = (float) x; if (++w >= d.size()) w = 0; } };
	double pass(size_t j, double t, double x) { const double a = line[j].read(t), p = x - .6 * a; line[j].write(p); return a + .6 * p; }
	std::array<Line, 6> line; std::array<double, 4> f {}; FxSet c; bool fresh = true; int quiet = 0;
	double sr = 48000, fa = 0, fr = 0, sa = 0, srr = 0, ks = 0, kt = 0, kd = 0, ef = 0, es = 0, cph = 1, h0 = 0, h1 = 0, t0 = 0, t1 = 0, d = 1, mk = 1, step = 1, bits = 32768, gh = 1, gl = 1;
};

struct Settings { Play play; std::array<VoiceSet, kSounds> voice; FxSet fx; double out = -6; bool slices = false; };
struct Note { int at, key; float vel; };                       // key = numero della nota da 36; vel 0 = nota lasciata
class Engine
{
public:
	void prepare(double rate) { sr = rate; player.prepare(rate); fx.prepare(rate); for (auto& v : voice) v.prepare(rate); gain = -1; kg = 1 - std::pow(.999, 44100 / rate); count.fill(0); held = 0; }
	void use(int t, const Sound* s) { voice[(size_t) t].use(s); }
	void process(double* L, double* R, int n, Clock c, const Bank& bank, const Settings& s, const Note* notes, int numNotes)
	{
		const double ps = c.bpm / 60 / sr, target = s.out <= -69.9 ? 0 : std::pow(10, s.out / 20); if (gain < 0) gain = target; if (! s.slices && held) { held = 0; player.setSlice(-1); } int next = 0;
		for (int i = 0; i < n;) {
			while (next < numNotes && notes[next].at <= i) play(notes[next++], s);
			const int m = std::min(next < numNotes ? notes[next].at - i : n - i, 64); Hit hits[96]; int nh = 0; auto q = c; q.ppq += i * ps;
			player.run(q, m, bank, s.play, [&](const Hit& h) { if (nh < 96) hits[nh++] = h; });
			double* o[2] { L + i, R + i }; std::fill_n(o[0], m, 0.0); std::fill_n(o[1], m, 0.0);
			for (int t = 0; t < kSounds; ++t) { auto& v = voice[(size_t) t]; const auto& vs = s.voice[(size_t) t]; int at = 0; for (;;) { int best = -1; for (int j = 0; j < nh; ++j) if (hits[j].sound == t && (best < 0 || hits[j].at < hits[best].at)) best = j; if (best < 0) break; const auto h = hits[best]; hits[best].sound = -1; if (h.at > at) { v.render(o[0] + at, o[1] + at, h.at - at, vs); at = h.at; } v.hit(h.vel, vs); ++count[(size_t) t]; } if (at < m) v.render(o[0] + at, o[1] + at, m - at, vs); }
			fx.process(o[0], o[1], m, s.fx); for (int j = 0; j < m; ++j) { gain += (target - gain) * kg; o[0][j] *= gain; o[1][j] *= gain; } i += m;
		}
		while (next < numNotes) play(notes[next++], s);
	}
	void hear(int t, float vel, const Settings& s) { voice[(size_t) t].hit(vel, s.voice[(size_t) t]); ++count[(size_t) t]; }
	Player player; std::array<Voice, kSounds> voice; Fx fx; std::array<int, kSounds> count {};
private:
	void play(const Note& e, const Settings& s)
	{
		if (! s.slices) { if (e.key >= 0 && e.key < kSounds && e.vel > 0 && ! s.play.mute[(size_t) e.key]) { voice[(size_t) e.key].hit(std::clamp(e.vel, .05f, .999f), s.voice[(size_t) e.key]); ++count[(size_t) e.key]; } return; }
		if (e.key < 0 || e.key > 15) return; int k = 0; for (int j = 0; j < held; ++j) if (stack[(size_t) j] != e.key) stack[(size_t) k++] = stack[(size_t) j]; held = k; if (e.vel > 0) { stack[(size_t) held++] = e.key; player.setSlice(-1); } player.setSlice(held ? stack[(size_t) held - 1] : -1);
	}
	double sr = 48000, gain = -1, kg = .001; std::array<int, 17> stack {}; int held = 0;
};
}
