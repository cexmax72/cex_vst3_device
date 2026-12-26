// Generato da tools/genexpr2cpp.js a partire da dsp/orbitdrum/fx.genexpr, solo per il confronto in orbitdrum_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class SpaceRef
{
public:
	enum Param { p_tb, p_fbk, p_dly, p_rvb, p_siz, p_duk, numParams };
	static constexpr int numIns = 5, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_tb: m_tb = gen::clamp(v, -1e30, 1e30); break;
			case p_fbk: m_fbk = gen::clamp(v, -1e30, 1e30); break;
			case p_dly: m_dly = gen::clamp(v, -1e30, 1e30); break;
			case p_rvb: m_rvb = gen::clamp(v, -1e30, 1e30); break;
			case p_siz: m_siz = gen::clamp(v, -1e30, 1e30); break;
			case p_duk: m_duk = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_tms = 20000.0;
		m_ll = 0.0;
		m_lr = 0.0;
		m_sg = 0.6;
		m_ek = 0.0;
		m_sd = 0.5;
		m_sv = 0.25;
		m_f1 = 0.0;
		m_f2 = 0.0;
		m_f3 = 0.0;
		m_f4 = 0.0;
		m_f5 = 0.0;
		m_f6 = 0.0;
		m_f7 = 0.0;
		m_f8 = 0.0;
		m_qt = 410000.0;
		m_dl.clear();
		m_dr.clear();
		m_a1.clear();
		m_a2.clear();
		m_a3.clear();
		m_a4.clear();
		m_r1.clear();
		m_r2.clear();
		m_r3.clear();
		m_r4.clear();
		m_r5.clear();
		m_r6.clear();
		m_r7.clear();
		m_r8.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2], v_in4 = in[3], v_in5 = in[4];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_tm = 0.0, v_xl = 0.0, v_xr = 0.0, v_wl = 0.0, v_wr = 0.0, v_ms = 0.0, v_d1 = 0.0, v_p1 = 0.0, v_d2 = 0.0, v_p2 = 0.0;
		double v_d3 = 0.0, v_p3 = 0.0, v_d4 = 0.0, v_p4 = 0.0, v_zz = 0.0, v_rt = 0.0, v_dm = 0.0, v_t1 = 0.0, v_t2 = 0.0, v_t3 = 0.0;
		double v_t4 = 0.0, v_t5 = 0.0, v_t6 = 0.0, v_t7 = 0.0, v_t8 = 0.0, v_g1 = 0.0, v_g2 = 0.0, v_g3 = 0.0, v_g4 = 0.0, v_g5 = 0.0;
		double v_g6 = 0.0, v_g7 = 0.0, v_g8 = 0.0, v_hh = 0.0, v_gk = 0.0;
		m_dl.step();
		m_dr.step();
		m_a1.step();
		m_a2.step();
		m_a3.step();
		m_a4.step();
		m_r1.step();
		m_r2.step();
		m_r3.step();
		m_r4.step();
		m_r5.step();
		m_r6.step();
		m_r7.step();
		m_r8.step();
		v_tm = gen::clamp((gen::div(m_tb, gen::max(0.3, v_in5)) * sr), 32.0, 390000.0);
		m_tms = (m_tms + ((v_tm - m_tms) * 0.0003));
		m_sg = (m_sg + ((m_siz - m_sg) * 0.0005));
		v_xl = 0.0;
		v_xr = 0.0;
		v_wl = 0.0;
		v_wr = 0.0;
		if (gen::max(gen::abs(v_in1), gen::abs(v_in2)) > 0.0000001) {
			m_qt = 0.0;
		}
		if (m_qt < 410000.0) {
			m_qt = (m_qt + 1.0);
			v_xl = m_dl.read<gen::Interp::Linear>(m_tms);
			v_xr = m_dr.read<gen::Interp::Linear>(m_tms);
			m_ll = gen::fixdenorm((m_ll + ((v_xl - m_ll) * 0.45)));
			m_lr = gen::fixdenorm((m_lr + ((v_xr - m_lr) * 0.45)));
			m_dl.write((v_in1 + (m_lr * gen::min(0.95, m_fbk))));
			m_dr.write((v_in2 + (m_ll * gen::min(0.95, m_fbk))));
			v_ms = (sr * 0.001);
			v_d1 = m_a1.read<gen::Interp::Linear>((4.7 * v_ms));
			v_p1 = (v_in1 - (0.6 * v_d1));
			m_a1.write(v_p1);
			v_p1 = (v_d1 + (0.6 * v_p1));
			v_d2 = m_a2.read<gen::Interp::Linear>((11.3 * v_ms));
			v_p2 = (v_p1 - (0.6 * v_d2));
			m_a2.write(v_p2);
			v_p2 = (v_d2 + (0.6 * v_p2));
			v_d3 = m_a3.read<gen::Interp::Linear>((5.3 * v_ms));
			v_p3 = (v_in2 - (0.6 * v_d3));
			m_a3.write(v_p3);
			v_p3 = (v_d3 + (0.6 * v_p3));
			v_d4 = m_a4.read<gen::Interp::Linear>((10.1 * v_ms));
			v_p4 = (v_p3 - (0.6 * v_d4));
			m_a4.write(v_p4);
			v_p4 = (v_d4 + (0.6 * v_p4));
			v_zz = (0.4 + (1.2 * m_sg));
			v_rt = (0.3 + ((5.0 * m_sg) * m_sg));
			v_dm = (0.35 + (0.35 * (1.0 - m_sg)));
			v_t1 = (29.7 * v_zz);
			v_t2 = (37.1 * v_zz);
			v_t3 = (41.1 * v_zz);
			v_t4 = (43.7 * v_zz);
			v_t5 = (53.3 * v_zz);
			v_t6 = (59.9 * v_zz);
			v_t7 = (67.7 * v_zz);
			v_t8 = (73.1 * v_zz);
			m_f1 = gen::fixdenorm((m_f1 + ((m_r1.read<gen::Interp::Linear>((v_t1 * v_ms)) - m_f1) * v_dm)));
			m_f2 = gen::fixdenorm((m_f2 + ((m_r2.read<gen::Interp::Linear>((v_t2 * v_ms)) - m_f2) * v_dm)));
			m_f3 = gen::fixdenorm((m_f3 + ((m_r3.read<gen::Interp::Linear>((v_t3 * v_ms)) - m_f3) * v_dm)));
			m_f4 = gen::fixdenorm((m_f4 + ((m_r4.read<gen::Interp::Linear>((v_t4 * v_ms)) - m_f4) * v_dm)));
			m_f5 = gen::fixdenorm((m_f5 + ((m_r5.read<gen::Interp::Linear>((v_t5 * v_ms)) - m_f5) * v_dm)));
			m_f6 = gen::fixdenorm((m_f6 + ((m_r6.read<gen::Interp::Linear>((v_t6 * v_ms)) - m_f6) * v_dm)));
			m_f7 = gen::fixdenorm((m_f7 + ((m_r7.read<gen::Interp::Linear>((v_t7 * v_ms)) - m_f7) * v_dm)));
			m_f8 = gen::fixdenorm((m_f8 + ((m_r8.read<gen::Interp::Linear>((v_t8 * v_ms)) - m_f8) * v_dm)));
			v_g1 = (m_f1 * gen::pow(10.0, gen::div(((-0.003) * v_t1), v_rt)));
			v_g2 = (m_f2 * gen::pow(10.0, gen::div(((-0.003) * v_t2), v_rt)));
			v_g3 = (m_f3 * gen::pow(10.0, gen::div(((-0.003) * v_t3), v_rt)));
			v_g4 = (m_f4 * gen::pow(10.0, gen::div(((-0.003) * v_t4), v_rt)));
			v_g5 = (m_f5 * gen::pow(10.0, gen::div(((-0.003) * v_t5), v_rt)));
			v_g6 = (m_f6 * gen::pow(10.0, gen::div(((-0.003) * v_t6), v_rt)));
			v_g7 = (m_f7 * gen::pow(10.0, gen::div(((-0.003) * v_t7), v_rt)));
			v_g8 = (m_f8 * gen::pow(10.0, gen::div(((-0.003) * v_t8), v_rt)));
			v_hh = ((((((((v_g1 + v_g2) + v_g3) + v_g4) + v_g5) + v_g6) + v_g7) + v_g8) * 0.25);
			m_r1.write(((v_p2 + v_g1) - v_hh));
			m_r2.write(((v_p4 + v_g2) - v_hh));
			m_r3.write(((v_p2 + v_g3) - v_hh));
			m_r4.write(((v_p4 + v_g4) - v_hh));
			m_r5.write(((v_p2 + v_g5) - v_hh));
			m_r6.write(((v_p4 + v_g6) - v_hh));
			m_r7.write(((v_p2 + v_g7) - v_hh));
			m_r8.write(((v_p4 + v_g8) - v_hh));
			v_wl = ((((m_f1 + m_f3) - m_f5) + m_f7) * 0.5);
			v_wr = ((((m_f2 - m_f4) + m_f6) + m_f8) * 0.5);
			if (gen::max(gen::max(gen::abs(m_ll), gen::abs(m_lr)), gen::max((((gen::abs(m_f1) + gen::abs(m_f2)) + gen::abs(m_f3)) + gen::abs(m_f4)), (((gen::abs(m_f5) + gen::abs(m_f6)) + gen::abs(m_f7)) + gen::abs(m_f8)))) > 0.0000001) {
				m_qt = 0.0;
			}
		}
		m_ek = gen::max(gen::max(gen::abs(v_in3), gen::abs(v_in4)), (m_ek * gen::exp(gen::div((-1.0), (0.12 * sr)))));
		v_gk = gen::div(1.0, (1.0 + ((m_duk * 8.0) * m_ek)));
		m_sd = (m_sd + ((m_dly - m_sd) * 0.002));
		m_sv = (m_sv + ((m_rvb - m_sv) * 0.002));
		v_out1 = (((v_xl * m_sd) + (v_wl * m_sv)) * v_gk);
		v_out2 = (((v_xr * m_sd) + (v_wr * m_sv)) * v_gk);
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_tb = 0.75;
	double m_fbk = 0.4;
	double m_dly = 0.5;
	double m_rvb = 0.25;
	double m_siz = 0.6;
	double m_duk = 0.0;
	double m_tms = 20000.0;
	double m_ll = 0.0;
	double m_lr = 0.0;
	double m_sg = 0.6;
	double m_ek = 0.0;
	double m_sd = 0.5;
	double m_sv = 0.25;
	double m_f1 = 0.0;
	double m_f2 = 0.0;
	double m_f3 = 0.0;
	double m_f4 = 0.0;
	double m_f5 = 0.0;
	double m_f6 = 0.0;
	double m_f7 = 0.0;
	double m_f8 = 0.0;
	double m_qt = 410000.0;
	gen::Delay<400000> m_dl;
	gen::Delay<400000> m_dr;
	gen::Delay<4000> m_a1;
	gen::Delay<4000> m_a2;
	gen::Delay<4000> m_a3;
	gen::Delay<4000> m_a4;
	gen::Delay<24000> m_r1;
	gen::Delay<24000> m_r2;
	gen::Delay<24000> m_r3;
	gen::Delay<24000> m_r4;
	gen::Delay<24000> m_r5;
	gen::Delay<24000> m_r6;
	gen::Delay<24000> m_r7;
	gen::Delay<24000> m_r8;
};
