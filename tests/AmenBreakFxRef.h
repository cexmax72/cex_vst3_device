// Generato da tools/genexpr2cpp.js a partire da dsp/amenbreak, solo per il confronto in amenbreak_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class AmenFxRef
{
public:
	enum Param { p_drv, p_crs, p_ton, p_pun, p_rom, numParams };
	static constexpr int numIns = 2, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_drv: m_drv = gen::clamp(v, -1e30, 1e30); break;
			case p_crs: m_crs = gen::clamp(v, -1e30, 1e30); break;
			case p_ton: m_ton = gen::clamp(v, -1e30, 1e30); break;
			case p_pun: m_pun = gen::clamp(v, -1e30, 1e30); break;
			case p_rom: m_rom = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ef = 0.0;
		m_es = 0.0;
		m_cph = 1.0;
		m_h0 = 0.0;
		m_h1 = 0.0;
		m_t0 = 0.0;
		m_t1 = 0.0;
		m_f1 = 0.0;
		m_f2 = 0.0;
		m_f3 = 0.0;
		m_f4 = 0.0;
		m_sd = 0.2;
		m_sc = 0.0;
		m_st = 0.0;
		m_sp = 0.3;
		m_sr = 0.15;
		m_r1.clear();
		m_r2.clear();
		m_r3.clear();
		m_r4.clear();
		m_a1.clear();
		m_a2.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_x = 0.0, v_y = 0.0, v_l = 0.0, v_pk = 0.0, v_gp = 0.0, v_d = 0.0, v_nd = 0.0, v_mk = 0.0, v_q = 0.0, v_mc = 0.0;
		double v_c = 0.0, v_gh = 0.0, v_gl = 0.0, v_ms = 0.0, v_d1 = 0.0, v_p1 = 0.0, v_d2 = 0.0, v_p2 = 0.0, v_hh = 0.0;
		m_r1.step();
		m_r2.step();
		m_r3.step();
		m_r4.step();
		m_a1.step();
		m_a2.step();
		m_sd = (m_sd + ((m_drv - m_sd) * 0.001));
		m_sc = (m_sc + ((m_crs - m_sc) * 0.001));
		m_st = (m_st + ((m_ton - m_st) * 0.001));
		m_sp = (m_sp + ((m_pun - m_sp) * 0.001));
		m_sr = (m_sr + ((m_rom - m_sr) * 0.001));
		v_x = v_in1;
		v_y = v_in2;
		v_l = gen::max(gen::abs(v_x), gen::abs(v_y));
		m_ef = (m_ef + ((v_l - m_ef) * ((v_l > m_ef) ? (1.0 - gen::exp(gen::div((-1.0), (0.0005 * sr)))) : (1.0 - gen::exp(gen::div((-1.0), (0.03 * sr)))))));
		m_es = (m_es + ((v_l - m_es) * ((v_l > m_es) ? (1.0 - gen::exp(gen::div((-1.0), (0.02 * sr)))) : (1.0 - gen::exp(gen::div((-1.0), (0.06 * sr)))))));
		v_pk = gen::clamp(gen::div((m_ef - m_es), (m_ef + 0.001)), 0.0, 1.0);
		v_gp = (1.0 + ((m_sp * 1.2) * v_pk));
		v_x = (v_x * v_gp);
		v_y = (v_y * v_gp);
		v_d = (1.0 + ((m_sd * m_sd) * 20.0));
		v_nd = gen::min(1.0, (m_sd * 4.0));
		v_mk = gen::div(1.0, gen::pow(v_d, 0.55));
		v_x = (v_x + (((gen::tanh((v_x * v_d)) * v_mk) - v_x) * v_nd));
		v_y = (v_y + (((gen::tanh((v_y * v_d)) * v_mk) - v_y) * v_nd));
		m_cph = (m_cph + gen::pow(2.0, ((-4.0) * m_sc)));
		if (m_cph >= 1.0) {
			m_cph = (m_cph - gen::floor(m_cph));
			v_q = gen::pow(2.0, (15.0 - (12.0 * gen::sqrt(gen::max(0.0, m_sc)))));
			m_h0 = gen::div(gen::floor(((v_x * v_q) + 0.5)), v_q);
			m_h1 = gen::div(gen::floor(((v_y * v_q) + 0.5)), v_q);
		}
		v_mc = gen::min(1.0, (m_sc * 50.0));
		v_x = (v_x + ((m_h0 - v_x) * v_mc));
		v_y = (v_y + ((m_h1 - v_y) * v_mc));
		v_c = (1.0 - gen::exp(gen::div(((-6.283185307179586) * 900.0), sr)));
		m_t0 = gen::fixdenorm((m_t0 + ((v_x - m_t0) * v_c)));
		m_t1 = gen::fixdenorm((m_t1 + ((v_y - m_t1) * v_c)));
		v_gh = gen::dbtoa((9.0 * m_st));
		v_gl = gen::dbtoa(((-9.0) * m_st));
		v_x = ((m_t0 * v_gl) + ((v_x - m_t0) * v_gh));
		v_y = ((m_t1 * v_gl) + ((v_y - m_t1) * v_gh));
		v_ms = (sr * 0.001);
		v_d1 = m_a1.read<gen::Interp::Linear>((3.7 * v_ms));
		v_p1 = (v_x - (0.6 * v_d1));
		m_a1.write(v_p1);
		v_p1 = (v_d1 + (0.6 * v_p1));
		v_d2 = m_a2.read<gen::Interp::Linear>((5.3 * v_ms));
		v_p2 = (v_y - (0.6 * v_d2));
		m_a2.write(v_p2);
		v_p2 = (v_d2 + (0.6 * v_p2));
		m_f1 = gen::fixdenorm((m_f1 + ((m_r1.read<gen::Interp::Linear>((17.3 * v_ms)) - m_f1) * 0.45)));
		m_f2 = gen::fixdenorm((m_f2 + ((m_r2.read<gen::Interp::Linear>((23.9 * v_ms)) - m_f2) * 0.45)));
		m_f3 = gen::fixdenorm((m_f3 + ((m_r3.read<gen::Interp::Linear>((29.1 * v_ms)) - m_f3) * 0.45)));
		m_f4 = gen::fixdenorm((m_f4 + ((m_r4.read<gen::Interp::Linear>((35.7 * v_ms)) - m_f4) * 0.45)));
		v_hh = ((((m_f1 + m_f2) + m_f3) + m_f4) * 0.5);
		m_r1.write((v_p1 + (0.78 * (m_f1 - v_hh))));
		m_r2.write((v_p2 + (0.75 * (m_f2 - v_hh))));
		m_r3.write((v_p1 + (0.71 * (m_f3 - v_hh))));
		m_r4.write((v_p2 + (0.67 * (m_f4 - v_hh))));
		v_out1 = (v_x + ((m_f1 - m_f3) * m_sr));
		v_out2 = (v_y + ((m_f2 - m_f4) * m_sr));
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_drv = 0.2;
	double m_crs = 0.0;
	double m_ton = 0.0;
	double m_pun = 0.3;
	double m_rom = 0.15;
	double m_ef = 0.0;
	double m_es = 0.0;
	double m_cph = 1.0;
	double m_h0 = 0.0;
	double m_h1 = 0.0;
	double m_t0 = 0.0;
	double m_t1 = 0.0;
	double m_f1 = 0.0;
	double m_f2 = 0.0;
	double m_f3 = 0.0;
	double m_f4 = 0.0;
	double m_sd = 0.2;
	double m_sc = 0.0;
	double m_st = 0.0;
	double m_sp = 0.3;
	double m_sr = 0.15;
	gen::Delay<12000> m_r1;
	gen::Delay<12000> m_r2;
	gen::Delay<12000> m_r3;
	gen::Delay<12000> m_r4;
	gen::Delay<3000> m_a1;
	gen::Delay<3000> m_a2;
};
