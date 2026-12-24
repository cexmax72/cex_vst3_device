// Generato da tools/genexpr2cpp.js a partire da sibil.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class SibilEngine
{
public:
	enum Param { p_amt, p_algo, p_mode, numParams };
	static constexpr int numIns = 2, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_amt: m_amt = gen::clamp(v, 0.0, 1.0); break;
			case p_algo: m_algo = gen::clamp(v, 0.0, 1.0); break;
			case p_mode: m_mode = gen::clamp(v, 0.0, 4.0); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_a1 = 0.0;
		m_a2 = 0.0;
		m_b1 = 0.0;
		m_b2 = 0.0;
		m_el = 0.0;
		m_eh = 0.0;
		m_s = 0.0;
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_x = 0.0, v_k = 0.0, v_y = 0.0, v_ka = 0.0, v_kr = 0.0, v_t = 0.0, v_g = 0.0;
		v_x = ((v_in1 + v_in2) * 0.5);
		v_k = (1.0 - gen::exp((0.0 - gen::div((6.283185307179586 * 3500.0), sr))));
		m_a1 = (m_a1 + ((v_x - m_a1) * v_k));
		v_y = (v_x - m_a1);
		m_a2 = (m_a2 + ((v_y - m_a2) * v_k));
		v_y = gen::abs((v_y - m_a2));
		v_x = gen::abs(v_x);
		v_ka = gen::div(1.0, (0.002 * sr));
		v_kr = gen::div(1.0, (0.02 * sr));
		if (v_x > m_el) {
			m_el = (m_el + ((v_x - m_el) * v_ka));
		} else {
			m_el = (m_el + ((v_x - m_el) * v_kr));
		}
		if (v_y > m_eh) {
			m_eh = (m_eh + ((v_y - m_eh) * v_ka));
		} else {
			m_eh = (m_eh + ((v_y - m_eh) * v_kr));
		}
		v_t = ((gen::clamp(((gen::div(m_eh, (m_el + 0.00001)) - 0.3) * 4.0), 0.0, 1.0) * gen::clamp(((m_el - 0.004) * 300.0), 0.0, 1.0)) * gen::clamp(((m_algo - 0.675) * 20.0), 0.0, 1.0));
		if (m_mode > 0.0) {
			v_t = 0.0;
		}
		m_s = (m_s + ((v_t - m_s) * v_ka));
		v_g = ((m_s * m_amt) * 0.5);
		v_out1 = (rng.noise() * v_g);
		v_out2 = (rng.noise() * v_g);
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_amt = 0.0;
	double m_algo = 0.0;
	double m_mode = 0.0;
	double m_a1 = 0.0;
	double m_a2 = 0.0;
	double m_b1 = 0.0;
	double m_b2 = 0.0;
	double m_el = 0.0;
	double m_eh = 0.0;
	double m_s = 0.0;
};
