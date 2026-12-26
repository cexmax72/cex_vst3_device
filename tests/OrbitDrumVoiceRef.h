// Generato da tools/genexpr2cpp.js a partire da dsp/orbitdrum/voice.genexpr, solo per il confronto in orbitdrum_test: non modificare a mano.
#pragma once
#include "../dsp/common/genrt.h"

class VoiceRef
{
public:
	enum Param { p_mip, p_trk, p_tune, p_start, p_decay, p_cut, p_res, p_drv, p_pan, p_lev, p_fsr, p_hit, p_mcut, p_mdec, p_lr1, p_lr2, p_lw1, p_lw2, p_mt1, p_mt2, p_mt3, p_mt4, p_ma1, p_ma2, p_ma3, p_ma4, p_snd, p_pr, numParams };
	static constexpr int numIns = 2, numOuts = 10;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_mip: m_mip = gen::clamp(v, -1e30, 1e30); break;
			case p_trk: m_trk = gen::clamp(v, -1e30, 1e30); break;
			case p_tune: m_tune = gen::clamp(v, -1e30, 1e30); break;
			case p_start: m_start = gen::clamp(v, -1e30, 1e30); break;
			case p_decay: m_decay = gen::clamp(v, -1e30, 1e30); break;
			case p_cut: m_cut = gen::clamp(v, -1e30, 1e30); break;
			case p_res: m_res = gen::clamp(v, -1e30, 1e30); break;
			case p_drv: m_drv = gen::clamp(v, -1e30, 1e30); break;
			case p_pan: m_pan = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			case p_fsr: m_fsr = gen::clamp(v, -1e30, 1e30); break;
			case p_hit: m_hit = gen::clamp(v, -1e30, 1e30); break;
			case p_mcut: m_mcut = gen::clamp(v, -1e30, 1e30); break;
			case p_mdec: m_mdec = gen::clamp(v, -1e30, 1e30); break;
			case p_lr1: m_lr1 = gen::clamp(v, -1e30, 1e30); break;
			case p_lr2: m_lr2 = gen::clamp(v, -1e30, 1e30); break;
			case p_lw1: m_lw1 = gen::clamp(v, -1e30, 1e30); break;
			case p_lw2: m_lw2 = gen::clamp(v, -1e30, 1e30); break;
			case p_mt1: m_mt1 = gen::clamp(v, -1e30, 1e30); break;
			case p_mt2: m_mt2 = gen::clamp(v, -1e30, 1e30); break;
			case p_mt3: m_mt3 = gen::clamp(v, -1e30, 1e30); break;
			case p_mt4: m_mt4 = gen::clamp(v, -1e30, 1e30); break;
			case p_ma1: m_ma1 = gen::clamp(v, -1e30, 1e30); break;
			case p_ma2: m_ma2 = gen::clamp(v, -1e30, 1e30); break;
			case p_ma3: m_ma3 = gen::clamp(v, -1e30, 1e30); break;
			case p_ma4: m_ma4 = gen::clamp(v, -1e30, 1e30); break;
			case p_snd: m_snd = gen::clamp(v, -1e30, 1e30); break;
			case p_pr: m_pr = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	void bind_smp(const gen::Buffer& b) noexcept { m_smp = b; }
	void bind_st(const gen::Buffer& b) noexcept { m_st = b; }
	void bind_mips(const gen::Buffer& b) noexcept { m_mips = b; }
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ph = 1000000000.0;
		m_pho = 1000000000.0;
		m_env = 0.0;
		m_go = 0.0;
		m_g = 0.0;
		m_inc = 1.0;
		m_bi = 1.0;
		m_cn = 0.0;
		m_rv = 0.0;
		m_vv = 0.0;
		m_gt = 0.0;
		m_gs = 0.0;
		m_gd = 0.0;
		m_gc = 0.0;
		m_gq = 0.0;
		m_gv = 0.0;
		m_gp = 0.0;
		m_gl = 0.0;
		m_sc = 0.0;
		m_ss = 0.0;
		m_inco = 1.0;
		m_fin = 1.0;
		m_lcut = 0.0;
		m_lpan = 0.0;
		m_hz = 0.0;
		m_sl = 0.0;
		m_sr = 0.0;
		m_a1 = 0.0;
		m_a2 = 0.0;
		m_b1 = 0.0;
		m_b2 = 0.0;
		m_md.clear();
		m_lcy.clear();
		m_lsh.clear();
		m_lva.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0, v_out3 = 0.0, v_out4 = 0.0, v_out5 = 0.0, v_out6 = 0.0, v_out7 = 0.0, v_out8 = 0.0, v_out9 = 0.0, v_out10 = 0.0;
		double v_v = 0.0, v_ino = 0.0, v_lk = 0.0, v_len = 0.0, v_j = 0.0, v_lx = 0.0, v_lw = 0.0, v_cy = 0.0, v_lf = 0.0, v_lo = 0.0;
		double v_b = 0.0, v_stt = 0.0, v_ch = 0.0, v_x0 = 0.0, v_x1 = 0.0, v_y0 = 0.0, v_y1 = 0.0, v_act = 0.0, v_am = 0.0, v_oc = 0.0;
		double v_q0 = 0.0, v_wm = 0.0, v_q1 = 0.0, v_at = 0.0, v_dv = 0.0, v_d = 0.0, v_mx = 0.0, v_fc = 0.0, v_w = 0.0, v_kk = 0.0;
		double v_c1 = 0.0, v_c2 = 0.0, v_c3 = 0.0, v_u3 = 0.0, v_u1 = 0.0, v_u2 = 0.0, v_w3 = 0.0, v_w1 = 0.0, v_w2 = 0.0, v_pp = 0.0;
		double v_gg = 0.0;
		v_v = v_in1;
		v_ino = m_inc;
		v_lk = 1.0;
		if (m_hit != m_hz) {
			if (m_hit > 0.0) {
				v_v = (m_hit - (2.0 * gen::floor((m_hit / 2.0))));
				v_lk = 0.0;
			}
			m_hz = m_hit;
		}
		v_len = m_smp.dim();
		if (v_v > 0.0) {
			m_rv = rng.noise();
			m_vv = gen::min(1.0, v_v);
		}
		m_cn = (m_cn + 1.0);
		if ((m_cn > 15.0) || (v_v > 0.0)) {
			m_cn = 0.0;
			for (v_j = 0.0; (v_j < 2.0); v_j = (v_j + 1.0)) {
				v_lx = (v_in2 * ((v_j < 0.5) ? m_lr1 : m_lr2));
				v_lw = ((v_j < 0.5) ? m_lw1 : m_lw2);
				v_cy = gen::floor(v_lx);
				v_lf = (v_lx - v_cy);
				if (v_cy != m_lcy.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0)) {
					m_lcy.poke(v_cy, v_j, 0.0);
					m_lsh.poke(rng.noise(), v_j, 0.0);
				}
				v_lo = gen::sin((6.283185307179586 * v_lf));
				if (v_lw > 4.5) {
					v_lo = m_lsh.peek<gen::Interp::None, gen::Bound::Ignore>(v_j, 0.0);
				} else if (v_lw > 3.5) {
					v_lo = ((v_lf < 0.5) ? 1.0 : (-1.0));
				} else if (v_lw > 2.5) {
					v_lo = ((2.0 * v_lf) - 1.0);
				} else if (v_lw > 1.5) {
					v_lo = (1.0 - (2.0 * v_lf));
				} else if (v_lw > 0.5) {
					v_lo = ((v_lf < 0.25) ? (4.0 * v_lf) : ((v_lf < 0.75) ? (2.0 - (4.0 * v_lf)) : ((4.0 * v_lf) - 4.0)));
				}
				m_lva.poke(v_lo, v_j, 0.0);
			}
			for (v_j = 0.0; (v_j < 8.0); v_j = (v_j + 1.0)) {
				m_md.poke(0.0, v_j, 0.0);
			}
			m_md.poke((m_md.peek<gen::Interp::None, gen::Bound::Ignore>(m_mt1, 0.0) + (m_lva.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 0.0) * m_ma1)), m_mt1, 0.0);
			m_md.poke((m_md.peek<gen::Interp::None, gen::Bound::Ignore>(m_mt2, 0.0) + (m_lva.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 0.0) * m_ma2)), m_mt2, 0.0);
			m_md.poke((m_md.peek<gen::Interp::None, gen::Bound::Ignore>(m_mt3, 0.0) + (m_rv * m_ma3)), m_mt3, 0.0);
			m_md.poke((m_md.peek<gen::Interp::None, gen::Bound::Ignore>(m_mt4, 0.0) + (m_vv * m_ma4)), m_mt4, 0.0);
			m_gt = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(0.0, 0.0);
			m_gs = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(1.0, 0.0);
			m_gd = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(2.0, 0.0);
			m_gc = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(3.0, 0.0);
			m_gq = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(4.0, 0.0);
			m_gv = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(5.0, 0.0);
			m_gp = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(6.0, 0.0);
			m_gl = m_md.peek<gen::Interp::None, gen::Bound::Ignore>(7.0, 0.0);
			m_inc = (m_bi * gen::pow(2.0, (2.0 * m_gt)));
		}
		if (v_v > 0.0) {
			m_pho = m_ph;
			m_inco = v_ino;
			m_go = (m_env * m_g);
			v_b = (16.0 + (m_trk * 4.0));
			m_lcut = (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 1.0), 0.0));
			m_lpan = (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>((v_b + 2.0), 0.0));
			m_bi = gen::div((gen::pow(2.0, ((m_tune + (v_lk * m_st.peek<gen::Interp::None, gen::Bound::Ignore>(v_b, 0.0))) / 12.0)) * m_fsr), sr);
			m_inc = (m_bi * gen::pow(2.0, (2.0 * m_gt)));
			v_stt = gen::clamp((m_start + m_gs), 0.0, 1.0);
			m_ph = gen::floor((v_stt * v_len));
			m_sc = m_gc;
			m_env = 1.0;
			m_g = (v_v * v_v);
			m_fin = ((v_stt > 0.0) ? 0.0 : 1.0);
		}
		v_ch = ((m_smp.channels() > 1.5) ? 1.0 : 0.0);
		v_x0 = 0.0;
		v_x1 = 0.0;
		v_y0 = 0.0;
		v_y1 = 0.0;
		v_act = (((((v_v > 0.0) || ((m_ph < (v_len - 1.0)) && ((m_env * m_g) > 0.0000001))) || ((m_pho < (v_len - 1.0)) && (m_go > 0.00001))) || (gen::max(gen::max(gen::abs(m_a1), gen::abs(m_a2)), gen::max(gen::abs(m_b1), gen::abs(m_b2))) > 0.0000001)) ? 1.0 : 0.0);
		if (v_act != 0.0) {
			if (m_ph < (v_len - 1.0)) {
				v_am = ((m_env * m_g) * m_fin);
				v_x0 = m_smp.peek<gen::Interp::Linear, gen::Bound::Ignore>(m_ph, 0.0);
				v_x1 = m_smp.peek<gen::Interp::Linear, gen::Bound::Ignore>(m_ph, v_ch);
				if ((m_mip > 0.5) && (m_inc > 1.14)) {
					v_oc = gen::log2(m_inc);
					v_q0 = gen::floor(v_oc);
					v_wm = gen::clamp((((v_oc - v_q0) - 0.2) / 0.3), 0.0, 1.0);
					v_q1 = gen::min((v_q0 + 1.0), m_mip);
					v_q0 = gen::min(v_q0, m_mip);
					if (v_q0 > 0.5) {
						v_at = (m_mips.peek<gen::Interp::None, gen::Bound::Ignore>(v_q0, 0.0) + (m_ph * gen::pow(2.0, (-v_q0))));
						v_x0 = m_mips.peek<gen::Interp::Cubic, gen::Bound::Ignore>(v_at, 0.0);
						v_x1 = m_mips.peek<gen::Interp::Cubic, gen::Bound::Ignore>(v_at, v_ch);
					}
					if (v_wm > 0.0) {
						v_at = (m_mips.peek<gen::Interp::None, gen::Bound::Ignore>(v_q1, 0.0) + (m_ph * gen::pow(2.0, (-v_q1))));
						v_x0 = (v_x0 + ((m_mips.peek<gen::Interp::Cubic, gen::Bound::Ignore>(v_at, 0.0) - v_x0) * v_wm));
						v_x1 = (v_x1 + ((m_mips.peek<gen::Interp::Cubic, gen::Bound::Ignore>(v_at, v_ch) - v_x1) * v_wm));
					}
				}
				v_x0 = (v_x0 * v_am);
				v_x1 = (v_x1 * v_am);
			}
			if ((m_pho < (v_len - 1.0)) && (m_go > 0.00001)) {
				v_x0 = (v_x0 + (m_smp.peek<gen::Interp::Linear, gen::Bound::Ignore>(m_pho, 0.0) * m_go));
				v_x1 = (v_x1 + (m_smp.peek<gen::Interp::Linear, gen::Bound::Ignore>(m_pho, v_ch) * m_go));
			}
			m_ph = gen::min((m_ph + m_inc), 1000000000.0);
			m_pho = gen::min((m_pho + m_inco), 1000000000.0);
			m_env = (m_env * gen::exp(gen::div((-6.9), ((gen::max(5.0, (m_decay * gen::pow(4.0, (m_mdec + m_gd)))) * 0.001) * sr))));
			m_go = (m_go * gen::exp(gen::div((-1.0), (0.0015 * sr))));
			m_fin = gen::min(1.0, (m_fin + gen::div(1.0, (0.0005 * sr))));
			v_dv = gen::clamp((m_drv + m_gv), 0.0, 1.0);
			v_d = (1.0 + (v_dv * 15.0));
			v_mx = gen::min(1.0, (v_dv * 4.0));
			v_x0 = (v_x0 + ((gen::div(gen::tanh((v_x0 * v_d)), gen::tanh(v_d)) - v_x0) * v_mx));
			v_x1 = (v_x1 + ((gen::div(gen::tanh((v_x1 * v_d)), gen::tanh(v_d)) - v_x1) * v_mx));
			m_sc = (m_sc + ((m_gc - m_sc) * 0.005));
			v_fc = gen::clamp((m_cut * gen::pow(2.0, (4.0 * ((m_lcut + m_mcut) + m_sc)))), 20.0, gen::min(20000.0, (sr * 0.45)));
			v_w = gen::tan(gen::div((3.141592653589793 * v_fc), sr));
			v_kk = (2.0 - (1.8 * gen::clamp((m_res + m_gq), 0.0, 1.0)));
			v_c1 = gen::div(1.0, (1.0 + (v_w * (v_w + v_kk))));
			v_c2 = (v_w * v_c1);
			v_c3 = (v_w * v_c2);
			v_u3 = (v_x0 - m_a2);
			v_u1 = ((v_c1 * m_a1) + (v_c2 * v_u3));
			v_u2 = ((m_a2 + (v_c2 * m_a1)) + (v_c3 * v_u3));
			m_a1 = gen::fixdenorm(((2.0 * v_u1) - m_a1));
			m_a2 = gen::fixdenorm(((2.0 * v_u2) - m_a2));
			v_w3 = (v_x1 - m_b2);
			v_w1 = ((v_c1 * m_b1) + (v_c2 * v_w3));
			v_w2 = ((m_b2 + (v_c2 * m_b1)) + (v_c3 * v_w3));
			m_b1 = gen::fixdenorm(((2.0 * v_w1) - m_b1));
			m_b2 = gen::fixdenorm(((2.0 * v_w2) - m_b2));
			v_pp = gen::clamp(((m_pan + m_lpan) + m_gp), (-1.0), 1.0);
			v_gg = gen::dbtoa(gen::min(6.0, (m_lev + (24.0 * m_gl))));
			m_sl = (m_sl + (((v_gg * gen::min(1.0, (1.0 - v_pp))) - m_sl) * 0.01));
			m_sr = (m_sr + (((v_gg * gen::min(1.0, (1.0 + v_pp))) - m_sr) * 0.01));
			m_ss = (m_ss + ((m_snd - m_ss) * 0.01));
			v_y0 = (v_u2 * m_sl);
			v_y1 = (v_w2 * m_sr);
		} else {
			m_ph = 1000000000.0;
			m_pho = 1000000000.0;
			if (m_cn < 0.5) {
				v_pp = gen::clamp(((m_pan + m_lpan) + m_gp), (-1.0), 1.0);
				v_gg = gen::dbtoa(gen::min(6.0, (m_lev + (24.0 * m_gl))));
				m_sl = (m_sl + (((v_gg * gen::min(1.0, (1.0 - v_pp))) - m_sl) * 0.1485));
				m_sr = (m_sr + (((v_gg * gen::min(1.0, (1.0 + v_pp))) - m_sr) * 0.1485));
				m_ss = (m_ss + ((m_snd - m_ss) * 0.1485));
			}
		}
		v_out1 = (v_y0 * ((m_pr < 0.5) ? 1.0 : 0.0));
		v_out2 = (v_y1 * ((m_pr < 0.5) ? 1.0 : 0.0));
		v_out3 = (v_y0 * (((m_pr > 0.5) && (m_pr < 1.5)) ? 1.0 : 0.0));
		v_out4 = (v_y1 * (((m_pr > 0.5) && (m_pr < 1.5)) ? 1.0 : 0.0));
		v_out5 = (v_y0 * (((m_pr > 1.5) && (m_pr < 2.5)) ? 1.0 : 0.0));
		v_out6 = (v_y1 * (((m_pr > 1.5) && (m_pr < 2.5)) ? 1.0 : 0.0));
		v_out7 = (v_y0 * ((m_pr > 2.5) ? 1.0 : 0.0));
		v_out8 = (v_y1 * ((m_pr > 2.5) ? 1.0 : 0.0));
		v_out9 = (v_y0 * m_ss);
		v_out10 = (v_y1 * m_ss);
		out[0] = v_out1; out[1] = v_out2; out[2] = v_out3; out[3] = v_out4; out[4] = v_out5; out[5] = v_out6; out[6] = v_out7; out[7] = v_out8; out[8] = v_out9; out[9] = v_out10;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_mip = 0.0;
	double m_trk = 0.0;
	double m_tune = 0.0;
	double m_start = 0.0;
	double m_decay = 2000.0;
	double m_cut = 20000.0;
	double m_res = 0.0;
	double m_drv = 0.0;
	double m_pan = 0.0;
	double m_lev = 0.0;
	double m_fsr = 48000.0;
	double m_hit = 0.0;
	double m_mcut = 0.0;
	double m_mdec = 0.0;
	double m_lr1 = 1.0;
	double m_lr2 = 0.25;
	double m_lw1 = 0.0;
	double m_lw2 = 0.0;
	double m_mt1 = 3.0;
	double m_mt2 = 6.0;
	double m_mt3 = 0.0;
	double m_mt4 = 7.0;
	double m_ma1 = 0.0;
	double m_ma2 = 0.0;
	double m_ma3 = 0.0;
	double m_ma4 = 0.0;
	double m_snd = 0.0;
	double m_pr = 0.0;
	double m_ph = 1000000000.0;
	double m_pho = 1000000000.0;
	double m_env = 0.0;
	double m_go = 0.0;
	double m_g = 0.0;
	double m_inc = 1.0;
	double m_bi = 1.0;
	double m_cn = 0.0;
	double m_rv = 0.0;
	double m_vv = 0.0;
	double m_gt = 0.0;
	double m_gs = 0.0;
	double m_gd = 0.0;
	double m_gc = 0.0;
	double m_gq = 0.0;
	double m_gv = 0.0;
	double m_gp = 0.0;
	double m_gl = 0.0;
	double m_sc = 0.0;
	double m_ss = 0.0;
	double m_inco = 1.0;
	double m_fin = 1.0;
	double m_lcut = 0.0;
	double m_lpan = 0.0;
	double m_hz = 0.0;
	double m_sl = 0.0;
	double m_sr = 0.0;
	double m_a1 = 0.0;
	double m_a2 = 0.0;
	double m_b1 = 0.0;
	double m_b2 = 0.0;
	gen::Data<8, 1> m_md;
	gen::Data<2, 1> m_lcy;
	gen::Data<2, 1> m_lsh;
	gen::Data<2, 1> m_lva;
	gen::Buffer m_smp;
	gen::Buffer m_st;
	gen::Buffer m_mips;
};
