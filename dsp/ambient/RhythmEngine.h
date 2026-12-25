// Generato da tools/genexpr2cpp.js a partire da rhythm.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class AmbientRhythmEngine
{
public:
	enum Param { p_on, p_tune, p_nm, p_stp, p_k1, p_k2, p_k3, p_k4, p_n1, p_n2, p_n3, p_n4, p_dri, p_dec, p_lev, p_play, p_bre, numParams };
	static constexpr int numIns = 4, numOuts = 6;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_on: m_on = gen::clamp(v, -1e30, 1e30); break;
			case p_tune: m_tune = gen::clamp(v, -1e30, 1e30); break;
			case p_nm: m_nm = gen::clamp(v, -1e30, 1e30); break;
			case p_stp: m_stp = gen::clamp(v, -1e30, 1e30); break;
			case p_k1: m_k1 = gen::clamp(v, -1e30, 1e30); break;
			case p_k2: m_k2 = gen::clamp(v, -1e30, 1e30); break;
			case p_k3: m_k3 = gen::clamp(v, -1e30, 1e30); break;
			case p_k4: m_k4 = gen::clamp(v, -1e30, 1e30); break;
			case p_n1: m_n1 = gen::clamp(v, -1e30, 1e30); break;
			case p_n2: m_n2 = gen::clamp(v, -1e30, 1e30); break;
			case p_n3: m_n3 = gen::clamp(v, -1e30, 1e30); break;
			case p_n4: m_n4 = gen::clamp(v, -1e30, 1e30); break;
			case p_dri: m_dri = gen::clamp(v, -1e30, 1e30); break;
			case p_dec: m_dec = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			case p_bre: m_bre = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ons = 0.0;
		m_ini = 0.0;
		m_gn = 0.0;
		m_br = 0.0;
		m_xl = 0.0;
		m_xh = 0.0;
		m_ab = 0.0;
		m_al = 0.0;
		m_vo.clear();
		m_lst.clear();
		m_off.clear();
		m_cur.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2], v_in4 = in[3];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0;
		double v_nev = 0.0, v_nall = 0.0, v_np = 0.0, v_nw = 0.0, v_run = 0.0, v_j = 0.0, v_h1 = 0.0, v_h2 = 0.0, v_h3 = 0.0, v_h4 = 0.0;
		double v_s = 0.0, v_v = 0.0, v_beats = 0.0, v_o1 = 0.0, v_o2 = 0.0, v_k = 0.0, v_n = 0.0, v_fo = 0.0, v_p = 0.0, v_ix = 0.0;
		double v_old = 0.0, v_i = 0.0, v_dx = 0.0, v_ik = 0.0, v_hv = 0.0, v_tn = 0.0, v_ld = 0.0, v_nz = 0.0, v_ph = 0.0, v_pe = 0.0;
		double v_en = 0.0, v_sm = 0.0, v_y = 0.0, v_p2 = 0.0, v_e2 = 0.0, v_kt = 0.0, v_wa = 0.0, v_gg = 0.0;
		v_nev = v_in2;
		v_nall = 0.0;
		v_np = v_in3;
		v_nw = v_in4;
		m_ons = (m_ons + ((m_on - m_ons) * 0.0005));
		v_run = ((m_ons > 0.0005) ? 1.0 : 0.0);
		if (m_ini < 0.5) {
			m_ini = 1.0;
			for (v_j = 0.0; (v_j < 4.0); v_j = (v_j + 1.0)) {
				m_lst.poke((-1.0), v_j, 0.0);
				m_cur.poke((-1.0), v_j, 0.0);
			}
		}
		v_h1 = 0.0;
		v_h2 = 0.0;
		v_h3 = 0.0;
		v_h4 = 0.0;
		if (((v_nev > 0.5) && (v_nw > 0.5)) && (m_nm > 0.5)) {
			v_s = ((v_np == 36.0) ? 0.0 : ((v_np == 38.0) ? 1.0 : ((v_np == 42.0) ? 2.0 : ((v_np == 46.0) ? 3.0 : (v_np - (4.0 * gen::floor((v_np / 4.0))))))));
			v_v = (v_nw / 127.0);
			if (v_s < 0.5) {
				v_h1 = v_v;
			} else if (v_s < 1.5) {
				v_h2 = v_v;
			} else if (v_s < 2.5) {
				v_h3 = v_v;
			} else {
				v_h4 = v_v;
			}
		}
		v_beats = v_in1;
		m_br = (m_br + ((m_bre - m_br) * 0.00005));
		v_o1 = 0.0;
		v_o2 = 0.0;
		if (v_run != 0.0) {
			for (v_j = 0.0; (v_j < 4.0); v_j = (v_j + 1.0)) {
				v_k = ((v_j < 1.0) ? m_k1 : ((v_j < 2.0) ? m_k2 : ((v_j < 3.0) ? m_k3 : m_k4)));
				v_n = gen::max(1.0, ((v_j < 1.0) ? m_n1 : ((v_j < 2.0) ? m_n2 : ((v_j < 3.0) ? m_n3 : m_n4))));
				if (m_play > 0.5) {
					v_fo = m_off.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0);
					if (m_dri > 0.001) {
						v_fo = (v_fo + (gen::div(((m_dri * m_dri) * ((v_j < 1.0) ? 0.05 : ((v_j < 2.0) ? (-0.13) : ((v_j < 3.0) ? 0.21 : (-0.09))))), sr) * 4.0));
					} else {
						v_fo = (v_fo + gen::div(gen::clamp((gen::floor((v_fo + 0.5)) - v_fo), (-1.0), 1.0), sr));
					}
					m_off.poke(v_fo, v_j, 0.0);
					v_p = ((v_beats * m_stp) + v_fo);
					v_ix = gen::floor((v_p + 0.0000001));
					v_old = m_lst.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0);
					v_i = (v_ix - (v_n * gen::floor(gen::div(v_ix, v_n))));
					if (v_ix != v_old) {
						m_lst.poke(v_ix, v_j, 0.0);
						m_cur.poke(v_i, v_j, 0.0);
						v_dx = (v_ix - v_old);
						v_ik = (v_i * v_k);
						if (((m_nm < 0.5) && ((v_ik - (v_n * gen::floor(gen::div(v_ik, v_n)))) < v_k)) && ((v_dx > 0.0) || (v_dx < (-2.0)))) {
							v_v = (((v_i < 0.5) ? 0.95 : (0.62 + (0.18 * rng.noise()))) * (1.0 - m_bre));
							if (v_v > 0.05) {
								if (v_j < 1.0) {
									v_h1 = v_v;
								} else if (v_j < 2.0) {
									v_h2 = v_v;
								} else if (v_j < 3.0) {
									v_h3 = v_v;
								} else {
									v_h4 = v_v;
								}
							}
						}
					}
				} else {
					m_cur.poke((-1.0), v_j, 0.0);
					m_lst.poke((-1000000.0), v_j, 0.0);
				}
			}
			for (v_j = 0.0; (v_j < 4.0); v_j = (v_j + 1.0)) {
				v_hv = ((v_j < 1.0) ? v_h1 : ((v_j < 2.0) ? v_h2 : ((v_j < 3.0) ? v_h3 : v_h4)));
				if (v_hv > 0.0) {
					m_vo.poke(1.0, v_j, 1.0);
					m_vo.poke((v_hv * v_hv), v_j, 2.0);
					m_vo.poke(1.0, v_j, 3.0);
					m_vo.poke(1.0, v_j, 5.0);
					if (v_j < 2.0) {
						m_vo.poke(0.0, v_j, 0.0);
						m_vo.poke(0.0, v_j, 4.0);
					}
				}
			}
			v_tn = gen::pow(2.0, (m_tune / 12.0));
			v_ld = gen::pow(6.0, ((2.0 * m_dec) - 0.8));
			v_nz = rng.noise();
			v_ph = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 0.0);
			v_pe = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 3.0);
			v_ph = (v_ph + gen::min(0.4, gen::div(((52.0 * v_tn) * (1.0 + ((1.6 * v_pe) * v_pe))), sr)));
			m_vo.poke((v_ph - gen::floor(v_ph)), 0.0, 0.0);
			m_vo.poke((v_pe * gen::exp(gen::div((-1.0), (0.045 * sr)))), 0.0, 3.0);
			v_en = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 1.0);
			m_vo.poke((v_en * gen::exp(gen::div((-1.0), ((0.3 * v_ld) * sr)))), 0.0, 1.0);
			v_sm = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 6.0);
			v_sm = (v_sm + (((v_en * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 2.0)) - v_sm) * 0.02));
			m_vo.poke(gen::fixdenorm(v_sm), 0.0, 6.0);
			v_y = ((gen::sin((6.283185307179586 * v_ph)) * v_sm) * 0.95);
			v_o1 = (v_o1 + v_y);
			v_o2 = (v_o2 + v_y);
			v_ph = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 0.0);
			v_ph = (v_ph + gen::min(0.4, gen::div((196.0 * v_tn), sr)));
			m_vo.poke((v_ph - gen::floor(v_ph)), 1.0, 0.0);
			v_p2 = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 4.0);
			v_p2 = (v_p2 + gen::min(0.4, gen::div(((196.0 * 3.93) * v_tn), sr)));
			m_vo.poke((v_p2 - gen::floor(v_p2)), 1.0, 4.0);
			v_en = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 1.0);
			m_vo.poke((v_en * gen::exp(gen::div((-1.0), ((0.14 * v_ld) * sr)))), 1.0, 1.0);
			v_e2 = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 5.0);
			m_vo.poke((v_e2 * gen::exp(gen::div((-1.0), ((0.03 * v_ld) * sr)))), 1.0, 5.0);
			v_sm = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 6.0);
			v_sm = (v_sm + (((v_en * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 2.0)) - v_sm) * 0.05));
			m_vo.poke(gen::fixdenorm(v_sm), 1.0, 6.0);
			v_y = (v_sm * ((0.55 * gen::sin((6.283185307179586 * v_ph))) + ((0.25 * v_e2) * gen::sin((6.283185307179586 * v_p2)))));
			v_o1 = (v_o1 + (v_y * 0.9));
			v_o2 = (v_o2 + (v_y * 0.55));
			v_en = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(2.0, 1.0);
			m_vo.poke((v_en * gen::exp(gen::div((-1.0), ((0.018 * v_ld) * sr)))), 2.0, 1.0);
			v_kt = (1.0 - gen::exp(((-6.283185307179586) * gen::min(0.3, gen::div((4200.0 * v_tn), sr)))));
			m_xl = gen::fixdenorm((m_xl + ((v_nz - m_xl) * v_kt)));
			m_xh = gen::fixdenorm((m_xh + (((m_xl - m_xh) * v_kt) * 0.6)));
			v_y = ((((m_xl - m_xh) * v_en) * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(2.0, 2.0)) * 0.9);
			v_o1 = (v_o1 + (v_y * 0.5));
			v_o2 = (v_o2 + (v_y * 0.9));
			v_en = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 1.0);
			m_vo.poke((v_en * gen::exp(gen::div((-1.0), ((0.35 * v_ld) * sr)))), 3.0, 1.0);
			v_sm = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 6.0);
			v_sm = (v_sm + (((v_en * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 2.0)) - v_sm) * gen::min(1.0, gen::div(1.0, ((0.06 * v_ld) * sr)))));
			m_vo.poke(gen::fixdenorm(v_sm), 3.0, 6.0);
			v_wa = (2.0 * gen::sin((3.141592653589793 * gen::min(0.15, gen::div(((1500.0 * v_tn) * (0.7 + (0.6 * v_sm))), sr)))));
			m_al = gen::fixdenorm((m_al + (v_wa * m_ab)));
			m_ab = gen::fixdenorm((m_ab + (v_wa * ((v_nz - m_al) - (0.35 * m_ab)))));
			v_y = ((m_ab * v_sm) * 0.5);
			v_o1 = (v_o1 + (v_y * 0.85));
			v_o2 = (v_o2 + (v_y * 0.6));
			m_gn = (m_gn + ((gen::dbtoa(m_lev) - m_gn) * 0.001));
			v_gg = ((m_gn * m_ons) * (1.0 - (0.6 * m_br)));
			v_o1 = (v_o1 * v_gg);
			v_o2 = (v_o2 * v_gg);
		}
		v_out1 = v_o1;
		v_out2 = v_o2;
		v_out3 = m_cur.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 0.0);
		v_out4 = m_cur.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 0.0);
		v_out5 = m_cur.peek<gen::Interp::None, gen::Bound::Ignore>(2.0, 0.0);
		v_out6 = m_cur.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 0.0);
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_on = 1.0;
	double m_tune = 0.0;
	double m_nm = 0.0;
	double m_stp = 2.0;
	double m_k1 = 5.0;
	double m_k2 = 7.0;
	double m_k3 = 9.0;
	double m_k4 = 3.0;
	double m_n1 = 16.0;
	double m_n2 = 12.0;
	double m_n3 = 14.0;
	double m_n4 = 10.0;
	double m_dri = 0.25;
	double m_dec = 0.4;
	double m_lev = (-10.0);
	double m_play = 0.0;
	double m_bre = 0.0;
	double m_ons = 0.0;
	double m_ini = 0.0;
	double m_gn = 0.0;
	double m_br = 0.0;
	double m_xl = 0.0;
	double m_xh = 0.0;
	double m_ab = 0.0;
	double m_al = 0.0;
	gen::Data<4, 8> m_vo;
	gen::Data<4, 1> m_lst;
	gen::Data<4, 1> m_off;
	gen::Data<4, 1> m_cur;
};
