// I parziali dei corpi di Cex ModalVoice, dalle formule del motore: rapporto con la nota, livello e secondi per scendere di 60 dB. Per lo schermo.
#pragma once
#include "../resonator/Materials.h"
#include "Model.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace cexmo {
struct Partial { double ratio, level, seconds; };
struct Body { int model = 0, material = 0; double geometry = .4, bright = .6, damping = .5, position = .3, timbre = .5; };      // geometry: con un materiale e' Inharm, 0,5 al centro
inline constexpr const char* kChordName[11] { "octaves", "min 7", "minor", "min add9", "min add11", "fifths", "maj add11", "maj add9", "major", "maj 7", "sus 4" };
inline constexpr double kChord[11][5] { { 0, -12, 0, .01, 12 }, { 0, -12, 3, 7, 10 }, { 0, -12, 3, 7, 12 }, { 0, -12, 3, 7, 14 }, { 0, -12, 3, 7, 17 }, { 0, -12, 7, 12, 19 }, { 0, -12, 4, 7, 17 }, { 0, -12, 4, 7, 14 }, { 0, -12, 4, 7, 12 }, { 0, -12, 4, 7, 11 }, { 0, -12, 5, 7, 12 } };
inline int chordAt(double geometry) { return std::clamp((int) (geometry * 10 + .5), 0, 10); }
// hz: la nota. Per le corde livello e durata sono indicativi
inline void partialsOf(const Body& b, double hz, std::vector<Partial>& o)
{
	o.clear(); const double f0 = hz / kRate, soft = 250 * std::exp2(5 * b.timbre + b.bright), tau = 6.283185307179586; const auto length = [f0](double r, double q) { return 2.2 * (1 + f0 * r * q) / (f0 * r) / kRate; }; const auto pick = [&](int i) { return .5 + .5 * std::cos(tau * b.position * i); }; double q = 500 * std::pow(10, 3.2 * b.damping);
	if (b.model == modal && b.material > 0) {
		const auto& m = cexres::materials()[(size_t) b.material].modes; double loss = b.bright * (2 - b.bright) * .85 + .15, top = 0; for (const auto& x : m) top = std::max(top, x.level); int i = 0;
		for (const auto& x : m) { const double r = std::pow(x.ratio, .85 + .3 * b.geometry); if (r * f0 >= .37) break; o.push_back({ r, x.level / top * pick(i++), length(r, std::min(q * x.length, 3e6)) }); loss += .075 * (1 - loss); q *= loss; } return;
	}
	if (b.model == modal) {
		double st = Model::stiffness(b.geometry), x = 1; const double a = std::pow(1 - b.geometry, 8), br = b.bright * (1 - .2 * a), rate = b.geometry * (2 - b.geometry) * .1; double loss = br * (2 - br) * .85 + .15;
		for (int j = 0; j < 52; ++j) { const double r = (j + 1) * x; if (r * f0 >= .37) break; o.push_back({ r, std::min(1.2, .55 + .12 * r) / (1 + std::pow(r * hz / soft, 2)) * pick(j), length(r, q) }); x += st; st *= st < 0 ? .93 : .98; loss += rate * (1 - loss); q *= loss; } return;
	}
	if (b.model == ominous) return; const bool one = b.model == oneString; const double bend = one ? std::pow(std::max(0.0, b.geometry - .25), 2) * .004 : 0;
	for (int n = 0; n < (one ? 1 : 5); ++n) { if (! one && b.geometry < .05 && (n == 2 || n == 3)) continue; const double t = one ? 1 : std::exp2(kChord[chordAt(b.geometry)][n] / 12); for (int j = 1; j < (one ? 33 : 9); ++j) { const double r = t * j * std::sqrt(1 + bend * j * j); if (r * hz > 14000) break; o.push_back({ r, std::abs(std::sin(tau / 2 * j * (.08 + .42 * b.position))) / std::pow(j, 1.1 - .8 * b.bright), 2.2 * q / kRate * 1.2 / (1 + j * (1.05 - b.bright) * .6) }); } }
}
inline double lengthOf(const std::vector<Partial>& p) { double s = 0; for (const auto& x : p) s = std::max(s, x.seconds); return s; }
}
