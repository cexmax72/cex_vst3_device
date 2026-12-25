// Un oscillatore di Cex TideOsc: la rampa di libs/tides2 a blocchi di 8 campioni, come cex.tide4~. Il resto del progetto vede solo questo file.
#pragma once
#include <memory>

namespace cexto {
constexpr int kOuts = 4, kBlock = 8; constexpr double kRate = 48000;
struct Controls { double freq = .002, shape = .5, slope = .5, smooth = .5, shift = .5; int outs = 1; };      // freq: cicli per campione; shift: .5 = nessuno sfasamento, 1 = un terzo di giro fra le copie
class Model
{
public:
	Model(); ~Model(); Model(Model&&) noexcept; Model& operator=(Model&&) noexcept;
	void prepare();                                        // non alloca; la rampa riparte da 0
	void jump() { slide = false; }                         // i prossimi comandi arrivano subito
	void render(const Controls&, float out[kOuts][kBlock]);      // fra -1 e 1; con outs 1 conta solo la prima uscita
private:
	struct Core; std::unique_ptr<Core> core; bool slide = false; float shape = .5f, slope = .5f, smooth = .5f;
};
}
