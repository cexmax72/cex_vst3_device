// Una voce di Cex ModalVoice: gli eccitatori, i quattro corpi e il riverbero di libs/elements, a blocchi di 16 campioni a 48 kHz. Il resto del progetto vede solo questo file.
#pragma once
#include <array>
#include <cstdint>
#include <memory>

namespace cexmo {
constexpr int kBlock = 16, kModels = 4, kMaterials = 9; constexpr double kRate = 48000, kFrozen = 1.11; enum { modal, oneString, fiveStrings, ominous };
enum Pot { pBow, pBlow, pStrike, pContour, pBowT, pBlowT, pStrikeT, pFlow, pMallet, pGeometry, pBright, pDamping, pPosition, pSpace, kPots };
// pot: le manopole, che scorrono come nel device; mod: quanto aggiungono le modulazioni. model e material si leggono con load()
struct Controls { double note = 60, strength = 1, buzz = 0; bool gate = false; std::array<double, kPots> pot {}, mod {}; const float* strike = nullptr; };      // strike: kBlock campioni che colpiscono il corpo, o niente
class Model
{
public:
	Model(); ~Model(); Model(Model&&) noexcept; Model& operator=(Model&&) noexcept;
	void prepare(uint32_t seed);                             // non alloca
	void load(int model, int material);                      // un altro corpo: quello di prima smette di suonare
	void snap() { jump = true; }                             // al prossimo blocco le manopole sono gia' arrivate
	void render(const Controls&, double* left, double* right);
	double value(Pot) const;                                 // dove e' adesso un comando, con le modulazioni
	static double stiffness(double geometry);
private:
	struct Core; std::unique_ptr<Core> core; bool jump = true;
};
}
