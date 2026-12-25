#include "Model.h"
#include "plaits/dsp/voice.h"
#include <cmath>
#include <cstring>

constinit thread_local double kSampleRate = 48000, a0 = 55.0 / 48000;

namespace cexmv {
struct Model::Core
{
	static constexpr size_t kMemory = 32768;
	alignas(16) unsigned char memory[kMemory]; plaits::Voice voice; double rate = 48000; uint32_t seed = 0x21, state = 0x21; int last = -1;
	void enter() const { kSampleRate = rate; a0 = 55 / rate; stmlib::Random::Seed(state); }
	void start() { enter(); std::memset(memory, 0, kMemory); stmlib::BufferAllocator a(memory, kMemory); voice.Init(&a); std::memset(memory, 0, kMemory); last = -1; state = stmlib::Random::state(); }
};
Model::Model() : core(std::make_unique<Core>()) {}
Model::~Model() = default; Model::Model(Model&&) noexcept = default; Model& Model::operator=(Model&&) noexcept = default;
void Model::prepare(double r, uint32_t s) { core->rate = r; core->seed = core->state = s; core->start(); }
void Model::render(const Controls& c, double* out, double* aux)
{
	auto& k = *core; k.enter(); if (c.model != k.last) { k.last = c.model; std::memset(k.memory, 0, Core::kMemory); }      // i modelli si dividono la stessa memoria
	const plaits::Patch p { c.note, c.harmonics, c.timbre, c.morph, c.fmEnv, c.timbreEnv, c.morphEnv, c.model, c.decay, c.colour };
	plaits::Modulations m {}; m.trigger = c.trigger ? 1 : 0; m.level = c.level; m.trigger_patched = true; m.level_patched = c.hold;
	k.voice.Render(p, m, out, aux, kBlock); k.state = stmlib::Random::state(); double sum = 0; for (int i = 0; i < kBlock; ++i) sum += out[i] + aux[i];
	if (! std::isfinite(sum)) { k.start(); for (int i = 0; i < kBlock; ++i) out[i] = aux[i] = 0; }
}
}
