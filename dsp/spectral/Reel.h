// Scrub: gli ultimi 400 fotogrammi dello spettro (circa quattro secondi), da leggere a qualunque velocita' con le fasi corrette.
// Traduzione di cex_audio_Spectral/other/scrub.genexpr e della pfft~ 2048 4 che lo contiene. L'idea e' lo scrubber~ di Eric Lyon
// ("Designing Audio Objects for Max/MSP and Pd", cap. 8). I due canali passano insieme in una sola trasformata.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace cexspec {
constexpr double kTwoPi = 6.283185307179586476925;
// trasformata complessa, in avanti
class Fourier
{
public:
	explicit Fourier(int size) : N(size), turn((size_t) size / 2), order((size_t) size)
	{
		for (int i = 0; i < N / 2; ++i) turn[(size_t) i] = std::polar(1.0, -kTwoPi * i / N);
		for (int i = 0, j = 0; i < N; ++i) { order[(size_t) i] = j; int m = N >> 1; while (m >= 1 && j & m) { j ^= m; m >>= 1; } j |= m; }
	}
	void run(std::complex<double>* x) const noexcept
	{
		for (int i = 0; i < N; ++i) if (const int j = order[(size_t) i]; j > i) std::swap(x[i], x[j]);
		for (int h = 1, s = N / 2; h < N; h *= 2, s /= 2) for (int a = 0; a < N; a += 2 * h) for (int k = 0; k < h; ++k) { const auto w = turn[(size_t) (k * s)]; const auto u = x[a + k], v = x[a + k + h]; const std::complex<double> q { v.real() * w.real() - v.imag() * w.imag(), v.real() * w.imag() + v.imag() * w.real() }; x[a + k] = u + q; x[a + k + h] = u - q; }
	}
private:
	int N; std::vector<std::complex<double>> turn; std::vector<int> order;
};

// da righe della trasformata a fasce logaritmiche, 20 Hz - 20 kHz
class Bands
{
public:
	Bands(int count, int rows, double hz) : from((size_t) count), to((size_t) count), at((size_t) count)
	{
		for (int b = 0; b < count; ++b) { const auto f = [&](double k) { return 20 * std::pow(1000.0, k / count) / hz; }; const size_t i = (size_t) b; at[i] = (float) std::min(f(b + .5), rows - 2.0); from[i] = std::min((int) std::ceil(f(b)), rows - 1); to[i] = std::min((int) std::ceil(f(b + 1.0)), rows); }
	}
	int count() const { return (int) at.size(); }
	// get(riga) = ampiezza; le fasce piu' strette di una riga sono interpolate
	template <typename F> float operator()(int b, F get) const
	{
		const size_t i = (size_t) b; const int k = (int) at[i]; const float f = at[i] - (float) k, a = get(k); float v = a + (get(k + 1) - a) * f; for (int j = from[i]; j < to[i]; ++j) v = std::max(v, (float) get(j)); return v;
	}
private:
	std::vector<int> from, to; std::vector<float> at;
};

struct Move { bool scrub = false; double speed = 1, scan = 1; };

// la registrazione. Pesa una decina di MB: si scambia intera, senza copiarla nel thread audio
struct Tape
{
	static constexpr int kFrames = 400, kBins = 1024, kHop = 512, kSize = 2048, kBands = 120;
	std::array<std::vector<float>, 2> mag, turn, phase, pcm; std::vector<uint8_t> heat; int head = 0, filled = 0;
	Tape() { for (int c = 0; c < 2; ++c) { for (auto* v : { &mag[(size_t) c], &turn[(size_t) c], &phase[(size_t) c] }) v->assign((size_t) kFrames * kBins, 0); pcm[(size_t) c].assign((size_t) kFrames * kHop, 0); } heat.assign((size_t) kFrames * kBands, 0); }
};

class Reel
{
public:
	static constexpr int FR = Tape::kFrames, NB = Tape::kBins, HOP = Tape::kHop, N = Tape::kSize;
	explicit Reel(double rate) : bands(Tape::kBands, NB, rate / N) { for (int i = 0; i < N; ++i) window[(size_t) i] = .5 - .5 * std::cos(kTwoPi * i / N); }
	Tape tape; double rel = 0, pos = 1; int written = -1;          // written = ultimo fotogramma registrato, per il pannello
	void restart() { for (auto& c : in) c.fill(0); for (auto& c : out) c.fill(0); for (auto& c : last) c.fill(0); for (auto& c : run) c.fill(0); at = 0; rel = 0; pos = 1; lastScan = -1; lastScrub = false; }

	// un campione; il suono esce kSize campioni dopo, a pieno livello
	void tick(float& l, float& r, const Move& m) noexcept
	{
		in[0][(size_t) at] = l; in[1][(size_t) at] = r; l = out[0][(size_t) at]; r = out[1][(size_t) at]; out[0][(size_t) at] = out[1][(size_t) at] = 0;
		at = at + 1 == N ? 0 : at + 1; if (at % HOP == 0) frame(m, true);
	}
	// un fotogramma: in = gli ultimi 2048 campioni; sound = serve anche il suono ricostruito
	void frame(const Move& m, bool sound) noexcept
	{
		auto& t = tape; bool jump = false; constexpr double PI = kTwoPi / 2;
		if (! m.scrub) { t.head = t.head + 1 == FR ? 0 : t.head + 1; t.filled = std::min(t.filled + 1, FR); pos = 1; }
		else {
			const double n = std::max(t.filled, 2);
			if (! lastScrub || m.scan != lastScan) { jump = true; rel = m.scan * (n - 1); }      // si parte, o si salta, dal punto di Scan
			else { const double x = rel + m.speed; jump = x >= n || x < 0; rel = wrap(x, n); }     // al giro le fasi ripartono
			pos = rel / (n - 1);
		}
		lastScan = m.scan; lastScrub = m.scrub;
		for (int i = 0, k = at; i < N; ++i, k = k + 1 == N ? 0 : k + 1) z[(size_t) i] = { in[0][(size_t) k] * window[(size_t) i], in[1][(size_t) k] * window[(size_t) i] };
		if (! m.scrub) for (size_t c = 0; c < 2; ++c) for (int i = 0; i < HOP; ++i) t.pcm[c][(size_t) (t.head * HOP + i)] = in[c][(size_t) ((at + N - HOP + i) % N)];
		fft.run(z.data()); y.fill(0);
		const int n = std::max(t.filled, 2), r0 = (int) rel, old = t.head - n + 1, f0 = ((old + r0) % FR + FR) % FR, f1 = ((old + (r0 + 1) % n) % FR + FR) % FR; const float fr = (float) (rel - r0); const std::complex<double> j { 0, 1 };
		for (int b = 0; b < NB; ++b) {
			const auto p = z[(size_t) b], q = std::conj(z[(size_t) ((N - b) % N)]); const std::complex<double> x[2] { (p + q) * .5, (p - q) * std::complex<double>(0, -.5) }; std::complex<double> o[2];
			for (size_t c = 0; c < 2; ++c) {
				const float ph = (float) std::atan2(x[c].imag(), x[c].real()); float& before = last[c][(size_t) b]; const float d = (float) (wrap(ph - before + PI, kTwoPi) - PI); before = ph;
				if (! m.scrub) { const size_t i = (size_t) (t.head * NB + b); t.mag[c][i] = (float) std::abs(x[c]); t.turn[c][i] = d; t.phase[c][i] = ph; o[c] = x[c]; }
				else {
					const size_t i = (size_t) (f0 * NB + b), k = (size_t) (f1 * NB + b); const float amp = t.mag[c][i] + (t.mag[c][k] - t.mag[c][i]) * fr; double& a = run[c][(size_t) b];
					a = jump ? t.phase[c][i] : wrap(a + t.turn[c][i] + (t.turn[c][k] - t.turn[c][i]) * fr + PI, kTwoPi) - PI; o[c] = { amp * std::cos(a), amp * std::sin(a) };
				}
			}
			if (b == 0) y[0] = { o[0].real(), o[1].real() }; else { y[(size_t) b] = o[0] + j * o[1]; y[(size_t) (N - b)] = std::conj(o[0]) + j * std::conj(o[1]); }
		}
		if (! m.scrub) {
			const size_t h = (size_t) t.head; for (int b = 0; b < Tape::kBands; ++b) { const float v = bands(b, [&](int k) { return std::max(t.mag[0][h * NB + (size_t) k], t.mag[1][h * NB + (size_t) k]); }) / (N / 4); t.heat[h * Tape::kBands + (size_t) b] = (uint8_t) std::clamp(255 * (1 + 20 * std::log10(v + 1e-9f) / 72), 0.0f, 255.0f); }
			written = t.head;
		}
		if (! sound) return;
		for (auto& v : y) v = std::conj(v); fft.run(y.data());
		for (int i = 0, k = at; i < N; ++i, k = k + 1 == N ? 0 : k + 1) { const double g = window[(size_t) i] / (1.5 * N); out[0][(size_t) k] += (float) (y[(size_t) i].real() * g); out[1][(size_t) k] -= (float) (y[(size_t) i].imag() * g); }
	}
	// la registrazione rifatta da un suono: l'ultimo campione e' il piu' nuovo. Fuori dal thread audio
	void record(const std::vector<float>& l, const std::vector<float>& r)
	{
		tape = {}; restart(); const int n = (int) std::min(l.size(), (size_t) FR * HOP) / HOP * HOP; const size_t from = l.size() - (size_t) n;
		for (int i = 0; i < n; ++i) { in[0][(size_t) at] = l[from + (size_t) i]; in[1][(size_t) at] = r[from + (size_t) i]; at = at + 1 == N ? 0 : at + 1; if (at % HOP == 0) frame({}, false); }
	}
	// il suono registrato, dal piu' vecchio
	void sound(std::vector<float>& l, std::vector<float>& r) const
	{
		const auto& t = tape; l.clear(); r.clear(); for (int k = t.filled; --k >= 0;) { const int f = (t.head - k + FR) % FR; for (int i = 0; i < HOP; ++i) { l.push_back(t.pcm[0][(size_t) (f * HOP + i)]); r.push_back(t.pcm[1][(size_t) (f * HOP + i)]); } }
	}
private:
	static double wrap(double v, double n) { v -= n * std::floor(v / n); return v >= n ? 0 : v; }
	Fourier fft { N }; Bands bands; std::array<double, N> window {}; std::array<std::array<float, N>, 2> in {}, out {}; std::array<std::array<float, NB>, 2> last {}; std::array<std::array<double, NB>, 2> run {}; std::array<std::complex<double>, N> z {}, y {}; int at = 0; double lastScan = -1; bool lastScrub = false;
};
}
