// Generato da tools/genexpr2cpp.js a partire da grains.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class AmbientGrainsEngine
{
public:
	enum Param { p_on, p_tune, p_wav, p_siz, p_den, p_spr, p_gli, p_att, p_rel, p_det, p_ton, p_lev, p_frz, p_nv, p_bend, p_szn, numParams };
	static constexpr int numIns = 3, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_on: m_on = gen::clamp(v, -1e30, 1e30); break;
			case p_tune: m_tune = gen::clamp(v, -1e30, 1e30); break;
			case p_wav: m_wav = gen::clamp(v, -1e30, 1e30); break;
			case p_siz: m_siz = gen::clamp(v, -1e30, 1e30); break;
			case p_den: m_den = gen::clamp(v, -1e30, 1e30); break;
			case p_spr: m_spr = gen::clamp(v, -1e30, 1e30); break;
			case p_gli: m_gli = gen::clamp(v, -1e30, 1e30); break;
			case p_att: m_att = gen::clamp(v, -1e30, 1e30); break;
			case p_rel: m_rel = gen::clamp(v, -1e30, 1e30); break;
			case p_det: m_det = gen::clamp(v, -1e30, 1e30); break;
			case p_ton: m_ton = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_frz: m_frz = gen::clamp(v, -1e30, 1e30); break;
			case p_nv: m_nv = gen::clamp(v, -1e30, 1e30); break;
			case p_bend: m_bend = gen::clamp(v, -1e30, 1e30); break;
			case p_szn: m_szn = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_tab(const gen::Buffer& b) noexcept { m_tab = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ons = 0.0;
		m_cn = 0.0;
		m_gc = 0.0;
		m_acc = 0.0;
		m_rr = 0.0;
		m_ser = 0.0;
		m_lastp = 60.0;
		m_first = 1.0;
		m_gf = 0.0;
		m_wvs = 0.35;
		m_gn = 0.0;
		m_nrm = 0.4;
		m_a1 = 0.0;
		m_a2 = 0.0;
		m_b1 = 0.0;
		m_b2 = 0.0;
		m_w = 0.2;
		m_vo.clear();
		m_gr.clear();
		m_mv.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_nev = 0.0, v_nall = 0.0, v_np = 0.0, v_nw = 0.0, v_run = 0.0, v_born = 0.0, v_j = 0.0, v_best = 0.0, v_bs = 0.0, v_sc = 0.0;
		double v_o1 = 0.0, v_o2 = 0.0, v_env = 0.0, v_pc = 0.0, v_fq = 0.0, v_pick = 0.0, v_k = 0.0, v_slot = 0.0, v_isn = 0.0, v_sz = 0.0;
		double v_dt = 0.0, v_pn = 0.0, v_g = 0.0, v_ds = 0.0, v_lf = 0.0, v_pk = 0.0, v_x = 0.0, v_am = 0.0, v_ph = 0.0, v_wo = 0.0;
		double v_fr = 0.0, v_f0 = 0.0, v_ba = 0.0, v_y0 = 0.0, v_c1 = 0.0, v_c2 = 0.0, v_c3 = 0.0, v_u3 = 0.0, v_u1 = 0.0, v_u2 = 0.0;
		v_nev = v_in1;
		v_nall = 0.0;
		v_np = v_in2;
		v_nw = v_in3;
		m_ons = (m_ons + ((m_on - m_ons) * 0.0005));
		v_run = ((m_ons > 0.0005) ? 1.0 : 0.0);
		v_born = (-1.0);
		if (v_nev > 0.5) {
			if (v_nall > 0.5) {
				for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
					m_vo.poke(0.0, v_j, 2.0);
				}
			}
			if (v_nw > 0.5) {
				v_best = 0.0;
				v_bs = 1000000000.0;
				for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
					if (v_j < m_nv) {
						v_sc = ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 2.0) > 0.5) ? (10.0 + m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 6.0)) : m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 3.0));
						if ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 5.0) == v_np) && (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 3.0) > 0.0001)) {
							v_sc = (-1.0);
						}
						if (v_sc < v_bs) {
							v_bs = v_sc;
							v_best = v_j;
						}
					}
				}
				m_ser = (m_ser + 1.0);
				if ((v_bs >= 0.0) || (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_best, 2.0) > 0.5)) {
					m_vo.poke(m_ser, v_best, 7.0);
				}
				if (v_bs >= 0.0) {
					m_vo.poke((((m_gli > 0.001) && (m_first < 0.5)) ? m_lastp : v_np), v_best, 0.0);
					m_vo.poke(((v_bs < 10.0) ? 0.0 : (0.3 * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_best, 3.0))), v_best, 3.0);
				}
				m_vo.poke(v_np, v_best, 1.0);
				m_vo.poke(1.0, v_best, 2.0);
				m_vo.poke(((v_nw / 127.0) * (0.4 + ((0.6 * v_nw) / 127.0))), v_best, 4.0);
				m_vo.poke(v_np, v_best, 5.0);
				m_vo.poke(m_ser, v_best, 6.0);
				m_lastp = v_np;
				m_first = 0.0;
				v_born = v_best;
			} else if (v_np > 0.5) {
				for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
					if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 5.0) == v_np) {
						m_vo.poke(0.0, v_j, 2.0);
					}
				}
			}
		}
		v_o1 = 0.0;
		v_o2 = 0.0;
		if (v_run != 0.0) {
			m_cn = (m_cn + 1.0);
			if (m_cn > 7.0) {
				m_cn = 0.0;
			}
			v_env = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 3.0);
			if ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 2.0) > 0.5) && (m_cn < m_nv)) {
				v_env = gen::min(1.0, (v_env + gen::div(8.0, (gen::max(0.002, m_att) * sr))));
			} else if (m_frz < 0.5) {
				v_env = (v_env * gen::exp(gen::div((-55.2), (gen::max(0.02, m_rel) * sr))));
			}
			m_vo.poke(v_env, m_cn, 3.0);
			v_pc = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 0.0);
			v_pc = (v_pc + ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 1.0) - v_pc) * (1.0 - gen::exp(gen::div((-8.0), (gen::max(0.0005, (0.35 * m_gli)) * sr))))));
			m_vo.poke(v_pc, m_cn, 0.0);
			v_fq = gen::min((440.0 * gen::pow(2.0, (((((v_pc - 69.0) + m_tune) + m_bend) + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 0.0)) / 12.0))), (0.45 * sr));
			m_vo.poke(gen::div(v_fq, sr), m_cn, 8.0);
			m_vo.poke(gen::clamp(gen::ceil(gen::log2(gen::div((256.0 * v_fq), (0.42 * sr)))), 0.0, 8.0), m_cn, 9.0);
			m_acc = (m_acc + gen::div((m_den * (1.0 + (0.5 * rng.noise()))), sr));
			v_pick = (-1.0);
			if (m_frz < 0.5) {
				if (v_born >= 0.0) {
					v_pick = v_born;
					m_acc = 0.0;
				} else if (m_acc >= 1.0) {
					m_acc = (m_acc - 1.0);
					for (v_j = 1.0; (v_j < 9.0); v_j = (v_j + 1.0)) {
						v_k = (m_rr + v_j);
						v_k = (v_k - (8.0 * gen::floor((v_k / 8.0))));
						if ((v_pick < 0.0) && (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 3.0) > 0.001)) {
							v_pick = v_k;
						}
					}
				}
			} else {
				m_acc = 0.0;
			}
			if (v_pick >= 0.0) {
				m_rr = v_pick;
				v_slot = (-1.0);
				for (v_j = 0.0; (v_j < 64.0); v_j = (v_j + 1.0)) {
					v_k = (m_gf + v_j);
					v_k = ((v_k >= 64.0) ? (v_k - 64.0) : v_k);
					if ((v_slot < 0.0) && (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 1.0) <= 0.0)) {
						v_slot = v_k;
					}
				}
				if (v_slot >= 0.0) {
					m_gf = (((v_slot + 1.0) > 63.0) ? 0.0 : (v_slot + 1.0));
					v_isn = ((v_born >= 0.0) ? 1.0 : 0.0);
					v_sz = gen::max(0.02, (m_siz * gen::pow(2.0, (((0.6 * m_spr) * rng.noise()) + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_pick, 2.0)))));
					m_gr.poke(0.0, v_slot, 0.0);
					m_gr.poke(gen::div(1.0, (v_sz * sr)), v_slot, 1.0);
					m_gr.poke(gen::abs(rng.noise()), v_slot, 2.0);
					v_dt = gen::pow(2.0, ((m_det * rng.noise()) / 1200.0));
					m_gr.poke(v_dt, v_slot, 12.0);
					m_gr.poke((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_pick, 8.0) * v_dt), v_slot, 3.0);
					m_gr.poke(m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_pick, 9.0), v_slot, 4.0);
					m_gr.poke((((v_isn != 0.0) ? 1.0 : m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_pick, 3.0)) * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_pick, 4.0)), v_slot, 5.0);
					m_gr.poke(v_pick, v_slot, 6.0);
					m_gr.poke(m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_pick, 7.0), v_slot, 7.0);
					m_gr.poke(((0.5 * m_spr) * rng.noise()), v_slot, 8.0);
					v_pn = gen::clamp(((0.25 + (0.75 * m_spr)) * rng.noise()), (-1.0), 1.0);
					m_gr.poke(gen::sqrt((0.5 * (1.0 - v_pn))), v_slot, 9.0);
					m_gr.poke(gen::sqrt((0.5 * (1.0 + v_pn))), v_slot, 10.0);
					m_gr.poke(((v_isn != 0.0) ? gen::clamp(gen::div(m_att, v_sz), 0.004, 0.5) : 0.5), v_slot, 11.0);
					m_gr.poke(v_isn, v_slot, 13.0);
					m_gr.poke(m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_pick, 1.0), v_slot, 14.0);
					m_gr.poke(m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_pick, 1.0), v_slot, 15.0);
				}
			}
			m_gc = (m_gc + 1.0);
			if (m_gc > 63.0) {
				m_gc = 0.0;
			}
			if (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 1.0) > 0.0) {
				v_k = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 6.0);
				if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 7.0) == m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 7.0)) {
					m_gr.poke((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 8.0) * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 12.0)), m_gc, 3.0);
					m_gr.poke(m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 9.0), m_gc, 4.0);
					m_gr.poke(m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 1.0), m_gc, 15.0);
					if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 2.0) < 0.5) {
						m_gr.poke(0.0, m_gc, 13.0);
					}
					if ((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 13.0) < 0.5) && (m_frz < 0.5)) {
						m_gr.poke(gen::min((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 5.0) + 0.05), (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 3.0) * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 4.0))), m_gc, 5.0);
					}
				}
			}
			m_wvs = (m_wvs + ((gen::clamp(m_wav, 0.0, 1.0) - m_wvs) * 0.0005));
			for (v_g = 0.0; (v_g < 64.0); v_g = (v_g + 1.0)) {
				v_ds = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 1.0);
				if (v_ds > 0.0) {
					v_lf = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 0.0);
					v_pk = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 11.0);
					v_x = ((v_lf < v_pk) ? gen::div(v_lf, v_pk) : gen::div((1.0 - v_lf), (1.0 - v_pk)));
					v_am = (((v_x * v_x) * (3.0 - (2.0 * v_x))) * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 5.0));
					v_ph = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 2.0);
					v_wo = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 14.0);
					v_wo = (v_wo + ((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 15.0) - v_wo) * 0.004));
					m_gr.poke(v_wo, v_g, 14.0);
					v_fr = (7.0 * gen::clamp(((m_wvs + v_wo) + m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 8.0)), 0.0, 1.0));
					v_f0 = gen::min(6.0, gen::floor(v_fr));
					v_ba = ((((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 4.0) * 8.0) + v_f0) * 1025.0) + (v_ph * 1024.0));
					v_y0 = m_tab.peek<gen::Interp::Linear, gen::Bound::Ignore>(v_ba, 0.0);
					v_y0 = (v_y0 + ((m_tab.peek<gen::Interp::Linear, gen::Bound::Ignore>((v_ba + 1025.0), 0.0) - v_y0) * (v_fr - v_f0)));
					v_o1 = (v_o1 + ((v_y0 * v_am) * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 9.0)));
					v_o2 = (v_o2 + ((v_y0 * v_am) * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 10.0)));
					v_ph = (v_ph + m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 3.0));
					m_gr.poke((v_ph - gen::floor(v_ph)), v_g, 2.0);
					if ((m_frz < 0.5) || (v_lf < v_pk)) {
						v_lf = (v_lf + v_ds);
						m_gr.poke(v_lf, v_g, 0.0);
						if (v_lf >= 1.0) {
							m_gr.poke(0.0, v_g, 1.0);
						}
					}
				}
			}
			m_nrm = (m_nrm + ((gen::div(0.9, gen::sqrt(gen::max(1.0, (0.4 * gen::min(64.0, (m_den * m_szn)))))) - m_nrm) * 0.0005));
			m_gn = (m_gn + ((gen::dbtoa(m_lev) - m_gn) * 0.001));
			v_o1 = (v_o1 * m_nrm);
			v_o2 = (v_o2 * m_nrm);
			m_w = (m_w + ((gen::tan(gen::div((3.141592653589793 * gen::clamp(m_ton, 60.0, (0.45 * sr))), sr)) - m_w) * 0.002));
			v_c1 = gen::div(1.0, (1.0 + (m_w * (m_w + 1.3))));
			v_c2 = (m_w * v_c1);
			v_c3 = (m_w * v_c2);
			v_u3 = (v_o1 - m_a2);
			v_u1 = ((v_c1 * m_a1) + (v_c2 * v_u3));
			v_u2 = ((m_a2 + (v_c2 * m_a1)) + (v_c3 * v_u3));
			m_a1 = gen::fixdenorm(((2.0 * v_u1) - m_a1));
			m_a2 = gen::fixdenorm(((2.0 * v_u2) - m_a2));
			v_o1 = ((v_u2 * m_gn) * m_ons);
			v_u3 = (v_o2 - m_b2);
			v_u1 = ((v_c1 * m_b1) + (v_c2 * v_u3));
			v_u2 = ((m_b2 + (v_c2 * m_b1)) + (v_c3 * v_u3));
			m_b1 = gen::fixdenorm(((2.0 * v_u1) - m_b1));
			m_b2 = gen::fixdenorm(((2.0 * v_u2) - m_b2));
			v_o2 = ((v_u2 * m_gn) * m_ons);
		}
		v_out1 = v_o1;
		v_out2 = v_o2;
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_on = 1.0;
	double m_tune = 0.0;
	double m_wav = 0.35;
	double m_siz = 1.8;
	double m_den = 12.0;
	double m_spr = 0.3;
	double m_gli = 0.4;
	double m_att = 1.2;
	double m_rel = 4.0;
	double m_det = 7.0;
	double m_ton = 2400.0;
	double m_lev = (-6.0);
	double m_frz = 0.0;
	double m_nv = 8.0;
	double m_bend = 0.0;
	double m_szn = 1.8;
	double m_ons = 0.0;
	double m_cn = 0.0;
	double m_gc = 0.0;
	double m_acc = 0.0;
	double m_rr = 0.0;
	double m_ser = 0.0;
	double m_lastp = 60.0;
	double m_first = 1.0;
	double m_gf = 0.0;
	double m_wvs = 0.35;
	double m_gn = 0.0;
	double m_nrm = 0.4;
	double m_a1 = 0.0;
	double m_a2 = 0.0;
	double m_b1 = 0.0;
	double m_b2 = 0.0;
	double m_w = 0.2;
	gen::Data<8, 10> m_vo;
	gen::Data<64, 16> m_gr;
	gen::Data<8, 3> m_mv;
	gen::Buffer m_tab;
};
