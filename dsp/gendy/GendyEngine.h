// Generato da tools/genexpr2cpp.js a partire da gendy.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class GendyEngine
{
public:
	enum Param { p_points, p_dist, p_ddist, p_wall, p_low, p_sawsync, p_astep, p_dstep, p_spread, p_order, numParams };
	static constexpr int numIns = 4, numOuts = 5;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_points: m_points = gen::clamp(v, 2.0, 32.0); break;
			case p_dist: m_dist = gen::clamp(v, 0.0, 6.0); break;
			case p_ddist: m_ddist = gen::clamp(v, 0.0, 7.0); break;
			case p_wall: m_wall = gen::clamp(v, 0.1, 1.0); break;
			case p_low: m_low = gen::clamp(v, 0.0, 1.0); break;
			case p_sawsync: m_sawsync = gen::clamp(v, 0.0, 1.0); break;
			case p_astep: m_astep = gen::clamp(v, 0.0, 1.0); break;
			case p_dstep: m_dstep = gen::clamp(v, 0.0, 1.0); break;
			case p_spread: m_spread = gen::clamp(v, 0.0, 48.0); break;
			case p_order: m_order = gen::clamp(v, 0.0, 1.0); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		for (auto& x : dc) x = {};
		m_si = 0.0;
		m_ph = 0.0;
		m_inc = 0.01;
		m_subsq = 1.0;
		m_lastt = 0.0;
		m_started = 0.0;
		m_sph = 0.0;
		m_sdt = 0.01;
		m_slast = 0.0;
		m_amp.clear();
		m_dur.clear();
		m_av.clear();
		m_dv.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2], v_in4 = in[3];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0;
		double v_n = 0.0, v_t = 0.0, v_as = 0.0, v_ds = 0.0, v_wl = 0.0, v_ld = 0.0, v_wrapped = 0.0, v_late = 0.0, v_r0 = 0.0, v_j = 0.0;
		double v_hv = 0.0, v_i = 0.0, v_p = 0.0, v_k = 0.0, v_ra = 0.0, v_rd = 0.0, v_va = 0.0, v_vd = 0.0, v_f = 0.0, v_du = 0.0;
		double v_oct = 0.0, v_len = 0.0, v_k2 = 0.0, v_a0 = 0.0, v_a1 = 0.0, v_lin = 0.0, v_cur = 0.0, v_held = 0.0, v_sp = 0.0, v_st = 0.0;
		double v_b0 = 0.0, v_b1 = 0.0, v_sf = 0.0, v_w1 = 0.0, v_w2 = 0.0, v_w3 = 0.0, v_sawout = 0.0;
		v_n = gen::floor(gen::clamp(m_points, 2.0, 32.0));
		v_t = v_in2;
		v_as = gen::clamp((m_astep + v_in3), 0.0, 1.0);
		v_ds = gen::clamp((m_dstep + v_in4), 0.0, 1.0);
		v_wl = gen::clamp(m_wall, 0.1, 1.0);
		v_ld = m_dist;
		if (m_ddist > 0.5) {
			v_ld = (m_ddist - 1.0);
		}
		v_wrapped = 0.0;
		v_late = 0.0;
		if ((v_t > (m_lastt + 0.5)) || (m_started == 0.0)) {
			v_r0 = rng.noise();
			for (v_j = 0.0; (v_j < 33.0); v_j = (v_j + 1.0)) {
				v_hv = gen::wrap((gen::sin((((v_j + 1.0) * 12.9898) + (v_r0 * 78.233))) * 43758.5453), 0.0, 1.0);
				m_amp.poke((((v_hv * 2.0) - 1.0) * 0.8), v_j, 0.0);
				m_dur.poke(0.0, v_j, 0.0);
				m_av.poke(0.0, v_j, 0.0);
				m_dv.poke(0.0, v_j, 0.0);
			}
			m_si = 0.0;
			m_ph = 1.0;
			m_started = 1.0;
		}
		m_lastt = v_t;
		v_i = m_si;
		v_p = m_ph;
		if (v_p >= 1.0) {
			v_p = (v_p - gen::floor(v_p));
			v_late = gen::clamp(gen::div(v_p, m_inc), 0.0, 0.999);
			v_i = (v_i + 1.0);
			if (v_i >= v_n) {
				v_i = 0.0;
				m_subsq = (0.0 - m_subsq);
				v_wrapped = 1.0;
			}
			v_k = (v_i + 1.0);
			if (v_k >= v_n) {
				v_k = 0.0;
			}
			v_ra = (f_draw(m_dist) * v_as);
			v_rd = (f_draw(v_ld) * v_ds);
			if (m_order > 0.5) {
				v_va = f_mirror((m_av.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0) + (v_ra * 0.5)), (0.0 - v_as), v_as);
				v_vd = f_mirror((m_dv.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + (v_rd * 0.5)), (0.0 - v_ds), v_ds);
				m_av.poke(v_va, v_k, 0.0);
				m_dv.poke(v_vd, v_i, 0.0);
				m_amp.poke(gen::fold((m_amp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0) + gen::div(v_va, v_wl)), (-1.0), 1.0), v_k, 0.0);
				m_dur.poke(gen::fold((m_dur.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + gen::div(v_vd, v_wl)), (-1.0), 1.0), v_i, 0.0);
			} else {
				m_amp.poke(gen::fold((m_amp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0) + gen::div(v_ra, v_wl)), (-1.0), 1.0), v_k, 0.0);
				m_dur.poke(gen::fold((m_dur.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) + gen::div(v_rd, v_wl)), (-1.0), 1.0), v_i, 0.0);
			}
			v_f = gen::clamp(v_in1, 1.0, (sr * 0.25));
			v_du = (m_dur.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0) * v_wl);
			v_oct = ((v_du * m_spread) / 12.0);
			if ((m_low > 0.5) && (v_du > 0.0)) {
				v_oct = (v_du * gen::max(gen::log2((v_f / 3.0)), 0.0));
			}
			v_len = (gen::div(gen::div(sr, v_f), v_n) * gen::pow(2.0, v_oct));
			m_inc = gen::div(1.0, gen::max(v_len, 1.0));
		}
		m_si = v_i;
		v_k2 = (v_i + 1.0);
		if (v_k2 >= v_n) {
			v_k2 = 0.0;
		}
		v_a0 = m_amp.peek<gen::Interp::None, gen::Bound::Ignore>(v_i, 0.0);
		v_a1 = m_amp.peek<gen::Interp::None, gen::Bound::Ignore>(v_k2, 0.0);
		v_lin = (v_a0 + ((v_a1 - v_a0) * v_p));
		v_cur = (v_a0 + ((v_a1 - v_a0) * (0.5 - (0.5 * gen::cos((3.141592653589793 * v_p))))));
		v_held = v_a0;
		m_ph = (v_p + m_inc);
		v_sp = m_sph;
		v_st = m_sdt;
		v_b0 = 0.0;
		v_b1 = 0.0;
		v_sf = gen::div(gen::clamp(v_in1, 1.0, (sr * 0.25)), sr);
		if (m_sawsync > 0.5) {
			if (v_wrapped > 0.5) {
				v_sp = (v_sp + (v_st * (1.0 - v_late)));
				if (v_sp >= 1.0) {
					v_sp = (v_sp - 1.0);
					v_w1 = gen::clamp((v_late + gen::div(v_sp, v_st)), 0.0, 1.0);
					v_b1 = (v_b1 - (v_w1 * v_w1));
					v_b0 = (v_b0 + ((1.0 - v_w1) * (1.0 - v_w1)));
				}
				v_b1 = (v_b1 - ((v_sp * v_late) * v_late));
				v_b0 = (v_b0 + ((v_sp * (1.0 - v_late)) * (1.0 - v_late)));
				v_st = gen::min((v_sf * gen::pow(2.0, (1.0 + v_a0))), 0.4);
				v_sp = (v_late * v_st);
			} else {
				v_sp = (v_sp + v_st);
				if (v_sp >= 1.0) {
					v_sp = (v_sp - 1.0);
					v_w2 = gen::clamp(gen::div(v_sp, v_st), 0.0, 1.0);
					v_b1 = (v_b1 - (v_w2 * v_w2));
					v_b0 = (v_b0 + ((1.0 - v_w2) * (1.0 - v_w2)));
				}
			}
		} else {
			v_st = v_sf;
			v_sp = (v_sp + v_st);
			if (v_sp >= 1.0) {
				v_sp = (v_sp - 1.0);
				v_w3 = gen::clamp(gen::div(v_sp, v_st), 0.0, 1.0);
				v_b1 = (v_b1 - (v_w3 * v_w3));
				v_b0 = (v_b0 + ((1.0 - v_w3) * (1.0 - v_w3)));
			}
		}
		v_sawout = (m_slast + v_b1);
		m_slast = (((v_sp * 2.0) - 1.0) + v_b0);
		m_sph = v_sp;
		m_sdt = v_st;
		v_out1 = (dc[0].tick(v_lin) * 0.6);
		v_out2 = (dc[1].tick(v_cur) * 0.6);
		v_out3 = (dc[2].tick(v_held) * 0.6);
		v_out4 = (m_subsq * 0.4);
		v_out5 = (dc[3].tick(v_sawout) * 0.4);
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_mirror(double v_x, double v_lo, double v_hi) noexcept
	{
		double v_y = 0.0;
		v_y = v_x;
		if (v_y > v_hi) {
			v_y = ((v_hi + v_hi) - v_y);
		}
		if (v_y < v_lo) {
			v_y = ((v_lo + v_lo) - v_y);
		}
		return gen::clamp(v_y, v_lo, v_hi);
	}
	double f_draw(double v_d) noexcept
	{
		double v_u = 0.0, v_r = 0.0;
		v_u = gen::clamp(((rng.noise() * 0.5) + 0.5), 0.0001, 0.9999);
		v_r = 0.0;
		if (v_d < 0.5) {
			v_r = ((v_u * 2.0) - 1.0);
		} else if (v_d < 1.5) {
			v_r = (0.1 * gen::tan((3.141592653589793 * (v_u - 0.5))));
		} else if (v_d < 2.5) {
			v_r = (0.25 * gen::log(gen::div(v_u, (1.0 - v_u))));
		} else if (v_d < 3.5) {
			v_r = (0.4 * gen::log(gen::tan(((3.141592653589793 * v_u) * 0.5))));
		} else if (v_d < 4.5) {
			v_r = gen::sin((3.141592653589793 * (v_u - 0.5)));
		} else if (v_d < 5.5) {
			if (v_u < 0.5) {
				v_r = (0.3 * gen::log((v_u * 2.0)));
			} else {
				v_r = ((-0.3) * gen::log((2.0 - (v_u * 2.0))));
			}
		} else {
			v_r = (((((((v_u > 0.1353) ? 1.0 : 0.0) + ((v_u > 0.4060) ? 1.0 : 0.0)) + ((v_u > 0.6767) ? 1.0 : 0.0)) + ((v_u > 0.8571) ? 1.0 : 0.0)) + ((v_u > 0.9473) ? 1.0 : 0.0)) + ((v_u > 0.9834) ? 1.0 : 0.0));
			v_r = ((v_r - 2.0) * 0.25);
		}
		return gen::clamp(v_r, (-1.0), 1.0);
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_points = 12.0;
	double m_dist = 1.0;
	double m_ddist = 0.0;
	double m_wall = 1.0;
	double m_low = 0.0;
	double m_sawsync = 1.0;
	double m_astep = 0.15;
	double m_dstep = 0.1;
	double m_spread = 2.0;
	double m_order = 1.0;
	double m_si = 0.0;
	double m_ph = 0.0;
	double m_inc = 0.01;
	double m_subsq = 1.0;
	double m_lastt = 0.0;
	double m_started = 0.0;
	double m_sph = 0.0;
	double m_sdt = 0.01;
	double m_slast = 0.0;
	gen::Data<33, 1> m_amp;
	gen::Data<33, 1> m_dur;
	gen::Data<33, 1> m_av;
	gen::Data<33, 1> m_dv;
	std::array<gen::DcBlock, 4> dc;
};
