// Generato da tools/genexpr2cpp.js a partire da dsp/shatter/shatter.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class ShatterEngine
{
public:
	enum Param { p_bt, p_play, p_tempo, p_steps, p_stb, p_loop, p_sc, p_qz, p_trg, p_gated, p_held, p_pat, p_seed, p_chance, p_chaos, p_mfil, p_mixp, p_lev, p_solo, p_rev, p_ofs, p_pu0, p_pu1, p_pu2, p_pu3, p_pu4, p_pu5, p_pu6, p_pu7, p_pu8, p_pu9, numParams };
	static constexpr int numIns = 2, numOuts = 15;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_bt: m_bt = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			case p_tempo: m_tempo = gen::clamp(v, -1e30, 1e30); break;
			case p_steps: m_steps = gen::clamp(v, -1e30, 1e30); break;
			case p_stb: m_stb = gen::clamp(v, -1e30, 1e30); break;
			case p_loop: m_loop = gen::clamp(v, -1e30, 1e30); break;
			case p_sc: m_sc = gen::clamp(v, -1e30, 1e30); break;
			case p_qz: m_qz = gen::clamp(v, -1e30, 1e30); break;
			case p_trg: m_trg = gen::clamp(v, -1e30, 1e30); break;
			case p_gated: m_gated = gen::clamp(v, -1e30, 1e30); break;
			case p_held: m_held = gen::clamp(v, -1e30, 1e30); break;
			case p_pat: m_pat = gen::clamp(v, -1e30, 1e30); break;
			case p_seed: m_seed = gen::clamp(v, -1e30, 1e30); break;
			case p_chance: m_chance = gen::clamp(v, -1e30, 1e30); break;
			case p_chaos: m_chaos = gen::clamp(v, -1e30, 1e30); break;
			case p_mfil: m_mfil = gen::clamp(v, -1e30, 1e30); break;
			case p_mixp: m_mixp = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_solo: m_solo = gen::clamp(v, -1e30, 1e30); break;
			case p_rev: m_rev = gen::clamp(v, -1e30, 1e30); break;
			case p_ofs: m_ofs = gen::clamp(v, -1e30, 1e30); break;
			case p_pu0: m_pu0 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu1: m_pu1 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu2: m_pu2 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu3: m_pu3 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu4: m_pu4 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu5: m_pu5 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu6: m_pu6 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu7: m_pu7 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu8: m_pu8 = gen::clamp(v, -1e30, 1e30); break;
			case p_pu9: m_pu9 = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_dat(const gen::Buffer& b) noexcept { m_dat = b; }
	void bind_par(const gen::Buffer& b) noexcept { m_par = b; }
	void bind_st(const gen::Buffer& b) noexcept { m_st = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_now = 0.0;
		m_lph = 0.0;
		m_cs = 0.0;
		m_pend = 0.0;
		m_ltrg = 0.0;
		m_lqz = (-1.0);
		m_p0 = 0.0;
		m_lpl = 0.0;
		m_lkey = (-1.0);
		m_free = 0.0;
		m_lbin = (-1.0);
		m_pin = 0.0;
		m_pout = 0.0;
		m_mxs = 1.0;
		m_lvs = 1.0;
		m_mfs = 1.0;
		m_mg = 0.0;
		m_m1 = 0.0;
		m_m2 = 0.0;
		m_m3 = 0.0;
		m_m4 = 0.0;
		m_evs = 0.0;
		m_rsel = (-1.0);
		m_on0 = 0.0;
		m_id0 = (-1.0);
		m_a0 = 0.0;
		m_tg00 = 0.0;
		m_age0 = 0.0;
		m_len0 = 1.0;
		m_key0 = 0.0;
		m_c00 = 0.0;
		m_c10 = 0.0;
		m_c20 = 0.0;
		m_c30 = 0.0;
		m_fg0 = 0.0;
		m_fm0 = 0.0;
		m_f10 = 0.0;
		m_f20 = 0.0;
		m_f30 = 0.0;
		m_f40 = 0.0;
		m_gl0 = 0.0;
		m_gr0 = 0.0;
		m_mx0 = 0.0;
		m_tl0 = 0.0;
		m_tr0 = 0.0;
		m_tm0 = 0.0;
		m_nl0 = 1.0;
		m_rt = 0.0;
		m_rd = 4800.0;
		m_rk = 0.0;
		m_rg = 0.0;
		m_rs = 0.0;
		m_rdec = 0.0;
		m_rpit = 0.0;
		m_racc = 0.0;
		m_rgs = 0.0;
		m_rbase = 4800.0;
		m_hA0 = 0.0;
		m_sA0 = 0.0;
		m_hB0 = 0.0;
		m_sB0 = 0.0;
		m_xf0 = 0.0;
		m_xd0 = 0.0;
		m_on1 = 0.0;
		m_id1 = (-1.0);
		m_a1 = 0.0;
		m_tg01 = 0.0;
		m_age1 = 0.0;
		m_len1 = 1.0;
		m_key1 = 0.0;
		m_c01 = 0.0;
		m_c11 = 0.0;
		m_c21 = 0.0;
		m_c31 = 0.0;
		m_fg1 = 0.0;
		m_fm1 = 0.0;
		m_f11 = 0.0;
		m_f21 = 0.0;
		m_f31 = 0.0;
		m_f41 = 0.0;
		m_gl1 = 0.0;
		m_gr1 = 0.0;
		m_mx1 = 0.0;
		m_tl1 = 0.0;
		m_tr1 = 0.0;
		m_tm1 = 0.0;
		m_nl1 = 1.0;
		m_ut = 0.0;
		m_ud = 4800.0;
		m_uam = 0.0;
		m_urg = 0.0;
		m_urv = 0.0;
		m_uk = 0.0;
		m_hA1 = 0.0;
		m_sA1 = 0.0;
		m_hB1 = 0.0;
		m_sB1 = 0.0;
		m_xf1 = 0.0;
		m_xd1 = 0.0;
		m_on2 = 0.0;
		m_id2 = (-1.0);
		m_a2 = 0.0;
		m_tg02 = 0.0;
		m_age2 = 0.0;
		m_len2 = 1.0;
		m_key2 = 0.0;
		m_c02 = 0.0;
		m_c12 = 0.0;
		m_c22 = 0.0;
		m_c32 = 0.0;
		m_fg2 = 0.0;
		m_fm2 = 0.0;
		m_f12 = 0.0;
		m_f22 = 0.0;
		m_f32 = 0.0;
		m_f42 = 0.0;
		m_gl2 = 0.0;
		m_gr2 = 0.0;
		m_mx2 = 0.0;
		m_tl2 = 0.0;
		m_tr2 = 0.0;
		m_tm2 = 0.0;
		m_nl2 = 1.0;
		m_tv = 0.0;
		m_ta = 0.0;
		m_tb = 0.0;
		m_tpa = 0.0;
		m_tpb = 0.0;
		m_tsp = 0.0;
		m_tgr = 4800.0;
		m_tji = 0.0;
		m_trt = 0.0;
		m_on3 = 0.0;
		m_id3 = (-1.0);
		m_a3 = 0.0;
		m_tg03 = 0.0;
		m_age3 = 0.0;
		m_len3 = 1.0;
		m_key3 = 0.0;
		m_c03 = 0.0;
		m_c13 = 0.0;
		m_c23 = 0.0;
		m_c33 = 0.0;
		m_fg3 = 0.0;
		m_fm3 = 0.0;
		m_f13 = 0.0;
		m_f23 = 0.0;
		m_f33 = 0.0;
		m_f43 = 0.0;
		m_gl3 = 0.0;
		m_gr3 = 0.0;
		m_mx3 = 0.0;
		m_tl3 = 0.0;
		m_tr3 = 0.0;
		m_tm3 = 0.0;
		m_nl3 = 1.0;
		m_vt = 0.0;
		m_vd = 4800.0;
		m_vch = 0.0;
		m_vfd = 0.0;
		m_vrt = 0.0;
		m_vk = 0.0;
		m_hA3 = 0.0;
		m_sA3 = 0.0;
		m_hB3 = 0.0;
		m_sB3 = 0.0;
		m_xf3 = 0.0;
		m_xd3 = 0.0;
		m_on4 = 0.0;
		m_id4 = (-1.0);
		m_a4 = 0.0;
		m_tg04 = 0.0;
		m_age4 = 0.0;
		m_len4 = 1.0;
		m_key4 = 0.0;
		m_c04 = 0.0;
		m_c14 = 0.0;
		m_c24 = 0.0;
		m_c34 = 0.0;
		m_fg4 = 0.0;
		m_fm4 = 0.0;
		m_f14 = 0.0;
		m_f24 = 0.0;
		m_f34 = 0.0;
		m_f44 = 0.0;
		m_gl4 = 0.0;
		m_gr4 = 0.0;
		m_mx4 = 0.0;
		m_tl4 = 0.0;
		m_tr4 = 0.0;
		m_tm4 = 0.0;
		m_nl4 = 1.0;
		m_pp = 0.0;
		m_ptm = 0.0;
		m_pcv = 0.0;
		m_pmo = 0.0;
		m_pww = 0.0;
		m_pgs = 0.0;
		m_on5 = 0.0;
		m_id5 = (-1.0);
		m_a5 = 0.0;
		m_tg05 = 0.0;
		m_age5 = 0.0;
		m_len5 = 1.0;
		m_key5 = 0.0;
		m_c05 = 0.0;
		m_c15 = 0.0;
		m_c25 = 0.0;
		m_c35 = 0.0;
		m_fg5 = 0.0;
		m_fm5 = 0.0;
		m_f15 = 0.0;
		m_f25 = 0.0;
		m_f35 = 0.0;
		m_f45 = 0.0;
		m_gl5 = 0.0;
		m_gr5 = 0.0;
		m_mx5 = 0.0;
		m_tl5 = 0.0;
		m_tr5 = 0.0;
		m_tm5 = 0.0;
		m_nl5 = 1.0;
		m_gtm = 0.0;
		m_gd = 4800.0;
		m_gwi = 0.0;
		m_gsh = 0.0;
		m_gsw = 0.0;
		m_gk = 0.0;
		m_gev = 0.0;
		m_on6 = 0.0;
		m_id6 = (-1.0);
		m_a6 = 0.0;
		m_tg06 = 0.0;
		m_age6 = 0.0;
		m_len6 = 1.0;
		m_key6 = 0.0;
		m_c06 = 0.0;
		m_c16 = 0.0;
		m_c26 = 0.0;
		m_c36 = 0.0;
		m_fg6 = 0.0;
		m_fm6 = 0.0;
		m_f16 = 0.0;
		m_f26 = 0.0;
		m_f36 = 0.0;
		m_f46 = 0.0;
		m_gl6 = 0.0;
		m_gr6 = 0.0;
		m_mx6 = 0.0;
		m_tl6 = 0.0;
		m_tr6 = 0.0;
		m_tm6 = 0.0;
		m_nl6 = 1.0;
		m_dt = 4800.0;
		m_dtt = 4800.0;
		m_dfb = 0.0;
		m_dwi = 0.0;
		m_dta = 0.0;
		m_dst = 0.0;
		m_dql = 1000000000.0;
		m_dmax = 0.0;
		m_on7 = 0.0;
		m_id7 = (-1.0);
		m_a7 = 0.0;
		m_tg07 = 0.0;
		m_age7 = 0.0;
		m_len7 = 1.0;
		m_key7 = 0.0;
		m_c07 = 0.0;
		m_c17 = 0.0;
		m_c27 = 0.0;
		m_c37 = 0.0;
		m_fg7 = 0.0;
		m_fm7 = 0.0;
		m_f17 = 0.0;
		m_f27 = 0.0;
		m_f37 = 0.0;
		m_f47 = 0.0;
		m_gl7 = 0.0;
		m_gr7 = 0.0;
		m_mx7 = 0.0;
		m_tl7 = 0.0;
		m_tr7 = 0.0;
		m_tm7 = 0.0;
		m_nl7 = 1.0;
		m_oa = 0.0;
		m_oc = 0.0;
		m_oty = 0.0;
		m_oto = 0.0;
		m_obi = 0.0;
		m_o1 = 0.0;
		m_o2 = 0.0;
		m_oz = 0.0;
		m_oy = 0.0;
		m_ozr = 0.0;
		m_oyr = 0.0;
		m_on8 = 0.0;
		m_id8 = (-1.0);
		m_a8 = 0.0;
		m_tg08 = 0.0;
		m_age8 = 0.0;
		m_len8 = 1.0;
		m_key8 = 0.0;
		m_c08 = 0.0;
		m_c18 = 0.0;
		m_c28 = 0.0;
		m_c38 = 0.0;
		m_fg8 = 0.0;
		m_fm8 = 0.0;
		m_f18 = 0.0;
		m_f28 = 0.0;
		m_f38 = 0.0;
		m_f48 = 0.0;
		m_gl8 = 0.0;
		m_gr8 = 0.0;
		m_mx8 = 0.0;
		m_tl8 = 0.0;
		m_tr8 = 0.0;
		m_tm8 = 0.0;
		m_nl8 = 1.0;
		m_cp = 0.0;
		m_cr = 0.0;
		m_cq = 4800.0;
		m_cj = 0.0;
		m_cs1 = 0.0;
		m_cl = 0.0;
		m_cz = 0.0;
		m_cl0 = 0.0;
		m_cz0 = 0.0;
		m_on9 = 0.0;
		m_id9 = (-1.0);
		m_a9 = 0.0;
		m_tg09 = 0.0;
		m_age9 = 0.0;
		m_len9 = 1.0;
		m_key9 = 0.0;
		m_c09 = 0.0;
		m_c19 = 0.0;
		m_c29 = 0.0;
		m_c39 = 0.0;
		m_fg9 = 0.0;
		m_fm9 = 0.0;
		m_f19 = 0.0;
		m_f29 = 0.0;
		m_f39 = 0.0;
		m_f49 = 0.0;
		m_gl9 = 0.0;
		m_gr9 = 0.0;
		m_mx9 = 0.0;
		m_tl9 = 0.0;
		m_tr9 = 0.0;
		m_tm9 = 0.0;
		m_nl9 = 1.0;
		m_np = 0.0;
		m_nf = 0.0;
		m_nde = 0.0;
		m_nsw = 0.0;
		m_nst = 0.0;
		m_b0.clear();
		m_b1.clear();
		m_b2.clear();
		m_b3.clear();
		m_b4.clear();
		m_b6.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0, v_out7 = 0.0, v_out8 = 0.0, v_out9 = 0.0, v_out10 = 0.0, v_out11 = 0.0, v_out12 = 0.0, v_out13 = 0.0, v_out14 = 0.0, v_out15 = 0.0;
		double v_wi = 0.0, v_xl = 0.0, v_xr = 0.0, v_inl = 0.0, v_inr = 0.0, v_tick = 0.0, v_fd = 0.0, v_kfd = 0.0, v_ksm = 0.0, v_spb = 0.0;
		double v_spst = 0.0, v_beats = 0.0, v_ps = 0.0, v_rdy = 0.0, v_qn = 0.0, v_org = 0.0, v_rel = 0.0, v_cyc = 0.0, v_stp = 0.0, v_pos = 0.0;
		double v_po = 0.0, v_nw0 = 0.0, v_nw1 = 0.0, v_nw2 = 0.0, v_nw3 = 0.0, v_nw4 = 0.0, v_nw5 = 0.0, v_nw6 = 0.0, v_nw7 = 0.0, v_nw8 = 0.0;
		double v_nw9 = 0.0, v_skey = 0.0, v_b = 0.0, v_lo = 0.0, v_lf = 0.0, v_ll = 0.0, v_bid = 0.0, v_hh = 0.0, v_wt = 0.0, v_pb = 0.0;
		double v_i = 0.0, v_wv = 0.0, v_wh = 0.0, v_wa = 0.0, v_wb = 0.0, v_rbid = 0.0, v_rlen = 0.0, v_tg = 0.0, v_st1 = 0.0, v_v0 = 0.0;
		double v_v1 = 0.0, v_v2 = 0.0, v_v3 = 0.0, v_v4 = 0.0, v_v5 = 0.0, v_v6 = 0.0, v_v7 = 0.0, v_dv = 0.0, v_fc = 0.0, v_vg = 0.0;
		double v_wl = 0.0, v_wr = 0.0, v_ra = 0.0, v_qi = 0.0, v_qf = 0.0, v_q0 = 0.0, v_q1 = 0.0, v_ya = 0.0, v_yb = 0.0, v_vl = 0.0;
		double v_vr = 0.0, v_fk = 0.0, v_h0 = 0.0, v_bb = 0.0, v_lw = 0.0, v_ma = 0.0, v_h1 = 0.0, v_h2 = 0.0, v_h3 = 0.0, v_un = 0.0;
		double v_up = 0.0, v_ur = 0.0, v_tn = 0.0, v_tw = 0.0, v_tz = 0.0, v_tq = 0.0, v_vr1 = 0.0, v_puu = 0.0, v_pr = 0.0, v_gp = 0.0;
		double v_go = 0.0, v_dp = 0.0, v_yl = 0.0, v_yr = 0.0, v_dl = 0.0, v_dr = 0.0, v_cn = 0.0, v_outl = 0.0, v_outr = 0.0, v_bin = 0.0;
		m_now = (m_now + 1.0);
		v_wi = (m_now - (262144.0 * gen::floor((m_now / 262144.0))));
		v_xl = v_in1;
		v_xr = v_in2;
		v_inl = v_in1;
		v_inr = v_in2;
		v_tick = 0.0;
		if ((m_now - (32.0 * gen::floor((m_now / 32.0)))) < 0.5) {
			v_tick = 1.0;
		}
		v_fd = (0.002 * sr);
		v_kfd = gen::div(1.0, v_fd);
		v_ksm = (1.0 - gen::exp(gen::div((-1500.0), sr)));
		v_spb = gen::div((sr * 60.0), gen::clamp(m_tempo, 20.0, 999.0));
		v_spst = (v_spb * m_stb);
		v_beats = m_bt;
		v_ps = (gen::div(v_beats, m_stb) + 0.0000001);
		if (m_trg != m_ltrg) {
			m_pend = 1.0;
			m_ltrg = m_trg;
		}
		v_rdy = 1.0;
		if ((m_play > 0.5) && (m_qz > 0.0)) {
			v_qn = gen::floor((gen::div(v_beats, m_qz) + 0.0000001));
			v_rdy = 0.0;
			if (v_qn != m_lqz) {
				v_rdy = 1.0;
			}
			m_lqz = v_qn;
		} else {
			m_lqz = (-1.0);
		}
		if ((m_play > 0.5) && (m_lpl < 0.5)) {
			m_pend = 1.0;
			v_rdy = 1.0;
		}
		m_lpl = m_play;
		if ((v_rdy > 0.5) && ((m_pend > 0.5) || (m_cs != m_sc))) {
			m_cs = m_sc;
			m_pend = 0.0;
			m_p0 = gen::floor((v_ps + 0.02));
		}
		v_org = m_ofs;
		if (m_loop < 0.5) {
			v_org = m_p0;
		}
		v_rel = (v_ps - v_org);
		v_cyc = gen::floor(gen::div(v_rel, m_steps));
		v_stp = gen::clamp(gen::floor((v_rel - (v_cyc * m_steps))), 0.0, 15.0);
		v_pos = (v_rel - (v_cyc * m_steps));
		v_po = 0.0;
		if ((m_play > 0.5) && (m_pat > 0.5)) {
			v_po = 1.0;
		}
		if ((m_loop < 0.5) && ((v_cyc > 0.5) || (v_cyc < (-0.5)))) {
			v_po = 0.0;
		}
		if ((m_gated > 0.5) && (m_held < 0.5)) {
			v_po = 0.0;
		}
		if (m_play < 0.5) {
			m_free = (m_free + gen::div(1.0, v_spst));
			if (m_free >= m_steps) {
				m_free = 0.0;
			}
			v_pos = m_free;
			v_stp = (-1.0);
		}
		v_nw0 = 0.0;
		v_nw1 = 0.0;
		v_nw2 = 0.0;
		v_nw3 = 0.0;
		v_nw4 = 0.0;
		v_nw5 = 0.0;
		v_nw6 = 0.0;
		v_nw7 = 0.0;
		v_nw8 = 0.0;
		v_nw9 = 0.0;
		v_skey = (((((v_cyc * 16.0) + v_stp) * 16.0) + m_cs) + (m_rev * 0.0001));
		if ((v_skey != m_lkey) && (v_stp >= 0.0)) {
			v_b = (((((m_cs * 11.0) + 10.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 235.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			m_rsel = (-1.0);
			if (v_lo > 0.5) {
				v_wt = 0.0;
				v_pb = (((m_cs * 11.0) + 10.0) * 10.0);
				for (v_i = 0.0; (v_i < 10.0); v_i = (v_i + 1.0)) {
					v_wv = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + v_i), 0.0);
					v_wt = (v_wt + v_wv);
				}
				v_wh = (f_hash((((v_bid * 0.613) + (m_seed * 0.177)) + 99.0)) * v_wt);
				v_wa = 0.0;
				for (v_i = 0.0; (v_i < 10.0); v_i = (v_i + 1.0)) {
					v_wv = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + v_i), 0.0);
					v_wb = (v_wa + v_wv);
					if (((v_wv > 0.0) && (v_wh >= v_wa)) && (v_wh < v_wb)) {
						m_rsel = v_i;
					}
					v_wa = v_wb;
				}
			}
			v_rbid = v_bid;
			v_rlen = v_ll;
			v_b = (((((m_cs * 11.0) + 0.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 5.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 0.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on0 < 0.5) || (v_bid != m_id0)) {
					v_nw0 = 1.0;
					m_id0 = v_bid;
					m_nl0 = v_ll;
				}
			}
			m_on0 = v_lo;
			v_b = (((((m_cs * 11.0) + 1.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 28.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 1.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on1 < 0.5) || (v_bid != m_id1)) {
					v_nw1 = 1.0;
					m_id1 = v_bid;
					m_nl1 = v_ll;
				}
			}
			m_on1 = v_lo;
			v_b = (((((m_cs * 11.0) + 2.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 51.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 2.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on2 < 0.5) || (v_bid != m_id2)) {
					v_nw2 = 1.0;
					m_id2 = v_bid;
					m_nl2 = v_ll;
				}
			}
			m_on2 = v_lo;
			v_b = (((((m_cs * 11.0) + 3.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 74.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 3.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on3 < 0.5) || (v_bid != m_id3)) {
					v_nw3 = 1.0;
					m_id3 = v_bid;
					m_nl3 = v_ll;
				}
			}
			m_on3 = v_lo;
			v_b = (((((m_cs * 11.0) + 4.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 97.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 4.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on4 < 0.5) || (v_bid != m_id4)) {
					v_nw4 = 1.0;
					m_id4 = v_bid;
					m_nl4 = v_ll;
				}
			}
			m_on4 = v_lo;
			v_b = (((((m_cs * 11.0) + 5.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 120.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 5.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on5 < 0.5) || (v_bid != m_id5)) {
					v_nw5 = 1.0;
					m_id5 = v_bid;
					m_nl5 = v_ll;
				}
			}
			m_on5 = v_lo;
			v_b = (((((m_cs * 11.0) + 6.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 143.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 6.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on6 < 0.5) || (v_bid != m_id6)) {
					v_nw6 = 1.0;
					m_id6 = v_bid;
					m_nl6 = v_ll;
				}
			}
			m_on6 = v_lo;
			v_b = (((((m_cs * 11.0) + 7.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 166.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 7.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on7 < 0.5) || (v_bid != m_id7)) {
					v_nw7 = 1.0;
					m_id7 = v_bid;
					m_nl7 = v_ll;
				}
			}
			m_on7 = v_lo;
			v_b = (((((m_cs * 11.0) + 8.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 189.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 8.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on8 < 0.5) || (v_bid != m_id8)) {
					v_nw8 = 1.0;
					m_id8 = v_bid;
					m_nl8 = v_ll;
				}
			}
			m_on8 = v_lo;
			v_b = (((((m_cs * 11.0) + 9.0) * 16.0) + v_stp) * 4.0);
			v_lo = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0);
			v_lf = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0);
			v_ll = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
			v_bid = (((v_cyc * 16.0) + v_stp) - v_lf);
			v_hh = f_hash((((v_bid * 0.917) + (m_seed * 0.311)) + 212.0));
			if ((v_lo > 0.5) && (v_hh >= m_chance)) {
				v_lo = 0.0;
			}
			if ((v_lo < 0.5) && (m_rsel == 9.0)) {
				v_lo = 1.0;
				v_bid = (v_rbid + 0.5);
				v_ll = v_rlen;
			}
			if (v_lo > 0.5) {
				if ((m_on9 < 0.5) || (v_bid != m_id9)) {
					v_nw9 = 1.0;
					m_id9 = v_bid;
					m_nl9 = v_ll;
				}
			}
			m_on9 = v_lo;
		}
		m_lkey = v_skey;
		v_tg = gen::max((m_on0 * v_po), m_pu0);
		if ((m_solo >= 0.0) && (m_solo != 0.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg00 < 0.5) || ((v_nw0 > 0.5) && (m_pu0 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg00 = v_tg;
		if ((m_a0 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age0 = 0.0;
				m_key0 = (((m_id0 * 1.37) + (m_seed * 0.713)) + 0.0);
				m_len0 = gen::max(1.0, (m_nl0 * v_spst));
				if (m_pu0 > 0.5) {
					m_len0 = (2.0 * v_spb);
					m_key0 = (m_now * 0.0137);
				}
				m_c00 = (f_hash((m_key0 + 1.0)) - 0.5);
				m_c10 = (f_hash((m_key0 + 2.0)) - 0.5);
				m_c20 = (f_hash((m_key0 + 3.0)) - 0.5);
				m_c30 = (f_hash((m_key0 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 0.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c00)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c10)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c20)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c30)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				v_dv = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((1760.0 + gen::floor(((v_v0 * 13.0) + 0.5))), 0.0);
				m_rbase = (v_dv * v_spb);
				m_rdec = (1.0 - (v_v1 * 0.6));
				m_rpit = gen::floor((((v_v2 - 0.5) * 24.0) + 0.5));
				m_racc = gen::pow(2.0, ((0.5 - v_v3) * 1.2));
				m_fm0 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm0 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm0 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg0 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl0 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr0 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm0 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a0 <= 0.0) {
					m_gl0 = m_tl0;
					m_gr0 = m_tr0;
					m_mx0 = m_tm0;
					m_f10 = 0.0;
					m_f20 = 0.0;
					m_f30 = 0.0;
					m_f40 = 0.0;
				}
				m_rt = 0.0;
				m_rd = m_rbase;
				m_rk = 0.0;
				m_rg = 1.0;
				m_rgs = 1.0;
				m_rs = m_now;
				m_hB0 = m_hA0;
				m_sB0 = m_sA0;
				m_hA0 = m_now;
				m_sA0 = 1.0;
				m_xf0 = 1.0;
				m_xd0 = gen::div(1.0, gen::max(1.0, v_fd));
			}
			v_wl = v_xl;
			v_wr = v_xr;
			if (m_age0 < 262080.0) {
				m_b0.poke(v_xl, v_wi, 0.0);
				m_b0.poke(v_xr, v_wi, 1.0);
			}
			if (m_rt >= m_rd) {
				m_rt = (m_rt - m_rd);
				m_rk = (m_rk + 1.0);
				m_rd = gen::clamp((m_rd * m_racc), (0.002 * sr), 131072.0);
				m_rg = (m_rg * m_rdec);
				v_ra = gen::pow(2.0, (gen::clamp((m_rpit * m_rk), (-48.0), 36.0) / 12.0));
				m_hB0 = m_hA0;
				m_sB0 = m_sA0;
				m_hA0 = m_rs;
				m_sA0 = v_ra;
				m_xf0 = 1.0;
				m_xd0 = gen::div(1.0, gen::max(1.0, v_fd));
			}
			m_rt = (m_rt + 1.0);
			m_hA0 = gen::clamp(m_hA0, (m_now - 262128.0), m_now);
			v_qi = gen::floor(m_hA0);
			v_qf = (m_hA0 - v_qi);
			v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
			v_q1 = (v_q0 + 1.0);
			if (v_q1 >= 262144.0) {
				v_q1 = 0.0;
			}
			v_ya = m_b0.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
			v_yb = m_b0.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
			v_wl = (v_ya + (v_qf * (v_yb - v_ya)));
			v_ya = m_b0.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
			v_yb = m_b0.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
			v_wr = (v_ya + (v_qf * (v_yb - v_ya)));
			m_hA0 = (m_hA0 + m_sA0);
			if (m_xf0 > 0.0) {
				m_hB0 = gen::clamp(m_hB0, (m_now - 262128.0), m_now);
				v_qi = gen::floor(m_hB0);
				v_qf = (m_hB0 - v_qi);
				v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
				v_q1 = (v_q0 + 1.0);
				if (v_q1 >= 262144.0) {
					v_q1 = 0.0;
				}
				v_ya = m_b0.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
				v_yb = m_b0.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
				v_vl = (v_ya + (v_qf * (v_yb - v_ya)));
				v_ya = m_b0.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
				v_yb = m_b0.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
				v_vr = (v_ya + (v_qf * (v_yb - v_ya)));
				m_hB0 = (m_hB0 + m_sB0);
				v_wl = (v_wl + (m_xf0 * (v_vl - v_wl)));
				v_wr = (v_wr + (m_xf0 * (v_vr - v_wr)));
				m_xf0 = gen::max(0.0, (m_xf0 - m_xd0));
			}
			m_rgs = (m_rgs + ((m_rg - m_rgs) * v_ksm));
			v_wl = (v_wl * m_rgs);
			v_wr = (v_wr * m_rgs);
			if (m_fm0 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg0 * (m_fg0 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg0) * m_f10)) - m_f20) * v_fk);
				v_bb = ((m_fg0 * v_h0) + m_f10);
				m_f10 = ((m_fg0 * v_h0) + v_bb);
				v_lw = ((m_fg0 * v_bb) + m_f20);
				m_f20 = ((m_fg0 * v_bb) + v_lw);
				if (m_fm0 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg0) * m_f30)) - m_f40) * v_fk);
				v_bb = ((m_fg0 * v_h0) + m_f30);
				m_f30 = ((m_fg0 * v_h0) + v_bb);
				v_lw = ((m_fg0 * v_bb) + m_f40);
				m_f40 = ((m_fg0 * v_bb) + v_lw);
				if (m_fm0 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl0 = (m_gl0 + ((m_tl0 - m_gl0) * 0.005));
			m_gr0 = (m_gr0 + ((m_tr0 - m_gr0) * 0.005));
			m_mx0 = (m_mx0 + ((m_tm0 - m_mx0) * 0.005));
			if (v_tg > 0.5) {
				m_a0 = gen::min(1.0, (m_a0 + v_kfd));
			} else {
				m_a0 = gen::max(0.0, (m_a0 - v_kfd));
			}
			v_ma = (m_a0 * m_mx0);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl0) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr0) - v_xr)));
			m_age0 = (m_age0 + 1.0);
		}
		v_out3 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		m_b1.poke(v_xl, v_wi, 0.0);
		m_b1.poke(v_xr, v_wi, 1.0);
		v_tg = gen::max((m_on1 * v_po), m_pu1);
		if ((m_solo >= 0.0) && (m_solo != 1.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg01 < 0.5) || ((v_nw1 > 0.5) && (m_pu1 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg01 = v_tg;
		if ((m_a1 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age1 = 0.0;
				m_key1 = (((m_id1 * 1.37) + (m_seed * 0.713)) + 11.0);
				m_len1 = gen::max(1.0, (m_nl1 * v_spst));
				if (m_pu1 > 0.5) {
					m_len1 = (2.0 * v_spb);
					m_key1 = (m_now * 0.0137);
				}
				m_c01 = (f_hash((m_key1 + 1.0)) - 0.5);
				m_c11 = (f_hash((m_key1 + 2.0)) - 0.5);
				m_c21 = (f_hash((m_key1 + 3.0)) - 0.5);
				m_c31 = (f_hash((m_key1 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 1.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c01)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c11)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c21)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c31)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				v_dv = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((1760.0 + gen::floor(((v_v0 * 13.0) + 0.5))), 0.0);
				m_ud = (v_dv * v_spb);
				m_uam = v_v1;
				m_urg = (1.0 + gen::floor(((v_v2 * 15.0) + 0.5)));
				m_urv = v_v3;
				m_fm1 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm1 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm1 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg1 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl1 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr1 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm1 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a1 <= 0.0) {
					m_gl1 = m_tl1;
					m_gr1 = m_tr1;
					m_mx1 = m_tm1;
					m_f11 = 0.0;
					m_f21 = 0.0;
					m_f31 = 0.0;
					m_f41 = 0.0;
				}
				m_ut = m_ud;
				m_uk = 0.0;
				m_hA1 = m_now;
				m_sA1 = 1.0;
				m_xf1 = 0.0;
			}
			v_wl = v_xl;
			v_wr = v_xr;
			if (m_ut >= m_ud) {
				m_ut = (m_ut - m_ud);
				if (m_ut >= m_ud) {
					m_ut = 0.0;
				}
				m_uk = (m_uk + 1.0);
				v_h1 = f_hash((m_key1 + (m_uk * 3.1)));
				v_h2 = f_hash(((m_key1 + (m_uk * 5.3)) + 7.0));
				v_h3 = f_hash(((m_key1 + (m_uk * 7.7)) + 13.0));
				v_un = (1.0 + gen::floor(((v_h2 * m_urg) * 0.9999)));
				v_up = m_now;
				v_ur = 1.0;
				if (v_h1 < m_uam) {
					v_up = (m_now - gen::min(gen::floor((v_un * m_ud)), 258048.0));
					if (v_h3 < m_urv) {
						v_up = gen::min(m_now, (v_up + gen::floor(m_ud)));
						v_ur = (-1.0);
					}
				}
				m_hB1 = m_hA1;
				m_sB1 = m_sA1;
				m_hA1 = v_up;
				m_sA1 = v_ur;
				m_xf1 = 1.0;
				m_xd1 = gen::div(1.0, gen::max(1.0, v_fd));
			}
			m_ut = (m_ut + 1.0);
			m_hA1 = gen::clamp(m_hA1, (m_now - 262128.0), m_now);
			v_qi = gen::floor(m_hA1);
			v_qf = (m_hA1 - v_qi);
			v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
			v_q1 = (v_q0 + 1.0);
			if (v_q1 >= 262144.0) {
				v_q1 = 0.0;
			}
			v_ya = m_b1.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
			v_yb = m_b1.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
			v_wl = (v_ya + (v_qf * (v_yb - v_ya)));
			v_ya = m_b1.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
			v_yb = m_b1.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
			v_wr = (v_ya + (v_qf * (v_yb - v_ya)));
			m_hA1 = (m_hA1 + m_sA1);
			if (m_xf1 > 0.0) {
				m_hB1 = gen::clamp(m_hB1, (m_now - 262128.0), m_now);
				v_qi = gen::floor(m_hB1);
				v_qf = (m_hB1 - v_qi);
				v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
				v_q1 = (v_q0 + 1.0);
				if (v_q1 >= 262144.0) {
					v_q1 = 0.0;
				}
				v_ya = m_b1.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
				v_yb = m_b1.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
				v_vl = (v_ya + (v_qf * (v_yb - v_ya)));
				v_ya = m_b1.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
				v_yb = m_b1.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
				v_vr = (v_ya + (v_qf * (v_yb - v_ya)));
				m_hB1 = (m_hB1 + m_sB1);
				v_wl = (v_wl + (m_xf1 * (v_vl - v_wl)));
				v_wr = (v_wr + (m_xf1 * (v_vr - v_wr)));
				m_xf1 = gen::max(0.0, (m_xf1 - m_xd1));
			}
			if (m_fm1 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg1 * (m_fg1 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg1) * m_f11)) - m_f21) * v_fk);
				v_bb = ((m_fg1 * v_h0) + m_f11);
				m_f11 = ((m_fg1 * v_h0) + v_bb);
				v_lw = ((m_fg1 * v_bb) + m_f21);
				m_f21 = ((m_fg1 * v_bb) + v_lw);
				if (m_fm1 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg1) * m_f31)) - m_f41) * v_fk);
				v_bb = ((m_fg1 * v_h0) + m_f31);
				m_f31 = ((m_fg1 * v_h0) + v_bb);
				v_lw = ((m_fg1 * v_bb) + m_f41);
				m_f41 = ((m_fg1 * v_bb) + v_lw);
				if (m_fm1 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl1 = (m_gl1 + ((m_tl1 - m_gl1) * 0.005));
			m_gr1 = (m_gr1 + ((m_tr1 - m_gr1) * 0.005));
			m_mx1 = (m_mx1 + ((m_tm1 - m_mx1) * 0.005));
			if (v_tg > 0.5) {
				m_a1 = gen::min(1.0, (m_a1 + v_kfd));
			} else {
				m_a1 = gen::max(0.0, (m_a1 - v_kfd));
			}
			v_ma = (m_a1 * m_mx1);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl1) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr1) - v_xr)));
			m_age1 = (m_age1 + 1.0);
		}
		v_out4 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		m_b2.poke(v_xl, v_wi, 0.0);
		m_b2.poke(v_xr, v_wi, 1.0);
		v_tg = gen::max((m_on2 * v_po), m_pu2);
		if ((m_solo >= 0.0) && (m_solo != 2.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg02 < 0.5) || ((v_nw2 > 0.5) && (m_pu2 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg02 = v_tg;
		if ((m_a2 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age2 = 0.0;
				m_key2 = (((m_id2 * 1.37) + (m_seed * 0.713)) + 22.0);
				m_len2 = gen::max(1.0, (m_nl2 * v_spst));
				if (m_pu2 > 0.5) {
					m_len2 = (2.0 * v_spb);
					m_key2 = (m_now * 0.0137);
				}
				m_c02 = (f_hash((m_key2 + 1.0)) - 0.5);
				m_c12 = (f_hash((m_key2 + 2.0)) - 0.5);
				m_c22 = (f_hash((m_key2 + 3.0)) - 0.5);
				m_c32 = (f_hash((m_key2 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 2.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c02)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c12)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c22)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c32)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				m_tsp = v_v0;
				m_tgr = ((0.01 * gen::pow(20.0, v_v1)) * sr);
				m_tji = v_v2;
				m_trt = gen::pow(2.0, (gen::floor((((v_v3 - 0.5) * 24.0) + 0.5)) / 12.0));
				m_fm2 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm2 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm2 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg2 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl2 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr2 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm2 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a2 <= 0.0) {
					m_gl2 = m_tl2;
					m_gr2 = m_tr2;
					m_mx2 = m_tm2;
					m_f12 = 0.0;
					m_f22 = 0.0;
					m_f32 = 0.0;
					m_f42 = 0.0;
				}
				m_tv = m_now;
				m_tpa = 0.5;
				m_tpb = 0.0;
				m_ta = (m_now - ((gen::max(0.0, (m_trt - 1.0)) * m_tgr) * 0.5));
				m_tb = (m_now - (gen::max(0.0, (m_trt - 1.0)) * m_tgr));
			}
			v_wl = v_xl;
			v_wr = v_xr;
			v_tn = gen::abs(rng.noise());
			if (m_tpa >= 1.0) {
				m_tpa = (m_tpa - 1.0);
				m_ta = ((m_tv - (gen::max(0.0, (m_trt - 1.0)) * m_tgr)) - (((m_tji * v_tn) * m_tgr) * 2.0));
			}
			if (m_tpb >= 1.0) {
				m_tpb = (m_tpb - 1.0);
				m_tb = ((m_tv - (gen::max(0.0, (m_trt - 1.0)) * m_tgr)) - (((m_tji * v_tn) * m_tgr) * 2.0));
			}
			m_ta = gen::clamp(m_ta, (m_now - 262128.0), m_now);
			m_tb = gen::clamp(m_tb, (m_now - 262128.0), m_now);
			v_qi = gen::floor(m_ta);
			v_qf = (m_ta - v_qi);
			v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
			v_q1 = (v_q0 + 1.0);
			if (v_q1 >= 262144.0) {
				v_q1 = 0.0;
			}
			v_ya = m_b2.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
			v_yb = m_b2.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
			v_wl = (v_ya + (v_qf * (v_yb - v_ya)));
			v_ya = m_b2.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
			v_yb = m_b2.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
			v_wr = (v_ya + (v_qf * (v_yb - v_ya)));
			v_qi = gen::floor(m_tb);
			v_qf = (m_tb - v_qi);
			v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
			v_q1 = (v_q0 + 1.0);
			if (v_q1 >= 262144.0) {
				v_q1 = 0.0;
			}
			v_ya = m_b2.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
			v_yb = m_b2.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
			v_vl = (v_ya + (v_qf * (v_yb - v_ya)));
			v_ya = m_b2.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
			v_yb = m_b2.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
			v_vr = (v_ya + (v_qf * (v_yb - v_ya)));
			v_tw = (0.5 - (0.5 * gen::cos((6.283185307179586 * m_tpa))));
			v_tz = (0.5 - (0.5 * gen::cos((6.283185307179586 * m_tpb))));
			v_tq = gen::div(1.0, gen::max(0.5, (v_tw + v_tz)));
			v_wl = (((v_wl * v_tw) + (v_vl * v_tz)) * v_tq);
			v_wr = (((v_wr * v_tw) + (v_vr * v_tz)) * v_tq);
			m_ta = (m_ta + m_trt);
			m_tb = (m_tb + m_trt);
			m_tpa = (m_tpa + gen::div(1.0, m_tgr));
			m_tpb = (m_tpb + gen::div(1.0, m_tgr));
			m_tv = gen::max((m_tv + m_tsp), (m_now - 196608.0));
			if (m_fm2 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg2 * (m_fg2 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg2) * m_f12)) - m_f22) * v_fk);
				v_bb = ((m_fg2 * v_h0) + m_f12);
				m_f12 = ((m_fg2 * v_h0) + v_bb);
				v_lw = ((m_fg2 * v_bb) + m_f22);
				m_f22 = ((m_fg2 * v_bb) + v_lw);
				if (m_fm2 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg2) * m_f32)) - m_f42) * v_fk);
				v_bb = ((m_fg2 * v_h0) + m_f32);
				m_f32 = ((m_fg2 * v_h0) + v_bb);
				v_lw = ((m_fg2 * v_bb) + m_f42);
				m_f42 = ((m_fg2 * v_bb) + v_lw);
				if (m_fm2 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl2 = (m_gl2 + ((m_tl2 - m_gl2) * 0.005));
			m_gr2 = (m_gr2 + ((m_tr2 - m_gr2) * 0.005));
			m_mx2 = (m_mx2 + ((m_tm2 - m_mx2) * 0.005));
			if (v_tg > 0.5) {
				m_a2 = gen::min(1.0, (m_a2 + v_kfd));
			} else {
				m_a2 = gen::max(0.0, (m_a2 - v_kfd));
			}
			v_ma = (m_a2 * m_mx2);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl2) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr2) - v_xr)));
			m_age2 = (m_age2 + 1.0);
		}
		v_out5 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		m_b3.poke(v_xl, v_wi, 0.0);
		m_b3.poke(v_xr, v_wi, 1.0);
		v_tg = gen::max((m_on3 * v_po), m_pu3);
		if ((m_solo >= 0.0) && (m_solo != 3.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg03 < 0.5) || ((v_nw3 > 0.5) && (m_pu3 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg03 = v_tg;
		if ((m_a3 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age3 = 0.0;
				m_key3 = (((m_id3 * 1.37) + (m_seed * 0.713)) + 33.0);
				m_len3 = gen::max(1.0, (m_nl3 * v_spst));
				if (m_pu3 > 0.5) {
					m_len3 = (2.0 * v_spb);
					m_key3 = (m_now * 0.0137);
				}
				m_c03 = (f_hash((m_key3 + 1.0)) - 0.5);
				m_c13 = (f_hash((m_key3 + 2.0)) - 0.5);
				m_c23 = (f_hash((m_key3 + 3.0)) - 0.5);
				m_c33 = (f_hash((m_key3 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 3.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c03)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c13)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c23)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c33)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				v_dv = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((1760.0 + gen::floor(((v_v0 * 13.0) + 0.5))), 0.0);
				m_vd = (v_dv * v_spb);
				m_vch = v_v1;
				m_vfd = ((0.001 * gen::pow(50.0, v_v2)) * sr);
				m_vrt = gen::pow(2.0, (gen::floor((((v_v3 - 0.5) * 24.0) + 0.5)) / 12.0));
				m_fm3 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm3 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm3 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg3 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl3 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr3 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm3 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a3 <= 0.0) {
					m_gl3 = m_tl3;
					m_gr3 = m_tr3;
					m_mx3 = m_tm3;
					m_f13 = 0.0;
					m_f23 = 0.0;
					m_f33 = 0.0;
					m_f43 = 0.0;
				}
				m_vt = m_vd;
				m_vk = 0.0;
				m_hA3 = m_now;
				m_sA3 = 1.0;
				m_xf3 = 0.0;
			}
			v_wl = v_xl;
			v_wr = v_xr;
			if (m_vt >= m_vd) {
				m_vt = (m_vt - m_vd);
				if (m_vt >= m_vd) {
					m_vt = 0.0;
				}
				m_vk = (m_vk + 1.0);
				v_h1 = f_hash((m_key3 + (m_vk * 3.7)));
				v_vr1 = 1.0;
				if (v_h1 < m_vch) {
					v_vr1 = (-m_vrt);
				}
				m_hB3 = m_hA3;
				m_sB3 = m_sA3;
				m_hA3 = m_now;
				m_sA3 = v_vr1;
				m_xf3 = 1.0;
				m_xd3 = gen::div(1.0, gen::max(1.0, gen::min(m_vfd, (m_vd * 0.5))));
			}
			m_vt = (m_vt + 1.0);
			m_hA3 = gen::clamp(m_hA3, (m_now - 262128.0), m_now);
			v_qi = gen::floor(m_hA3);
			v_qf = (m_hA3 - v_qi);
			v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
			v_q1 = (v_q0 + 1.0);
			if (v_q1 >= 262144.0) {
				v_q1 = 0.0;
			}
			v_ya = m_b3.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
			v_yb = m_b3.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
			v_wl = (v_ya + (v_qf * (v_yb - v_ya)));
			v_ya = m_b3.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
			v_yb = m_b3.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
			v_wr = (v_ya + (v_qf * (v_yb - v_ya)));
			m_hA3 = (m_hA3 + m_sA3);
			if (m_xf3 > 0.0) {
				m_hB3 = gen::clamp(m_hB3, (m_now - 262128.0), m_now);
				v_qi = gen::floor(m_hB3);
				v_qf = (m_hB3 - v_qi);
				v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
				v_q1 = (v_q0 + 1.0);
				if (v_q1 >= 262144.0) {
					v_q1 = 0.0;
				}
				v_ya = m_b3.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
				v_yb = m_b3.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
				v_vl = (v_ya + (v_qf * (v_yb - v_ya)));
				v_ya = m_b3.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
				v_yb = m_b3.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
				v_vr = (v_ya + (v_qf * (v_yb - v_ya)));
				m_hB3 = (m_hB3 + m_sB3);
				v_wl = (v_wl + (m_xf3 * (v_vl - v_wl)));
				v_wr = (v_wr + (m_xf3 * (v_vr - v_wr)));
				m_xf3 = gen::max(0.0, (m_xf3 - m_xd3));
			}
			if (m_fm3 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg3 * (m_fg3 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg3) * m_f13)) - m_f23) * v_fk);
				v_bb = ((m_fg3 * v_h0) + m_f13);
				m_f13 = ((m_fg3 * v_h0) + v_bb);
				v_lw = ((m_fg3 * v_bb) + m_f23);
				m_f23 = ((m_fg3 * v_bb) + v_lw);
				if (m_fm3 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg3) * m_f33)) - m_f43) * v_fk);
				v_bb = ((m_fg3 * v_h0) + m_f33);
				m_f33 = ((m_fg3 * v_h0) + v_bb);
				v_lw = ((m_fg3 * v_bb) + m_f43);
				m_f43 = ((m_fg3 * v_bb) + v_lw);
				if (m_fm3 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl3 = (m_gl3 + ((m_tl3 - m_gl3) * 0.005));
			m_gr3 = (m_gr3 + ((m_tr3 - m_gr3) * 0.005));
			m_mx3 = (m_mx3 + ((m_tm3 - m_mx3) * 0.005));
			if (v_tg > 0.5) {
				m_a3 = gen::min(1.0, (m_a3 + v_kfd));
			} else {
				m_a3 = gen::max(0.0, (m_a3 - v_kfd));
			}
			v_ma = (m_a3 * m_mx3);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl3) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr3) - v_xr)));
			m_age3 = (m_age3 + 1.0);
		}
		v_out6 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		v_tg = gen::max((m_on4 * v_po), m_pu4);
		if ((m_solo >= 0.0) && (m_solo != 4.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg04 < 0.5) || ((v_nw4 > 0.5) && (m_pu4 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg04 = v_tg;
		if ((m_a4 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age4 = 0.0;
				m_key4 = (((m_id4 * 1.37) + (m_seed * 0.713)) + 44.0);
				m_len4 = gen::max(1.0, (m_nl4 * v_spst));
				if (m_pu4 > 0.5) {
					m_len4 = (2.0 * v_spb);
					m_key4 = (m_now * 0.0137);
				}
				m_c04 = (f_hash((m_key4 + 1.0)) - 0.5);
				m_c14 = (f_hash((m_key4 + 2.0)) - 0.5);
				m_c24 = (f_hash((m_key4 + 3.0)) - 0.5);
				m_c34 = (f_hash((m_key4 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 4.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c04)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c14)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c24)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c34)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				m_ptm = (0.05 + (0.95 * v_v0));
				m_pcv = gen::pow(4.0, ((v_v1 * 2.0) - 1.0));
				m_pmo = gen::floor(((v_v2 * 2.0) + 0.5));
				m_pww = (v_v3 * 0.12);
				m_fm4 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm4 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm4 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg4 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl4 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr4 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm4 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a4 <= 0.0) {
					m_gl4 = m_tl4;
					m_gr4 = m_tr4;
					m_mx4 = m_tm4;
					m_f14 = 0.0;
					m_f24 = 0.0;
					m_f34 = 0.0;
					m_f44 = 0.0;
				}
				m_pp = m_now;
				m_pgs = 1.0;
				if ((m_pmo > 0.5) && (m_pmo < 1.5)) {
					m_pgs = 0.0;
				}
			}
			v_wl = v_xl;
			v_wr = v_xr;
			m_b4.poke(v_xl, v_wi, 0.0);
			m_b4.poke(v_xr, v_wi, 1.0);
			v_puu = gen::clamp(gen::div(m_age4, gen::max(1.0, (m_ptm * m_len4))), 0.0, 1.0);
			v_pr = 0.0;
			if (m_pmo < 0.5) {
				v_pr = (1.0 - gen::pow(v_puu, m_pcv));
			} else if (m_pmo < 1.5) {
				v_pr = gen::pow(v_puu, m_pcv);
			} else if (v_puu < 0.5) {
				v_pr = (1.0 - gen::pow((v_puu * 2.0), m_pcv));
			} else {
				v_pr = gen::pow(((v_puu * 2.0) - 1.0), m_pcv);
			}
			v_pr = (v_pr * (1.0 + (m_pww * gen::sin(gen::div(((6.283185307179586 * 3.1) * m_age4), sr)))));
			m_pp = gen::clamp(m_pp, (m_now - 262128.0), m_now);
			v_qi = gen::floor(m_pp);
			v_qf = (m_pp - v_qi);
			v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
			v_q1 = (v_q0 + 1.0);
			if (v_q1 >= 262144.0) {
				v_q1 = 0.0;
			}
			v_ya = m_b4.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
			v_yb = m_b4.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
			v_wl = (v_ya + (v_qf * (v_yb - v_ya)));
			v_ya = m_b4.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
			v_yb = m_b4.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
			v_wr = (v_ya + (v_qf * (v_yb - v_ya)));
			m_pp = (m_pp + v_pr);
			m_pgs = (m_pgs + ((gen::min(1.0, (v_pr * 8.0)) - m_pgs) * v_ksm));
			v_wl = (v_wl * m_pgs);
			v_wr = (v_wr * m_pgs);
			if (m_fm4 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg4 * (m_fg4 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg4) * m_f14)) - m_f24) * v_fk);
				v_bb = ((m_fg4 * v_h0) + m_f14);
				m_f14 = ((m_fg4 * v_h0) + v_bb);
				v_lw = ((m_fg4 * v_bb) + m_f24);
				m_f24 = ((m_fg4 * v_bb) + v_lw);
				if (m_fm4 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg4) * m_f34)) - m_f44) * v_fk);
				v_bb = ((m_fg4 * v_h0) + m_f34);
				m_f34 = ((m_fg4 * v_h0) + v_bb);
				v_lw = ((m_fg4 * v_bb) + m_f44);
				m_f44 = ((m_fg4 * v_bb) + v_lw);
				if (m_fm4 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl4 = (m_gl4 + ((m_tl4 - m_gl4) * 0.005));
			m_gr4 = (m_gr4 + ((m_tr4 - m_gr4) * 0.005));
			m_mx4 = (m_mx4 + ((m_tm4 - m_mx4) * 0.005));
			if (v_tg > 0.5) {
				m_a4 = gen::min(1.0, (m_a4 + v_kfd));
			} else {
				m_a4 = gen::max(0.0, (m_a4 - v_kfd));
			}
			v_ma = (m_a4 * m_mx4);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl4) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr4) - v_xr)));
			m_age4 = (m_age4 + 1.0);
		}
		v_out7 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		v_tg = gen::max((m_on5 * v_po), m_pu5);
		if ((m_solo >= 0.0) && (m_solo != 5.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg05 < 0.5) || ((v_nw5 > 0.5) && (m_pu5 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg05 = v_tg;
		if ((m_a5 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age5 = 0.0;
				m_key5 = (((m_id5 * 1.37) + (m_seed * 0.713)) + 55.0);
				m_len5 = gen::max(1.0, (m_nl5 * v_spst));
				if (m_pu5 > 0.5) {
					m_len5 = (2.0 * v_spb);
					m_key5 = (m_now * 0.0137);
				}
				m_c05 = (f_hash((m_key5 + 1.0)) - 0.5);
				m_c15 = (f_hash((m_key5 + 2.0)) - 0.5);
				m_c25 = (f_hash((m_key5 + 3.0)) - 0.5);
				m_c35 = (f_hash((m_key5 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 5.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c05)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c15)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c25)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c35)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				v_dv = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((1760.0 + gen::floor(((v_v0 * 13.0) + 0.5))), 0.0);
				m_gd = (v_dv * v_spb);
				m_gwi = (0.05 + (0.95 * v_v1));
				m_gsh = v_v2;
				m_gsw = (v_v3 * 0.5);
				m_fm5 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm5 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm5 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg5 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl5 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr5 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm5 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a5 <= 0.0) {
					m_gl5 = m_tl5;
					m_gr5 = m_tr5;
					m_mx5 = m_tm5;
					m_f15 = 0.0;
					m_f25 = 0.0;
					m_f35 = 0.0;
					m_f45 = 0.0;
				}
				m_gtm = 0.0;
				m_gk = 0.0;
				m_gev = 1.0;
			}
			v_wl = v_xl;
			v_wr = v_xr;
			if (m_gtm >= m_gd) {
				m_gtm = (m_gtm - m_gd);
				if (m_gtm >= m_gd) {
					m_gtm = 0.0;
				}
				m_gk = (1.0 - m_gk);
			}
			v_gp = (gen::div(m_gtm, m_gd) - (m_gk * m_gsw));
			v_go = 0.0;
			if ((v_gp >= 0.0) && (v_gp < m_gwi)) {
				v_go = (1.0 - gen::div((m_gsh * v_gp), m_gwi));
			}
			m_gev = (m_gev + ((v_go - m_gev) * v_ksm));
			m_gtm = (m_gtm + 1.0);
			v_wl = (v_xl * m_gev);
			v_wr = (v_xr * m_gev);
			if (m_fm5 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg5 * (m_fg5 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg5) * m_f15)) - m_f25) * v_fk);
				v_bb = ((m_fg5 * v_h0) + m_f15);
				m_f15 = ((m_fg5 * v_h0) + v_bb);
				v_lw = ((m_fg5 * v_bb) + m_f25);
				m_f25 = ((m_fg5 * v_bb) + v_lw);
				if (m_fm5 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg5) * m_f35)) - m_f45) * v_fk);
				v_bb = ((m_fg5 * v_h0) + m_f35);
				m_f35 = ((m_fg5 * v_h0) + v_bb);
				v_lw = ((m_fg5 * v_bb) + m_f45);
				m_f45 = ((m_fg5 * v_bb) + v_lw);
				if (m_fm5 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl5 = (m_gl5 + ((m_tl5 - m_gl5) * 0.005));
			m_gr5 = (m_gr5 + ((m_tr5 - m_gr5) * 0.005));
			m_mx5 = (m_mx5 + ((m_tm5 - m_mx5) * 0.005));
			if (v_tg > 0.5) {
				m_a5 = gen::min(1.0, (m_a5 + v_kfd));
			} else {
				m_a5 = gen::max(0.0, (m_a5 - v_kfd));
			}
			v_ma = (m_a5 * m_mx5);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl5) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr5) - v_xr)));
			m_age5 = (m_age5 + 1.0);
		}
		v_out8 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		v_tg = gen::max((m_on6 * v_po), m_pu6);
		if ((m_solo >= 0.0) && (m_solo != 6.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg06 < 0.5) || ((v_nw6 > 0.5) && (m_pu6 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg06 = v_tg;
		if (((m_a6 > 0.0) || (v_tg > 0.0)) || (m_dql < m_dmax)) {
			if (v_st1 > 0.5) {
				m_age6 = 0.0;
				m_key6 = (((m_id6 * 1.37) + (m_seed * 0.713)) + 66.0);
				m_len6 = gen::max(1.0, (m_nl6 * v_spst));
				if (m_pu6 > 0.5) {
					m_len6 = (2.0 * v_spb);
					m_key6 = (m_now * 0.0137);
				}
				m_c06 = (f_hash((m_key6 + 1.0)) - 0.5);
				m_c16 = (f_hash((m_key6 + 2.0)) - 0.5);
				m_c26 = (f_hash((m_key6 + 3.0)) - 0.5);
				m_c36 = (f_hash((m_key6 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 6.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c06)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c16)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c26)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c36)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				v_dv = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((1760.0 + gen::floor(((v_v0 * 13.0) + 0.5))), 0.0);
				m_dtt = gen::min((v_dv * v_spb), 258048.0);
				m_dfb = (v_v1 * 0.95);
				m_dwi = v_v2;
				m_dta = v_v3;
				m_dmax = gen::min((12.0 * sr), (m_dtt * (1.0 + gen::div(7.0, gen::max(0.05, (-gen::log(gen::max(0.001, m_dfb))))))));
				if (m_dta < 0.005) {
					m_dmax = 0.0;
				}
				m_fm6 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm6 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm6 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg6 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl6 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr6 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm6 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a6 <= 0.0) {
					m_gl6 = m_tl6;
					m_gr6 = m_tr6;
					m_mx6 = m_tm6;
				}
				if (m_dql >= m_dmax) {
					m_dst = m_now;
					m_dt = m_dtt;
				}
				m_dql = 0.0;
			}
			v_wl = v_xl;
			v_wr = v_xr;
			m_dt = (m_dt + ((m_dtt - m_dt) * 0.0005));
			v_dp = (m_now - m_dt);
			v_yl = 0.0;
			v_yr = 0.0;
			if (v_dp >= (m_dst + 1.0)) {
				v_qi = gen::floor(v_dp);
				v_qf = (v_dp - v_qi);
				v_q0 = (v_qi - (262144.0 * gen::floor((v_qi / 262144.0))));
				v_q1 = (v_q0 + 1.0);
				if (v_q1 >= 262144.0) {
					v_q1 = 0.0;
				}
				v_ya = m_b6.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0);
				v_yb = m_b6.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0);
				v_yl = (v_ya + (v_qf * (v_yb - v_ya)));
				v_ya = m_b6.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 1.0);
				v_yb = m_b6.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 1.0);
				v_yr = (v_ya + (v_qf * (v_yb - v_ya)));
			}
			v_dl = ((v_xl * (1.0 - m_dwi)) + (((v_xl + v_xr) * 0.5) * m_dwi));
			v_dr = (v_xr * (1.0 - m_dwi));
			v_dl = ((v_dl * m_a6) + (m_dfb * ((v_yl * (1.0 - m_dwi)) + (v_yr * m_dwi))));
			v_dr = ((v_dr * m_a6) + (m_dfb * ((v_yr * (1.0 - m_dwi)) + (v_yl * m_dwi))));
			v_dl = gen::clamp(v_dl, (-3.0), 3.0);
			v_dr = gen::clamp(v_dr, (-3.0), 3.0);
			m_b6.poke(v_dl, v_wi, 0.0);
			m_b6.poke(v_dr, v_wi, 1.0);
			m_dql = (m_dql + 1.0);
			if (m_a6 > 0.0) {
				m_dql = 0.0;
			}
			v_wl = v_yl;
			v_wr = v_yr;
			if (m_fm6 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg6 * (m_fg6 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg6) * m_f16)) - m_f26) * v_fk);
				v_bb = ((m_fg6 * v_h0) + m_f16);
				m_f16 = ((m_fg6 * v_h0) + v_bb);
				v_lw = ((m_fg6 * v_bb) + m_f26);
				m_f26 = ((m_fg6 * v_bb) + v_lw);
				if (m_fm6 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg6) * m_f36)) - m_f46) * v_fk);
				v_bb = ((m_fg6 * v_h0) + m_f36);
				m_f36 = ((m_fg6 * v_h0) + v_bb);
				v_lw = ((m_fg6 * v_bb) + m_f46);
				m_f46 = ((m_fg6 * v_bb) + v_lw);
				if (m_fm6 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl6 = (m_gl6 + ((m_tl6 - m_gl6) * 0.005));
			m_gr6 = (m_gr6 + ((m_tr6 - m_gr6) * 0.005));
			m_mx6 = (m_mx6 + ((m_tm6 - m_mx6) * 0.005));
			if (v_tg > 0.5) {
				m_a6 = gen::min(1.0, (m_a6 + v_kfd));
			} else {
				m_a6 = gen::max(0.0, (m_a6 - v_kfd));
			}
			v_ma = ((m_a6 + ((1.0 - m_a6) * m_dta)) * m_mx6);
			v_xl = (v_xl + ((v_ma * v_wl) * m_gl6));
			v_xr = (v_xr + ((v_ma * v_wr) * m_gr6));
			m_age6 = (m_age6 + 1.0);
		}
		v_out9 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		v_tg = gen::max((m_on7 * v_po), m_pu7);
		if ((m_solo >= 0.0) && (m_solo != 7.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg07 < 0.5) || ((v_nw7 > 0.5) && (m_pu7 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg07 = v_tg;
		if ((m_a7 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age7 = 0.0;
				m_key7 = (((m_id7 * 1.37) + (m_seed * 0.713)) + 77.0);
				m_len7 = gen::max(1.0, (m_nl7 * v_spst));
				if (m_pu7 > 0.5) {
					m_len7 = (2.0 * v_spb);
					m_key7 = (m_now * 0.0137);
				}
				m_c07 = (f_hash((m_key7 + 1.0)) - 0.5);
				m_c17 = (f_hash((m_key7 + 2.0)) - 0.5);
				m_c27 = (f_hash((m_key7 + 3.0)) - 0.5);
				m_c37 = (f_hash((m_key7 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 7.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c07)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c17)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c27)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c37)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				m_oa = gen::pow(10.0, ((v_v0 * 42.0) / 20.0));
				m_oc = gen::pow(m_oa, (-0.55));
				m_oty = gen::floor(((v_v1 * 3.0) + 0.5));
				m_oto = (1.0 - gen::exp(gen::div(((-6.283185307179586) * gen::min((0.45 * sr), (400.0 * gen::pow(50.0, v_v2)))), sr)));
				m_obi = (v_v3 * 0.8);
				m_fm7 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm7 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm7 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg7 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl7 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr7 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm7 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a7 <= 0.0) {
					m_gl7 = m_tl7;
					m_gr7 = m_tr7;
					m_mx7 = m_tm7;
					m_f17 = 0.0;
					m_f27 = 0.0;
					m_f37 = 0.0;
					m_f47 = 0.0;
				}
				m_o1 = 0.0;
				m_o2 = 0.0;
			}
			v_wl = v_xl;
			v_wr = v_xr;
			v_wl = f_shape(((v_xl * m_oa) + m_obi), m_oty);
			v_wr = f_shape(((v_xr * m_oa) + m_obi), m_oty);
			m_oy = ((v_wl - m_oz) + (0.9995 * m_oy));
			m_oz = v_wl;
			m_oyr = ((v_wr - m_ozr) + (0.9995 * m_oyr));
			m_ozr = v_wr;
			m_o1 = (m_o1 + ((m_oy - m_o1) * m_oto));
			m_o2 = (m_o2 + ((m_oyr - m_o2) * m_oto));
			v_wl = (m_o1 * m_oc);
			v_wr = (m_o2 * m_oc);
			if (m_fm7 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg7 * (m_fg7 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg7) * m_f17)) - m_f27) * v_fk);
				v_bb = ((m_fg7 * v_h0) + m_f17);
				m_f17 = ((m_fg7 * v_h0) + v_bb);
				v_lw = ((m_fg7 * v_bb) + m_f27);
				m_f27 = ((m_fg7 * v_bb) + v_lw);
				if (m_fm7 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg7) * m_f37)) - m_f47) * v_fk);
				v_bb = ((m_fg7 * v_h0) + m_f37);
				m_f37 = ((m_fg7 * v_h0) + v_bb);
				v_lw = ((m_fg7 * v_bb) + m_f47);
				m_f47 = ((m_fg7 * v_bb) + v_lw);
				if (m_fm7 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl7 = (m_gl7 + ((m_tl7 - m_gl7) * 0.005));
			m_gr7 = (m_gr7 + ((m_tr7 - m_gr7) * 0.005));
			m_mx7 = (m_mx7 + ((m_tm7 - m_mx7) * 0.005));
			if (v_tg > 0.5) {
				m_a7 = gen::min(1.0, (m_a7 + v_kfd));
			} else {
				m_a7 = gen::max(0.0, (m_a7 - v_kfd));
			}
			v_ma = (m_a7 * m_mx7);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl7) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr7) - v_xr)));
			m_age7 = (m_age7 + 1.0);
		}
		v_out10 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		v_tg = gen::max((m_on8 * v_po), m_pu8);
		if ((m_solo >= 0.0) && (m_solo != 8.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg08 < 0.5) || ((v_nw8 > 0.5) && (m_pu8 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg08 = v_tg;
		if ((m_a8 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age8 = 0.0;
				m_key8 = (((m_id8 * 1.37) + (m_seed * 0.713)) + 88.0);
				m_len8 = gen::max(1.0, (m_nl8 * v_spst));
				if (m_pu8 > 0.5) {
					m_len8 = (2.0 * v_spb);
					m_key8 = (m_now * 0.0137);
				}
				m_c08 = (f_hash((m_key8 + 1.0)) - 0.5);
				m_c18 = (f_hash((m_key8 + 2.0)) - 0.5);
				m_c28 = (f_hash((m_key8 + 3.0)) - 0.5);
				m_c38 = (f_hash((m_key8 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 8.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c08)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c18)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c28)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c38)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				m_cr = gen::min(1.0, gen::div((200.0 * gen::pow(240.0, v_v0)), sr));
				m_cq = gen::pow(2.0, (v_v1 * 15.0));
				m_cj = v_v2;
				m_cs1 = v_v3;
				m_fm8 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm8 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm8 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg8 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl8 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr8 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm8 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a8 <= 0.0) {
					m_gl8 = m_tl8;
					m_gr8 = m_tr8;
					m_mx8 = m_tm8;
					m_f18 = 0.0;
					m_f28 = 0.0;
					m_f38 = 0.0;
					m_f48 = 0.0;
				}
				m_cp = 1.0;
				m_cl = v_xl;
				m_cz = v_xr;
			}
			v_wl = v_xl;
			v_wr = v_xr;
			v_cn = rng.noise();
			m_cp = (m_cp + (m_cr * (1.0 + ((m_cj * v_cn) * 0.95))));
			if (m_cp >= 1.0) {
				m_cp = (m_cp - gen::floor(m_cp));
				m_cl0 = m_cl;
				m_cz0 = m_cz;
				m_cl = gen::div(gen::floor(((v_xl * m_cq) + 0.5)), m_cq);
				m_cz = gen::div(gen::floor(((v_xr * m_cq) + 0.5)), m_cq);
			}
			v_wl = (m_cl + ((m_cs1 * (1.0 - m_cp)) * (m_cl0 - m_cl)));
			v_wr = (m_cz + ((m_cs1 * (1.0 - m_cp)) * (m_cz0 - m_cz)));
			if (m_fm8 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg8 * (m_fg8 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg8) * m_f18)) - m_f28) * v_fk);
				v_bb = ((m_fg8 * v_h0) + m_f18);
				m_f18 = ((m_fg8 * v_h0) + v_bb);
				v_lw = ((m_fg8 * v_bb) + m_f28);
				m_f28 = ((m_fg8 * v_bb) + v_lw);
				if (m_fm8 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg8) * m_f38)) - m_f48) * v_fk);
				v_bb = ((m_fg8 * v_h0) + m_f38);
				m_f38 = ((m_fg8 * v_h0) + v_bb);
				v_lw = ((m_fg8 * v_bb) + m_f48);
				m_f48 = ((m_fg8 * v_bb) + v_lw);
				if (m_fm8 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl8 = (m_gl8 + ((m_tl8 - m_gl8) * 0.005));
			m_gr8 = (m_gr8 + ((m_tr8 - m_gr8) * 0.005));
			m_mx8 = (m_mx8 + ((m_tm8 - m_mx8) * 0.005));
			if (v_tg > 0.5) {
				m_a8 = gen::min(1.0, (m_a8 + v_kfd));
			} else {
				m_a8 = gen::max(0.0, (m_a8 - v_kfd));
			}
			v_ma = (m_a8 * m_mx8);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl8) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr8) - v_xr)));
			m_age8 = (m_age8 + 1.0);
		}
		v_out11 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		v_tg = gen::max((m_on9 * v_po), m_pu9);
		if ((m_solo >= 0.0) && (m_solo != 9.0)) {
			v_tg = 0.0;
		}
		v_st1 = 0.0;
		if ((v_tg > 0.5) && ((m_tg09 < 0.5) || ((v_nw9 > 0.5) && (m_pu9 < 0.5)))) {
			v_st1 = 1.0;
		}
		m_tg09 = v_tg;
		if ((m_a9 > 0.0) || (v_tg > 0.0)) {
			if (v_st1 > 0.5) {
				m_age9 = 0.0;
				m_key9 = (((m_id9 * 1.37) + (m_seed * 0.713)) + 99.0);
				m_len9 = gen::max(1.0, (m_nl9 * v_spst));
				if (m_pu9 > 0.5) {
					m_len9 = (2.0 * v_spb);
					m_key9 = (m_now * 0.0137);
				}
				m_c09 = (f_hash((m_key9 + 1.0)) - 0.5);
				m_c19 = (f_hash((m_key9 + 2.0)) - 0.5);
				m_c29 = (f_hash((m_key9 + 3.0)) - 0.5);
				m_c39 = (f_hash((m_key9 + 4.0)) - 0.5);
			}
			if ((v_tick > 0.5) || (v_st1 > 0.5)) {
				v_pb = (((m_cs * 11.0) + 9.0) * 10.0);
				v_v0 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0) + (m_chaos * m_c09)), 0.0, 1.0);
				v_v1 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0) + (m_chaos * m_c19)), 0.0, 1.0);
				v_v2 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + (m_chaos * m_c29)), 0.0, 1.0);
				v_v3 = gen::clamp((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0) + (m_chaos * m_c39)), 0.0, 1.0);
				v_v4 = ((m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) * 2.0) - 1.0);
				v_v5 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 5.0), 0.0);
				v_v6 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 6.0), 0.0);
				v_v7 = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 7.0), 0.0);
				m_nf = gen::pow(5000.0, v_v0);
				m_nde = v_v1;
				m_nsw = ((v_v2 - 0.5) * 6.0);
				m_nst = (v_v3 * 0.5);
				m_fm9 = 0.0;
				v_fc = 1000.0;
				if (v_v4 < (-0.02)) {
					m_fm9 = 1.0;
					v_fc = (60.0 * gen::pow(333.0, (1.0 + v_v4)));
				}
				if (v_v4 > 0.02) {
					m_fm9 = 2.0;
					v_fc = (20.0 * gen::pow(500.0, v_v4));
				}
				m_fg9 = gen::tan((3.141592653589793 * gen::min(0.45, gen::div(v_fc, sr))));
				v_vg = gen::pow(10.0, (((v_v6 * 36.0) - 24.0) / 20.0));
				m_tl9 = (v_vg * gen::min(1.0, (2.0 - (2.0 * v_v5))));
				m_tr9 = (v_vg * gen::min(1.0, (2.0 * v_v5)));
				m_tm9 = v_v7;
			}
			if (v_st1 > 0.5) {
				if (m_a9 <= 0.0) {
					m_gl9 = m_tl9;
					m_gr9 = m_tr9;
					m_mx9 = m_tm9;
					m_f19 = 0.0;
					m_f29 = 0.0;
					m_f39 = 0.0;
					m_f49 = 0.0;
				}
				m_np = 0.25;
			}
			v_wl = v_xl;
			v_wr = v_xr;
			m_np = (m_np + gen::div((m_nf * gen::pow(2.0, (m_nsw * gen::min(1.0, gen::div(m_age9, m_len9))))), sr));
			m_np = (m_np - gen::floor(m_np));
			v_wl = (v_xl * ((1.0 - m_nde) + (m_nde * gen::sin((6.283185307179586 * m_np)))));
			v_wr = (v_xr * ((1.0 - m_nde) + (m_nde * gen::sin((6.283185307179586 * (m_np + m_nst))))));
			if (m_fm9 > 0.5) {
				v_fk = gen::div(1.0, (1.0 + (m_fg9 * (m_fg9 + 1.2))));
				v_h0 = (((v_wl - ((1.2 + m_fg9) * m_f19)) - m_f29) * v_fk);
				v_bb = ((m_fg9 * v_h0) + m_f19);
				m_f19 = ((m_fg9 * v_h0) + v_bb);
				v_lw = ((m_fg9 * v_bb) + m_f29);
				m_f29 = ((m_fg9 * v_bb) + v_lw);
				if (m_fm9 > 1.5) {
					v_wl = v_h0;
				} else {
					v_wl = v_lw;
				}
				v_h0 = (((v_wr - ((1.2 + m_fg9) * m_f39)) - m_f49) * v_fk);
				v_bb = ((m_fg9 * v_h0) + m_f39);
				m_f39 = ((m_fg9 * v_h0) + v_bb);
				v_lw = ((m_fg9 * v_bb) + m_f49);
				m_f49 = ((m_fg9 * v_bb) + v_lw);
				if (m_fm9 > 1.5) {
					v_wr = v_h0;
				} else {
					v_wr = v_lw;
				}
			}
			m_gl9 = (m_gl9 + ((m_tl9 - m_gl9) * 0.005));
			m_gr9 = (m_gr9 + ((m_tr9 - m_gr9) * 0.005));
			m_mx9 = (m_mx9 + ((m_tm9 - m_mx9) * 0.005));
			if (v_tg > 0.5) {
				m_a9 = gen::min(1.0, (m_a9 + v_kfd));
			} else {
				m_a9 = gen::max(0.0, (m_a9 - v_kfd));
			}
			v_ma = (m_a9 * m_mx9);
			v_xl = (v_xl + (v_ma * ((v_wl * m_gl9) - v_xl)));
			v_xr = (v_xr + (v_ma * ((v_wr * m_gr9) - v_xr)));
			m_age9 = (m_age9 + 1.0);
		}
		v_out12 = gen::max(gen::abs(v_xl), gen::abs(v_xr));
		m_mfs = (m_mfs + ((m_mfil - m_mfs) * 0.002));
		if (m_mfs < 0.995) {
			if (v_tick > 0.5) {
				m_mg = gen::tan((3.141592653589793 * gen::min(0.45, gen::div((80.0 * gen::pow(250.0, m_mfs)), sr))));
			}
			v_fk = gen::div(1.0, (1.0 + (m_mg * (m_mg + 1.0))));
			v_h0 = (((v_xl - ((1.0 + m_mg) * m_m1)) - m_m2) * v_fk);
			v_bb = ((m_mg * v_h0) + m_m1);
			m_m1 = ((m_mg * v_h0) + v_bb);
			v_lw = ((m_mg * v_bb) + m_m2);
			m_m2 = ((m_mg * v_bb) + v_lw);
			v_xl = v_lw;
			v_h0 = (((v_xr - ((1.0 + m_mg) * m_m3)) - m_m4) * v_fk);
			v_bb = ((m_mg * v_h0) + m_m3);
			m_m3 = ((m_mg * v_h0) + v_bb);
			v_lw = ((m_mg * v_bb) + m_m4);
			m_m4 = ((m_mg * v_bb) + v_lw);
			v_xr = v_lw;
		}
		m_mxs = (m_mxs + ((m_mixp - m_mxs) * 0.002));
		m_lvs = (m_lvs + ((m_lev - m_lvs) * 0.002));
		v_outl = ((v_inl + (m_mxs * (v_xl - v_inl))) * m_lvs);
		v_outr = ((v_inr + (m_mxs * (v_xr - v_inr))) * m_lvs);
		m_pin = gen::max(m_pin, gen::max(gen::abs(v_inl), gen::abs(v_inr)));
		m_pout = gen::max(m_pout, gen::max(gen::abs(v_outl), gen::abs(v_outr)));
		v_bin = gen::clamp(gen::floor((v_pos * 8.0)), 0.0, 127.0);
		if (v_bin != m_lbin) {
			if (m_lbin >= 0.0) {
				m_st.poke(m_pin, (32.0 + m_lbin), 0.0);
				m_st.poke(m_pout, (160.0 + m_lbin), 0.0);
			}
			m_lbin = v_bin;
			m_pin = 0.0;
			m_pout = 0.0;
		}
		if (v_tick > 0.5) {
			m_st.poke(v_stp, 0.0, 0.0);
			m_st.poke(m_cs, 1.0, 0.0);
			m_st.poke(v_po, 2.0, 0.0);
			m_st.poke(m_a0, 4.0, 0.0);
			m_st.poke(m_a1, 5.0, 0.0);
			m_st.poke(m_a2, 6.0, 0.0);
			m_st.poke(m_a3, 7.0, 0.0);
			m_st.poke(m_a4, 8.0, 0.0);
			m_st.poke(m_a5, 9.0, 0.0);
			m_st.poke(m_a6, 10.0, 0.0);
			m_st.poke(m_a7, 11.0, 0.0);
			m_st.poke(m_a8, 12.0, 0.0);
			m_st.poke(m_a9, 13.0, 0.0);
		}
		v_out1 = v_outl;
		v_out2 = v_outr;
		v_out13 = v_pos;
		v_out14 = m_rsel;
		v_out15 = v_cyc;
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6; out[6] = v_out7; out[7] = v_out8; out[8] = v_out9; out[9] = v_out10; out[10] = v_out11; out[11] = v_out12; out[12] = v_out13; out[13] = v_out14; out[14] = v_out15;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_hash(double v_x) noexcept
	{
		double v_h = 0.0;
		v_h = (gen::sin(((v_x * 12.9898) + 78.233)) * 43758.5453);
		return (v_h - gen::floor(v_h));
	}
	double f_shape(double v_x, double v_ty) noexcept
	{
		double v_y = 0.0;
		v_y = gen::tanh(v_x);
		if ((v_ty > 0.5) && (v_ty < 1.5)) {
			v_y = gen::clamp(v_x, (-1.0), 1.0);
		}
		if ((v_ty > 1.5) && (v_ty < 2.5)) {
			v_y = gen::sin((gen::clamp(v_x, (-50.0), 50.0) * 1.5707963));
		}
		if (v_ty > 2.5) {
			v_y = ((gen::tanh(gen::abs(v_x)) * 1.4) - (0.4 * gen::tanh(v_x)));
		}
		return v_y;
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_bt = 0.0;
	double m_play = 0.0;
	double m_tempo = 120.0;
	double m_steps = 16.0;
	double m_stb = 0.25;
	double m_loop = 1.0;
	double m_sc = 0.0;
	double m_qz = 0.0;
	double m_trg = 0.0;
	double m_gated = 0.0;
	double m_held = 0.0;
	double m_pat = 1.0;
	double m_seed = 1.0;
	double m_chance = 1.0;
	double m_chaos = 0.0;
	double m_mfil = 1.0;
	double m_mixp = 1.0;
	double m_lev = 1.0;
	double m_solo = (-1.0);
	double m_rev = 0.0;
	double m_ofs = 0.0;
	double m_pu0 = 0.0;
	double m_pu1 = 0.0;
	double m_pu2 = 0.0;
	double m_pu3 = 0.0;
	double m_pu4 = 0.0;
	double m_pu5 = 0.0;
	double m_pu6 = 0.0;
	double m_pu7 = 0.0;
	double m_pu8 = 0.0;
	double m_pu9 = 0.0;
	double m_now = 0.0;
	double m_lph = 0.0;
	double m_cs = 0.0;
	double m_pend = 0.0;
	double m_ltrg = 0.0;
	double m_lqz = (-1.0);
	double m_p0 = 0.0;
	double m_lpl = 0.0;
	double m_lkey = (-1.0);
	double m_free = 0.0;
	double m_lbin = (-1.0);
	double m_pin = 0.0;
	double m_pout = 0.0;
	double m_mxs = 1.0;
	double m_lvs = 1.0;
	double m_mfs = 1.0;
	double m_mg = 0.0;
	double m_m1 = 0.0;
	double m_m2 = 0.0;
	double m_m3 = 0.0;
	double m_m4 = 0.0;
	double m_evs = 0.0;
	double m_rsel = (-1.0);
	double m_on0 = 0.0;
	double m_id0 = (-1.0);
	double m_a0 = 0.0;
	double m_tg00 = 0.0;
	double m_age0 = 0.0;
	double m_len0 = 1.0;
	double m_key0 = 0.0;
	double m_c00 = 0.0;
	double m_c10 = 0.0;
	double m_c20 = 0.0;
	double m_c30 = 0.0;
	double m_fg0 = 0.0;
	double m_fm0 = 0.0;
	double m_f10 = 0.0;
	double m_f20 = 0.0;
	double m_f30 = 0.0;
	double m_f40 = 0.0;
	double m_gl0 = 0.0;
	double m_gr0 = 0.0;
	double m_mx0 = 0.0;
	double m_tl0 = 0.0;
	double m_tr0 = 0.0;
	double m_tm0 = 0.0;
	double m_nl0 = 1.0;
	double m_rt = 0.0;
	double m_rd = 4800.0;
	double m_rk = 0.0;
	double m_rg = 0.0;
	double m_rs = 0.0;
	double m_rdec = 0.0;
	double m_rpit = 0.0;
	double m_racc = 0.0;
	double m_rgs = 0.0;
	double m_rbase = 4800.0;
	double m_hA0 = 0.0;
	double m_sA0 = 0.0;
	double m_hB0 = 0.0;
	double m_sB0 = 0.0;
	double m_xf0 = 0.0;
	double m_xd0 = 0.0;
	double m_on1 = 0.0;
	double m_id1 = (-1.0);
	double m_a1 = 0.0;
	double m_tg01 = 0.0;
	double m_age1 = 0.0;
	double m_len1 = 1.0;
	double m_key1 = 0.0;
	double m_c01 = 0.0;
	double m_c11 = 0.0;
	double m_c21 = 0.0;
	double m_c31 = 0.0;
	double m_fg1 = 0.0;
	double m_fm1 = 0.0;
	double m_f11 = 0.0;
	double m_f21 = 0.0;
	double m_f31 = 0.0;
	double m_f41 = 0.0;
	double m_gl1 = 0.0;
	double m_gr1 = 0.0;
	double m_mx1 = 0.0;
	double m_tl1 = 0.0;
	double m_tr1 = 0.0;
	double m_tm1 = 0.0;
	double m_nl1 = 1.0;
	double m_ut = 0.0;
	double m_ud = 4800.0;
	double m_uam = 0.0;
	double m_urg = 0.0;
	double m_urv = 0.0;
	double m_uk = 0.0;
	double m_hA1 = 0.0;
	double m_sA1 = 0.0;
	double m_hB1 = 0.0;
	double m_sB1 = 0.0;
	double m_xf1 = 0.0;
	double m_xd1 = 0.0;
	double m_on2 = 0.0;
	double m_id2 = (-1.0);
	double m_a2 = 0.0;
	double m_tg02 = 0.0;
	double m_age2 = 0.0;
	double m_len2 = 1.0;
	double m_key2 = 0.0;
	double m_c02 = 0.0;
	double m_c12 = 0.0;
	double m_c22 = 0.0;
	double m_c32 = 0.0;
	double m_fg2 = 0.0;
	double m_fm2 = 0.0;
	double m_f12 = 0.0;
	double m_f22 = 0.0;
	double m_f32 = 0.0;
	double m_f42 = 0.0;
	double m_gl2 = 0.0;
	double m_gr2 = 0.0;
	double m_mx2 = 0.0;
	double m_tl2 = 0.0;
	double m_tr2 = 0.0;
	double m_tm2 = 0.0;
	double m_nl2 = 1.0;
	double m_tv = 0.0;
	double m_ta = 0.0;
	double m_tb = 0.0;
	double m_tpa = 0.0;
	double m_tpb = 0.0;
	double m_tsp = 0.0;
	double m_tgr = 4800.0;
	double m_tji = 0.0;
	double m_trt = 0.0;
	double m_on3 = 0.0;
	double m_id3 = (-1.0);
	double m_a3 = 0.0;
	double m_tg03 = 0.0;
	double m_age3 = 0.0;
	double m_len3 = 1.0;
	double m_key3 = 0.0;
	double m_c03 = 0.0;
	double m_c13 = 0.0;
	double m_c23 = 0.0;
	double m_c33 = 0.0;
	double m_fg3 = 0.0;
	double m_fm3 = 0.0;
	double m_f13 = 0.0;
	double m_f23 = 0.0;
	double m_f33 = 0.0;
	double m_f43 = 0.0;
	double m_gl3 = 0.0;
	double m_gr3 = 0.0;
	double m_mx3 = 0.0;
	double m_tl3 = 0.0;
	double m_tr3 = 0.0;
	double m_tm3 = 0.0;
	double m_nl3 = 1.0;
	double m_vt = 0.0;
	double m_vd = 4800.0;
	double m_vch = 0.0;
	double m_vfd = 0.0;
	double m_vrt = 0.0;
	double m_vk = 0.0;
	double m_hA3 = 0.0;
	double m_sA3 = 0.0;
	double m_hB3 = 0.0;
	double m_sB3 = 0.0;
	double m_xf3 = 0.0;
	double m_xd3 = 0.0;
	double m_on4 = 0.0;
	double m_id4 = (-1.0);
	double m_a4 = 0.0;
	double m_tg04 = 0.0;
	double m_age4 = 0.0;
	double m_len4 = 1.0;
	double m_key4 = 0.0;
	double m_c04 = 0.0;
	double m_c14 = 0.0;
	double m_c24 = 0.0;
	double m_c34 = 0.0;
	double m_fg4 = 0.0;
	double m_fm4 = 0.0;
	double m_f14 = 0.0;
	double m_f24 = 0.0;
	double m_f34 = 0.0;
	double m_f44 = 0.0;
	double m_gl4 = 0.0;
	double m_gr4 = 0.0;
	double m_mx4 = 0.0;
	double m_tl4 = 0.0;
	double m_tr4 = 0.0;
	double m_tm4 = 0.0;
	double m_nl4 = 1.0;
	double m_pp = 0.0;
	double m_ptm = 0.0;
	double m_pcv = 0.0;
	double m_pmo = 0.0;
	double m_pww = 0.0;
	double m_pgs = 0.0;
	double m_on5 = 0.0;
	double m_id5 = (-1.0);
	double m_a5 = 0.0;
	double m_tg05 = 0.0;
	double m_age5 = 0.0;
	double m_len5 = 1.0;
	double m_key5 = 0.0;
	double m_c05 = 0.0;
	double m_c15 = 0.0;
	double m_c25 = 0.0;
	double m_c35 = 0.0;
	double m_fg5 = 0.0;
	double m_fm5 = 0.0;
	double m_f15 = 0.0;
	double m_f25 = 0.0;
	double m_f35 = 0.0;
	double m_f45 = 0.0;
	double m_gl5 = 0.0;
	double m_gr5 = 0.0;
	double m_mx5 = 0.0;
	double m_tl5 = 0.0;
	double m_tr5 = 0.0;
	double m_tm5 = 0.0;
	double m_nl5 = 1.0;
	double m_gtm = 0.0;
	double m_gd = 4800.0;
	double m_gwi = 0.0;
	double m_gsh = 0.0;
	double m_gsw = 0.0;
	double m_gk = 0.0;
	double m_gev = 0.0;
	double m_on6 = 0.0;
	double m_id6 = (-1.0);
	double m_a6 = 0.0;
	double m_tg06 = 0.0;
	double m_age6 = 0.0;
	double m_len6 = 1.0;
	double m_key6 = 0.0;
	double m_c06 = 0.0;
	double m_c16 = 0.0;
	double m_c26 = 0.0;
	double m_c36 = 0.0;
	double m_fg6 = 0.0;
	double m_fm6 = 0.0;
	double m_f16 = 0.0;
	double m_f26 = 0.0;
	double m_f36 = 0.0;
	double m_f46 = 0.0;
	double m_gl6 = 0.0;
	double m_gr6 = 0.0;
	double m_mx6 = 0.0;
	double m_tl6 = 0.0;
	double m_tr6 = 0.0;
	double m_tm6 = 0.0;
	double m_nl6 = 1.0;
	double m_dt = 4800.0;
	double m_dtt = 4800.0;
	double m_dfb = 0.0;
	double m_dwi = 0.0;
	double m_dta = 0.0;
	double m_dst = 0.0;
	double m_dql = 1000000000.0;
	double m_dmax = 0.0;
	double m_on7 = 0.0;
	double m_id7 = (-1.0);
	double m_a7 = 0.0;
	double m_tg07 = 0.0;
	double m_age7 = 0.0;
	double m_len7 = 1.0;
	double m_key7 = 0.0;
	double m_c07 = 0.0;
	double m_c17 = 0.0;
	double m_c27 = 0.0;
	double m_c37 = 0.0;
	double m_fg7 = 0.0;
	double m_fm7 = 0.0;
	double m_f17 = 0.0;
	double m_f27 = 0.0;
	double m_f37 = 0.0;
	double m_f47 = 0.0;
	double m_gl7 = 0.0;
	double m_gr7 = 0.0;
	double m_mx7 = 0.0;
	double m_tl7 = 0.0;
	double m_tr7 = 0.0;
	double m_tm7 = 0.0;
	double m_nl7 = 1.0;
	double m_oa = 0.0;
	double m_oc = 0.0;
	double m_oty = 0.0;
	double m_oto = 0.0;
	double m_obi = 0.0;
	double m_o1 = 0.0;
	double m_o2 = 0.0;
	double m_oz = 0.0;
	double m_oy = 0.0;
	double m_ozr = 0.0;
	double m_oyr = 0.0;
	double m_on8 = 0.0;
	double m_id8 = (-1.0);
	double m_a8 = 0.0;
	double m_tg08 = 0.0;
	double m_age8 = 0.0;
	double m_len8 = 1.0;
	double m_key8 = 0.0;
	double m_c08 = 0.0;
	double m_c18 = 0.0;
	double m_c28 = 0.0;
	double m_c38 = 0.0;
	double m_fg8 = 0.0;
	double m_fm8 = 0.0;
	double m_f18 = 0.0;
	double m_f28 = 0.0;
	double m_f38 = 0.0;
	double m_f48 = 0.0;
	double m_gl8 = 0.0;
	double m_gr8 = 0.0;
	double m_mx8 = 0.0;
	double m_tl8 = 0.0;
	double m_tr8 = 0.0;
	double m_tm8 = 0.0;
	double m_nl8 = 1.0;
	double m_cp = 0.0;
	double m_cr = 0.0;
	double m_cq = 4800.0;
	double m_cj = 0.0;
	double m_cs1 = 0.0;
	double m_cl = 0.0;
	double m_cz = 0.0;
	double m_cl0 = 0.0;
	double m_cz0 = 0.0;
	double m_on9 = 0.0;
	double m_id9 = (-1.0);
	double m_a9 = 0.0;
	double m_tg09 = 0.0;
	double m_age9 = 0.0;
	double m_len9 = 1.0;
	double m_key9 = 0.0;
	double m_c09 = 0.0;
	double m_c19 = 0.0;
	double m_c29 = 0.0;
	double m_c39 = 0.0;
	double m_fg9 = 0.0;
	double m_fm9 = 0.0;
	double m_f19 = 0.0;
	double m_f29 = 0.0;
	double m_f39 = 0.0;
	double m_f49 = 0.0;
	double m_gl9 = 0.0;
	double m_gr9 = 0.0;
	double m_mx9 = 0.0;
	double m_tl9 = 0.0;
	double m_tr9 = 0.0;
	double m_tm9 = 0.0;
	double m_nl9 = 1.0;
	double m_np = 0.0;
	double m_nf = 0.0;
	double m_nde = 0.0;
	double m_nsw = 0.0;
	double m_nst = 0.0;
	gen::Data<262144, 2> m_b0;
	gen::Data<262144, 2> m_b1;
	gen::Data<262144, 2> m_b2;
	gen::Data<262144, 2> m_b3;
	gen::Data<262144, 2> m_b4;
	gen::Data<262144, 2> m_b6;
	gen::Buffer m_dat;
	gen::Buffer m_par;
	gen::Buffer m_st;
};
