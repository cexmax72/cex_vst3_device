// Generato da tools/genexpr2cpp.js a partire da graindelay.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class GrainDelayEngine
{
public:
	enum Param { p_time, p_size, p_shape, p_pitch, p_trnd, p_srnd, p_shrnd, p_prnd, p_density, p_ratioi, p_seed, p_latch, p_freeze, p_sync, p_media, p_feedback, p_drywet, p_reverb, p_level, p_mode, p_gliss, numParams };
	static constexpr int numIns = 3, numOuts = 4;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_time: m_time = gen::clamp(v, 0.0, 1.0); break;
			case p_size: m_size = gen::clamp(v, 0.0, 1.0); break;
			case p_shape: m_shape = gen::clamp(v, 0.0, 1.0); break;
			case p_pitch: m_pitch = gen::clamp(v, (-24.0), 24.0); break;
			case p_trnd: m_trnd = gen::clamp(v, 0.0, 1.0); break;
			case p_srnd: m_srnd = gen::clamp(v, 0.0, 1.0); break;
			case p_shrnd: m_shrnd = gen::clamp(v, 0.0, 1.0); break;
			case p_prnd: m_prnd = gen::clamp(v, 0.0, 1.0); break;
			case p_density: m_density = gen::clamp(v, 0.0, 1.0); break;
			case p_ratioi: m_ratioi = gen::clamp(v, 0.0, 9.0); break;
			case p_seed: m_seed = gen::clamp(v, 0.0, 1.0); break;
			case p_latch: m_latch = gen::clamp(v, 0.0, 1.0); break;
			case p_freeze: m_freeze = gen::clamp(v, 0.0, 1.0); break;
			case p_sync: m_sync = gen::clamp(v, 0.0, 1.0); break;
			case p_media: m_media = gen::clamp(v, 0.0, 3.0); break;
			case p_feedback: m_feedback = gen::clamp(v, 0.0, 1.0); break;
			case p_drywet: m_drywet = gen::clamp(v, 0.0, 1.0); break;
			case p_reverb: m_reverb = gen::clamp(v, 0.0, 1.0); break;
			case p_level: m_level = gen::clamp(v, 0.0, 4.0); break;
			case p_mode: m_mode = gen::clamp(v, 0.0, 1.0); break;
			case p_gliss: m_gliss = gen::clamp(v, (-24.0), 24.0); break;
			default: break;
		}
	}
	void bind_buf(const gen::Buffer& b) noexcept { m_buf = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_w = 0.0;
		m_phase = 0.0;
		m_rratio = 1.0;
		m_gateprev = 0.0;
		m_seedprev = 0.0;
		m_beats = 0.0;
		m_php = 0.0;
		m_prevl = 0.0;
		m_prevr = 0.0;
		m_dcl = 0.0;
		m_dcr = 0.0;
		m_lim1 = 0.5;
		m_lim1b = 0.5;
		m_lim2 = 0.5;
		m_lim2b = 0.5;
		m_lim3 = 0.5;
		m_lim3b = 0.5;
		m_wl1 = 0.0;
		m_wr1 = 0.0;
		m_wl2 = 0.0;
		m_wr2 = 0.0;
		m_ol1 = 0.0;
		m_or1 = 0.0;
		m_ol2 = 0.0;
		m_or2 = 0.0;
		m_sfb = 0.0;
		m_sdw = 0.5;
		m_slev = 1.0;
		m_srev = 0.0;
		m_rmph = 0.0;
		m_rmf = 0.0;
		m_wowph = 0.0;
		m_flph = 0.0;
		m_rwp = 0.0;
		m_lfo1 = 0.0;
		m_lfo2 = 0.0;
		m_rlp1 = 0.0;
		m_rlp2 = 0.0;
		m_dtr = (-1.5);
		m_dprev = 0.0;
		m_dfz = 0.0;
		m_kinit = 0.0;
		m_ci0 = 0.0;
		m_ci1 = 0.0;
		m_cavg = 0.0;
		m_cfade = 1.0;
		m_cfinc = 0.0;
		m_crot = 0.0;
		m_cnext = 1.0;
		m_csched = 0.0;
		m_cjit = 1.0;
		m_tmph = 0.0;
		m_mlp = 0.0;
		m_sis = 0.0;
		m_dsh = 0.5;
		m_dsp = 1.0;
		m_dbw = 0.5;
		m_ddn = 0.3;
		m_s1l = 0.0;
		m_s2l = 0.0;
		m_s1r = 0.0;
		m_s2r = 0.0;
		m_twp = 0.0;
		m_twa = 0.0;
		m_twb = 1.0;
		m_swp = 0.0;
		m_swa = 0.0;
		m_swb = 1.0;
		m_gr.clear();
		m_dtap.clear();
		m_hd.clear();
		m_kr.clear();
		m_rv.clear();
		m_wfl.clear();
		m_wfr.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0;
		double v_N = 0.0, v_fs = 0.0, v_maxd = 0.0, v_mdir = 0.0, v_dmode = 0.0, v_wfd = 0.0, v_wetfade = 0.0, v_mg = 0.0, v_safety = 0.0, v_frz = 0.0;
		double v_m = 0.0, v_fb = 0.0, v_ri = 0.0, v_ratio = 0.0, v_gate = 0.0, v_rise = 0.0, v_srise = 0.0, v_ph = 0.0, v_dph = 0.0, v_nb = 0.0;
		double v_btick = 0.0, v_trig = 0.0, v_gsub = 0.0, v_regularity = 0.0, v_f = 0.0, v_randomize = 0.0, v_ff = 0.0, v_reset = 0.0, v_x = 0.0, v_xl = 0.0;
		double v_xr = 0.0, v_res = 0.0, v_lpc = 0.0, v_slg = 0.0, v_sl = 0.0, v_sr = 0.0, v_g = 0.0, v_pk = 0.0, v_gn = 0.0, v_a = 0.0;
		double v_b = 0.0, v_fc = 0.0, v_kc = 0.0, v_head = 0.0, v_i = 0.0, v_na = 0.0, v_best = 0.0, v_bestrem = 0.0, v_rem = 0.0, v_amp = 0.0;
		double v_spread = 0.0, v_pspread = 0.0, v_u1 = 0.0, v_u2 = 0.0, v_pan = 0.0, v_tv = 0.0, v_sv = 0.0, v_shv = 0.0, v_pv = 0.0, v_glv = 0.0;
		double v_sglv = 0.0, v_rev = 0.0, v_cs = 0.0, v_shortness = 0.0, v_dur = 0.0, v_speed = 0.0, v_delay = 0.0, v_sx = 0.0, v_cons = 0.0, v_g00 = 0.0;
		double v_g01 = 0.0, v_g10 = 0.0, v_g11 = 0.0, v_p2 = 0.0, v_sus = 0.0, v_s2 = 0.0, v_att = 0.0, v_relf = 0.0, v_ad = 0.0, v_sd = 0.0;
		double v_rd = 0.0, v_smooth = 0.0, v_inst = 0.0, v_nx = 0.0, v_nrem = 0.0, v_gl = 0.0, v_grr = 0.0, v_st = 0.0, v_spd = 0.0, v_gls = 0.0;
		double v_el = 0.0, v_dl = 0.0, v_gph = 0.0, v_env = 0.0, v_t = 0.0, v_bs = 0.0, v_inc = 0.0, v_tt = 0.0, v_stv = 0.0, v_dd = 0.0;
		double v_idx = 0.0, v_timew = 0.0, v_shapew = 0.0, v_synced = 0.0, v_r0 = 0.0, v_r1 = 0.0, v_tg0 = 0.0, v_tg1 = 0.0, v_tk = 0.0, v_tp = 0.0;
		double v_iv = 0.0, v_ja = 0.0, v_big = 0.0, v_small = 0.0, v_rt = 0.0, v_rix = 0.0, v_rf = 0.0, v_ka = 0.0, v_kb = 0.0, v_ni = 0.0;
		double v_lpk = 0.0, v_tmod = 0.0, v_fto = 0.0, v_retrig = 0.0, v_nii = 0.0, v_iv0 = 0.0, v_gk0 = 0.0, v_iv1 = 0.0, v_gk1 = 0.0, v_k = 0.0;
		double v_rr2 = 0.0, v_ivk = 0.0, v_gkk = 0.0, v_rtk = 0.0, v_tgk = 0.0, v_remm = 0.0, v_nh = 0.0, v_midp = 0.0, v_ns = 0.0, v_six = 0.0;
		double v_sv2 = 0.0, v_h = 0.0, v_tix = 0.0, v_rm = 0.0, v_hp = 0.0, v_hev = 0.0, v_mu = 0.0, v_mi = 0.0, v_mf = 0.0, v_tp2 = 0.0;
		double v_ix = 0.0, v_dt = 0.0, v_ep = 0.0, v_rfd = 0.0, v_pg = 0.0, v_ml = 0.0, v_mr = 0.0, v_ga = 0.0, v_pp = 0.0, v_d2 = 0.0;
		double v_q = 0.0, v_tr = 0.0, v_h1 = 0.0, v_h2 = 0.0, v_a1 = 0.0, v_b1 = 0.0, v_a2 = 0.0, v_b2 = 0.0, v_amt = 0.0, v_oct = 0.0;
		double v_fq = 0.0, v_qq = 0.0, v_wsq = 0.0, v_wam = 0.0, v_gg = 0.0, v_rq = 0.0, v_hh = 0.0, v_hpl = 0.0, v_bpl = 0.0, v_lpl = 0.0;
		double v_hpr = 0.0, v_bpr = 0.0, v_lpr = 0.0, v_wl = 0.0, v_wr = 0.0, v_kdc = 0.0, v_dryl = 0.0, v_dryr = 0.0, v_dw = 0.0, v_kd = 0.0;
		double v_kw = 0.0, v_yl = 0.0, v_yr = 0.0, v_rmprev = 0.0, v_fmw = 0.0, v_wow = 0.0, v_flt = 0.0, v_wd = 0.0, v_caveman = 0.0, v_rr = 0.0;
		double v_rmix = 0.0, v_rt3 = 0.0, v_krt = 0.0, v_klp = 0.0, v_kap = 0.0, v_ig = 0.0, v_og = 0.0, v_ssq = 0.0, v_send = 0.0, v_rdry = 0.0;
		double v_l1 = 0.0, v_l2 = 0.0, v_o = 0.0, v_oi = 0.0, v_of = 0.0, v_acc = 0.0, v_r = 0.0, v_apout = 0.0, v_wetl = 0.0, v_wetr = 0.0;
		m_wfl.step();
		m_wfr.step();
		v_N = gen::max(m_buf.dim(), 65536.0);
		v_fs = sr;
		v_maxd = gen::min((v_N - 2048.0), gen::floor((4.0 * v_fs)));
		if (m_kinit == 0.0) {
			m_kinit = 1.0;
			m_ci0 = (0.25 * v_fs);
			m_ci1 = m_ci0;
			m_cavg = m_ci0;
			m_kr.poke(0.0625, 0.0, 0.0);
			m_kr.poke(0.0625, 1.0, 0.0);
			m_kr.poke(0.125, 2.0, 0.0);
			m_kr.poke(0.125, 3.0, 0.0);
			m_kr.poke(0.25, 4.0, 0.0);
			m_kr.poke(0.25, 5.0, 0.0);
			m_kr.poke(0.5, 6.0, 0.0);
			m_kr.poke(0.5, 7.0, 0.0);
			m_kr.poke(1.0, 8.0, 0.0);
			m_kr.poke(1.0, 9.0, 0.0);
			m_kr.poke(1.0, 10.0, 0.0);
			m_kr.poke(1.0, 11.0, 0.0);
			m_kr.poke(0.5, 12.0, 0.0);
			m_kr.poke(0.333333, 13.0, 0.0);
			m_kr.poke(0.25, 14.0, 0.0);
			m_kr.poke(0.166667, 15.0, 0.0);
			m_kr.poke(0.125, 16.0, 0.0);
			m_kr.poke(0.1, 17.0, 0.0);
			m_kr.poke(0.083333, 18.0, 0.0);
			m_kr.poke(0.0625, 19.0, 0.0);
			m_kr.poke(0.0625, 20.0, 0.0);
			m_kr.poke(0.0625, 21.0, 0.0);
		}
		v_mdir = ((m_mode > 0.5) ? 1.0 : (-1.0));
		m_dtr = gen::clamp((m_dtr + gen::div(v_mdir, v_fs)), (-1.5), 1.5);
		v_dmode = ((m_dtr > 0.0) ? 1.0 : 0.0);
		v_wfd = gen::min(1.0, (gen::abs(m_dtr) / 0.75));
		v_wetfade = ((v_wfd * v_wfd) * (3.0 - (2.0 * v_wfd)));
		v_mg = ((v_dmode != 0.0) ? 1.5 : 3.0);
		v_safety = 257.0;
		v_frz = ((m_freeze > 0.5) ? 1.0 : 0.0);
		v_m = gen::floor((m_media + 0.5));
		m_sfb = (m_sfb + (0.002 * (m_feedback - m_sfb)));
		m_sdw = (m_sdw + (0.002 * (m_drywet - m_sdw)));
		m_slev = (m_slev + (0.002 * (m_level - m_slev)));
		m_srev = (m_srev + (0.002 * (m_reverb - m_srev)));
		v_fb = m_sfb;
		v_ri = gen::floor((m_ratioi + 0.5));
		v_ratio = ((v_ri == 0.0) ? 0.25 : ((v_ri == 1.0) ? 0.5 : ((v_ri == 2.0) ? 1.0 : ((v_ri == 3.0) ? 2.0 : ((v_ri == 4.0) ? 3.0 : ((v_ri == 5.0) ? 4.0 : ((v_ri == 6.0) ? 6.0 : ((v_ri == 7.0) ? 8.0 : ((v_ri == 8.0) ? 12.0 : 16.0)))))))));
		v_gate = (((m_latch > 0.5) || (m_seed > 0.5)) ? 1.0 : 0.0);
		v_rise = (((v_gate != 0.0) && (m_gateprev < 0.5)) ? 1.0 : 0.0);
		m_gateprev = v_gate;
		v_srise = (((m_seed > 0.5) && (m_seedprev < 0.5)) ? 1.0 : 0.0);
		m_seedprev = m_seed;
		v_ph = v_in3;
		v_dph = (v_ph - m_php);
		if (v_dph < (-0.5)) {
			v_dph = (v_dph + 1.0);
		}
		if (v_dph < 0.0) {
			v_dph = 0.0;
		}
		m_php = v_ph;
		v_nb = (m_beats + v_dph);
		v_btick = ((gen::floor(v_nb) != gen::floor(m_beats)) ? 1.0 : 0.0);
		v_trig = 0.0;
		v_gsub = 0.0;
		v_regularity = 1.0;
		v_f = 0.0;
		v_randomize = ((m_density > 0.52) ? 1.0 : 0.0);
		if ((m_density < 0.48) || (v_randomize != 0.0)) {
			if (m_sync > 0.5) {
				v_f = (v_dph * v_ratio);
			} else {
				v_f = ((v_randomize != 0.0) ? (gen::div((0.5 * 130.81278), v_fs) * gen::pow(2.0, ((-(1.0 - m_density)) * 16.0))) : (gen::div(130.81278, v_fs) * gen::pow(2.0, ((-m_density) * 16.0))));
			}
			if (!(v_randomize != 0.0)) {
				m_rratio = 1.0;
			}
			if ((m_sync > 0.5) && (!(v_randomize != 0.0))) {
				if ((v_gate != 0.0) && (gen::floor((v_nb * v_ratio)) != gen::floor((m_beats * v_ratio)))) {
					v_trig = 1.0;
					if (v_dph > 0.0) {
						v_gsub = gen::div(((v_nb * v_ratio) - gen::floor((v_nb * v_ratio))), (v_dph * v_ratio));
					}
				}
				if (v_rise != 0.0) {
					v_trig = 1.0;
				}
			} else {
				v_ff = gen::clamp((v_f * m_rratio), 0.000001, 0.25);
				if ((m_sync > 0.5) && (v_dph == 0.0)) {
					v_ff = 0.0;
				}
				m_phase = ((v_gate != 0.0) ? (m_phase + v_ff) : m_phase);
				v_reset = 0.0;
				if (v_rise != 0.0) {
					m_phase = 0.0;
					v_reset = 1.0;
				} else if (m_phase >= 1.0) {
					m_phase = (m_phase - 1.0);
					v_reset = 1.0;
					v_gsub = gen::min(gen::div(m_phase, v_ff), 1.0);
				}
				if (v_reset != 0.0) {
					if (v_randomize != 0.0) {
						v_x = (0.1 + ((0.9 * (rng.noise() + 1.0)) * 0.5));
						m_rratio = gen::div(1.0, (v_x * (1.0 + (v_x * (0.5 + (v_x * (0.3333 + (v_x * 0.25))))))));
					}
					v_trig = v_gate;
				}
			}
			v_regularity = ((v_randomize != 0.0) ? 0.0 : 1.0);
		} else {
			v_trig = v_srise;
			v_regularity = (1.0 - ((m_density - 0.48) * 25.0));
		}
		m_beats = ((v_nb > 65536.0) ? (v_nb - 65536.0) : v_nb);
		v_xl = v_in1;
		v_xr = v_in2;
		v_res = ((v_m == 0.0) ? 0.0 : ((v_m == 3.0) ? 2.0 : 1.0));
		v_lpc = ((v_res == 0.0) ? 0.75 : ((v_res == 1.0) ? 0.9 : 0.999));
		v_slg = ((v_res == 0.0) ? 1.75 : ((v_res == 1.0) ? 1.3 : 0.0));
		v_sl = v_xl;
		v_sr = v_xr;
		if (v_slg > 0.0) {
			v_g = gen::div(v_mg, v_slg);
			v_sl = (v_xl + ((m_prevl * v_fb) * v_g));
			v_sr = (v_xr + ((m_prevr * v_fb) * v_g));
		} else {
			v_sl = (v_xl + (((m_prevl * v_fb) * v_fb) * v_mg));
			v_sr = (v_xr + (((m_prevr * v_fb) * v_fb) * v_mg));
		}
		v_pk = gen::min(gen::max(gen::abs(v_sl), gen::abs(v_sr)), 40.0);
		m_lim1 = (m_lim1 + ((v_pk - m_lim1) * ((v_pk > m_lim1) ? 0.1 : gen::div(1.0, v_fs))));
		m_lim1b = (m_lim1b + ((m_lim1 - m_lim1b) * ((m_lim1 > m_lim1b) ? 0.5 : gen::div(1.0, v_fs))));
		v_gn = ((m_lim1b <= 0.95) ? 1.0 : gen::div(0.95, m_lim1b));
		v_sl = (v_sl * v_gn);
		v_sr = (v_sr * v_gn);
		if (v_slg > 0.0) {
			v_a = gen::clamp((v_sl * v_slg), (-3.0), 3.0);
			v_b = gen::clamp((v_sr * v_slg), (-3.0), 3.0);
			v_a = gen::div((v_a * (27.0 + (v_a * v_a))), (27.0 + ((9.0 * v_a) * v_a)));
			v_b = gen::div((v_b * (27.0 + (v_b * v_b))), (27.0 + ((9.0 * v_b) * v_b)));
			v_sl = (v_xl + (v_fb * (v_a - v_xl)));
			v_sr = (v_xr + (v_fb * (v_b - v_xr)));
		}
		v_fc = ((v_m == 0.0) ? 7000.0 : ((v_m == 1.0) ? 9000.0 : ((v_m == 2.0) ? 14000.0 : 20000.0)));
		v_kc = (1.0 - gen::exp(gen::div(((-6.283185307179586) * gen::min(v_fc, (v_fs * 0.45))), v_fs)));
		if (v_m < 3.0) {
			m_wl1 = (m_wl1 + (v_kc * (v_sl - m_wl1)));
			m_wr1 = (m_wr1 + (v_kc * (v_sr - m_wr1)));
			m_wl2 = (m_wl2 + (v_kc * (m_wl1 - m_wl2)));
			m_wr2 = (m_wr2 + (v_kc * (m_wr1 - m_wr2)));
			v_sl = m_wl2;
			v_sr = m_wr2;
		}
		if (v_m == 0.0) {
			v_a = gen::clamp(v_sl, (-1.0), 1.0);
			v_b = gen::clamp(v_sr, (-1.0), 1.0);
			v_a = gen::div((gen::sign(v_a) * gen::log((1.0 + (255.0 * gen::abs(v_a))))), gen::log(256.0));
			v_b = gen::div((gen::sign(v_b) * gen::log((1.0 + (255.0 * gen::abs(v_b))))), gen::log(256.0));
			v_a = (gen::floor(((v_a * 127.0) + 0.5)) / 127.0);
			v_b = (gen::floor(((v_b * 127.0) + 0.5)) / 127.0);
			v_sl = ((gen::sign(v_a) * (gen::pow(256.0, gen::abs(v_a)) - 1.0)) / 255.0);
			v_sr = ((gen::sign(v_b) * (gen::pow(256.0, gen::abs(v_b)) - 1.0)) / 255.0);
		} else if (v_m < 3.0) {
			v_sl = (gen::floor(((gen::clamp(v_sl, (-1.0), 1.0) * 2048.0) + 0.5)) / 2048.0);
			v_sr = (gen::floor(((gen::clamp(v_sr, (-1.0), 1.0) * 2048.0) + 0.5)) / 2048.0);
		}
		if (!(v_frz != 0.0)) {
			m_buf.poke(v_sl, m_w, 0.0);
			m_buf.poke(v_sr, m_w, 1.0);
			m_w = (((m_w + 1.0) >= v_N) ? 0.0 : (m_w + 1.0));
		}
		v_head = (m_w - 1.0);
		if ((v_dmode != 0.0) && (!(m_dprev != 0.0))) {
			for (v_i = 0.0; (v_i < 32.0); v_i = (v_i + 1.0)) {
				m_gr.poke(3.0, v_i, 0.0);
			}
			for (v_i = 0.0; (v_i < 8.0); v_i = (v_i + 1.0)) {
				m_dtap.poke(0.0, v_i, 0.0);
				m_dtap.poke(0.0, v_i, 1.0);
				m_dtap.poke(0.0, v_i, 2.0);
				m_hd.poke(0.0, v_i, 1.0);
			}
		}
		m_dprev = v_dmode;
		if ((v_trig != 0.0) && (!(v_dmode != 0.0))) {
			v_na = 0.0;
			v_best = 0.0;
			v_bestrem = 100000000.0;
			for (v_i = 0.0; (v_i < 32.0); v_i = (v_i + 1.0)) {
				v_rem = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 12.0);
				if (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) < 3.0) {
					v_na = (v_na + 1.0);
				} else {
					v_rem = (-1.0);
				}
				if (v_rem < v_bestrem) {
					v_bestrem = v_rem;
					v_best = v_i;
				}
			}
			v_amp = gen::div(1.0, gen::sqrt((v_na + 1.0)));
			v_spread = gen::min((((((m_trnd + m_srnd) + m_shrnd) + m_prnd) + 1.0) - v_regularity), 1.0);
			v_pspread = ((0.5 * (v_na + 1.0)) * v_spread);
			v_u1 = ((rng.noise() + 1.0) * 0.5);
			v_u2 = ((rng.noise() + 1.0) * 0.5);
			v_pan = (0.5 + ((v_u1 - 0.5) * gen::min((v_pspread * v_u2), 1.0)));
			v_tv = gen::clamp((m_time + ((((rng.noise() + 1.0) * 0.5) - m_time) * m_trnd)), 0.0, 1.0);
			v_sv = gen::clamp((m_size + ((((rng.noise() + 1.0) * 0.5) - m_size) * m_srnd)), 0.0, 1.0);
			v_shv = gen::clamp((m_shape + ((((rng.noise() + 1.0) * 0.5) - m_shape) * m_shrnd)), 0.0, 1.0);
			v_pv = (m_pitch + ((rng.noise() * 24.0) * m_prnd));
			v_glv = m_gliss;
			v_sglv = gen::pow(2.0, (v_glv / 12.0));
			v_rev = ((v_sv < 0.3333333) ? 1.0 : 0.0);
			v_cs = ((v_rev != 0.0) ? ((v_sv * 3.0) * (2.0 - (v_sv * 3.0))) : (1.0 - (1.5 * (v_sv - 0.3333333))));
			v_shortness = gen::min(1.0, (1.025 * v_cs));
			v_dur = ((gen::pow(2.0, (v_shortness * (-9.0))) * 4.0) * v_fs);
			v_speed = (gen::pow(2.0, (v_pv / 12.0)) * ((v_rev != 0.0) ? (-1.0) : 1.0));
			v_delay = ((v_tv * (v_maxd - (2.0 * v_safety))) + v_safety);
			v_sx = ((gen::abs((v_speed * v_sglv)) > gen::abs(v_speed)) ? (v_speed * v_sglv) : v_speed);
			v_cons = (v_sx - ((v_frz != 0.0) ? 0.0 : 1.0));
			if (v_cons != 0.0) {
				v_dur = gen::min(v_dur, gen::div(v_maxd, gen::abs(v_cons)));
			}
			if (v_cons > 0.0) {
				v_delay = gen::max(v_delay, (v_dur * v_cons));
			} else if (v_cons < 0.0) {
				v_delay = gen::min(v_delay, (v_maxd + (v_dur * v_cons)));
			}
			v_g00 = 0.0;
			v_g01 = 0.0;
			v_g10 = 0.0;
			v_g11 = 0.0;
			if (v_pan < 0.5) {
				v_p2 = (v_pan * 2.0);
				v_g00 = v_amp;
				v_g10 = 0.0;
				v_g11 = ((v_p2 * (2.0 - v_p2)) * v_amp);
				v_g01 = (((1.0 - v_p2) * (1.0 + v_p2)) * v_amp);
			} else {
				v_p2 = ((1.0 - v_pan) * 2.0);
				v_g11 = v_amp;
				v_g01 = 0.0;
				v_g00 = ((v_p2 * (2.0 - v_p2)) * v_amp);
				v_g10 = (((1.0 - v_p2) * (1.0 + v_p2)) * v_amp);
			}
			v_sus = gen::max((1.0 - (3.0 * v_shv)), 0.0);
			v_s2 = ((v_shv - 0.33333333) * 1.5);
			if (v_s2 < 0.0) {
				v_s2 = 0.0;
			} else if (v_s2 < 0.5) {
				v_s2 = (((v_s2 * v_s2) * v_s2) * 4.0);
			}
			v_att = v_s2;
			v_relf = ((1.0 - v_att) * (1.0 - v_sus));
			v_ad = gen::max((v_dur * v_att), ((0.0005 * v_fs) * (1.0 + (3.0 * v_sus))));
			v_sd = gen::max((v_dur * v_sus), 2.0);
			v_rd = gen::max((v_dur * v_relf), (0.010 * v_fs));
			v_smooth = ((v_att < 0.5) ? (2.0 * v_att) : (2.0 - (2.0 * v_att)));
			m_gr.poke(0.0, v_best, 0.0);
			v_delay = (v_delay - ((v_speed - ((v_frz != 0.0) ? 0.0 : 1.0)) * v_gsub));
			m_gr.poke(gen::div(v_gsub, v_ad), v_best, 1.0);
			m_gr.poke(gen::div(1.0, v_ad), v_best, 2.0);
			m_gr.poke(gen::div(1.0, v_sd), v_best, 3.0);
			m_gr.poke(gen::div(1.0, v_rd), v_best, 4.0);
			m_gr.poke(v_smooth, v_best, 5.0);
			m_gr.poke(v_delay, v_best, 6.0);
			m_gr.poke(v_speed, v_best, 7.0);
			m_gr.poke(v_g00, v_best, 8.0);
			m_gr.poke(v_g01, v_best, 9.0);
			m_gr.poke(v_g10, v_best, 10.0);
			m_gr.poke(v_g11, v_best, 11.0);
			m_gr.poke(gen::floor(v_dur), v_best, 12.0);
			m_gr.poke(1.0, v_best, 13.0);
			m_gr.poke(0.0, v_best, 14.0);
			m_gr.poke(v_glv, v_best, 15.0);
			m_gr.poke(gen::div(1.0, gen::max(v_dur, 1.0)), v_best, 16.0);
			m_gr.poke(v_gsub, v_best, 17.0);
			if (v_na >= 28.0) {
				v_inst = (0.005 * v_fs);
				v_nx = (-1.0);
				v_nrem = 100000000.0;
				for (v_i = 0.0; (v_i < 32.0); v_i = (v_i + 1.0)) {
					if ((v_i != v_best) && (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) < 3.0)) {
						v_rem = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 12.0);
						if (v_rem < v_nrem) {
							v_nrem = v_rem;
							v_nx = v_i;
						}
					}
				}
				if ((v_nx >= 0.0) && (v_nrem > v_inst)) {
					m_gr.poke(gen::div(1.0, v_inst), v_nx, 14.0);
					m_gr.poke(gen::floor((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_nx, 13.0) * v_inst)), v_nx, 12.0);
				}
			}
		}
		v_gl = 0.0;
		v_grr = 0.0;
		for (v_i = 0.0; (v_i < 32.0); v_i = (v_i + 1.0)) {
			v_st = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0);
			if ((v_st < 3.0) && (!(v_dmode != 0.0))) {
				v_spd = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 7.0);
				v_gls = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 15.0);
				if (v_gls != 0.0) {
					v_el = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 17.0);
					v_spd = (v_spd * gen::pow(2.0, ((v_gls * gen::min((v_el * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 16.0)), 1.0)) / 12.0)));
					m_gr.poke((v_el + 1.0), v_i, 17.0);
				}
				v_dl = ((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 6.0) - v_spd) + ((v_frz != 0.0) ? 0.0 : 1.0));
				if ((v_dl < 0.0) || (v_dl >= v_maxd)) {
					m_gr.poke(3.0, v_i, 0.0);
				} else {
					m_gr.poke(v_dl, v_i, 6.0);
					v_gph = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 1.0);
					v_env = 1.0;
					if (v_st != 1.0) {
						v_t = ((v_st == 0.0) ? v_gph : (1.0 - v_gph));
						v_bs = ((v_st == 0.0) ? v_t : (((v_t * v_t) * v_t) * v_t));
						v_env = (v_bs + ((((v_t * v_t) * (3.0 - (2.0 * v_t))) - v_bs) * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 5.0)));
					}
					v_inc = m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, (2.0 + v_st));
					v_gph = (v_gph + v_inc);
					if (v_gph >= 1.0) {
						v_tt = gen::div((v_gph - 1.0), v_inc);
						v_st = (v_st + 1.0);
						v_gph = ((v_st < 3.0) ? (v_tt * m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, (2.0 + v_st))) : 0.0);
					}
					v_stv = (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 13.0) - m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 14.0));
					if (v_stv <= 0.0) {
						v_st = 3.0;
					}
					m_gr.poke(v_st, v_i, 0.0);
					m_gr.poke(v_gph, v_i, 1.0);
					m_gr.poke(v_stv, v_i, 13.0);
					m_gr.poke((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 12.0) - 1.0), v_i, 12.0);
					v_dd = gen::min(v_dl, (v_maxd - v_dl));
					v_env = ((v_env * gen::max(v_stv, 0.0)) * gen::min((v_dd / 256.0), 1.0));
					v_idx = (v_head - v_dl);
					v_a = m_buf.peek<gen::Interp::Cubic, gen::Bound::Wrap>(v_idx, 0.0);
					v_b = m_buf.peek<gen::Interp::Cubic, gen::Bound::Wrap>(v_idx, 1.0);
					v_gl = (v_gl + (v_env * ((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 8.0) * v_a) + (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 9.0) * v_b))));
					v_grr = (v_grr + (v_env * ((m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 10.0) * v_a) + (m_gr.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 11.0) * v_b))));
				}
			}
		}
		if (v_dmode != 0.0) {
			m_twp = (m_twp + gen::div(0.4, v_fs));
			if (m_twp >= 1.0) {
				m_twp = (m_twp - 1.0);
				m_twa = m_twb;
				m_twb = rng.noise();
			}
			m_swp = (m_swp + gen::div(0.4, v_fs));
			if (m_swp >= 1.0) {
				m_swp = (m_swp - 1.0);
				m_swa = m_swb;
				m_swb = rng.noise();
			}
			v_timew = gen::clamp((m_time + (m_trnd * (m_twa + ((((m_twb - m_twa) * m_twp) * m_twp) * (3.0 - (2.0 * m_twp)))))), 0.0, 1.0);
			v_shapew = gen::clamp((m_shape + (m_shrnd * (m_swa + ((((m_swb - m_swa) * m_swp) * m_swp) * (3.0 - (2.0 * m_swp)))))), 0.0, 1.0);
			m_dsh = (m_dsh + (0.002 * ((v_shapew * 0.995) - m_dsh)));
			m_dsp = (m_dsp + (0.002 * (gen::pow(2.0, (m_pitch / 12.0)) - m_dsp)));
			m_dbw = (m_dbw + (0.002 * (m_size - m_dbw)));
			m_ddn = (m_ddn + (0.0025 * (m_density - m_ddn)));
			v_synced = (((m_sync > 0.5) || (m_latch < 0.5)) ? 1.0 : 0.0);
			v_r0 = 1.0;
			v_r1 = 0.77;
			v_tg0 = 1.0;
			v_tg1 = 0.0;
			if (v_synced != 0.0) {
				m_cnext = (m_cnext + 1.0);
				m_cfade = gen::min((m_cfade + m_cfinc), 1.0);
				v_tk = (((m_sync > 0.5) && (v_btick != 0.0)) ? 1.0 : 0.0);
				v_tp = (((v_srise != 0.0) && (m_latch < 0.5)) ? 1.0 : 0.0);
				if ((v_tk != 0.0) || (v_tp != 0.0)) {
					if (m_cnext < (4.0 * v_fs)) {
						v_iv = m_cnext;
						v_ja = (0.001 * v_fs);
						v_big = ((gen::abs((v_iv - m_ci1)) > v_ja) ? 1.0 : 0.0);
						v_small = ((gen::abs((m_cavg - m_ci1)) > (m_cjit * v_ja)) ? 1.0 : 0.0);
						if (v_big != 0.0) {
							m_cjit = 1.0;
							m_cavg = v_iv;
						} else {
							m_cavg = (m_cavg + (0.1 * (v_iv - m_cavg)));
							m_cjit = gen::max(0.05, (m_cjit * 0.95));
						}
						m_csched = (((((m_csched != 0.0) || (v_tp != 0.0)) || (v_big != 0.0)) || (v_small != 0.0)) ? 1.0 : 0.0);
					}
					m_cnext = 0.0;
				}
				if ((m_csched != 0.0) && ((v_tp != 0.0) || (m_cfade >= 1.0))) {
					m_crot = (1.0 - m_crot);
					m_ci0 = m_ci1;
					m_ci1 = m_cavg;
					m_cfade = 0.0;
					m_cfinc = gen::clamp(gen::div(2.0, m_cavg), gen::div(1.0, (0.25 * v_fs)), gen::div(1.0, (0.02 * v_fs)));
					m_csched = 0.0;
				}
				v_rt = (m_ddn * 20.0);
				v_rix = gen::min(gen::floor(v_rt), 20.0);
				v_rf = (v_rt - v_rix);
				v_rf = gen::clamp((((v_rf - 0.5) * ((m_ddn < 0.5) ? 4.0 : 1.5)) + 0.5), 0.0, 1.0);
				v_ka = m_kr.peek<gen::Interp::None, gen::Bound::Ignore>(v_rix, 0.0);
				v_kb = m_kr.peek<gen::Interp::None, gen::Bound::Ignore>((v_rix + 1.0), 0.0);
				if (gen::mod(v_rix, 2.0) == 0.0) {
					v_r0 = v_ka;
					v_r1 = v_kb;
					v_tg0 = (1.0 - v_rf);
					v_tg1 = v_rf;
				} else {
					v_r1 = v_ka;
					v_r0 = v_kb;
					v_tg1 = (1.0 - v_rf);
					v_tg0 = v_rf;
				}
			} else {
				v_ni = gen::max(68.0, (v_maxd * gen::pow(2.0, ((-gen::abs((m_ddn - 0.5))) * 18.0))));
				v_lpk = gen::clamp(gen::div(10.0, v_ni), 0.005, 0.7);
				m_ci0 = (m_ci0 + (v_lpk * (v_ni - m_ci0)));
				m_ci1 = m_ci0;
				m_cfade = 1.0;
				m_crot = 0.0;
				m_cnext = 1.0;
				m_tmph = gen::wrap((m_tmph + gen::div(0.17, v_fs)), 0.0, 1.0);
				v_tmod = (0.5 + (0.5 * gen::sin((6.283185307179586 * m_tmph))));
				v_fto = (gen::clamp(((m_ddn - 0.5) * 25.0), 0.0, 1.0) * (0.25 + (0.75 * v_tmod)));
				v_tg0 = (1.0 - (v_fto * 0.2));
				v_tg1 = (v_fto * 0.8);
			}
			v_retrig = (((m_cfade == 0.0) && (m_cnext == 0.0)) ? 1.0 : 0.0);
			v_nii = (1.0 - m_crot);
			v_iv0 = ((m_crot == 0.0) ? m_ci0 : m_ci1);
			v_gk0 = ((m_crot == 1.0) ? m_cfade : (1.0 - m_cfade));
			v_iv1 = ((m_crot == 0.0) ? m_ci1 : m_ci0);
			v_gk1 = ((m_crot == 0.0) ? m_cfade : (1.0 - m_cfade));
			if (v_frz != 0.0) {
				if (!(m_dfz != 0.0)) {
					for (v_i = 0.0; (v_i < 8.0); v_i = (v_i + 1.0)) {
						m_hd.poke(0.0, v_i, 1.0);
					}
				}
				if (v_retrig != 0.0) {
					for (v_i = 0.0; (v_i < 2.0); v_i = (v_i + 1.0)) {
						m_hd.poke(0.0, ((v_nii * 2.0) + v_i), 1.0);
						m_hd.poke(0.0, (((v_nii * 2.0) + v_i) + 4.0), 1.0);
					}
				}
				m_sis = (m_sis + (0.0025 * ((1.005 * v_timew) - m_sis)));
				for (v_i = 0.0; (v_i < 4.0); v_i = (v_i + 1.0)) {
					v_k = gen::floor((v_i / 2.0));
					v_rr2 = gen::mod(v_i, 2.0);
					v_ivk = ((v_k == 0.0) ? v_iv0 : v_iv1);
					v_gkk = ((v_k == 0.0) ? v_gk0 : v_gk1);
					v_rtk = ((v_rr2 == 0.0) ? v_r0 : v_r1);
					v_tgk = ((v_rr2 == 0.0) ? v_tg0 : v_tg1);
					v_remm = m_hd.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 1.0);
					v_nh = (-1.0);
					v_midp = m_hd.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 2.0);
					if (v_remm <= 0.0) {
						v_nh = v_i;
					} else if (v_remm == v_midp) {
						v_nh = (v_i + 4.0);
					}
					if (v_nh >= 0.0) {
						v_sd = gen::max(64.0, gen::floor((v_ivk * v_rtk)));
						v_ns = gen::max(1.0, gen::floor(gen::div(v_maxd, v_sd)));
						v_six = gen::clamp(gen::floor((m_sis * v_ns)), 0.0, (v_ns - 1.0));
						m_hd.poke(((v_sd * v_six) + 68.0), v_nh, 0.0);
						m_hd.poke(v_sd, v_nh, 1.0);
						m_hd.poke(gen::floor((v_sd / 2.0)), v_nh, 2.0);
						m_hd.poke(0.0, v_nh, 3.0);
						m_hd.poke(gen::div(1.0, v_sd), v_nh, 4.0);
						m_hd.poke((v_tgk * v_gkk), v_nh, 5.0);
					}
					for (v_sv2 = 0.0; (v_sv2 < 2.0); v_sv2 = (v_sv2 + 1.0)) {
						v_h = (v_i + (4.0 * v_sv2));
						v_tix = ((2.0 * v_i) + v_sv2);
						v_rm = m_hd.peek<gen::Interp::None, gen::Bound::Ignore>(v_h, 1.0);
						if (v_rm <= 0.0) {
							m_dtap.poke(0.0, v_tix, 0.0);
							m_dtap.poke(0.0, v_tix, 1.0);
						} else {
							v_hp = m_hd.peek<gen::Interp::None, gen::Bound::Ignore>(v_h, 3.0);
							v_hev = ((v_sv2 == 1.0) ? f_slaveenv(v_hp, m_dsh) : f_headenv(v_hp, m_dsh));
							m_dtap.poke(gen::min((m_hd.peek<gen::Interp::None, gen::Bound::Ignore>(v_h, 0.0) + v_rm), v_maxd), v_tix, 0.0);
							m_dtap.poke((m_hd.peek<gen::Interp::None, gen::Bound::Ignore>(v_h, 5.0) * v_hev), v_tix, 1.0);
							m_hd.poke((v_rm - 1.0), v_h, 1.0);
							m_hd.poke((v_hp + m_hd.peek<gen::Interp::None, gen::Bound::Ignore>(v_h, 4.0)), v_h, 3.0);
						}
					}
				}
			} else {
				if (m_dfz != 0.0) {
					for (v_i = 0.0; (v_i < 8.0); v_i = (v_i + 1.0)) {
						m_dtap.poke(0.0, v_i, 2.0);
					}
				}
				if (v_retrig != 0.0) {
					for (v_i = 0.0; (v_i < 4.0); v_i = (v_i + 1.0)) {
						m_dtap.poke(0.0, ((v_nii * 4.0) + v_i), 2.0);
					}
				}
				m_mlp = (m_mlp + (0.01 * ((1.005 * v_timew) - m_mlp)));
				v_mu = gen::clamp(((m_mlp * 15.0) + 1.0), 1.0, 16.0);
				v_mi = gen::floor(v_mu);
				v_mf = gen::clamp((0.5 + (8.0 * ((v_mu - v_mi) - 0.5))), 0.0, 1.0);
				for (v_t = 0.0; (v_t < 8.0); v_t = (v_t + 1.0)) {
					v_k = gen::floor((v_t / 4.0));
					v_rr2 = gen::mod(gen::floor((v_t / 2.0)), 2.0);
					v_tp2 = gen::mod(v_t, 2.0);
					v_ix = (((2.0 * v_rr2) + ((gen::mod(v_mi, 2.0) == 1.0) ? v_tp2 : (1.0 - v_tp2))) + (v_k * 4.0));
					v_ivk = ((v_k == 0.0) ? v_iv0 : v_iv1);
					v_gkk = ((v_k == 0.0) ? v_gk0 : v_gk1);
					v_rtk = ((v_rr2 == 0.0) ? v_r0 : v_r1);
					v_tgk = ((v_rr2 == 0.0) ? v_tg0 : v_tg1);
					v_dt = gen::clamp(((v_ivk * v_rtk) * (v_mi + v_tp2)), 68.0, v_maxd);
					v_ep = m_dtap.peek<gen::Interp::None, gen::Bound::Ignore>(v_ix, 2.0);
					v_env = f_tapenv(v_ep, m_dsh);
					v_ep = (v_ep + gen::div(1.0, v_dt));
					if (v_ep >= 1.0) {
						v_ep = (v_ep - 1.0);
					}
					m_dtap.poke(v_ep, v_ix, 2.0);
					v_rfd = ((v_tp2 != 0.0) ? v_mf : (1.0 - v_mf));
					m_dtap.poke(v_dt, v_ix, 0.0);
					m_dtap.poke((((v_tgk * v_rfd) * v_gkk) * v_env), v_ix, 1.0);
				}
			}
			v_pg = gen::clamp((100.0 * (gen::abs((m_dsp - 1.0)) - 0.01)), 0.0, 1.0);
			v_ml = 0.0;
			v_mr = 0.0;
			for (v_t = 0.0; (v_t < 8.0); v_t = (v_t + 1.0)) {
				v_dd = m_dtap.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
				v_ga = m_dtap.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 1.0);
				if ((v_dd > 0.0) && (v_ga != 0.0)) {
					if (v_pg < 1.0) {
						v_idx = (v_head - v_dd);
						v_ml = (v_ml + ((v_ga * (1.0 - v_pg)) * m_buf.peek<gen::Interp::Cubic, gen::Bound::Wrap>(v_idx, 0.0)));
						v_mr = (v_mr + ((v_ga * (1.0 - v_pg)) * m_buf.peek<gen::Interp::Cubic, gen::Bound::Wrap>(v_idx, 1.0)));
					}
					if (v_pg > 0.0) {
						v_pp = (m_dtap.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 4.0) + (m_dsp - 1.0));
						if (v_pp >= 2048.0) {
							v_pp = (v_pp - 2048.0);
						} else if (v_pp < 0.0) {
							v_pp = (v_pp + 2048.0);
						}
						m_dtap.poke(v_pp, v_t, 4.0);
						v_d2 = gen::max(2049.0, (v_dd + 1024.0));
						v_q = (v_pp + 1024.0);
						if (v_q >= 2048.0) {
							v_q = (v_q - 2048.0);
						}
						v_tr = ((v_pp < 1024.0) ? (v_pp / 1024.0) : (2.0 - (v_pp / 1024.0)));
						v_h1 = (v_head - (v_d2 - v_pp));
						v_h2 = (v_head - (v_d2 - v_q));
						v_a1 = m_buf.peek<gen::Interp::Cubic, gen::Bound::Wrap>(v_h1, 0.0);
						v_b1 = m_buf.peek<gen::Interp::Cubic, gen::Bound::Wrap>(v_h1, 1.0);
						v_a2 = m_buf.peek<gen::Interp::Cubic, gen::Bound::Wrap>(v_h2, 0.0);
						v_b2 = m_buf.peek<gen::Interp::Cubic, gen::Bound::Wrap>(v_h2, 1.0);
						v_ml = (v_ml + (((v_a2 + ((v_a1 - v_a2) * v_tr)) * v_ga) * v_pg));
						v_mr = (v_mr + (((v_b2 + ((v_b1 - v_b2) * v_tr)) * v_ga) * v_pg));
					}
				}
			}
			v_amt = gen::abs(((2.0 * m_dbw) - 1.0));
			v_oct = ((m_dbw < 0.5) ? ((-7.0) + (m_dbw * 10.0)) : ((-8.0) + ((m_dbw - 0.5) * 10.0)));
			v_fq = (0.49 * gen::pow(2.0, v_oct));
			v_qq = (1.0 + ((16.0 * v_amt) * v_fq));
			v_wsq = (v_amt * (2.0 - v_amt));
			v_wam = (v_wsq * (2.0 - v_wsq));
			v_gg = gen::tan((3.141592653589793 * v_fq));
			v_rq = gen::div(1.0, v_qq);
			v_hh = gen::div(1.0, ((1.0 + (v_rq * v_gg)) + (v_gg * v_gg)));
			v_hpl = ((((v_ml - (v_rq * m_s1l)) - (v_gg * m_s1l)) - m_s2l) * v_hh);
			v_bpl = ((v_gg * v_hpl) + m_s1l);
			m_s1l = ((v_gg * v_hpl) + v_bpl);
			v_lpl = ((v_gg * v_bpl) + m_s2l);
			m_s2l = ((v_gg * v_bpl) + v_lpl);
			v_hpr = ((((v_mr - (v_rq * m_s1r)) - (v_gg * m_s1r)) - m_s2r) * v_hh);
			v_bpr = ((v_gg * v_hpr) + m_s1r);
			m_s1r = ((v_gg * v_hpr) + v_bpr);
			v_lpr = ((v_gg * v_bpr) + m_s2r);
			m_s2r = ((v_gg * v_bpr) + v_lpr);
			v_wl = ((m_dbw < 0.5) ? v_lpl : v_hpl);
			v_wr = ((m_dbw < 0.5) ? v_lpr : v_hpr);
			v_gl = (v_ml + ((v_wl - v_ml) * v_wam));
			v_grr = (v_mr + ((v_wr - v_mr) * v_wam));
		}
		m_dfz = v_frz;
		if (v_m < 3.0) {
			m_ol1 = (m_ol1 + (v_kc * (v_gl - m_ol1)));
			m_or1 = (m_or1 + (v_kc * (v_grr - m_or1)));
			m_ol2 = (m_ol2 + (v_kc * (m_ol1 - m_ol2)));
			m_or2 = (m_or2 + (v_kc * (m_or1 - m_or2)));
			v_gl = m_ol2;
			v_grr = m_or2;
		}
		v_kdc = (1.0 - gen::exp(gen::div(((-6.283185307179586) * 40.0), v_fs)));
		m_dcl = (m_dcl + (v_kdc * (v_gl - m_dcl)));
		m_dcr = (m_dcr + (v_kdc * (v_grr - m_dcr)));
		m_prevl = (m_prevl + (v_lpc * ((v_gl - m_dcl) - m_prevl)));
		m_prevr = (m_prevr + (v_lpc * ((v_grr - m_dcr) - m_prevr)));
		v_dryl = v_xl;
		v_dryr = v_xr;
		if (v_m == 2.0) {
			v_dryl = (gen::floor((gen::clamp(v_xl, (-1.0), 1.0) * 4096.0)) / 4096.0);
			v_dryr = (gen::floor((gen::clamp(v_xr, (-1.0), 1.0) * 4096.0)) / 4096.0);
		} else if (v_m == 0.0) {
			v_a = gen::clamp(v_xl, (-1.0), 1.0);
			v_b = gen::clamp(v_xr, (-1.0), 1.0);
			v_a = (gen::floor(((gen::div((gen::sign(v_a) * gen::log((1.0 + (255.0 * gen::abs(v_a))))), gen::log(256.0)) * 127.0) + 0.5)) / 127.0);
			v_b = (gen::floor(((gen::div((gen::sign(v_b) * gen::log((1.0 + (255.0 * gen::abs(v_b))))), gen::log(256.0)) * 127.0) + 0.5)) / 127.0);
			v_dryl = ((gen::sign(v_a) * (gen::pow(256.0, gen::abs(v_a)) - 1.0)) / 255.0);
			v_dryr = ((gen::sign(v_b) * (gen::pow(256.0, gen::abs(v_b)) - 1.0)) / 255.0);
		}
		v_dw = m_sdw;
		v_kd = (((1.0 - v_dw) * (1.0 + v_dw)) * 0.75);
		v_kw = (((v_dw * (2.0 - v_dw)) * 1.5) * v_wetfade);
		v_yl = ((v_kd * v_dryl) + (v_kw * v_gl));
		v_yr = ((v_kd * v_dryr) + (v_kw * v_grr));
		if (v_m == 0.0) {
			if (m_rmf == 0.0) {
				m_rmf = gen::div(0.125, v_fs);
			}
			v_rmprev = m_rmph;
			m_rmph = (m_rmph + m_rmf);
			if (m_rmph >= 1.0) {
				m_rmph = (m_rmph - 1.0);
			}
			v_rm = (0.5 + (0.5 * gen::sin((6.283185307179586 * m_rmph))));
			if ((m_rmph >= 0.25) && (v_rmprev < 0.25)) {
				m_rmf = gen::div((0.05 + (((rng.noise() + 1.0) * 0.5) * 0.2)), v_fs);
			}
			v_fmw = (0.5 + ((1.5 * v_rm) * v_rm));
			v_amt = (1.0 - (0.4 * v_rm));
			m_wowph = gen::wrap((m_wowph + (gen::div(0.23, v_fs) * v_fmw)), 0.0, 1.0);
			m_flph = gen::wrap((m_flph + gen::div(1.99, v_fs)), 0.0, 1.0);
			v_wow = (0.5 + (0.5 * gen::sin((6.283185307179586 * m_wowph))));
			v_flt = (0.5 + (0.5 * gen::sin((6.283185307179586 * m_flph))));
			v_wd = (((1.0 + (((105.0 * v_wow) + (17.0 * v_flt)) * v_amt)) * v_fs) / 24000.0);
			m_wfl.write(v_yl);
			m_wfr.write(v_yr);
			v_yl = m_wfl.read<gen::Interp::Linear>(v_wd);
			v_yr = m_wfr.read<gen::Interp::Linear>(v_wd);
		} else {
			m_wfl.write(v_yl);
			m_wfr.write(v_yr);
		}
		v_pk = gen::min(gen::max(gen::abs(v_yl), gen::abs(v_yr)), 40.0);
		m_lim2 = (m_lim2 + ((v_pk - m_lim2) * ((v_pk > m_lim2) ? 0.1 : gen::div(1.0, (v_fs * 4.0)))));
		m_lim2b = (m_lim2b + ((m_lim2 - m_lim2b) * ((m_lim2 > m_lim2b) ? 0.5 : gen::div(1.0, (v_fs * 4.0)))));
		v_gn = ((m_lim2b <= 0.9) ? 1.0 : gen::div(0.9, m_lim2b));
		v_yl = (v_yl * v_gn);
		v_yr = (v_yr * v_gn);
		v_caveman = ((v_m != 3.0) ? 1.0 : 0.0);
		v_rr = m_srev;
		v_rmix = ((v_rr * v_rr) * 0.9);
		v_rt3 = ((v_rr * v_rr) * v_rr);
		v_krt = ((v_caveman != 0.0) ? (0.45 + (0.5 * v_rt3)) : (0.3 + (0.6 * v_rt3)));
		v_klp = ((v_caveman != 0.0) ? 0.4 : ((v_m == 2.0) ? 0.75 : 0.6));
		v_kap = 0.625;
		v_ig = (0.2 * (1.0 - (0.333 * v_krt)));
		v_og = gen::div(0.4, v_ig);
		v_ssq = (v_rmix * (2.0 - v_rmix));
		v_send = ((v_ssq * (2.0 - v_ssq)) * v_ig);
		v_rdry = ((1.0 - v_rmix) * (1.0 + v_rmix));
		m_rwp = (m_rwp - 1.0);
		if (m_rwp < 0.0) {
			m_rwp = (m_rwp + 32768.0);
		}
		m_lfo1 = gen::wrap((m_lfo1 + gen::div(0.5, v_fs)), 0.0, 1.0);
		m_lfo2 = gen::wrap((m_lfo2 + gen::div(0.3, v_fs)), 0.0, 1.0);
		v_l1 = (0.5 + (0.5 * gen::cos((6.283185307179586 * m_lfo1))));
		v_l2 = (0.5 + (0.5 * gen::cos((6.283185307179586 * m_lfo2))));
		v_o = (10.0 + (80.0 * v_l1));
		v_oi = gen::floor(v_o);
		v_of = (v_o - v_oi);
		v_a = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>((m_rwp + v_oi), 0.0);
		v_b = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + v_oi) + 1.0), 0.0);
		v_acc = (v_a + ((v_b - v_a) * v_of));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 100.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_yl + v_yr) * v_send);
		v_r = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 0.0) + 149.0), 0.0);
		v_acc = (v_acc + (v_r * v_kap));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 0.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_acc * (-v_kap)) + v_r);
		v_r = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 151.0) + 213.0), 0.0);
		v_acc = (v_acc + (v_r * v_kap));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 151.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_acc * (-v_kap)) + v_r);
		v_r = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 366.0) + 318.0), 0.0);
		v_acc = (v_acc + (v_r * v_kap));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 366.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_acc * (-v_kap)) + v_r);
		v_r = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 686.0) + 526.0), 0.0);
		v_acc = (v_acc + (v_r * v_kap));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 686.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_acc * (-v_kap)) + v_r);
		v_apout = v_acc;
		v_o = (6261.0 + (50.0 * v_l2));
		v_oi = gen::floor(v_o);
		v_of = (v_o - v_oi);
		v_a = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 15314.0) + v_oi), 0.0);
		v_b = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>((((m_rwp + 15314.0) + v_oi) + 1.0), 0.0);
		v_acc = (v_apout + ((v_a + ((v_b - v_a) * v_of)) * v_krt));
		m_rlp1 = (m_rlp1 + (v_klp * (v_acc - m_rlp1)));
		v_acc = m_rlp1;
		v_r = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 1214.0) + 2181.0), 0.0);
		v_acc = (v_acc + (v_r * (-v_kap)));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 1214.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_acc * v_kap) + v_r);
		v_r = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 3397.0) + 2689.0), 0.0);
		v_acc = (v_acc + (v_r * v_kap));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 3397.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_acc * (-v_kap)) + v_r);
		m_rv.poke(v_acc, gen::wrap((m_rwp + 6088.0), 0.0, 32768.0), 0.0);
		v_wetl = v_acc;
		v_o = (4460.0 + (40.0 * v_l1));
		v_oi = gen::floor(v_o);
		v_of = (v_o - v_oi);
		v_a = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 6088.0) + v_oi), 0.0);
		v_b = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>((((m_rwp + 6088.0) + v_oi) + 1.0), 0.0);
		v_acc = (v_apout + ((v_a + ((v_b - v_a) * v_of)) * v_krt));
		m_rlp2 = (m_rlp2 + (v_klp * (v_acc - m_rlp2)));
		v_acc = m_rlp2;
		v_r = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 10590.0) + 2524.0), 0.0);
		v_acc = (v_acc + (v_r * v_kap));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 10590.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_acc * (-v_kap)) + v_r);
		v_r = m_rv.peek<gen::Interp::None, gen::Bound::Wrap>(((m_rwp + 13116.0) + 2196.0), 0.0);
		v_acc = (v_acc + (v_r * (-v_kap)));
		m_rv.poke(v_acc, gen::wrap((m_rwp + 13116.0), 0.0, 32768.0), 0.0);
		v_acc = ((v_acc * v_kap) + v_r);
		m_rv.poke(v_acc, gen::wrap((m_rwp + 15314.0), 0.0, 32768.0), 0.0);
		v_wetr = v_acc;
		v_yl = ((v_yl * v_rdry) + (v_wetl * v_og));
		v_yr = ((v_yr * v_rdry) + (v_wetr * v_og));
		v_pk = gen::min(gen::max(gen::abs(v_yl), gen::abs(v_yr)), 40.0);
		m_lim3 = (m_lim3 + ((v_pk - m_lim3) * ((v_pk > m_lim3) ? 0.1 : gen::div(1.0, (v_fs * 6.0)))));
		m_lim3b = (m_lim3b + ((m_lim3 - m_lim3b) * ((m_lim3 > m_lim3b) ? 0.5 : gen::div(1.0, (v_fs * 6.0)))));
		v_gn = ((m_lim3b <= 0.9) ? 1.0 : gen::div(0.9, m_lim3b));
		v_out1 = ((v_yl * v_gn) * m_slev);
		v_out2 = ((v_yr * v_gn) * m_slev);
		v_out3 = m_w;
		v_out4 = v_maxd;
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_etri(double v_p, double v_w) noexcept
	{
		return ((v_w <= 0.0) ? (1.0 - v_p) : ((v_p < v_w) ? gen::div(v_p, v_w) : (1.0 - gen::div((v_p - v_w), (1.0 - v_w)))));
	}
	double f_pwi(double v_x) noexcept
	{
		double v_ix = 0.0, v_fr = 0.0, v_a = 0.0, v_b = 0.0;
		v_ix = gen::floor((v_x * 5.0));
		v_fr = ((v_x * 5.0) - v_ix);
		v_a = ((v_ix == 0.0) ? 0.0 : ((v_ix == 1.0) ? 0.001 : ((v_ix == 2.0) ? 0.01 : ((v_ix == 3.0) ? 0.5 : ((v_ix == 4.0) ? 0.75 : 0.999)))));
		v_b = ((v_ix == 0.0) ? 0.001 : ((v_ix == 1.0) ? 0.01 : ((v_ix == 2.0) ? 0.5 : ((v_ix == 3.0) ? 0.75 : 0.999))));
		return (v_a + ((v_b - v_a) * v_fr));
	}
	double f_tapenv(double v_p, double v_sh) noexcept
	{
		return ((v_sh < 0.2) ? (1.0 + (((f_etri(v_p, 0.001) - 1.0) * v_sh) * 5.0)) : f_etri(v_p, f_pwi(v_sh)));
	}
	double f_headenv(double v_p, double v_sh) noexcept
	{
		double v_sq = 0.0;
		v_sq = gen::min((100.0 * f_etri(v_p, 0.5)), 1.0);
		return ((v_sh < 0.2) ? (v_sq + (((f_etri(v_p, 0.001) - v_sq) * v_sh) * 5.0)) : f_etri(v_p, f_pwi(v_sh)));
	}
	double f_slaveenv(double v_p, double v_sh) noexcept
	{
		double v_ix = 0.0, v_fr = 0.0, v_t = 0.0;
		v_ix = gen::floor((v_sh * 5.0));
		v_fr = ((v_sh * 5.0) - v_ix);
		v_t = f_etri(v_p, 0.5);
		return ((v_ix == 2.0) ? (v_t * v_fr) : ((v_ix == 3.0) ? (v_t * (1.0 - v_fr)) : 0.0));
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_time = 0.3;
	double m_size = 0.55;
	double m_shape = 0.5;
	double m_pitch = 0.0;
	double m_trnd = 0.0;
	double m_srnd = 0.0;
	double m_shrnd = 0.0;
	double m_prnd = 0.0;
	double m_density = 0.3;
	double m_ratioi = 3.0;
	double m_seed = 0.0;
	double m_latch = 1.0;
	double m_freeze = 0.0;
	double m_sync = 0.0;
	double m_media = 3.0;
	double m_feedback = 0.0;
	double m_drywet = 0.5;
	double m_reverb = 0.0;
	double m_level = 1.0;
	double m_mode = 0.0;
	double m_gliss = 0.0;
	double m_w = 0.0;
	double m_phase = 0.0;
	double m_rratio = 1.0;
	double m_gateprev = 0.0;
	double m_seedprev = 0.0;
	double m_beats = 0.0;
	double m_php = 0.0;
	double m_prevl = 0.0;
	double m_prevr = 0.0;
	double m_dcl = 0.0;
	double m_dcr = 0.0;
	double m_lim1 = 0.5;
	double m_lim1b = 0.5;
	double m_lim2 = 0.5;
	double m_lim2b = 0.5;
	double m_lim3 = 0.5;
	double m_lim3b = 0.5;
	double m_wl1 = 0.0;
	double m_wr1 = 0.0;
	double m_wl2 = 0.0;
	double m_wr2 = 0.0;
	double m_ol1 = 0.0;
	double m_or1 = 0.0;
	double m_ol2 = 0.0;
	double m_or2 = 0.0;
	double m_sfb = 0.0;
	double m_sdw = 0.5;
	double m_slev = 1.0;
	double m_srev = 0.0;
	double m_rmph = 0.0;
	double m_rmf = 0.0;
	double m_wowph = 0.0;
	double m_flph = 0.0;
	double m_rwp = 0.0;
	double m_lfo1 = 0.0;
	double m_lfo2 = 0.0;
	double m_rlp1 = 0.0;
	double m_rlp2 = 0.0;
	double m_dtr = (-1.5);
	double m_dprev = 0.0;
	double m_dfz = 0.0;
	double m_kinit = 0.0;
	double m_ci0 = 0.0;
	double m_ci1 = 0.0;
	double m_cavg = 0.0;
	double m_cfade = 1.0;
	double m_cfinc = 0.0;
	double m_crot = 0.0;
	double m_cnext = 1.0;
	double m_csched = 0.0;
	double m_cjit = 1.0;
	double m_tmph = 0.0;
	double m_mlp = 0.0;
	double m_sis = 0.0;
	double m_dsh = 0.5;
	double m_dsp = 1.0;
	double m_dbw = 0.5;
	double m_ddn = 0.3;
	double m_s1l = 0.0;
	double m_s2l = 0.0;
	double m_s1r = 0.0;
	double m_s2r = 0.0;
	double m_twp = 0.0;
	double m_twa = 0.0;
	double m_twb = 1.0;
	double m_swp = 0.0;
	double m_swa = 0.0;
	double m_swb = 1.0;
	gen::Data<32, 18> m_gr;
	gen::Data<8, 6> m_dtap;
	gen::Data<8, 6> m_hd;
	gen::Data<22, 1> m_kr;
	gen::Data<32768, 1> m_rv;
	gen::Delay<2048> m_wfl;
	gen::Delay<2048> m_wfr;
	gen::Buffer m_buf;
};
