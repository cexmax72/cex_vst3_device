// Generato da tools/genexpr2cpp.js a partire da space.genexpr: non modificare a mano.
#pragma once
#include "../common/genrt.h"

class AmbientSpaceEngine
{
public:
	enum Param { p_tl, p_tr, p_bps, p_fbk, p_crs, p_dmp, p_mxx, p_wid, p_lev, numParams };
	static constexpr int numIns = 2, numOuts = 2;
	void set(int id, double v) noexcept
	{
		switch (id) {
			case p_tl: m_tl = gen::clamp(v, -1e30, 1e30); break;
			case p_tr: m_tr = gen::clamp(v, -1e30, 1e30); break;
			case p_bps: m_bps = gen::clamp(v, -1e30, 1e30); break;
			case p_fbk: m_fbk = gen::clamp(v, -1e30, 1e30); break;
			case p_crs: m_crs = gen::clamp(v, -1e30, 1e30); break;
			case p_dmp: m_dmp = gen::clamp(v, -1e30, 1e30); break;
			case p_mxx: m_mxx = gen::clamp(v, -1e30, 1e30); break;
			case p_wid: m_wid = gen::clamp(v, -1e30, 1e30); break;
			case p_lev: m_lev = gen::clamp(v, -1e30, 1e30); break;
			default: break;
		}
	}
	// Azzera lo stato (non i parametri); da chiamare fuori dal thread audio
	void prepare(double sampleRate)
	{
		sr = sampleRate;
		m_ta = 36000.0;
		m_tb = 48000.0;
		m_la = 0.0;
		m_lb = 0.0;
		m_ha = 0.0;
		m_hb = 0.0;
		m_ms = 0.3;
		m_gn = 0.0;
		m_ws = 1.0;
		m_fs = 0.5;
		m_age = 1000000.0;
		m_da.clear();
		m_db.clear();
	}
	void seedNoise(uint32_t s) noexcept { rng.seed(s); }
	void tick(const double* in, double* out) noexcept
	{
		[[maybe_unused]] const double v_in1 = in[0], v_in2 = in[1];
		double v_out1 = 0.0, v_out2 = 0.0;
		double v_xa = 0.0, v_xb = 0.0, v_kd = 0.0, v_kh = 0.0, v_ya = 0.0, v_yb = 0.0, v_dw = 0.0, v_wt = 0.0, v_x1 = 0.0, v_x2 = 0.0;
		double v_mm = 0.0, v_ss = 0.0;
		m_da.step();
		m_db.step();
		m_ta = (m_ta + ((gen::clamp((gen::div(m_tl, gen::max(0.25, m_bps)) * sr), 32.0, 790000.0) - m_ta) * 0.0002));
		m_tb = (m_tb + ((gen::clamp((gen::div(m_tr, gen::max(0.25, m_bps)) * sr), 32.0, 790000.0) - m_tb) * 0.0002));
		v_xa = (m_da.read<gen::Interp::Cubic>(m_ta) * ((m_age > (m_ta + 4.0)) ? 1.0 : 0.0));
		v_xb = (m_db.read<gen::Interp::Cubic>(m_tb) * ((m_age > (m_tb + 4.0)) ? 1.0 : 0.0));
		m_age = gen::min((m_age + 1.0), 1000000.0);
		v_kd = gen::exp(((-6.283185307179586) * gen::min(0.45, gen::div((16000.0 * gen::pow(0.06, m_dmp)), sr))));
		m_la = gen::fixdenorm((v_xa + ((m_la - v_xa) * v_kd)));
		m_lb = gen::fixdenorm((v_xb + ((m_lb - v_xb) * v_kd)));
		v_kh = (1.0 - gen::exp(gen::div(((-6.283185307179586) * 90.0), sr)));
		m_ha = gen::fixdenorm((m_ha + ((m_la - m_ha) * v_kh)));
		m_hb = gen::fixdenorm((m_hb + ((m_lb - m_hb) * v_kh)));
		v_ya = (m_la - m_ha);
		v_yb = (m_lb - m_hb);
		m_fs = (m_fs + ((gen::min(0.97, m_fbk) - m_fs) * 0.001));
		m_da.write((v_in1 + (m_fs * (v_ya + ((v_yb - v_ya) * m_crs)))));
		m_db.write((v_in2 + (m_fs * (v_yb + ((v_ya - v_yb) * m_crs)))));
		m_ms = (m_ms + ((m_mxx - m_ms) * 0.001));
		m_gn = (m_gn + ((gen::dbtoa(m_lev) - m_gn) * 0.001));
		m_ws = (m_ws + ((m_wid - m_ws) * 0.001));
		v_dw = gen::sqrt((1.0 - (0.75 * m_ms)));
		v_wt = (1.1 * m_ms);
		v_x1 = ((v_in1 * v_dw) + (m_la * v_wt));
		v_x2 = ((v_in2 * v_dw) + (m_lb * v_wt));
		v_mm = (0.5 * (v_x1 + v_x2));
		v_ss = ((0.5 * (v_x1 - v_x2)) * m_ws);
		v_x1 = ((v_mm + v_ss) * m_gn);
		v_x2 = ((v_mm - v_ss) * m_gn);
		v_out1 = ((gen::abs(v_x1) > 0.8) ? (gen::sign(v_x1) * (0.8 + (0.2 * gen::tanh(((gen::abs(v_x1) - 0.8) * 5.0))))) : v_x1);
		v_out2 = ((gen::abs(v_x2) > 0.8) ? (gen::sign(v_x2) * (0.8 + (0.2 * gen::tanh(((gen::abs(v_x2) - 0.8) * 5.0))))) : v_x2);
		out[0] = v_out1; out[1] = v_out2;
	}

	// Stato interno: pubblico perche' il pannello ne mostra una copia
	double sr = 48000.0;
	gen::Noise rng;
	double m_tl = 1.5;
	double m_tr = 2.0;
	double m_bps = 2.0;
	double m_fbk = 0.55;
	double m_crs = 0.7;
	double m_dmp = 0.4;
	double m_mxx = 0.3;
	double m_wid = 1.0;
	double m_lev = 0.0;
	double m_ta = 36000.0;
	double m_tb = 48000.0;
	double m_la = 0.0;
	double m_lb = 0.0;
	double m_ha = 0.0;
	double m_hb = 0.0;
	double m_ms = 0.3;
	double m_gn = 0.0;
	double m_ws = 1.0;
	double m_fs = 0.5;
	double m_age = 1000000.0;
	gen::Delay<800000> m_da;
	gen::Delay<800000> m_db;
};
