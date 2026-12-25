#include "Model.h"
#include "tides2/poly_slope_generator.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>

namespace cexto {
static_assert(kOuts == tides::PolySlopeGenerator::num_outputs);
struct Model::Core
{
	alignas(16) unsigned char memory[sizeof(tides::PolySlopeGenerator)]; tides::PolySlopeGenerator* osc = nullptr; stmlib::GateFlags gate[kBlock]; tides::PolySlopeGenerator::OutputSample out[kBlock];
	void start() { std::memset(memory, 0, sizeof memory); std::memset(gate, 0, sizeof gate); std::memset(out, 0, sizeof out); osc = new (memory) tides::PolySlopeGenerator; osc->Init(); }
};
Model::Model() : core(std::make_unique<Core>()) { core->start(); }
Model::~Model() = default; Model::Model(Model&&) noexcept = default; Model& Model::operator=(Model&&) noexcept = default;
void Model::prepare() { core->start(); slide = false; }
void Model::render(const Controls& c, float out[kOuts][kBlock])
{
	auto& k = *core; const auto go = [this](float& v, double to) { const auto t = (float) std::clamp(to, 0.0, 1.0); v = slide ? v + .1f * (t - v) : t; }; go(shape, c.shape); go(slope, c.slope); go(smooth, c.smooth); slide = true;
	k.osc->set_outputs((size_t) c.outs); k.osc->Render(tides::RAMP_MODE_LOOPING, tides::OUTPUT_MODE_SLOPE_PHASE, tides::RANGE_AUDIO, (float) std::clamp(c.freq, 0.0, .4), slope, shape, smooth, (float) std::clamp(c.shift, 0.0, 1.0), k.gate, nullptr, k.out, kBlock);
	bool good = true; for (int i = 0; i < kBlock; ++i) for (int j = 0; j < kOuts; ++j) { out[j][i] = k.out[i].channel[j] * .2f; good = good && std::isfinite(out[j][i]); }
	if (! good) { prepare(); for (int j = 0; j < kOuts; ++j) std::fill_n(out[j], kBlock, 0.f); }
}
}
