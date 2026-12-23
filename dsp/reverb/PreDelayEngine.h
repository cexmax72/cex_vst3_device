// Generato da tools/genexpr2cpp.js a partire da predelay.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class PreDelayEngine
{
public:
	enum Param { p_pd, numParams };
	static constexpr int numIns = 2, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_pd: m_pd = gen::clamp(v, 0.0, 4000.0); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_a = 0.0;
		m_b = 0.0;
		m_x = 1.0;
		m_dl.clear();
		m_dr.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_t = 0.0, v_la = 0.0, v_ra = 0.0, v_lb = 0.0, v_rb = 0.0;
		m_dl.step();
		m_dr.step();
		v_t = gen::min(gen::floor(((m_pd * 0.001) * sr)), 524000.0);
		if ((m_x >= 1.0) && (v_t != m_b)) {
			m_a = m_b;
			m_b = v_t;
			m_x = 0.0;
		}
		m_x = gen::min((m_x + gen::div(1.0, (0.03 * sr))), 1.0);
		v_la = v_in1;
		v_ra = v_in2;
		v_lb = v_in1;
		v_rb = v_in2;
		if (m_a > 0.0) {
			v_la = m_dl.read<gen::Interp::Linear>(m_a);
			v_ra = m_dr.read<gen::Interp::Linear>(m_a);
		}
		if (m_b > 0.0) {
			v_lb = m_dl.read<gen::Interp::Linear>(m_b);
			v_rb = m_dr.read<gen::Interp::Linear>(m_b);
		}
		m_dl.write(v_in1);
		m_dr.write(v_in2);
		v_out1 = (v_la + ((v_lb - v_la) * m_x));
		v_out2 = (v_ra + ((v_rb - v_ra) * m_x));
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_pd = 0.0;
	double m_a = 0.0;
	double m_b = 0.0;
	double m_x = 1.0;
	gen::Delay<524288> m_dl;
	gen::Delay<524288> m_dr;
};
