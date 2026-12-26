// Generato da tools/genexpr2cpp.js a partire da dsp/orbitdrum/sequencer.genexpr, solo per il confronto in orbitdrum_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class RingsRef
{
public:
	enum Param { p_bt, p_play, p_bar, p_pat, p_fill, p_lon, p_ls, p_ll, p_msw, p_mch, p_mrot, numParams };
	static constexpr int numIns = 1, numOuts = 10;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_bt: m_bt = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			case p_bar: m_bar = gen::clamp(v, -1e30, 1e30); break;
			case p_pat: m_pat = gen::clamp(v, -1e30, 1e30); break;
			case p_fill: m_fill = gen::clamp(v, -1e30, 1e30); break;
			case p_lon: m_lon = gen::clamp(v, -1e30, 1e30); break;
			case p_ls: m_ls = gen::clamp(v, -1e30, 1e30); break;
			case p_ll: m_ll = gen::clamp(v, -1e30, 1e30); break;
			case p_msw: m_msw = gen::clamp(v, -1e30, 1e30); break;
			case p_mch: m_mch = gen::clamp(v, -1e30, 1e30); break;
			case p_mrot: m_mrot = gen::clamp(v, -1e30, 1e30); break;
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
		m_ct = 0.0;
		m_phz = 0.0;
		m_bps = 2.0;
		m_cpat = 0.0;
		m_lastbar = (-1.0);
		m_lastp.clear();
		m_rleft.clear();
		m_rnext.clear();
		m_rdiv.clear();
		m_rvel.clear();
		m_fcyc.clear();
		m_lcond.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0, v_out7 = 0.0, v_out8 = 0.0, v_out9 = 0.0, v_out10 = 0.0;
		double v_ph = 0.0, v_dph = 0.0, v_beats = 0.0, v_barn = 0.0, v_t = 0.0, v_pb = 0.0, v_L = 0.0, v_spb = 0.0, v_rot = 0.0, v_aro = 0.0;
		double v_sw = 0.0, v_mute = 0.0, v_tr = 0.0, v_p = 0.0, v_pl = 0.0, v_dp = 0.0, v_first = 0.0, v_lb = 0.0, v_le = 0.0, v_rl = 0.0;
		double v_rn = 0.0, v_c = 0.0, v_kt = 0.0, v_k = 0.0, v_off = 0.0, v_q = 0.0, v_i = 0.0, v_b = 0.0, v_odd = 0.0, v_o = 0.0;
		double v_te = 0.0, v_late = 0.0, v_cd = 0.0, v_cyc = 0.0, v_good = 0.0, v_nb = 0.0, v_na = 0.0, v_prb = 0.0, v_n = 0.0;
		v_ph = v_in1;
		v_dph = (v_ph - m_phz);
		m_phz = v_ph;
		if ((v_dph > 0.0) && (v_dph < 0.01)) {
			m_bps = (v_dph * sr);
		}
		v_beats = (gen::floor(((m_bt - v_ph) + 0.5)) + v_ph);
		if (((m_lon > 0.5) && (v_beats >= ((m_ls + m_ll) - 0.0000001))) && (m_bt < (m_ls + m_ll))) {
			v_beats = (v_beats - m_ll);
		}
		v_barn = gen::floor((gen::div(v_beats, m_bar) + 0.0000001));
		if ((m_play < 0.5) || (v_barn != m_lastbar)) {
			m_cpat = m_pat;
			m_lastbar = v_barn;
		}
		v_t = m_ct;
		m_ct = (m_ct + 1.0);
		if (m_ct > 7.0) {
			m_ct = 0.0;
		}
		v_pb = (((m_cpat * 8.0) + v_t) * 8.0);
		v_L = gen::max(1.0, m_par.peek<gen::Interp::None, gen::Bound::Ignore>(v_pb, 0.0));
		v_spb = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 1.0), 0.0);
		v_rot = (m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 2.0), 0.0) + m_mrot);
		v_aro = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 3.0), 0.0);
		v_sw = gen::min(0.75, (m_par.peek<gen::Interp::None, gen::Bound::Ignore>((v_pb + 4.0), 0.0) + m_msw));
		v_mute = m_par.peek<gen::Interp::None, gen::Bound::Ignore>((1024.0 + v_t), 0.0);
		v_tr = 0.0;
		v_p = (v_beats * v_spb);
		if (m_play < 0.5) {
			m_lastp.poke((-1000000000.0), v_t, 0.0);
			m_rleft.poke(0.0, v_t, 0.0);
			m_st.poke((-1.0), v_t, 0.0);
			m_st.poke(v_rot, (48.0 + v_t), 0.0);
		} else {
			v_pl = m_lastp.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
			v_dp = (v_p - v_pl);
			v_first = 0.0;
			v_lb = (m_ls * v_spb);
			v_le = ((m_ls + m_ll) * v_spb);
			if (v_pl < (-100000000.0)) {
				v_pl = (v_p - ((0.03 * v_spb) * m_bps));
				v_first = 1.0;
				m_fcyc.poke(gen::floor(gen::div(v_p, v_L)), v_t, 0.0);
				m_lcond.poke(1.0, v_t, 0.0);
			} else if ((v_dp < 0.0) || (v_dp > 0.5)) {
				v_pl = (v_p - ((0.003 * v_spb) * m_bps));
				if (((m_lon > 0.5) && (v_dp < 0.0)) && (gen::abs(((v_dp + v_le) - v_lb)) < 0.1)) {
					v_pl = gen::max(v_pl, (v_lb - 0.000001));
					m_rnext.poke(((m_rnext.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0) - v_le) + v_lb), v_t, 0.0);
				} else {
					m_rleft.poke(0.0, v_t, 0.0);
				}
			}
			m_lastp.poke(v_p, v_t, 0.0);
			v_rl = m_rleft.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
			if (v_rl > 0.5) {
				v_rn = m_rnext.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
				if (v_p >= v_rn) {
					v_tr = m_rvel.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
					m_rvel.poke((v_tr * 0.88), v_t, 0.0);
					m_rleft.poke((v_rl - 1.0), v_t, 0.0);
					m_rnext.poke((v_rn + m_rdiv.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0)), v_t, 0.0);
				}
			}
			for (v_c = 0.0; (v_c < 2.0); v_c = (v_c + 1.0)) {
				v_kt = (gen::floor(v_p) + v_c);
				v_k = v_kt;
				if ((((v_c > 0.5) && (m_lon > 0.5)) && (v_p < v_le)) && (gen::abs((v_kt - v_le)) < 0.001)) {
					v_k = gen::floor((v_lb + 0.5));
				}
				v_off = (v_rot + (v_aro * gen::floor(gen::div(v_k, v_L))));
				v_q = (v_k - v_off);
				v_i = (v_q - (v_L * gen::floor(gen::div(v_q, v_L))));
				v_b = (((((((m_cpat * 2.0) + m_fill) * 8.0) + v_t) * 64.0) + v_i) * 8.0);
				v_odd = (v_k - (2.0 * gen::floor((v_k / 2.0))));
				v_o = gen::clamp((m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 3.0), 0.0) + (v_odd * v_sw)), (-0.5), 0.95);
				v_te = (v_kt + v_o);
				if (v_c < 0.5) {
					m_st.poke(v_i, v_t, 0.0);
					m_st.poke(v_off, (48.0 + v_t), 0.0);
					m_st.poke((v_p - v_k), (56.0 + v_t), 0.0);
				}
				v_late = (((v_first * ((v_c < 0.5) ? 1.0 : 0.0)) * ((v_o < 0.0) ? 1.0 : 0.0)) * (((v_p - v_kt) < gen::clamp(((0.06 * v_spb) * m_bps), 0.25, 0.5)) ? 1.0 : 0.0));
				if (((((v_te > v_pl) || (v_late > 0.5)) && (v_te <= v_p)) && (m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0) > 0.5)) && (v_mute < 0.5)) {
					v_cd = (m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0) - 1.0);
					v_cyc = gen::floor(gen::div(v_k, v_L));
					v_good = 1.0;
					if (v_cd > 0.5) {
						if (v_cd < 1.5) {
							v_good = ((v_cyc == m_fcyc.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0)) ? 1.0 : 0.0);
						} else if (v_cd < 2.5) {
							v_good = ((v_cyc != m_fcyc.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0)) ? 1.0 : 0.0);
						} else if (v_cd < 3.5) {
							v_good = m_lcond.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0);
						} else if (v_cd < 4.5) {
							v_good = (1.0 - m_lcond.peek<gen::Interp::None, gen::Bound::Ignore>(v_t, 0.0));
						} else {
							v_nb = ((v_cd < 6.5) ? 2.0 : ((v_cd < 9.5) ? 3.0 : ((v_cd < 13.5) ? 4.0 : 8.0)));
							v_na = (v_cd - ((v_cd < 6.5) ? 5.0 : ((v_cd < 9.5) ? 7.0 : ((v_cd < 13.5) ? 10.0 : 14.0))));
							v_good = ((gen::abs(((v_cyc - (v_nb * gen::floor(gen::div(v_cyc, v_nb)))) - v_na)) < 0.5) ? 1.0 : 0.0);
						}
					}
					v_prb = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0);
					if (gen::abs(rng.noise()) >= (v_prb * m_mch)) {
						v_good = 0.0;
					}
					if ((v_cd > 0.5) || (v_prb < 0.995)) {
						m_lcond.poke(v_good, v_t, 0.0);
					}
					if (v_good > 0.5) {
						v_tr = gen::max(0.001, m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0));
						v_n = gen::max(1.0, m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 4.0), 0.0));
						m_rleft.poke((v_n - 1.0), v_t, 0.0);
						m_rdiv.poke(gen::div(1.0, v_n), v_t, 0.0);
						m_rnext.poke((v_te + gen::div(1.0, v_n)), v_t, 0.0);
						m_rvel.poke((v_tr * 0.88), v_t, 0.0);
						m_st.poke(m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 5.0), 0.0), (16.0 + (v_t * 4.0)), 0.0);
						m_st.poke(m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 6.0), 0.0), (17.0 + (v_t * 4.0)), 0.0);
						m_st.poke(m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 7.0), 0.0), (18.0 + (v_t * 4.0)), 0.0);
					}
				}
			}
		}
		m_st.poke(m_cpat, 8.0, 0.0);
		m_st.poke(m_play, 9.0, 0.0);
		m_st.poke(m_bps, 10.0, 0.0);
		v_out1 = (((v_t == 0.0) ? 1.0 : 0.0) * v_tr);
		v_out2 = (((v_t == 1.0) ? 1.0 : 0.0) * v_tr);
		v_out3 = (((v_t == 2.0) ? 1.0 : 0.0) * v_tr);
		v_out4 = (((v_t == 3.0) ? 1.0 : 0.0) * v_tr);
		v_out5 = (((v_t == 4.0) ? 1.0 : 0.0) * v_tr);
		v_out6 = (((v_t == 5.0) ? 1.0 : 0.0) * v_tr);
		v_out7 = (((v_t == 6.0) ? 1.0 : 0.0) * v_tr);
		v_out8 = (((v_t == 7.0) ? 1.0 : 0.0) * v_tr);
		v_out9 = v_beats;
		v_out10 = m_bps;
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6; out[6] = v_out7; out[7] = v_out8; out[8] = v_out9; out[9] = v_out10;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_bt = 0.0;
	double m_play = 0.0;
	double m_bar = 4.0;
	double m_pat = 0.0;
	double m_fill = 0.0;
	double m_lon = 0.0;
	double m_ls = 0.0;
	double m_ll = 4.0;
	double m_msw = 0.0;
	double m_mch = 1.0;
	double m_mrot = 0.0;
	double m_ct = 0.0;
	double m_phz = 0.0;
	double m_bps = 2.0;
	double m_cpat = 0.0;
	double m_lastbar = (-1.0);
	gen::Data<8, 1> m_lastp;
	gen::Data<8, 1> m_rleft;
	gen::Data<8, 1> m_rnext;
	gen::Data<8, 1> m_rdiv;
	gen::Data<8, 1> m_rvel;
	gen::Data<8, 1> m_fcyc;
	gen::Data<8, 1> m_lcond;
	gen::Buffer m_dat;
	gen::Buffer m_par;
	gen::Buffer m_st;
};
