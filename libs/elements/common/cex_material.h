// cex_material.h - table of modes ("material") for the modal resonators of cex.elmnts~ and cex.rngs~ (MIT)
// The object fills a CexMaterial from its messages and makes it current with CexMaterialScope while it renders;
// the resonators read it with cex_material(). With no modes they use the original formula.
// thread_local: Live renders tracks on more threads, each perform routine runs whole on one of them.
#pragma once
#include <atomic>
#include <cmath>

const int kCexModes = 64;

struct CexModes {
	int n = 0;                       // 0 = off (original resonator)
	double ratio[kCexModes];         // to the note, ascending
	double gain[kCexModes];          // level of the mode when it is struck
	double decay[kCexModes];         // length, 1 = as the first mode of the original resonator
};

struct CexMaterial {
	CexModes m, next;
	std::atomic<int> state{0};       // 0 free, 1 being written, 2 ready for the audio thread
	std::atomic<double> buzz{0.0};   // rattling bridge, 0..1

	// message "modes r g d r g d ...", no numbers = off. Returns false when the audio thread has not taken the last one.
	template <class F> void write(int numbers, F value) {
		state.store(1, std::memory_order_release);
		int n = numbers / 3;
		if (n > kCexModes) n = kCexModes;
		for (int i = 0; i < n; ++i) {
			double r = value(i * 3), g = value(i * 3 + 1), d = value(i * 3 + 2);
			next.ratio[i] = r > 0.01 ? r : 0.01;
			next.gain[i] = g;
			next.decay[i] = d > 0.0001 ? d : 0.0001;
		}
		next.n = n;
		state.store(2, std::memory_order_release);
	}
	void take() {                    // audio thread, start of a vector
		int ready = 2;
		if (state.compare_exchange_strong(ready, 3, std::memory_order_acquire)) {
			m = next;
			int mine = 3;
			state.compare_exchange_strong(mine, 0);
			++version;
		}
	}
	int version = 1;
};

inline const CexMaterial*& cex_material_slot() {
	static thread_local const CexMaterial* p = nullptr;
	return p;
}
inline const CexMaterial* cex_material() { return cex_material_slot(); }
struct CexMaterialScope {
	explicit CexMaterialScope(CexMaterial* p) { p->take(); cex_material_slot() = p; }
	~CexMaterialScope() { cex_material_slot() = nullptr; }
};

// Ratios after Inharm, worked out again only when something changes. geometry 0.5 = the ratios of the table,
// 0 and 1 = ratio^0.85 and ratio^1.15.
struct CexRatios {
	double r[kCexModes];
	double geometry;
	int version;
	const CexMaterial* from;
	void Init() { geometry = -1.0; version = 0; from = nullptr; }
	void Update(const CexMaterial& c, double g) {
		if (from == &c && version == c.version && std::fabs(g - geometry) < 0.00005) return;
		from = &c; version = c.version; geometry = g;
		const double x = 1.0 + 0.15 * (2.0 * g - 1.0);
		for (int i = 0; i < c.m.n; ++i) r[i] = std::pow(c.m.ratio[i], x);
	}
};

// The loose foot of the bridge of a trumpet marine: at each period, while the string pushes far enough, the foot leaves
// the board and strikes it. Clicks at the period of the note, stronger than the note in the highs; they fade before it.
struct CexBuzz {
	double env, peak, hp;
	void Init() { env = peak = hp = 0.0; }
	double Process(double x, double amount, double sr) {
		const double a = std::fabs(x);
		env = a > env ? a : env * (1.0 - 25.0 / sr);
		peak = env > peak ? env : peak * (1.0 - 0.4 / sr);
		if (env < 1e-7) { hp = 0.0; return x; }
		const double contact = std::tanh(12.0 * (x / env - 0.45));
		const double k = 1.0 - std::exp(-6.2832 * 900.0 / sr);
		hp += k * (contact - hp);
		return x + amount * amount * 6.0 * env * std::sqrt(env / (peak + 1e-9)) * (contact - hp) * 0.5;
	}
};
