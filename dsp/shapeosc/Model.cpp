#include "Model.h"
#include "braids/macro_oscillator.h"
#include "braids/quantizer.h"
#include "braids/quantizer_scales.h"
#include "stmlib/utils/random.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace cexso {
static_assert(kModels == braids::MACRO_OSC_SHAPE_LAST && kScales == sizeof(braids::scales) / sizeof(braids::scales[0]));
Scale scaleOf(int i) { const auto& s = braids::scales[std::clamp(i, 0, kScales - 1)]; return { (int) s.num_notes, s.notes }; }
struct Model::Core
{
	alignas(16) unsigned char memory[sizeof(braids::MacroOscillator)]; braids::MacroOscillator* osc = nullptr; braids::Quantizer quantizer; uint8_t sync[kBlock]; int16_t buffer[kBlock]; uint32_t state = 0x21; int scale = -1; double heard = 60;
	void start(uint32_t s)      // l'originale non da' un valore a tutti i suoi dati: prima si azzera la memoria
	{
		std::memset(memory, 0, sizeof memory); std::memset(sync, 0, sizeof sync); osc = new (memory) braids::MacroOscillator; osc->Init(kRate); osc->set_pitch(48 << 7); osc->set_shape(braids::MACRO_OSC_SHAPE_CSAW); quantizer.Init(); scale = -1; state = s;
	}
};
Model::Model() : core(std::make_unique<Core>()) { core->start(0x21); }
Model::~Model() = default; Model::Model(Model&&) noexcept = default; Model& Model::operator=(Model&&) noexcept = default;
void Model::prepare(uint32_t s) { core->start(s); }
double Model::heard() const { return core->heard; }
void Model::render(const Controls& c, float* out)
{
	auto& k = *core; stmlib::Random::Seed(k.state); if (c.scale != k.scale) { k.scale = c.scale; k.quantizer.Init(); k.quantizer.Configure(braids::scales[std::clamp(c.scale, 0, kScales - 1)]); }
	const auto pot = [](double v) { return (int16_t) (std::clamp(v, 0.0, 1.0) * 32767); }; k.osc->set_parameters(pot(c.timbre), pot(c.color)); k.osc->set_shape((braids::MacroOscillatorShape) std::clamp(c.model, 0, kModels - 1));
	const int p = std::clamp((int) k.quantizer.Process((int) std::lround(std::clamp(c.note, 0.0, 127.0) * 128), (60 + c.root) << 7) + (int) std::lround(c.drift * 128), 0, 16383); k.heard = p / 128.0; k.osc->set_pitch((int16_t) p); if (c.strike) k.osc->Strike();
	k.osc->Render(k.sync, k.buffer, kBlock); for (int i = 0; i < kBlock; ++i) out[i] = (float) (k.buffer[i] / 32767.0); k.state = stmlib::Random::state();
}
}
