// Generato da tools/genexpr2cpp.js a partire da dsp/amenbreak, solo per il confronto in amenbreak_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class AmenVoiceRef
{
public:
	enum Param { p_tune, p_decay, p_lev, p_fsr, p_hit, numParams };
	static constexpr int numIns = 1, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_tune: m_tune = gen::clamp(v, -1e30, 1e30); break;
			case p_decay: m_decay = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_fsr: m_fsr = gen::clamp(v, -1e30, 1e30); break;
			case p_hit: m_hit = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_smp(const gen::Buffer& b) noexcept { m_smp = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ph = 1000000000.0;
		m_pho = 1000000000.0;
		m_env = 0.0;
		m_go = 0.0;
		m_g = 0.0;
		m_inc = 1.0;
		m_inco = 1.0;
		m_hz = 0.0;
		m_sg = 1.0;
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_v = 0.0, v_len = 0.0, v_ch = 0.0, v_x0 = 0.0, v_x1 = 0.0, v_am = 0.0;
		v_v = v_in1;
		if (m_hit != m_hz) {
			if (m_hit > 0.0) {
				v_v = (m_hit - (2.0 * gen::floor((m_hit / 2.0))));
			}
			m_hz = m_hit;
		}
		v_len = m_smp.dim();
		if (v_v > 0.0) {
			m_pho = m_ph;
			m_inco = m_inc;
			m_go = (m_env * m_g);
			m_inc = gen::div((gen::pow(2.0, (m_tune / 12.0)) * m_fsr), sr);
			m_ph = 0.0;
			m_env = 1.0;
			m_g = (v_v * v_v);
		}
		v_ch = ((m_smp.channels() > 1.5) ? 1.0 : 0.0);
		v_x0 = 0.0;
		v_x1 = 0.0;
		if (m_ph < (v_len - 1.0)) {
			v_am = (m_env * m_g);
			v_x0 = (m_smp.peek<gen::Interp::Linear, gen::Bound::Ignore>(m_ph, 0.0) * v_am);
			v_x1 = (m_smp.peek<gen::Interp::Linear, gen::Bound::Ignore>(m_ph, v_ch) * v_am);
		}
		if ((m_pho < (v_len - 1.0)) && (m_go > 0.00001)) {
			v_x0 = (v_x0 + (m_smp.peek<gen::Interp::Linear, gen::Bound::Ignore>(m_pho, 0.0) * m_go));
			v_x1 = (v_x1 + (m_smp.peek<gen::Interp::Linear, gen::Bound::Ignore>(m_pho, v_ch) * m_go));
		}
		m_ph = gen::min((m_ph + m_inc), 1000000000.0);
		m_pho = gen::min((m_pho + m_inco), 1000000000.0);
		if (m_decay < 0.995) {
			m_env = (m_env * gen::exp(gen::div((-6.9), gen::max((0.008 * sr), gen::div(((m_decay * m_decay) * v_len), gen::max(0.01, m_inc))))));
		}
		m_go = (m_go * gen::exp(gen::div((-1.0), (0.0015 * sr))));
		m_sg = (m_sg + ((gen::dbtoa(m_lev) - m_sg) * 0.01));
		v_out1 = (v_x0 * m_sg);
		v_out2 = (v_x1 * m_sg);
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_tune = 0.0;
	double m_decay = 1.0;
	double m_lev = 0.0;
	double m_fsr = 48000.0;
	double m_hit = 0.0;
	double m_ph = 1000000000.0;
	double m_pho = 1000000000.0;
	double m_env = 0.0;
	double m_go = 0.0;
	double m_g = 0.0;
	double m_inc = 1.0;
	double m_inco = 1.0;
	double m_hz = 0.0;
	double m_sg = 1.0;
	gen::Buffer m_smp;
};
