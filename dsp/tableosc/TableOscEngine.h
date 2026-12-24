// Generato da tools/genexpr2cpp.js a partire da tableosc.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class TableOscEngine
{
public:
	enum Param { p_pos, p_nf, p_sel, p_fade, p_wlev, p_slev, p_uni, p_det, p_wid, p_uoff, p_wmod, p_wamt, p_wrat, numParams };
	static constexpr int numIns = 4, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_pos: m_pos = gen::clamp(v, 0.0, 1.0); break;
			case p_nf: m_nf = gen::clamp(v, 1.0, 64.0); break;
			case p_sel: m_sel = gen::clamp(v, 0.0, 1.0); break;
			case p_fade: m_fade = gen::clamp(v, 0.0, 5000.0); break;
			case p_wlev: m_wlev = gen::clamp(v, 0.0, 1.0); break;
			case p_slev: m_slev = gen::clamp(v, 0.0, 1.0); break;
			case p_uni: m_uni = gen::clamp(v, 1.0, 4.0); break;
			case p_det: m_det = gen::clamp(v, 0.0, 100.0); break;
			case p_wid: m_wid = gen::clamp(v, 0.0, 1.0); break;
			case p_uoff: m_uoff = gen::clamp(v, 0.0, 1.0); break;
			case p_wmod: m_wmod = gen::clamp(v, 0.0, 4.0); break;
			case p_wamt: m_wamt = gen::clamp(v, 0.0, 1.0); break;
			case p_wrat: m_wrat = gen::clamp(v, 1.0, 8.0); break;
			default: break;
		}
	}
	void bind_tab(const gen::Buffer& b) noexcept { m_tab = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_rp = 0.0;
		m_ini = 0.0;
		m_ph2 = 0.0;
		m_cur = 0.0;
		m_old = 0.0;
		m_xf = 1.0;
		m_lastsel = (-1.0);
		m_spos = 0.0;
		m_swave = 1.0;
		m_ssub = 0.0;
		m_wm = 0.0;
		m_wg = 0.0;
		m_swa = 0.0;
		m_dcl = 0.0;
		m_dcr = 0.0;
		m_quiet = 0.0;
		m_slept = 0.0;
		m_cp.clear();
		m_rg.clear();
		m_lo.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2], v_in4 = in[3];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_sl = 0.0, v_wn = 0.0, v_gup = 0.0, v_gdn = 0.0, v_wa = 0.0, v_fmd = 0.0, v_pww = 0.0, v_syr = 0.0, v_fog = 0.0, v_ls = 0.0;
		double v_j = 0.0, v_z = 0.0, v_q = 0.0, v_f = 0.0, v_nfi = 0.0, v_nc = 0.0, v_lvl = 0.0, v_k = 0.0, v_wake = 0.0, v_sumL = 0.0;
		double v_sumR = 0.0, v_sp = 0.0, v_sd = 0.0, v_tl = 0.0, v_tr = 0.0, v_w = 0.0, v_gl = 0.0, v_gr = 0.0, v_fmx = 0.0, v_fc = 0.0;
		double v_ph = 0.0, v_rd = 0.0, v_sp1 = 0.0, v_pw = 0.0, v_x = 0.0, v_i0 = 0.0, v_fr = 0.0, v_L = 0.0, v_la = 0.0, v_frl = 0.0;
		double v_wd = 0.0, v_p = 0.0, v_f0 = 0.0, v_pf = 0.0, v_f1 = 0.0, v_v = 0.0, v_vo = 0.0, v_stp = 0.0, v_dj = 0.0, v_dk = 0.0;
		double v_sr = 0.0, v_s0 = 0.0, v_xe = 0.0, v_ie = 0.0, v_ve = 0.0, v_vs = 0.0, v_se = 0.0, v_vf = 0.0, v_xo = 0.0, v_xn = 0.0;
		double v_dx = 0.0, v_y4 = 0.0, v_yf = 0.0, v_dcg = 0.0, v_sb = 0.0;
		v_sl = gen::floor((m_sel + 0.5));
		if (v_sl != m_lastsel) {
			if (m_lastsel >= 0.0) {
				m_old = m_cur;
				m_xf = 0.0;
			}
			m_cur = v_sl;
			m_lastsel = v_sl;
		}
		if (m_xf < 1.0) {
			m_xf = gen::min((m_xf + gen::div(1000.0, (gen::max(m_fade, 1.0) * sr))), 1.0);
		}
		m_spos = (m_spos + (0.002 * (m_pos - m_spos)));
		m_swave = (m_swave + (0.002 * (m_wlev - m_swave)));
		m_ssub = (m_ssub + (0.002 * (m_slev - m_ssub)));
		v_wn = gen::floor((m_wmod + 0.5));
		if ((v_wn != m_wm) && (m_wg < 0.001)) {
			m_wm = v_wn;
		}
		v_gup = gen::min((m_wg + gen::div(200.0, sr)), 1.0);
		v_gdn = gen::max((m_wg - gen::div(200.0, sr)), 0.0);
		m_wg = f_pick((((v_wn == m_wm) ? 1.0 : 0.0) * ((m_wm > 0.0) ? 1.0 : 0.0)), v_gup, v_gdn);
		m_swa = (m_swa + (0.002 * (m_wamt - m_swa)));
		v_wa = (gen::clamp((m_swa + v_in3), 0.0, 1.0) * m_wg);
		v_fmd = gen::div(((v_wa * v_wa) * 0.5), gen::sqrt(m_wrat));
		v_pww = (1.0 - (0.9 * v_wa));
		v_syr = (1.0 + ((7.0 * v_wa) * v_wa));
		v_fog = (1.0 + ((5.0 * v_wa) * v_wa));
		if (m_ini < 1.0) {
			m_cp.poke(0.37, 1.0, 0.0);
			m_cp.poke(0.61, 2.0, 0.0);
			m_cp.poke(0.83, 3.0, 0.0);
			m_cp.poke(1.0, 0.0, 1.0);
			m_cp.poke(1.0, 0.0, 2.0);
			v_ls = 0.0;
			for (v_j = 0.0; (v_j < 16.0); v_j = (v_j + 1.0)) {
				v_z = ((v_j - 7.5) * 0.21);
				v_q = (gen::div(gen::sin((3.141592653589793 * v_z)), (3.141592653589793 * v_z)) * ((0.42 + (0.5 * gen::cos(((3.141592653589793 * (v_j - 7.5)) / 8.5)))) + (0.08 * gen::cos(((6.283185307179586 * (v_j - 7.5)) / 8.5)))));
				m_lo.poke(v_q, v_j, 0.0);
				v_ls = (v_ls + v_q);
			}
			for (v_j = 0.0; (v_j < 16.0); v_j = (v_j + 1.0)) {
				m_lo.poke(gen::div(m_lo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0), v_ls), v_j, 0.0);
			}
			m_ini = 1.0;
		}
		v_f = gen::clamp(v_in1, 0.01, (sr * 0.45));
		m_ph2 = gen::wrap((m_ph2 + (gen::div(v_f, sr) * 0.5)), 0.0, 1.0);
		v_nfi = gen::max(gen::floor((m_nf + 0.5)), 1.0);
		v_nc = ((1.0 + ((m_uni > 1.5) ? 1.0 : 0.0)) + (2.0 * ((m_uni > 2.5) ? 1.0 : 0.0)));
		v_lvl = gen::div(1.0, gen::sqrt(v_nc));
		m_rp = gen::wrap((m_rp + 1.0), 0.0, 4.0);
		if (v_in4 > 0.000001) {
			m_quiet = 0.0;
		}
		m_quiet = gen::min((m_quiet + 1.0), 100000.0);
		v_out1 = 0.0;
		v_out2 = 0.0;
		if (m_quiet > 64.0) {
			m_slept = 1.0;
			for (v_k = 0.0; (v_k < 4.0); v_k = (v_k + 1.0)) {
				if (v_k < v_nc) {
					m_cp.poke(gen::wrap((m_cp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0) + m_cp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 4.0)), 0.0, 1.0), v_k, 0.0);
				}
			}
		} else {
			v_wake = m_slept;
			m_slept = 0.0;
			v_sumL = 0.0;
			v_sumR = 0.0;
			for (v_k = 0.0; (v_k < 4.0); v_k = (v_k + 1.0)) {
				v_sp = 0.0;
				v_sd = 0.0;
				if (v_nc == 2.0) {
					v_sp = ((v_k * 2.0) - 1.0);
					v_sd = v_sp;
				}
				if (v_nc == 4.0) {
					v_sp = (f_pick(((v_k < 2.0) ? 1.0 : 0.0), 0.3333333333, 1.0) * f_pick((((v_k == 0.0) ? 1.0 : 0.0) + ((v_k == 2.0) ? 1.0 : 0.0)), (-1.0), 1.0));
					v_sd = f_pick(((v_k < 2.0) ? 1.0 : 0.0), (0.0 - v_sp), v_sp);
				}
				v_tl = 0.0;
				v_tr = 0.0;
				if (v_k < v_nc) {
					v_w = (v_sp * m_wid);
					v_tl = f_pick(((v_w == 0.0) ? 1.0 : 0.0), v_lvl, (v_lvl * gen::sqrt((1.0 - v_w))));
					v_tr = f_pick(((v_w == 0.0) ? 1.0 : 0.0), v_lvl, (v_lvl * gen::sqrt((1.0 + v_w))));
				}
				v_gl = m_cp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 1.0);
				v_gr = m_cp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 2.0);
				v_gl = f_pick(v_wake, v_tl, (v_gl + (0.002 * (v_tl - v_gl))));
				v_gr = f_pick(v_wake, v_tr, (v_gr + (0.002 * (v_tr - v_gr))));
				m_cp.poke(v_gl, v_k, 1.0);
				m_cp.poke(v_gr, v_k, 2.0);
				if ((v_k < v_nc) || ((v_gl + v_gr) > 0.0001)) {
					v_fmx = gen::min((v_f * gen::exp2(((v_sd * m_det) / 1200.0))), (sr * 0.45));
					v_fc = f_pick(((v_sd == 0.0) ? 1.0 : 0.0), v_f, v_fmx);
					v_ph = gen::wrap((m_cp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0) + gen::div(v_fc, sr)), 0.0, 1.0);
					m_cp.poke(v_ph, v_k, 0.0);
					m_cp.poke(gen::div(v_fc, sr), v_k, 4.0);
					v_rd = v_ph;
					v_sp1 = 1.0;
					v_pw = 1.0;
					if (m_wm == 1.0) {
						v_rd = gen::wrap((v_ph + (v_fmd * gen::sin(((6.283185307179586 * m_wrat) * v_ph)))), 0.0, 1.0);
						v_sp1 = (1.0 + (((2.0 * 6.283185307179586) * v_fmd) * m_wrat));
					}
					if (m_wm == 2.0) {
						v_pw = gen::max(v_pww, gen::min(gen::div((16.0 * v_fc), sr), 1.0));
						v_rd = f_pick(((v_ph < v_pw) ? 1.0 : 0.0), gen::div(v_ph, v_pw), 0.0);
						v_sp1 = (1.0 + ((gen::div(1.0, v_pw) - 1.0) * 2.0));
					}
					if (m_wm == 3.0) {
						v_rd = gen::wrap((v_ph * v_syr), 0.0, 1.0);
						v_sp1 = ((1.0 + ((v_syr - 1.0) * 1.5)) + (gen::min((v_wa * 4.0), 1.0) * 1.0));
					}
					if (m_wm == 4.0) {
						v_sp1 = (1.0 + ((v_fog - 1.0) * 0.5));
					}
					v_x = (v_rd * 2048.0);
					v_i0 = gen::floor(v_x);
					v_fr = (v_x - v_i0);
					v_L = gen::log2(gen::div(((1024.0 * v_fc) * v_sp1), (0.5 * sr)));
					v_la = gen::clamp(gen::ceil(v_L), 0.0, 10.0);
					v_frl = (v_la - v_L);
					v_wd = f_pick(((v_la < 10.0) ? 1.0 : 0.0), (1.0 - gen::clamp((v_frl * 4.0), 0.0, 1.0)), 0.0);
					v_p = (gen::clamp(((m_spos + v_in2) + ((v_sp * m_uoff) * 0.5)), 0.0, 1.0) * (v_nfi - 1.0));
					v_f0 = gen::floor(v_p);
					v_pf = (v_p - v_f0);
					v_f1 = gen::min((v_f0 + 1.0), (v_nfi - 1.0));
					v_v = f_readset(m_tab, m_cur, v_la, v_wd, v_f0, v_f1, v_pf, v_i0, v_fr);
					if (m_xf < 1.0) {
						v_vo = f_readset(m_tab, m_old, v_la, v_wd, v_f0, v_f1, v_pf, v_i0, v_fr);
						v_v = (v_vo + ((v_v - v_vo) * m_xf));
					}
					if ((m_wm == 2.0) || (m_wm == 3.0)) {
						v_stp = gen::div(v_fc, sr);
						v_dj = f_pick(((v_ph > 0.5) ? 1.0 : 0.0), gen::div((v_ph - 1.0), v_stp), gen::div(v_ph, v_stp));
						v_dk = f_pick(((m_wm == 2.0) ? 1.0 : 0.0), gen::div((v_ph - v_pw), v_stp), 10.0);
						if ((gen::abs(v_dj) < 2.0) || (gen::abs(v_dk) < 2.0)) {
							v_sr = ((v_stp * f_pick(((m_wm == 2.0) ? 1.0 : 0.0), gen::div(1.0, v_pw), v_syr)) * 2048.0);
							v_s0 = (((f_readset(m_tab, m_cur, v_la, v_wd, v_f0, v_f1, v_pf, 2.0, 0.0) - f_readset(m_tab, m_cur, v_la, v_wd, v_f0, v_f1, v_pf, 2046.0, 0.0)) * 0.25) * v_sr);
							if (m_wm == 2.0) {
								v_v = (v_v + ((f_bcor(v_dj) - f_bcor(v_dk)) * v_s0));
							} else {
								v_xe = (gen::wrap(v_syr, 0.0, 1.0) * 2048.0);
								v_ie = gen::floor(v_xe);
								v_ve = f_readset(m_tab, m_cur, v_la, v_wd, v_f0, v_f1, v_pf, v_ie, (v_xe - v_ie));
								v_vs = f_readset(m_tab, m_cur, v_la, v_wd, v_f0, v_f1, v_pf, 0.0, 0.0);
								v_se = (((f_readset(m_tab, m_cur, v_la, v_wd, v_f0, v_f1, v_pf, gen::wrap((v_ie + 2.0), 0.0, 2048.0), 0.0) - f_readset(m_tab, m_cur, v_la, v_wd, v_f0, v_f1, v_pf, gen::wrap((v_ie - 2.0), 0.0, 2048.0), 0.0)) * 0.25) * v_sr);
								v_v = ((v_v + ((v_vs - v_ve) * f_brnd(v_dj))) + ((v_s0 - v_se) * f_bcor(v_dj)));
							}
						}
					}
					if (m_wm == 4.0) {
						v_vf = 0.0;
						v_xo = m_cp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 3.0);
						for (v_j = 0.0; (v_j < 4.0); v_j = (v_j + 1.0)) {
							v_xe = (gen::wrap((v_ph - gen::div((((3.0 - v_j) * 0.25) * v_fc), sr)), 0.0, 1.0) * 2048.0);
							v_ie = gen::floor(v_xe);
							v_ve = f_readset(m_tab, m_cur, v_la, v_wd, v_f0, v_f1, v_pf, v_ie, (v_xe - v_ie));
							if (m_xf < 1.0) {
								v_vs = f_readset(m_tab, m_old, v_la, v_wd, v_f0, v_f1, v_pf, v_ie, (v_xe - v_ie));
								v_ve = (v_vs + ((v_ve - v_vs) * m_xf));
							}
							v_xn = (v_ve * v_fog);
							v_dx = (v_xn - v_xo);
							v_y4 = gen::wrap((((v_xn + v_xo) * 0.5) + 1.0), 0.0, 4.0);
							v_yf = f_pick(((v_y4 < 2.0) ? 1.0 : 0.0), (v_y4 - 1.0), (3.0 - v_y4));
							if (gen::abs(v_dx) > 0.0001) {
								v_yf = gen::div((f_foldi(v_xn) - f_foldi(v_xo)), v_dx);
							}
							m_rg.poke(v_yf, ((m_rp * 4.0) + v_j), v_k);
							v_xo = v_xn;
						}
						m_cp.poke(v_xo, v_k, 3.0);
						for (v_j = 0.0; (v_j < 16.0); v_j = (v_j + 1.0)) {
							v_vf = (v_vf + (m_rg.peek<gen::Interp::None, gen::Bound::Ignore>(gen::wrap((((m_rp * 4.0) + 3.0) - v_j), 0.0, 16.0), v_k) * m_lo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0)));
						}
						v_v = (v_v + ((v_vf - v_v) * gen::min((v_wa * 20.0), 1.0)));
					}
					v_sumL = (v_sumL + (v_v * v_gl));
					v_sumR = (v_sumR + (v_v * v_gr));
				}
			}
			m_dcl = (m_dcl + gen::div(((v_sumL - m_dcl) * 31.0), sr));
			m_dcr = (m_dcr + gen::div(((v_sumR - m_dcr) * 31.0), sr));
			v_dcg = gen::min((v_wa * 20.0), 1.0);
			v_sumL = (v_sumL - (m_dcl * v_dcg));
			v_sumR = (v_sumR - (m_dcr * v_dcg));
			v_sb = ((gen::sin((m_ph2 * 6.283185307179586)) * m_ssub) * 0.8);
			v_out1 = ((v_sumL * m_swave) + v_sb);
			v_out2 = ((v_sumR * m_swave) + v_sb);
		}
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_readf(const gen::Buffer& v_b, double v_base, double v_i0, double v_fr) noexcept
	{
		double v_a = 0.0, v_c = 0.0;
		v_a = v_b.peek<gen::Interp::None, gen::Bound::Ignore>((v_base + v_i0), 0.0);
		v_c = v_b.peek<gen::Interp::None, gen::Bound::Ignore>((v_base + gen::wrap((v_i0 + 1.0), 0.0, 2048.0)), 0.0);
		return (v_a + ((v_c - v_a) * v_fr));
	}
	double f_readset(const gen::Buffer& v_b, double v_s, double v_la, double v_wd, double v_f0, double v_f1, double v_pf, double v_i0, double v_fr) noexcept
	{
		double v_SETL = 0.0, v_FRL = 0.0, v_ba = 0.0, v_va = 0.0, v_bd = 0.0, v_vd = 0.0;
		v_SETL = 1441792.0;
		v_FRL = 131072.0;
		v_ba = ((v_s * v_SETL) + (v_la * v_FRL));
		v_va = f_readf(v_b, (v_ba + (v_f0 * 2048.0)), v_i0, v_fr);
		if (v_pf > 0.0) {
			v_va = (v_va + ((f_readf(v_b, (v_ba + (v_f1 * 2048.0)), v_i0, v_fr) - v_va) * v_pf));
		}
		if (v_wd > 0.0) {
			v_bd = (v_ba + v_FRL);
			v_vd = f_readf(v_b, (v_bd + (v_f0 * 2048.0)), v_i0, v_fr);
			if (v_pf > 0.0) {
				v_vd = (v_vd + ((f_readf(v_b, (v_bd + (v_f1 * 2048.0)), v_i0, v_fr) - v_vd) * v_pf));
			}
			v_va = (v_va + ((v_vd - v_va) * v_wd));
		}
		return v_va;
	}
	double f_pick(double v_c, double v_a, double v_b) noexcept
	{
		double v_t = 0.0;
		v_t = ((v_c != 0.0) ? 1.0 : 0.0);
		return ((v_t * v_a) + ((1.0 - v_t) * v_b));
	}
	double f_foldi(double v_x) noexcept
	{
		double v_y = 0.0;
		v_y = gen::wrap((v_x + 1.0), 0.0, 4.0);
		return f_pick(((v_y < 2.0) ? 1.0 : 0.0), (((v_y * v_y) * 0.5) - v_y), (((3.0 * v_y) - ((v_y * v_y) * 0.5)) - 4.0));
	}
	double f_brnd(double v_d) noexcept
	{
		double v_a = 0.0, v_u = 0.0, v_w = 0.0, v_q = 0.0;
		v_a = gen::abs(v_d);
		v_u = (2.0 - v_a);
		v_w = (1.0 - v_a);
		v_q = f_pick(((v_a >= 2.0) ? 1.0 : 0.0), 0.0, f_pick(((v_a >= 1.0) ? 1.0 : 0.0), ((((v_u * v_u) * v_u) * v_u) / 24.0), ((1.0 + (v_w * (4.0 + (v_w * (6.0 + (v_w * (4.0 - (3.0 * v_w)))))))) / 24.0)));
		return f_pick(((v_d < 0.0) ? 1.0 : 0.0), v_q, (0.0 - v_q));
	}
	double f_bcor(double v_d) noexcept
	{
		double v_a = 0.0, v_u = 0.0;
		v_a = gen::abs(v_d);
		v_u = (2.0 - v_a);
		return f_pick(((v_a >= 2.0) ? 1.0 : 0.0), 0.0, f_pick(((v_a >= 1.0) ? 1.0 : 0.0), (((((v_u * v_u) * v_u) * v_u) * v_u) / 120.0), (((((((v_a * v_a) * v_a) * v_a) * ((v_a / 40.0) - 0.0833333333)) + ((v_a * v_a) / 3.0)) - (v_a * 0.5)) + 0.2333333333)));
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_pos = 0.0;
	double m_nf = 64.0;
	double m_sel = 0.0;
	double m_fade = 50.0;
	double m_wlev = 1.0;
	double m_slev = 0.0;
	double m_uni = 1.0;
	double m_det = 10.0;
	double m_wid = 0.7;
	double m_uoff = 0.0;
	double m_wmod = 0.0;
	double m_wamt = 0.0;
	double m_wrat = 1.0;
	double m_rp = 0.0;
	double m_ini = 0.0;
	double m_ph2 = 0.0;
	double m_cur = 0.0;
	double m_old = 0.0;
	double m_xf = 1.0;
	double m_lastsel = (-1.0);
	double m_spos = 0.0;
	double m_swave = 1.0;
	double m_ssub = 0.0;
	double m_wm = 0.0;
	double m_wg = 0.0;
	double m_swa = 0.0;
	double m_dcl = 0.0;
	double m_dcr = 0.0;
	double m_quiet = 0.0;
	double m_slept = 0.0;
	gen::Data<4, 5> m_cp;
	gen::Data<16, 4> m_rg;
	gen::Data<16, 1> m_lo;
	gen::Buffer m_tab;
};
