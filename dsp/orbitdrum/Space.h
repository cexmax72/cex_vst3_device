// Il bus degli effetti: delay stereo a tempo con ritorno incrociato e riverbero a otto linee (matrice di Householder).
// Stesso calcolo di fx.genexpr del device M4L.
#pragma once
#include "Sequencer.h"

namespace cexod {
class Space
{
public:
	struct Set { double beats = .75, feedback = .4, delay = .5, reverb = .25, size = .6, duck = 0; };
	void prepare(double rate)
	{
		sr = rate; const double q = 44100 / rate; longest = (int) (6.8 * rate); for (auto& d : dl) d.assign((size_t) longest + 4); for (auto& d : ap) d.assign((size_t) (.013 * rate) + 8); for (auto& d : fd) d.assign((size_t) (.12 * rate) + 8);
		auto co = [q](double a) { return 1 - std::pow(1 - a, q); }; kT = co(.0003); kS = co(.0005); kM = co(.002); kL = co(.45); expo = q; fall = std::exp(-1 / (.12 * sr)); f = {}; ll = lr = ek = 0; quiet = longest * 2; tms = -1; sg = -1; cn = 0;
	}
	double level = 0;                                  // picco dell'ultimo pezzo, per l'indicatore
	void process(const double* inL, const double* inR, const double* dryL, const double* dryR, double* outL, double* outR, int n, const Set& s, double bps)
	{
		const double want = std::clamp(s.beats / std::max(.3, bps) * sr, 32.0, (double) longest - 2); if (tms < 0) { tms = want; sg = s.size; sd = s.delay; sv = s.reverb; coefs(); } const double fb = std::min(.95, s.feedback); level = 0;
		for (int i = 0; i < n; ++i) {
			tms += (want - tms) * kT; sg += (s.size - sg) * kS; double xl = 0, xr = 0, wl = 0, wr = 0; const double l = inL[i], r = inR[i];
			if (std::max(std::abs(l), std::abs(r)) > 1e-7) quiet = 0;
			if (quiet < longest + 10000) {
				++quiet; if (++cn >= 16) { cn = 0; coefs(); }
				xl = dl[0].read(tms); xr = dl[1].read(tms); ll += (xl - ll) * kL; lr += (xr - lr) * kL; dl[0].write(l + lr * fb); dl[1].write(r + ll * fb);
				const double p2 = pass(1, pass(0, l)), p4 = pass(3, pass(2, r)); double g[8], hh = 0;
				for (size_t j = 0; j < 8; ++j) { f[j] += (fd[j].read(tap[j]) - f[j]) * damp; g[j] = f[j] * keep[j]; hh += g[j]; } hh *= .25;
				for (size_t j = 0; j < 8; ++j) fd[j].write((j % 2 ? p4 : p2) + g[j] - hh);
				wl = (f[0] + f[2] - f[4] + f[6]) * .5; wr = (f[1] - f[3] + f[5] + f[7]) * .5;
				if (std::abs(ll) + std::abs(lr) + std::abs(f[0]) + std::abs(f[1]) + std::abs(f[2]) + std::abs(f[3]) + std::abs(f[4]) + std::abs(f[5]) + std::abs(f[6]) + std::abs(f[7]) > 2e-7) quiet = 0;
			}
			ek = std::max(std::max(std::abs(dryL[i]), std::abs(dryR[i])), ek * fall); const double gk = 1 / (1 + s.duck * 8 * ek); sd += (s.delay - sd) * kM; sv += (s.reverb - sv) * kM;
			const double yl = (xl * sd + wl * sv) * gk, yr = (xr * sd + wr * sv) * gk; outL[i] += yl; outR[i] += yr; level = std::max(level, std::max(std::abs(yl), std::abs(yr)));
		}
	}
private:
	struct Line
	{
		std::vector<float> d; size_t w = 0; void assign(size_t n) { d.assign(n, 0.0f); w = 0; }
		double read(double t) const { t = std::min(t, (double) d.size() - 2); const auto i = (size_t) t; const double fr = t - (double) i; return at(i) + (at(i + 1) - at(i)) * fr; }     // t campioni fa; si legge prima di scrivere
		void write(double x) { d[w] = (float) x; if (++w >= d.size()) w = 0; }
		double at(size_t back) const { return d[w >= back ? w - back : w + d.size() - back]; }
	};
	double pass(size_t j, double x) { const double a = ap[j].read(apT[j] * .001 * sr), p = x - .6 * a; ap[j].write(p); return a + .6 * p; }
	void coefs()
	{
		const double zz = .4 + 1.2 * sg, rt = .3 + 5 * sg * sg; damp = 1 - std::pow(1 - (.35 + .35 * (1 - sg)), expo);
		for (size_t j = 0; j < 8; ++j) { const double t = lineT[j] * zz; tap[j] = t * .001 * sr; keep[j] = std::pow(10, -.003 * t / rt); }
	}
	static constexpr double apT[4] { 4.7, 11.3, 5.3, 10.1 }, lineT[8] { 29.7, 37.1, 41.1, 43.7, 53.3, 59.9, 67.7, 73.1 };
	std::array<Line, 2> dl; std::array<Line, 4> ap; std::array<Line, 8> fd; std::array<double, 8> f {}, tap {}, keep {}; double sr = 48000, tms = -1, sg = -1, ll = 0, lr = 0, ek = 0, sd = 0, sv = 0, damp = .5, expo = 1, kT = 0, kS = 0, kM = 0, kL = 0, fall = 0; int longest = 0, quiet = 0, cn = 0;
};
}
