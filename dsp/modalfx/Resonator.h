// Risonatore modale di Cex ModalFx: 64 filtri passa-banda e 8 guide d'onda ("bowed"), accordati su una nota.
// Riscritto da resonator.cc, filter.h, cosine_oscillator.h e resources.cc: Copyright 2014 Emilie Gillet; versione per
// Max (vb.mi.reson~): Copyright 2019 Volker Boehm. Licenza MIT:
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
// persons to whom the Software is furnished to do so, subject to the following conditions: The above copyright notice
// and this permission notice shall be included in all copies or substantial portions of the Software.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
// WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
// COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//
// A 44,1 e 48 kHz e' campione per campione l'originale con blocchi da 64. Differenze: sopra i 70 kHz i conti dei modi
// si fanno alla frequenza di base (sr / 2 o / 4), cosi' durate e numero di modi restano gli stessi; un modo che si
// spegne perche' esce dalla banda si svuota.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <utility>
#include <vector>

namespace modal {
inline constexpr int kModes = 64, kBowed = 8, kBlock = 64;
inline int factorFor(double sr) { return sr > 140000 ? 4 : sr > 70000 ? 2 : 1; }
inline constexpr double kStiffness[] {
	-0.0625, -0.0615234375, -0.060546875, -0.0595703125, -0.05859375, -0.0576171875, -0.056640625, -0.0556640625, -0.0546875, -0.0537109375, -0.052734375,
	-0.0517578125, -0.05078125, -0.0498046875, -0.048828125, -0.0478515625, -0.046875, -0.0458984375, -0.044921875, -0.0439453125, -0.04296875, -0.0419921875,
	-0.041015625, -0.0400390625, -0.0390625, -0.0380859375, -0.037109375, -0.0361328125, -0.03515625, -0.0341796875, -0.033203125, -0.0322265625, -0.03125,
	-0.0302734375, -0.029296875, -0.0283203125, -0.02734375, -0.0263671875, -0.025390625, -0.0244140625, -0.0234375, -0.0224609375, -0.021484375, -0.0205078125,
	-0.01953125, -0.0185546875, -0.017578125, -0.0166015625, -0.015625, -0.0146484375, -0.013671875, -0.0126953125, -0.01171875, -0.0107421875, -0.009765625,
	-0.0087890625, -0.0078125, -0.0068359375, -0.005859375, -0.0048828125, -0.00390625, -0.0029296875, -0.001953125, -0.0009765625, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0.00006029410294, 0.000367261723, 0.0006835957809, 0.001009582073, 0.001345515115, 0.001691698412, 0.002048444725, 0.002416076364, 0.002794925468,
	0.003185334315, 0.003587655624, 0.004002252878, 0.00442950065, 0.004869784943, 0.005323503537, 0.00579106635, 0.006272895808, 0.006769427226, 0.007281109202,
	0.007808404022, 0.008351788076, 0.008911752293, 0.00948880258, 0.01008346028, 0.01069626264, 0.01132776331, 0.01197853283, 0.01264915914, 0.01334024813,
	0.01405242417, 0.01478633069, 0.01554263074, 0.01632200761, 0.01712516545, 0.01795282987, 0.01880574864, 0.01968469234, 0.02059045506, 0.02152385512,
	0.02248573583, 0.02347696619, 0.02449844176, 0.0255510854, 0.02663584813, 0.02775370999, 0.02890568094, 0.03009280173, 0.03131614488, 0.03257681565, 0.03387595299,
	0.03521473064, 0.03659435812, 0.03801608189, 0.03948118641, 0.04099099536, 0.04254687278, 0.04415022437, 0.04580249868, 0.04750518848, 0.0492598321, 0.05106801479,
	0.05293137017, 0.05485158172, 0.05683038428, 0.05886956562, 0.06097096806, 0.06313649016, 0.06536808837, 0.06766777886, 0.07003763933, 0.07247981084,
	0.07499649981, 0.07758997998, 0.08026259446, 0.08301675786, 0.08585495846, 0.08877976048, 0.09179380636, 0.09489981918, 0.09810060511, 0.1013990559, 0.1047981517,
	0.1083009634, 0.1119106556, 0.1156304895, 0.119463826, 0.1234141283, 0.1274849653, 0.1316800149, 0.1360030671, 0.1404580277, 0.1450489216, 0.1497798965,
	0.1546552266, 0.1596793166, 0.1648567056, 0.1701920711, 0.1756902336, 0.1813561603, 0.1871949702, 0.1932119385, 0.1994125013, 0.2058022605, 0.2123869891,
	0.2191726361, 0.2261653322, 0.2333713949, 0.2407973346, 0.2484498605, 0.2563358863, 0.2644625367, 0.2728371538, 0.2814673039, 0.2903607839, 0.2995256288,
	0.3089701187, 0.3187027863, 0.3287324247, 0.3390680953, 0.349719136, 0.3606951697, 0.3720061128, 0.3836621843, 0.395673915, 0.4080521572, 0.420808094, 0.43395325,
	0.4474995013, 0.4614590865, 0.4758446177, 0.4906690914, 0.5059459012, 0.5216888491, 0.5379121581, 0.5546304856, 0.5718589358, 0.5896130741, 0.6079089407,
	0.6267630651, 0.6461924814, 0.6662147434, 0.6868479405, 0.7081107139, 0.7300222738, 0.7526024164, 0.7758715422, 0.7998506739, 0.8245614757, 0.850026273,
	0.8762680723, 0.903310582, 0.931178234, 0.9598962059, 0.9894904431, 1.000000745, 1.000037649, 1.000262504, 1.000964607, 1.002570034, 1.005639154, 1.01086118,
	1.019043988, 1.031097087, 1.048005353, 1.070791059, 1.100461817, 1.137942574, 1.183990632, 1.239094135, 1.303356514, 1.376372085, 1.457101344, 1.543758274,
	1.633725943, 1.723520185, 1.808823654, 1.884612937, 1.945398753, 2, 2 };

inline constexpr double kDecades[] {
	1, 1.036632928, 1.074607828, 1.11397386, 1.154781985, 1.19708503, 1.240937761, 1.286396945, 1.333521432, 1.382372227, 1.43301257, 1.485508017, 1.539926526,
	1.596338544, 1.6548171, 1.715437896, 1.77827941, 1.843422992, 1.910952975, 1.980956779, 2.053525026, 2.128751662, 2.206734069, 2.2875732, 2.371373706, 2.458244069,
	2.548296748, 2.64164832, 2.738419634, 2.838735965, 2.942727176, 3.05052789, 3.16227766, 3.278121151, 3.398208329, 3.522694651, 3.651741273, 3.785515249,
	3.924189758, 4.067944321, 4.216965034, 4.371444813, 4.531583638, 4.697588817, 4.869675252, 5.048065717, 5.232991147, 5.424690937, 5.623413252, 5.829415347,
	6.042963902, 6.264335367, 6.493816316, 6.731703824, 6.978305849, 7.233941627, 7.498942093, 7.773650302, 8.058421878, 8.35362547, 8.659643234, 8.976871324,
	9.305720409, 9.646616199, 10, 10.36632928, 10.74607828, 11.1397386, 11.54781985, 11.9708503, 12.40937761, 12.86396945, 13.33521432, 13.82372227, 14.3301257,
	14.85508017, 15.39926526, 15.96338544, 16.548171, 17.15437896, 17.7827941, 18.43422992, 19.10952975, 19.80956779, 20.53525026, 21.28751662, 22.06734069, 22.875732,
	23.71373706, 24.58244069, 25.48296748, 26.4164832, 27.38419634, 28.38735965, 29.42727176, 30.5052789, 31.6227766, 32.78121151, 33.98208329, 35.22694651,
	36.51741273, 37.85515249, 39.24189758, 40.67944321, 42.16965034, 43.71444813, 45.31583638, 46.97588817, 48.69675252, 50.48065717, 52.32991147, 54.24690937,
	56.23413252, 58.29415347, 60.42963902, 62.64335367, 64.93816316, 67.31703824, 69.78305849, 72.33941627, 74.98942093, 77.73650302, 80.58421878, 83.5362547,
	86.59643234, 89.76871324, 93.05720409, 96.46616199, 100, 103.6632928, 107.4607828, 111.397386, 115.4781985, 119.708503, 124.0937761, 128.6396945, 133.3521432,
	138.2372227, 143.301257, 148.5508017, 153.9926526, 159.6338544, 165.48171, 171.5437896, 177.827941, 184.3422992, 191.0952975, 198.0956779, 205.3525026,
	212.8751662, 220.6734069, 228.75732, 237.1373706, 245.8244069, 254.8296748, 264.164832, 273.8419634, 283.8735965, 294.2727176, 305.052789, 316.227766, 327.8121151,
	339.8208329, 352.2694651, 365.1741273, 378.5515249, 392.4189758, 406.7944321, 421.6965034, 437.1444813, 453.1583638, 469.7588817, 486.9675252, 504.8065717,
	523.2991147, 542.4690937, 562.3413252, 582.9415347, 604.2963902, 626.4335367, 649.3816316, 673.1703824, 697.8305849, 723.3941627, 749.8942093, 777.3650302,
	805.8421878, 835.362547, 865.9643234, 897.6871324, 930.5720409, 964.6616199, 1000, 1036.632928, 1074.607828, 1113.97386, 1154.781985, 1197.08503, 1240.937761,
	1286.396945, 1333.521432, 1382.372227, 1433.01257, 1485.508017, 1539.926526, 1596.338544, 1654.8171, 1715.437896, 1778.27941, 1843.422992, 1910.952975,
	1980.956779, 2053.525026, 2128.751662, 2206.734069, 2287.5732, 2371.373706, 2458.244069, 2548.296748, 2641.64832, 2738.419634, 2838.735965, 2942.727176,
	3050.52789, 3162.27766, 3278.121151, 3398.208329, 3522.694651, 3651.741273, 3785.515249, 3924.189758, 4067.944321, 4216.965034, 4371.444813, 4531.583638,
	4697.588817, 4869.675252, 5048.065717, 5232.991147, 5424.690937, 5623.413252, 5829.415347, 6042.963902, 6264.335367, 6493.816316, 6731.703824, 6978.305849,
	7233.941627, 7498.942093, 7773.650302, 8058.421878, 8353.62547, 8659.643234, 8976.871324, 9305.720409, 9646.616199, 10000 };

inline double table(const double* t, double x) { x *= 256; const int i = (int) x; return t[i] + (t[i + 1] - t[i]) * (x - i); }

// ---------------------------------------------------------------- i materiali: rapporto e livello di ogni modo
using Table = std::vector<std::pair<double, double>>;
enum Material { Morph, Bar, Plate, Membrane, Bell, Tube, Custom, materials };
inline const Table& tableOf(int m)
{
	static const std::array<Table, materials> all = [] {
		std::array<Table, materials> t; int i = 0;
		// barra libera (radici di cos x cosh x = 1), piastra fissata al bordo (Leissa), membrana (zeri di Bessel), campana accordata, tubo chiuso
		for (const double x : { 4.7300, 7.8532, 10.9956, 14.1372, 17.2788, 20.4204, 23.5619, 26.7035, 29.8451, 32.9867, 36.1283, 39.2699 }) t[Bar].push_back({ std::pow(x / 4.7300, 2), 1 / std::sqrt(++i) });
		i = 0; for (const double x : { 3.196, 4.611, 5.906, 6.306, 7.144, 7.799, 8.347, 9.197, 9.439, 9.526, 10.537, 10.687, 10.958, 11.837, 12.402, 12.577 }) t[Plate].push_back({ std::pow(x / 3.196, 2), std::pow(.85, i++) });
		i = 0; for (const double x : { 2.4048, 3.8317, 5.1356, 5.5201, 6.3802, 7.0156, 7.5883, 8.4172, 8.6537, 8.7715, 9.7610, 9.9361, 10.1735, 11.0647, 11.0864, 11.6198, 12.2251, 13.0152, 13.3237, 13.3543 }) t[Membrane].push_back({ x / 2.4048, std::pow(.88, i++) });
		t[Bell] = { { .5, .9 }, { 1, .8 }, { 1.2, 1 }, { 1.5, .45 }, { 2, .9 }, { 2.5, .5 }, { 2.667, .35 }, { 3, .4 }, { 4, .3 }, { 5.333, .2 }, { 6, .15 }, { 8, .1 } };
		for (i = 0; i < 16; ++i) { t[Tube].push_back({ 2.0 * i + 1, 1.0 / (i + 1) }); t[Custom].push_back({ i + 1.0, 1 / std::sqrt(i + 1.0) }); }   // Custom senza file: 16 armoniche
		return t;
	}();
	return all[(size_t) m];
}

// ---------------------------------------------------------------- frequenza, Q e volume di ogni modo
struct Tuning { double hz = 65.4, geometry = .4, bright = .55, damping = .6, baseDamping = .6, inharm = 0; int material = Morph; const Table* custom = nullptr; };
struct Bank
{
	int n = 0; std::array<int, kModes> id {}; std::array<double, kModes> f {}, q {}, gain {}; double makeup = 1;   // f = Hz / frequenza di base; id = posto del filtro
	bool stock = true;                                                                                         // con Morph le guide hanno volume 1
};
inline std::array<double, kModes> materialQ(double damping, double bright, const std::array<double, kModes>& hz, double sr)
{
	double q = 500 * std::pow(10, 3.2 * damping), loss = bright * (2 - bright) * .85 + .15; std::array<double, kModes> o;
	for (int i = 0; i < kModes; ++i) { o[(size_t) i] = std::clamp(1 + std::min(hz[(size_t) i] > 0 ? hz[(size_t) i] : 20000.0, .49 * sr) / sr * q, 1.0, 99999.0); loss += .075 * (1 - loss); q *= loss; }
	return o;
}
// sr = frequenza di base
inline Bank tune(const Tuning& t, double sr)
{
	Bank b; const double f0 = std::clamp(t.hz, 8.0, 15000.0);
	if (t.material == Morph) {
		double st = table(kStiffness, t.geometry), stretch = 1, h = f0 / sr, q = 500 * table(kDecades, t.damping * .8), a = 1 - t.geometry; a *= a; a *= a; a *= a;
		const double br = t.bright * (1 - .2 * a), rate = t.geometry * (2 - t.geometry) * .1; double loss = br * (2 - br) * .85 + .15;
		for (int i = 0; i < kModes; ++i) {
			double p = h * stretch; if (p >= .49) p = .49; else b.n = i + 1;
			const auto k = (size_t) i; b.id[k] = i; b.f[k] = p; b.q[k] = 1 + p * q; b.gain[k] = .25;
			stretch += st; st *= st < 0 ? .93 : .98; loss += rate * (1 - loss); h += f0 / sr; q *= loss;
		}
		return b;
	}
	b.stock = false; const Table& tb = t.material == Custom && t.custom != nullptr && ! t.custom->empty() ? *t.custom : tableOf(t.material);
	const int m = std::min(kModes, (int) tb.size()); const double ex = 1 + .15 * t.inharm; std::array<double, kModes> hz {}, eh {}, g {};
	for (int i = 0; i < m; ++i) { const double f = f0 * std::pow(tb[(size_t) i].first, ex); if (f < .45 * sr && f >= 8) hz[(size_t) i] = std::min(f, 20000.0); }
	for (int i = 0; i < kModes; ++i) eh[(size_t) i] = f0 * (i + 1);
	const auto q = materialQ(t.damping, t.bright, hz, sr), q0 = materialQ(t.baseDamping, t.bright, hz, sr), eq = materialQ(t.baseDamping, t.bright, eh, sr);
	// i filtri non sono normalizzati: l'energia di un modo va come volume^2 * Q * f. In tutto, metà dell'energia di Morph
	double e = 0, s = 0, top = 1e-9; for (size_t i = 0; i < kModes && eh[i] < .49 * sr; ++i) e += .0625 * eq[i] * eh[i];
	for (size_t i = 0; i < (size_t) m; ++i) if (hz[i] > 0) s += tb[i].second * tb[i].second;
	const double k = std::sqrt(.5 * e / std::max(s, 1e-12));
	for (size_t i = 0; i < (size_t) m; ++i) if (hz[i] > 0) top = std::max(top, g[i] = tb[i].second * k / std::sqrt(q0[i] * hz[i]));
	b.makeup = std::min(31.6, std::max(1.0, top));
	for (size_t i = 0; i < (size_t) m; ++i) if (hz[i] > 0 && g[i] > 0) { const auto j = (size_t) b.n++; b.id[j] = (int) i; b.f[j] = hz[i] / sr; b.q[j] = q[i]; b.gain[j] = std::min(1.0, g[i] / b.makeup); }
	return b;
}
inline double tangent(double f)
{
	constexpr double pi = 3.14159265358979323846, p3 = pi * pi * pi, a = .326 * p3, b = .1823 * p3 * pi * pi; const double f2 = f * f; return f * (pi + f2 * (a + b * f2));
}
// ampiezza dei modi al punto di ascolto: coseno ricorsivo
struct Comb
{
	double y1, y0 = .5, c;
	explicit Comb(double f) { double s = 16; f -= .25; if (f < 0) f = -f; else if (f > .5) f -= .5; else s = -16; c = s * f * (1 - 2 * f); y1 = c * .25; }
	double next() { const double t = y0; y0 = c * y0 - y1; y1 = t; return t + .5; }
};
inline int guideLength(double f, int F) { auto p = (size_t) (F / f); while (p >= (size_t) (1024 * F)) p >>= 1; return (int) p; }

// secondi perche' un modo scenda di 60 dB (il seno: verso la meta' della frequenza di campionamento il filtro stringe)
inline double ringTime(double f, double q, double base, int F) { return 2 * 6.907755 * q / (std::sin(6.283185307179586 * f / F) * base * F); }
// lo stesso per una guida: polo dell'anello ritardo + filtro piu' vicino al modo. La frequenza vera torna in 'at'
inline double guideTime(double f, double base, int F, double* at = nullptr)
{
	using Z = std::complex<double>; const double g = tangent(f / F), r = 1 / (1 + f * 1500); const int d = guideLength(f, F);
	auto loop = [&](Z z) { const Z s = (z - 1.0) / (z + 1.0) / g; return std::log(.99 * r * s / (s * s + r * s + 1.0)) - Z(d) * std::log(z); };
	// log(anello) = 2 pi i k: si prova il giro piu' vicino e si tiene il polo che dura di piu'
	const Z z0 = std::polar(1.0, 6.283185307179586 * f / F); const double turn = loop(z0).imag() / 6.283185307179586; double best = 0, hz = f * base;
	for (const double k : { std::floor(turn), std::ceil(turn) }) {
		Z z = z0; for (int i = 0; i < 40; ++i) { const Z v = loop(z) - Z(0, 6.283185307179586 * k), dv = (loop(z * 1.000001) - loop(z)) / (z * .000001); Z s = v / dv; if (std::abs(s) > .02) s *= .02 / std::abs(s); z -= s; }
		if (const double a = std::abs(z); a < 1 && a > 0 && std::isfinite(a)) if (const double t = -6.907755 / std::log(a) / (base * F); t > best) { best = t; hz = std::arg(z) / 6.283185307179586 * base * F; }
	}
	if (at != nullptr) *at = hz; return best;
}

// ---------------------------------------------------------------- il suono
class Resonator
{
public:
	double positionNow = 0;
	void prepare(double sampleRate)
	{
		sr = sampleRate; F = factorFor(sr); base = sr / F; line.assign((size_t) (kBowed * 1024 * F), 0.0); clear(); lfo = 0; positionNow = 0; bank = {}; lp = 0;
	}
	void clear() { for (auto& s : st) s = {}; clearGuides(); }
	void clearModes() { for (auto& s : st) s = {}; }
	void clearGuides() { for (auto& s : sb) s = {}; std::fill(line.begin(), line.end(), 0.0); }
	int block() const { return kBlock * F; }
	double baseRate() const { return base; }
	int factor() const { return F; }
	const Bank& current() const { return bank; }

	void set(const Bank& b)
	{
		std::array<bool, kModes> on {}; for (int i = 0; i < b.n; ++i) on[(size_t) b.id[(size_t) i]] = true;
		for (int i = 0; i < bank.n; ++i) if (const auto k = (size_t) bank.id[(size_t) i]; ! on[k]) { st[k] = {}; if (k < kBowed) { sb[k] = {}; std::fill_n(line.begin() + (std::ptrdiff_t) k * 1024 * F, 1024 * F, 0.0); } }
		bank = b;
		for (size_t i = 0; i < (size_t) b.n; ++i) {
			auto& c = co[i]; c.g = tangent(b.f[i] / F); c.r = 1 / b.q[i]; c.h = 1 / (1 + c.r * c.g + c.g * c.g);
			if (i < kBowed) { auto& w = cb[i]; w.g = c.g; w.r = 1 / (1 + b.f[i] * 1500); w.h = 1 / (1 + w.r * w.g + w.g * w.g); wg[i] = b.stock ? 1.0 : b.gain[i] * 8; len[i] = guideLength(b.f[i], F); }
		}
	}
	// all'inizio di ogni blocco da block() campioni: Position fa un passo, l'LFO dei lati (0,5 Hz) avanza
	void begin(double position)
	{
		lfo += .5 * kBlock / base; if (lfo >= 1) lfo -= 1;
		positionNow += (position - positionNow) / kBlock;
		Comb a(positionNow), s(lfo > .5 ? 1 - lfo : lfo), w(positionNow);
		for (size_t i = 0; i < (size_t) bank.n; ++i) { ac[i] = a.next() * bank.gain[i]; as[i] = s.next() * bank.gain[i]; if (i < kBowed) aw[i] = w.next() * wg[i]; }
	}
	// n campioni dentro il blocco: centro e lati dei modi, centro delle guide (si sommano ai buffer)
	void modes(const double* in, double* centre, double* side, int n)
	{
		for (size_t i = 0; i < (size_t) bank.n; ++i) {
			auto& s = st[(size_t) bank.id[i]]; const auto c = co[i]; double a = s.a, b = s.b; const double k0 = c.r + c.g, gc = ac[i], gs = as[i] - ac[i];
			for (int j = 0; j < n; ++j) { const double hp = (in[j] - k0 * a - b) * c.h, bp = c.g * hp + a; a = c.g * hp + bp; const double lo = c.g * bp + b; b = c.g * bp + lo; centre[j] += gc * bp; side[j] += gs * bp; }
			s.a = a; s.b = b;
		}
	}
	void guides(const double* in, double* centre, int n)
	{
		const int m = std::min(bank.n, kBowed), mask = 1024 * F - 1;
		for (size_t i = 0; i < (size_t) m; ++i) {
			const auto id = (size_t) bank.id[i]; if (id >= kBowed) continue;
			auto& s = sb[id]; const auto c = cb[i]; double* d = line.data() + id * (size_t) (1024 * F); int p = lp;
			for (int j = 0; j < n; ++j) { const double x = .99 * d[(p - len[i]) & mask] + in[j], hp = (x - c.r * s.a - c.g * s.a - s.b) * c.h, bp = c.g * hp + s.a; s.a = c.g * hp + bp; const double lo = c.g * bp + s.b; s.b = c.g * bp + lo; const double y = bp * c.r; d[p & mask] = y; ++p; centre[j] += y * aw[i]; }
		}
		lp = (lp + n) & mask;
	}
	static double limit(double x) { const double x2 = x * x; return x * (27 + x2) / (27 + 9 * x2); }
private:
	struct State { double a = 0, b = 0; }; struct Coef { double g = 0, r = 1, h = 1; };
	double sr = 48000, base = 48000, lfo = 0; int F = 1, lp = 0; Bank bank;
	std::array<State, kModes> st; std::array<Coef, kModes> co; std::array<double, kModes> ac {}, as {};
	std::array<State, kBowed> sb; std::array<Coef, kBowed> cb; std::array<double, kBowed> aw {}, wg {}; std::array<int, kBowed> len {}; std::vector<double> line;
};
}
