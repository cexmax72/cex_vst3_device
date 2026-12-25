// Cex Terrain: le otto voci comuni (dsp/mod/Voices.h) con il motore di cex_instr_Terrain. L'idea viene da Wakefield e Taylor,
// Generating Sound & Organizing Time, cap. 9. Un'orbita chiusa corre su una superficie, un giro per ogni ciclo della nota: l'altezza sotto
// il punto e' il suono. Le regole sono quelle di terrain.genexpr, con cui tests/terrain_test fa il confronto.
#pragma once
#include "../common/genrt.h"
#include "../mod/Voices.h"
#include "Tables.h"

namespace cexter {
enum Dest { dX, dY, dRadius, dMorph, dSides, dStar, dWarp, dCutoff, dPitch, dLevel, kDests };
struct Form { double sides = 5, star = .35, petals = 0, stretch = 0, shear = 0; bool near(const Form& o) const { return std::abs(sides - o.sides) + std::abs(star - o.star) + std::abs(petals - o.petals) + std::abs(stretch - o.stretch) + std::abs(shear - o.shear) < 1e-6; } };
struct Settings : cexmod::Play
{
	int from = 0, to = 1; double morph = .3, detail = 1, warp = .2, smooth = 0, x = -.12, y = .08, radius = .42, rotate = .1, width = .4; Form form; bool freeze = false, eco = false;
	int filter = 0; double cutoff = 4000, reso = .2, filterEnv = .25, key = .5;
};
// un punto dell'orbita di raggio 1
inline std::array<double, 2> orbitAt(const Form& f, double a)
{
	const double n0 = std::floor(std::min(11.999, f.sides)), nf = std::min(12.0, f.sides) - n0, pz = 1 / (1 + .6 * f.petals), px = std::exp2(f.stretch); const auto edge = [&](double n, bool round) { const double q = kTau / n, m = a - q * std::floor(a / q + .5); return (round ? 1 : std::cos(.5 * q) / std::cos(m)) * (1 - .7 * f.star * (1 - std::abs(m) / (.5 * q))); };
	double k = edge(n0, false); if (nf > 0) k += (edge(n0 + 1, n0 > 10.5) - k) * nf; double x = k * std::cos(a), y = k * std::sin(a); if (f.petals > .0005) { x = (x + f.petals * std::cos(5 * a)) * pz; y = (y - f.petals * std::sin(5 * a)) * pz; } x *= px; y /= px; return { x + f.shear * y, y };
}
// l'altezza sotto un punto della mappa (x e y da -1 a 1; la mappa si ripete)
struct Ground
{
	const float *a = nullptr, *b = nullptr; double detail = 1, warp = 0, morph = 0, lod = 0;
	double at(double x, double y) const noexcept
	{
		double u = .5 * x * detail + .5, v = .5 * y * detail + .5; if (warp > .0005) { const double p = bump(v + .13), q = bump(u + .4); u += .12 * warp * p; v += .12 * warp * q; }
		u = (u - std::floor(u)) * N; v = (v - std::floor(v)) * N; const int iu = std::min(N - 1, (int) u), iv = std::min(N - 1, (int) v), l = std::min(4, (int) lod), i = l * kSheet + iv * M + iu; const double fu = u - iu, fv = v - iv, lf = lod - l;
		const double z = sheet(a, i, fu, fv, lf); return morph > .0005 ? z + (sheet(b, i, fu, fv, lf) - z) * morph : z;
	}
private:
	static double bump(double x) noexcept { x -= std::floor(x); return x < .5 ? 16 * x * (.5 - x) : -16 * (x - .5) * (1 - x); }
	static double one(const float* t, double fu, double fv) noexcept { const double x = t[0] + (t[1] - t[0]) * fu, y = t[M] + (t[M + 1] - t[M]) * fu; return x + (y - x) * fv; }
	static double sheet(const float* t, int i, double fu, double fv, double lf) noexcept { const double z = one(t + i, fu, fv); return lf > .001 ? z + (one(t + i + kSheet, fu, fv) - z) * lf : z; }
};
// quanto terreno attraversa un ciclo della nota: da qui il livello di dettaglio. speed: il passo piu' lungo dell'orbita, per giro
inline double lodOf(double smooth, double radius, double speed, double detail, double warp, double hz, double sr, bool eco) { return std::clamp(std::max(5 * smooth, std::log2(std::max(.0001, .5 * radius * speed * detail * (1 + .75 * warp) * 24 * hz / ((eco ? .125 : .25) * sr)))), 0.0, 5.0); }
inline double gainOf(double radius, double detail) { return .55 / (.12 + std::min(.8, 1.6 * radius * detail)); }

struct Osc
{
	enum { rX, rY, rRadius, rMorph, rLod, rDetail, rWarp, rWidth, rGain, rG, rK, rFade, rTurn, rCos, rSin, rBlend, kRamps };
	std::array<double, kRamps> goal {}; const float *a = nullptr, *b = nullptr; int filter = 0; bool eco = false, fresh = true; double speed = 6;
	void prepare(double rate) { sr = rate; clear(); phase = 0; }
	void clear() { for (auto& s : side) s = {}; }
	// la forma dell'orbita: una tabella si scrive 32 punti alla volta mentre il suono passa dalla penultima all'ultima
	void shape(const Form& f)
	{
		if (fresh) { if (! made || ! f.near(built)) { begin(f); while (at < 1024) more(64); turn(); } last = kSteps; writing = false; goal[rBlend] = 1; speed = table[next].speed; return; }
		if (writing) { more(1024 / kSteps); if (at >= 1024 && last >= kSteps) { turn(); writing = false; } } if (! writing && ! f.near(built)) { begin(f); writing = true; }
		blendFrom = std::min(1.0, (double) last / kSteps); if (last < kSteps) ++last; goal[rBlend] = (double) last / kSteps; speed = std::max(table[cur].speed * (blendFrom < 1), table[next].speed);
	}
	// dopo che goal e' scritto: un passo di kStep campioni per arrivarci
	void go() { if (fresh) { now = goal; blendFrom = 1; fresh = false; } now[rBlend] = blendFrom; now[rTurn] += std::round(goal[rTurn] - now[rTurn]); single = blendFrom >= 1; for (size_t i = 0; i < kRamps; ++i) inc[i] = (goal[i] - now[i]) / cexmod::kStep; }
	void tick(double hz, double* out) noexcept
	{
		for (size_t i = 0; i < kRamps; ++i) now[i] += inc[i]; const double step = std::min(hz, .3 * sr) / sr, ro = now[rTurn], r = now[rRadius], hw = std::clamp((eco ? 4 : 2) * 1024 * step, 2.0, 300.0), iw = .5 / hw, cr = now[rCos], sn = now[rSin];
		const Ground g { a, b, now[rDetail], now[rWarp], now[rMorph], now[rLod] }; double z[4] {}; const int points = eco ? 1 : 2;
		for (int h = 0; h < points; ++h) {      // il pezzo di orbita lungo quanto il passo: gli spigoli si arrotondano da soli. Rotate gira la forma, non il punto
			double p = phase - ro + (h ? .5 * step : 0); p = (p - std::floor(p)) * 1024 - hw; if (p < 0) p += 1024; double x0, y0, x1, y1, xl = 0, yl = 0; sum(p, x0, y0); p += 2 * hw; if (p >= 1024) { p -= 1024; sum(1024, xl, yl); } sum(p, x1, y1);
			const double x = (x1 + xl - x0) * iw, y = (y1 + yl - y0) * iw, u = now[rX] + r * (x * cr - y * sn), v = now[rY] + r * (x * sn + y * cr), w = .25 * now[rWidth]; z[2 * h] = g.at(u - w, v - .6 * w); z[2 * h + 1] = g.at(u + w, v + .6 * w);
		}
		phase += step; phase -= std::floor(phase); const double kd = 1 - kTau * .08 * step, gg = now[rG], k = now[rK], c1 = 1 / (1 + gg * (gg + k)), c2 = gg * c1, c3 = gg * c2, am = now[rGain] * now[rFade];
		for (int i = 0; i < 2; ++i) {
			auto& s = side[(size_t) i]; double x = z[i]; if (! eco) { const double o = z[2 + i]; x = .5 * s.even + .28125 * (s.odd[0] + s.odd[1]) - .03125 * (o + s.odd[2]); s.even = z[i]; s.odd[2] = s.odd[1]; s.odd[1] = s.odd[0]; s.odd[0] = o; }
			const double y = x - s.x1 + kd * s.y1; s.x1 = x; s.y1 = y; const double u3 = y - s.b, u1 = c1 * s.a + c2 * u3, u2 = s.b + c2 * s.a + c3 * u3; s.a = gen::fixdenorm(2 * u1 - s.a); s.b = gen::fixdenorm(2 * u2 - s.b); out[i] = (filter == 0 ? u2 : filter == 1 ? k * u1 : y - k * u1 - u2) * am;
		}
	}
private:
	static constexpr int kSteps = 32;
	struct Table { std::array<double, 1025> x {}, y {}; double speed = 6; }; struct Side { double even = 0, x1 = 0, y1 = 0, a = 0, b = 0; std::array<double, 3> odd {}; };
	void begin(const Form& f) { making = f; at = 0; most = 0; auto& t = table[back]; t.x[0] = t.y[0] = 0; }
	void more(int n) { auto& t = table[back]; for (; n > 0 && at < 1024; --n, ++at) { const auto p = orbitAt(making, kTau * at / 1024); const auto i = (size_t) at; t.x[i + 1] = t.x[i] + p[0]; t.y[i + 1] = t.y[i] + p[1]; if (at > 0) most = std::max(most, (p[0] - lx) * (p[0] - lx) + (p[1] - ly) * (p[1] - ly)); lx = p[0]; ly = p[1]; } if (at >= 1024) t.speed = 1024 * std::sqrt(most); }
	void turn() { std::swap(cur, next); std::swap(next, back); built = making; made = true; last = 0; }      // penultima, ultima, quella da scrivere
	static void look(const Table& t, double p, double& x, double& y) noexcept { const int i = std::min(1023, (int) p); const auto k = (size_t) i; const double f = p - i; x = t.x[k] + (t.x[k + 1] - t.x[k]) * f; y = t.y[k] + (t.y[k + 1] - t.y[k]) * f; }
	void sum(double p, double& x, double& y) const noexcept { look(table[next], p, x, y); if (single) return; double u, v; look(table[cur], p, u, v); const double w = now[rBlend]; x = u + (x - u) * w; y = v + (y - v) * w; }
	std::array<Table, 3> table; size_t cur = 0, next = 1, back = 2; Form built, making; int at = 0, last = kSteps; bool made = false, writing = false, single = true; double most = 0, lx = 0, ly = 0, blendFrom = 1;
	std::array<double, kRamps> now {}, inc {}; std::array<Side, 2> side; double sr = 48000, phase = 0;
};
struct Kit
{
	struct Osc : cexter::Osc { std::array<double, 12> slow {}; };          // i comandi continui, senza scatti
	struct Shown : cexmod::VoiceView { double x = 0, y = 0, radius = .42, morph = .3, warp = .2, lod = 0, hz = 261.6; Form form; }; struct Extra { double turn = 0; bool dipping = false; }; using Settings = cexter::Settings; static constexpr int dests = kDests, pitch = dPitch, level = dLevel;
};
class Synth : public cexmod::Poly<Synth, Kit>
{
	using Base = cexmod::Poly<Synth, Kit>; friend Base; const float *user = nullptr, *wanted = nullptr; const float *a = nullptr, *b = nullptr; int from = -1, to = -1, part = 0; bool eco = false; double fade = 1, spin = 0, turning = 0; Settings want;
public:
	void prepare(double rate) { Base::prepare(rate); from = -1; part = 0; fade = 1; spin = 0; user = wanted; }
	void setUser(const float* w) { wanted = w; }                            // 6 livelli, o niente
	void process(float* l, float* r, int n, const Settings& s, const cexmod::Clock& c)
	{
		want = s; turning = s.freeze ? 0 : s.rotate / sr; if (from < 0 || ! view.sounding) take(); const double p = peakL, q = peakR; Settings k = s; k.mod.still = s.freeze; Base::process(l, r, n, k, c); peakL = p; peakR = q;
		const auto top = [](float x) { return x > .7f ? .7f + .3f * std::tanh((x - .7f) / .3f) : x < -.7f ? -.7f + .3f * std::tanh((x + .7f) / .3f) : x; }; for (int i = 0; i < n; ++i) { l[i] = top(l[i]); r[i] = top(r[i]); peakL = std::max(peakL, (double) std::abs(l[i])); peakR = std::max(peakR, (double) std::abs(r[i])); }      // tante voci forti insieme: tetto morbido
	}
	static const float* sheetOf(int k, const float* user) { return k == kUser && user ? user : shared().data() + k * kBank; }
	static Form formOf(const Settings& s, const Sums& m) { Form f = s.form; f.sides = std::clamp(f.sides + 9 * m[dSides], 3.0, 12.0); f.star = unit(f.star + m[dStar]); return f; }
private:
	void take() { from = want.from; to = want.to; eco = want.eco; user = wanted; a = sheetOf(from, user); b = sheetOf(to, user); fade = 1; }
	bool stale() const { return want.from != from || want.to != to || want.eco != eco || (wanted != user && (from == kUser || to == kUser)); }
	void setup(Kit::Osc& o, int, double rate) { o.prepare(rate); o.fresh = true; }
	void idle(Voice& v, const Settings&) { v.osc.clear(); v.osc.fresh = true; }
	void ready(Voice&, const Settings&, bool) {}
	void aim(Voice& v, const Settings& s, const Sums& m)
	{
		auto& o = v.osc; const double plain[] { s.morph, s.detail, s.warp, s.x, s.y, s.radius, s.width, s.form.sides, s.form.star, s.form.petals, s.form.stretch, s.form.shear }, k = o.fresh ? 1 : 1 - std::exp(-cexmod::kStep / (.0105 * sr)); for (size_t i = 0; i < 12; ++i) { auto& q = o.slow[i]; q += (plain[i] - q) * k; if (std::abs(q - plain[i]) < 1e-7) q = plain[i]; }
		Settings z; z.form = { o.slow[7], o.slow[8], o.slow[9], o.slow[10], o.slow[11] }; o.shape(formOf(z, m)); auto& g = o.goal; const double hz = std::min(v.to[0], .3 * sr), r = std::clamp(o.slow[5] + m[dRadius], 0.0, 1.6), w = unit(o.slow[2] + m[dWarp]), d = o.slow[1];
		g[Osc::rMorph] = unit(o.slow[0] + m[dMorph]); g[Osc::rDetail] = d; g[Osc::rWarp] = w; g[Osc::rX] = o.slow[3] + 2 * m[dX]; g[Osc::rY] = o.slow[4] + 2 * m[dY]; g[Osc::rRadius] = r; g[Osc::rWidth] = o.slow[6]; g[Osc::rLod] = lodOf(s.smooth, r, o.speed, d, w, hz, sr, eco); g[Osc::rGain] = gainOf(r, d); g[Osc::rFade] = fade;
		const double fc = std::clamp(s.cutoff * std::exp2(6 * s.filterEnv * v.env.v + s.key * (v.pitch - 60) / 12) * std::pow(1000, m[dCutoff]), 20.0, .45 * sr); g[Osc::rG] = std::tan(kPi * fc / sr); g[Osc::rK] = 2 * (1 - .97 * s.reso);
		const double t = spin + turning * cexmod::kStep; g[Osc::rTurn] = t; g[Osc::rCos] = std::cos(kTau * t); g[Osc::rSin] = std::sin(kTau * t); o.a = a; o.b = b; o.filter = s.filter; o.eco = eco; o.go();
	}
	void sound(Voice& v, const double* x, double, double* o) { v.osc.tick(x[0], o); }
	void show(Kit::Shown& w, const Voice& v, const Settings& s, const Sums& m) { const auto& g = v.osc.goal; w.x = g[Osc::rX]; w.y = g[Osc::rY]; w.radius = g[Osc::rRadius]; w.morph = g[Osc::rMorph]; w.warp = g[Osc::rWarp]; w.lod = g[Osc::rLod]; w.hz = v.to[0]; w.form = formOf(s, m); }
	// un'altra superficie: il suono scende e risale in 10 ms
	void each(int n)
	{
		part += n; if (part < cexmod::kStep) return; part = 0; spin += turning * cexmod::kStep; if (std::abs(spin) > 1) spin -= std::trunc(spin); view.turn = spin;
		if (stale()) { if (fade <= 0) { take(); fade = 0; } else fade = std::max(0.0, fade - 200 * cexmod::kStep / sr); } else fade = std::min(1.0, fade + 200 * cexmod::kStep / sr);
	}
};
}
