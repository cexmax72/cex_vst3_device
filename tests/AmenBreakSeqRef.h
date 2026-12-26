// Generato da tools/genexpr2cpp.js a partire da dsp/amenbreak, solo per il confronto in amenbreak_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class AmenSeqRef
{
public:
	enum Param { p_bt, p_play, p_bpm, p_run, p_sync, p_spb, p_rp, p_bank, p_fill, p_stut, p_sl, p_nsl, p_lon, p_ls, p_ll, numParams };
	static constexpr int numIns = 1, numOuts = 5;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_bt: m_bt = gen::clamp(v, -1e30, 1e30); break;
			case p_play: m_play = gen::clamp(v, -1e30, 1e30); break;
			case p_bpm: m_bpm = gen::clamp(v, -1e30, 1e30); break;
			case p_run: m_run = gen::clamp(v, -1e30, 1e30); break;
			case p_sync: m_sync = gen::clamp(v, -1e30, 1e30); break;
			case p_spb: m_spb = gen::clamp(v, -1e30, 1e30); break;
			case p_rp: m_rp = gen::clamp(v, -1e30, 1e30); break;
			case p_bank: m_bank = gen::clamp(v, -1e30, 1e30); break;
			case p_fill: m_fill = gen::clamp(v, -1e30, 1e30); break;
			case p_stut: m_stut = gen::clamp(v, -1e30, 1e30); break;
			case p_sl: m_sl = gen::clamp(v, -1e30, 1e30); break;
			case p_nsl: m_nsl = gen::clamp(v, -1e30, 1e30); break;
			case p_lon: m_lon = gen::clamp(v, -1e30, 1e30); break;
			case p_ls: m_ls = gen::clamp(v, -1e30, 1e30); break;
			case p_ll: m_ll = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_dat(const gen::Buffer& b) noexcept { m_dat = b; }
	void bind_st(const gen::Buffer& b) noexcept { m_st = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_pl = (-1000000000.0);
		m_fb = 0.0;
		m_np = 0.0;
		m_nz = 0.0;
		m_sz = 0.0;
		m_sp = 0.0;
		m_cb = 0.0;
		m_lastbar = (-1000000.0);
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0;
		double v_ph = 0.0, v_beats = 0.0, v_db = 0.0, v_on = 0.0, v_p = 0.0, v_nt = 0.0, v_q = 0.0, v_t1 = 0.0, v_t2 = 0.0, v_t3 = 0.0;
		double v_t4 = 0.0, v_t5 = 0.0, v_dp = 0.0, v_k = 0.0, v_bn = 0.0, v_i = 0.0, v_va = 0.0, v_w = 0.0, v_b = 0.0, v_r = 0.0;
		double v_a = 0.0, v_v = 0.0, v_n = 0.0, v_o = 0.0, v_h = 0.0, v_at = 0.0, v_g = 0.0;
		v_ph = v_in1;
		v_beats = (gen::floor(((m_bt - v_ph) + 0.5)) + v_ph);
		if (((m_lon > 0.5) && (v_beats >= ((m_ls + m_ll) - 0.0000001))) && (m_bt < (m_ls + m_ll))) {
			v_beats = (v_beats - m_ll);
		}
		v_db = gen::div((m_bpm / 60.0), sr);
		v_on = (((m_run > 0.5) && ((m_sync < 0.5) || (m_play > 0.5))) ? 1.0 : 0.0);
		if (m_sync < 0.5) {
			v_beats = m_fb;
		}
		m_fb = ((v_on != 0.0) ? (m_fb + v_db) : 0.0);
		v_p = (v_beats * m_spb);
		v_nt = ((m_nsl > 0.5) ? 1.0 : 0.0);
		if (m_nsl != m_nz) {
			m_np = 0.0;
			m_nz = m_nsl;
			m_pl = (-1000000000.0);
		}
		if (v_nt != 0.0) {
			v_p = ((((m_nsl - 1.0) * 4.0) + m_np) - (4.0 * gen::floor((m_np / 4.0))));
			m_np = (m_np + (v_db * m_spb));
			v_on = 1.0;
		} else if (m_stut > 0.5) {
			if (m_sz < 0.5) {
				m_sp = (m_sl * gen::floor(gen::div(v_p, m_sl)));
			}
			v_q = (v_p - m_sp);
			v_p = ((m_sp + v_q) - (m_sl * gen::floor(gen::div(v_q, m_sl))));
		}
		m_sz = m_stut;
		v_t1 = 0.0;
		v_t2 = 0.0;
		v_t3 = 0.0;
		v_t4 = 0.0;
		v_t5 = 0.0;
		if (v_on < 0.5) {
			m_pl = (-1000000000.0);
			m_cb = m_bank;
			m_lastbar = (-1000000.0);
			m_st.poke(0.0, 1.0, 0.0);
			m_st.poke(m_bank, 3.0, 0.0);
		} else {
			v_dp = (v_p - m_pl);
			if ((v_dp < 0.0) || (v_dp > 0.5)) {
				m_pl = (v_p - (((0.004 * m_spb) * m_bpm) / 60.0));
			}
			v_k = gen::floor(v_p);
			v_bn = gen::floor((v_k / 16.0));
			if ((v_bn != m_lastbar) || (v_nt != 0.0)) {
				m_cb = m_bank;
				m_lastbar = v_bn;
			}
			v_i = (v_k - (64.0 * gen::floor((v_k / 64.0))));
			v_va = 0.0;
			if (m_rp > 0.5) {
				v_w = gen::floor(gen::div(v_bn, m_rp));
				v_va = (v_w - (16.0 * gen::floor((v_w / 16.0))));
			}
			if (m_fill > 0.5) {
				v_va = 16.0;
			}
			if (v_nt != 0.0) {
				v_va = 17.0;
			}
			v_b = (((((m_cb * 18.0) + v_va) * 64.0) + v_i) * 16.0);
			for (v_r = 0.0; (v_r < 4.0); v_r = (v_r + 1.0)) {
				v_a = (v_b + (v_r * 4.0));
				v_v = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>(v_a, 0.0);
				if (v_v != 0.0) {
					v_n = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_a + 1.0), 0.0);
					v_o = m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_a + 2.0), 0.0);
					for (v_h = 0.0; (v_h < v_n); v_h = (v_h + 1.0)) {
						v_at = ((v_k + v_o) + gen::div((v_h * (1.0 - v_o)), v_n));
						if ((v_at > m_pl) && (v_at <= v_p)) {
							v_g = (gen::abs(v_v) * (1.0 - (0.12 * v_h)));
							if (v_r > 2.5) {
								v_t1 = v_g;
							} else if (v_r > 1.5) {
								if (v_v > 0.0) {
									v_t2 = v_g;
								} else {
									v_t3 = v_g;
								}
							} else if (v_r > 0.5) {
								v_t4 = v_g;
							} else {
								v_t5 = v_g;
							}
						}
					}
				}
			}
			m_pl = v_p;
			m_st.poke(m_dat.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 3.0), 0.0), 0.0, 0.0);
			m_st.poke(1.0, 1.0, 0.0);
			m_st.poke(v_va, 2.0, 0.0);
			m_st.poke(m_cb, 3.0, 0.0);
			m_st.poke(v_i, 4.0, 0.0);
			m_st.poke(v_bn, 5.0, 0.0);
		}
		v_out1 = v_t1;
		v_out2 = v_t2;
		v_out3 = v_t3;
		v_out4 = v_t4;
		v_out5 = v_t5;
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_bt = 0.0;
	double m_play = 0.0;
	double m_bpm = 120.0;
	double m_run = 1.0;
	double m_sync = 1.0;
	double m_spb = 4.0;
	double m_rp = 4.0;
	double m_bank = 0.0;
	double m_fill = 0.0;
	double m_stut = 0.0;
	double m_sl = 4.0;
	double m_nsl = 0.0;
	double m_lon = 0.0;
	double m_ls = 0.0;
	double m_ll = 4.0;
	double m_pl = (-1000000000.0);
	double m_fb = 0.0;
	double m_np = 0.0;
	double m_nz = 0.0;
	double m_sz = 0.0;
	double m_sp = 0.0;
	double m_cb = 0.0;
	double m_lastbar = (-1000000.0);
	gen::Buffer m_dat;
	gen::Buffer m_st;
};
