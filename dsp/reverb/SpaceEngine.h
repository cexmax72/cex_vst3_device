// Generato da tools/genexpr2cpp.js a partire da space.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class SpaceEngine
{
public:
	enum Param { p_model, p_size, p_pitch, p_tone, p_modamt, p_modrate, p_time, p_diff, p_damp, p_lowcut, p_freeze, numParams };
	static constexpr int numIns = 4, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_model: m_model = gen::clamp(v, 0.0, 1.0); break;
			case p_size: m_size = gen::clamp(v, 0.0, 1.0); break;
			case p_pitch: m_pitch = gen::clamp(v, (-12.0), 12.0); break;
			case p_tone: m_tone = gen::clamp(v, (-1.0), 1.0); break;
			case p_modamt: m_modamt = gen::clamp(v, 0.0, 1.0); break;
			case p_modrate: m_modrate = gen::clamp(v, 0.01, 10.0); break;
			case p_time: m_time = gen::clamp(v, 0.0, 1.25); break;
			case p_diff: m_diff = gen::clamp(v, 0.0, 1.0); break;
			case p_damp: m_damp = gen::clamp(v, 0.0, 1.0); break;
			case p_lowcut: m_lowcut = gen::clamp(v, 0.0, 1.0); break;
			case p_freeze: m_freeze = gen::clamp(v, 0.0, 1.0); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_wp = 0.0;
		m_fade = 0.0;
		m_clean = 131072.0;
		m_cnt = 0.0;
		m_sz = 0.7;
		m_fz = 0.0;
		m_am = 0.0;
		m_kp = 0.6;
		m_dc = 0.5;
		m_lc = 0.5;
		m_hc = 0.01;
		m_pa = 0.0;
		m_ps = 0.0;
		m_lp1 = 0.0;
		m_lp2 = 0.0;
		m_hp1 = 0.0;
		m_hp2 = 0.0;
		m_tkp = 0.6;
		m_tdc = 0.5;
		m_tlc = 0.5;
		m_thc = 0.01;
		m_rat = 1.0;
		m_mem.clear();
		m_lfo.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1], v_in3 = in[2], v_in4 = in[3];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_rs = 0.0, v_sl = 0.0, v_sr = 0.0, v_run = 0.0, v_dp = 0.0, v_lw = 0.0, v_k1 = 0.0, v_k2 = 0.0, v_nf = 0.0, v_pt = 0.0;
		double v_j = 0.0, v_v0 = 0.0, v_v1 = 0.0, v_p = 0.0, v_dir = 0.0, v_rn = 0.0, v_wn = 0.0, v_ph = 0.0, v_tr = 0.0, v_h1 = 0.0;
		double v_h2 = 0.0, v_x = 0.0, v_d = 0.0, v_w = 0.0, v_apo = 0.0, v_u = 0.0, v_g = 0.0, v_i = 0.0, v_og = 0.0;
		v_rs = (sr / 32000.0);
		v_sl = 0.0;
		v_sr = 0.0;
		v_run = 0.0;
		if ((m_model > 0.0) && (m_clean >= 131072.0)) {
			v_run = 1.0;
		}
		if (m_fade > 0.0) {
			v_run = 1.0;
		}
		if (v_run > 0.0) {
			m_fade = gen::clamp((m_fade + gen::div(((m_model * 2.0) - 1.0), (0.02 * sr))), 0.0, 1.0);
		}
		if (v_run > 0.0) {
			if (m_cnt <= 0.0) {
				m_cnt = 32.0;
				m_tkp = (0.3 + (0.5 * m_diff));
				m_tdc = (m_time + ((0.15 * gen::abs(m_pitch)) / 24.0));
				v_dp = (1.0 - ((1.0 - m_damp) * (1.0 + gen::min(m_tone, 0.0))));
				v_lw = (1.0 - ((1.0 - m_lowcut) * (1.0 - gen::max(m_tone, 0.0))));
				m_tlc = (1.0 - gen::pow((0.07 + (0.9 * v_dp)), gen::div(1.0, v_rs)));
				m_thc = (1.0 - gen::pow((0.995 - ((0.2 * v_lw) * v_lw)), gen::div(1.0, v_rs)));
				m_rat = gen::pow(2.0, (m_pitch / 12.0));
			}
			m_cnt = (m_cnt - 1.0);
			v_k1 = gen::div(1.0, (0.05 * sr));
			v_k2 = gen::div(1.0, (0.01 * sr));
			m_sz = (m_sz + (((0.05 + (0.94 * m_size)) - m_sz) * v_k1));
			m_fz = gen::clamp((m_fz + ((((m_freeze * 2.0) - 1.0) * v_k2) * 0.5)), 0.0, 1.0);
			v_nf = (1.0 - m_fz);
			m_am = (m_am + ((((((m_modamt * m_modamt) * 300.0) * v_rs) * v_nf) - m_am) * v_k2));
			m_kp = (m_kp + ((m_tkp - m_kp) * v_k2));
			m_dc = (m_dc + (((m_tdc + ((1.0 - m_tdc) * m_fz)) - m_dc) * v_k2));
			m_lc = (m_lc + ((m_tlc - m_lc) * v_k2));
			m_hc = (m_hc + ((m_thc - m_hc) * v_k2));
			v_pt = gen::clamp(((gen::abs(m_pitch) - 0.3) / 0.4), 0.0, 1.0);
			m_pa = (m_pa + (((v_pt * v_nf) - m_pa) * v_k2));
			if (m_fz >= 1.0) {
				m_am = 0.0;
				m_pa = 0.0;
				m_dc = 1.0;
			}
			for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
				v_v0 = m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0);
				v_v1 = m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>((v_j + 8.0), 0.0);
				v_p = (m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>((v_j + 16.0), 0.0) + gen::div(gen::div((2.0 * m_modrate), sr), gen::max(gen::abs((v_v1 - v_v0)), 0.1)));
				if (v_p >= 1.0) {
					v_p = 0.0;
					v_v0 = v_v1;
					v_dir = (1.0 - m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>((v_j + 24.0), 0.0));
					v_rn = (0.3 + (0.7 * gen::abs(rng.noise())));
					if (v_dir > 0.5) {
						v_v1 = (v_v0 + ((1.0 - v_v0) * v_rn));
					} else {
						v_v1 = (v_v0 - ((1.0 + v_v0) * v_rn));
					}
					m_lfo.poke(v_v0, v_j, 0.0);
					m_lfo.poke(v_v1, (v_j + 8.0), 0.0);
					m_lfo.poke(v_dir, (v_j + 24.0), 0.0);
				}
				m_lfo.poke(v_p, (v_j + 16.0), 0.0);
				m_lfo.poke((v_v0 + ((v_v1 - v_v0) * (0.5 - (0.5 * gen::cos((3.141592653589793 * v_p)))))), (v_j + 32.0), 0.0);
			}
			m_wp = (m_wp - 1.0);
			if (m_wp < 0.0) {
				m_wp = 131071.0;
			}
			v_wn = ((128.0 + (3282.0 * m_sz)) * v_rs);
			m_ps = (m_ps + gen::div((1.0 - m_rat), v_wn));
			m_ps = (m_ps - gen::floor(m_ps));
			v_ph = (m_ps + 0.5);
			v_ph = (v_ph - gen::floor(v_ph));
			v_tr = gen::sin((3.141592653589793 * m_ps));
			v_tr = (v_tr * v_tr);
			v_h1 = gen::max((m_ps * v_wn), 2.0);
			v_h2 = gen::max((v_ph * v_wn), 2.0);
			v_x = (((v_in1 + v_in2) * 0.5) * v_nf);
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((0.0 * v_rs))) + f_ofs((113.0 * v_rs), m_sz, (m_am * m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(32.0, 0.0)), m_fz)), 0.0);
			v_w = (v_x + (m_kp * v_d));
			m_mem.poke(v_w, gen::wrap(((m_wp + gen::floor((0.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_x = (v_d - (m_kp * v_w));
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((122.0 * v_rs))) + f_ofs((162.0 * v_rs), m_sz, (m_am * m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(33.0, 0.0)), m_fz)), 0.0);
			v_w = (v_x + (m_kp * v_d));
			m_mem.poke(v_w, gen::wrap(((m_wp + gen::floor((122.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_x = (v_d - (m_kp * v_w));
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((293.0 * v_rs))) + f_ofs((241.0 * v_rs), m_sz, (m_am * m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(34.0, 0.0)), m_fz)), 0.0);
			v_w = (v_x + (m_kp * v_d));
			m_mem.poke(v_w, gen::wrap(((m_wp + gen::floor((293.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_x = (v_d - (m_kp * v_w));
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((543.0 * v_rs))) + f_ofs((399.0 * v_rs), m_sz, (m_am * m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(35.0, 0.0)), m_fz)), 0.0);
			v_w = (v_x + (m_kp * v_d));
			m_mem.poke(v_w, gen::wrap(((m_wp + gen::floor((543.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_x = (v_d - (m_kp * v_w));
			v_apo = v_x;
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((10274.0 * v_rs))) + f_ofs((4782.0 * v_rs), m_sz, (m_am * m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(36.0, 0.0)), m_fz)), 0.0);
			v_u = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((10274.0 * v_rs))) + v_h1), 0.0);
			v_g = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((10274.0 * v_rs))) + v_h2), 0.0);
			v_x = (v_apo + (m_dc * ((v_d * (1.0 - (0.15 * m_pa))) + ((((v_u * v_tr) + (v_g * (1.0 - v_tr))) * 0.55) * m_pa))));
			m_lp1 = (m_lp1 + (m_lc * (v_x - m_lp1)));
			v_x = ((v_x * m_fz) + (m_lp1 * v_nf));
			m_hp1 = (m_hp1 + (m_hc * (v_x - m_hp1)));
			v_x = (v_x - (m_hp1 * v_nf));
			v_x = ((v_x * m_fz) + (f_softlim(v_x) * v_nf));
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((951.0 * v_rs))) + f_ofs((1253.0 * v_rs), m_sz, (m_am * m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(37.0, 0.0)), m_fz)), 0.0);
			v_w = (v_x - (m_kp * v_d));
			m_mem.poke(v_w, gen::wrap(((m_wp + gen::floor((951.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_x = (v_d + (m_kp * v_w));
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((2213.0 * v_rs))) + f_ofs((1738.0 * v_rs), m_sz, 0.0, m_fz)), 0.0);
			v_w = (v_x + (m_kp * v_d));
			m_mem.poke(v_w, gen::wrap(((m_wp + gen::floor((2213.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_x = (v_d - (m_kp * v_w));
			m_mem.poke(gen::clamp(v_x, (-4.0), 4.0), gen::wrap(((m_wp + gen::floor((3960.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_sl = v_x;
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((3960.0 * v_rs))) + f_ofs((3411.0 * v_rs), m_sz, (m_am * m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(38.0, 0.0)), m_fz)), 0.0);
			v_u = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((3960.0 * v_rs))) + v_h1), 0.0);
			v_g = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((3960.0 * v_rs))) + v_h2), 0.0);
			v_x = (v_apo + (m_dc * ((v_d * (1.0 - (0.15 * m_pa))) + ((((v_u * v_tr) + (v_g * (1.0 - v_tr))) * 0.55) * m_pa))));
			m_lp2 = (m_lp2 + (m_lc * (v_x - m_lp2)));
			v_x = ((v_x * m_fz) + (m_lp2 * v_nf));
			m_hp2 = (m_hp2 + (m_hc * (v_x - m_hp2)));
			v_x = (v_x - (m_hp2 * v_nf));
			v_x = ((v_x * m_fz) + (f_softlim(v_x) * v_nf));
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((7380.0 * v_rs))) + f_ofs((1513.0 * v_rs), m_sz, (m_am * m_lfo.peek<gen::Interp::None, gen::Bound::Ignore>(39.0, 0.0)), m_fz)), 0.0);
			v_w = (v_x + (m_kp * v_d));
			m_mem.poke(v_w, gen::wrap(((m_wp + gen::floor((7380.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_x = (v_d - (m_kp * v_w));
			v_d = m_mem.peek<gen::Interp::Spline, gen::Bound::Wrap>(((m_wp + gen::floor((8902.0 * v_rs))) + f_ofs((1363.0 * v_rs), m_sz, 0.0, m_fz)), 0.0);
			v_w = (v_x - (m_kp * v_d));
			m_mem.poke(v_w, gen::wrap(((m_wp + gen::floor((8902.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_x = (v_d + (m_kp * v_w));
			m_mem.poke(gen::clamp(v_x, (-4.0), 4.0), gen::wrap(((m_wp + gen::floor((10274.0 * v_rs))) + 0.0), 0.0, 131072.0), 0.0);
			v_sr = v_x;
			m_clean = 0.0;
		} else if (m_clean < 131072.0) {
			for (v_i = 0.0; (v_i < 32.0); v_i = (v_i + 1.0)) {
				m_mem.poke(0.0, (m_clean + v_i), 0.0);
			}
			m_clean = (m_clean + 32.0);
			m_lp1 = 0.0;
			m_lp2 = 0.0;
			m_hp1 = 0.0;
			m_hp2 = 0.0;
		}
		v_og = 1.1;
		v_out1 = (v_in3 + ((f_softlim((v_sl * v_og)) - v_in3) * m_fade));
		v_out2 = (v_in4 + ((f_softlim((v_sr * v_og)) - v_in4) * m_fade));
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double f_softlim(double v_v) noexcept
	{
		double v_c = 0.0;
		v_c = gen::clamp(v_v, (-3.0), 3.0);
		return gen::div((v_c * (27.0 + (v_c * v_c))), (27.0 + ((9.0 * v_c) * v_c)));
	}
	double f_ofs(double v_len, double v_s, double v_m, double v_f) noexcept
	{
		double v_o = 0.0, v_lim = 0.0;
		v_o = ((v_len - 1.0) * v_s);
		v_lim = (0.45 * v_o);
		v_o = gen::clamp((v_o + gen::clamp(v_m, (0.0 - v_lim), v_lim)), 2.0, (v_len - 1.0));
		if (v_f > 0.999) {
			v_o = gen::floor((v_o + 0.5));
		}
		return v_o;
	}
	double sr = 48000.0;
	gen::Noise rng;
	double m_model = 0.0;
	double m_size = 0.7;
	double m_pitch = 0.0;
	double m_tone = 0.0;
	double m_modamt = 0.25;
	double m_modrate = 0.5;
	double m_time = 0.55;
	double m_diff = 0.62;
	double m_damp = 0.4;
	double m_lowcut = 0.15;
	double m_freeze = 0.0;
	double m_wp = 0.0;
	double m_fade = 0.0;
	double m_clean = 131072.0;
	double m_cnt = 0.0;
	double m_sz = 0.7;
	double m_fz = 0.0;
	double m_am = 0.0;
	double m_kp = 0.6;
	double m_dc = 0.5;
	double m_lc = 0.5;
	double m_hc = 0.01;
	double m_pa = 0.0;
	double m_ps = 0.0;
	double m_lp1 = 0.0;
	double m_lp2 = 0.0;
	double m_hp1 = 0.0;
	double m_hp2 = 0.0;
	double m_tkp = 0.6;
	double m_tdc = 0.5;
	double m_tlc = 0.5;
	double m_thc = 0.01;
	double m_rat = 1.0;
	gen::Data<131072, 1> m_mem;
	gen::Data<40, 1> m_lfo;
};
