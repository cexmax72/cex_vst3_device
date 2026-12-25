// Generato da tools/genexpr2cpp.js a partire da dsp/terrain/terrain.genexpr, solo per il confronto in terrain_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class TerrainRef
{
public:
	enum Param { p_tune, p_sfa, p_sfb, p_mor, p_det, p_wrp, p_smo, p_sid, p_sta, p_rad, p_cx, p_cy, p_pet, p_stc, p_rot, p_shr, p_wid, p_mmd, p_syn, p_rat, p_dvb, p_mxy, p_mra, p_mmo, p_eat, p_edc, p_era, p_emo, p_fty, p_cut, p_res, p_fen, p_fky, p_att, p_dca, p_sus, p_rel, p_gli, p_lev, p_frz, p_nv, p_eco, p_bend, p_bps, p_bt, p_play, numParams };
	static constexpr int numIns = 3, numOuts = 7;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_tune: m_tune = gen::clamp(v, -1e30, 1e30); break;
			case p_sfa: m_sfa = gen::clamp(v, -1e30, 1e30); break;
			case p_sfb: m_sfb = gen::clamp(v, -1e30, 1e30); break;
			case p_mor: m_mor = gen::clamp(v, -1e30, 1e30); break;
			case p_det: m_det = gen::clamp(v, -1e30, 1e30); break;
			case p_wrp: m_wrp = gen::clamp(v, -1e30, 1e30); break;
			case p_smo: m_smo = gen::clamp(v, -1e30, 1e30); break;
			case p_sid: m_sid = gen::clamp(v, -1e30, 1e30); break;
			case p_sta: m_sta = gen::clamp(v, -1e30, 1e30); break;
			case p_rad: m_rad = gen::clamp(v, -1e30, 1e30); break;
			case p_cx: m_cx = gen::clamp(v, -1e30, 1e30); break;
			case p_cy: m_cy = gen::clamp(v, -1e30, 1e30); break;
			case p_pet: m_pet = gen::clamp(v, -1e30, 1e30); break;
			case p_stc: m_stc = gen::clamp(v, -1e30, 1e30); break;
			case p_rot: m_rot = gen::clamp(v, -1e30, 1e30); break;
			case p_shr: m_shr = gen::clamp(v, -1e30, 1e30); break;
			case p_wid: m_wid = gen::clamp(v, -1e30, 1e30); break;
			case p_mmd: m_mmd = gen::clamp(v, -1e30, 1e30); break;
			case p_syn: m_syn = gen::clamp(v, -1e30, 1e30); break;
			case p_rat: m_rat = gen::clamp(v, -1e30, 1e30); break;
			case p_dvb: m_dvb = gen::clamp(v, -1e30, 1e30); break;
			case p_mxy: m_mxy = gen::clamp(v, -1e30, 1e30); break;
			case p_mra: m_mra = gen::clamp(v, -1e30, 1e30); break;
			case p_mmo: m_mmo = gen::clamp(v, -1e30, 1e30); break;
			case p_eat: m_eat = gen::clamp(v, -1e30, 1e30); break;
			case p_edc: m_edc = gen::clamp(v, -1e30, 1e30); break;
			case p_era: m_era = gen::clamp(v, -1e30, 1e30); break;
			case p_emo: m_emo = gen::clamp(v, -1e30, 1e30); break;
			case p_fty: m_fty = gen::clamp(v, -1e30, 1e30); break;
			case p_cut: m_cut = gen::clamp(v, -1e30, 1e30); break;
			case p_res: m_res = gen::clamp(v, -1e30, 1e30); break;
			case p_fen: m_fen = gen::clamp(v, -1e30, 1e30); break;
			case p_fky: m_fky = gen::clamp(v, -1e30, 1e30); break;
			case p_att: m_att = gen::clamp(v, -1e30, 1e30); break;
			case p_dca: m_dca = gen::clamp(v, -1e30, 1e30); break;
			case p_sus: m_sus = gen::clamp(v, -1e30, 1e30); break;
			case p_rel: m_rel = gen::clamp(v, -1e30, 1e30); break;
			case p_gli: m_gli = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_frz: m_frz = gen::clamp(v, -1e30, 1e30); break;
			case p_nv: m_nv = gen::clamp(v, -1e30, 1e30); break;
			case p_eco: m_eco = gen::clamp(v, -1e30, 1e30); break;
			case p_bend: m_bend = gen::clamp(v, -1e30, 1e30); break;
			case p_bps: m_bps = gen::clamp(v, -1e30, 1e30); break;
			case p_bt: m_bt = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_ter(const gen::Buffer& b) noexcept { m_ter = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_cn = 0.0;
		m_hs = 0.0;
		m_si = 0.0;
		m_svm = 0.0;
		m_spd = 6.3;
		m_bk = 0.0;
		m_cxs = 0.0;
		m_cys = 0.0;
		m_lx = 1.0;
		m_ly = 0.0;
		m_ro = 0.0;
		m_mp = 0.0;
		m_mq = 1.0;
		m_bto = 0.0;
		m_w1 = 0.0;
		m_w2 = 0.0;
		m_w3 = 0.0;
		m_w4 = 0.0;
		m_z1 = 0.0;
		m_z2 = 0.0;
		m_z3 = 0.0;
		m_z4 = 0.0;
		m_m1 = 0.0;
		m_m2 = 0.0;
		m_m3 = 0.0;
		m_m4 = 0.0;
		m_ss = 5.0;
		m_sr1 = 0.35;
		m_pe = 0.0;
		m_sc = 0.0;
		m_sk = 0.0;
		m_sx = 0.0;
		m_sy = 0.0;
		m_sd = 1.0;
		m_sw = 0.0;
		m_srd = 0.42;
		m_smr = 0.3;
		m_swd = 0.4;
		m_gn = 0.0;
		m_cua = (-1.0);
		m_cub = (-1.0);
		m_ecu = 0.0;
		m_dk = 0.0;
		m_ser = 0.0;
		m_lastp = 60.0;
		m_first = 1.0;
		m_lv = 0.0;
		m_sh.clear();
		m_vo.clear();
		m_st.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0, v_out7 = 0.0;
		double v_nev = 0.0, v_nall = 0.0, v_np = 0.0, v_nw = 0.0, v_born = 0.0, v_j = 0.0, v_best = 0.0, v_bs = 0.0, v_cc = 0.0, v_o1 = 0.0;
		double v_o2 = 0.0, v_ka = 0.0, v_hn = 0.0, v_hk = 0.0, v_srl = 0.0, v_px = 0.0, v_py = 0.0, v_pz = 0.0, v_a = 0.0, v_n0 = 0.0;
		double v_nf = 0.0, v_q = 0.0, v_m = 0.0, v_k0 = 0.0, v_k1 = 0.0, v_x = 0.0, v_y = 0.0, v_mi = 0.0, v_er = 0.0, v_t1 = 0.0;
		double v_t2 = 0.0, v_t3 = 0.0, v_t4 = 0.0, v_ox = 0.0, v_oy = 0.0, v_cr = 0.0, v_sr2 = 0.0, v_ra = 0.0, v_rd = 0.0, v_rr = 0.0;
		double v_ea = 0.0, v_ed = 0.0, v_en = 0.0, v_ga = 0.0, v_me = 0.0, v_pc = 0.0, v_fq = 0.0, v_r = 0.0, v_wd = 0.0, v_fc = 0.0;
		double v_inc = 0.0, v_ph = 0.0, v_mr = 0.0, v_li = 0.0, v_l0 = 0.0, v_lf = 0.0, v_ba = 0.0, v_bb = 0.0, v_bc = 0.0, v_hw = 0.0;
		double v_iw = 0.0, v_e1 = 0.0, v_e2 = 0.0, v_d1 = 0.0, v_d2 = 0.0, v_h = 0.0, v_p = 0.0, v_i0 = 0.0, v_pf = 0.0, v_sg = 0.0;
		double v_u = 0.0, v_v = 0.0, v_iu = 0.0, v_iv = 0.0, v_fu = 0.0, v_fv = 0.0, v_ix = 0.0, v_z = 0.0, v_zb = 0.0, v_kd = 0.0;
		double v_g = 0.0, v_k = 0.0, v_c1 = 0.0, v_c2 = 0.0, v_c3 = 0.0, v_am = 0.0, v_b = 0.0, v_ze = 0.0, v_zo = 0.0, v_a1 = 0.0;
		double v_a2 = 0.0, v_u3 = 0.0, v_u1 = 0.0, v_u2 = 0.0;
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
				m_vo.poke(v_np, v_best, 1.0);
				m_vo.poke(1.0, v_best, 2.0);
				m_vo.poke(((v_nw / 127.0) * (0.4 + ((0.6 * v_nw) / 127.0))), v_best, 4.0);
				m_vo.poke(v_np, v_best, 5.0);
				m_vo.poke(m_ser, v_best, 6.0);
				m_vo.poke(0.0, v_best, 9.0);
				m_vo.poke(0.0, v_best, 11.0);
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
		v_ka = 0.002;
		m_ss = (m_ss + ((m_sid - m_ss) * v_ka));
		m_sr1 = (m_sr1 + ((m_sta - m_sr1) * v_ka));
		m_pe = (m_pe + ((m_pet - m_pe) * v_ka));
		m_sc = (m_sc + ((m_stc - m_sc) * v_ka));
		m_sk = (m_sk + ((m_shr - m_sk) * v_ka));
		m_sx = (m_sx + ((m_cx - m_sx) * v_ka));
		m_sy = (m_sy + ((m_cy - m_sy) * v_ka));
		m_sd = (m_sd + ((m_det - m_sd) * v_ka));
		m_sw = (m_sw + ((m_wrp - m_sw) * v_ka));
		m_srd = (m_srd + ((m_rad - m_srd) * v_ka));
		m_smr = (m_smr + ((m_mor - m_smr) * v_ka));
		m_swd = (m_swd + ((m_wid - m_swd) * v_ka));
		m_gn = (m_gn + ((gen::dbtoa(m_lev) - m_gn) * 0.001));
		if (m_cua < 0.0) {
			m_cua = m_sfa;
			m_cub = m_sfb;
			m_ecu = m_eco;
		}
		if (((m_cua != m_sfa) || (m_cub != m_sfb)) || (m_ecu != m_eco)) {
			m_dk = (m_dk - gen::div(200.0, sr));
			if (m_dk <= 0.0) {
				m_dk = 0.0;
				m_cua = m_sfa;
				m_cub = m_sfb;
				m_ecu = m_eco;
			}
		} else {
			m_dk = gen::min(1.0, (m_dk + gen::div(200.0, sr)));
		}
		v_hn = 4.0;
		v_hk = 2.0;
		v_srl = (0.25 * sr);
		if (m_ecu > 0.5) {
			v_hn = 2.0;
			v_hk = 4.0;
			v_srl = (0.5 * v_srl);
		}
		v_px = gen::pow(2.0, m_sc);
		v_py = gen::div(1.0, v_px);
		v_pz = gen::div(1.0, (1.0 + (0.6 * m_pe)));
		for (v_j = 0.0; (v_j < 2.0); v_j = (v_j + 1.0)) {
			v_a = ((6.283185307179586 * m_si) / 1024.0);
			v_n0 = gen::floor(gen::min(11.999, m_ss));
			v_nf = (gen::min(12.0, m_ss) - v_n0);
			v_q = gen::div(6.283185307179586, v_n0);
			v_m = (v_a - (v_q * gen::floor((gen::div(v_a, v_q) + 0.5))));
			v_k0 = (gen::div(gen::cos((0.5 * v_q)), gen::cos(v_m)) * (1.0 - ((0.7 * m_sr1) * (1.0 - gen::div(gen::abs(v_m), (0.5 * v_q))))));
			v_q = gen::div(6.283185307179586, (v_n0 + 1.0));
			v_m = (v_a - (v_q * gen::floor((gen::div(v_a, v_q) + 0.5))));
			v_k1 = (((v_n0 > 10.5) ? 1.0 : gen::div(gen::cos((0.5 * v_q)), gen::cos(v_m))) * (1.0 - ((0.7 * m_sr1) * (1.0 - gen::div(gen::abs(v_m), (0.5 * v_q))))));
			v_k0 = (v_k0 + ((v_k1 - v_k0) * v_nf));
			v_x = (v_k0 * gen::cos(v_a));
			v_y = (v_k0 * gen::sin(v_a));
			if (m_pe > 0.0005) {
				v_x = ((v_x + (m_pe * gen::cos((5.0 * v_a)))) * v_pz);
				v_y = ((v_y - (m_pe * gen::sin((5.0 * v_a)))) * v_pz);
			}
			v_x = (v_x * v_px);
			v_y = (v_y * v_py);
			v_x = (v_x + (m_sk * v_y));
			if (m_si < 0.5) {
				m_cxs = 0.0;
				m_cys = 0.0;
				m_sh.poke(0.0, 0.0, (2.0 - (2.0 * m_bk)));
				m_sh.poke(0.0, 0.0, (3.0 - (2.0 * m_bk)));
			}
			m_cxs = (m_cxs + v_x);
			m_cys = (m_cys + v_y);
			m_sh.poke(m_cxs, (m_si + 1.0), (2.0 - (2.0 * m_bk)));
			m_sh.poke(m_cys, (m_si + 1.0), (3.0 - (2.0 * m_bk)));
			if (m_si > 0.5) {
				m_svm = gen::max(m_svm, (((v_x - m_lx) * (v_x - m_lx)) + ((v_y - m_ly) * (v_y - m_ly))));
			}
			m_lx = v_x;
			m_ly = v_y;
			m_si = (m_si + 1.0);
			if (m_si > 1023.0) {
				m_si = 0.0;
				m_bk = (1.0 - m_bk);
				m_spd = (1024.0 * gen::sqrt(m_svm));
				m_svm = 0.0;
			}
		}
		v_mi = ((m_syn > 0.5) ? gen::div(m_bps, m_dvb) : m_rat);
		if (m_frz < 0.5) {
			m_mp = (m_mp + gen::div(v_mi, sr));
			m_mq = (m_mq + gen::div(v_mi, sr));
			if (((m_syn > 0.5) && (m_play > 0.5)) && (m_bt != m_bto)) {
				v_er = (gen::div(m_bt, m_dvb) - m_mp);
				v_er = (v_er - gen::floor((v_er + 0.5)));
				m_mp = (m_mp + (0.2 * v_er));
			}
			m_ro = gen::wrap((m_ro + gen::div(m_rot, sr)), 0.0, 1.0);
		}
		m_bto = m_bt;
		if (m_mp >= 1.0) {
			m_mp = (m_mp - 1.0);
			if (m_mq > 0.5) {
				m_mq = 0.0;
				m_w1 = m_z1;
				m_w2 = m_z2;
				m_w3 = m_z3;
				m_w4 = m_z4;
				m_z1 = rng.noise();
				m_z2 = rng.noise();
				m_z3 = rng.noise();
				m_z4 = rng.noise();
			}
		}
		if (m_mp < 0.0) {
			m_mp = (m_mp + 1.0);
		}
		v_x = ((m_mp * m_mp) * (3.0 - (2.0 * m_mp)));
		v_t1 = ((m_mmd < 0.5) ? gen::cos((6.283185307179586 * m_mp)) : ((m_mmd < 1.5) ? (m_w1 + ((m_z1 - m_w1) * v_x)) : m_z1));
		v_t2 = ((m_mmd < 0.5) ? gen::sin((6.283185307179586 * m_mp)) : ((m_mmd < 1.5) ? (m_w2 + ((m_z2 - m_w2) * v_x)) : m_z2));
		v_t3 = ((m_mmd < 0.5) ? gen::sin((6.283185307179586 * m_mp)) : ((m_mmd < 1.5) ? (m_w3 + ((m_z3 - m_w3) * v_x)) : m_z3));
		v_t4 = ((m_mmd < 0.5) ? gen::cos((6.283185307179586 * m_mp)) : ((m_mmd < 1.5) ? (m_w4 + ((m_z4 - m_w4) * v_x)) : m_z4));
		m_m1 = (m_m1 + ((v_t1 - m_m1) * 0.003));
		m_m2 = (m_m2 + ((v_t2 - m_m2) * 0.003));
		m_m3 = (m_m3 + ((v_t3 - m_m3) * 0.003));
		m_m4 = (m_m4 + ((v_t4 - m_m4) * 0.003));
		v_ox = (m_sx + ((0.6 * m_mxy) * m_m1));
		v_oy = (m_sy + ((0.6 * m_mxy) * m_m2));
		v_cr = gen::cos((6.283185307179586 * m_ro));
		v_sr2 = gen::sin((6.283185307179586 * m_ro));
		v_ra = gen::div(1.0, (gen::max(0.001, m_att) * sr));
		v_rd = (1.0 - gen::exp(gen::div((-4.0), (gen::max(0.005, m_dca) * sr))));
		v_rr = (1.0 - gen::exp(gen::div((-5.0), (gen::max(0.005, m_rel) * sr))));
		v_ea = gen::div(1.0, (gen::max(0.001, m_eat) * sr));
		v_ed = (1.0 - gen::exp(gen::div((-4.0), (gen::max(0.005, m_edc) * sr))));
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
				v_en = (v_en - (v_en * v_rr));
				if (v_en < 0.00003) {
					v_en = 0.0;
				}
			}
			m_vo.poke(v_en, v_j, 3.0);
			if ((v_en > 0.0) || (v_j == v_born)) {
				v_me = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 10.0);
				if (m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 11.0) < 0.5) {
					v_me = (v_me + v_ea);
					if (v_me >= 1.0) {
						v_me = 1.0;
						m_vo.poke(1.0, v_j, 11.0);
					}
				} else {
					v_me = (v_me - (v_me * v_ed));
				}
				m_vo.poke(v_me, v_j, 10.0);
				if ((v_j == m_cn) || (v_j == v_born)) {
					v_pc = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0);
					v_pc = (v_pc + ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 1.0) - v_pc) * (1.0 - gen::exp(gen::div((-8.0), (gen::max(0.0005, (0.35 * m_gli)) * sr))))));
					m_vo.poke(v_pc, v_j, 0.0);
					v_fq = gen::min((440.0 * gen::pow(2.0, ((((v_pc - 69.0) + m_tune) + m_bend) / 12.0))), (0.3 * sr));
					m_vo.poke(gen::div(v_fq, sr), v_j, 8.0);
					v_r = gen::clamp(((m_srd + (m_era * v_me)) + ((0.5 * m_mra) * m_m3)), 0.0, 1.6);
					m_vo.poke(v_r, v_j, 13.0);
					m_vo.poke(gen::clamp(((m_smr + (m_emo * v_me)) + ((0.5 * m_mmo) * m_m4)), 0.0, 1.0), v_j, 14.0);
					v_wd = ((((0.5 * v_r) * m_spd) * m_sd) * (1.0 + (0.75 * m_sw)));
					m_vo.poke(gen::clamp(gen::max((5.0 * m_smo), gen::log2(gen::max(0.0001, gen::div(((v_wd * 24.0) * v_fq), v_srl)))), 0.0, 5.0), v_j, 12.0);
					m_vo.poke(gen::div(0.55, (0.12 + gen::min(0.8, ((1.6 * v_r) * m_sd)))), v_j, 17.0);
					v_fc = gen::clamp((m_cut * gen::pow(2.0, (((6.0 * m_fen) * v_en) + ((m_fky * (v_pc - 60.0)) / 12.0)))), 20.0, (0.45 * sr));
					m_vo.poke(gen::tan(gen::div((3.141592653589793 * v_fc), sr)), v_j, 15.0);
					m_vo.poke((2.0 * (1.0 - (0.97 * m_res))), v_j, 16.0);
				}
				v_inc = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 8.0);
				v_ph = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 7.0);
				v_r = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 13.0);
				v_mr = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 14.0);
				v_li = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 12.0);
				v_l0 = gen::min(4.0, gen::floor(v_li));
				v_lf = (v_li - v_l0);
				v_ba = (((m_cua * 6.0) + v_l0) * 66049.0);
				v_bb = (((m_cub * 6.0) + v_l0) * 66049.0);
				v_bc = (2.0 * m_bk);
				v_hw = gen::clamp(((v_hk * 1024.0) * v_inc), 2.0, 300.0);
				v_iw = gen::div(0.5, v_hw);
				v_e1 = 0.0;
				v_e2 = 0.0;
				v_d1 = 0.0;
				v_d2 = 0.0;
				for (v_h = 0.0; (v_h < v_hn); v_h = (v_h + 1.0)) {
					v_p = (v_ph - m_ro);
					if (v_h > 1.5) {
						v_p = (v_p + (0.5 * v_inc));
					}
					v_p = (((v_p - gen::floor(v_p)) * 1024.0) - v_hw);
					v_p = ((v_p < 0.0) ? (v_p + 1024.0) : v_p);
					v_i0 = gen::min(1023.0, gen::floor(v_p));
					v_pf = (v_p - v_i0);
					v_x = m_sh.peek<gen::Interp::None, gen::Bound::Ignore>(v_i0, v_bc);
					v_x = (-(v_x + ((m_sh.peek<gen::Interp::None, gen::Bound::Ignore>((v_i0 + 1.0), v_bc) - v_x) * v_pf)));
					v_y = m_sh.peek<gen::Interp::None, gen::Bound::Ignore>(v_i0, (v_bc + 1.0));
					v_y = (-(v_y + ((m_sh.peek<gen::Interp::None, gen::Bound::Ignore>((v_i0 + 1.0), (v_bc + 1.0)) - v_y) * v_pf)));
					v_p = (v_p + (2.0 * v_hw));
					if (v_p >= 1024.0) {
						v_p = (v_p - 1024.0);
						v_x = (v_x + m_sh.peek<gen::Interp::None, gen::Bound::Ignore>(1024.0, v_bc));
						v_y = (v_y + m_sh.peek<gen::Interp::None, gen::Bound::Ignore>(1024.0, (v_bc + 1.0)));
					}
					v_i0 = gen::min(1023.0, gen::floor(v_p));
					v_pf = (v_p - v_i0);
					v_q = m_sh.peek<gen::Interp::None, gen::Bound::Ignore>(v_i0, v_bc);
					v_x = (((v_x + v_q) + ((m_sh.peek<gen::Interp::None, gen::Bound::Ignore>((v_i0 + 1.0), v_bc) - v_q) * v_pf)) * v_iw);
					v_q = m_sh.peek<gen::Interp::None, gen::Bound::Ignore>(v_i0, (v_bc + 1.0));
					v_y = (((v_y + v_q) + ((m_sh.peek<gen::Interp::None, gen::Bound::Ignore>((v_i0 + 1.0), (v_bc + 1.0)) - v_q) * v_pf)) * v_iw);
					v_sg = (((v_h == 0.0) || (v_h == 2.0)) ? (-0.25) : 0.25);
					v_u = ((v_ox + (v_r * ((v_x * v_cr) - (v_y * v_sr2)))) + (v_sg * m_swd));
					v_v = ((v_oy + (v_r * ((v_x * v_sr2) + (v_y * v_cr)))) + ((0.6 * v_sg) * m_swd));
					v_u = (((0.5 * v_u) * m_sd) + 0.5);
					v_v = (((0.5 * v_v) * m_sd) + 0.5);
					if (m_sw > 0.0005) {
						v_x = (v_v + 0.13);
						v_x = (v_x - gen::floor(v_x));
						v_x = ((v_x < 0.5) ? ((16.0 * v_x) * (0.5 - v_x)) : (((-16.0) * (v_x - 0.5)) * (1.0 - v_x)));
						v_y = (v_u + 0.4);
						v_y = (v_y - gen::floor(v_y));
						v_y = ((v_y < 0.5) ? ((16.0 * v_y) * (0.5 - v_y)) : (((-16.0) * (v_y - 0.5)) * (1.0 - v_y)));
						v_u = (v_u + ((0.12 * m_sw) * v_x));
						v_v = (v_v + ((0.12 * m_sw) * v_y));
					}
					v_u = ((v_u - gen::floor(v_u)) * 256.0);
					v_v = ((v_v - gen::floor(v_v)) * 256.0);
					v_iu = gen::min(255.0, gen::floor(v_u));
					v_iv = gen::min(255.0, gen::floor(v_v));
					v_fu = (v_u - v_iu);
					v_fv = (v_v - v_iv);
					v_ix = ((v_ba + (v_iv * 257.0)) + v_iu);
					v_x = m_ter.peek<gen::Interp::None, gen::Bound::Ignore>(v_ix, 0.0);
					v_x = (v_x + ((m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 1.0), 0.0) - v_x) * v_fu));
					v_y = m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 257.0), 0.0);
					v_y = (v_y + ((m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 258.0), 0.0) - v_y) * v_fu));
					v_z = (v_x + ((v_y - v_x) * v_fv));
					if (v_lf > 0.001) {
						v_ix = (v_ix + 66049.0);
						v_x = m_ter.peek<gen::Interp::None, gen::Bound::Ignore>(v_ix, 0.0);
						v_x = (v_x + ((m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 1.0), 0.0) - v_x) * v_fu));
						v_y = m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 257.0), 0.0);
						v_y = (v_y + ((m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 258.0), 0.0) - v_y) * v_fu));
						v_z = (v_z + (((v_x + ((v_y - v_x) * v_fv)) - v_z) * v_lf));
					}
					if (v_mr > 0.0005) {
						v_ix = ((v_bb + (v_iv * 257.0)) + v_iu);
						v_x = m_ter.peek<gen::Interp::None, gen::Bound::Ignore>(v_ix, 0.0);
						v_x = (v_x + ((m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 1.0), 0.0) - v_x) * v_fu));
						v_y = m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 257.0), 0.0);
						v_y = (v_y + ((m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 258.0), 0.0) - v_y) * v_fu));
						v_zb = (v_x + ((v_y - v_x) * v_fv));
						if (v_lf > 0.001) {
							v_ix = (v_ix + 66049.0);
							v_x = m_ter.peek<gen::Interp::None, gen::Bound::Ignore>(v_ix, 0.0);
							v_x = (v_x + ((m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 1.0), 0.0) - v_x) * v_fu));
							v_y = m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 257.0), 0.0);
							v_y = (v_y + ((m_ter.peek<gen::Interp::None, gen::Bound::Ignore>((v_ix + 258.0), 0.0) - v_y) * v_fu));
							v_zb = (v_zb + (((v_x + ((v_y - v_x) * v_fv)) - v_zb) * v_lf));
						}
						v_z = (v_z + ((v_zb - v_z) * v_mr));
					}
					if (v_h < 0.5) {
						v_e1 = v_z;
					} else if (v_h < 1.5) {
						v_e2 = v_z;
					} else if (v_h < 2.5) {
						v_d1 = v_z;
					} else {
						v_d2 = v_z;
					}
				}
				v_ph = (v_ph + v_inc);
				m_vo.poke((v_ph - gen::floor(v_ph)), v_j, 7.0);
				v_kd = (1.0 - ((6.283185307179586 * 0.08) * v_inc));
				v_g = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 15.0);
				v_k = m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 16.0);
				v_c1 = gen::div(1.0, (1.0 + (v_g * (v_g + v_k))));
				v_c2 = (v_g * v_c1);
				v_c3 = (v_g * v_c2);
				v_am = ((v_en * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 4.0)) * m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 17.0));
				for (v_h = 0.0; (v_h < 2.0); v_h = (v_h + 1.0)) {
					v_b = (8.0 * v_h);
					v_ze = ((v_h < 0.5) ? v_e1 : v_e2);
					v_zo = ((v_h < 0.5) ? v_d1 : v_d2);
					v_x = v_ze;
					if (m_ecu < 0.5) {
						v_x = (((0.5 * m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, v_b)) + (0.28125 * (m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 1.0)) + m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 2.0))))) - (0.03125 * (v_zo + m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 3.0)))));
						m_st.poke(v_ze, v_j, v_b);
						m_st.poke(m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 2.0)), v_j, (v_b + 3.0));
						m_st.poke(m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 1.0)), v_j, (v_b + 2.0));
						m_st.poke(v_zo, v_j, (v_b + 1.0));
					}
					v_y = ((v_x - m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 4.0))) + (v_kd * m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 5.0))));
					m_st.poke(v_x, v_j, (v_b + 4.0));
					m_st.poke(v_y, v_j, (v_b + 5.0));
					v_a1 = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 6.0));
					v_a2 = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, (v_b + 7.0));
					v_u3 = (v_y - v_a2);
					v_u1 = ((v_c1 * v_a1) + (v_c2 * v_u3));
					v_u2 = ((v_a2 + (v_c2 * v_a1)) + (v_c3 * v_u3));
					m_st.poke(gen::fixdenorm(((2.0 * v_u1) - v_a1)), v_j, (v_b + 6.0));
					m_st.poke(gen::fixdenorm(((2.0 * v_u2) - v_a2)), v_j, (v_b + 7.0));
					v_x = ((m_fty < 0.5) ? v_u2 : ((m_fty < 1.5) ? (v_k * v_u1) : ((v_y - (v_k * v_u1)) - v_u2)));
					if (v_h < 0.5) {
						v_o1 = (v_o1 + (v_x * v_am));
					} else {
						v_o2 = (v_o2 + (v_x * v_am));
					}
				}
			}
		}
		m_hs = (m_hs + 1.0);
		v_o1 = ((v_o1 * m_gn) * m_dk);
		v_o2 = ((v_o2 * m_gn) * m_dk);
		v_out1 = ((v_o1 > 0.7) ? (0.7 + (0.3 * gen::tanh(((v_o1 - 0.7) / 0.3)))) : ((v_o1 < (-0.7)) ? ((-0.7) + (0.3 * gen::tanh(((v_o1 + 0.7) / 0.3)))) : v_o1));
		v_out2 = ((v_o2 > 0.7) ? (0.7 + (0.3 * gen::tanh(((v_o2 - 0.7) / 0.3)))) : ((v_o2 < (-0.7)) ? ((-0.7) + (0.3 * gen::tanh(((v_o2 + 0.7) / 0.3)))) : v_o2));
		v_out3 = v_ox;
		v_out4 = v_oy;
		v_out5 = ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_lv, 3.0) > 0.0) ? m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_lv, 13.0) : m_srd);
		v_out6 = m_ro;
		v_out7 = ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_lv, 3.0) > 0.0) ? m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_lv, 14.0) : m_smr);
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6; out[6] = v_out7;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_tune = 0.0;
	double m_sfa = 0.0;
	double m_sfb = 1.0;
	double m_mor = 0.3;
	double m_det = 1.0;
	double m_wrp = 0.2;
	double m_smo = 0.1;
	double m_sid = 5.0;
	double m_sta = 0.35;
	double m_rad = 0.42;
	double m_cx = (-0.12);
	double m_cy = 0.08;
	double m_pet = 0.0;
	double m_stc = 0.0;
	double m_rot = 0.1;
	double m_shr = 0.0;
	double m_wid = 0.4;
	double m_mmd = 1.0;
	double m_syn = 0.0;
	double m_rat = 0.08;
	double m_dvb = 4.0;
	double m_mxy = 0.3;
	double m_mra = 0.0;
	double m_mmo = 0.2;
	double m_eat = 0.02;
	double m_edc = 1.2;
	double m_era = 0.35;
	double m_emo = 0.0;
	double m_fty = 0.0;
	double m_cut = 4000.0;
	double m_res = 0.2;
	double m_fen = 0.25;
	double m_fky = 0.5;
	double m_att = 0.008;
	double m_dca = 0.6;
	double m_sus = 0.6;
	double m_rel = 0.9;
	double m_gli = 0.0;
	double m_lev = (-6.0);
	double m_frz = 0.0;
	double m_nv = 8.0;
	double m_eco = 0.0;
	double m_bend = 0.0;
	double m_bps = 2.0;
	double m_bt = 0.0;
	double m_play = 0.0;
	double m_cn = 0.0;
	double m_hs = 0.0;
	double m_si = 0.0;
	double m_svm = 0.0;
	double m_spd = 6.3;
	double m_bk = 0.0;
	double m_cxs = 0.0;
	double m_cys = 0.0;
	double m_lx = 1.0;
	double m_ly = 0.0;
	double m_ro = 0.0;
	double m_mp = 0.0;
	double m_mq = 1.0;
	double m_bto = 0.0;
	double m_w1 = 0.0;
	double m_w2 = 0.0;
	double m_w3 = 0.0;
	double m_w4 = 0.0;
	double m_z1 = 0.0;
	double m_z2 = 0.0;
	double m_z3 = 0.0;
	double m_z4 = 0.0;
	double m_m1 = 0.0;
	double m_m2 = 0.0;
	double m_m3 = 0.0;
	double m_m4 = 0.0;
	double m_ss = 5.0;
	double m_sr1 = 0.35;
	double m_pe = 0.0;
	double m_sc = 0.0;
	double m_sk = 0.0;
	double m_sx = 0.0;
	double m_sy = 0.0;
	double m_sd = 1.0;
	double m_sw = 0.0;
	double m_srd = 0.42;
	double m_smr = 0.3;
	double m_swd = 0.4;
	double m_gn = 0.0;
	double m_cua = (-1.0);
	double m_cub = (-1.0);
	double m_ecu = 0.0;
	double m_dk = 0.0;
	double m_ser = 0.0;
	double m_lastp = 60.0;
	double m_first = 1.0;
	double m_lv = 0.0;
	gen::Data<1025, 4> m_sh;
	gen::Data<8, 18> m_vo;
	gen::Data<8, 16> m_st;
	gen::Buffer m_ter;
};
