// Un oscillatore di Cex ShapeOsc: i 48 modelli di libs/braids, a blocchi di 32 campioni a 96 kHz. Il resto del progetto vede solo questo file.
#pragma once
#include <cstdint>
#include <memory>

namespace cexso {
constexpr int kModels = 48, kBlock = 32, kScales = 49; constexpr double kRate = 96000;
struct Controls { int model = 0, scale = 0, root = 0; double note = 60, timbre = .5, color = .5, drift = 0; bool strike = false; };      // drift: semitoni aggiunti dopo la scala
struct Scale { int size; const int16_t* degree; };      // gradi in 128esimi di semitono; size 0: nessuna scala
Scale scaleOf(int);
class Model
{
public:
	Model(); ~Model(); Model(Model&&) noexcept; Model& operator=(Model&&) noexcept;
	void prepare(uint32_t seed);                           // non alloca
	void render(const Controls&, float* out);              // kBlock campioni fra -1 e 1
	double heard() const;                                  // la nota che suona, dopo la scala
private:
	struct Core; std::unique_ptr<Core> core;
};
}
