// Generato da tools/genexpr2cpp.js a partire da dsp/pulsar/pulsar.genexpr, solo per il confronto in pulsar_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class PulsarRef
{
public:
	enum Param { p_tune, p_wav, p_env, p_cyc, p_skw, p_gbd, p_ovl, p_fa, p_fb, p_fc, p_la, p_lb, p_lc, p_pa, p_pb, p_pc, p_shf, p_trk, p_spr, p_dtn, p_vow, p_ton, p_tmo, p_syn, p_rat, p_dvb, p_swp, p_swt, p_jit, p_bur, p_rst, p_rnm, p_chn, p_lsy, p_lra, p_ldv, p_lfo, p_edc, p_fen, p_att, p_dca, p_sus, p_rel, p_gli, p_lev, p_frz, p_nv, p_bend, p_bps, p_bt, p_play, numParams };
	static constexpr int numIns = 3, numOuts = 5;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_tune: m_tune = gen::clamp(v, -1e30, 1e30); break;
			case p_wav: m_wav = gen::clamp(v, -1e30, 1e30); break;
			case p_env: m_env = gen::clamp(v, -1e30, 1e30); break;
			case p_cyc: m_cyc = gen::clamp(v, -1e30, 1e30); break;
			case p_skw: m_skw = gen::clamp(v, -1e30, 1e30); break;
			case p_gbd: m_gbd = gen::clamp(v, -1e30, 1e30); break;
			case p_ovl: m_ovl = gen::clamp(v, -1e30, 1e30); break;
			case p_fa: m_fa = gen::clamp(v, -1e30, 1e30); break;
			case p_fb: m_fb = gen::clamp(v, -1e30, 1e30); break;
			case p_fc: m_fc = gen::clamp(v, -1e30, 1e30); break;
			case p_la: m_la = gen::clamp(v, -1e30, 1e30); break;
			case p_lb: m_lb = gen::clamp(v, -1e30, 1e30); break;
			case p_lc: m_lc = gen::clamp(v, -1e30, 1e30); break;
			case p_pa: m_pa = gen::clamp(v, -1e30, 1e30); break;
			case p_pb: m_pb = gen::clamp(v, -1e30, 1e30); break;
			case p_pc: m_pc = gen::clamp(v, -1e30, 1e30); break;
			case p_shf: m_shf = gen::clamp(v, -1e30, 1e30); break;
			case p_trk: m_trk = gen::clamp(v, -1e30, 1e30); break;
			case p_spr: m_spr = gen::clamp(v, -1e30, 1e30); break;
			case p_dtn: m_dtn = gen::clamp(v, -1e30, 1e30); break;
			case p_vow: m_vow = gen::clamp(v, -1e30, 1e30); break;
			case p_ton: m_ton = gen::clamp(v, -1e30, 1e30); break;
			case p_tmo: m_tmo = gen::clamp(v, -1e30, 1e30); break;
			case p_syn: m_syn = gen::clamp(v, -1e30, 1e30); break;
			case p_rat: m_rat = gen::clamp(v, -1e30, 1e30); break;
			case p_dvb: m_dvb = gen::clamp(v, -1e30, 1e30); break;
			case p_swp: m_swp = gen::clamp(v, -1e30, 1e30); break;
			case p_swt: m_swt = gen::clamp(v, -1e30, 1e30); break;
			case p_jit: m_jit = gen::clamp(v, -1e30, 1e30); break;
			case p_bur: m_bur = gen::clamp(v, -1e30, 1e30); break;
			case p_rst: m_rst = gen::clamp(v, -1e30, 1e30); break;
			case p_rnm: m_rnm = gen::clamp(v, -1e30, 1e30); break;
			case p_chn: m_chn = gen::clamp(v, -1e30, 1e30); break;
			case p_lsy: m_lsy = gen::clamp(v, -1e30, 1e30); break;
			case p_lra: m_lra = gen::clamp(v, -1e30, 1e30); break;
			case p_ldv: m_ldv = gen::clamp(v, -1e30, 1e30); break;
			case p_lfo: m_lfo = gen::clamp(v, -1e30, 1e30); break;
			case p_edc: m_edc = gen::clamp(v, -1e30, 1e30); break;
			case p_fen: m_fen = gen::clamp(v, -1e30, 1e30); break;
			case p_att: m_att = gen::clamp(v, -1e30, 1e30); break;
			case p_dca: m_dca = gen::clamp(v, -1e30, 1e30); break;
			case p_sus: m_sus = gen::clamp(v, -1e30, 1e30); break;
			case p_rel: m_rel = gen::clamp(v, -1e30, 1e30); break;
			case p_gli: m_gli = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_frz: m_frz = gen::clamp(v, -1e30, 1e30); break;
			case p_nv: m_nv = gen::clamp(v, -1e30, 1e30); break;
			case p_bend: m_bend = gen::clamp(v, -1e30, 1e30); break;
			case p_bps: m_bps = gen::clamp(v, -1e30, 1e30); break;
			case p_bt: m_bt = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_tab(const gen::Buffer& b) noexcept { m_tab = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_cn = 0.0;
		m_lp = 0.0;
		m_bto = 0.0;
		m_gn = 0.0;
		m_tl = 0.0;
		m_ta = 0.0;
		m_tb = 0.0;
		m_dx1 = 0.0;
		m_dy1 = 0.0;
		m_dx2 = 0.0;
		m_dy2 = 0.0;
		m_ser = 0.0;
		m_lastp = 60.0;
		m_first = 1.0;
		m_lv = 0.0;
		m_vo.clear();
		m_tn.clear();
		m_gr.clear();
		m_rr.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0;
		double v_nev = 0.0, v_nall = 0.0, v_np = 0.0, v_nw = 0.0, v_born = 0.0, v_j = 0.0, v_best = 0.0, v_bs = 0.0, v_cc = 0.0, v_o1 = 0.0;
		double v_o2 = 0.0, v_er = 0.0, v_sl = 0.0, v_ra = 0.0, v_rd = 0.0, v_rs = 0.0, v_ed = 0.0, v_es = 0.0, v_eg = 0.0, v_pk = 0.0;
		double v_bd = 0.0, v_en = 0.0, v_ga = 0.0, v_me = 0.0, v_se = 0.0, v_pt = 0.0, v_fq = 0.0, v_inc = 0.0, v_i = 0.0, v_q = 0.0;
		double v_r = 0.0, v_ph = 0.0, v_n = 0.0, v_m = 0.0, v_lw = 0.0, v_x = 0.0, v_y = 0.0, v_z = 0.0, v_u = 0.0, v_v = 0.0;
		double v_k = 0.0, v_fd = 0.0, v_dr = 0.0, v_w = 0.0, v_s = 0.0, v_h = 0.0, v_z1 = 0.0, v_z2 = 0.0, v_ag = 0.0, v_t = 0.0;
		v_nev = v_in1;
		v_nall = 0.0;
		v_np = v_in2;
		v_nw = v_in3;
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
						v_cc = ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 2.0) > 0.5) ? (10.0 + m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 6.0)) : m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 3.0));
						if ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 5.0) == v_np) && (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 3.0) > 0.0001)) {
							v_cc = (-1.0);
						}
						if (v_cc < v_bs) {
							v_bs = v_cc;
							v_best = v_j;
						}
					}
				}
				m_ser = (m_ser + 1.0);
				if (v_bs >= 0.0) {
					m_vo.poke((((m_gli > 0.001) && (m_first < 0.5)) ? m_lastp : v_np), v_best, 0.0);
				}
				if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_best, 3.0) <= 0.0) {
					for (v_j = 0.0; (v_j < 12.0); v_j = (v_j + 1.0)) {
						m_gr.poke(0.0, ((v_best * 12.0) + v_j), 1.0);
					}
				}
				m_vo.poke(v_np, v_best, 1.0);
				m_vo.poke(1.0, v_best, 2.0);
				m_vo.poke(((v_nw / 127.0) * (0.4 + ((0.6 * v_nw) / 127.0))), v_best, 4.0);
				m_vo.poke(v_np, v_best, 5.0);
				m_vo.poke(m_ser, v_best, 6.0);
				m_vo.poke(1.0, v_best, 7.0);
				m_vo.poke(0.0, v_best, 9.0);
				m_vo.poke(1.0, v_best, 10.0);
				for (v_j = 0.0; (v_j < 3.0); v_j = (v_j + 1.0)) {
					m_tn.poke(1.0, ((v_best * 3.0) + v_j), 0.0);
					m_tn.poke(1.0, ((v_best * 3.0) + v_j), 1.0);
					m_tn.poke(0.0, ((v_best * 3.0) + v_j), 2.0);
				}
				m_lastp = v_np;
				m_first = 0.0;
				v_born = v_best;
				m_lv = v_best;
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
		m_gn = (m_gn + ((gen::dbtoa(m_lev) - m_gn) * 0.001));
		m_tl = (m_tl + ((m_ton - m_tl) * 0.002));
		if (m_frz < 0.5) {
			m_lp = (m_lp + gen::div(((m_lsy > 0.5) ? gen::div(m_bps, m_ldv) : m_lra), sr));
			if (((m_lsy > 0.5) && (m_play > 0.5)) && (m_bt != m_bto)) {
				v_er = (gen::div(m_bt, m_ldv) - m_lp);
				m_lp = (m_lp + (0.2 * (v_er - gen::floor((v_er + 0.5)))));
			}
			m_lp = (m_lp - gen::floor(m_lp));
		}
		v_sl = gen::sin((6.283185307179586 * m_lp));
		v_ra = gen::div(1.0, (gen::max(0.001, m_att) * sr));
		v_rd = (1.0 - gen::exp(gen::div((-4.0), (gen::max(0.005, m_dca) * sr))));
		v_rs = (1.0 - gen::exp(gen::div((-5.0), (gen::max(0.005, m_rel) * sr))));
		v_ed = (1.0 - gen::exp(gen::div((-4.0), (gen::max(0.005, m_edc) * sr))));
		v_es = gen::div(1.0, (gen::max(0.01, m_swt) * sr));
		v_eg = ((6.0 * sr) / 48000.0);
		v_pk = (0.5 + (0.45 * m_skw));
		v_bd = (0.95 * m_gbd);
		m_cn = (m_cn + 1.0);
		if (m_cn > 7.0) {
			m_cn = 0.0;
		}
		for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
			v_en = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 3.0);
			v_ga = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 2.0);
			if (v_j >= m_nv) {
				v_ga = 0.0;
			}
			if (v_ga > 0.5) {
				if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 9.0) < 0.5) {
					v_en = (v_en + v_ra);
					if (v_en >= 1.0) {
						v_en = 1.0;
						m_vo.poke(1.0, v_j, 9.0);
					}
				} else {
					v_en = (v_en + ((m_sus - v_en) * v_rd));
				}
			} else {
				v_en = (v_en - (v_en * v_rs));
				if (v_en < 0.00003) {
					v_en = 0.0;
				}
			}
			m_vo.poke(v_en, v_j, 3.0);
			if ((v_en > 0.0) || (v_j == v_born)) {
				v_me = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 10.0);
				v_me = (v_me - (v_me * v_ed));
				m_vo.poke(v_me, v_j, 10.0);
				v_se = gen::max(0.0, (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 7.0) - v_es));
				m_vo.poke(v_se, v_j, 7.0);
				if ((v_j == m_cn) || (v_j == v_born)) {
					v_pt = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0);
					v_pt = (v_pt + ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 1.0) - v_pt) * (1.0 - gen::exp(gen::div((-8.0), (gen::max(0.0005, (0.35 * m_gli)) * sr))))));
					m_vo.poke(v_pt, v_j, 0.0);
					v_fq = ((m_tmo < 0.5) ? (440.0 * gen::pow(2.0, ((((v_pt - 69.0) + m_tune) + m_bend) / 12.0))) : ((m_syn > 0.5) ? gen::div(m_bps, m_dvb) : m_rat));
					m_vo.poke(gen::div(gen::min((v_fq * gen::pow(2.0, (m_swp * v_se))), (0.2 * sr)), sr), v_j, 8.0);
				}
				v_inc = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 8.0);
				for (v_i = 0.0; (v_i < 3.0); v_i = (v_i + 1.0)) {
					v_q = ((v_j * 3.0) + v_i);
					v_r = ((v_inc * (1.0 + (((v_i - 1.0) * m_dtn) * 0.029))) * m_tn.peek<gen::Interp::None, gen::Bound::Ignore>(v_q, 1.0));
					v_ph = (m_tn.peek<gen::Interp::None, gen::Bound::Ignore>(v_q, 0.0) + v_r);
					if (((((m_tmo > 0.5) && (m_syn > 0.5)) && (m_play > 0.5)) && ((v_se <= 0.0) || (m_swp == 0.0))) && (m_bt != m_bto)) {
						v_er = (gen::div(m_bt, m_dvb) - v_ph);
						v_ph = (v_ph + (0.2 * (v_er - gen::floor((v_er + 0.15)))));
					}
					if (v_ph >= 1.0) {
						v_ph = gen::min(1.0, (v_ph - 1.0));
						v_n = m_tn.peek<gen::Interp::None, gen::Bound::Ignore>(v_q, 2.0);
						m_tn.poke((v_n + 1.0), v_q, 2.0);
						v_m = (v_n - (16.0 * gen::floor((v_n / 16.0))));
						if ((m_frz < 0.5) && (v_i == 0.0)) {
							m_rr.poke(rng.noise(), v_m, 0.0);
							m_rr.poke((0.5 + (0.5 * rng.noise())), v_m, 1.0);
						}
						m_tn.poke(gen::div(1.0, (1.0 + ((0.8 * m_jit) * m_rr.peek<gen::Interp::None, gen::Bound::Ignore>(v_m, 0.0)))), v_q, 1.0);
						v_m = ((((v_n - ((m_bur + m_rst) * gen::floor(gen::div(v_n, (m_bur + m_rst))))) < m_bur) && (m_rr.peek<gen::Interp::None, gen::Bound::Ignore>(v_m, 1.0) >= m_rnm)) ? 1.0 : 0.0);
						v_lw = ((v_i < 0.5) ? m_la : ((v_i < 1.5) ? m_lb : m_lc));
						if ((v_m > 0.5) && (v_lw > 0.0)) {
							v_x = gen::log2(m_fa);
							v_y = gen::log2(m_fb);
							v_z = gen::log2(m_fc);
							v_u = (((v_x + v_y) + v_z) / 3.0);
							v_x = ((v_i < 0.5) ? v_x : ((v_i < 1.5) ? v_y : v_z));
							v_x = (v_u + ((v_x - v_u) * m_spr));
							if (m_vow > 0.001) {
								v_v = gen::max(0.0, (m_vow - 1.0));
								v_k = gen::min(3.0, gen::floor(v_v));
								v_v = (v_v - v_k);
								v_y = ((145550.0 + (v_k * 6.0)) + v_i);
								v_z = (m_tab.peek<gen::Interp::None, gen::Bound::Ignore>(v_y, 0.0) + ((m_tab.peek<gen::Interp::None, gen::Bound::Ignore>((v_y + 6.0), 0.0) - m_tab.peek<gen::Interp::None, gen::Bound::Ignore>(v_y, 0.0)) * v_v));
								v_y = (v_y + 3.0);
								v_u = (m_tab.peek<gen::Interp::None, gen::Bound::Ignore>(v_y, 0.0) + ((m_tab.peek<gen::Interp::None, gen::Bound::Ignore>((v_y + 6.0), 0.0) - m_tab.peek<gen::Interp::None, gen::Bound::Ignore>(v_y, 0.0)) * v_v));
								v_v = gen::min(1.0, m_vow);
								v_x = (v_x + ((v_z - v_x) * v_v));
								v_lw = (v_lw * (1.0 + ((v_u - 1.0) * v_v)));
							}
							v_u = (((2.0 * m_lfo) * v_sl) + ((3.0 * m_fen) * v_me));
							if (v_i == 0.0) {
								m_vo.poke(v_u, v_j, 11.0);
							}
							v_x = ((v_x + v_u) + (((m_shf + (((m_tmo > 0.5) ? 1.0 : m_trk) * (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0) - 60.0))) + ((m_tmo > 0.5) ? (m_tune + m_bend) : 0.0)) / 12.0));
							v_fd = gen::div(gen::clamp(gen::pow(2.0, v_x), 20.0, (0.4 * sr)), sr);
							v_dr = gen::max(gen::min(gen::div(m_cyc, v_fd), gen::div((1.0 + (2.5 * m_ovl)), v_r)), (2.0 * v_eg));
							v_lw = (v_lw * gen::clamp(gen::div(1.0, gen::sqrt((v_dr * v_r))), 0.5, 3.5));
							v_w = ((v_j * 12.0) + (v_i * 4.0));
							v_s = v_w;
							v_bs = (-1.0);
							for (v_h = 0.0; (v_h < 4.0); v_h = (v_h + 1.0)) {
								v_y = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>((v_w + v_h), 1.0);
								v_y = ((v_y > 0.0) ? gen::div(m_gr.peek<gen::Interp::None, gen::Bound::Ignore>((v_w + v_h), 0.0), v_y) : 2.0);
								if (v_y > v_bs) {
									v_bs = v_y;
									v_s = (v_w + v_h);
								}
							}
							m_gr.poke(gen::min(gen::div(v_ph, v_r), 1.0), v_s, 0.0);
							m_gr.poke(v_dr, v_s, 1.0);
							m_gr.poke((v_dr * v_fd), v_s, 2.0);
							v_k = gen::clamp(gen::ceil((2.0 * gen::log2((((256.0 * v_fd) * (1.0 + gen::abs(v_bd))) / 0.42)))), 0.0, 16.0);
							m_gr.poke((((m_wav * 17.0) + v_k) * 1025.0), v_s, 3.0);
							v_y = ((v_i < 0.5) ? m_pa : ((v_i < 1.5) ? m_pb : m_pc));
							v_y = ((0.25 * 3.141592653589793) * (1.0 + v_y));
							v_z = (v_n - (2.0 * gen::floor((v_n / 2.0))));
							m_gr.poke(((v_lw * gen::cos(v_y)) * ((v_z < 0.5) ? 1.0 : (1.0 - m_chn))), v_s, 4.0);
							m_gr.poke(((v_lw * gen::sin(v_y)) * ((v_z < 0.5) ? (1.0 - m_chn) : 1.0)), v_s, 5.0);
							m_gr.poke((139400.0 + (m_env * 1025.0)), v_s, 6.0);
						}
					}
					m_tn.poke(v_ph, v_q, 0.0);
				}
				v_z1 = 0.0;
				v_z2 = 0.0;
				v_w = (v_j * 12.0);
				for (v_h = 0.0; (v_h < 12.0); v_h = (v_h + 1.0)) {
					v_s = (v_w + v_h);
					v_dr = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 1.0);
					if (v_dr > 0.0) {
						v_ag = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 0.0);
						if (v_ag < v_dr) {
							v_t = gen::div(v_ag, v_dr);
							v_x = (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 2.0) * (v_t + ((v_bd * v_t) * (1.0 - v_t))));
							v_x = ((v_x - gen::floor(v_x)) * 1024.0);
							v_k = gen::floor(v_x);
							v_u = (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 3.0) + v_k);
							v_y = m_tab.peek<gen::Interp::None, gen::Bound::Ignore>(v_u, 0.0);
							v_y = (v_y + ((m_tab.peek<gen::Interp::None, gen::Bound::Ignore>((v_u + 1.0), 0.0) - v_y) * (v_x - v_k)));
							v_x = (1024.0 * ((v_t < v_pk) ? gen::div((0.5 * v_t), v_pk) : (0.5 + gen::div((0.5 * (v_t - v_pk)), (1.0 - v_pk)))));
							v_k = gen::min(1023.0, gen::floor(v_x));
							v_u = (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 6.0) + v_k);
							v_v = m_tab.peek<gen::Interp::None, gen::Bound::Ignore>(v_u, 0.0);
							v_y = (v_y * (v_v + ((m_tab.peek<gen::Interp::None, gen::Bound::Ignore>((v_u + 1.0), 0.0) - v_v) * (v_x - v_k))));
							v_v = gen::div(gen::min(v_ag, (v_dr - v_ag)), v_eg);
							if (v_v < 1.0) {
								v_y = (((v_y * v_v) * v_v) * (3.0 - (2.0 * v_v)));
							}
							v_z1 = (v_z1 + (v_y * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 4.0)));
							v_z2 = (v_z2 + (v_y * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 5.0)));
							m_gr.poke((v_ag + 1.0), v_s, 0.0);
						} else {
							m_gr.poke(0.0, v_s, 1.0);
						}
					}
				}
				v_x = (v_en * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 4.0));
				v_o1 = (v_o1 + (v_z1 * v_x));
				v_o2 = (v_o2 + (v_z2 * v_x));
			}
		}
		m_bto = m_bt;
		v_k = (1.0 - gen::div((6.283185307179586 * 12.0), sr));
		v_x = ((v_o1 - m_dx1) + (v_k * m_dy1));
		m_dx1 = v_o1;
		m_dy1 = gen::fixdenorm(v_x);
		v_y = ((v_o2 - m_dx2) + (v_k * m_dy2));
		m_dx2 = v_o2;
		m_dy2 = gen::fixdenorm(v_y);
		v_k = (1.0 - gen::exp(gen::div(((-6.283185307179586) * 900.0), sr)));
		m_ta = gen::fixdenorm((m_ta + ((v_x - m_ta) * v_k)));
		m_tb = gen::fixdenorm((m_tb + ((v_y - m_tb) * v_k)));
		v_u = ((gen::dbtoa(((-9.0) * m_tl)) * m_gn) * 0.6);
		v_v = ((gen::dbtoa((9.0 * m_tl)) * m_gn) * 0.6);
		v_o1 = ((m_ta * v_u) + ((v_x - m_ta) * v_v));
		v_o2 = ((m_tb * v_u) + ((v_y - m_tb) * v_v));
		v_out1 = ((v_o1 > 0.7) ? (0.7 + (0.3 * gen::tanh(((v_o1 - 0.7) / 0.3)))) : ((v_o1 < (-0.7)) ? ((-0.7) + (0.3 * gen::tanh(((v_o1 + 0.7) / 0.3)))) : v_o1));
		v_out2 = ((v_o2 > 0.7) ? (0.7 + (0.3 * gen::tanh(((v_o2 - 0.7) / 0.3)))) : ((v_o2 < (-0.7)) ? ((-0.7) + (0.3 * gen::tanh(((v_o2 + 0.7) / 0.3)))) : v_o2));
		v_out3 = m_tn.peek<gen::Interp::None, gen::Bound::Ignore>((m_lv * 3.0), 2.0);
		v_out4 = ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_lv, 3.0) > 0.0) ? m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_lv, 11.0) : ((2.0 * m_lfo) * v_sl));
		v_out5 = ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_lv, 3.0) > 0.0) ? (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_lv, 8.0) * sr) : 0.0);
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_tune = 0.0;
	double m_wav = 0.0;
	double m_env = 2.0;
	double m_cyc = 2.0;
	double m_skw = 0.0;
	double m_gbd = 0.0;
	double m_ovl = 0.5;
	double m_fa = 420.0;
	double m_fb = 1100.0;
	double m_fc = 2600.0;
	double m_la = 1.0;
	double m_lb = 0.6;
	double m_lc = 0.35;
	double m_pa = 0.0;
	double m_pb = (-0.3);
	double m_pc = 0.3;
	double m_shf = 0.0;
	double m_trk = 0.25;
	double m_spr = 1.0;
	double m_dtn = 0.05;
	double m_vow = 0.0;
	double m_ton = 0.0;
	double m_tmo = 0.0;
	double m_syn = 0.0;
	double m_rat = 8.0;
	double m_dvb = 0.5;
	double m_swp = 0.0;
	double m_swt = 1.0;
	double m_jit = 0.0;
	double m_bur = 4.0;
	double m_rst = 0.0;
	double m_rnm = 0.0;
	double m_chn = 0.0;
	double m_lsy = 0.0;
	double m_lra = 0.12;
	double m_ldv = 4.0;
	double m_lfo = 0.2;
	double m_edc = 0.8;
	double m_fen = 0.3;
	double m_att = 0.005;
	double m_dca = 0.6;
	double m_sus = 0.7;
	double m_rel = 0.7;
	double m_gli = 0.0;
	double m_lev = (-6.0);
	double m_frz = 0.0;
	double m_nv = 8.0;
	double m_bend = 0.0;
	double m_bps = 2.0;
	double m_bt = 0.0;
	double m_play = 0.0;
	double m_cn = 0.0;
	double m_lp = 0.0;
	double m_bto = 0.0;
	double m_gn = 0.0;
	double m_tl = 0.0;
	double m_ta = 0.0;
	double m_tb = 0.0;
	double m_dx1 = 0.0;
	double m_dy1 = 0.0;
	double m_dx2 = 0.0;
	double m_dy2 = 0.0;
	double m_ser = 0.0;
	double m_lastp = 60.0;
	double m_first = 1.0;
	double m_lv = 0.0;
	gen::Data<8, 13> m_vo;
	gen::Data<24, 3> m_tn;
	gen::Data<96, 7> m_gr;
	gen::Data<16, 2> m_rr;
	gen::Buffer m_tab;
};
