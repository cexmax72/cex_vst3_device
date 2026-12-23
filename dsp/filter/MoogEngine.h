// Generato da tools/genexpr2cpp.js a partire da moog.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class MoogEngine
{
public:
	enum Param { p_freq, p_res, numParams };
	static constexpr int numIns = 3, numOuts = 1;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_freq: m_freq = gen::clamp(v, 10.0, 22000.0); break;
			case p_res: m_res = gen::clamp(v, 0.0, 1.0); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_s1 = 0.0;
		m_s2 = 0.0;
		m_s3 = 0.0;
		m_s4 = 0.0;
		m_fsm = 1200.0;
		m_rsm = 0.3;
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0;
		double v_sk = 0.0, v_fc = 0.0, v_r = 0.0, v_k = 0.0, v_g = 0.0, v_G = 0.0, v_S = 0.0, v_G4 = 0.0, v_x = 0.0, v_y4p = 0.0;
		double v_u = 0.0, v_v = 0.0, v_y1 = 0.0, v_y2 = 0.0, v_y3 = 0.0, v_y4 = 0.0;
		v_sk = (1.0 - gen::exp(gen::div((-1.0), (0.005 * sr))));
		m_fsm = (m_fsm + ((m_freq - m_fsm) * v_sk));
		m_rsm = (m_rsm + ((m_res - m_rsm) * v_sk));
		v_fc = gen::clamp((m_fsm * gen::pow(2.0, v_in2)), 10.0, (sr * 0.45));
		v_r = gen::clamp((m_rsm + (v_in3 / 4.3)), 0.0, 1.05);
		v_k = (v_r * 4.2);
		v_g = gen::tan(gen::div((3.141592653589793 * v_fc), sr));
		v_G = gen::div(v_g, (1.0 + v_g));
		v_S = ((((((v_G * v_G) * v_G) * m_s1) + ((v_G * v_G) * m_s2)) + (v_G * m_s3)) + m_s4);
		v_G4 = (((v_G * v_G) * v_G) * v_G);
		v_x = (v_in1 * (1.0 + (0.35 * v_k)));
		v_y4p = gen::div(((v_G4 * v_x) + (v_S * (1.0 - v_G))), (1.0 + (v_k * v_G4)));
		v_u = (v_x - (v_k * v_y4p));
		v_u = (3.0 * gen::tanh((v_u / 3.0)));
		v_v = ((v_u - m_s1) * v_G);
		v_y1 = (v_v + m_s1);
		m_s1 = (v_y1 + v_v);
		v_v = ((v_y1 - m_s2) * v_G);
		v_y2 = (v_v + m_s2);
		m_s2 = (v_y2 + v_v);
		v_v = ((v_y2 - m_s3) * v_G);
		v_y3 = (v_v + m_s3);
		m_s3 = (v_y3 + v_v);
		v_v = ((v_y3 - m_s4) * v_G);
		v_y4 = (v_v + m_s4);
		m_s4 = (v_y4 + v_v);
		v_out1 = (v_y4 * 0.8);
		out[0] = v_out1;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_freq = 1200.0;
	double m_res = 0.3;
	double m_s1 = 0.0;
	double m_s2 = 0.0;
	double m_s3 = 0.0;
	double m_s4 = 0.0;
	double m_fsm = 1200.0;
	double m_rsm = 0.3;
};
