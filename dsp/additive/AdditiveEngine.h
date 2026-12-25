// Generato da tools/genexpr2cpp.js a partire da additive.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class AdditiveEngine
{
public:
	enum Param { p_morph, p_tilt, p_oe, p_stretch, p_partials, p_damp, p_width, p_drift, numParams };
	static constexpr int numIns = 6, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_morph: m_morph = gen::clamp(v, 0.0, 1.0); break;
			case p_tilt: m_tilt = gen::clamp(v, (-1.0), 1.0); break;
			case p_oe: m_oe = gen::clamp(v, (-1.0), 1.0); break;
			case p_stretch: m_stretch = gen::clamp(v, (-1.0), 1.0); break;
			case p_partials: m_partials = gen::clamp(v, 1.0, 32.0); break;
			case p_damp: m_damp = gen::clamp(v, 0.0, 1.0); break;
			case p_width: m_width = gen::clamp(v, 0.0, 1.0); break;
			case p_drift: m_drift = gen::clamp(v, 0.0, 50.0); break;
			default: break;
		}
	}
	void bind_w(const gen::Buffer& b) noexcept { m_w = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_lastn = 0.0;
		m_age = 0.0;
		m_slow = 0.0;
		m_seed = 0.0;
		m_ws = 0.0;
		m_lastg = 0.0;
		m_cnt = 0.0;
		m_norm = 1.0;
		m_normS = 1.0;
		m_quiet = 0.0;
		m_slept = 0.0;
		m_ph.clear();
		m_gn.clear();
		m_tg.clear();
		m_inc.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2], v_in4 = in[3], v_in5 = in[4], v_in6 = in[5];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_f = 0.0, v_g0 = 0.0, v_snap = 0.0, v_left = 0.0, v_j = 0.0, v_rest = 0.0, v_every = 0.0, v_m = 0.0, v_tl = 0.0, v_ex = 0.0;
		double v_lim = 0.0, v_fade = 0.0, v_s2 = 0.0, v_s1 = 0.0, v_dr = 0.0, v_k = 0.0, v_kk = 0.0, v_a = 0.0, v_b = 0.0, v_v = 0.0;
		double v_odd = 0.0, v_fk = 0.0, v_r1 = 0.0, v_tk = 0.0, v_g1 = 0.0, v_sum = 0.0, v_alt = 0.0, v_sg = 0.0, v_first = 0.0, v_gk = 0.0;
		double v_p = 0.0, v_z = 0.0, v_zz = 0.0, v_x = 0.0, v_odd1 = 0.0, v_even1 = 0.0, v_ga = 0.0, v_gb = 0.0;
		v_f = gen::max(v_in1, 1.0);
		v_g0 = v_in2;
		v_snap = 0.0;
		v_left = gen::max(m_cnt, 0.0);
		if ((v_g0 > 0.0) && (m_lastg <= 0.0)) {
			for (v_j = 0.0; (v_j < 32.0); v_j = (v_j + 1.0)) {
				m_ph.poke(0.0, v_j, 0.0);
			}
			m_age = 0.0;
			m_quiet = 0.0;
			if (m_damp > 0.0) {
				m_cnt = 0.0;
				v_snap = 1.0;
			}
		}
		if (v_in5 != m_lastn) {
			m_age = 0.0;
			m_quiet = 0.0;
		}
		m_lastn = v_in5;
		m_lastg = v_g0;
		if (m_seed == 0.0) {
			m_seed = (0.01 + gen::abs(rng.noise()));
		}
		if (v_in6 > 0.000001) {
			m_quiet = 0.0;
		}
		m_quiet = gen::min((m_quiet + 1.0), 100000.0);
		v_rest = ((m_quiet > 64.0) ? 1.0 : 0.0);
		if ((m_slept > 0.0) && (v_rest < 1.0)) {
			m_slow = (m_slow - gen::div(v_left, sr));
			m_cnt = 0.0;
		}
		m_slept = v_rest;
		v_every = (32.0 + (480.0 * v_rest));
		if (m_cnt <= 0.0) {
			v_m = gen::clamp((m_morph + v_in3), 0.0, 1.0);
			v_tl = gen::clamp((m_tilt + v_in4), (-1.0), 1.0);
			v_ex = (1.0 + (0.12 * m_stretch));
			v_lim = (0.45 * sr);
			v_fade = (0.05 * sr);
			v_s2 = 0.0;
			v_s1 = 0.0;
			v_dr = 0.0;
			if (m_damp > 0.0) {
				v_dr = (gen::div((gen::min((m_damp * 20.0), 1.0) * 6.9), (12.0 * gen::pow(0.03, m_damp))) * gen::pow((v_f / 261.6), 0.35));
			}
			m_slow = (m_slow + gen::div(v_every, sr));
			m_age = (m_age + gen::div(v_every, sr));
			for (v_k = 0.0; (v_k < 32.0); v_k = (v_k + 1.0)) {
				v_kk = (v_k + 1.0);
				v_a = m_w.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0);
				v_b = m_w.peek<gen::Interp::None, gen::Bound::Ignore>((v_k + 32.0), 0.0);
				v_v = (v_a + ((v_b - v_a) * v_m));
				v_v = (v_v * gen::pow(v_kk, (v_tl * 1.5)));
				if (v_kk > 1.0) {
					v_odd = (v_kk - (2.0 * gen::floor((v_kk / 2.0))));
					if (v_odd > 0.5) {
						v_v = (v_v * (1.0 - gen::max(0.0, m_oe)));
					} else {
						v_v = (v_v * (1.0 - gen::max(0.0, (0.0 - m_oe))));
					}
				}
				v_v = (v_v * gen::clamp((m_partials - v_k), 0.0, 1.0));
				v_fk = (v_f * gen::pow(v_kk, v_ex));
				if (m_drift > 0.0) {
					v_r1 = (v_kk * 0.618034);
					v_r1 = (v_r1 - gen::floor(v_r1));
					v_fk = (v_fk * (1.0 + ((0.00057762 * m_drift) * gen::sin((6.283185307179586 * ((m_slow * (0.06 + (0.3 * v_r1))) + (v_kk * (0.754878 + m_seed))))))));
				}
				v_v = (v_v * gen::clamp(gen::div((v_lim - v_fk), v_fade), 0.0, 1.0));
				v_tk = v_v;
				if ((v_dr > 0.0) && (v_k > 0.0)) {
					v_tk = (v_v * gen::exp((0.0 - ((v_dr * m_age) * gen::pow(v_k, 0.8)))));
				}
				m_tg.poke(v_tk, v_k, 0.0);
				if (v_snap > 0.0) {
					m_gn.poke(v_tk, v_k, 0.0);
				}
				v_g1 = m_gn.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0);
				m_gn.poke((v_g1 + ((v_tk - v_g1) * v_rest)), v_k, 0.0);
				m_inc.poke(gen::div(v_fk, sr), v_k, 0.0);
				v_s2 = (v_s2 + (v_v * v_v));
				v_s1 = (v_s1 + v_v);
			}
			m_norm = gen::div(1.0, gen::max(gen::max(gen::sqrt(v_s2), (v_s1 * 0.5)), 0.25));
			m_cnt = v_every;
			if (v_rest > 0.0) {
				m_normS = m_norm;
				m_ws = m_width;
			}
		}
		m_cnt = (m_cnt - 1.0);
		v_out1 = 0.0;
		v_out2 = 0.0;
		if (v_rest < 1.0) {
			m_normS = (m_normS + ((m_norm - m_normS) * 0.002));
			v_sum = 0.0;
			v_alt = 0.0;
			v_sg = 1.0;
			v_first = 0.0;
			for (v_k = 0.0; (v_k < 32.0); v_k = (v_k + 1.0)) {
				v_gk = m_gn.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0);
				v_gk = (v_gk + ((m_tg.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0) - v_gk) * 0.003));
				m_gn.poke(v_gk, v_k, 0.0);
				v_p = m_ph.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0);
				v_z = (gen::abs((0.5 - gen::abs((v_p - 0.25)))) - 0.25);
				v_zz = (v_z * v_z);
				v_x = ((v_gk * v_z) * (6.283185307179586 + (v_zz * ((-41.341702240399755) + (v_zz * (81.60524927607504 + (v_zz * ((-76.70585975306136) + (v_zz * (42.058693944897634 + (v_zz * (-15.094642576822984))))))))))));
				v_sum = (v_sum + v_x);
				v_alt = (v_alt + (v_x * v_sg));
				v_sg = (0.0 - v_sg);
				if (v_k < 1.0) {
					v_first = v_x;
				}
				v_p = (v_p + m_inc.peek<gen::Interp::None, gen::Bound::Ignore>(v_k, 0.0));
				v_p = (v_p - gen::floor(v_p));
				m_ph.poke(v_p, v_k, 0.0);
			}
			m_ws = (m_ws + ((m_width - m_ws) * 0.002));
			v_odd1 = (((v_sum + v_alt) * 0.5) - v_first);
			v_even1 = ((v_sum - v_alt) * 0.5);
			v_ga = (gen::sqrt((1.0 + m_ws)) - 1.0);
			v_gb = (gen::sqrt(gen::max((1.0 - m_ws), 0.0)) - 1.0);
			v_out1 = ((((v_sum + (v_odd1 * v_ga)) + (v_even1 * v_gb)) * m_normS) * 0.4);
			v_out2 = ((((v_sum + (v_odd1 * v_gb)) + (v_even1 * v_ga)) * m_normS) * 0.4);
		}
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_morph = 0.0;
	double m_tilt = 0.0;
	double m_oe = 0.0;
	double m_stretch = 0.0;
	double m_partials = 32.0;
	double m_damp = 0.0;
	double m_width = 0.0;
	double m_drift = 0.0;
	double m_lastn = 0.0;
	double m_age = 0.0;
	double m_slow = 0.0;
	double m_seed = 0.0;
	double m_ws = 0.0;
	double m_lastg = 0.0;
	double m_cnt = 0.0;
	double m_norm = 1.0;
	double m_normS = 1.0;
	double m_quiet = 0.0;
	double m_slept = 0.0;
	gen::Data<32, 1> m_ph;
	gen::Data<32, 1> m_gn;
	gen::Data<32, 1> m_tg;
	gen::Data<32, 1> m_inc;
	gen::Buffer m_w;
};
