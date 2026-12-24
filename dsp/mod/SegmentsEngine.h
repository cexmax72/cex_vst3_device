// Generato da tools/genexpr2cpp.js a partire da segments.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class SegmentsEngine
{
public:
	enum Param { p_len, p_sync, p_ratioi, p_t1, p_t2, p_t3, p_t4, p_t5, p_t6, p_l1, p_l2, p_l3, p_l4, p_l5, p_l6, p_m1, p_m2, p_m3, p_m4, p_m5, p_m6, p_a1, p_a2, p_a3, p_a4, p_a5, p_a6, p_free, p_src, numParams };
	static constexpr int numIns = 3, numOuts = 4;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_len: m_len = gen::clamp(v, 1.0, 6.0); break;
			case p_sync: m_sync = gen::clamp(v, 0.0, 1.0); break;
			case p_ratioi: m_ratioi = gen::clamp(v, 0.0, 9.0); break;
			case p_t1: m_t1 = gen::clamp(v, 0.0, 2.0); break;
			case p_t2: m_t2 = gen::clamp(v, 0.0, 2.0); break;
			case p_t3: m_t3 = gen::clamp(v, 0.0, 2.0); break;
			case p_t4: m_t4 = gen::clamp(v, 0.0, 2.0); break;
			case p_t5: m_t5 = gen::clamp(v, 0.0, 2.0); break;
			case p_t6: m_t6 = gen::clamp(v, 0.0, 2.0); break;
			case p_l1: m_l1 = gen::clamp(v, 0.0, 1.0); break;
			case p_l2: m_l2 = gen::clamp(v, 0.0, 1.0); break;
			case p_l3: m_l3 = gen::clamp(v, 0.0, 1.0); break;
			case p_l4: m_l4 = gen::clamp(v, 0.0, 1.0); break;
			case p_l5: m_l5 = gen::clamp(v, 0.0, 1.0); break;
			case p_l6: m_l6 = gen::clamp(v, 0.0, 1.0); break;
			case p_m1: m_m1 = gen::clamp(v, 0.0, 1.0); break;
			case p_m2: m_m2 = gen::clamp(v, 0.0, 1.0); break;
			case p_m3: m_m3 = gen::clamp(v, 0.0, 1.0); break;
			case p_m4: m_m4 = gen::clamp(v, 0.0, 1.0); break;
			case p_m5: m_m5 = gen::clamp(v, 0.0, 1.0); break;
			case p_m6: m_m6 = gen::clamp(v, 0.0, 1.0); break;
			case p_a1: m_a1 = gen::clamp(v, 0.0, 1.0); break;
			case p_a2: m_a2 = gen::clamp(v, 0.0, 1.0); break;
			case p_a3: m_a3 = gen::clamp(v, 0.0, 1.0); break;
			case p_a4: m_a4 = gen::clamp(v, 0.0, 1.0); break;
			case p_a5: m_a5 = gen::clamp(v, 0.0, 1.0); break;
			case p_a6: m_a6 = gen::clamp(v, 0.0, 1.0); break;
			case p_free: m_free = gen::clamp(v, 0.0, 1.0); break;
			case p_src: m_src = gen::clamp(v, 0.0, 2.0); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_lastcfg = (-1.0);
		m_ctl = 0.0;
		m_nh = 4.0;
		m_sqh = 0.0;
		m_active = 6.0;
		m_sphase = 0.0;
		m_start = 0.0;
		m_value = 0.0;
		m_lp = 0.0;
		m_lastgate = 0.0;
		m_bcount = 0.0;
		m_lastb = 0.0;
		m_sreset = 0.0;
		m_inhibit = 0.0;
		m_udc = 0.0;
		m_seqmode = 0.0;
		m_firsts = 1.0;
		m_lasts = 1.0;
		m_s_ph = 0.0;
		m_s_val = 0.0;
		m_s_lp = 0.0;
		m_s_seg = 1.0;
		m_s_cnt = 0.0;
		m_s_per = 24000.0;
		m_s_gc = 0.0;
		m_s_acc = 1.0;
		m_s_rdel = 0.0;
		m_s_shd = 0.0;
		m_s_rv = 0.5;
		m_s_dph = 0.0;
		m_s_dw = 0.0;
		m_s_aux = 0.0;
		m_s_din = 0.0;
		m_par.clear();
		m_seg.clear();
		m_cpl.clear();
		m_dl.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0;
		double v_b = 0.0, v_running = 0.0, v_ri = 0.0, v_r = 0.0, v_sph = 0.0, v_sg = 0.0, v_gt = 0.0, v_rising = 0.0, v_falling = 0.0, v_changed = 0.0;
		double v_n = 0.0, v_last = 0.0, v_cfg = 0.0, v_i = 0.0, v_tci = 0.0, v_lci = 0.0, v_ty0 = 0.0, v_l0 = 0.0, v_sq = 0.0, v_tsi = 0.0;
		double v_ls = 0.0, v_le = 0.0, v_hasstep = 0.0, v_firstramp = 0.0, v_ti = 0.0, v_lpi = 0.0, v_stepinloop = 0.0, v_tpi = 0.0, v_mi = 0.0, v_ai = 0.0;
		double v_tnext = 0.0, v_mnext = 0.0, v_stk = 0.0, v_hast = 0.0, v_tv = 0.0, v_cu = 0.0, v_po = 0.0, v_en = 0.0, v_phk = 0.0, v_ic = 0.0;
		double v_ifa = 0.0, v_iri = 0.0, v_follow = 0.0, v_ns = 0.0, v_found = 0.0, v_k = 0.0, v_le_end = 0.0, v_fs = 0.0, v_lsq = 0.0, v_stepout = 0.0;
		double v_fr = 0.0, v_srise = 0.0, v_sgate = 0.0, v_mm = 0.0, v_aa = 0.0, v_lp0 = 0.0, v_ty = 0.0, v_sc = 0.0, v_srcv = 0.0, v_sph1 = 0.0;
		double v_fq = 0.0, v_ri2 = 0.0, v_rr = 0.0, v_qq = 0.0, v_take = 0.0, v_dt = 0.0, v_ck = 0.0, v_rp = 0.0, v_r0 = 0.0, v_f0 = 0.0;
		double v_v0 = 0.0, v_v1 = 0.0, v_dir = 0.0, v_m0 = 0.0, v_nst = 0.0, v_clockable = 0.0, v_ii = 0.0, v_s = 0.0, v_hts = 0.0, v_tms = 0.0;
		double v_complete = 0.0, v_pu = 0.0, v_ens = 0.0, v_cus = 0.0, v_pos = 0.0, v_gr = 0.0, v_gf = 0.0, v_gc = 0.0, v_go = 0.0, v_eng = 0.0;
		v_b = v_in2;
		if (v_b < (m_lastb - 0.5)) {
			m_bcount = (m_bcount + 1.0);
		}
		v_running = ((gen::abs((v_b - m_lastb)) > 0.0) ? 1.0 : 0.0);
		m_lastb = v_b;
		v_ri = gen::floor((m_ratioi + 0.5));
		v_r = 1.0;
		if (v_ri == 0.0) {
			v_r = 0.25;
		} else if (v_ri == 1.0) {
			v_r = 0.5;
		} else if (v_ri == 2.0) {
			v_r = 1.0;
		} else if (v_ri == 3.0) {
			v_r = 2.0;
		} else if (v_ri == 4.0) {
			v_r = 3.0;
		} else if (v_ri == 5.0) {
			v_r = 4.0;
		} else if (v_ri == 6.0) {
			v_r = 6.0;
		} else if (v_ri == 7.0) {
			v_r = 8.0;
		} else if (v_ri == 8.0) {
			v_r = 12.0;
		} else {
			v_r = 16.0;
		}
		v_sph = gen::wrap(((m_bcount + v_b) * v_r), 0.0, 1.0);
		v_sg = ((((m_sync > 0.5) && (v_running != 0.0)) && (v_sph < 0.5)) ? 1.0 : 0.0);
		v_gt = (((v_in1 > 0.5) || (v_sg != 0.0)) ? 1.0 : 0.0);
		v_rising = (((v_gt != 0.0) && (!(m_lastgate != 0.0))) ? 1.0 : 0.0);
		v_falling = (((!(v_gt != 0.0)) && (m_lastgate != 0.0)) ? 1.0 : 0.0);
		m_lastgate = v_gt;
		v_changed = 0.0;
		if (m_ctl <= 0.0) {
			m_ctl = 2.0;
			m_par.poke(m_t1, 0.0, 0.0);
			m_par.poke(m_l1, 0.0, 1.0);
			m_par.poke(m_m1, 0.0, 2.0);
			m_par.poke(m_a1, 0.0, 3.0);
			m_par.poke(m_t2, 1.0, 0.0);
			m_par.poke(m_l2, 1.0, 1.0);
			m_par.poke(m_m2, 1.0, 2.0);
			m_par.poke(m_a2, 1.0, 3.0);
			m_par.poke(m_t3, 2.0, 0.0);
			m_par.poke(m_l3, 2.0, 1.0);
			m_par.poke(m_m3, 2.0, 2.0);
			m_par.poke(m_a3, 2.0, 3.0);
			m_par.poke(m_t4, 3.0, 0.0);
			m_par.poke(m_l4, 3.0, 1.0);
			m_par.poke(m_m4, 3.0, 2.0);
			m_par.poke(m_a4, 3.0, 3.0);
			m_par.poke(m_t5, 4.0, 0.0);
			m_par.poke(m_l5, 4.0, 1.0);
			m_par.poke(m_m5, 4.0, 2.0);
			m_par.poke(m_a5, 4.0, 3.0);
			m_par.poke(m_t6, 5.0, 0.0);
			m_par.poke(m_l6, 5.0, 1.0);
			m_par.poke(m_m6, 5.0, 2.0);
			m_par.poke(m_a6, 5.0, 3.0);
			v_n = gen::clamp(gen::floor((m_len + 0.5)), 1.0, 6.0);
			v_last = (v_n - 1.0);
			v_cfg = v_n;
			for (v_i = 0.0; (v_i < 6.0); v_i = (v_i + 1.0)) {
				v_tci = gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + 0.5));
				v_lci = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 1.0) > 0.5) ? 1.0 : 0.0);
				v_cfg = (((v_cfg * 6.0) + (v_tci * 2.0)) + v_lci);
			}
			v_changed = ((v_cfg != m_lastcfg) ? 1.0 : 0.0);
			m_lastcfg = v_cfg;
			v_ty0 = gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 0.0) + 0.5));
			v_l0 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 1.0);
			v_sq = ((((v_ty0 != 1.0) ? 1.0 : 0.0) * ((v_l0 < 0.5) ? 1.0 : 0.0)) * ((v_n >= 3.0) ? 1.0 : 0.0));
			for (v_i = 1.0; (v_i < v_n); v_i = (v_i + 1.0)) {
				v_tsi = gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + 0.5));
				v_sq = (v_sq * ((v_tsi == 1.0) ? 1.0 : 0.0));
			}
			v_ls = (-1.0);
			v_le = (-1.0);
			v_hasstep = 0.0;
			v_firstramp = (-1.0);
			for (v_i = 0.0; (v_i < v_n); v_i = (v_i + 1.0)) {
				v_ti = gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + 0.5));
				v_hasstep = (((v_hasstep != 0.0) || (v_ti == 1.0)) ? 1.0 : 0.0);
				v_lpi = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 1.0);
				if (v_lpi > 0.5) {
					if (v_ls == (-1.0)) {
						v_ls = v_i;
					}
					v_le = v_i;
				}
				if ((v_ti == 0.0) && (v_firstramp == (-1.0))) {
					v_firstramp = v_i;
				}
			}
			v_stepinloop = 0.0;
			if (v_ls != (-1.0)) {
				for (v_i = v_ls; (v_i <= v_le); v_i = (v_i + 1.0)) {
					v_tpi = gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + 0.5));
					if (v_tpi == 1.0) {
						v_stepinloop = 1.0;
					}
				}
			}
			for (v_i = 0.0; (v_i < v_n); v_i = (v_i + 1.0)) {
				v_ti = gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + 0.5));
				v_mi = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 2.0);
				v_ai = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 3.0);
				v_tnext = gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(gen::min((v_i + 1.0), 5.0), 0.0) + 0.5));
				v_mnext = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(gen::min((v_i + 1.0), 5.0), 2.0);
				v_stk = 0.0;
				v_hast = 0.0;
				v_tv = 0.0;
				v_cu = 0.5;
				v_po = 0.0;
				v_en = 0.0;
				v_phk = 0.0;
				if (v_ti == 0.0) {
					v_stk = ((v_n == 1.0) ? 1.0 : 0.0);
					v_hast = 1.0;
					v_tv = v_mi;
					v_cu = v_ai;
					v_po = 0.0;
					v_phk = 0.0;
					if (v_i == v_last) {
						v_en = 0.0;
					} else if (v_tnext != 0.0) {
						v_en = v_mnext;
					} else if (v_i == v_firstramp) {
						v_en = 1.0;
					} else {
						v_en = v_ai;
						v_cu = 0.5;
					}
				} else {
					v_stk = 2.0;
					v_en = v_mi;
					v_cu = 0.5;
					if (v_ti == 1.0) {
						v_po = v_ai;
						v_hast = 0.0;
						v_phk = f_pick((((v_i == v_ls) && (v_i == v_le)) ? 1.0 : 0.0), 1.0, 2.0);
					} else {
						v_po = 0.0;
						v_hast = f_pick((((v_i == v_ls) && (v_i == v_le)) ? 1.0 : 0.0), 0.0, 1.0);
						v_tv = v_ai;
						v_phk = 2.0;
					}
				}
				v_ic = f_pick(((v_i == v_le) ? 1.0 : 0.0), v_ls, (v_i + 1.0));
				v_ifa = f_pick(((((v_le == (-1.0)) || (v_le == v_last)) || (v_hasstep != 0.0)) ? 1.0 : 0.0), (-1.0), (v_le + 1.0));
				v_iri = 0.0;
				if (v_hasstep != 0.0) {
					if (((!(v_stepinloop != 0.0)) && (v_i >= v_ls)) && (v_i <= v_le)) {
						v_iri = gen::mod((v_le + 1.0), v_n);
					} else {
						v_follow = ((v_le != (-1.0)) ? 1.0 : 0.0);
						v_ns = v_i;
						v_found = ((gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_ns, 0.0) + 0.5)) == 1.0) ? 1.0 : 0.0);
						for (v_k = 0.0; (v_k < 16.0); v_k = (v_k + 1.0)) {
							if (!(v_found != 0.0)) {
								v_ns = (v_ns + 1.0);
								if ((v_follow != 0.0) && (v_ns == (v_le + 1.0))) {
									v_ns = v_ls;
									v_follow = 0.0;
								}
								if (v_ns >= v_n) {
									v_ns = (v_n - 1.0);
									v_found = 1.0;
								} else {
									v_found = ((gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_ns, 0.0) + 0.5)) == 1.0) ? 1.0 : 0.0);
								}
							}
						}
						v_iri = f_pick(((v_ns == v_le) ? 1.0 : 0.0), v_ls, gen::mod((v_ns + 1.0), v_n));
					}
				}
				m_seg.poke(v_stk, v_i, 0.0);
				m_seg.poke(v_hast, v_i, 1.0);
				m_seg.poke(v_tv, v_i, 2.0);
				m_seg.poke(v_cu, v_i, 3.0);
				m_seg.poke(v_po, v_i, 4.0);
				m_seg.poke(v_en, v_i, 5.0);
				m_seg.poke(v_phk, v_i, 6.0);
				m_seg.poke(v_iri, v_i, 7.0);
				m_seg.poke(v_ifa, v_i, 8.0);
				m_cpl.poke(v_ic, v_i, 0.0);
			}
			v_le_end = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_last, 5.0);
			m_seg.poke(2.0, v_n, 0.0);
			m_seg.poke(1.0, v_n, 1.0);
			m_seg.poke(0.0, v_n, 2.0);
			m_seg.poke(0.5, v_n, 3.0);
			m_seg.poke(0.0, v_n, 4.0);
			m_seg.poke(v_le_end, v_n, 5.0);
			m_seg.poke(0.0, v_n, 6.0);
			m_seg.poke(0.0, v_n, 7.0);
			m_seg.poke((-1.0), v_n, 8.0);
			m_cpl.poke(f_pick(((v_le == v_last) ? 1.0 : 0.0), 0.0, (-1.0)), v_n, 0.0);
			m_nh = v_n;
			m_sqh = v_sq;
		}
		m_ctl = (m_ctl - 1.0);
		v_n = m_nh;
		v_sq = m_sqh;
		if (v_changed != 0.0) {
			m_seqmode = v_sq;
			m_sphase = 0.0;
			if (v_sq != 0.0) {
				v_fs = 0.0;
				v_lsq = 0.0;
				for (v_i = 1.0; (v_i < v_n); v_i = (v_i + 1.0)) {
					v_lpi = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 1.0);
					if (v_lpi > 0.5) {
						if (v_fs == 0.0) {
							v_fs = v_i;
							v_lsq = v_i;
						} else {
							v_lsq = v_i;
						}
					}
				}
				if (v_fs == 0.0) {
					v_fs = 1.0;
					v_lsq = (v_n - 1.0);
				}
				m_firsts = v_fs;
				m_lasts = v_lsq;
				m_active = v_fs;
				m_udc = 0.0;
				m_inhibit = 0.0;
				m_sreset = 0.0;
				m_lp = 0.0;
				m_value = 0.0;
			} else {
				m_active = v_n;
				m_start = m_value;
			}
		}
		v_stepout = 0.0;
		if (v_n == 1.0) {
			v_fr = ((m_free > 0.5) ? 1.0 : 0.0);
			v_srise = (((v_rising != 0.0) && (!(v_fr != 0.0))) ? 1.0 : 0.0);
			v_sgate = (((v_gt != 0.0) && (!(v_fr != 0.0))) ? 1.0 : 0.0);
			v_mm = m_m1;
			v_aa = m_a1;
			v_lp0 = ((m_l1 > 0.5) ? 1.0 : 0.0);
			v_ty = gen::floor((m_t1 + 0.5));
			if (v_srise != 0.0) {
				m_s_rv = ((rng.noise() * 0.5) + 0.5);
			}
			v_sc = gen::floor((m_src + 0.5));
			v_srcv = v_mm;
			if (v_sc == 1.0) {
				v_srcv = ((v_fr != 0.0) ? ((rng.noise() * 0.5) + 0.5) : m_s_rv);
			} else if (v_sc == 2.0) {
				v_srcv = gen::clamp(v_in3, 0.0, 1.0);
			}
			v_sph1 = 0.5;
			if ((v_ty == 0.0) && (!(v_lp0 != 0.0))) {
				if (v_fr != 0.0) {
					m_s_lp = 0.0;
					m_s_seg = 1.0;
				} else {
					if (v_srise != 0.0) {
						m_s_ph = 0.0;
						m_s_seg = 0.0;
					}
					m_s_ph = (m_s_ph + f_ratefreq(v_mm));
					if (m_s_ph >= 1.0) {
						m_s_ph = 1.0;
						m_s_seg = 1.0;
					}
					m_s_lp = (1.0 - f_warp(m_s_ph, v_aa));
				}
				v_sph1 = m_s_ph;
			} else if (v_ty == 0.0) {
				if (v_fr != 0.0) {
					v_fq = gen::div((gen::pow(2.0, (gen::clamp((96.0 * (v_mm - 0.5)), (-128.0), 127.0) / 12.0)) * 2.0439497), sr);
					m_s_ph = gen::wrap((m_s_ph + v_fq), 0.0, 1.0);
				} else {
					v_ri2 = gen::clamp(gen::floor(((v_mm * 1.03) * 7.0)), 0.0, 6.0);
					v_rr = 1.0;
					v_qq = 1.0;
					if (v_ri2 == 0.0) {
						v_rr = 0.25;
						v_qq = 4.0;
					} else if (v_ri2 == 1.0) {
						v_rr = (1.0 / 3.0);
						v_qq = 3.0;
					} else if (v_ri2 == 2.0) {
						v_rr = 0.5;
						v_qq = 2.0;
					} else if (v_ri2 == 4.0) {
						v_rr = 2.0;
					} else if (v_ri2 == 5.0) {
						v_rr = 3.0;
					} else if (v_ri2 == 6.0) {
						v_rr = 4.0;
					}
					m_s_cnt = (m_s_cnt + 1.0);
					if (v_srise != 0.0) {
						if (m_s_cnt > 16.0) {
							m_s_per = m_s_cnt;
						}
						m_s_cnt = 0.0;
						m_s_gc = (m_s_gc + 1.0);
						if (m_s_gc >= v_qq) {
							m_s_gc = 0.0;
							m_s_ph = 0.0;
						}
					}
					m_s_ph = gen::wrap((m_s_ph + gen::div(v_rr, gen::max(m_s_per, 1.0))), 0.0, 1.0);
				}
				m_s_lp = f_shapelfo(m_s_ph, v_aa);
				m_s_seg = ((m_s_ph < 0.5) ? 0.0 : 1.0);
				v_sph1 = m_s_ph;
			} else if (v_ty == 1.0) {
				if (v_srise != 0.0) {
					m_s_shd = gen::max(gen::floor((0.002 * sr)), 1.0);
				}
				v_take = (((v_fr != 0.0) || (m_s_shd == 1.0)) ? 1.0 : 0.0);
				m_s_shd = gen::max((m_s_shd - 1.0), 0.0);
				if (v_take != 0.0) {
					m_s_val = v_srcv;
				}
				m_s_lp = (m_s_lp + ((m_s_val - m_s_lp) * f_portacoef(v_aa)));
				m_s_seg = ((v_sgate != 0.0) ? 0.0 : 1.0);
			} else if (v_fr != 0.0) {
				v_dt = ((gen::pow(2.0, ((2.0 * (v_aa - 0.5)) * 3.0)) * 0.5) * sr);
				v_ck = 1.0;
				if (v_dt >= 575.0) {
					v_ck = gen::div(575.0, v_dt);
					v_dt = 575.0;
				}
				m_s_dph = (m_s_dph + v_ck);
				m_s_din = (m_s_din + ((v_srcv - m_s_din) * v_ck));
				if (m_s_dph >= 1.0) {
					m_s_dph = (m_s_dph - 1.0);
					m_s_dw = gen::wrap((m_s_dw + 1.0), 0.0, 576.0);
					m_dl.poke(m_s_din, m_s_dw, 0.0);
				}
				v_rp = (m_s_dw - (v_dt - m_s_dph));
				v_r0 = gen::floor(v_rp);
				v_f0 = (v_rp - v_r0);
				v_v0 = m_dl.peek<gen::Interp::None, gen::Bound::Ignore>(gen::wrap(v_r0, 0.0, 576.0), 0.0);
				v_v1 = m_dl.peek<gen::Interp::None, gen::Bound::Ignore>(gen::wrap((v_r0 + 1.0), 0.0, 576.0), 0.0);
				m_s_lp = (m_s_lp + (((v_v0 + ((v_v1 - v_v0) * v_f0)) - m_s_lp) * v_ck));
				m_s_aux = gen::wrap((m_s_aux + gen::div(1.0, ((gen::pow(2.0, ((2.0 * (v_aa - 0.5)) * 3.0)) * 0.5) * sr))), 0.0, 1.0);
				m_s_seg = ((m_s_aux < 0.5) ? 0.0 : 1.0);
				v_sph1 = m_s_aux;
			} else if (!(v_lp0 != 0.0)) {
				if (v_srise != 0.0) {
					m_s_rdel = ((m_s_seg == 0.0) ? gen::floor(((32.0 * sr) / 31250.0)) : 0.0);
					m_s_ph = 0.0;
					m_s_seg = 0.0;
				}
				if (m_s_rdel > 0.0) {
					m_s_rdel = (m_s_rdel - 1.0);
				}
				m_s_ph = (m_s_ph + f_ratefreq(v_aa));
				if (m_s_ph >= 1.0) {
					m_s_ph = 1.0;
					m_s_seg = 1.0;
				}
				m_s_lp = (((m_s_seg == 0.0) && (m_s_rdel <= 0.0)) ? v_mm : 0.0);
				v_sph1 = m_s_ph;
			} else {
				if (v_srise != 0.0) {
					m_s_acc = ((((rng.noise() * 0.5) + 0.5) < (v_aa * 1.01)) ? 1.0 : 0.0);
				}
				m_s_seg = (((v_sgate != 0.0) && (m_s_acc != 0.0)) ? 0.0 : 1.0);
				m_s_lp = ((m_s_seg == 0.0) ? v_mm : 0.0);
			}
			m_lp = m_s_lp;
			m_sphase = v_sph1;
			m_active = m_s_seg;
		} else if (m_seqmode != 0.0) {
			v_dir = gen::clamp(gen::floor((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 3.0) * 7.0)), 0.0, 6.0);
			v_m0 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 2.0);
			v_nst = ((m_lasts - m_firsts) + 1.0);
			if (v_dir == 6.0) {
				m_sreset = 0.0;
				m_active = (m_firsts + gen::clamp(gen::floor((v_m0 * v_nst)), 0.0, (v_nst - 1.0)));
			} else {
				if ((v_m0 > 0.125) && (!(m_sreset != 0.0))) {
					m_sreset = 1.0;
					m_active = ((v_dir == 1.0) ? m_lasts : m_firsts);
					m_udc = 0.0;
					m_inhibit = gen::floor((0.002 * sr));
				}
				if ((m_sreset != 0.0) && (v_m0 < 0.0625)) {
					m_sreset = 0.0;
				}
			}
			if (m_inhibit > 0.0) {
				m_inhibit = (m_inhibit - 1.0);
			}
			v_clockable = ((((m_inhibit <= 0.0) && (!(m_sreset != 0.0))) && (v_dir != 6.0)) ? 1.0 : 0.0);
			if ((v_rising != 0.0) && (v_clockable != 0.0)) {
				if (v_dir == 0.0) {
					m_active = (m_active + 1.0);
					if (m_active > m_lasts) {
						m_active = m_firsts;
					}
				} else if (v_dir == 1.0) {
					m_active = (m_active - 1.0);
					if (m_active < m_firsts) {
						m_active = m_lasts;
					}
				} else if (v_dir == 2.0) {
					if (v_nst == 1.0) {
						m_active = m_firsts;
					} else {
						m_udc = gen::mod((m_udc + 1.0), (2.0 * (v_nst - 1.0)));
						m_active = (m_firsts + ((m_udc < v_nst) ? m_udc : ((2.0 * (v_nst - 1.0)) - m_udc)));
					}
				} else if (v_dir == 3.0) {
					if (v_nst == 1.0) {
						m_active = m_firsts;
					} else if (v_nst == 2.0) {
						m_udc = gen::mod((m_udc + 1.0), 2.0);
						m_active = (m_firsts + m_udc);
					} else {
						m_udc = gen::mod((m_udc + 1.0), ((4.0 * v_nst) - 8.0));
						v_ii = gen::floor(((m_udc - 1.0) / 2.0));
						m_active = (m_firsts + ((gen::mod(m_udc, 2.0) == 1.0) ? (1.0 + ((v_ii < (v_nst - 1.0)) ? v_ii : ((2.0 * (v_nst - 2.0)) - v_ii))) : 0.0));
					}
				} else if (v_dir == 4.0) {
					m_active = (m_firsts + gen::clamp(gen::floor((((rng.noise() * 0.5) + 0.5) * v_nst)), 0.0, (v_nst - 1.0)));
				} else {
					v_rr = gen::clamp(gen::floor((((rng.noise() * 0.5) + 0.5) * (v_nst - 1.0))), 0.0, gen::max((v_nst - 2.0), 0.0));
					m_active = (m_firsts + gen::mod((((m_active - m_firsts) + v_rr) + 1.0), v_nst));
				}
			}
			m_active = gen::clamp(m_active, 0.0, (v_n - 1.0));
			m_value = m_par.peek<gen::Interp::None, gen::Bound::Ignore>(m_active, 2.0);
			m_lp = (m_lp + ((m_value - m_lp) * f_portacoef(m_par.peek<gen::Interp::None, gen::Bound::Ignore>(m_active, 3.0))));
			m_sphase = 0.0;
		} else {
			v_s = m_active;
			v_hts = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 1.0);
			v_tms = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 2.0);
			if (v_hts > 0.5) {
				m_sphase = (m_sphase + f_ratefreq(v_tms));
			}
			v_complete = ((m_sphase >= 1.0) ? 1.0 : 0.0);
			if (v_complete != 0.0) {
				m_sphase = 1.0;
			}
			v_phk = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 6.0);
			v_pu = ((v_phk == 0.0) ? m_sphase : ((v_phk == 1.0) ? 0.0 : 1.0));
			v_ens = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 5.0);
			v_cus = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 3.0);
			v_pos = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 4.0);
			m_value = (m_start + ((v_ens - m_start) * f_warp(v_pu, v_cus)));
			m_lp = (m_lp + ((m_value - m_lp) * f_portacoef(v_pos)));
			v_gr = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 7.0);
			v_gf = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 8.0);
			v_gc = m_cpl.peek<gen::Interp::None, gen::Bound::Ignore>(v_s, 0.0);
			v_go = (-1.0);
			if (v_rising != 0.0) {
				v_go = v_gr;
			} else if (v_falling != 0.0) {
				v_go = v_gf;
			} else if (v_complete != 0.0) {
				v_go = v_gc;
			}
			if (v_go != (-1.0)) {
				m_sphase = 0.0;
				v_stk = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_go, 0.0);
				v_eng = m_seg.peek<gen::Interp::None, gen::Bound::Ignore>(v_go, 5.0);
				if (v_stk == 1.0) {
					m_start = 1.0;
				} else if (v_stk == 2.0) {
					m_start = v_eng;
				} else {
					m_start = ((v_go == m_active) ? m_start : m_value);
				}
				m_active = v_go;
			}
		}
		v_out1 = m_lp;
		v_out2 = m_sphase;
		v_out3 = ((v_n == 1.0) ? (1.0 - m_active) : ((m_active >= v_n) ? 0.0 : gen::div(m_active, gen::max((v_n - 1.0), 1.0))));
		v_out4 = m_active;
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_ratefreq(double v_rate) noexcept
	{
		double v_r = 0.0, v_at0 = 0.0, v_at1 = 0.0, v_f = 0.0;
		v_r = gen::clamp(v_rate, 0.0, 1.0);
		v_at0 = gen::pow(gen::div(1.0, (0.001 * 31250.0)), (-0.125));
		v_at1 = gen::pow(gen::div(1.0, (16.0 * 31250.0)), (-0.125));
		v_f = gen::pow((v_at0 + (v_r * (v_at1 - v_at0))), (-8.0));
		return gen::div((v_f * 31250.0), sr);
	}
	double f_portacoef(double v_rate) noexcept
	{
		double v_r = 0.0, v_lmax = 0.0, v_lmin = 0.0, v_c = 0.0;
		v_r = gen::clamp(v_rate, 0.0, 1.0);
		v_lmax = gen::log(gen::div(1.0, (0.0001 * 31250.0)));
		v_lmin = gen::log(gen::div(1.0, (4.0 * 31250.0)));
		v_c = gen::min(gen::exp((v_lmax + (v_r * (v_lmin - v_lmax)))), 1.0);
		return (1.0 - gen::pow((1.0 - v_c), gen::div(31250.0, sr)));
	}
	double f_shapelfo(double v_phase, double v_shape) noexcept
	{
		double v_sh = 0.0, v_slope = 0.0, v_pw = 0.0, v_sa = 0.0, v_plat = 0.0, v_p = 0.0, v_tri = 0.0, v_sn = 0.0;
		v_sh = (v_shape - 0.5);
		v_sh = (2.0 + gen::div((9.999999 * v_sh), (1.0 + (3.0 * gen::abs(v_sh)))));
		v_slope = gen::min((v_sh * 0.5), 0.5);
		v_pw = gen::max((v_sh - 3.0), 0.0);
		v_sa = gen::max(((v_sh < 2.0) ? (v_sh - 1.0) : (3.0 - v_sh)), 0.0);
		v_plat = (0.5 * (1.0 - v_pw));
		v_p = (v_phase + (v_pw * 0.25));
		if (v_p > 1.0) {
			v_p = (v_p - 1.0);
		}
		v_tri = ((v_p < v_slope) ? gen::div(v_p, v_slope) : (1.0 - gen::div((v_p - v_slope), (1.0 - v_slope))));
		v_tri = gen::div(gen::clamp((v_tri - 0.5), (-v_plat), v_plat), v_plat);
		v_sn = gen::sin(((2.0 * 3.141592653589793) * (v_p + 0.75)));
		return ((0.5 * (v_tri + ((v_sn - v_tri) * v_sa))) + 0.5);
	}
	double f_warp(double v_t, double v_curve) noexcept
	{
		double v_cv = 0.0, v_tt = 0.0, v_a = 0.0;
		v_cv = (v_curve - 0.5);
		v_tt = v_t;
		if (v_cv < 0.0) {
			v_tt = (1.0 - v_tt);
		}
		v_a = ((128.0 * v_cv) * v_cv);
		v_tt = gen::div(((1.0 + v_a) * v_tt), (1.0 + (v_a * v_tt)));
		if (v_cv < 0.0) {
			v_tt = (1.0 - v_tt);
		}
		return v_tt;
	}
	double f_pick(double v_c, double v_a, double v_b) noexcept
	{
		double v_t = 0.0;
		v_t = ((v_c != 0.0) ? 1.0 : 0.0);
		return ((v_t * v_a) + ((1.0 - v_t) * v_b));
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_len = 4.0;
	double m_sync = 0.0;
	double m_ratioi = 2.0;
	double m_t1 = 0.0;
	double m_t2 = 0.0;
	double m_t3 = 2.0;
	double m_t4 = 0.0;
	double m_t5 = 1.0;
	double m_t6 = 1.0;
	double m_l1 = 0.0;
	double m_l2 = 0.0;
	double m_l3 = 1.0;
	double m_l4 = 0.0;
	double m_l5 = 0.0;
	double m_l6 = 0.0;
	double m_m1 = 0.25;
	double m_m2 = 0.4;
	double m_m3 = 0.6;
	double m_m4 = 0.5;
	double m_m5 = 0.3;
	double m_m6 = 0.7;
	double m_a1 = 0.5;
	double m_a2 = 0.5;
	double m_a3 = 0.3;
	double m_a4 = 0.5;
	double m_a5 = 0.2;
	double m_a6 = 0.2;
	double m_free = 0.0;
	double m_src = 0.0;
	double m_lastcfg = (-1.0);
	double m_ctl = 0.0;
	double m_nh = 4.0;
	double m_sqh = 0.0;
	double m_active = 6.0;
	double m_sphase = 0.0;
	double m_start = 0.0;
	double m_value = 0.0;
	double m_lp = 0.0;
	double m_lastgate = 0.0;
	double m_bcount = 0.0;
	double m_lastb = 0.0;
	double m_sreset = 0.0;
	double m_inhibit = 0.0;
	double m_udc = 0.0;
	double m_seqmode = 0.0;
	double m_firsts = 1.0;
	double m_lasts = 1.0;
	double m_s_ph = 0.0;
	double m_s_val = 0.0;
	double m_s_lp = 0.0;
	double m_s_seg = 1.0;
	double m_s_cnt = 0.0;
	double m_s_per = 24000.0;
	double m_s_gc = 0.0;
	double m_s_acc = 1.0;
	double m_s_rdel = 0.0;
	double m_s_shd = 0.0;
	double m_s_rv = 0.5;
	double m_s_dph = 0.0;
	double m_s_dw = 0.0;
	double m_s_aux = 0.0;
	double m_s_din = 0.0;
	gen::Data<6, 4> m_par;
	gen::Data<7, 9> m_seg;
	gen::Data<7, 1> m_cpl;
	gen::Data<576, 1> m_dl;
};
