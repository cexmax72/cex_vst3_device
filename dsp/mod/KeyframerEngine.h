// Generato da tools/genexpr2cpp.js a partire da keyframer.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class KeyframerEngine
{
public:
	enum Param { p_nk, p_frame, p_drive, p_lrate, p_sync, p_ratio, p_c1, p_c2, p_c3, p_c4, p_e1, p_e2, p_e3, p_e4, p_mode, p_shape, p_shspr, p_phspr, p_cpl, p_frz, p_rst, p_rs1, p_rs2, p_rs3, p_rs4, p_tlen, numParams };
	static constexpr int numIns = 2, numOuts = 8;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_nk: m_nk = gen::clamp(v, 0.0, 64.0); break;
			case p_frame: m_frame = gen::clamp(v, 0.0, 1.0); break;
			case p_drive: m_drive = gen::clamp(v, 0.0, 2.0); break;
			case p_lrate: m_lrate = gen::clamp(v, 0.001, 40.0); break;
			case p_sync: m_sync = gen::clamp(v, 0.0, 1.0); break;
			case p_ratio: m_ratio = gen::clamp(v, 0.01, 16.0); break;
			case p_c1: m_c1 = gen::clamp(v, 0.0, 1.0); break;
			case p_c2: m_c2 = gen::clamp(v, 0.0, 1.0); break;
			case p_c3: m_c3 = gen::clamp(v, 0.0, 1.0); break;
			case p_c4: m_c4 = gen::clamp(v, 0.0, 1.0); break;
			case p_e1: m_e1 = gen::clamp(v, 0.0, 5.0); break;
			case p_e2: m_e2 = gen::clamp(v, 0.0, 5.0); break;
			case p_e3: m_e3 = gen::clamp(v, 0.0, 5.0); break;
			case p_e4: m_e4 = gen::clamp(v, 0.0, 5.0); break;
			case p_mode: m_mode = gen::clamp(v, 0.0, 1.0); break;
			case p_shape: m_shape = gen::clamp(v, 0.0, 1.0); break;
			case p_shspr: m_shspr = gen::clamp(v, (-1.0), 1.0); break;
			case p_phspr: m_phspr = gen::clamp(v, (-1.0), 1.0); break;
			case p_cpl: m_cpl = gen::clamp(v, (-1.0), 1.0); break;
			case p_frz: m_frz = gen::clamp(v, 0.0, 1.0); break;
			case p_rst: m_rst = gen::clamp(v, 0.0, 1.0); break;
			case p_rs1: m_rs1 = gen::clamp(v, 0.0, 100.0); break;
			case p_rs2: m_rs2 = gen::clamp(v, 0.0, 100.0); break;
			case p_rs3: m_rs3 = gen::clamp(v, 0.0, 100.0); break;
			case p_rs4: m_rs4 = gen::clamp(v, 0.0, 100.0); break;
			case p_tlen: m_tlen = gen::clamp(v, 1.0, 5000.0); break;
			default: break;
		}
	}
	void bind_kf(const gen::Buffer& b) noexcept { m_kf = b; }
	void bind_wt(const gen::Buffer& b) noexcept { m_wt = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_held = (-1.0);
		m_ppos = 0.0;
		m_lastn = (-1.0);
		m_lastcfg = (-1.0);
		m_mute = 4800.0;
		m_rest = 0.0;
		m_tleft = 0.0;
		m_tidx = 0.0;
		m_lastp0 = 0.0;
		m_z1 = 0.0;
		m_z2 = 0.0;
		m_z3 = 0.0;
		m_z4 = 0.0;
		m_lastr = 0.0;
		m_lph = 0.0;
		m_sfr = 0.0;
		m_lastgate = 0.0;
		m_bcount = 0.0;
		m_lastb = 0.0;
		m_sidx = 0.0;
		m_phs.clear();
		m_sval.clear();
		m_pout.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0, v_out7 = 0.0, v_out8 = 0.0;
		double v_n = 0.0, v_dv = 0.0, v_b = 0.0, v_dif = 0.0, v_running = 0.0, v_sph = 0.0, v_sg = 0.0, v_gt = 0.0, v_rising = 0.0, v_pos = 0.0;
		double v_ph = 0.0, v_fire = 0.0, v_o1 = 0.0, v_o2 = 0.0, v_o3 = 0.0, v_o4 = 0.0, v_k = 0.0, v_i = 0.0, v_ti = 0.0, v_hit = 0.0;
		double v_src = 0.0, v_ta = 0.0, v_tb = 0.0, v_x = 0.0, v_a1 = 0.0, v_a2 = 0.0, v_a3 = 0.0, v_a4 = 0.0, v_b1 = 0.0, v_b2 = 0.0;
		double v_b3 = 0.0, v_b4 = 0.0, v_q1 = 0.0, v_q2 = 0.0, v_q3 = 0.0, v_q4 = 0.0, v_syn = 0.0, v_inc = 0.0, v_p0 = 0.0, v_spd = 0.0;
		double v_pn = 0.0, v_cc = 0.0, v_nb = 0.0, v_pc = 0.0, v_wi = 0.0, v_wa = 0.0, v_px = 0.0, v_pi0 = 0.0, v_pf = 0.0, v_ia = 0.0;
		double v_va = 0.0, v_vb = 0.0, v_vc = 0.0, v_vd = 0.0, v_cfg = 0.0, v_lo = 0.0, v_hi = 0.0, v_jump = 0.0, v_got = 0.0, v_ins = 0.0;
		double v_gap = 0.0, v_tn = 0.0;
		v_n = gen::floor((m_nk + 0.5));
		v_dv = gen::floor((m_drive + 0.5));
		v_b = v_in2;
		v_dif = (v_b - m_lastb);
		if (v_b < (m_lastb - 0.5)) {
			m_bcount = (m_bcount + 1.0);
		}
		v_running = ((gen::abs((v_b - m_lastb)) > 0.0) ? 1.0 : 0.0);
		m_lastb = v_b;
		v_sph = gen::wrap(((m_bcount + v_b) * m_ratio), 0.0, 1.0);
		v_sg = (((((m_sync > 0.5) && (v_running != 0.0)) && (v_dv == 2.0)) && (gen::wrap((((m_bcount + v_b) * m_ratio) * 2.0), 0.0, 1.0) < 0.5)) ? 1.0 : 0.0);
		v_gt = (((v_in1 > 0.5) || (v_sg != 0.0)) ? 1.0 : 0.0);
		v_rising = (((v_gt != 0.0) && (!(m_lastgate != 0.0))) ? 1.0 : 0.0);
		m_lastgate = v_gt;
		m_lph = gen::wrap((m_lph + gen::div(m_lrate, sr)), 0.0, 1.0);
		m_sfr = (m_sfr + (0.032 * (m_frame - m_sfr)));
		v_pos = m_sfr;
		if (v_dv == 1.0) {
			v_ph = (((m_sync > 0.5) && (v_running != 0.0)) ? v_sph : m_lph);
			v_pos = gen::wrap((v_ph + m_sfr), 0.0, 1.0);
		}
		if ((v_dv == 2.0) && (v_n > 0.0)) {
			if (v_rising != 0.0) {
				m_sidx = gen::mod((m_sidx + 1.0), v_n);
			}
			if (m_sidx >= v_n) {
				m_sidx = 0.0;
			}
			v_pos = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(m_sidx, 0.0);
		}
		v_fire = 0.0;
		v_o1 = m_c1;
		v_o2 = m_c2;
		v_o3 = m_c3;
		v_o4 = m_c4;
		if (v_n > 0.0) {
			v_k = v_n;
			for (v_i = 0.0; (v_i < v_n); v_i = (v_i + 1.0)) {
				v_ti = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(gen::min(v_i, (v_n - 1.0)), 0.0);
				v_hit = ((((v_i < v_n) ? 1.0 : 0.0) * ((v_ti > v_pos) ? 1.0 : 0.0)) * ((v_k == v_n) ? 1.0 : 0.0));
				v_k = ((v_hit != 0.0) ? v_i : v_k);
			}
			if ((v_k == 0.0) || (v_k == v_n)) {
				v_src = ((v_k == 0.0) ? 0.0 : (v_n - 1.0));
				v_o1 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_src, 1.0);
				v_o2 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_src, 2.0);
				v_o3 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_src, 3.0);
				v_o4 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_src, 4.0);
			} else {
				v_ta = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>((v_k - 1.0), 0.0);
				v_tb = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0);
				v_x = gen::clamp(gen::div((v_pos - v_ta), gen::max((v_tb - v_ta), 0.000001)), 0.0, 1.0);
				v_a1 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>((v_k - 1.0), 1.0);
				v_a2 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>((v_k - 1.0), 2.0);
				v_a3 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>((v_k - 1.0), 3.0);
				v_a4 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>((v_k - 1.0), 4.0);
				v_b1 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 1.0);
				v_b2 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 2.0);
				v_b3 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 3.0);
				v_b4 = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 4.0);
				v_o1 = (v_a1 + ((v_b1 - v_a1) * f_ease(v_x, m_e1)));
				v_o2 = (v_a2 + ((v_b2 - v_a2) * f_ease(v_x, m_e2)));
				v_o3 = (v_a3 + ((v_b3 - v_a3) * f_ease(v_x, m_e3)));
				v_o4 = (v_a4 + ((v_b4 - v_a4) * f_ease(v_x, m_e4)));
			}
		}
		if (m_mode > 0.5) {
			v_q1 = (m_z1 + (0.032 * (m_shape - m_z1)));
			m_z1 = v_q1;
			v_q2 = (m_z2 + (0.032 * (m_shspr - m_z2)));
			m_z2 = v_q2;
			v_q3 = (m_z3 + (0.032 * (m_phspr - m_z3)));
			m_z3 = v_q3;
			v_q4 = (m_z4 + (0.032 * (m_cpl - m_z4)));
			m_z4 = v_q4;
			v_syn = (((m_sync > 0.5) && (v_running != 0.0)) ? 1.0 : 0.0);
			if (v_dif < (-0.5)) {
				v_dif = (v_dif + 1.0);
			}
			if ((v_dif < 0.0) || (v_dif > 0.25)) {
				v_dif = 0.0;
			}
			v_inc = ((v_syn != 0.0) ? (v_dif * m_ratio) : gen::div(m_lrate, sr));
			if (m_frz > 0.5) {
				v_inc = 0.0;
			}
			if ((m_rst > 0.5) && (m_lastr <= 0.5)) {
				for (v_i = 0.0; (v_i < 4.0); v_i = (v_i + 1.0)) {
					m_phs.poke(0.0, v_i, 0.0);
				}
			}
			v_fire = (((m_rst > 0.5) && (m_lastr <= 0.5)) ? 1.0 : 0.0);
			m_lastr = m_rst;
			v_p0 = gen::wrap((m_phs.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 0.0) + v_inc), 0.0, 1.0);
			if ((v_syn != 0.0) && (m_frz <= 0.5)) {
				v_p0 = v_sph;
			}
			m_phs.poke(v_p0, 0.0, 0.0);
			if (v_p0 < (m_lastp0 - 0.5)) {
				v_fire = 1.0;
			}
			m_lastp0 = v_p0;
			v_spd = ((v_q3 < 0.0) ? ((((3.0 * v_q3) * v_q3) - v_q3) * 0.25) : 0.0);
			for (v_i = 1.0; (v_i < 4.0); v_i = (v_i + 1.0)) {
				v_pn = ((v_q3 < 0.0) ? (m_phs.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + (v_inc * gen::pow(2.0, (v_spd * v_i)))) : (v_p0 + ((v_q3 * 0.25) * v_i)));
				m_phs.poke(gen::wrap(v_pn, 0.0, 1.0), v_i, 0.0);
			}
			v_cc = (((v_q4 + ((3.0 * v_q4) * gen::abs(v_q4))) * 0.25) * 0.15625);
			for (v_i = 0.0; (v_i < 4.0); v_i = (v_i + 1.0)) {
				v_nb = ((v_cc > 0.0) ? gen::mod((v_i + 1.0), 4.0) : gen::mod((v_i + 3.0), 4.0));
				v_pc = gen::wrap((m_phs.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + (m_sval.peek<gen::Interp::None, gen::Bound::Ignore>(v_nb, 0.0) * gen::abs(v_cc))), 0.0, 1.0);
				m_sval.poke(gen::sin(((2.0 * 3.141592653589793) * v_pc)), v_i, 0.0);
				v_wi = gen::wrap(((v_q1 * 15.9998) + ((v_q2 * 4.0) * v_i)), 0.0, 16.0);
				v_wa = gen::floor(v_wi);
				v_px = (v_pc * 256.0);
				v_pi0 = gen::min(gen::floor(v_px), 255.0);
				v_pf = (v_px - v_pi0);
				v_ia = ((v_wa * 257.0) + v_pi0);
				v_va = m_wt.peek<gen::Interp::None, gen::Bound::Ignore>(v_ia, 0.0);
				v_vb = m_wt.peek<gen::Interp::None, gen::Bound::Ignore>((v_ia + 1.0), 0.0);
				v_vc = m_wt.peek<gen::Interp::None, gen::Bound::Ignore>((v_ia + 257.0), 0.0);
				v_vd = m_wt.peek<gen::Interp::None, gen::Bound::Ignore>((v_ia + 258.0), 0.0);
				v_va = (v_va + ((v_vb - v_va) * v_pf));
				v_vc = (v_vc + ((v_vd - v_vc) * v_pf));
				m_pout.poke((v_va + ((v_vc - v_va) * (v_wi - v_wa))), v_i, 0.0);
			}
			v_o1 = m_pout.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 0.0);
			v_o2 = m_pout.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 0.0);
			v_o3 = m_pout.peek<gen::Interp::None, gen::Bound::Ignore>(2.0, 0.0);
			v_o4 = m_pout.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 0.0);
		}
		v_cfg = (v_dv + (m_mode * 4.0));
		if ((v_n != m_lastn) || (v_cfg != m_lastcfg)) {
			m_mute = (sr * 0.1);
			m_held = (-1.0);
		}
		m_lastn = v_n;
		m_lastcfg = v_cfg;
		if ((m_mode < 0.5) && (v_n > 0.0)) {
			if (v_dv == 2.0) {
				v_fire = v_rising;
				m_tidx = m_sidx;
			} else {
				v_lo = (gen::min(m_ppos, v_pos) - 0.0005);
				v_hi = (gen::max(m_ppos, v_pos) + 0.0005);
				v_jump = (((v_dv == 1.0) && ((v_hi - v_lo) > 0.5)) ? 1.0 : 0.0);
				v_got = (-1.0);
				for (v_i = 0.0; (v_i < v_n); v_i = (v_i + 1.0)) {
					v_ti = m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(gen::min(v_i, (v_n - 1.0)), 0.0);
					v_ins = ((v_jump != 0.0) ? (((((v_ti >= (v_hi - 0.001)) ? 1.0 : 0.0) + ((v_ti <= (v_lo + 0.001)) ? 1.0 : 0.0)) > 0.0) ? 1.0 : 0.0) : (((v_ti >= v_lo) ? 1.0 : 0.0) * ((v_ti <= v_hi) ? 1.0 : 0.0)));
					v_got = ((((((v_i < v_n) ? 1.0 : 0.0) * v_ins) * ((v_i != m_held) ? 1.0 : 0.0)) > 0.0) ? v_i : v_got);
				}
				if (v_got >= 0.0) {
					v_fire = 1.0;
					m_held = v_got;
					m_tidx = v_got;
				}
				if (m_held >= 0.0) {
					if (gen::abs((m_kf.peek<gen::Interp::None, gen::Bound::Ignore>(m_held, 0.0) - v_pos)) > 0.001) {
						m_held = (-1.0);
					}
				}
			}
		}
		m_ppos = v_pos;
		v_gap = (sr * 0.003);
		if (m_mute > 0.0) {
			m_mute = (m_mute - 1.0);
			v_fire = 0.0;
		}
		if (m_rest > 0.0) {
			m_rest = (m_rest - 1.0);
			v_fire = 0.0;
		}
		if (m_tleft > 0.0) {
			m_tleft = (m_tleft - 1.0);
		}
		v_tn = ((m_tlen * 0.001) * sr);
		if (v_fire > 0.5) {
			m_tleft = ((m_tleft > 0.0) ? (v_tn + v_gap) : v_tn);
			m_rest = (sr * 0.005);
		}
		v_out1 = f_curved(v_o1, m_rs1);
		v_out2 = f_curved(v_o2, m_rs2);
		v_out3 = f_curved(v_o3, m_rs3);
		v_out4 = f_curved(v_o4, m_rs4);
		v_out7 = (((m_tleft > 0.0) && (m_tleft <= v_tn)) ? 1.0 : 0.0);
		v_out8 = m_tidx;
		v_out5 = v_pos;
		v_out6 = m_sidx;
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6; out[6] = v_out7; out[7] = v_out8;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_bounce(double v_t) noexcept
	{
		double v_r = 0.0, v_u = 0.0;
		v_r = 0.0;
		if (v_t < (1.0 / 2.75)) {
			v_r = ((7.5625 * v_t) * v_t);
		} else if (v_t < (2.0 / 2.75)) {
			v_u = (v_t - (1.5 / 2.75));
			v_r = (((7.5625 * v_u) * v_u) + 0.75);
		} else if (v_t < (2.5 / 2.75)) {
			v_u = (v_t - (2.25 / 2.75));
			v_r = (((7.5625 * v_u) * v_u) + 0.9375);
		} else {
			v_u = (v_t - (2.625 / 2.75));
			v_r = (((7.5625 * v_u) * v_u) + 0.984375);
		}
		return v_r;
	}
	double f_ease(double v_x, double v_curve) noexcept
	{
		double v_cv = 0.0, v_y = 0.0, v_u = 0.0;
		v_cv = gen::floor((v_curve + 0.5));
		v_y = v_x;
		if (v_cv == 0.0) {
			v_y = ((v_x < 0.5) ? 0.0 : 1.0);
		} else if (v_cv == 2.0) {
			v_y = (((v_x * v_x) * v_x) * v_x);
		} else if (v_cv == 3.0) {
			v_u = (1.0 - v_x);
			v_y = (1.0 - (((v_u * v_u) * v_u) * v_u));
		} else if (v_cv == 4.0) {
			v_y = ((1.0 - gen::cos((v_x * 3.141592653589793))) * 0.5);
		} else if (v_cv == 5.0) {
			v_y = f_bounce(v_x);
		}
		return v_y;
	}
	double f_curved(double v_v, double v_r) noexcept
	{
		double v_y = 0.0;
		v_y = v_v;
		if (v_r > 0.0) {
			v_y = (v_v + (((((gen::pow(1000.0, v_v) - 1.0) / 999.0) - v_v) * v_r) * 0.01));
		}
		return v_y;
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_nk = 0.0;
	double m_frame = 0.0;
	double m_drive = 0.0;
	double m_lrate = 0.25;
	double m_sync = 0.0;
	double m_ratio = 0.25;
	double m_c1 = 0.5;
	double m_c2 = 0.5;
	double m_c3 = 0.5;
	double m_c4 = 0.5;
	double m_e1 = 1.0;
	double m_e2 = 1.0;
	double m_e3 = 1.0;
	double m_e4 = 1.0;
	double m_mode = 0.0;
	double m_shape = 0.0;
	double m_shspr = 0.0;
	double m_phspr = 0.0;
	double m_cpl = 0.0;
	double m_frz = 0.0;
	double m_rst = 0.0;
	double m_rs1 = 0.0;
	double m_rs2 = 0.0;
	double m_rs3 = 0.0;
	double m_rs4 = 0.0;
	double m_tlen = 100.0;
	double m_held = (-1.0);
	double m_ppos = 0.0;
	double m_lastn = (-1.0);
	double m_lastcfg = (-1.0);
	double m_mute = 4800.0;
	double m_rest = 0.0;
	double m_tleft = 0.0;
	double m_tidx = 0.0;
	double m_lastp0 = 0.0;
	double m_z1 = 0.0;
	double m_z2 = 0.0;
	double m_z3 = 0.0;
	double m_z4 = 0.0;
	double m_lastr = 0.0;
	double m_lph = 0.0;
	double m_sfr = 0.0;
	double m_lastgate = 0.0;
	double m_bcount = 0.0;
	double m_lastb = 0.0;
	double m_sidx = 0.0;
	gen::Data<4, 1> m_phs;
	gen::Data<4, 1> m_sval;
	gen::Data<4, 1> m_pout;
	gen::Buffer m_kf;
	gen::Buffer m_wt;
};
