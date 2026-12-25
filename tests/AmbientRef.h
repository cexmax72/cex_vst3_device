// Generato da tools/genexpr2cpp.js a partire dai gen~ di cex_instr_Ambient, solo per il confronto in ambient_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class AmbientRefGrains
{
public:
	enum Param { p_on, p_evo, p_cev, p_tune, p_wav, p_siz, p_den, p_spr, p_gli, p_att, p_rel, p_det, p_ton, p_lev, p_frz, p_nv, p_bend, numParams };
	static constexpr int numIns = 3, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_on: m_on = gen::clamp(v, -1e30, 1e30); break;
			case p_evo: m_evo = gen::clamp(v, -1e30, 1e30); break;
			case p_cev: m_cev = gen::clamp(v, -1e30, 1e30); break;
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
			default: break;
		}
	}
	void bind_tab(const gen::Buffer& b) noexcept { m_tab = b; }
	void bind_vw(const gen::Buffer& b) noexcept { m_vw = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_eva = 0.13;
		m_evb = 0.57;
		m_evc = 0.31;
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
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_nev = 0.0, v_nall = 0.0, v_np = 0.0, v_nw = 0.0, v_ev1 = 0.0, v_ev2 = 0.0, v_run = 0.0, v_born = 0.0, v_j = 0.0, v_best = 0.0;
		double v_bs = 0.0, v_sc = 0.0, v_o1 = 0.0, v_o2 = 0.0, v_env = 0.0, v_pc = 0.0, v_fq = 0.0, v_pick = 0.0, v_k = 0.0, v_slot = 0.0;
		double v_isn = 0.0, v_sz = 0.0, v_dt = 0.0, v_pn = 0.0, v_lf = 0.0, v_pk = 0.0, v_x = 0.0, v_g = 0.0, v_ds = 0.0, v_am = 0.0;
		double v_ph = 0.0, v_fr = 0.0, v_f0 = 0.0, v_ba = 0.0, v_y0 = 0.0, v_c1 = 0.0, v_c2 = 0.0, v_c3 = 0.0, v_u3 = 0.0, v_u1 = 0.0;
		double v_u2 = 0.0;
		v_nev = v_in1;
		v_nall = 0.0;
		v_np = v_in2;
		v_nw = v_in3;
		m_eva = gen::wrap((m_eva + gen::div(0.029, sr)), 0.0, 1.0);
		m_evb = gen::wrap((m_evb + gen::div(0.047, sr)), 0.0, 1.0);
		m_evc = gen::wrap((m_evc + gen::div(0.0113, sr)), 0.0, 1.0);
		v_ev1 = (m_evo * gen::clamp((((0.6 * gen::sin((6.283185307179586 * m_eva))) + (0.4 * gen::sin((6.283185307179586 * (m_evb + m_evc))))) + (0.6 * m_cev)), (-1.0), 1.0));
		v_ev2 = (m_evo * gen::clamp((((0.6 * gen::cos((6.283185307179586 * m_evb))) + (0.4 * gen::sin((6.283185307179586 * (m_evc - m_eva))))) - (0.4 * m_cev)), (-1.0), 1.0));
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
			v_fq = gen::min((440.0 * gen::pow(2.0, ((((v_pc - 69.0) + m_tune) + m_bend) / 12.0))), (0.45 * sr));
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
					v_sz = gen::max(0.02, (m_siz * gen::pow(2.0, ((0.6 * m_spr) * rng.noise()))));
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
					if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 2.0) < 0.5) {
						m_gr.poke(0.0, m_gc, 13.0);
					}
					if ((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 13.0) < 0.5) && (m_frz < 0.5)) {
						m_gr.poke(gen::min((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 5.0) + 0.05), (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 3.0) * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 4.0))), m_gc, 5.0);
					}
				}
				v_lf = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 0.0);
				v_pk = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 11.0);
				v_x = ((v_lf < v_pk) ? gen::div(v_lf, v_pk) : gen::div((1.0 - v_lf), (1.0 - v_pk)));
				m_vw.poke((((v_x * v_x) * (3.0 - (2.0 * v_x))) * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 5.0)), (m_gc * 4.0), 0.0);
				m_vw.poke(gen::clamp((m_wvs + m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 8.0)), 0.0, 1.0), ((m_gc * 4.0) + 1.0), 0.0);
				m_vw.poke((69.0 + (12.0 * gen::log2(((gen::max(0.00001, m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 3.0)) * sr) / 440.0)))), ((m_gc * 4.0) + 2.0), 0.0);
				m_vw.poke((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 10.0) - m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(m_gc, 9.0)), ((m_gc * 4.0) + 3.0), 0.0);
			} else {
				m_vw.poke(0.0, (m_gc * 4.0), 0.0);
			}
			m_wvs = (m_wvs + ((gen::clamp((m_wav + (0.35 * v_ev1)), 0.0, 1.0) - m_wvs) * 0.0005));
			for (v_g = 0.0; (v_g < 64.0); v_g = (v_g + 1.0)) {
				v_ds = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 1.0);
				if (v_ds > 0.0) {
					v_lf = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 0.0);
					v_pk = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 11.0);
					v_x = ((v_lf < v_pk) ? gen::div(v_lf, v_pk) : gen::div((1.0 - v_lf), (1.0 - v_pk)));
					v_am = (((v_x * v_x) * (3.0 - (2.0 * v_x))) * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 5.0));
					v_ph = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 2.0);
					v_fr = (7.0 * gen::clamp((m_wvs + m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_g, 8.0)), 0.0, 1.0));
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
			m_nrm = (m_nrm + ((gen::div(0.9, gen::sqrt(gen::max(1.0, (0.4 * gen::min(64.0, (m_den * m_siz)))))) - m_nrm) * 0.0005));
			m_gn = (m_gn + ((gen::dbtoa(m_lev) - m_gn) * 0.001));
			v_o1 = (v_o1 * m_nrm);
			v_o2 = (v_o2 * m_nrm);
			m_w = (m_w + ((gen::tan(gen::div((3.141592653589793 * gen::clamp((m_ton * gen::pow(2.0, (1.2 * v_ev2))), 60.0, (0.45 * sr))), sr)) - m_w) * 0.002));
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
	double m_evo = 0.25;
	double m_cev = 0.0;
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
	double m_eva = 0.13;
	double m_evb = 0.57;
	double m_evc = 0.31;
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
	gen::Data<64, 14> m_gr;
	gen::Buffer m_tab;
	gen::Buffer m_vw;
};

class AmbientRefStrings
{
public:
	enum Param { p_on, p_evo, p_cev, p_tune, p_mdl, p_dec, p_bri, p_pos, p_sof, p_bam, p_bsz, p_spd, p_lev, p_nv, p_bend, numParams };
	static constexpr int numIns = 3, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_on: m_on = gen::clamp(v, -1e30, 1e30); break;
			case p_evo: m_evo = gen::clamp(v, -1e30, 1e30); break;
			case p_cev: m_cev = gen::clamp(v, -1e30, 1e30); break;
			case p_tune: m_tune = gen::clamp(v, -1e30, 1e30); break;
			case p_mdl: m_mdl = gen::clamp(v, -1e30, 1e30); break;
			case p_dec: m_dec = gen::clamp(v, -1e30, 1e30); break;
			case p_bri: m_bri = gen::clamp(v, -1e30, 1e30); break;
			case p_pos: m_pos = gen::clamp(v, -1e30, 1e30); break;
			case p_sof: m_sof = gen::clamp(v, -1e30, 1e30); break;
			case p_bam: m_bam = gen::clamp(v, -1e30, 1e30); break;
			case p_bsz: m_bsz = gen::clamp(v, -1e30, 1e30); break;
			case p_spd: m_spd = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_nv: m_nv = gen::clamp(v, -1e30, 1e30); break;
			case p_bend: m_bend = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_eva = 0.13;
		m_evb = 0.57;
		m_evc = 0.31;
		m_ons = 0.0;
		m_cn = 0.0;
		m_wp = 0.0;
		m_ser = 0.0;
		m_xs = 0.0;
		m_gn = 0.0;
		m_mi = 0.0;
		m_r1 = 0.0;
		m_r2 = 0.0;
		m_r3 = 0.0;
		m_s1 = 0.0;
		m_s2 = 0.0;
		m_s3 = 0.0;
		m_g1 = 0.01;
		m_g2 = 0.02;
		m_g3 = 0.03;
		m_bas = 0.5;
		m_hl = 0.0;
		m_hr = 0.0;
		m_hxl = 0.0;
		m_hxr = 0.0;
		m_dl.clear();
		m_vo.clear();
		m_md.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_nev = 0.0, v_nall = 0.0, v_np = 0.0, v_nw = 0.0, v_ev1 = 0.0, v_ev2 = 0.0, v_run = 0.0, v_born = 0.0, v_j = 0.0, v_best = 0.0;
		double v_bs = 0.0, v_sc = 0.0, v_fl = 0.0, v_ll = 0.0, v_v = 0.0, v_sf = 0.0, v_fa = 0.0, v_pn = 0.0, v_o1 = 0.0, v_o2 = 0.0;
		double v_br = 0.0, v_ds = 0.0, v_wf = 0.0, v_lb = 0.0, v_kv = 0.0, v_ma = 0.0, v_mb = 0.0, v_m = 0.0, v_rt = 0.0, v_fm = 0.0;
		double v_om = 0.0, v_dm = 0.0, v_ra = 0.0, v_nx = 0.0, v_nl = 0.0, v_ex = 0.0, v_hw = 0.0, v_n1 = 0.0, v_nq = 0.0, v_y = 0.0;
		double v_rp = 0.0, v_i1 = 0.0, v_f = 0.0, v_i0 = 0.0, v_i2 = 0.0, v_i3 = 0.0, v_bo = 0.0, v_x0 = 0.0, v_x1 = 0.0, v_x2 = 0.0;
		double v_x3 = 0.0, v_rd = 0.0, v_z = 0.0, v_fd = 0.0, v_kl = 0.0, v_pd = 0.0, v_ym = 0.0, v_k = 0.0, v_y1 = 0.0, v_yn = 0.0;
		double v_bf = 0.0, v_mo = 0.0, v_h = 0.0, v_p1 = 0.0, v_p2 = 0.0, v_p3 = 0.0, v_dr = 0.0, v_gg = 0.0, v_kh = 0.0;
		v_nev = v_in1;
		v_nall = 0.0;
		v_np = v_in2;
		v_nw = v_in3;
		m_eva = gen::wrap((m_eva + gen::div(0.029, sr)), 0.0, 1.0);
		m_evb = gen::wrap((m_evb + gen::div(0.047, sr)), 0.0, 1.0);
		m_evc = gen::wrap((m_evc + gen::div(0.0113, sr)), 0.0, 1.0);
		v_ev1 = (m_evo * gen::clamp((((0.6 * gen::sin((6.283185307179586 * m_eva))) + (0.4 * gen::sin((6.283185307179586 * (m_evb + m_evc))))) + (0.6 * m_cev)), (-1.0), 1.0));
		v_ev2 = (m_evo * gen::clamp((((0.6 * gen::cos((6.283185307179586 * m_evb))) + (0.4 * gen::sin((6.283185307179586 * (m_evc - m_eva))))) - (0.4 * m_cev)), (-1.0), 1.0));
		m_ons = (m_ons + ((m_on - m_ons) * 0.0005));
		v_run = ((m_ons > 0.0005) ? 1.0 : 0.0);
		v_born = (-1.0);
		if (v_nev > 0.5) {
			if (v_nall > 0.5) {
				for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
					m_vo.poke(0.0, v_j, 1.0);
				}
			}
			if (v_nw > 0.5) {
				v_best = 0.0;
				v_bs = 1000000000.0;
				for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
					if (v_j < m_nv) {
						v_sc = ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 1.0) > 0.5) ? (10.0 + m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 3.0)) : m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 15.0));
						if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0) == v_np) {
							v_sc = (-1.0);
						}
						if (v_sc < v_bs) {
							v_bs = v_sc;
							v_best = v_j;
						}
					}
				}
				m_ser = (m_ser + 1.0);
				v_born = v_best;
				v_fl = (440.0 * gen::pow(2.0, ((((v_np - 69.0) + m_tune) + m_bend) / 12.0)));
				v_ll = gen::div(sr, v_fl);
				if (v_bs >= 0.0) {
					m_vo.poke(1.0, v_best, 12.0);
					if (m_mdl > 0.5) {
						for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
							m_md.poke((0.3 * m_md.peek<gen::Interp::None, gen::Bound::Ignore>(((v_best * 8.0) + v_j), 2.0)), ((v_best * 8.0) + v_j), 2.0);
							m_md.poke((0.3 * m_md.peek<gen::Interp::None, gen::Bound::Ignore>(((v_best * 8.0) + v_j), 3.0)), ((v_best * 8.0) + v_j), 3.0);
						}
					}
				}
				m_vo.poke(v_np, v_best, 0.0);
				m_vo.poke(1.0, v_best, 1.0);
				v_v = (v_nw / 127.0);
				m_vo.poke((v_v * (0.35 + (0.65 * v_v))), v_best, 2.0);
				m_vo.poke(m_ser, v_best, 3.0);
				m_vo.poke(0.0, v_best, 8.0);
				v_sf = gen::clamp(((m_sof + (0.25 * v_ev2)) - (0.25 * (v_v - 0.7))), 0.0, 1.0);
				m_vo.poke(gen::max(8.0, ((m_mdl > 0.5) ? (v_ll * (0.25 + ((1.6 * v_sf) * v_sf))) : gen::clamp(v_ll, 8.0, 8000.0))), v_best, 9.0);
				v_fa = gen::exp(((-6.283185307179586) * gen::min(0.45, gen::div(((300.0 + ((14000.0 * (1.0 - v_sf)) * (1.0 - v_sf))) + (1.5 * v_fl)), sr))));
				m_vo.poke(v_fa, v_best, 10.0);
				m_vo.poke(gen::sqrt(gen::div((1.0 + v_fa), (1.0 - v_fa))), v_best, 16.0);
				m_vo.poke(1.0, v_best, 15.0);
				v_pn = gen::clamp(((m_spd * (((m_ser - (2.0 * gen::floor((m_ser / 2.0)))) * 2.0) - 1.0)) * (0.5 + (0.5 * gen::abs(rng.noise())))), (-1.0), 1.0);
				m_vo.poke(gen::sqrt((0.5 * (1.0 - v_pn))), v_best, 13.0);
				m_vo.poke(gen::sqrt((0.5 * (1.0 + v_pn))), v_best, 14.0);
			} else if (v_np > 0.5) {
				for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
					if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0) == v_np) {
						m_vo.poke(0.0, v_j, 1.0);
					}
				}
			}
		}
		v_o1 = 0.0;
		v_o2 = 0.0;
		if (v_run != 0.0) {
			m_cn = ((v_born >= 0.0) ? v_born : (m_cn + 1.0));
			if (m_cn > 7.0) {
				m_cn = 0.0;
			}
			v_br = gen::clamp((m_bri + (0.3 * v_ev1)), 0.0, 1.0);
			v_ds = (gen::max(0.05, m_dec) * ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 1.0) > 0.5) ? 1.0 : 0.6));
			v_fl = gen::min((440.0 * gen::pow(2.0, ((((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 0.0) - 69.0) + m_tune) + m_bend) / 12.0))), (0.2 * sr));
			v_wf = gen::div((6.283185307179586 * v_fl), sr);
			v_lb = gen::min((0.02 + ((0.72 * (1.0 - v_br)) * (1.0 - v_br))), gen::div(13.8, (((v_ds * v_fl) * v_wf) * v_wf)));
			m_vo.poke(v_lb, m_cn, 6.0);
			m_vo.poke(gen::clamp((gen::div(sr, v_fl) - gen::div(v_lb, (1.0 - v_lb))), 4.0, 8100.0), m_cn, 4.0);
			m_vo.poke(gen::exp(gen::div((-6.908), (v_ds * v_fl))), m_cn, 5.0);
			m_vo.poke((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 15.0) * gen::exp(gen::div((-55.0), (v_ds * sr)))), m_cn, 15.0);
			m_mi = (m_mi + 1.0);
			if (m_mi > 63.0) {
				m_mi = 0.0;
			}
			v_kv = gen::floor((m_mi / 8.0));
			v_ma = (m_mi - (8.0 * v_kv));
			v_mb = (v_ma + 1.0);
			if (v_born >= 0.0) {
				v_kv = v_born;
				v_ma = 0.0;
				v_mb = 8.0;
			}
			for (v_m = v_ma; (v_m < v_mb); v_m = (v_m + 1.0)) {
				v_rt = ((v_m < 4.0) ? ((v_m < 2.0) ? ((v_m < 1.0) ? 1.0 : 2.004) : ((v_m < 3.0) ? 2.756 : 4.07)) : ((v_m < 6.0) ? ((v_m < 5.0) ? 5.404 : 6.79) : ((v_m < 7.0) ? 8.933 : 11.34)));
				v_fm = ((440.0 * gen::pow(2.0, ((((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_kv, 0.0) - 69.0) + m_tune) + m_bend) / 12.0))) * v_rt);
				v_om = (6.283185307179586 * gen::min(0.49, gen::div(v_fm, sr)));
				v_dm = ((gen::max(0.05, m_dec) * ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_kv, 1.0) > 0.5) ? 1.0 : 0.6)) * gen::pow(v_rt, ((-0.4) - (1.6 * (1.0 - v_br)))));
				v_ra = gen::exp(gen::div((-6.908), (v_dm * sr)));
				m_md.poke(((2.0 * v_ra) * gen::cos(v_om)), ((v_kv * 8.0) + v_m), 0.0);
				m_md.poke((v_ra * v_ra), ((v_kv * 8.0) + v_m), 1.0);
				m_md.poke(((v_fm < (0.45 * sr)) ? ((gen::sin(v_om) * gen::abs(gen::sin(((((3.141592653589793 * v_rt) * gen::clamp(m_pos, 0.02, 0.98)) * 0.5) + 0.15)))) * gen::pow(v_rt, ((-1.2) * (1.0 - v_br)))) : 0.0), ((v_kv * 8.0) + v_m), 4.0);
			}
			m_xs = (m_xs + ((((m_mdl > 0.5) ? 1.0 : 0.0) - m_xs) * 0.0005));
			m_wp = (m_wp + 1.0);
			if (m_wp > 8191.0) {
				m_wp = 0.0;
			}
			for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
				if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 15.0) > 0.00001) {
					v_nx = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 8.0);
					v_nl = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 9.0);
					v_ex = 0.0;
					if (v_nx < v_nl) {
						v_hw = (0.5 - (0.5 * gen::cos(gen::div((6.283185307179586 * (v_nx + 0.5)), v_nl))));
						if (m_mdl > 0.5) {
							v_ex = (gen::div((v_hw * 2.0), v_nl) * (1.0 + (0.5 * rng.noise())));
						} else {
							v_fa = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 10.0);
							v_n1 = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 11.0);
							v_nq = rng.noise();
							v_n1 = (v_nq + ((v_n1 - v_nq) * v_fa));
							m_vo.poke(v_n1, v_j, 11.0);
							v_ex = (((v_n1 * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 16.0)) * gen::min(1.0, (4.0 * v_hw))) * 0.55);
						}
						v_ex = (v_ex * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 2.0));
						m_vo.poke((v_nx + 1.0), v_j, 8.0);
					}
					v_y = 0.0;
					if (m_xs < 0.9995) {
						v_rp = (m_wp - m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 4.0));
						v_rp = ((v_rp < 0.0) ? (v_rp + 8192.0) : v_rp);
						v_i1 = gen::floor(v_rp);
						v_f = (v_rp - v_i1);
						v_i0 = (((v_i1 - 1.0) < 0.0) ? (v_i1 + 8191.0) : (v_i1 - 1.0));
						v_i2 = (((v_i1 + 1.0) > 8191.0) ? (v_i1 - 8191.0) : (v_i1 + 1.0));
						v_i3 = (((v_i2 + 1.0) > 8191.0) ? (v_i2 - 8191.0) : (v_i2 + 1.0));
						v_bo = (v_j * 8192.0);
						v_x0 = m_dl.peek<gen::Interp::None, gen::Bound::Ignore>((v_bo + v_i0), 0.0);
						v_x1 = m_dl.peek<gen::Interp::None, gen::Bound::Ignore>((v_bo + v_i1), 0.0);
						v_x2 = m_dl.peek<gen::Interp::None, gen::Bound::Ignore>((v_bo + v_i2), 0.0);
						v_x3 = m_dl.peek<gen::Interp::None, gen::Bound::Ignore>((v_bo + v_i3), 0.0);
						v_rd = (v_x1 + (v_f * ((((((-v_x0) / 3.0) - (v_x1 / 2.0)) + v_x2) - (v_x3 / 6.0)) + (v_f * ((((v_x0 + v_x2) / 2.0) - v_x1) + (v_f * (((v_x3 - v_x0) / 6.0) + ((v_x1 - v_x2) / 2.0))))))));
						v_lb = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 6.0);
						v_z = (v_rd + ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 7.0) - v_rd) * v_lb));
						m_vo.poke(gen::fixdenorm(v_z), v_j, 7.0);
						v_fd = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 12.0);
						v_kl = 1.0;
						if (v_fd > 0.0) {
							v_fd = (v_fd - gen::div(1.0, v_nl));
							m_vo.poke(v_fd, v_j, 12.0);
							v_kl = (gen::max(0.0, v_fd) * gen::max(0.0, v_fd));
						}
						v_z = (((v_z * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 5.0)) * v_kl) + ((m_mdl > 0.5) ? 0.0 : v_ex));
						m_dl.poke(gen::fixdenorm(v_z), (v_bo + m_wp), 0.0);
						v_pd = (m_wp - gen::floor((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 4.0) * gen::clamp(m_pos, 0.02, 0.5))));
						v_pd = ((v_pd < 0.0) ? (v_pd + 8192.0) : v_pd);
						v_y = ((v_z - (0.8 * m_dl.peek<gen::Interp::None, gen::Bound::Ignore>((v_bo + v_pd), 0.0))) * (1.0 - m_xs));
					}
					if (m_xs > 0.0005) {
						v_ym = 0.0;
						for (v_m = 0.0; (v_m < 8.0); v_m = (v_m + 1.0)) {
							v_k = ((v_j * 8.0) + v_m);
							v_y1 = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 2.0);
							v_yn = (((m_md.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0) * v_y1) - (m_md.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 1.0) * m_md.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 3.0))) + (((m_mdl > 0.5) ? v_ex : 0.0) * m_md.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 4.0)));
							m_md.poke(v_y1, v_k, 3.0);
							m_md.poke(gen::fixdenorm(v_yn), v_k, 2.0);
							v_ym = (v_ym + v_yn);
						}
						v_y = (v_y + ((1.2 * v_ym) * m_xs));
					}
					v_o1 = (v_o1 + (v_y * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 13.0)));
					v_o2 = (v_o2 + (v_y * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 14.0)));
				}
			}
			v_bf = gen::div(3.141592653589793, (sr * gen::clamp(m_bsz, 0.25, 4.0)));
			m_g1 = (m_g1 + ((gen::tan((108.0 * v_bf)) - m_g1) * 0.001));
			m_g2 = (m_g2 + ((gen::tan((216.0 * v_bf)) - m_g2) * 0.001));
			m_g3 = (m_g3 + ((gen::tan((402.0 * v_bf)) - m_g3) * 0.001));
			m_bas = (m_bas + ((m_bam - m_bas) * 0.001));
			v_mo = ((v_o1 + v_o2) * 0.7);
			v_h = gen::div(((v_mo - ((m_g1 + 0.14) * m_r1)) - m_s1), (1.0 + (m_g1 * (m_g1 + 0.14))));
			v_p1 = ((m_g1 * v_h) + m_r1);
			m_r1 = gen::fixdenorm((v_p1 + (m_g1 * v_h)));
			m_s1 = gen::fixdenorm((m_s1 + ((2.0 * m_g1) * v_p1)));
			v_h = gen::div(((v_mo - ((m_g2 + 0.12) * m_r2)) - m_s2), (1.0 + (m_g2 * (m_g2 + 0.12))));
			v_p2 = ((m_g2 * v_h) + m_r2);
			m_r2 = gen::fixdenorm((v_p2 + (m_g2 * v_h)));
			m_s2 = gen::fixdenorm((m_s2 + ((2.0 * m_g2) * v_p2)));
			v_h = gen::div(((v_mo - ((m_g3 + 0.1) * m_r3)) - m_s3), (1.0 + (m_g3 * (m_g3 + 0.1))));
			v_p3 = ((m_g3 * v_h) + m_r3);
			m_r3 = gen::fixdenorm((v_p3 + (m_g3 * v_h)));
			m_s3 = gen::fixdenorm((m_s3 + ((2.0 * m_g3) * v_p3)));
			v_dr = (1.0 - (0.45 * m_bas));
			m_gn = (m_gn + ((gen::dbtoa(m_lev) - m_gn) * 0.001));
			v_gg = ((1.5 * m_gn) * m_ons);
			v_o1 = (((v_o1 * v_dr) + (m_bas * (((0.16 * v_p1) + (0.09 * v_p2)) + (0.14 * v_p3)))) * v_gg);
			v_o2 = (((v_o2 * v_dr) + (m_bas * (((0.16 * v_p1) + (0.14 * v_p2)) + (0.07 * v_p3)))) * v_gg);
			v_kh = gen::exp(gen::div(((-6.283185307179586) * 25.0), sr));
			m_hl = gen::fixdenorm(((v_o1 - m_hxl) + (v_kh * m_hl)));
			m_hxl = v_o1;
			m_hr = gen::fixdenorm(((v_o2 - m_hxr) + (v_kh * m_hr)));
			m_hxr = v_o2;
			v_o1 = m_hl;
			v_o2 = m_hr;
		}
		v_out1 = v_o1;
		v_out2 = v_o2;
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_on = 1.0;
	double m_evo = 0.25;
	double m_cev = 0.0;
	double m_tune = 0.0;
	double m_mdl = 0.0;
	double m_dec = 6.0;
	double m_bri = 0.45;
	double m_pos = 0.22;
	double m_sof = 0.6;
	double m_bam = 0.5;
	double m_bsz = 1.0;
	double m_spd = 0.4;
	double m_lev = (-8.0);
	double m_nv = 8.0;
	double m_bend = 0.0;
	double m_eva = 0.13;
	double m_evb = 0.57;
	double m_evc = 0.31;
	double m_ons = 0.0;
	double m_cn = 0.0;
	double m_wp = 0.0;
	double m_ser = 0.0;
	double m_xs = 0.0;
	double m_gn = 0.0;
	double m_mi = 0.0;
	double m_r1 = 0.0;
	double m_r2 = 0.0;
	double m_r3 = 0.0;
	double m_s1 = 0.0;
	double m_s2 = 0.0;
	double m_s3 = 0.0;
	double m_g1 = 0.01;
	double m_g2 = 0.02;
	double m_g3 = 0.03;
	double m_bas = 0.5;
	double m_hl = 0.0;
	double m_hr = 0.0;
	double m_hxl = 0.0;
	double m_hxr = 0.0;
	gen::Data<65536, 1> m_dl;
	gen::Data<8, 18> m_vo;
	gen::Data<64, 5> m_md;
};

class AmbientRefRhythm
{
public:
	enum Param { p_on, p_evo, p_cev, p_tune, p_nm, p_stp, p_k1, p_k2, p_k3, p_k4, p_n1, p_n2, p_n3, p_n4, p_dri, p_dec, p_lev, p_bt, p_play, p_bre, numParams };
	static constexpr int numIns = 4, numOuts = 6;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_on: m_on = gen::clamp(v, -1e30, 1e30); break;
			case p_evo: m_evo = gen::clamp(v, -1e30, 1e30); break;
			case p_cev: m_cev = gen::clamp(v, -1e30, 1e30); break;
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
			case p_bt: m_bt = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			case p_bre: m_bre = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_eva = 0.13;
		m_evb = 0.57;
		m_evc = 0.31;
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
		double v_nev = 0.0, v_nall = 0.0, v_np = 0.0, v_nw = 0.0, v_ev1 = 0.0, v_ev2 = 0.0, v_run = 0.0, v_j = 0.0, v_h1 = 0.0, v_h2 = 0.0;
		double v_h3 = 0.0, v_h4 = 0.0, v_s = 0.0, v_v = 0.0, v_beats = 0.0, v_o1 = 0.0, v_o2 = 0.0, v_k = 0.0, v_n = 0.0, v_fo = 0.0;
		double v_p = 0.0, v_ix = 0.0, v_old = 0.0, v_i = 0.0, v_dx = 0.0, v_ik = 0.0, v_hv = 0.0, v_tn = 0.0, v_ld = 0.0, v_nz = 0.0;
		double v_ph = 0.0, v_pe = 0.0, v_en = 0.0, v_sm = 0.0, v_y = 0.0, v_p2 = 0.0, v_e2 = 0.0, v_kt = 0.0, v_wa = 0.0, v_gg = 0.0;
		v_nev = v_in2;
		v_nall = 0.0;
		v_np = v_in3;
		v_nw = v_in4;
		m_eva = gen::wrap((m_eva + gen::div(0.029, sr)), 0.0, 1.0);
		m_evb = gen::wrap((m_evb + gen::div(0.047, sr)), 0.0, 1.0);
		m_evc = gen::wrap((m_evc + gen::div(0.0113, sr)), 0.0, 1.0);
		v_ev1 = (m_evo * gen::clamp((((0.6 * gen::sin((6.283185307179586 * m_eva))) + (0.4 * gen::sin((6.283185307179586 * (m_evb + m_evc))))) + (0.6 * m_cev)), (-1.0), 1.0));
		v_ev2 = (m_evo * gen::clamp((((0.6 * gen::cos((6.283185307179586 * m_evb))) + (0.4 * gen::sin((6.283185307179586 * (m_evc - m_eva))))) - (0.4 * m_cev)), (-1.0), 1.0));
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
		v_beats = (gen::floor(((m_bt - v_in1) + 0.5)) + v_in1);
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
			v_tn = gen::pow(2.0, ((m_tune + (2.0 * v_ev1)) / 12.0));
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
	double m_evo = 0.25;
	double m_cev = 0.0;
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
	double m_bt = 0.0;
	double m_play = 0.0;
	double m_bre = 0.0;
	double m_eva = 0.13;
	double m_evb = 0.57;
	double m_evc = 0.31;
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

class AmbientRefSpace
{
public:
	enum Param { p_tl, p_tr, p_bps, p_fbk, p_crs, p_dmp, p_mxx, p_wid, p_lev, numParams };
	static constexpr int numIns = 2, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_tl: m_tl = gen::clamp(v, -1e30, 1e30); break;
			case p_tr: m_tr = gen::clamp(v, -1e30, 1e30); break;
			case p_bps: m_bps = gen::clamp(v, -1e30, 1e30); break;
			case p_fbk: m_fbk = gen::clamp(v, -1e30, 1e30); break;
			case p_crs: m_crs = gen::clamp(v, -1e30, 1e30); break;
			case p_dmp: m_dmp = gen::clamp(v, -1e30, 1e30); break;
			case p_mxx: m_mxx = gen::clamp(v, -1e30, 1e30); break;
			case p_wid: m_wid = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ta = 36000.0;
		m_tb = 48000.0;
		m_la = 0.0;
		m_lb = 0.0;
		m_ha = 0.0;
		m_hb = 0.0;
		m_ms = 0.3;
		m_gn = 0.0;
		m_ws = 1.0;
		m_fs = 0.5;
		m_da.clear();
		m_db.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_xa = 0.0, v_xb = 0.0, v_kd = 0.0, v_kh = 0.0, v_ya = 0.0, v_yb = 0.0, v_dw = 0.0, v_wt = 0.0, v_x1 = 0.0, v_x2 = 0.0;
		double v_mm = 0.0, v_ss = 0.0;
		m_da.step();
		m_db.step();
		m_ta = (m_ta + ((gen::clamp((gen::div(m_tl, gen::max(0.25, m_bps)) * sr), 32.0, 790000.0) - m_ta) * 0.0002));
		m_tb = (m_tb + ((gen::clamp((gen::div(m_tr, gen::max(0.25, m_bps)) * sr), 32.0, 790000.0) - m_tb) * 0.0002));
		v_xa = m_da.read<gen::Interp::Cubic>(m_ta);
		v_xb = m_db.read<gen::Interp::Cubic>(m_tb);
		v_kd = gen::exp(((-6.283185307179586) * gen::min(0.45, gen::div((16000.0 * gen::pow(0.06, m_dmp)), sr))));
		m_la = gen::fixdenorm((v_xa + ((m_la - v_xa) * v_kd)));
		m_lb = gen::fixdenorm((v_xb + ((m_lb - v_xb) * v_kd)));
		v_kh = (1.0 - gen::exp(gen::div(((-6.283185307179586) * 90.0), sr)));
		m_ha = gen::fixdenorm((m_ha + ((m_la - m_ha) * v_kh)));
		m_hb = gen::fixdenorm((m_hb + ((m_lb - m_hb) * v_kh)));
		v_ya = (m_la - m_ha);
		v_yb = (m_lb - m_hb);
		m_fs = (m_fs + ((gen::min(0.97, m_fbk) - m_fs) * 0.001));
		m_da.write((v_in1 + (m_fs * (v_ya + ((v_yb - v_ya) * m_crs)))));
		m_db.write((v_in2 + (m_fs * (v_yb + ((v_ya - v_yb) * m_crs)))));
		m_ms = (m_ms + ((m_mxx - m_ms) * 0.001));
		m_gn = (m_gn + ((gen::dbtoa(m_lev) - m_gn) * 0.001));
		m_ws = (m_ws + ((m_wid - m_ws) * 0.001));
		v_dw = gen::sqrt((1.0 - (0.75 * m_ms)));
		v_wt = (1.1 * m_ms);
		v_x1 = ((v_in1 * v_dw) + (m_la * v_wt));
		v_x2 = ((v_in2 * v_dw) + (m_lb * v_wt));
		v_mm = (0.5 * (v_x1 + v_x2));
		v_ss = ((0.5 * (v_x1 - v_x2)) * m_ws);
		v_x1 = ((v_mm + v_ss) * m_gn);
		v_x2 = ((v_mm - v_ss) * m_gn);
		v_out1 = ((gen::abs(v_x1) > 0.8) ? (gen::sign(v_x1) * (0.8 + (0.2 * gen::tanh(((gen::abs(v_x1) - 0.8) * 5.0))))) : v_x1);
		v_out2 = ((gen::abs(v_x2) > 0.8) ? (gen::sign(v_x2) * (0.8 + (0.2 * gen::tanh(((gen::abs(v_x2) - 0.8) * 5.0))))) : v_x2);
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_tl = 1.5;
	double m_tr = 2.0;
	double m_bps = 2.0;
	double m_fbk = 0.55;
	double m_crs = 0.7;
	double m_dmp = 0.4;
	double m_mxx = 0.3;
	double m_wid = 1.0;
	double m_lev = 0.0;
	double m_ta = 36000.0;
	double m_tb = 48000.0;
	double m_la = 0.0;
	double m_lb = 0.0;
	double m_ha = 0.0;
	double m_hb = 0.0;
	double m_ms = 0.3;
	double m_gn = 0.0;
	double m_ws = 1.0;
	double m_fs = 0.5;
	gen::Delay<800000> m_da;
	gen::Delay<800000> m_db;
};
