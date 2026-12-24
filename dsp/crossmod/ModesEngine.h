// Generato da tools/genexpr2cpp.js a partire da modes.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class ModesEngine
{
public:
	enum Param { p_mode, p_p1, p_p2, p_src, p_freq, p_rate, p_radius, p_space, numParams };
	static constexpr int numIns = 7, numOuts = 6;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_mode: m_mode = gen::clamp(v, 0.0, 4.0); break;
			case p_p1: m_p1 = gen::clamp(v, 0.0, 1.0); break;
			case p_p2: m_p2 = gen::clamp(v, 0.0, 1.0); break;
			case p_src: m_src = gen::clamp(v, 0.0, 3.0); break;
			case p_freq: m_freq = gen::clamp(v, 1.0, 20000.0); break;
			case p_rate: m_rate = gen::clamp(v, 0.0, 50.0); break;
			case p_radius: m_radius = gen::clamp(v, 0.0, 1.0); break;
			case p_space: m_space = gen::clamp(v, 0.0, 2.0); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_init = 0.0;
		m_cur = 0.0;
		m_env = 1.0;
		m_ph = 0.0;
		m_lfo = 0.0;
		m_sx = 0.0;
		m_sy = 0.0;
		m_srad = 0.0;
		m_dist = 0.0;
		m_ang = 0.0;
		m_bk = 0.0;
		m_lpl = 0.0;
		m_lpr = 0.0;
		m_n1 = 1.0;
		m_g1 = 1.0;
		m_b1 = 16.0;
		m_m1 = 0.0;
		m_iu = 0.0;
		m_id = 0.0;
		m_xl = 0.0;
		m_xr = 0.0;
		m_yl = 0.0;
		m_yr = 0.0;
		m_an4.clear();
		m_up.clear();
		m_dn.clear();
		m_da.clear();
		m_db.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2], v_in4 = in[3], v_in5 = in[4], v_in6 = in[5], v_in7 = in[6];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0;
		double v_k = 0.0, v_ua = 0.0, v_ub = 0.0, v_an = 0.0, v_bv = 0.0, v_j = 0.0, v_ha = 0.0, v_hb = 0.0, v_want = 0.0, v_k1 = 0.0;
		double v_mono = 0.0, v_side = 0.0, v_wl = 0.0, v_wr = 0.0, v_cl = 0.0, v_cr = 0.0, v_dt = 0.0, v_o = 0.0, v_u = 0.0, v_x = 0.0;
		double v_y = 0.0, v_r = 0.0, v_a = 0.0, v_room = 0.0, v_far = 0.0, v_d0 = 0.0, v_ear = 0.0, v_d1 = 0.0, v_d2 = 0.0, v_gr = 0.0;
		double v_gl = 0.0, v_at = 0.0, v_kl = 0.0, v_n0 = 0.0, v_nf = 0.0, v_b16 = 0.0, v_b8 = 0.0, v_b4 = 0.0, v_b2 = 0.0, v_c = 0.0;
		double v_v = 0.0, v_x0 = 0.0, v_x1 = 0.0, v_x2 = 0.0, v_x3 = 0.0, v_x4 = 0.0, v_x5 = 0.0, v_x6 = 0.0, v_x7 = 0.0, v_x8 = 0.0;
		double v_x9 = 0.0, v_x10 = 0.0, v_x11 = 0.0, v_x12 = 0.0, v_x13 = 0.0, v_x14 = 0.0, v_x15 = 0.0, v_p = 0.0, v_s = 0.0, v_t0 = 0.0;
		double v_t1 = 0.0, v_w = 0.0, v_z = 0.0, v_kd = 0.0, v_st = 0.0, v_cv = 0.0, v_xo = 0.0;
		m_da.step();
		m_db.step();
		if (m_init == 0.0) {
			for (v_k = 0.0; (v_k < 256.0); v_k = (v_k + 1.0)) {
				v_ua = gen::mod(v_k, 16.0);
				v_ub = gen::floor((v_k / 16.0));
				v_an = 0.0;
				v_bv = 1.0;
				for (v_j = 0.0; (v_j < 4.0); v_j = (v_j + 1.0)) {
					v_ha = gen::floor((v_ua * 0.5));
					v_hb = gen::floor((v_ub * 0.5));
					v_an = (v_an + (((v_ua - (2.0 * v_ha)) * (v_ub - (2.0 * v_hb))) * v_bv));
					v_bv = (v_bv * 2.0);
					v_ua = v_ha;
					v_ub = v_hb;
				}
				m_an4.poke(v_an, gen::mod(v_k, 16.0), gen::floor((v_k / 16.0)));
			}
			m_init = 1.0;
		}
		v_want = gen::max((m_mode - 1.0), 0.0);
		if (v_want != m_cur) {
			m_env = (m_env - gen::div(1.0, (0.008 * sr)));
			if (m_env <= 0.0) {
				m_env = 0.0;
				m_cur = v_want;
			}
		} else {
			m_env = gen::min((m_env + gen::div(1.0, (0.008 * sr))), 1.0);
		}
		v_k1 = gen::div(1.0, (0.01 * sr));
		v_mono = ((v_in5 + v_in6) * 0.5);
		v_side = 0.0;
		if (m_src < 1.0) {
			v_side = v_in3;
		}
		m_da.write(v_mono);
		m_db.write(v_side);
		v_wl = v_in1;
		v_wr = v_in2;
		v_cl = v_in3;
		v_cr = v_in4;
		if ((m_cur > 1.0) && (m_src >= 1.0)) {
			v_dt = gen::div(m_freq, sr);
			m_ph = (m_ph + v_dt);
			m_ph = (m_ph - gen::floor(m_ph));
			v_o = gen::sin((6.283185307179586 * m_ph));
			if (m_src == 2.0) {
				v_o = (1.0 - (4.0 * gen::abs((m_ph - 0.5))));
			}
			if (m_src == 3.0) {
				v_o = ((2.0 * m_ph) - 1.0);
				if (m_ph < v_dt) {
					v_u = gen::div(m_ph, v_dt);
					v_o = (v_o - (((v_u + v_u) - (v_u * v_u)) - 1.0));
				} else if (m_ph > (1.0 - v_dt)) {
					v_u = gen::div((m_ph - 1.0), v_dt);
					v_o = (v_o - ((((v_u * v_u) + v_u) + v_u) + 1.0));
				}
			}
			v_cl = ((v_o * 0.5) * v_in7);
			v_cr = v_cl;
		}
		if (m_cur == 1.0) {
			m_lfo = (m_lfo + gen::div(m_rate, sr));
			m_lfo = (m_lfo - gen::floor(m_lfo));
			m_sx = (m_sx + ((((m_p1 * 2.0) - 1.0) - m_sx) * v_k1));
			m_sy = (m_sy + ((((m_p2 * 2.0) - 1.0) - m_sy) * v_k1));
			m_srad = (m_srad + ((m_radius - m_srad) * v_k1));
			v_x = gen::clamp((m_sx + (gen::sin((6.283185307179586 * m_lfo)) * m_srad)), (-1.0), 1.0);
			v_y = gen::clamp((m_sy + (gen::cos((6.283185307179586 * m_lfo)) * m_srad)), (-1.0), 1.0);
			v_r = gen::sqrt(((v_x * v_x) + (v_y * v_y)));
			v_a = (gen::div(gen::asin(gen::clamp(gen::div(v_x, gen::max(v_r, 0.0001)), (-1.0), 1.0)), 1.5707963267948966) * gen::min((v_r / 0.15), 1.0));
			m_dist = (m_dist + ((gen::div(v_r, gen::sqrt(2.0)) - m_dist) * v_k1));
			m_ang = (m_ang + ((v_a - m_ang) * v_k1));
			m_bk = (m_bk + ((gen::clamp((0.0 - gen::div(v_y, gen::max(v_r, 0.15))), 0.0, 1.0) - m_bk) * v_k1));
			v_room = 0.03;
			v_far = 5.0;
			if (m_space < 1.0) {
				v_room = 0.012;
				v_far = 3.0;
			}
			if (m_space > 1.0) {
				v_room = 0.07;
				v_far = 8.0;
			}
			v_d0 = (((m_dist * v_room) * sr) + 1.0);
			v_ear = (0.0007 * sr);
			v_d1 = (v_d0 + (gen::max(m_ang, 0.0) * v_ear));
			v_d2 = (v_d0 + (gen::max((0.0 - m_ang), 0.0) * v_ear));
			v_gr = gen::sin(((((m_ang * 0.85) + 1.0) * 3.141592653589793) / 4.0));
			v_gl = gen::cos(((((m_ang * 0.85) + 1.0) * 3.141592653589793) / 4.0));
			v_at = gen::div(1.0, (1.0 + ((v_far * m_dist) * m_dist)));
			v_wl = (((m_da.read<gen::Interp::Linear>(v_d1) * v_gl) + (m_db.read<gen::Interp::Linear>(v_d2) * v_gr)) * v_at);
			v_wr = (((m_da.read<gen::Interp::Linear>(v_d2) * v_gr) + (m_db.read<gen::Interp::Linear>(v_d1) * v_gl)) * v_at);
			v_kl = (1.0 - gen::exp((0.0 - gen::div((6.283185307179586 * 2500.0), sr))));
			m_lpl = (m_lpl + ((v_wl - m_lpl) * v_kl));
			m_lpr = (m_lpr + ((v_wr - m_lpr) * v_kl));
			v_wl = (v_wl + (((m_lpl - v_wl) * m_bk) * 0.7));
			v_wr = (v_wr + (((m_lpr - v_wr) * m_bk) * 0.7));
			v_out3 = v_x;
			v_out4 = v_y;
		} else {
			v_out3 = ((m_p1 * 2.0) - 1.0);
			v_out4 = ((m_p2 * 2.0) - 1.0);
		}
		if (m_cur == 2.0) {
			m_n1 = (m_n1 + (((1.0 + (15.0 * m_p1)) - m_n1) * v_k1));
			m_g1 = (m_g1 + ((gen::pow(4.0, ((m_p2 * 2.0) - 1.0)) - m_g1) * v_k1));
			v_n0 = gen::floor(m_n1);
			v_nf = (m_n1 - v_n0);
			v_b16 = ((v_n0 >= 16.0) ? 1.0 : 0.0);
			v_r = (v_n0 - (16.0 * v_b16));
			v_b8 = ((v_r >= 8.0) ? 1.0 : 0.0);
			v_r = (v_r - (8.0 * v_b8));
			v_b4 = ((v_r >= 4.0) ? 1.0 : 0.0);
			v_r = (v_r - (4.0 * v_b4));
			v_b2 = ((v_r >= 2.0) ? 1.0 : 0.0);
			v_r = (v_r - (2.0 * v_b2));
			m_iu = (m_iu + 1.0);
			if (m_iu >= 16.0) {
				m_iu = 0.0;
			}
			for (v_c = 0.0; (v_c < 2.0); v_c = (v_c + 1.0)) {
				v_v = (v_in5 + v_cl);
				if (v_c > 0.0) {
					v_v = (v_in6 + v_cr);
				}
				m_up.poke(v_v, m_iu, v_c);
				m_up.poke(v_v, (m_iu + 16.0), v_c);
				v_x0 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 16.0), v_c);
				v_x1 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 15.0), v_c);
				v_x2 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 14.0), v_c);
				v_x3 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 13.0), v_c);
				v_x4 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 12.0), v_c);
				v_x5 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 11.0), v_c);
				v_x6 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 10.0), v_c);
				v_x7 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 9.0), v_c);
				v_x8 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 8.0), v_c);
				v_x9 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 7.0), v_c);
				v_x10 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 6.0), v_c);
				v_x11 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 5.0), v_c);
				v_x12 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 4.0), v_c);
				v_x13 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 3.0), v_c);
				v_x14 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 2.0), v_c);
				v_x15 = m_up.peek<gen::Interp::None, gen::Bound::Ignore>((m_iu + 1.0), v_c);
				for (v_p = 0.0; (v_p < 4.0); v_p = (v_p + 1.0)) {
					if (v_p == 0.0) {
						v_s = ((((((((((((((((v_x0 * (-0.00000209121771711)) + (v_x1 * 0.000215603468415126)) + (v_x2 * (-0.001031979845224725))) + (v_x3 * 0.002993382919189198)) + (v_x4 * (-0.00675552466262469))) + (v_x5 * 0.012980731871396849)) + (v_x6 * (-0.022998870940457231))) + (v_x7 * 0.045845966120105275)) + (v_x8 * 0.2294724795939109)) + (v_x9 * (-0.01172662510440922))) + (v_x10 * (-0.000219979534350141))) + (v_x11 * 0.002616134500035555)) + (v_x12 * (-0.002287500777283069))) + (v_x13 * 0.001309479094555439)) + (v_x14 * (-0.000514451405140113))) + (v_x15 * 0.000100582262888342));
					} else if (v_p == 1.0) {
						v_s = ((((((((((((((((v_x0 * (-0.000010310549582224)) + (v_x1 * 0.000227100448160342)) + (v_x2 * (-0.001099081573861928))) + (v_x3 * 0.003480613737263499)) + (v_x4 * (-0.008766350310773446))) + (v_x5 * 0.01928078898962967)) + (v_x6 * (-0.041217489530166483))) + (v_x7 * 0.119549784016585031)) + (v_x8 * 0.188147050823222972)) + (v_x9 * (-0.040788727693049927))) + (v_x10 * 0.015528264719479414)) + (v_x11 * (-0.005727275470522623))) + (v_x12 * 0.001700304717199575)) + (v_x13 * (-0.000304426391462206))) + (v_x14 * (-0.000012239752247768))) + (v_x15 * 0.000012577106584844));
					} else if (v_p == 2.0) {
						v_s = ((((((((((((((((v_x0 * 0.000012577106584844) + (v_x1 * (-0.000012239752247768))) + (v_x2 * (-0.000304426391462206))) + (v_x3 * 0.001700304717199575)) + (v_x4 * (-0.005727275470522622))) + (v_x5 * 0.015528264719479415)) + (v_x6 * (-0.04078872769304992))) + (v_x7 * 0.188147050823222972)) + (v_x8 * 0.119549784016585031)) + (v_x9 * (-0.04121748953016649))) + (v_x10 * 0.019280788989629677)) + (v_x11 * (-0.008766350310773455))) + (v_x12 * 0.003480613737263501)) + (v_x13 * (-0.00109908157386193))) + (v_x14 * 0.000227100448160342)) + (v_x15 * (-0.000010310549582224)));
					} else if (v_p == 3.0) {
						v_s = ((((((((((((((((v_x0 * 0.000100582262888342) + (v_x1 * (-0.000514451405140112))) + (v_x2 * 0.001309479094555439)) + (v_x3 * (-0.002287500777283067))) + (v_x4 * 0.002616134500035555)) + (v_x5 * (-0.000219979534350141))) + (v_x6 * (-0.011726625104409218))) + (v_x7 * 0.2294724795939109)) + (v_x8 * 0.045845966120105282)) + (v_x9 * (-0.022998870940457234))) + (v_x10 * 0.012980731871396858)) + (v_x11 * (-0.00675552466262469))) + (v_x12 * 0.0029933829191892)) + (v_x13 * (-0.001031979845224726))) + (v_x14 * 0.000215603468415127)) + (v_x15 * (-0.00000209121771711)));
					}
					v_u = gen::clamp(((v_s * 4.0) * m_g1), (-1.0), 1.0);
					v_t0 = (1.0 + ((v_u - 1.0) * v_b16));
					v_t1 = (v_u + (((((2.0 * v_u) * v_u) - 1.0) - v_u) * v_b16));
					v_w = (((2.0 * v_t0) * v_t1) - v_u);
					v_z = (v_t0 + ((v_t1 - v_t0) * v_b8));
					v_z = (((2.0 * v_z) * v_z) - 1.0);
					v_t0 = (v_z + ((v_w - v_z) * v_b8));
					v_t1 = (v_w + ((v_z - v_w) * v_b8));
					v_w = (((2.0 * v_t0) * v_t1) - v_u);
					v_z = (v_t0 + ((v_t1 - v_t0) * v_b4));
					v_z = (((2.0 * v_z) * v_z) - 1.0);
					v_t0 = (v_z + ((v_w - v_z) * v_b4));
					v_t1 = (v_w + ((v_z - v_w) * v_b4));
					v_w = (((2.0 * v_t0) * v_t1) - v_u);
					v_z = (v_t0 + ((v_t1 - v_t0) * v_b2));
					v_z = (((2.0 * v_z) * v_z) - 1.0);
					v_t0 = (v_z + ((v_w - v_z) * v_b2));
					v_t1 = (v_w + ((v_z - v_w) * v_b2));
					v_w = (((2.0 * v_t0) * v_t1) - v_u);
					v_z = (v_t0 + ((v_t1 - v_t0) * v_r));
					v_z = (((2.0 * v_z) * v_z) - 1.0);
					v_t0 = (v_z + ((v_w - v_z) * v_r));
					v_t1 = (v_w + ((v_z - v_w) * v_r));
					v_z = (v_t0 + ((v_t1 - v_t0) * v_nf));
					m_dn.poke(v_z, (m_id + v_p), v_c);
					m_dn.poke(v_z, ((m_id + v_p) + 64.0), v_c);
				}
				v_s = (((((((((((((((((((((((((((((((((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 67.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 4.0), v_c)) * (-0.00000209121771711)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 66.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 5.0), v_c)) * (-0.000010310549582224))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 65.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 6.0), v_c)) * 0.000012577106584844)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 64.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 7.0), v_c)) * 0.000100582262888342)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 63.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 8.0), v_c)) * 0.000215603468415126)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 62.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 9.0), v_c)) * 0.000227100448160342)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 61.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 10.0), v_c)) * (-0.000012239752247768))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 60.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 11.0), v_c)) * (-0.000514451405140112))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 59.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 12.0), v_c)) * (-0.001031979845224725))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 58.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 13.0), v_c)) * (-0.001099081573861928))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 57.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 14.0), v_c)) * (-0.000304426391462206))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 56.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 15.0), v_c)) * 0.001309479094555439)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 55.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 16.0), v_c)) * 0.002993382919189198)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 54.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 17.0), v_c)) * 0.003480613737263499)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 53.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 18.0), v_c)) * 0.001700304717199575)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 52.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 19.0), v_c)) * (-0.002287500777283067))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 51.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 20.0), v_c)) * (-0.00675552466262469))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 50.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 21.0), v_c)) * (-0.008766350310773446))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 49.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 22.0), v_c)) * (-0.005727275470522622))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 48.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 23.0), v_c)) * 0.002616134500035555)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 47.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 24.0), v_c)) * 0.012980731871396849)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 46.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 25.0), v_c)) * 0.01928078898962967)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 45.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 26.0), v_c)) * 0.015528264719479415)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 44.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 27.0), v_c)) * (-0.000219979534350141))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 43.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 28.0), v_c)) * (-0.022998870940457231))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 42.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 29.0), v_c)) * (-0.041217489530166483))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 41.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 30.0), v_c)) * (-0.04078872769304992))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 40.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 31.0), v_c)) * (-0.011726625104409218))) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 39.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 32.0), v_c)) * 0.045845966120105275)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 38.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 33.0), v_c)) * 0.119549784016585031)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 37.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 34.0), v_c)) * 0.188147050823222972)) + ((m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 36.0), v_c) + m_dn.peek<gen::Interp::None, gen::Bound::Ignore>((m_id + 35.0), v_c)) * 0.2294724795939109));
				if (v_c > 0.0) {
					v_wr = (v_s * 0.7);
				} else {
					v_wl = (v_s * 0.7);
				}
			}
			m_id = (m_id + 4.0);
			if (m_id >= 64.0) {
				m_id = 0.0;
			}
			v_kd = (1.0 - gen::div((6.283185307179586 * 8.0), sr));
			v_v = v_wl;
			m_yl = ((v_v - m_xl) + (v_kd * m_yl));
			m_xl = v_v;
			v_wl = m_yl;
			v_v = v_wr;
			m_yr = ((v_v - m_xr) + (v_kd * m_yr));
			m_xr = v_v;
			v_wr = m_yr;
		}
		if (m_cur == 3.0) {
			m_b1 = (m_b1 + (((16.0 - (15.0 * m_p1)) - m_b1) * v_k1));
			m_m1 = (m_m1 + (((m_p2 * 2.0) - m_m1) * v_k1));
			v_st = gen::pow(2.0, (16.0 - m_b1));
			for (v_c = 0.0; (v_c < 2.0); v_c = (v_c + 1.0)) {
				v_v = v_in5;
				v_w = v_cl;
				if (v_c > 0.0) {
					v_v = v_in6;
					v_w = v_cr;
				}
				v_ua = gen::floor(gen::clamp((gen::floor((gen::div((v_v * 32768.0), v_st) + 0.5)) * v_st), (-32768.0), 32767.0));
				v_ub = gen::floor(gen::clamp((gen::floor((gen::div((v_w * 32768.0), v_st) + 0.5)) * v_st), (-32768.0), 32767.0));
				v_ua = (v_ua + (65536.0 * ((v_ua < 0.0) ? 1.0 : 0.0)));
				v_ub = (v_ub + (65536.0 * ((v_ub < 0.0) ? 1.0 : 0.0)));
				v_cv = v_ua;
				v_xo = (v_ua + v_ub);
				v_an = 0.0;
				v_bv = 1.0;
				for (v_j = 0.0; (v_j < 4.0); v_j = (v_j + 1.0)) {
					v_ha = gen::floor((v_ua * 0.0625));
					v_hb = gen::floor((v_ub * 0.0625));
					v_an = (v_an + (m_an4.peek<gen::Interp::None, gen::Bound::Ignore>((v_ua - (16.0 * v_ha)), (v_ub - (16.0 * v_hb))) * v_bv));
					v_bv = (v_bv * 16.0);
					v_ua = v_ha;
					v_ub = v_hb;
				}
				v_xo = (v_xo - (2.0 * v_an));
				if (v_cv >= 32768.0) {
					v_cv = (v_cv - 65536.0);
				}
				if (v_an >= 32768.0) {
					v_an = (v_an - 65536.0);
				}
				if (v_xo >= 32768.0) {
					v_xo = (v_xo - 65536.0);
				}
				v_s = ((v_cv + ((v_an - v_cv) * gen::min(m_m1, 1.0))) + ((v_xo - v_an) * gen::max((m_m1 - 1.0), 0.0)));
				if (v_c > 0.0) {
					v_wr = (v_s / 32768.0);
				} else {
					v_wl = (v_s / 32768.0);
				}
			}
		}
		v_out5 = v_cl;
		v_out6 = v_cr;
		v_out1 = (v_wl * m_env);
		v_out2 = (v_wr * m_env);
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_mode = 0.0;
	double m_p1 = 0.25;
	double m_p2 = 0.5;
	double m_src = 0.0;
	double m_freq = 110.0;
	double m_rate = 0.3;
	double m_radius = 0.4;
	double m_space = 1.0;
	double m_init = 0.0;
	double m_cur = 0.0;
	double m_env = 1.0;
	double m_ph = 0.0;
	double m_lfo = 0.0;
	double m_sx = 0.0;
	double m_sy = 0.0;
	double m_srad = 0.0;
	double m_dist = 0.0;
	double m_ang = 0.0;
	double m_bk = 0.0;
	double m_lpl = 0.0;
	double m_lpr = 0.0;
	double m_n1 = 1.0;
	double m_g1 = 1.0;
	double m_b1 = 16.0;
	double m_m1 = 0.0;
	double m_iu = 0.0;
	double m_id = 0.0;
	double m_xl = 0.0;
	double m_xr = 0.0;
	double m_yl = 0.0;
	double m_yr = 0.0;
	gen::Data<16, 16> m_an4;
	gen::Data<32, 2> m_up;
	gen::Data<128, 2> m_dn;
	gen::Delay<20000> m_da;
	gen::Delay<20000> m_db;
};
