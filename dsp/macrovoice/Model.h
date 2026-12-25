// Una voce di Cex MacroVoice: i 24 modelli di libs/plaits, a blocchi di 16 campioni. Il resto del progetto vede solo questo file.
#pragma once
#include <cstdint>
#include <memory>

namespace cexmv {
constexpr int kModels = 24, kBlock = 16;
struct Controls { int model = 0; double note = 60, harmonics = .5, timbre = .5, morph = .5, fmEnv = 0, timbreEnv = 0, morphEnv = 0, decay = .5, colour = .5, level = 1; bool trigger = false, hold = false; };
class Model
{
public:
	Model(); ~Model(); Model(Model&&) noexcept; Model& operator=(Model&&) noexcept;
	void prepare(double sampleRate, uint32_t seed);      // da 40 a 50 kHz circa; non alloca
	void render(const Controls&, double* out, double* aux);
private:
	struct Core; std::unique_ptr<Core> core;
};
}
