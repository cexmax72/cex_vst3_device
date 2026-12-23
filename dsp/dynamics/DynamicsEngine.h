// Generato da tools/genexpr2cpp.js a partire da dynamics.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class DynamicsEngine
{
public:
	enum Param { p_func, p_alt, p_shape, p_modp, p_sense, p_source, p_trig, p_ratioi, p_drywet, p_level, p_role, p_mode, p_sh2, p_md2, p_vchar, p_hatt, p_hhalf, numParams };
	static constexpr int numIns = 6, numOuts = 5;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_func: m_func = gen::clamp(v, 0.0, 5.0); break;
			case p_alt: m_alt = gen::clamp(v, 0.0, 1.0); break;
			case p_shape: m_shape = gen::clamp(v, 0.0, 1.0); break;
			case p_modp: m_modp = gen::clamp(v, 0.0, 1.0); break;
			case p_sense: m_sense = gen::clamp(v, (-24.0), 24.0); break;
			case p_source: m_source = gen::clamp(v, 0.0, 3.0); break;
			case p_trig: m_trig = gen::clamp(v, 0.0, 1.0); break;
			case p_ratioi: m_ratioi = gen::clamp(v, 0.0, 9.0); break;
			case p_drywet: m_drywet = gen::clamp(v, 0.0, 1.0); break;
			case p_level: m_level = gen::clamp(v, 0.0, 4.0); break;
			case p_role: m_role = gen::clamp(v, 0.0, 1.0); break;
			case p_mode: m_mode = gen::clamp(v, 0.0, 3.0); break;
			case p_sh2: m_sh2 = gen::clamp(v, 0.0, 1.0); break;
			case p_md2: m_md2 = gen::clamp(v, 0.0, 1.0); break;
			case p_vchar: m_vchar = gen::clamp(v, 0.0, 1.0); break;
			case p_hatt: m_hatt = gen::clamp(v, 0.1, 1000.0); break;
			case p_hhalf: m_hhalf = gen::clamp(v, 1.0, 10000.0); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_lastfunc = (-1.0);
		m_pk = 0.0;
		m_spk = 0.0;
		m_bcount = 0.0;
		m_lastb = 0.0;
		m_fa = 0.0;
		m_fo = 0.0;
		m_egate = 0.0;
		m_eseg = 2.0;
		m_ephase = 0.0;
		m_estart = 0.0;
		m_evalue = 0.0;
		m_erm = 0.0;
		m_egl = 0.0;
		m_vs0 = 0.0;
		m_vs1 = 0.0;
		m_vs2 = 0.0;
		m_vs3 = 0.0;
		m_vex = 0.0;
		m_vgate = 0.0;
		m_hpk = 0.0;
		m_hlev = 0.0;
		m_hgate = 0.0;
		m_hrise = 0.0;
		m_al_lp = 0.0;
		m_al_bp = 0.0;
		m_am_lp = 0.0;
		m_am_bp = 0.0;
		m_cen = 0.0;
		m_sdet = 0.0;
		m_cdet = 0.0;
		m_lx = 0.1;
		m_ly = 0.0;
		m_lz = 0.0;
		m_lvcf = 0.0;
		m_lvca = 0.0;
		m_f1l = 0.0;
		m_f2l = 0.0;
		m_f1r = 0.0;
		m_f2r = 0.0;
		m_sdw = 1.0;
		m_slev = 1.0;
		m_ssg = 1.0;
		m_fol.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2], v_in4 = in[3], v_in5 = in[4], v_in6 = in[5];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0;
		double v_TH = 0.0, v_S8 = 0.0, v_p0 = 0.0, v_p1 = 0.0, v_fn = 0.0, v_al = 0.0, v_md = 0.0, v_r1 = 0.0, v_lk = 0.0, v_g0 = 0.0;
		double v_g1 = 0.0, v_g2 = 0.0, v_g3 = 0.0, v_xl = 0.0, v_xr = 0.0, v_mono = 0.0, v_sg = 0.0, v_a = 0.0, v_env_ex = 0.0, v_raw_ex = 0.0;
		double v_GATE = 0.0, v_b = 0.0, v_running = 0.0, v_ri = 0.0, v_r = 0.0, v_sph = 0.0, v_sync_g = 0.0, v_src = 0.0, v_ex = 0.0, v_sa = 0.0;
		double v_side_env = 0.0, v_side_raw = 0.0, v_aud = 0.0, v_i = 0.0, v_j = 0.0, v_tfa = 0.0, v_tfo = 0.0, v_w = 0.0, v_gain = 0.0, v_freq = 0.0;
		double v_gexp = 0.0, v_isexp = 0.0, v_gr = 0.0, v_at = 0.0, v_dt = 0.0, v_trg = 0.0, v_done = 0.0, v_sustained = 0.0, v_inc = 0.0, v_a0 = 0.0;
		double v_b0 = 0.0, v_ph = 0.0, v_t = 0.0, v_v = 0.0, v_c = 0.0, v_sc = 0.0, v_hs = 0.0, v_kh = 0.0, v_ka = 0.0, v_hin = 0.0;
		double v_kp = 0.0, v_lv = 0.0, v_htg = 0.0, v_sh = 0.0, v_ac = 0.0, v_fac = 0.0, v_dc = 0.0, v_fdc = 0.0, v_rt = 0.0, v_tfo2 = 0.0;
		double v_tfa2 = 0.0, v_ev = 0.0, v_err = 0.0, v_cc = 0.0, v_inp = 0.0, v_sens = 0.0, v_idx = 0.0, v_amp = 0.0, v_cut = 0.0, v_s2 = 0.0;
		double v_fl = 0.0, v_fm = 0.0, v_notch = 0.0, v_ahp = 0.0, v_mhp = 0.0, v_envl = 0.0, v_cnum = 0.0, v_cden = 0.0, v_ch = 0.0, v_en = 0.0;
		double v_e0 = 0.0, v_e1 = 0.0, v_fw = 0.0, v_flp = 0.0, v_sp = 0.0, v_acf = 0.0, v_dcf = 0.0, v_gmod = 0.0, v_centroid = 0.0, v_cth = 0.0;
		double v_cam = 0.0, v_thr = 0.0, v_ratio = 0.0, v_makeup = 0.0, v_instant = 0.0, v_a2 = 0.0, v_knee = 0.0, v_lev = 0.0, v_pos = 0.0, v_att = 0.0;
		double v_sk = 0.0, v_am = 0.0, v_tfa4 = 0.0, v_vcf_t = 0.0, v_vca_t = 0.0, v_lrate = 0.0, v_dtl = 0.0, v_nx = 0.0, v_ny = 0.0, v_nz = 0.0;
		double v_zs = 0.0, v_xs = 0.0, v_g = 0.0, v_fq = 0.0, v_fc = 0.0, v_gg = 0.0, v_k = 0.0, v_a1 = 0.0, v_a3 = 0.0, v_v3 = 0.0;
		double v_v1 = 0.0, v_v2 = 0.0, v_yl = 0.0, v_yr = 0.0, v_wl = 0.0, v_wr = 0.0, v_fl2 = 0.0, v_fr2 = 0.0;
		v_TH = 13653.0;
		v_S8 = f_adapt((1.0 / 256.0));
		v_p0 = gen::floor((m_shape * 65535.0));
		v_p1 = gen::floor((m_modp * 65535.0));
		v_fn = gen::floor((m_func + 0.5));
		v_al = ((m_alt > 0.5) ? 1.0 : 0.0);
		v_md = gen::floor((m_mode + 0.5));
		v_r1 = ((m_role > 0.5) ? 1.0 : 0.0);
		v_lk = (((v_md == 1.0) && (!(v_r1 != 0.0))) ? 1.0 : 0.0);
		v_g0 = v_p0;
		v_g1 = v_p1;
		v_g2 = gen::floor((m_sh2 * 65535.0));
		v_g3 = gen::floor((m_md2 * 65535.0));
		v_xl = v_in1;
		v_xr = v_in2;
		if (!(v_r1 != 0.0)) {
			if (v_md == 2.0) {
				v_xr = v_in1;
			}
		} else if (v_md == 3.0) {
			v_xl = v_in5;
			v_xr = v_in6;
		} else {
			v_xl = v_in2;
			v_xr = v_in2;
		}
		v_mono = ((v_xl + v_xr) * 0.5);
		m_ssg = (m_ssg + (0.002 * (gen::dbtoa(m_sense) - m_ssg)));
		v_sg = m_ssg;
		v_a = (gen::abs(v_mono) * v_sg);
		m_pk = ((v_a > m_pk) ? v_a : (m_pk * (1.0 - f_adapt(0.001))));
		v_env_ex = (gen::clamp(m_pk, 0.0, 1.0) * 32767.0);
		v_raw_ex = (gen::clamp((v_mono * v_sg), (-1.0), 1.0) * 32767.0);
		v_GATE = 20479.0;
		v_b = v_in3;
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
		v_sync_g = (((v_running != 0.0) && (v_sph < 0.5)) ? v_GATE : 0.0);
		v_src = gen::floor((m_source + 0.5));
		v_ex = 0.0;
		v_sa = (gen::abs(v_in4) * v_sg);
		m_spk = ((v_sa > m_spk) ? v_sa : (m_spk * (1.0 - f_adapt(0.001))));
		v_side_env = (gen::clamp(m_spk, 0.0, 1.0) * 32767.0);
		v_side_raw = (gen::clamp((v_in4 * v_sg), (-1.0), 1.0) * 32767.0);
		if (v_src == 0.0) {
			if (v_fn == 2.0) {
				v_ex = v_raw_ex;
			} else if (v_fn == 3.0) {
				v_ex = 0.0;
			} else {
				v_ex = v_env_ex;
			}
		} else if (v_src == 3.0) {
			if ((v_fn == 2.0) || (v_fn == 3.0)) {
				v_ex = v_side_raw;
			} else {
				v_ex = v_side_env;
			}
		} else if (v_src == 2.0) {
			v_ex = v_sync_g;
		}
		if (m_trig > 0.5) {
			v_ex = v_GATE;
		}
		v_aud = (gen::clamp(v_mono, (-1.0), 1.0) * 32767.0);
		if (v_fn != m_lastfunc) {
			m_egate = 0.0;
			m_eseg = 2.0;
			m_ephase = 0.0;
			m_estart = 0.0;
			m_evalue = 0.0;
			m_erm = 0.0;
			m_egl = 0.0;
			m_vs0 = 0.0;
			m_vs1 = 0.0;
			m_vs2 = 0.0;
			m_vs3 = 0.0;
			m_vex = 0.0;
			m_vgate = 0.0;
			m_hpk = 0.0;
			m_hlev = 0.0;
			m_hgate = 0.0;
			m_hrise = 0.0;
			m_al_lp = 0.0;
			m_al_bp = 0.0;
			m_am_lp = 0.0;
			m_am_bp = 0.0;
			m_cen = 0.0;
			for (v_i = 0.0; (v_i < 3.0); v_i = (v_i + 1.0)) {
				for (v_j = 0.0; (v_j < 5.0); v_j = (v_j + 1.0)) {
					m_fol.poke(0.0, v_i, v_j);
				}
			}
			m_cdet = 0.0;
			m_sdet = 0.0;
			m_lx = 0.1;
			m_ly = 0.0;
			m_lz = 0.0;
			m_lastfunc = v_fn;
		}
		v_tfa = 0.0;
		v_tfo = 0.0;
		if (v_p1 < 32768.0) {
			v_w = (32767.0 - v_p1);
			v_w = gen::floor(((v_w * v_w) / 32768.0));
			v_tfa = ((32767.0 - v_w) * 2.0);
			v_tfo = 0.0;
		} else {
			v_tfa = (65535.0 - ((v_p1 - 32768.0) * 2.0));
			v_tfo = ((v_p1 - 32768.0) * 2.0);
		}
		v_gain = 0.0;
		v_freq = 65535.0;
		v_gexp = 0.0;
		v_isexp = 0.0;
		v_gr = 0.0;
		if (v_fn == 0.0) {
			m_fa = (m_fa + ((v_tfa - m_fa) * v_S8));
			m_fo = (m_fo + ((v_tfo - m_fo) * v_S8));
			v_at = 0.0;
			v_dt = 0.0;
			if (v_lk != 0.0) {
				v_at = v_g0;
				v_dt = v_g2;
			} else if (v_p0 < 32768.0) {
				v_at = 0.0;
				v_dt = ((13.0 * gen::floor((v_p0 / 8.0))) + 12288.0);
			} else if (v_p0 < 49152.0) {
				v_at = ((v_p0 - 32768.0) * 2.0);
				v_dt = (65535.0 - (gen::floor(((v_p0 - 32768.0) / 2.0)) * 3.0));
			} else {
				v_at = (32768.0 - (gen::floor(((v_p0 - 49152.0) / 4.0)) * 5.0));
				v_dt = (65535.0 - (gen::floor(((v_p0 - 32768.0) / 2.0)) * 3.0));
			}
			v_trg = 0.0;
			if (m_egate < 0.5) {
				if (v_ex > v_TH) {
					v_trg = 1.0;
					m_egate = 1.0;
				}
			} else if (v_ex < (v_TH / 2.0)) {
				m_egate = 0.0;
			} else {
				m_egl = (m_egl + ((v_ex - m_egl) * v_S8));
			}
			if (v_trg != 0.0) {
				m_estart = ((m_eseg >= 2.0) ? 0.0 : m_evalue);
				m_eseg = 0.0;
				m_ephase = 0.0;
			} else if ((m_ephase >= 1.0) && (m_eseg < 2.0)) {
				m_estart = ((m_eseg == 0.0) ? 32767.0 : 0.0);
				m_eseg = (m_eseg + 1.0);
				m_ephase = 0.0;
			}
			v_done = ((m_eseg >= 2.0) ? 1.0 : 0.0);
			v_sustained = ((((v_al != 0.0) && (m_eseg == 1.0)) && (m_egate > 0.5)) ? 1.0 : 0.0);
			v_inc = 0.0;
			if (!((v_sustained != 0.0) || (v_done != 0.0))) {
				v_inc = gen::div(1.0, (f_segtime(((m_eseg == 0.0) ? v_at : v_dt)) * sr));
			}
			m_erm = (m_erm + ((((v_ex > v_TH) ? v_ex : 0.0) - m_erm) * f_adapt((1.0 / 4096.0))));
			v_inc = (v_inc * (1.0 + (m_erm / 16384.0)));
			v_a0 = m_estart;
			v_b0 = ((m_eseg == 0.0) ? 32767.0 : 0.0);
			v_ph = gen::min(m_ephase, 1.0);
			v_t = v_ph;
			if ((m_eseg == 1.0) && (!(v_al != 0.0))) {
				v_t = gen::div((1.0 - gen::exp(((-4.0) * v_ph))), (1.0 - gen::exp((-4.0))));
			}
			m_evalue = ((v_done != 0.0) ? 0.0 : (v_a0 + ((v_b0 - v_a0) * v_t)));
			m_ephase = (m_ephase + v_inc);
			v_v = m_evalue;
			v_c = (32767.0 - (((32767.0 - v_v) * (32767.0 - v_v)) / 32768.0));
			v_c = (32767.0 - (((32767.0 - v_c) * (32767.0 - v_c)) / 32768.0));
			v_sc = (v_v + (((v_c - v_v) * m_egl) / 32768.0));
			v_sc = ((v_sc * (28672.0 + (m_egl / 8.0))) / 32768.0);
			v_gain = ((v_sc * 32896.0) / 32768.0);
			v_freq = (m_fo + ((v_sc * m_fa) / 32768.0));
		} else if ((v_fn == 1.0) && (m_vchar > 0.5)) {
			v_hs = ((m_hhalf * 0.001) * sr);
			v_kh = (1.0 - gen::exp(gen::div((-0.693147), v_hs)));
			v_ka = (1.0 - gen::exp(gen::div((-2.302585), ((m_hatt * 0.001) * sr))));
			v_hin = ((v_src == 0.0) ? v_a : ((v_src == 3.0) ? v_sa : 0.0));
			v_kp = (1.0 - gen::exp(gen::div((-0.693147), gen::min((v_hs * 0.5), (0.022 * sr)))));
			m_hpk = ((v_hin > m_hpk) ? v_hin : (m_hpk * (1.0 - v_kp)));
			v_lv = (((v_src == 0.0) || (v_src == 3.0)) ? (m_hpk * 32767.0) : v_ex);
			if (m_trig > 0.5) {
				v_lv = v_GATE;
			}
			v_htg = gen::clamp(gen::div(v_lv, v_GATE), 0.0, 1.0);
			if (v_al != 0.0) {
				if (m_hgate < 0.5) {
					if (v_lv > v_TH) {
						m_hgate = 1.0;
						m_hrise = 1.0;
					}
				} else if (v_lv < (v_TH / 2.0)) {
					m_hgate = 0.0;
				}
				if (m_hrise > 0.5) {
					m_hlev = (m_hlev + ((1.111111 - m_hlev) * v_ka));
					if (m_hlev >= 1.0) {
						m_hlev = 1.0;
						m_hrise = 0.0;
					}
				} else {
					m_hlev = (m_hlev - (m_hlev * v_kh));
				}
			} else {
				m_hlev = (m_hlev + ((v_htg - m_hlev) * ((v_htg > m_hlev) ? v_ka : v_kh)));
			}
			m_fa = (m_fa + ((v_tfa - m_fa) * v_S8));
			m_fo = (m_fo + ((v_tfo - m_fo) * v_S8));
			v_gain = (m_hlev * 32767.0);
			v_freq = (m_fo + (m_fa * gen::max(0.0, (1.0 + (gen::log2(gen::max(m_hlev, 0.0001)) * 0.1)))));
		} else if (v_fn == 1.0) {
			v_at = 0.0;
			v_dt = 0.0;
			v_sh = v_p0;
			if (v_lk != 0.0) {
				v_at = (128.0 + gen::floor((v_g0 / 256.0)));
				v_dt = (128.0 + gen::floor(((v_g2 * 355.0) / 65536.0)));
			} else if (v_sh < 32768.0) {
				v_at = 128.0;
				v_dt = (227.0 + gen::floor(((v_sh * 196.0) / 32768.0)));
			} else if (v_sh < 49512.0) {
				v_sh = (v_sh - 32768.0);
				v_at = (128.0 + gen::floor(((v_sh * 227.0) / 32768.0)));
				v_dt = (423.0 - gen::floor(((89.0 * v_sh) / 32768.0)));
			} else {
				v_sh = (v_sh - 49512.0);
				v_at = (355.0 - gen::floor((v_sh / 128.0)));
				v_dt = (384.0 - gen::floor(((128.0 * v_sh) / 32768.0)));
			}
			v_ac = f_lpc(v_at);
			v_fac = f_lpc((v_at - 128.0));
			v_dc = f_lpc(v_dt);
			v_fdc = f_lpc((v_dt - 128.0));
			if (v_al != 0.0) {
				v_fac = gen::min((v_fac * 16.0), 1.0);
			} else {
				v_dc = (v_dc * 0.5);
			}
			v_rt = gen::min(8192.0, gen::min((65535.0 - v_tfo), v_tfa));
			v_tfo2 = (v_tfo + v_rt);
			v_tfa2 = (v_tfa - v_rt);
			m_fa = (m_fa + ((v_tfa2 - m_fa) * v_S8));
			m_fo = (m_fo + ((v_tfo2 - m_fo) * v_S8));
			v_ev = gen::max(v_ex, 0.0);
			if (v_al != 0.0) {
				if (m_vgate < 0.5) {
					if (v_ev > v_TH) {
						m_vgate = 1.0;
						m_vs0 = 32767.0;
						m_vs1 = 32767.0;
					}
				} else if (v_ev < (v_TH / 2.0)) {
					m_vgate = 0.0;
				}
				m_vs0 = (m_vs0 - (m_vs0 * v_fdc));
				m_vs1 = (m_vs1 - (m_vs1 * v_dc));
				v_err = (m_vs0 - m_vs2);
				m_vs2 = (m_vs2 + (v_err * ((v_err > 0.0) ? v_fac : v_fdc)));
				v_err = (m_vs1 - m_vs3);
				v_cc = ((v_err > 0.0) ? v_fac : v_dc);
				v_cc = gen::min(((v_cc * 0.5) + ((v_cc * gen::abs(v_err)) / 32768.0)), 1.0);
				m_vs3 = (m_vs3 + (v_err * v_cc));
				v_gain = (((32896.0 * f_gomp(((m_vs3 * 0.75) / 65536.0))) * 32767.0) / 32768.0);
				v_freq = (m_fo + ((m_fa * m_vs2) / 32768.0));
			} else {
				v_err = (v_ev - m_vex);
				m_vex = (m_vex + (v_err * ((v_err > 0.0) ? f_adapt(0.5) : gen::min((v_dc * 2.0), 1.0))));
				v_inp = (m_fo + (m_fa / 2.0));
				v_inp = ((65535.0 + v_inp) / 2.0);
				v_inp = ((v_inp * m_vex) / 65536.0);
				m_vs3 = (m_vs3 + ((v_inp - m_vs3) * f_adapt(0.031654)));
				v_err = (v_inp - m_vs0);
				v_cc = 0.0;
				if (v_err > 0.0) {
					if (m_vs1 > 0.0) {
						v_cc = v_ac;
						v_cc = (v_cc + ((v_cc * (255.0 - gen::floor((m_vs2 / 128.0)))) / 64.0));
					} else {
						v_cc = v_fac;
					}
				} else {
					v_cc = ((m_vs1 < 0.0) ? v_dc : v_fdc);
				}
				v_cc = gen::clamp(v_cc, 0.0, 1.0);
				m_vs0 = (m_vs0 + (v_err * v_cc));
				m_vs1 = (m_vs1 + ((v_err - m_vs1) * v_cc));
				v_sens = ((m_vs0 > 4096.0) ? 32768.0 : (m_vs0 * 8.0));
				v_err = (v_sens - m_vs2);
				m_vs2 = (m_vs2 + (v_err * ((v_err > 0.0) ? f_adapt(0.0000643) : f_adapt(0.000000536))));
				v_idx = gen::clamp(((m_vs0 * 32768.0) + ((2.0 * m_vs3) * m_vs1)), 0.0, 1073741823.0);
				v_amp = ((v_idx < 536870912.0) ? (f_gomp((v_idx / 536870912.0)) * 32767.0) : 32767.0);
				v_cut = gen::min((v_idx / 16384.0), 32767.0);
				v_cut = ((v_cut * v_cut) / 32768.0);
				v_gain = ((32896.0 * v_amp) / 32768.0);
				v_freq = (m_fo + ((m_fa * v_cut) / 32768.0));
			}
		} else if (v_fn == 2.0) {
			m_fa = (m_fa + ((v_tfa - m_fa) * v_S8));
			m_fo = (m_fo + ((v_tfo - m_fo) * v_S8));
			v_at = 0.0;
			v_dt = 0.0;
			if (v_lk != 0.0) {
				v_at = gen::floor((v_g0 / 256.0));
				v_dt = (128.0 + gen::floor((v_g2 / 256.0)));
			} else if (v_p0 < 32768.0) {
				v_at = gen::floor(((v_p0 * 39.0) / 32768.0));
				v_dt = (128.0 + gen::floor(((v_p0 * 128.0) / 32768.0)));
			} else {
				v_s2 = (v_p0 - 32768.0);
				v_at = (39.0 + gen::floor(((v_s2 * 128.0) / 32768.0)));
				v_dt = (256.0 + gen::floor(((v_s2 * 39.0) / 32768.0)));
			}
			v_fl = (2.0 * gen::sin((3.141592653589793 * gen::min(gen::div(110.0, sr), 0.125))));
			v_fm = (2.0 * gen::sin((3.141592653589793 * gen::min(gen::div(587.33, sr), 0.125))));
			v_notch = (v_ex - (m_al_bp * 2.0));
			m_al_lp = gen::clamp((m_al_lp + (v_fl * m_al_bp)), (-32768.0), 32767.0);
			v_ahp = gen::clamp((v_notch - m_al_lp), (-32768.0), 32767.0);
			m_al_bp = gen::clamp((m_al_bp + (v_fl * v_ahp)), (-32768.0), 32767.0);
			v_notch = (v_ahp - (m_am_bp * 2.0));
			m_am_lp = gen::clamp((m_am_lp + (v_fm * m_am_bp)), (-32768.0), 32767.0);
			v_mhp = gen::clamp((v_notch - m_am_lp), (-32768.0), 32767.0);
			m_am_bp = gen::clamp((m_am_bp + (v_fm * v_mhp)), (-32768.0), 32767.0);
			v_envl = 0.0;
			v_cnum = 0.0;
			v_cden = 0.0;
			for (v_i = 0.0; (v_i < 3.0); v_i = (v_i + 1.0)) {
				v_ch = ((v_i == 0.0) ? m_al_lp : ((v_i == 1.0) ? m_am_lp : v_mhp));
				v_en = (v_ch * v_ch);
				v_e0 = m_fol.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0);
				v_e1 = m_fol.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 1.0);
				v_fw = m_fol.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 2.0);
				v_flp = m_fol.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 3.0);
				v_sp = m_fol.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 4.0);
				if (((v_e0 < v_e1) && (v_e1 < v_en)) && (v_en > v_fw)) {
					v_fw = v_en;
				}
				if ((v_e0 <= v_e1) && (v_e1 >= v_en)) {
					v_fw = v_e1;
				}
				v_e0 = v_e1;
				v_e1 = v_en;
				v_acf = f_lpc((v_at + ((v_i == 0.0) ? 39.0 : ((v_i == 1.0) ? 19.0 : 0.0))));
				v_dcf = f_lpc((v_dt + ((v_i == 0.0) ? 39.0 : ((v_i == 1.0) ? 19.0 : 99.0))));
				v_err = (v_fw - v_flp);
				v_flp = (v_flp + (v_err * ((v_err > 0.0) ? v_acf : v_dcf)));
				v_envl = (v_envl + (v_flp / 8192.0));
				if (v_al != 0.0) {
					v_sp = (v_sp + ((v_flp - v_sp) * f_adapt((1.0 / 64.0))));
				} else {
					v_sp = (v_sp + ((v_fw - v_sp) * f_adapt((1.0 / 1024.0))));
				}
				v_cnum = (v_cnum + ((v_i * v_sp) / 131072.0));
				v_cden = (v_cden + (v_sp / 65536.0));
				m_fol.poke(v_e0, v_i, 0.0);
				m_fol.poke(v_e1, v_i, 1.0);
				m_fol.poke(v_fw, v_i, 2.0);
				m_fol.poke(v_flp, v_i, 3.0);
				m_fol.poke(v_sp, v_i, 4.0);
			}
			v_envl = gen::clamp(v_envl, 0.0, 65535.0);
			v_gmod = (gen::sqrt((v_envl / 65536.0)) * 32767.5);
			v_centroid = gen::div((v_cnum * 32768.0), (v_cden + 1.0));
			if (v_gmod > 4096.0) {
				m_cen = v_centroid;
			} else if (v_gmod > 2048.0) {
				m_cen = (m_cen + ((v_centroid - m_cen) * v_S8));
			}
			v_gain = ((v_gmod * 32767.0) / 32768.0);
			v_freq = (m_fo + ((m_cen * m_fa) / 32768.0));
			if (v_al != 0.0) {
				v_gain = v_freq;
				v_freq = 65535.0;
			}
		} else if (v_fn == 3.0) {
			v_at = ((v_al != 0.0) ? 40.0 : 1.0);
			v_dt = ((v_al != 0.0) ? 236.0 : 279.0);
			v_cth = v_p0;
			v_cam = v_p1;
			if (v_lk != 0.0) {
				v_at = gen::floor(((v_g0 * 355.0) / 65536.0));
				v_dt = (227.0 + gen::floor((v_g2 / 256.0)));
				v_cth = v_g1;
				v_cam = v_g3;
			}
			v_ac = f_lpc(v_at);
			v_dc = f_lpc(v_dt);
			v_thr = (((-1280.0) + (5.0 * gen::floor((v_cth / 256.0)))) * 256.0);
			v_ratio = 256.0;
			v_makeup = 0.0;
			v_instant = 0.0;
			if (v_cam < 32768.0) {
				v_t = (gen::floor(((32767.0 - v_cam) / 128.0)) / 256.0);
				v_ratio = gen::floor(gen::div(256.0, (((24.0 * v_t) * v_t) + 1.0)));
				v_makeup = 0.0;
			} else {
				v_a2 = (v_cam - 32768.0);
				v_makeup = ((v_a2 * 853.0) / 128.0);
				v_knee = (v_thr + v_makeup);
				if (v_knee >= 0.0) {
					v_makeup = (-v_thr);
					v_knee = 0.0;
				}
				if (v_knee > (-4096.0)) {
					v_ratio = 0.0;
					v_instant = 1.0;
				} else {
					v_ratio = gen::div(v_knee, (v_thr / 256.0));
				}
			}
			v_en = (v_ex * v_ex);
			v_err = (v_en - m_sdet);
			m_sdet = ((v_err > 0.0) ? (m_sdet + v_err) : (m_sdet + (v_err * f_adapt(0.0000066))));
			if (m_sdet < 1048576.0) {
				v_en = (v_aud * v_aud);
			}
			v_err = (v_en - m_cdet);
			if (v_err > 0.0) {
				m_cdet = ((v_instant != 0.0) ? (m_cdet + v_err) : (m_cdet + (v_err * v_ac)));
			} else {
				m_cdet = (m_cdet + (v_err * v_dc));
			}
			v_lev = ((32768.0 * gen::log2(gen::max(m_cdet, 1.0))) - (15.0 * 65536.0));
			v_pos = (v_lev - v_thr);
			v_att = 0.0;
			if (v_pos > 0.0) {
				v_att = (v_pos - ((v_pos * v_ratio) / 256.0));
				if ((v_att < 65535.0) && (v_al != 0.0)) {
					v_sk = (gen::pow((v_att / 65536.0), 3.0) * 65535.0);
					v_att = (v_att + (((v_sk - v_att) * (65535.0 - v_att)) / 65536.0));
				}
			}
			v_gexp = ((-v_att) + v_makeup);
			v_isexp = 1.0;
			v_gr = ((v_att / 65536.0) * 6.02);
			v_freq = 65535.0;
		} else if (v_fn == 4.0) {
			v_am = (v_p1 - 32768.0);
			v_am = ((v_am * v_am) / 32768.0);
			v_tfa4 = ((v_p1 < 32768.0) ? (-v_am) : v_am);
			m_fa = (m_fa + ((v_tfa4 - m_fa) * v_S8));
			m_fo = (m_fo + ((v_p0 - m_fo) * v_S8));
			v_freq = gen::clamp((m_fo + ((v_ex * m_fa) / 16384.0)), 0.0, 65535.0);
			v_gain = 32767.0;
		} else {
			v_vcf_t = gen::min((65535.0 - v_p1), 32767.0);
			v_vca_t = gen::min(v_p1, 32767.0);
			m_lvcf = (m_lvcf + ((v_vcf_t - m_lvcf) * v_S8));
			m_lvca = (m_lvca + ((v_vca_t - m_lvca) * v_S8));
			v_lrate = gen::clamp((gen::floor((v_p0 / 256.0)) + gen::floor((v_ex / 256.0))), 0.0, 256.0);
			v_dtl = gen::div(((0.02 * gen::pow(2.0, (((v_lrate / 256.0) - 1.0) * 16.5))) * 31089.0), sr);
			v_nx = (m_lx + (v_dtl * (10.0 * (m_ly - m_lx))));
			v_ny = (m_ly + (v_dtl * ((m_lx * (28.0 - m_lz)) - m_ly)));
			v_nz = (m_lz + (v_dtl * ((m_lx * m_ly) - ((8.0 / 3.0) * m_lz))));
			m_lx = v_nx;
			m_ly = v_ny;
			m_lz = v_nz;
			v_zs = (m_lz * 1024.0);
			v_xs = ((m_lx * 1024.0) + 32768.0);
			v_gain = ((v_zs * m_lvca) / 32768.0);
			v_freq = (65535.0 + (((v_xs - 65535.0) * m_lvcf) / 32768.0));
		}
		v_g = ((v_isexp != 0.0) ? gen::pow(2.0, (v_gexp / 65536.0)) : (gen::clamp(v_gain, 0.0, 65535.0) / 32767.0));
		v_fq = (gen::clamp(v_freq, 0.0, 65535.0) / 65535.0);
		v_fc = gen::min((20.0 * gen::pow(2.0, (10.0 * v_fq))), (sr * 0.45));
		v_gg = gen::tan(gen::div((3.141592653589793 * v_fc), sr));
		v_k = (1.0 / 0.75);
		v_a1 = gen::div(1.0, (1.0 + (v_gg * (v_gg + v_k))));
		v_a2 = (v_gg * v_a1);
		v_a3 = (v_gg * v_a2);
		v_v3 = (v_xl - m_f2l);
		v_v1 = ((v_a1 * m_f1l) + (v_a2 * v_v3));
		v_v2 = ((m_f2l + (v_a2 * m_f1l)) + (v_a3 * v_v3));
		m_f1l = ((2.0 * v_v1) - m_f1l);
		m_f2l = ((2.0 * v_v2) - m_f2l);
		v_yl = v_v2;
		v_v3 = (v_xr - m_f2r);
		v_v1 = ((v_a1 * m_f1r) + (v_a2 * v_v3));
		v_v2 = ((m_f2r + (v_a2 * m_f1r)) + (v_a3 * v_v3));
		m_f1r = ((2.0 * v_v1) - m_f1r);
		m_f2r = ((2.0 * v_v2) - m_f2r);
		v_yr = v_v2;
		v_wl = (v_yl * v_g);
		v_wr = (v_yr * v_g);
		if (!(v_r1 != 0.0)) {
			v_out1 = v_wl;
			v_out2 = v_wr;
		} else {
			v_fl2 = v_in5;
			v_fr2 = v_in6;
			if (v_md == 2.0) {
				v_fl2 = v_in5;
				v_fr2 = v_wl;
			} else if (v_md == 3.0) {
				v_fl2 = v_wl;
				v_fr2 = v_wr;
			}
			m_sdw = (m_sdw + (0.002 * (m_drywet - m_sdw)));
			m_slev = (m_slev + (0.002 * (m_level - m_slev)));
			v_out1 = (((v_in1 * (1.0 - m_sdw)) + (v_fl2 * m_sdw)) * m_slev);
			v_out2 = (((v_in2 * (1.0 - m_sdw)) + (v_fr2 * m_sdw)) * m_slev);
		}
		v_out3 = v_g;
		v_out4 = v_fq;
		v_out5 = v_gr;
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_lpc(double v_idx) noexcept
	{
		double v_t = 0.0;
		v_t = (0.001 * gen::pow(10.0, (v_idx / 128.0)));
		if (v_idx < 0.5) {
			v_t = 0.0001;
		} else if (v_idx < 1.5) {
			v_t = 0.0002;
		} else if (v_idx < 2.5) {
			v_t = 0.0005;
		} else if (v_idx < 3.5) {
			v_t = 0.001;
		}
		return (1.0 - gen::exp(gen::div((-1.0), (v_t * sr))));
	}
	double f_adapt(double v_k) noexcept
	{
		return (1.0 - gen::pow((1.0 - v_k), gen::div(31089.0, sr)));
	}
	double f_segtime(double v_code) noexcept
	{
		double v_idx = 0.0, v_a = 0.0, v_b = 0.0;
		v_idx = gen::floor((v_code / 256.0));
		v_a = gen::pow(0.0005, 0.25);
		v_b = gen::pow(12.0, 0.25);
		return gen::pow((v_a + (((v_b - v_a) * v_idx) / 256.0)), 4.0);
	}
	double f_gomp(double v_x) noexcept
	{
		double v_xx = 0.0, v_m0 = 0.0, v_m1 = 0.0;
		v_xx = gen::clamp(v_x, 0.0, 1.0);
		v_m0 = gen::exp((-10.0));
		v_m1 = (gen::exp(((-10.0) * gen::exp((-13.0)))) + 0.1);
		return gen::div(((gen::exp(((-10.0) * gen::exp(((-13.0) * v_xx)))) + (0.1 * gen::pow(v_xx, 0.05))) - v_m0), (v_m1 - v_m0));
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_func = 0.0;
	double m_alt = 0.0;
	double m_shape = 0.3;
	double m_modp = 0.5;
	double m_sense = 0.0;
	double m_source = 0.0;
	double m_trig = 0.0;
	double m_ratioi = 2.0;
	double m_drywet = 1.0;
	double m_level = 1.0;
	double m_role = 0.0;
	double m_mode = 0.0;
	double m_sh2 = 0.5;
	double m_md2 = 0.5;
	double m_vchar = 0.0;
	double m_hatt = 2.0;
	double m_hhalf = 120.0;
	double m_lastfunc = (-1.0);
	double m_pk = 0.0;
	double m_spk = 0.0;
	double m_bcount = 0.0;
	double m_lastb = 0.0;
	double m_fa = 0.0;
	double m_fo = 0.0;
	double m_egate = 0.0;
	double m_eseg = 2.0;
	double m_ephase = 0.0;
	double m_estart = 0.0;
	double m_evalue = 0.0;
	double m_erm = 0.0;
	double m_egl = 0.0;
	double m_vs0 = 0.0;
	double m_vs1 = 0.0;
	double m_vs2 = 0.0;
	double m_vs3 = 0.0;
	double m_vex = 0.0;
	double m_vgate = 0.0;
	double m_hpk = 0.0;
	double m_hlev = 0.0;
	double m_hgate = 0.0;
	double m_hrise = 0.0;
	double m_al_lp = 0.0;
	double m_al_bp = 0.0;
	double m_am_lp = 0.0;
	double m_am_bp = 0.0;
	double m_cen = 0.0;
	double m_sdet = 0.0;
	double m_cdet = 0.0;
	double m_lx = 0.1;
	double m_ly = 0.0;
	double m_lz = 0.0;
	double m_lvcf = 0.0;
	double m_lvca = 0.0;
	double m_f1l = 0.0;
	double m_f2l = 0.0;
	double m_f1r = 0.0;
	double m_f2r = 0.0;
	double m_sdw = 1.0;
	double m_slev = 1.0;
	double m_ssg = 1.0;
	gen::Data<3, 5> m_fol;
};
