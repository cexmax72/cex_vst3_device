// Generato da tools/genexpr2cpp.js a partire da strings.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class AmbientStringsEngine
{
public:
	enum Param { p_on, p_tune, p_mdl, p_dec, p_bri, p_pos, p_sof, p_bam, p_bsz, p_spd, p_lev, p_nv, p_bend, numParams };
	static constexpr int numIns = 3, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_on: m_on = gen::clamp(v, -1e30, 1e30); break;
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
		m_mv.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_nev = 0.0, v_nall = 0.0, v_np = 0.0, v_nw = 0.0, v_run = 0.0, v_born = 0.0, v_j = 0.0, v_best = 0.0, v_bs = 0.0, v_sc = 0.0;
		double v_fl = 0.0, v_ll = 0.0, v_v = 0.0, v_sf = 0.0, v_fa = 0.0, v_pn = 0.0, v_o1 = 0.0, v_o2 = 0.0, v_br = 0.0, v_ds = 0.0;
		double v_wf = 0.0, v_lb = 0.0, v_kv = 0.0, v_ma = 0.0, v_mb = 0.0, v_bm = 0.0, v_pm = 0.0, v_m = 0.0, v_rt = 0.0, v_fm = 0.0;
		double v_om = 0.0, v_dm = 0.0, v_ra = 0.0, v_nx = 0.0, v_nl = 0.0, v_ex = 0.0, v_hw = 0.0, v_n1 = 0.0, v_nq = 0.0, v_y = 0.0;
		double v_rp = 0.0, v_i1 = 0.0, v_f = 0.0, v_i0 = 0.0, v_i2 = 0.0, v_i3 = 0.0, v_bo = 0.0, v_x0 = 0.0, v_x1 = 0.0, v_x2 = 0.0;
		double v_x3 = 0.0, v_rd = 0.0, v_z = 0.0, v_fd = 0.0, v_kl = 0.0, v_pd = 0.0, v_ym = 0.0, v_k = 0.0, v_y1 = 0.0, v_yn = 0.0;
		double v_bf = 0.0, v_mo = 0.0, v_h = 0.0, v_p1 = 0.0, v_p2 = 0.0, v_p3 = 0.0, v_dr = 0.0, v_gg = 0.0, v_kh = 0.0;
		v_nev = v_in1;
		v_nall = 0.0;
		v_np = v_in2;
		v_nw = v_in3;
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
				v_fl = (440.0 * gen::pow(2.0, (((((v_np - 69.0) + m_tune) + m_bend) + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_best, 0.0)) / 12.0)));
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
				v_sf = gen::clamp(((m_sof + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_best, 3.0)) - (0.25 * (v_v - 0.7))), 0.0, 1.0);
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
			v_br = gen::clamp((m_bri + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 1.0)), 0.0, 1.0);
			v_ds = (gen::max(0.05, m_dec) * ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 1.0) > 0.5) ? 1.0 : 0.6));
			v_fl = gen::min((440.0 * gen::pow(2.0, (((((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 0.0) - 69.0) + m_tune) + m_bend) + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(m_cn, 0.0)) / 12.0))), (0.2 * sr));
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
			v_bm = gen::clamp((m_bri + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_kv, 1.0)), 0.0, 1.0);
			v_pm = gen::clamp((m_pos + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_kv, 2.0)), 0.02, 0.98);
			for (v_m = v_ma; (v_m < v_mb); v_m = (v_m + 1.0)) {
				v_rt = ((v_m < 4.0) ? ((v_m < 2.0) ? ((v_m < 1.0) ? 1.0 : 2.004) : ((v_m < 3.0) ? 2.756 : 4.07)) : ((v_m < 6.0) ? ((v_m < 5.0) ? 5.404 : 6.79) : ((v_m < 7.0) ? 8.933 : 11.34)));
				v_fm = ((440.0 * gen::pow(2.0, (((((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_kv, 0.0) - 69.0) + m_tune) + m_bend) + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_kv, 0.0)) / 12.0))) * v_rt);
				v_om = (6.283185307179586 * gen::min(0.49, gen::div(v_fm, sr)));
				v_dm = ((gen::max(0.05, m_dec) * ((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_kv, 1.0) > 0.5) ? 1.0 : 0.6)) * gen::pow(v_rt, ((-0.4) - (1.6 * (1.0 - v_bm)))));
				v_ra = gen::exp(gen::div((-6.908), (v_dm * sr)));
				m_md.poke(((2.0 * v_ra) * gen::cos(v_om)), ((v_kv * 8.0) + v_m), 0.0);
				m_md.poke((v_ra * v_ra), ((v_kv * 8.0) + v_m), 1.0);
				m_md.poke(((v_fm < (0.45 * sr)) ? ((gen::sin(v_om) * gen::abs(gen::sin(((((3.141592653589793 * v_rt) * v_pm) * 0.5) + 0.15)))) * gen::pow(v_rt, ((-1.2) * (1.0 - v_bm)))) : 0.0), ((v_kv * 8.0) + v_m), 4.0);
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
						v_pd = (m_wp - gen::floor((m_vo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 4.0) * gen::clamp((m_pos + m_mv.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 2.0)), 0.02, 0.5))));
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
	gen::Data<8, 4> m_mv;
};
