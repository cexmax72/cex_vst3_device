#include "Model.h"
#include "../resonator/Materials.h"
#include "elements/dsp/part.h"
#include "elements/resources.h"
#include "stmlib/utils/random.h"
#include <algorithm>
#include <cmath>
#include <cstring>

double elements::Dsp::kSampleRate = cexmo::kRate, elements::Dsp::kSrFactor = 32000 / cexmo::kRate, elements::Dsp::kIntervalCorrection = -7.01955000865387;      // 12 log2(32000 / 48000)

namespace cexmo {
struct Model::Core
{
	alignas(32) unsigned char memory[sizeof(elements::Part)]; elements::Part* part = nullptr; std::array<uint16_t, 32768> reverb; CexMaterial material; std::array<double, kPots> pot, lead, now; double note = 0; uint32_t state = 0x21, seed = 1; int model = 0, table = 0;
	void start()      // l'originale non da' un valore a tutti i suoi dati: prima si azzera la memoria
	{
		std::memset(memory, 0, sizeof memory); part = new (memory) elements::Part; part->Init(reverb.data()); uint32_t s[3] { seed, seed * 7919u, seed * 104729u }; part->Seed(s, 3); state = seed * 2654435761u; pot.fill(0); lead.fill(0); now.fill(0); choose();
	}
	void choose()
	{
		part->set_easter_egg(model == ominous); part->set_resonator_model((elements::ResonatorModel) std::min(model, 2)); const auto& m = cexres::materials()[(size_t) (model == modal ? table : 0)].modes;
		material.write((int) m.size() * 3, [&m](int i) { const auto& x = m[(size_t) (i / 3)]; return i % 3 == 0 ? x.ratio : i % 3 == 1 ? x.level : x.length; });
	}
};
Model::Model() : core(std::make_unique<Core>()) { core->start(); }
Model::~Model() = default; Model::Model(Model&&) noexcept = default; Model& Model::operator=(Model&&) noexcept = default;
void Model::prepare(uint32_t s) { core->seed = s; core->start(); jump = true; }
void Model::load(int model, int material) { auto& k = *core; k.model = std::clamp(model, 0, kModels - 1); k.table = std::clamp(material, 0, kMaterials - 1); k.part->Quiet(); k.choose(); jump = true; }
double Model::value(Pot p) const { return core->now[p]; }
double Model::stiffness(double g) { const double x = std::clamp(g, 0.0, .9995) * 256; const int i = (int) x; return elements::lut_stiffness[i] + (elements::lut_stiffness[i + 1] - elements::lut_stiffness[i]) * (x - i); }
void Model::render(const Controls& c, double* left, double* right)
{
	auto& k = *core; stmlib::Random::Seed(k.state); const double all = jump ? 1 : .01;
	// come il pannello dell'originale: tutto scorre in 30 ms, e alcuni comandi passano da un secondo filtro
	for (size_t i = 0; i < kPots; ++i) {
		k.pot[i] += (c.pot[i] - k.pot[i]) * all; const double slow = jump ? 1 : i == pFlow || i == pMallet || i == pGeometry ? .05 : i == pPosition || i == pSpace ? .01 : 1; k.lead[i] += (k.pot[i] - k.lead[i]) * slow;
		k.now[i] = std::clamp(k.lead[i] + c.mod[i], 0.0, i == pSpace ? 2 : i == pStrikeT ? .995 : i <= pContour ? 1 : .9995);
	}
	jump = false; auto& p = *k.part->mutable_patch(); const auto& v = k.now;
	p.exciter_bow_level = v[pBow]; p.exciter_blow_level = v[pBlow]; p.exciter_strike_level = v[pStrike]; p.exciter_envelope_shape = v[pContour]; p.exciter_bow_timbre = v[pBowT]; p.exciter_blow_timbre = v[pBlowT]; p.exciter_strike_timbre = v[pStrikeT]; p.exciter_blow_meta = v[pFlow]; p.exciter_strike_meta = v[pMallet];
	p.resonator_geometry = v[pGeometry]; p.resonator_brightness = v[pBright]; p.resonator_damping = v[pDamping]; p.resonator_position = v[pPosition]; p.space = v[pSpace]; k.material.buzz.store(c.buzz, std::memory_order_relaxed);
	elements::PerformanceState s {}; s.gate = c.gate; s.note = std::clamp(c.note, -40.0, 150.0); s.strength = std::clamp(c.strength, 0.0, 1.0); double none[kBlock] {}, hit[kBlock]; for (int i = 0; i < kBlock; ++i) hit[i] = c.strike ? c.strike[i] : 0;
	{ const CexMaterialScope scope(&k.material); k.part->Process(s, none, hit, left, right, kBlock); }
	bool fine = true; const auto soft = [&fine](double x) { x *= .5; const double q = x * x; x *= (27 + q) / (27 + 9 * q); fine = fine && std::isfinite(x); return x; }; for (int i = 0; i < kBlock; ++i) { left[i] = soft(left[i]); right[i] = soft(right[i]); }
	k.state = stmlib::Random::state(); if (! fine) { k.start(); jump = true; std::fill_n(left, kBlock, 0.0); std::fill_n(right, kBlock, 0.0); }
}
}
