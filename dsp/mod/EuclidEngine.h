// Generato da tools/genexpr2cpp.js a partire da euclid.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class EuclidEngine
{
public:
	enum Param { p_d1, p_d2, p_d3, p_d4, p_n1, p_n2, p_n3, p_n4, p_k1, p_k2, p_k3, p_k4, p_r1, p_r2, p_r3, p_r4, p_c1, p_c2, p_c3, p_c4, p_s1, p_s2, p_s3, p_s4, p_a1, p_a2, p_a3, p_a4, p_l1, p_l2, p_l3, p_l4, p_m1, p_m2, p_m3, p_m4, p_rst, p_swg, p_smo, p_lnk, p_frz, p_rsc, p_bt, p_bs, p_bpb, p_bps, p_play, numParams };
	static constexpr int numIns = 1, numOuts = 8;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_d1: m_d1 = gen::clamp(v, -1e30, 1e30); break;
			case p_d2: m_d2 = gen::clamp(v, -1e30, 1e30); break;
			case p_d3: m_d3 = gen::clamp(v, -1e30, 1e30); break;
			case p_d4: m_d4 = gen::clamp(v, -1e30, 1e30); break;
			case p_n1: m_n1 = gen::clamp(v, -1e30, 1e30); break;
			case p_n2: m_n2 = gen::clamp(v, -1e30, 1e30); break;
			case p_n3: m_n3 = gen::clamp(v, -1e30, 1e30); break;
			case p_n4: m_n4 = gen::clamp(v, -1e30, 1e30); break;
			case p_k1: m_k1 = gen::clamp(v, -1e30, 1e30); break;
			case p_k2: m_k2 = gen::clamp(v, -1e30, 1e30); break;
			case p_k3: m_k3 = gen::clamp(v, -1e30, 1e30); break;
			case p_k4: m_k4 = gen::clamp(v, -1e30, 1e30); break;
			case p_r1: m_r1 = gen::clamp(v, -1e30, 1e30); break;
			case p_r2: m_r2 = gen::clamp(v, -1e30, 1e30); break;
			case p_r3: m_r3 = gen::clamp(v, -1e30, 1e30); break;
			case p_r4: m_r4 = gen::clamp(v, -1e30, 1e30); break;
			case p_c1: m_c1 = gen::clamp(v, -1e30, 1e30); break;
			case p_c2: m_c2 = gen::clamp(v, -1e30, 1e30); break;
			case p_c3: m_c3 = gen::clamp(v, -1e30, 1e30); break;
			case p_c4: m_c4 = gen::clamp(v, -1e30, 1e30); break;
			case p_s1: m_s1 = gen::clamp(v, -1e30, 1e30); break;
			case p_s2: m_s2 = gen::clamp(v, -1e30, 1e30); break;
			case p_s3: m_s3 = gen::clamp(v, -1e30, 1e30); break;
			case p_s4: m_s4 = gen::clamp(v, -1e30, 1e30); break;
			case p_a1: m_a1 = gen::clamp(v, -1e30, 1e30); break;
			case p_a2: m_a2 = gen::clamp(v, -1e30, 1e30); break;
			case p_a3: m_a3 = gen::clamp(v, -1e30, 1e30); break;
			case p_a4: m_a4 = gen::clamp(v, -1e30, 1e30); break;
			case p_l1: m_l1 = gen::clamp(v, -1e30, 1e30); break;
			case p_l2: m_l2 = gen::clamp(v, -1e30, 1e30); break;
			case p_l3: m_l3 = gen::clamp(v, -1e30, 1e30); break;
			case p_l4: m_l4 = gen::clamp(v, -1e30, 1e30); break;
			case p_m1: m_m1 = gen::clamp(v, -1e30, 1e30); break;
			case p_m2: m_m2 = gen::clamp(v, -1e30, 1e30); break;
			case p_m3: m_m3 = gen::clamp(v, -1e30, 1e30); break;
			case p_m4: m_m4 = gen::clamp(v, -1e30, 1e30); break;
			case p_rst: m_rst = gen::clamp(v, -1e30, 1e30); break;
			case p_swg: m_swg = gen::clamp(v, -1e30, 1e30); break;
			case p_smo: m_smo = gen::clamp(v, -1e30, 1e30); break;
			case p_lnk: m_lnk = gen::clamp(v, -1e30, 1e30); break;
			case p_frz: m_frz = gen::clamp(v, -1e30, 1e30); break;
			case p_rsc: m_rsc = gen::clamp(v, -1e30, 1e30); break;
			case p_bt: m_bt = gen::clamp(v, -1e30, 1e30); break;
			case p_bs: m_bs = gen::clamp(v, -1e30, 1e30); break;
			case p_bpb: m_bpb = gen::clamp(v, -1e30, 1e30); break;
			case p_bps: m_bps = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ct = 0.0;
		m_pos = 0.0;
		m_cor = 0.0;
		m_bto = 0.0;
		m_ply = 0.0;
		m_gpr = 0.0;
		m_gag = 100000.0;
		m_org = 0.0;
		m_rso = 0.0;
		m_sc = 1.0;
		m_lka = 48000.0;
		m_lkn = 0.0;
		m_pa.clear();
		m_st.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0, v_out7 = 0.0, v_out8 = 0.0;
		double v_inc = 0.0, v_gat = 0.0, v_ris = 0.0, v_jmp = 0.0, v_fst = 0.0, v_act = 0.0, v_er = 0.0, v_sl = 0.0, v_og = 0.0, v_ps = 0.0;
		double v_sg = 0.0, v_h0 = 0.0, v_h1 = 0.0, v_i = 0.0, v_d = 0.0, v_n = 0.0, v_k = 0.0, v_r = 0.0, v_sh = 0.0, v_pr = 0.0;
		double v_b2 = 0.0, v_od = 0.0, v_ix = 0.0, v_lk = 0.0, v_ok = 0.0, v_j = 0.0, v_lat = 0.0, v_sd = 0.0, v_di = 0.0, v_rk = 0.0;
		double v_f0 = 0.0, v_kk = 0.0, v_fd = 0.0, v_q = 0.0, v_rm = 0.0, v_ag = 0.0, v_le = 0.0, v_at = 0.0, v_x = 0.0, v_dn = 0.0;
		if (m_ct < 0.5) {
			m_pa.poke(m_d1, 0.0, 0.0);
			m_pa.poke(m_d2, 1.0, 0.0);
			m_pa.poke(m_d3, 2.0, 0.0);
			m_pa.poke(m_d4, 3.0, 0.0);
			m_pa.poke(m_n1, 0.0, 1.0);
			m_pa.poke(m_n2, 1.0, 1.0);
			m_pa.poke(m_n3, 2.0, 1.0);
			m_pa.poke(m_n4, 3.0, 1.0);
			m_pa.poke(gen::min(m_k1, m_n1), 0.0, 2.0);
			m_pa.poke(gen::min(m_k2, m_n2), 1.0, 2.0);
			m_pa.poke(gen::min(m_k3, m_n3), 2.0, 2.0);
			m_pa.poke(gen::min(m_k4, m_n4), 3.0, 2.0);
			m_pa.poke(m_r1, 0.0, 3.0);
			m_pa.poke(m_r2, 1.0, 3.0);
			m_pa.poke(m_r3, 2.0, 3.0);
			m_pa.poke(m_r4, 3.0, 3.0);
			m_pa.poke(m_c1, 0.0, 4.0);
			m_pa.poke(m_c2, 1.0, 4.0);
			m_pa.poke(m_c3, 2.0, 4.0);
			m_pa.poke(m_c4, 3.0, 4.0);
			m_pa.poke(m_s1, 0.0, 5.0);
			m_pa.poke(m_s2, 1.0, 5.0);
			m_pa.poke(m_s3, 2.0, 5.0);
			m_pa.poke(m_s4, 3.0, 5.0);
			m_pa.poke(m_a1, 0.0, 6.0);
			m_pa.poke(m_a2, 1.0, 6.0);
			m_pa.poke(m_a3, 2.0, 6.0);
			m_pa.poke(m_a4, 3.0, 6.0);
			m_pa.poke(m_l1, 0.0, 7.0);
			m_pa.poke(m_l2, 1.0, 7.0);
			m_pa.poke(m_l3, 2.0, 7.0);
			m_pa.poke(m_l4, 3.0, 7.0);
			m_pa.poke(m_m1, 0.0, 8.0);
			m_pa.poke(m_m2, 1.0, 8.0);
			m_pa.poke(m_m3, 2.0, 8.0);
			m_pa.poke(m_m4, 3.0, 8.0);
			m_sc = (1.0 - gen::exp(gen::div((-1.0), (gen::max((m_smo * 0.001), 0.0005) * sr))));
		}
		m_ct = ((m_ct >= 1.0) ? 0.0 : (m_ct + 1.0));
		v_inc = gen::div(m_bps, sr);
		v_gat = ((v_in1 > 0.5) ? 1.0 : 0.0);
		v_ris = (((v_gat > m_gpr) && (m_gag > (0.01 * sr))) ? 1.0 : 0.0);
		m_gag = ((v_ris != 0.0) ? 0.0 : gen::min((m_gag + 1.0), 1000000.0));
		v_jmp = 0.0;
		v_fst = 0.0;
		v_act = (((m_play > 0.5) || ((m_rst == 1.0) && (v_gat > 0.5))) ? 1.0 : 0.0);
		if (m_play > 0.5) {
			if (m_ply < 0.5) {
				m_pos = m_bt;
				m_org = 0.0;
				v_fst = 1.0;
				m_cor = 0.0;
				v_jmp = 1.0;
			} else if (m_bt != m_bto) {
				v_er = (m_bt - m_pos);
				if (gen::abs(v_er) > (0.06 * m_bps)) {
					m_pos = m_bt;
					m_cor = 0.0;
					v_jmp = 1.0;
				} else {
					m_cor = (v_er * 0.3);
				}
			}
		}
		if ((v_act != 0.0) && (v_jmp < 0.5)) {
			v_sl = gen::clamp(m_cor, ((-0.3) * v_inc), (0.3 * v_inc));
			m_pos = ((m_pos + v_inc) + v_sl);
			m_cor = (m_cor - v_sl);
		}
		m_bto = m_bt;
		m_ply = m_play;
		m_gpr = v_gat;
		if ((m_rst == 1.0) && (v_ris != 0.0)) {
			m_org = m_pos;
			v_jmp = 0.0;
			v_fst = 1.0;
		}
		if (m_rsc != m_rso) {
			m_org = ((m_rst == 1.0) ? m_pos : (gen::floor(((m_pos * 4.0) + 0.5)) * 0.25));
		}
		m_rso = m_rsc;
		v_og = m_org;
		if (m_rst == 0.0) {
			v_og = m_bs;
			if (((m_pos + 0.0000001) - m_bs) >= m_bpb) {
				v_og = (m_bs + m_bpb);
			}
			if (m_org > v_og) {
				v_og = m_org;
			}
		}
		v_ps = (m_pos - v_og);
		if (((m_rst == 0.0) && (v_ps < 0.0)) && (v_ps > (-0.1))) {
			v_ps = 0.0;
		}
		v_sg = (1.0 + ((m_swg * 0.01) / 3.0));
		v_h0 = 0.0;
		v_h1 = 0.0;
		for (v_i = 0.0; (v_i < 4.0); v_i = (v_i + 1.0)) {
			v_d = m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0);
			v_n = m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 1.0);
			v_k = m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 2.0);
			v_r = m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 3.0);
			v_sh = m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 5.0);
			v_pr = gen::div((v_ps + 0.0000001), v_d);
			v_b2 = (gen::floor((v_pr * 0.5)) * 2.0);
			v_od = (((v_pr - v_b2) >= v_sg) ? 1.0 : 0.0);
			v_ix = (v_b2 + v_od);
			v_lk = (((v_i == 3.0) && (m_lnk > 0.5)) ? 1.0 : 0.0);
			v_ok = 0.0;
			v_j = 0.0;
			m_st.poke(gen::min((m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 11.0) + 1.0), 10000000.0), v_i, 11.0);
			if (v_lk != 0.0) {
				if (m_lnk == 1.0) {
					v_ok = (((v_h0 > 0.5) || (v_h1 > 0.5)) ? 1.0 : 0.0);
				} else if (m_lnk == 2.0) {
					v_ok = (((v_h0 > 0.5) && (v_h1 < 0.5)) ? 1.0 : 0.0);
				} else {
					v_ok = (((v_h0 > 0.5) && (v_h1 > 0.5)) ? 1.0 : 0.0);
				}
				v_ok = (((v_ok != 0.0) && (((rng.noise() * 50.0) + 50.0) < m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 4.0))) ? 1.0 : 0.0);
				v_j = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 8.0);
				v_d = m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 0.0);
				if ((v_j == 0.0) && (m_st.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 11.0) == 0.0)) {
					m_lkn = 0.0;
				}
				m_st.poke(v_j, 3.0, 8.0);
				m_st.poke((-1000000.0), 3.0, 0.0);
			}
			if (((v_lk < 0.5) && (v_act != 0.0)) && (((v_fst > 0.5) || (v_ix != m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0))) || (v_og != m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 9.0)))) {
				v_j = f_md(v_ix, v_n);
				v_ok = (((f_hit(v_n, v_k, v_r, v_j) != 0.0) && (((rng.noise() * 50.0) + 50.0) < m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 4.0))) ? 1.0 : 0.0);
				if (v_jmp > 0.5) {
					v_lat = gen::div((v_ps - ((v_b2 + (v_od * v_sg)) * v_d)), m_bps);
					if ((v_lat > 0.05) || ((m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 11.0) < (0.04 * sr)) && (m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 13.0) > 0.5))) {
						v_ok = 0.0;
					}
				}
				m_st.poke(v_ix, v_i, 0.0);
				m_st.poke(v_og, v_i, 9.0);
				m_st.poke(v_j, v_i, 8.0);
				m_st.poke(0.0, v_i, 11.0);
				m_st.poke(v_ok, v_i, 13.0);
			}
			if (v_i == 0.0) {
				v_h0 = v_ok;
			}
			if (v_i == 1.0) {
				v_h1 = v_ok;
			}
			if (v_i == 3.0) {
				m_lka = gen::min((m_lka + 1.0), 10000000.0);
			}
			if (v_ok != 0.0) {
				m_st.poke(m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 2.0), v_i, 3.0);
				m_st.poke(0.0, v_i, 1.0);
				m_st.poke(1.0, v_i, 10.0);
				v_sd = (gen::div(v_d, m_bps) * sr);
				m_st.poke(gen::max(((m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 7.0) * 0.01) * v_sd), 1.0), v_i, 6.0);
				m_st.poke(gen::max(((m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 6.0) * 0.001) * sr), 1.0), v_i, 7.0);
				v_di = 0.0;
				v_rk = 0.0;
				v_f0 = 0.0;
				v_kk = v_k;
				if (v_lk != 0.0) {
					v_di = gen::min(m_lka, (4.0 * sr));
					m_lka = 0.0;
					v_rk = m_lkn;
					m_lkn = (m_lkn + 1.0);
					v_kk = ((m_lnk == 1.0) ? (m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 2.0) + m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 2.0)) : m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 2.0));
				} else {
					v_fd = 0.0;
					for (v_q = 1.0; (v_q <= v_n); v_q = (v_q + 1.0)) {
						if ((v_fd < 0.5) && (f_hit(v_n, v_k, v_r, (v_j + v_q)) != 0.0)) {
							v_di = (v_q * v_d);
							v_fd = 1.0;
						}
					}
					for (v_q = 0.0; (v_q < v_j); v_q = (v_q + 1.0)) {
						v_rk = (v_rk + f_hit(v_n, v_k, v_r, v_q));
					}
					v_rm = (m_bpb - v_ps);
					if (((m_rst == 0.0) && (v_di > (v_rm + 0.001))) && (v_rm > 0.0)) {
						v_fd = 0.0;
						for (v_q = 0.0; (v_q < v_n); v_q = (v_q + 1.0)) {
							if ((v_fd < 0.5) && (f_hit(v_n, v_k, v_r, v_q) != 0.0)) {
								v_f0 = v_q;
								v_fd = 1.0;
							}
						}
						v_di = (v_rm + (v_f0 * v_d));
					}
					v_di = (gen::div(v_di, m_bps) * sr);
				}
				m_st.poke(gen::max(v_di, 1.0), v_i, 5.0);
				m_st.poke(((v_sh == 4.0) ? ((v_kk > 1.0) ? gen::min(gen::div(v_rk, (v_kk - 1.0)), 1.0) : 1.0) : ((rng.noise() * 0.5) + 0.5)), v_i, 4.0);
			}
			v_ag = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 1.0);
			m_st.poke(gen::min((v_ag + 1.0), 100000000.0), v_i, 1.0);
			v_le = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 6.0);
			v_at = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 7.0);
			v_x = 0.0;
			if (m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 10.0) > 0.5) {
				if (v_sh == 0.0) {
					v_x = ((v_ag < gen::max(v_le, v_at)) ? 1.0 : 0.0);
				} else if (v_sh == 1.0) {
					v_x = ((v_ag < v_at) ? 1.0 : gen::max(((gen::exp(gen::div(((-5.0) * (v_ag - v_at)), v_le)) - 0.0067) / 0.9933), 0.0));
				} else if (v_sh == 2.0) {
					v_dn = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 5.0);
					v_x = ((v_ag > ((v_dn * 1.02) + (0.005 * sr))) ? 0.0 : gen::min(gen::div(v_ag, (v_dn * gen::min((m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 7.0) * 0.01), 1.0))), 1.0));
				} else {
					v_x = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 4.0);
				}
				v_x = (v_x + ((m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 3.0) - v_x) * (1.0 - gen::min(gen::div(v_ag, v_at), 1.0))));
			}
			m_st.poke(v_x, v_i, 2.0);
			if (m_frz < 0.5) {
				m_st.poke((m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 12.0) + (((v_x * m_pa.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 8.0)) - m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 12.0)) * m_sc)), v_i, 12.0);
			}
		}
		v_out1 = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 12.0);
		v_out2 = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 12.0);
		v_out3 = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(2.0, 12.0);
		v_out4 = m_st.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 12.0);
		v_out5 = ((m_st.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 10.0) > 0.5) ? m_st.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 8.0) : (-1.0));
		v_out6 = ((m_st.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 10.0) > 0.5) ? m_st.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 8.0) : (-1.0));
		v_out7 = ((m_st.peek<gen::Interp::None, gen::Bound::Ignore>(2.0, 10.0) > 0.5) ? m_st.peek<gen::Interp::None, gen::Bound::Ignore>(2.0, 8.0) : (-1.0));
		v_out8 = ((m_st.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 10.0) > 0.5) ? m_st.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 8.0) : (-1.0));
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6; out[6] = v_out7; out[7] = v_out8;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_md(double v_x, double v_n) noexcept
	{
		return (v_x - (gen::floor(gen::div(v_x, v_n)) * v_n));
	}
	double f_hit(double v_n, double v_k, double v_r, double v_j) noexcept
	{
		double v_a = 0.0;
		v_a = f_md((v_j - v_r), v_n);
		return ((f_md((v_a * v_k), v_n) < v_k) ? 1.0 : 0.0);
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_d1 = 0.25;
	double m_d2 = 0.25;
	double m_d3 = 0.5;
	double m_d4 = 0.3333333;
	double m_n1 = 16.0;
	double m_n2 = 12.0;
	double m_n3 = 8.0;
	double m_n4 = 13.0;
	double m_k1 = 5.0;
	double m_k2 = 7.0;
	double m_k3 = 3.0;
	double m_k4 = 4.0;
	double m_r1 = 0.0;
	double m_r2 = 2.0;
	double m_r3 = 1.0;
	double m_r4 = 0.0;
	double m_c1 = 100.0;
	double m_c2 = 100.0;
	double m_c3 = 100.0;
	double m_c4 = 100.0;
	double m_s1 = 0.0;
	double m_s2 = 1.0;
	double m_s3 = 2.0;
	double m_s4 = 3.0;
	double m_a1 = 0.0;
	double m_a2 = 2.0;
	double m_a3 = 0.0;
	double m_a4 = 30.0;
	double m_l1 = 50.0;
	double m_l2 = 150.0;
	double m_l3 = 100.0;
	double m_l4 = 100.0;
	double m_m1 = 1.0;
	double m_m2 = 1.0;
	double m_m3 = 1.0;
	double m_m4 = 1.0;
	double m_rst = 0.0;
	double m_swg = 0.0;
	double m_smo = 0.0;
	double m_lnk = 0.0;
	double m_frz = 0.0;
	double m_rsc = 0.0;
	double m_bt = 0.0;
	double m_bs = 0.0;
	double m_bpb = 4.0;
	double m_bps = 2.0;
	double m_play = 0.0;
	double m_ct = 0.0;
	double m_pos = 0.0;
	double m_cor = 0.0;
	double m_bto = 0.0;
	double m_ply = 0.0;
	double m_gpr = 0.0;
	double m_gag = 100000.0;
	double m_org = 0.0;
	double m_rso = 0.0;
	double m_sc = 1.0;
	double m_lka = 48000.0;
	double m_lkn = 0.0;
	gen::Data<4, 9> m_pa;
	gen::Data<4, 15> m_st;
};
