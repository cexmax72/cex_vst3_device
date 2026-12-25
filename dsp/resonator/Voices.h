// Voci di Cex Resonator: risonatore modale, corde, voce FM, corde con riverbero e synth ad accordi.
// Derivato dai sorgenti di Rings e di stmlib (part, resonator, string, fm_voice, string_synth_part, fx...): Copyright 2015
// Emilie Gillet; versione in doppia precisione per Max (vb.mi.rngs~): Copyright 2019-2020 Volker Boehm. Licenza MIT:
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
// persons to whom the Software is furnished to do so, subject to the following conditions: The above copyright notice
// and this permission notice shall be included in all copies or substantial portions of the Software.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
// WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
// COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//
// Cosa cambia: tutto in un file; frequenza, numeri casuali e materiale sono di ogni voce e non globali, cosi' piu'
// istanze non si disturbano. Il modo con la tabella dei materiali (ComputeMaterial, CexRatios, CexBuzz) e' nostro.
// Le voci vanno create con std::make_unique<T>(), che azzera tutto.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#if defined(_MSC_VER)
 #pragma warning(push)
 #pragma warning(disable : 4100 4127 4189 4244 4245 4267 4305 4456 4457 4458 4459 4701 4702 4703 4714 4715 4996)
#endif
namespace reson {
inline constexpr double kPi = 3.14159265358979323846;
#define MAKE_INTEGRAL_FRACTIONAL(x) \
	int32_t x ## _integral = static_cast<int32_t>(x); \
	double x ## _fractional = x - static_cast<double>(x ## _integral);
inline double Interpolate(const double* table, double index, double size) {
	index *= size;
	MAKE_INTEGRAL_FRACTIONAL(index)
	double a = table[index_integral];
	double b = table[index_integral + 1];
	return a + (b - a) * index_fractional;
}
#define ONE_POLE(out, in, coefficient) out += (coefficient) * ((in) - out);
#define SLOPE(out, in, positive, negative) { \
	double error = (in) - out; \
	out += (error > 0 ? positive : negative) * error; \
}
#define SLEW(out, in, delta) { \
	double error = (in) - out; \
	double d = (delta); \
	if (error > d) { \
		error = d; \
	} else if (error < -d) { \
		error = -d; \
	} \
	out += error; \
}
inline double Crossfade(double a, double b, double fade) {
	return a + (b - a) * fade;
}
inline double SoftLimit(double x) {
	return x * (27.0 + x * x) / (27.0 + 9.0 * x * x);
}
	inline int32_t Clip16(int32_t x) {
		if (x < -32768) {
			return -32768;
		} else if (x > 32767) {
			return 32767;
		} else {
			return x;
		}
	}
	inline double Sqrt(double x) {
		return std::sqrt(x);
	}
enum FilterMode {
	FILTER_MODE_LOW_PASS,
	FILTER_MODE_BAND_PASS,
	FILTER_MODE_BAND_PASS_NORMALIZED,
	FILTER_MODE_HIGH_PASS
};
enum FrequencyApproximation {
	FREQUENCY_EXACT,
	FREQUENCY_ACCURATE,
	FREQUENCY_FAST,
	FREQUENCY_DIRTY
};
class DCBlocker {
	public:
	void Init(double pole) {
		x_ = 0.0;
		y_ = 0.0;
		pole_ = pole;
	}
	inline void Process(double* in_out, size_t size) {
		double x = x_;
		double y = y_;
		const double pole = pole_;
		while (size--) {
			double old_x = x;
			x = *in_out;
			*in_out++ = y = y * pole + x - old_x;
		}
		x_ = x;
		y_ = y;
	}
	private:
	double pole_;
	double x_;
	double y_;
};
class OnePole {
	public:
	void Init() {
		set_f<FREQUENCY_DIRTY>(0.01);
		Reset();
	}
	void Reset() {
		state_ = 0.0;
	}
	template<FrequencyApproximation approximation>
	static inline double tangens(double f) {
		if (approximation == FREQUENCY_EXACT) {
			f = f < 0.497 ? f : 0.497;
			return std::tan(kPi * f);
		} else if (approximation == FREQUENCY_DIRTY) {
			const double a = 3.736e-01 * std::pow(kPi, 3);
			return f * (kPi + a * f * f);
		} else if (approximation == FREQUENCY_FAST) {
			const double a = 3.260e-01 * std::pow(kPi, 3);
			const double b = 1.823e-01 * std::pow(kPi, 5);
			double f2 = f * f;
			return f * (kPi + f2 * (a + b * f2));
		} else if (approximation == FREQUENCY_ACCURATE) {
			const double a = 3.333314036e-01 * std::pow(kPi, 3);
			const double b = 1.333923995e-01 * std::pow(kPi, 5);
			const double c = 5.33740603e-02 * std::pow(kPi, 7);
			const double d = 2.900525e-03 * std::pow(kPi, 9);
			const double e = 9.5168091e-03 * std::pow(kPi, 11);
			double f2 = f * f;
			return f * (kPi + f2 * (a + f2 * (b + f2 * (c + f2 * (d + f2 * e)))));
		}
	}
	template<FrequencyApproximation approximation>
	inline void set_f(double f) {
		g_ = tangens<approximation>(f);
		gi_ = 1.0 / (1.0 + g_);
	}
	template<FilterMode mode>
	inline double Process(double in) {
		double lp;
		lp = (g_ * in + state_) * gi_;
		state_ = g_ * (in - lp) + lp;
		if (mode == FILTER_MODE_LOW_PASS) {
			return lp;
		} else if (mode == FILTER_MODE_HIGH_PASS) {
			return in - lp;
		} else {
			return 0.0;
		}
	}
	template<FilterMode mode>
	inline void Process(double* in_out, size_t size) {
		while (size--) {
			*in_out = Process<mode>(*in_out);
			++in_out;
		}
	}
	private:
	double g_;
	double gi_;
	double state_;
};
class Svf {
	public:
	double swing() const { return std::sqrt(state_1_ * state_1_ + state_2_ * state_2_); }
	void Init() {
		set_f_q<FREQUENCY_DIRTY>(0.01, 100.0);
		Reset();
	}
	void Reset() {
		state_1_ = state_2_ = 0.0;
	}
	inline void set(const Svf& f) {
		g_ = f.g();
		r_ = f.r();
		h_ = f.h();
	}
	inline void set_g_r_h(double g, double r, double h) {
		g_ = g;
		r_ = r;
		h_ = h;
	}
	inline void set_g_r(double g, double r) {
		g_ = g;
		r_ = r;
		h_ = 1.0 / (1.0 + r_ * g_ + g_ * g_);
	}
	inline void set_g_q(double g, double resonance) {
		g_ = g;
		r_ = 1.0 / resonance;
		h_ = 1.0 / (1.0 + r_ * g_ + g_ * g_);
	}
	template<FrequencyApproximation approximation>
	inline void set_f_q(double f, double resonance) {
		g_ = OnePole::tangens<approximation>(f);
		r_ = 1.0 / resonance;
		h_ = 1.0 / (1.0 + r_ * g_ + g_ * g_);
	}
	template<FilterMode mode>
	inline double Process(double in) {
		double hp, bp, lp;
		hp = (in - r_ * state_1_ - g_ * state_1_ - state_2_) * h_;
		bp = g_ * hp + state_1_;
		state_1_ = g_ * hp + bp;
		lp = g_ * bp + state_2_;
		state_2_ = g_ * bp + lp;
		if (mode == FILTER_MODE_LOW_PASS) {
			return lp;
		} else if (mode == FILTER_MODE_BAND_PASS) {
			return bp;
		} else if (mode == FILTER_MODE_BAND_PASS_NORMALIZED) {
			return bp * r_;
		} else if (mode == FILTER_MODE_HIGH_PASS) {
			return hp;
		}
	}
	template<FilterMode mode_1, FilterMode mode_2>
	inline void Process(double in, double* out_1, double* out_2) {
		double hp, bp, lp;
		hp = (in - r_ * state_1_ - g_ * state_1_ - state_2_) * h_;
		bp = g_ * hp + state_1_;
		state_1_ = g_ * hp + bp;
		lp = g_ * bp + state_2_;
		state_2_ = g_ * bp + lp;
		if (mode_1 == FILTER_MODE_LOW_PASS) {
			*out_1 = lp;
		} else if (mode_1 == FILTER_MODE_BAND_PASS) {
			*out_1 = bp;
		} else if (mode_1 == FILTER_MODE_BAND_PASS_NORMALIZED) {
			*out_1 = bp * r_;
		} else if (mode_1 == FILTER_MODE_HIGH_PASS) {
			*out_1 = hp;
		}
		if (mode_2 == FILTER_MODE_LOW_PASS) {
			*out_2 = lp;
		} else if (mode_2 == FILTER_MODE_BAND_PASS) {
			*out_2 = bp;
		} else if (mode_2 == FILTER_MODE_BAND_PASS_NORMALIZED) {
			*out_2 = bp * r_;
		} else if (mode_2 == FILTER_MODE_HIGH_PASS) {
			*out_2 = hp;
		}
	}
	template<FilterMode mode>
	inline void Process(const double* in, double* out, size_t size) {
		double hp, bp, lp;
		double state_1 = state_1_;
		double state_2 = state_2_;
		while (size--) {
			hp = (*in - r_ * state_1 - g_ * state_1 - state_2) * h_;
			bp = g_ * hp + state_1;
			state_1 = g_ * hp + bp;
			lp = g_ * bp + state_2;
			state_2 = g_ * bp + lp;
			double value;
			if (mode == FILTER_MODE_LOW_PASS) {
				value = lp;
			} else if (mode == FILTER_MODE_BAND_PASS) {
				value = bp;
			} else if (mode == FILTER_MODE_BAND_PASS_NORMALIZED) {
				value = bp * r_;
			} else if (mode == FILTER_MODE_HIGH_PASS) {
				value = hp;
			}
			*out = value;
			++out;
			++in;
		}
		state_1_ = state_1;
		state_2_ = state_2;
	}
	template<FilterMode mode>
	inline void ProcessAdd(const double* in, double* out, size_t size, double gain) {
		double hp, bp, lp;
		double state_1 = state_1_;
		double state_2 = state_2_;
		while (size--) {
			hp = (*in - r_ * state_1 - g_ * state_1 - state_2) * h_;
			bp = g_ * hp + state_1;
			state_1 = g_ * hp + bp;
			lp = g_ * bp + state_2;
			state_2 = g_ * bp + lp;
			double value;
			if (mode == FILTER_MODE_LOW_PASS) {
				value = lp;
			} else if (mode == FILTER_MODE_BAND_PASS) {
				value = bp;
			} else if (mode == FILTER_MODE_BAND_PASS_NORMALIZED) {
				value = bp * r_;
			} else if (mode == FILTER_MODE_HIGH_PASS) {
				value = hp;
			}
			*out += gain * value;
			++out;
			++in;
		}
		state_1_ = state_1;
		state_2_ = state_2;
	}
	template<FilterMode mode>
	inline void Process(const double* in, double* out, size_t size, size_t stride) {
		double hp, bp, lp;
		double state_1 = state_1_;
		double state_2 = state_2_;
		while (size--) {
			hp = (*in - r_ * state_1 - g_ * state_1 - state_2) * h_;
			bp = g_ * hp + state_1;
			state_1 = g_ * hp + bp;
			lp = g_ * bp + state_2;
			state_2 = g_ * bp + lp;
			double value;
			if (mode == FILTER_MODE_LOW_PASS) {
				value = lp;
			} else if (mode == FILTER_MODE_BAND_PASS) {
				value = bp;
			} else if (mode == FILTER_MODE_BAND_PASS_NORMALIZED) {
				value = bp * r_;
			} else if (mode == FILTER_MODE_HIGH_PASS) {
				value = hp;
			}
			*out = value;
			out += stride;
			in += stride;
		}
		state_1_ = state_1;
		state_2_ = state_2;
	}
	inline void ProcessMultimode(
			const double* in,
			double* out,
			size_t size,
			double mode) {
		double hp, bp, lp;
		double state_1 = state_1_;
		double state_2 = state_2_;
		double hp_gain = mode < 0.5 ? -mode * 2.0 : -2.0 + mode * 2.0;
		double lp_gain = mode < 0.5 ? 1.0 - mode * 2.0 : 0.0;
		double bp_gain = mode < 0.5 ? 0.0 : mode * 2.0 - 1.0;
		while (size--) {
			hp = (*in - r_ * state_1 - g_ * state_1 - state_2) * h_;
			bp = g_ * hp + state_1;
			state_1 = g_ * hp + bp;
			lp = g_ * bp + state_2;
			state_2 = g_ * bp + lp;
			*out = hp_gain * hp + bp_gain * bp + lp_gain * lp;
			++in;
			++out;
		}
		state_1_ = state_1;
		state_2_ = state_2;
	}
	inline void ProcessMultimodeLPtoHP(
			const double* in,
			double* out,
			size_t size,
			double mode) {
		double hp, bp, lp;
		double state_1 = state_1_;
		double state_2 = state_2_;
		double hp_gain = std::min(-mode * 2.0 + 1.0, 0.0);
		double bp_gain = 1.0 - 2.0 * std::fabs(mode - 0.5);
		double lp_gain = std::max(1.0 - mode * 2.0, 0.0);
		while (size--) {
			hp = (*in - r_ * state_1 - g_ * state_1 - state_2) * h_;
			bp = g_ * hp + state_1;
			state_1 = g_ * hp + bp;
			lp = g_ * bp + state_2;
			state_2 = g_ * bp + lp;
			*out = hp_gain * hp + bp_gain * bp + lp_gain * lp;
			++in;
			++out;
		}
		state_1_ = state_1;
		state_2_ = state_2;
	}
	template<FilterMode mode>
	inline void Process(
			const double* in, double* out_1, double* out_2, size_t size,
			double gain_1, double gain_2) {
		double hp, bp, lp;
		double state_1 = state_1_;
		double state_2 = state_2_;
		while (size--) {
			hp = (*in - r_ * state_1 - g_ * state_1 - state_2) * h_;
			bp = g_ * hp + state_1;
			state_1 = g_ * hp + bp;
			lp = g_ * bp + state_2;
			state_2 = g_ * bp + lp;
			double value;
			if (mode == FILTER_MODE_LOW_PASS) {
				value = lp;
			} else if (mode == FILTER_MODE_BAND_PASS) {
				value = bp;
			} else if (mode == FILTER_MODE_BAND_PASS_NORMALIZED) {
				value = bp * r_;
			} else if (mode == FILTER_MODE_HIGH_PASS) {
				value = hp;
			}
			*out_1 += value * gain_1;
			*out_2 += value * gain_2;
			++out_1;
			++out_2;
			++in;
		}
		state_1_ = state_1;
		state_2_ = state_2;
	}
	inline double g() const { return g_; }
	inline double r() const { return r_; }
	inline double h() const { return h_; }
	private:
	double g_;
	double r_;
	double h_;
	double state_1_;
	double state_2_;
};
class NaiveSvf {
	public:
	void Init() {
		set_f_q<FREQUENCY_DIRTY>(0.01, 100.0);
		Reset();
	}
	void Reset() {
		lp_ = bp_ = 0.0;
	}
	template<FrequencyApproximation approximation>
	inline void set_f_q(double f, double resonance) {
		f = f < 0.497 ? f : 0.497;
		if (approximation == FREQUENCY_EXACT) {
			f_ = 2.0 * std::sin(kPi * f);
		} else {
				f = f < 0.158 ? f : 0.158;
			f_ = 2.0 * kPi * f;
		}
		damp_ = 1.0 / resonance;
	}
	template<FilterMode mode>
	inline double Process(double in) {
		double hp, notch, bp_normalized;
		bp_normalized = bp_ * damp_;
		notch = in - bp_normalized;
		lp_ += f_ * bp_;
		hp = notch - lp_;
		bp_ += f_ * hp;
		if (mode == FILTER_MODE_LOW_PASS) {
			return lp_;
		} else if (mode == FILTER_MODE_BAND_PASS) {
			return bp_;
		} else if (mode == FILTER_MODE_BAND_PASS_NORMALIZED) {
			return bp_normalized;
		} else if (mode == FILTER_MODE_HIGH_PASS) {
			return hp;
		}
	}
	inline double lp() const { return lp_; }
	inline double bp() const { return bp_; }
	template<FilterMode mode>
	inline void Process(const double* in, double* out, size_t size) {
		double hp, notch, bp_normalized;
		double lp = lp_;
		double bp = bp_;
		while (size--) {
			bp_normalized = bp * damp_;
			notch = *in++ - bp_normalized;
			lp += f_ * bp;
			hp = notch - lp;
			bp += f_ * hp;
			if (mode == FILTER_MODE_LOW_PASS) {
				*out++ = lp;
			} else if (mode == FILTER_MODE_BAND_PASS) {
				*out++ = bp;
			} else if (mode == FILTER_MODE_BAND_PASS_NORMALIZED) {
				*out++ = bp_normalized;
			} else if (mode == FILTER_MODE_HIGH_PASS) {
				*out++ = hp;
			}
		}
		lp_ = lp;
		bp_ = bp;
	}
	inline void Split(const double* in, double* low, double* high, size_t size) {
		double hp, notch, bp_normalized;
		double lp = lp_;
		double bp = bp_;
		while (size--) {
			bp_normalized = bp * damp_;
			notch = *in++ - bp_normalized;
			lp += f_ * bp;
			hp = notch - lp;
			bp += f_ * hp;
			*low++ = lp;
			*high++ = hp;
		}
		lp_ = lp;
		bp_ = bp;
	}
	template<FilterMode mode>
	inline void Process(const double* in, double* out, size_t size, size_t decimate) {
		double hp, notch, bp_normalized;
		double lp = lp_;
		double bp = bp_;
		size_t n = decimate - 1;
		while (size--) {
			bp_normalized = bp * damp_;
			notch = *in++ - bp_normalized;
			lp += f_ * bp;
			hp = notch - lp;
			bp += f_ * hp;
			++n;
			if (n == decimate) {
				if (mode == FILTER_MODE_LOW_PASS) {
					*out++ = lp;
				} else if (mode == FILTER_MODE_BAND_PASS) {
					*out++ = bp;
				} else if (mode == FILTER_MODE_BAND_PASS_NORMALIZED) {
					*out++ = bp_normalized;
				} else if (mode == FILTER_MODE_HIGH_PASS) {
					*out++ = hp;
				}
				n = 0;
			}
		}
		lp_ = lp;
		bp_ = bp;
	}
	private:
	double f_;
	double damp_;
	double lp_;
	double bp_;
};
template<typename T, size_t max_delay>
class DelayLine {
	public:
	void Init() {
		Reset();
	}
	void Reset() {
		std::fill(&line_[0], &line_[max_delay], T(0));
		delay_ = 1;
		write_ptr_ = 0;
	}
	inline void set_delay(size_t delay) {
		delay_ = delay;
	}
	inline void Write(const T sample) {
		line_[write_ptr_] = sample;
		write_ptr_ = (write_ptr_ - 1 + max_delay) % max_delay;
	}
	inline const T Allpass(const T sample, size_t delay, const T coefficient) {
		T read = line_[(write_ptr_ + delay) % max_delay];
		T write = sample + coefficient * read;
		Write(write);
		return -write * coefficient + read;
	}
	inline const T WriteRead(const T sample, double delay) {
		Write(sample);
		return Read(delay);
	}
	inline const T Read() const {
		return line_[(write_ptr_ + delay_) % max_delay];
	}
	inline const T Read(size_t delay) const {
		return line_[(write_ptr_ + delay) % max_delay];
	}
	inline const T Read(double delay) const {
		MAKE_INTEGRAL_FRACTIONAL(delay)
		const T a = line_[(write_ptr_ + delay_integral) % max_delay];
		const T b = line_[(write_ptr_ + delay_integral + 1) % max_delay];
		return a + (b - a) * delay_fractional;
	}
	inline const T ReadHermite(double delay) const {
		MAKE_INTEGRAL_FRACTIONAL(delay)
		int32_t t = (write_ptr_ + delay_integral + max_delay);
		const T xm1 = line_[(t - 1) % max_delay];
		const T x0 = line_[(t) % max_delay];
		const T x1 = line_[(t + 1) % max_delay];
		const T x2 = line_[(t + 2) % max_delay];
		const double c = (x1 - xm1) * 0.5;
		const double v = x0 - x1;
		const double w = c + v;
		const double a = w + v + (x2 - x0) * 0.5;
		const double b_neg = w + a;
		const double f = delay_fractional;
		return (((a * f) - b_neg) * f + c) * f + x0;
	}
	private:
	size_t write_ptr_;
	size_t delay_;
	T line_[max_delay];
};
enum CosineOscillatorMode {
	COSINE_OSCILLATOR_APPROXIMATE,
	COSINE_OSCILLATOR_EXACT
};
class CosineOscillator {
	public:
	template<CosineOscillatorMode mode>
	inline void Init(double frequency) {
		if (mode == COSINE_OSCILLATOR_APPROXIMATE) {
			InitApproximate(frequency);
		} else {
			iir_coefficient_ = 2.0 * std::cos(2.0 * kPi * frequency);
			initial_amplitude_ = iir_coefficient_ * 0.25;
		}
		Start();
	}
	inline void InitApproximate(double frequency) {
		double sign = 16.0;
		frequency -= 0.25;
		if (frequency < 0.0) {
			frequency = -frequency;
		} else {
			if (frequency > 0.5) {
				frequency -= 0.5;
			} else {
				sign = -16.0;
			}
		}
		iir_coefficient_ = sign * frequency * (1.0 - 2.0 * frequency);
		initial_amplitude_ = iir_coefficient_ * 0.25;
	}
	inline void Start() {
		y1_ = initial_amplitude_;
		y0_ = 0.5;
	}
	inline double value() const {
		return y1_ + 0.5;
	}
	inline double Next() {
		double temp = y0_;
		y0_ = iir_coefficient_ * y0_ - y1_;
		y1_ = temp;
		return temp + 0.5;
	}
	private:
	double y1_;
	double y0_;
	double iir_coefficient_;
	double initial_amplitude_;
};
class ParameterInterpolator {
	public:
	ParameterInterpolator(double* state, double new_value, size_t size) {
		Init(state, new_value, size);
	}
	ParameterInterpolator(double* state, double new_value, double step) {
		state_ = state;
		value_ = *state;
		increment_ = (new_value - *state) * step;
	}
	~ParameterInterpolator() {
		*state_ = value_;
	}
	inline void Init(double* state, double new_value, size_t size) {
		state_ = state;
		value_ = *state;
		increment_ = (new_value - *state) / static_cast<double>(size);
	}
	inline double Next() {
		value_ += increment_;
		return value_;
	}
	inline double subsample(double t) {
		return value_ + increment_ * t;
	}
	private:
	double* state_;
	double value_;
	double increment_;
};
struct Tables
{
	double lut_sine[5121], lut_4_decades[257], high[256], low[256];
	Tables() { for (int i = 0; i < 5121; ++i) lut_sine[i] = std::sin(kPi * i / 2048); for (int i = 0; i < 257; ++i) lut_4_decades[i] = std::pow(10.0, i / 64.0); for (int i = 0; i < 256; ++i) { high[i] = std::pow(2.0, (i - 128) / 12.0); low[i] = std::pow(2.0, i / 3072.0); } }
};
inline const Tables& tables() { static const Tables t; return t; }
inline double SemitonesToRatio(double semitones)
{
	const double pitch = std::clamp(semitones, -127.99, 127.99) + 128.0; const int i = (int) pitch; const auto& t = tables();
	return t.high[i] * t.low[(int) ((pitch - i) * 256.0)];
}
struct Random { uint32_t state = 0x21; double GetDouble() { state = state * 1664525u + 1013904223u; return state / 4294967296.0; } };
inline constexpr double lut_svf_shift[] {
	0.25, 0.2408119579, 0.2316544611, 0.2225575501, 0.2135502761, 0.2046602549, 0.195913276, 0.1873329789, 0.1789406032, 0.1707548172, 0.1627916233,
	0.1550643347, 0.1475836177, 0.1403575876, 0.1333919506, 0.1266901772, 0.1202537001, 0.1140821254, 0.108173448, 0.1025242668, 0.09712999179,
	0.09198504051, 0.08708302003, 0.0824168936, 0.07797913038, 0.07376183852, 0.06975688172, 0.06595598018, 0.06235079694, 0.05893301078, 0.05569437701,
	0.05262677742, 0.04972226058, 0.04697307381, 0.04437168789, 0.04191081545, 0.03958342416, 0.03738274529, 0.03530227864, 0.03333579426,
	0.03147733169, 0.02972119704, 0.02806195849, 0.02649444041, 0.02501371653, 0.0236151023, 0.02229414676, 0.02104662398, 0.01986852431, 0.0187560455,
	0.01770558386, 0.01671372543, 0.01577723728, 0.01489305906, 0.01405829467, 0.01327020425, 0.01252619642, 0.01182382076, 0.0111607606, 0.01053482614,
	0.009943947824, 0.009386169992, 0.008859644866, 0.008362626781, 0.007893466717, 0.007450607078, 0.007032576744, 0.006637986365, 0.006265523903,
	0.005913950392, 0.005582095932, 0.005268855886, 0.004973187279, 0.004694105394, 0.004430680542, 0.004182035018, 0.003947340207, 0.003725813861,
	0.003516717519, 0.003319354065, 0.003133065427, 0.002957230396, 0.002791262569, 0.002634608406, 0.002486745394, 0.002347180309, 0.002215447582,
	0.002091107747, 0.001973745986, 0.00186297074, 0.001758412418, 0.001659722154, 0.001566570656, 0.001478647104, 0.001395658114, 0.001317326764,
	0.001243391669, 0.001173606108, 0.001107737206, 0.001045565155, 0.0009868824789, 0.0009314933471, 0.0008792129165, 0.0008298667176, 0.0007832900713,
	0.0007393275405, 0.000697832411, 0.0006586662024, 0.0006216982059, 0.0005868050482, 0.00055387028, 0.0005227839874, 0.0004934424252,
	0.0004657476707, 0.0004396072968, 0.0004149340639, 0.0003916456285, 0.0003696642688, 0.0003489166247, 0.0003293334538, 0.0003108493994,
	0.0002934027734, 0.0002769353496, 0.00026139217, 0.0002467213608, 0.00023287396, 0.0002198037532, 0.0002074671201, 0.0001958228884, 0.0001848321967,
	0.0001744583648, 0.0001646667709, 0.0001554247368, 0.0001467014179, 0.000138467701, 0.000130696107, 0.0001233606989, 0.0001164369956,
	0.0001099018897, 0.000103733571, 0.00009791145345, 0.00009241610615, 0.00008722918894, 0.00008233339098, 0.00007771237301, 0.00007335071282,
	0.00006923385378, 0.00006534805627, 0.00006168035179, 0.00005821849973, 0.00005495094649, 0.0000518667869, 0.00004895572788, 0.00004620805405,
	0.00004361459529, 0.00004116669618, 0.00003885618709, 0.0000366753569, 0.0000346169273, 0.00003267402848, 0.00003084017618, 0.00002910925011,
	0.00002747547345, 0.00002593339362, 0.00002447786409, 0.00002310402715, 0.00002180729775, 0.00002058334818, 0.00001942809362, 0.00001833767851,
	0.0000173084637, 0.00001633701428, 0.00001542008813, 0.00001455462508, 0.00001373773675, 0.00001296669683, 0.00001223893206, 0.00001155201359,
	0.00001090364889, 0.0000102916741, 0.000009714046817, 0.000009168839263, 0.000008654231857, 0.000008168507146, 0.000007710044069, 0.000007277312546,
	0.000006868868378, 0.000006483348419, 0.000006119466033, 0.000005776006796, 0.000005451824445, 0.000005145837051, 0.000004857023409,
	0.000004584419632, 0.000004327115929, 0.000004084253574, 0.000003855022035, 0.000003638656274, 0.000003434434189, 0.00000324167421,
	0.000003059733017, 0.000002888003398, 0.000002725912223, 0.000002572918525, 0.000002428511705, 0.000002292209816, 0.000002163557965,
	0.000002042126787, 0.000001927511018, 0.000001819328137, 0.000001717217095, 0.000001620837105, 0.000001529866508, 0.000001444001699,
	0.000001362956111, 0.000001286459263, 0.000001214255852, 0.000001146104908, 0.000001081778982, 0.000001021063394, 9.637555088e-7, 9.096640684e-7,
	8.586085474e-7, 8.104185525e-7, 7.649332542e-7, 7.220008496e-7, 6.814780557e-7, 6.432296314e-7, 6.071279262e-7, 5.730524541e-7, 5.408894912e-7,
	5.105316968e-7, 4.818777544e-7, 4.548320342e-7, 4.293042737e-7, 4.052092763e-7, 3.824666271e-7, 3.610004248e-7, 3.407390278e-7, 3.216148157e-7,
	3.035639631e-7, 2.86526227e-7, 2.704447456e-7, 2.552658484e-7, 2.409388772e-7, 2.274160171e-7, 2.146521368e-7, 2.026046381e-7, 1.912333136e-7,
	1.805002124e-7, 1.703695139e-7, 1.608074078e-7, 1.517819816e-7, 1.432631135e-7, 1.352223728e-7, 1.276329242e-7, 1.204694386e-7 };
inline constexpr double lut_stiffness[] {
	-0.0625, -0.0615234375, -0.060546875, -0.0595703125, -0.05859375, -0.0576171875, -0.056640625, -0.0556640625, -0.0546875, -0.0537109375,
	-0.052734375, -0.0517578125, -0.05078125, -0.0498046875, -0.048828125, -0.0478515625, -0.046875, -0.0458984375, -0.044921875, -0.0439453125,
	-0.04296875, -0.0419921875, -0.041015625, -0.0400390625, -0.0390625, -0.0380859375, -0.037109375, -0.0361328125, -0.03515625, -0.0341796875,
	-0.033203125, -0.0322265625, -0.03125, -0.0302734375, -0.029296875, -0.0283203125, -0.02734375, -0.0263671875, -0.025390625, -0.0244140625,
	-0.0234375, -0.0224609375, -0.021484375, -0.0205078125, -0.01953125, -0.0185546875, -0.017578125, -0.0166015625, -0.015625, -0.0146484375,
	-0.013671875, -0.0126953125, -0.01171875, -0.0107421875, -0.009765625, -0.0087890625, -0.0078125, -0.0068359375, -0.005859375, -0.0048828125,
	-0.00390625, -0.0029296875, -0.001953125, -0.0009765625, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.00006029410294, 0.000367261723, 0.0006835957809,
	0.001009582073, 0.001345515115, 0.001691698412, 0.002048444725, 0.002416076364, 0.002794925468, 0.003185334315, 0.003587655624, 0.004002252878,
	0.00442950065, 0.004869784943, 0.005323503537, 0.00579106635, 0.006272895808, 0.006769427226, 0.007281109202, 0.007808404022, 0.008351788076,
	0.008911752293, 0.00948880258, 0.01008346028, 0.01069626264, 0.01132776331, 0.01197853283, 0.01264915914, 0.01334024813, 0.01405242417,
	0.01478633069, 0.01554263074, 0.01632200761, 0.01712516545, 0.01795282987, 0.01880574864, 0.01968469234, 0.02059045506, 0.02152385512,
	0.02248573583, 0.02347696619, 0.02449844176, 0.0255510854, 0.02663584813, 0.02775370999, 0.02890568094, 0.03009280173, 0.03131614488, 0.03257681565,
	0.03387595299, 0.03521473064, 0.03659435812, 0.03801608189, 0.03948118641, 0.04099099536, 0.04254687278, 0.04415022437, 0.04580249868,
	0.04750518848, 0.0492598321, 0.05106801479, 0.05293137017, 0.05485158172, 0.05683038428, 0.05886956562, 0.06097096806, 0.06313649016, 0.06536808837,
	0.06766777886, 0.07003763933, 0.07247981084, 0.07499649981, 0.07758997998, 0.08026259446, 0.08301675786, 0.08585495846, 0.08877976048,
	0.09179380636, 0.09489981918, 0.09810060511, 0.1013990559, 0.1047981517, 0.1083009634, 0.1119106556, 0.1156304895, 0.119463826, 0.1234141283,
	0.1274849653, 0.1316800149, 0.1360030671, 0.1404580277, 0.1450489216, 0.1497798965, 0.1546552266, 0.1596793166, 0.1648567056, 0.1701920711,
	0.1756902336, 0.1813561603, 0.1871949702, 0.1932119385, 0.1994125013, 0.2058022605, 0.2123869891, 0.2191726361, 0.2261653322, 0.2333713949,
	0.2407973346, 0.2484498605, 0.2563358863, 0.2644625367, 0.2728371538, 0.2814673039, 0.2903607839, 0.2995256288, 0.3089701187, 0.3187027863,
	0.3287324247, 0.3390680953, 0.349719136, 0.3606951697, 0.3720061128, 0.3836621843, 0.395673915, 0.4080521572, 0.420808094, 0.43395325, 0.4474995013,
	0.4614590865, 0.4758446177, 0.4906690914, 0.5059459012, 0.5216888491, 0.5379121581, 0.5546304856, 0.5718589358, 0.5896130741, 0.6079089407,
	0.6267630651, 0.6461924814, 0.6662147434, 0.6868479405, 0.7081107139, 0.7300222738, 0.7526024164, 0.7758715422, 0.7998506739, 0.8245614757,
	0.850026273, 0.8762680723, 0.903310582, 0.931178234, 0.9598962059, 0.9894904431, 1.000000745, 1.000037649, 1.000262504, 1.000964607, 1.002570034,
	1.005639154, 1.01086118, 1.019043988, 1.031097087, 1.048005353, 1.070791059, 1.100461817, 1.137942574, 1.183990632, 1.239094135, 1.303356514,
	1.376372085, 1.457101344, 1.543758274, 1.633725943, 1.723520185, 1.808823654, 1.884612937, 1.945398753, 2, 2 };
inline constexpr double lut_fm_frequency_quantizer[] {
	-12, -12, -12, -11.84, -11.84, -11.84, -11.11, -10.38, -9.65, -8.92, -8.19, -7.46, -6.73, -6, -6, -6, -5.545511612, -5.091023223, -4.636534835,
	-4.182046446, -4.182046446, -4.182046446, -3.659290641, -3.136534835, -2.613779029, -2.091023223, -1.568267417, -1.045511612, -0.5227558058, 0, 0,
	0, 0.16, 0.16, 0.16, 0.89, 1.62, 2.35, 3.08, 3.81, 4.54, 5.27, 6, 6, 6, 6.454488388, 6.908976777, 7.363465165, 7.817953554, 7.817953554,
	7.817953554, 8.285529931, 8.753106309, 9.220682687, 9.688259065, 9.688259065, 9.688259065, 10.2661943, 10.84412953, 11.42206477, 12, 12, 12, 12.16,
	12.16, 12.16, 12.629775, 13.09955001, 13.56932501, 14.03910002, 14.03910002, 14.03910002, 14.90761987, 15.77613972, 16.64465957, 17.51317942,
	17.51317942, 17.51317942, 18, 18, 18, 18.509775, 19.01955001, 19.01955001, 19.01955001, 19.81795355, 19.81795355, 19.81795355, 20.66386428,
	21.509775, 21.509775, 21.509775, 22.13233125, 22.7548875, 23.37744375, 24, 24, 24, 24.509775, 25.01955001, 25.01955001, 25.01955001, 25.4740384,
	25.92852679, 26.38301517, 26.83750356, 26.83750356, 26.83750356, 27.35032035, 27.86313714, 27.86313714, 27.86313714, 28.39735285, 28.93156857,
	29.46578428, 30, 30, 30, 30.75, 31.5, 32.25, 33, 33.75, 34.5, 35.25, 36, 36, 36, 36 };
struct CexModes { int n = 0; double ratio[64] {}, gain[64] {}, decay[64] {}; };   // 0 modi = la formula originale
struct CexMaterial { CexModes m; double buzz = 0; int version = 1; };
struct CexRatios {
	double r[64];
	double geometry;
	int version;
	const CexMaterial* from;
	void Init() { geometry = -1.0; version = 0; from = nullptr; }
	void Update(const CexMaterial& c, double g) {
		if (from == &c && version == c.version && std::fabs(g - geometry) < 0.00005) return;
		from = &c; version = c.version; geometry = g;
		const double x = 1.0 + 0.15 * (2.0 * g - 1.0);
		for (int i = 0; i < c.m.n; ++i) r[i] = std::pow(c.m.ratio[i], x);
	}
};
struct CexBuzz {
	double env, peak, hp;
	void Init() { env = peak = hp = 0.0; }
	double Process(double x, double amount, double sr) {
		const double a = std::fabs(x);
		env = a > env ? a : env * (1.0 - 25.0 / sr);
		peak = env > peak ? env : peak * (1.0 - 0.4 / sr);
		if (env < 1e-7) { hp = 0.0; return x; }
		const double contact = std::tanh(12.0 * (x / env - 0.45));
		const double k = 1.0 - std::exp(-6.2832 * 900.0 / sr);
		hp += k * (contact - hp);
		return x + amount * amount * 6.0 * env * std::sqrt(env / (peak + 1e-9)) * (contact - hp) * 0.5;
	}
};
inline constexpr size_t kMaxBlockSize = 32;
struct Patch {
	double structure;
	double brightness;
	double damping;
	double position;
};
inline constexpr int32_t kNumChords = 11;
struct PerformanceState {
	bool strum;
	bool internal_exciter;
	bool internal_strum;
	bool internal_note;
	double tonic;
	double note;
	double fm;
	int32_t chord;
};
class Follower {
	public:
	void Init(double low, double low_mid, double mid_high) {
		low_mid_filter_.Init();
		mid_high_filter_.Init();
		low_mid_filter_.set_f_q<FREQUENCY_DIRTY>(low_mid, 0.5);
		mid_high_filter_.set_f_q<FREQUENCY_DIRTY>(mid_high, 0.5);
		attack_[0] = low_mid;
		decay_[0] = Sqrt(low_mid * low);
		attack_[1] = Sqrt(low_mid * mid_high);
		decay_[1] = low_mid;
		attack_[2] = Sqrt(mid_high * 0.5);
		decay_[2] = Sqrt(mid_high * low_mid);
		std::fill(&detector_[0], &detector_[3], 0.0);
		centroid_ = 0.0f;
	}
	void Process(
			double sample,
			double* envelope,
			double* centroid) {
		double bands[3] = { 0.0, 0.0, 0.0 };
		bands[2] = mid_high_filter_.Process<FILTER_MODE_HIGH_PASS>(sample);
		bands[1] = low_mid_filter_.Process<FILTER_MODE_HIGH_PASS>(
				mid_high_filter_.lp());
		bands[0] = low_mid_filter_.lp();
		double weighted = 0.0;
		double total = 0.0;
		double frequency = 0.0;
		for (int32_t i = 0; i < 3; ++i) {
			SLOPE(detector_[i], std::fabs(bands[i]), attack_[i], decay_[i]);
			weighted += detector_[i] * frequency;
			total += detector_[i];
			frequency += 0.5;
		}
		double error = weighted / (total + 0.001) - centroid_;
		double coefficient = error > 0.0 ? 0.05 : 0.001;
		centroid_ += error * coefficient;
		*envelope = total;
		*centroid = centroid_;
	}
	private:
	NaiveSvf low_mid_filter_;
	NaiveSvf mid_high_filter_;
	double attack_[3];
	double decay_[3];
	double detector_[3];
	double centroid_;
};
class Limiter {
	public:
	void Init() {
		peak_ = 0.5;
	}
	void Process(
			double* l,
			double* r,
			size_t size,
			double pre_gain) {
		while (size--) {
			double l_pre = *l * pre_gain;
			double r_pre = *r * pre_gain;
			double l_peak = std::fabs(l_pre);
			double r_peak = std::fabs(r_pre);
			double s_peak = std::fabs(r_pre - l_pre);
			double peak = std::max(std::max(l_peak, r_peak), s_peak);
			SLOPE(peak_, peak, 0.05, 0.00002);
			double gain = (peak_ <= 1.0 ? 1.0 : 1.0 / peak_);
			*l++ = SoftLimit(l_pre * gain * 0.8);
			*r++ = SoftLimit(r_pre * gain * 0.8);
		}
	}
	private:
	double peak_;
};
class NoteFilter {
	public:
	enum {
		N = 4
	};
	void Init(
			double sample_rate,
			double time_constant_fast_edge,
			double time_constant_steady_part,
			double edge_recovery_time,
			double edge_avoidance_delay) {
		fast_coefficient_ = 1.0 / (time_constant_fast_edge * sample_rate);
		slow_coefficient_ = 1.0 / (time_constant_steady_part * sample_rate);
		lag_coefficient_ = 1.0 / (edge_recovery_time * sample_rate);
		delayed_stable_note_.Init();
		delayed_stable_note_.set_delay(
				std::min(size_t(15), size_t(edge_avoidance_delay * sample_rate)));
		stable_note_ = note_ = 69.0;
		coefficient_ = fast_coefficient_;
		stable_coefficient_ = slow_coefficient_;
		std::fill(&previous_values_[0], &previous_values_[N], note_);
	}
	inline double Process(double note, bool strum) {
		if (std::fabs(note - note_) > 0.4 || strum) {
			stable_note_ = note_ = note;
			coefficient_ = fast_coefficient_;
			stable_coefficient_ = slow_coefficient_;
			std::fill(&previous_values_[0], &previous_values_[N], note);
		} else {
			double sorted_values[N];
			std::rotate(
					&previous_values_[0],
					&previous_values_[1],
					&previous_values_[N]);
			previous_values_[N - 1] = note;
			std::copy(&previous_values_[0], &previous_values_[N], &sorted_values[0]);
			std::sort(&sorted_values[0], &sorted_values[N]);
			double median = 0.5 * (sorted_values[(N - 1) / 2] + sorted_values[N / 2]);
			note_ += coefficient_ * (median - note_);
			stable_note_ += stable_coefficient_ * (note_ - stable_note_);
			coefficient_ += lag_coefficient_ * (slow_coefficient_ - coefficient_);
			stable_coefficient_ += lag_coefficient_ * \
					(lag_coefficient_ - stable_coefficient_);
			delayed_stable_note_.Write(stable_note_);
		}
		return note_;
	}
	inline double note() const {
		return note_;
	}
	inline double stable_note() const {
		return delayed_stable_note_.Read();
	}
	private:
	double previous_values_[N];
	double note_;
	double stable_note_;
	DelayLine<double, 16> delayed_stable_note_;
	double coefficient_;
	double stable_coefficient_;
	double fast_coefficient_;
	double slow_coefficient_;
	double lag_coefficient_;
};
class Plucker {
	public:
	Random rng_;
	void Init() {
		svf_.Init();
		comb_filter_.Init();
		remaining_samples_ = 0;
		comb_filter_period_ = 0.0;
	}
	void Trigger(double frequency, double cutoff, double position) {
		double ratio = position * 0.9 + 0.05;
		double comb_period = 1.0 / frequency * ratio;
		remaining_samples_ = static_cast<size_t>(comb_period);
		while (comb_period >= 255.0) {
			comb_period *= 0.5;
		}
		comb_filter_period_ = comb_period;
		comb_filter_gain_ = (1.0 - position) * 0.8;
		svf_.set_f_q<FREQUENCY_DIRTY>(std::min(cutoff, 0.499), 1.0);
	}
	void Process(double* out, size_t size) {
		const double comb_gain = comb_filter_gain_;
		const double comb_delay = comb_filter_period_;
		for (size_t i = 0; i < size; ++i) {
			double in = 0.0;
			if (remaining_samples_) {
				in = 2.0 * rng_.GetDouble() - 1.0;
				--remaining_samples_;
			}
			out[i] = in + comb_gain * comb_filter_.Read(comb_delay);
			comb_filter_.Write(out[i]);
		}
		svf_.Process<FILTER_MODE_LOW_PASS>(out, out, size);
	}
	private:
	Svf svf_;
	DelayLine<double, 256> comb_filter_;
	size_t remaining_samples_;
	double comb_filter_period_;
	double comb_filter_gain_;
};
class ZScorer {
	public:
	void Init(double cutoff) {
		coefficient_ = cutoff;
		mean_ = 0.0;
		variance_ = 0.00;
	}
	inline double Normalize(double sample) {
		return Update(sample) / Sqrt(variance_);
	}
	inline bool Test(double sample, double threshold) {
		double value = Update(sample);
		return value > Sqrt(variance_) * threshold;
	}
	inline bool Test(double sample, double threshold, double absolute_threshold) {
		double value = Update(sample);
		return value > Sqrt(variance_) * threshold && value > absolute_threshold;
	}
	private:
	inline double Update(float sample) {
		double centered = sample - mean_;
		mean_ += coefficient_ * centered;
		variance_ += coefficient_ * (centered * centered - variance_);
		return centered;
	}
	double coefficient_;
	double mean_;
	double variance_;
};
class Compressor {
	public:
	void Init(double attack, double decay, double max_gain) {
		attack_ = attack;
		decay_ = decay;
		level_ = 0.0;
		skew_ = 1.0 / max_gain;
	}
	void Process(const double* in, double* out, size_t size) {
		double level = level_;
		while (size--) {
				SLOPE(level, std::abs(*in), attack_, decay_);
				*out++ = *in++ / (skew_ + level);
		}
		level_ = level;
	}
	private:
	double attack_;
	double decay_;
	double level_;
	double skew_;
};
class OnsetDetector {
	public:
	void Init(
			double low,
			double low_mid,
			double mid_high,
			double decimated_sr,
			double ioi_time) {
		double ioi_f = 1.0 / (ioi_time * decimated_sr);
		compressor_.Init(ioi_f * 10.0, ioi_f * 0.05, 40.0);
		low_mid_filter_.Init();
		mid_high_filter_.Init();
		low_mid_filter_.set_f_q<FREQUENCY_DIRTY>(low_mid, 0.5);
		mid_high_filter_.set_f_q<FREQUENCY_DIRTY>(mid_high, 0.5);
		attack_[0] = low_mid;
		decay_[0] = low * 0.25;
		attack_[1] = low_mid;
		decay_[1] = low * 0.25;
		attack_[2] = low_mid;
		decay_[2] = low * 0.25;
		std::fill(&envelope_[0], &envelope_[3], 0.0);
		std::fill(&energy_[0], &energy_[3], 0.0);
		z_df_.Init(ioi_f * 0.05);
		inhibit_time_ = static_cast<int32_t>(ioi_time * decimated_sr);
		inhibit_decay_ = 1.0 / (ioi_time * decimated_sr);
		inhibit_threshold_ = 0.0;
		inhibit_counter_ = 0;
		onset_df_ = 0.0;
	}
	bool Process(const double* samples, size_t size) {
		compressor_.Process(samples, bands_[0], size);
		mid_high_filter_.Split(bands_[0], bands_[1], bands_[2], size);
		low_mid_filter_.Split(bands_[1], bands_[0], bands_[1], size);
		double onset_df = 0.0;
		double total_energy = 0.0;
		for (int32_t i = 0; i < 3; ++i) {
			double* s = bands_[i];
			double energy = 0.0;
			double envelope = envelope_[i];
			size_t increment = 4 >> i;
			for (size_t j = 0; j < size; j += increment) {
				SLOPE(envelope, s[j] * s[j], attack_[i], decay_[i]);
				energy += envelope;
			}
			energy = Sqrt(energy) * double(increment);
			envelope_[i] = envelope;
			double derivative = energy - energy_[i];
			onset_df += derivative + std::fabs(derivative);
			energy_[i] = energy;
			total_energy += energy;
		}
		onset_df_ += 0.05 * (onset_df - onset_df_);
		bool outlier_in_df = z_df_.Test(onset_df_, 1.0, 0.01);
		bool exceeds_energy_threshold = total_energy >= inhibit_threshold_;
		bool not_inhibited = !inhibit_counter_;
		bool has_onset = outlier_in_df && exceeds_energy_threshold && not_inhibited;
		if (has_onset) {
			inhibit_threshold_ = total_energy * 1.5;
			inhibit_counter_ = inhibit_time_;
		} else {
			inhibit_threshold_ -= inhibit_decay_ * inhibit_threshold_;
			if (inhibit_counter_) {
				--inhibit_counter_;
			}
		}
		return has_onset;
	}
	private:
	Compressor compressor_;
	NaiveSvf low_mid_filter_;
	NaiveSvf mid_high_filter_;
	double attack_[3];
	double decay_[3];
	double energy_[3];
	double envelope_[3];
	double onset_df_;
	double bands_[3][64];
	ZScorer z_df_;
	double inhibit_threshold_;
	double inhibit_decay_;
	int32_t inhibit_time_;
	int32_t inhibit_counter_;
};
#define TAIL , -1
enum Format {
	FORMAT_12_BIT,
	FORMAT_16_BIT,
	FORMAT_32_BIT,
	FORMAT_64_BIT
};
enum LFOIndex {
	LFO_1,
	LFO_2
};
template<Format format>
struct DataType { };
template<>
struct DataType<FORMAT_12_BIT> {
	typedef uint16_t T;
	static inline double Decompress(T value) {
		return static_cast<double>(static_cast<int16_t>(value)) / 4096.0;
	}
	static inline T Compress(double value) {
		return static_cast<uint16_t>(
				Clip16(static_cast<int32_t>(value * 4096.0)));
	}
};
template<>
struct DataType<FORMAT_16_BIT> {
	typedef uint16_t T;
	static inline double Decompress(T value) {
		return static_cast<double>(static_cast<int16_t>(value)) / 32768.0;
	}
	static inline T Compress(double value) {
		return static_cast<uint16_t>(
				Clip16(static_cast<int32_t>(value * 32768.0)));
	}
};
template<>
struct DataType<FORMAT_32_BIT> {
	typedef double T;
	static inline double Decompress(T value) {
		return value;;
	}
	static inline T Compress(double value) {
		return value;
	}
};
template<
		size_t size,
		Format format = FORMAT_12_BIT>
class FxEngine {
	public:
	typedef typename DataType<format>::T T;
	void Init(T* buffer) {
		buffer_ = buffer;
		Clear();
	}
	void Clear() {
		std::fill(&buffer_[0], &buffer_[size], 0);
		write_ptr_ = 0;
	}
	struct Empty { };
	template<int32_t l, typename T = Empty>
	struct Reserve {
		typedef T Tail;
		enum {
			length = l
		};
	};
	template<typename Memory, int32_t index>
	struct DelayLine {
		enum {
			length = DelayLine<typename Memory::Tail, index - 1>::length,
			base = DelayLine<Memory, index - 1>::base + DelayLine<Memory, index - 1>::length + 1
		};
	};
	template<typename Memory>
	struct DelayLine<Memory, 0> {
		enum {
			length = Memory::length,
			base = 0
		};
	};
	class Context {
		friend class FxEngine;
		public:
		inline void Load(double value) {
			accumulator_ = value;
		}
		inline void Read(double value, double scale) {
			accumulator_ += value * scale;
		}
		inline void Read(double value) {
			accumulator_ += value;
		}
		inline void Write(double& value) {
			value = accumulator_;
		}
		inline void Write(double& value, double scale) {
			value = accumulator_;
			accumulator_ *= scale;
		}
		template<typename D>
		inline void Write(D& d, int32_t offset, double scale) {
			T w = DataType<format>::Compress(accumulator_);
			if (offset == -1) {
				buffer_[(write_ptr_ + D::base + D::length - 1) & MASK] = w;
			} else {
				buffer_[(write_ptr_ + D::base + offset) & MASK] = w;
			}
			accumulator_ *= scale;
		}
		template<typename D>
		inline void Write(D& d, double scale) {
			Write(d, 0, scale);
		}
		template<typename D>
		inline void WriteAllPass(D& d, int32_t offset, double scale) {
			Write(d, offset, scale);
			accumulator_ += previous_read_;
		}
		template<typename D>
		inline void WriteAllPass(D& d, double scale) {
			WriteAllPass(d, 0, scale);
		}
		template<typename D>
		inline void Read(D& d, int32_t offset, double scale) {
			T r;
			if (offset == -1) {
				r = buffer_[(write_ptr_ + D::base + D::length - 1) & MASK];
			} else {
				r = buffer_[(write_ptr_ + D::base + offset) & MASK];
			}
			double r_f = DataType<format>::Decompress(r);
			previous_read_ = r_f;
			accumulator_ += r_f * scale;
		}
		template<typename D>
		inline void Read(D& d, double scale) {
			Read(d, 0, scale);
		}
		inline void Lp(double& state, double coefficient) {
			state += coefficient * (accumulator_ - state);
			accumulator_ = state;
		}
		inline void Hp(double& state, double coefficient) {
			state += coefficient * (accumulator_ - state);
			accumulator_ -= state;
		}
		template<typename D>
		inline void Interpolate(D& d, double offset, double scale) {
			MAKE_INTEGRAL_FRACTIONAL(offset);
			double a = DataType<format>::Decompress(
					buffer_[(write_ptr_ + offset_integral + D::base) & MASK]);
			double b = DataType<format>::Decompress(
					buffer_[(write_ptr_ + offset_integral + D::base + 1) & MASK]);
			double x = a + (b - a) * offset_fractional;
			previous_read_ = x;
			accumulator_ += x * scale;
		}
		template<typename D>
		inline void Interpolate(
				D& d, double offset, LFOIndex index, double amplitude, double scale) {
			offset += amplitude * lfo_value_[index];
			MAKE_INTEGRAL_FRACTIONAL(offset);
			double a = DataType<format>::Decompress(
					buffer_[(write_ptr_ + offset_integral + D::base) & MASK]);
			double b = DataType<format>::Decompress(
					buffer_[(write_ptr_ + offset_integral + D::base + 1) & MASK]);
			double x = a + (b - a) * offset_fractional;
			previous_read_ = x;
			accumulator_ += x * scale;
		}
		private:
		double accumulator_;
		double previous_read_;
		double lfo_value_[2];
		T* buffer_;
		int32_t write_ptr_;
	};
	inline void SetLFOFrequency(LFOIndex index, double frequency) {
		lfo_[index].template Init<COSINE_OSCILLATOR_APPROXIMATE>(frequency * 32.0);
	}
	inline void Start(Context* c) {
		--write_ptr_;
		if (write_ptr_ < 0) {
			write_ptr_ += size;
		}
		c->accumulator_ = 0.0;
		c->previous_read_ = 0.0;
		c->buffer_ = buffer_;
		c->write_ptr_ = write_ptr_;
		if ((write_ptr_ & 31) == 0) {
			c->lfo_value_[0] = lfo_[0].Next();
			c->lfo_value_[1] = lfo_[1].Next();
		} else {
			c->lfo_value_[0] = lfo_[0].value();
			c->lfo_value_[1] = lfo_[1].value();
		}
	}
	private:
	enum {
		MASK = size - 1
	};
	int32_t write_ptr_;
	T* buffer_;
	CosineOscillator lfo_[2];
};
class Reverb {
	public:
	void Init(uint16_t* buffer) {
		engine_.Init(buffer);
		engine_.SetLFOFrequency(LFO_1, 0.5 / 48000.0);
		engine_.SetLFOFrequency(LFO_2, 0.3 / 48000.0);
		lp_ = 0.7;
		diffusion_ = 0.625;
	}
	void Process(double* left, double* right, size_t size) {
		typedef E::Reserve<150,
			E::Reserve<214,
			E::Reserve<319,
			E::Reserve<527,
			E::Reserve<2182,
			E::Reserve<2690,
			E::Reserve<4501,
			E::Reserve<2525,
			E::Reserve<2197,
			E::Reserve<6312> > > > > > > > > > Memory;
		E::DelayLine<Memory, 0> ap1;
		E::DelayLine<Memory, 1> ap2;
		E::DelayLine<Memory, 2> ap3;
		E::DelayLine<Memory, 3> ap4;
		E::DelayLine<Memory, 4> dap1a;
		E::DelayLine<Memory, 5> dap1b;
		E::DelayLine<Memory, 6> del1;
		E::DelayLine<Memory, 7> dap2a;
		E::DelayLine<Memory, 8> dap2b;
		E::DelayLine<Memory, 9> del2;
		E::Context c;
		const double kap = diffusion_;
		const double klp = lp_;
		const double krt = reverb_time_;
		const double amount = amount_;
		const double gain = input_gain_;
		double lp_1 = lp_decay_1_;
		double lp_2 = lp_decay_2_;
		while (size--) {
			double wet;
			double apout = 0.0;
			engine_.Start(&c);
			c.Read(*left + *right, gain);
			c.Read(ap1 TAIL, kap);
			c.WriteAllPass(ap1, -kap);
			c.Read(ap2 TAIL, kap);
			c.WriteAllPass(ap2, -kap);
			c.Read(ap3 TAIL, kap);
			c.WriteAllPass(ap3, -kap);
			c.Read(ap4 TAIL, kap);
			c.WriteAllPass(ap4, -kap);
			c.Write(apout);
			c.Load(apout);
			c.Interpolate(del2, 6261.0, LFO_2, 50.0, krt);
			c.Lp(lp_1, klp);
			c.Read(dap1a TAIL, -kap);
			c.WriteAllPass(dap1a, kap);
			c.Read(dap1b TAIL, kap);
			c.WriteAllPass(dap1b, -kap);
			c.Write(del1, 2.0);
			c.Write(wet, 0.0);
			*left += (wet - *left) * amount;
			c.Load(apout);
			c.Interpolate(del1, 4460.0, LFO_1, 40.0, krt);
			c.Lp(lp_2, klp);
			c.Read(dap2a TAIL, kap);
			c.WriteAllPass(dap2a, -kap);
			c.Read(dap2b TAIL, -kap);
			c.WriteAllPass(dap2b, kap);
			c.Write(del2, 2.0);
			c.Write(wet, 0.0);
			*right += (wet - *right) * amount;
			++left;
			++right;
		}
		lp_decay_1_ = lp_1;
		lp_decay_2_ = lp_2;
	}
	inline void set_amount(double amount) {
		amount_ = amount;
	}
	inline void set_input_gain(double input_gain) {
		input_gain_ = input_gain;
	}
	inline void set_time(double reverb_time) {
		reverb_time_ = reverb_time;
	}
	inline void set_diffusion(double diffusion) {
		diffusion_ = diffusion;
	}
	inline void set_lp(double lp) {
		lp_ = lp;
	}
	inline void Clear() {
		engine_.Clear();
	}
	private:
	typedef FxEngine<32768, FORMAT_16_BIT> E;
	E engine_;
	double amount_;
	double input_gain_;
	double reverb_time_;
	double diffusion_;
	double lp_;
	double lp_decay_1_;
	double lp_decay_2_;
};
class Chorus {
	public:
	void Init(uint16_t* buffer) {
		engine_.Init(buffer);
		phase_1_ = 0;
		phase_2_ = 0;
	}
	void Process(double* left, double* right, size_t size) {
		typedef E::Reserve<2047> Memory;
		E::DelayLine<Memory, 0> line;
		E::Context c;
		while (size--) {
			engine_.Start(&c);
			double dry_amount = 1.0 - amount_ * 0.5;
			phase_1_ += 4.17e-06;
			if (phase_1_ >= 1.0) {
				phase_1_ -= 1.0f;
			}
			phase_2_ += 5.417e-06;
			if (phase_2_ >= 1.0) {
				phase_2_ -= 1.0;
			}
			double sin_1 = Interpolate(tables().lut_sine, phase_1_, 4096.0);
			double cos_1 = Interpolate(tables().lut_sine, phase_1_ + 0.25, 4096.0);
			double sin_2 = Interpolate(tables().lut_sine, phase_2_, 4096.0);
			double cos_2 = Interpolate(tables().lut_sine, phase_2_ + 0.25, 4096.0);
			double wet;
			c.Read(*left, 0.5);
			c.Read(*right, 0.5);
			c.Write(line, 0.0);
			c.Interpolate(line, sin_1 * depth_ + 1200, 0.5);
			c.Interpolate(line, sin_2 * depth_ + 800, 0.5);
			c.Write(wet, 0.0);
			*left = wet * amount_ + *left * dry_amount;
			c.Interpolate(line, cos_1 * depth_ + 800 + cos_2 * 0, 0.5);
			c.Interpolate(line, cos_2 * depth_ + 1200, 0.5);
			c.Write(wet, 0.0);
			*right = wet * amount_ + *right * dry_amount;
			left++;
			right++;
		}
	}
	inline void set_amount(double amount) {
		amount_ = amount;
	}
	inline void set_depth(double depth) {
		depth_ = depth * 384.0;
	}
	private:
	typedef FxEngine<2048, FORMAT_16_BIT> E;
	E engine_;
	double amount_;
	double depth_;
	double phase_1_;
	double phase_2_;
};
class Ensemble {
	public:
	void Init(uint16_t* buffer) {
		engine_.Init(buffer);
		phase_1_ = 0;
		phase_2_ = 0;
	}
	void Process(double* left, double* right, size_t size) {
		typedef E::Reserve<2047, E::Reserve<2047> > Memory;
		E::DelayLine<Memory, 0> line_l;
		E::DelayLine<Memory, 1> line_r;
		E::Context c;
		while (size--) {
			engine_.Start(&c);
			double dry_amount = 1.0 - amount_ * 0.5;
			phase_1_ += 1.57e-05f;
			if (phase_1_ >= 1.0f) {
				phase_1_ -= 1.0f;
			}
			phase_2_ += 1.37e-04f;
			if (phase_2_ >= 1.0f) {
				phase_2_ -= 1.0f;
			}
			int32_t phi_1 = (phase_1_ * 4096.0);
			double slow_0 = tables().lut_sine[phi_1 & 4095];
			double slow_120 = tables().lut_sine[(phi_1 + 1365) & 4095];
			double slow_240 = tables().lut_sine[(phi_1 + 2730) & 4095];
			int32_t phi_2 = (phase_2_ * 4096.0);
			double fast_0 = tables().lut_sine[phi_2 & 4095];
			double fast_120 = tables().lut_sine[(phi_2 + 1365) & 4095];
			double fast_240 = tables().lut_sine[(phi_2 + 2730) & 4095];
			double a = depth_ * 1.0;
			double b = depth_ * 0.1;
			double mod_1 = slow_0 * a + fast_0 * b;
			double mod_2 = slow_120 * a + fast_120 * b;
			double mod_3 = slow_240 * a + fast_240 * b;
			double wet = 0.0;
			c.Read(*left, 1.0);
			c.Write(line_l, 0.0);
			c.Read(*right, 1.0);
			c.Write(line_r, 0.0);
			c.Interpolate(line_l, mod_1 + 1024, 0.33);
			c.Interpolate(line_l, mod_2 + 1024, 0.33);
			c.Interpolate(line_r, mod_3 + 1024, 0.33);
			c.Write(wet, 0.0);
			*left = wet * amount_ + *left * dry_amount;
			c.Interpolate(line_r, mod_1 + 1024, 0.33);
			c.Interpolate(line_r, mod_2 + 1024, 0.33);
			c.Interpolate(line_l, mod_3 + 1024, 0.33);
			c.Write(wet, 0.0);
			*right = wet * amount_ + *right * dry_amount;
			left++;
			right++;
		}
	}
	inline void set_amount(double amount) {
		amount_ = amount;
	}
	inline void set_depth(double depth) {
		depth_ = depth * 128.0f;
	}
	private:
	typedef FxEngine<4096, FORMAT_16_BIT> E;
	E engine_;
	double amount_;
	double depth_;
	double phase_1_;
	double phase_2_;
};
inline constexpr int32_t kMaxModes = 64;
class Resonator {
	public:
	double level(int i) const { return f_[i].swing() * weight_[i]; }
	void Init(double sr);
	void set_material(const CexMaterial* m) { material_ = m; }
	void Process(
			const double* in,
			double* out,
			double* aux,
			size_t size);
	inline void set_frequency(double frequency) {
		frequency_ = frequency;
	}
	inline void set_structure(double structure) {
		structure_ = structure;
	}
	inline void set_brightness(double brightness) {
		brightness_ = brightness;
	}
	inline void set_damping(double damping) {
		damping_ = damping;
	}
	inline void set_position(double position) {
		position_ = position;
	}
	inline void set_resolution(int32_t resolution) {
		resolution -= resolution & 1;
		resolution_ = std::min(resolution, kMaxModes);
	}
	private:
	int32_t ComputeFilters();
	int32_t ComputeMaterial(const CexMaterial& c);
	double sr_;
	const CexMaterial* material_;
	CexRatios ratios_;
	CexBuzz buzz_[2];
	double weight_[kMaxModes];
	double frequency_;
	double structure_;
	double brightness_;
	double position_;
	double previous_position_;
	double damping_;
	int32_t resolution_;
	Svf f_[kMaxModes];
};
inline void Resonator::Init(double sr) {
	sr_ = sr;
	for (int32_t i = 0; i < kMaxModes; ++i) {
		f_[i].Init();
	}
	set_frequency(220.0 / sr_);
	set_structure(0.25);
	set_brightness(0.5);
	set_damping(0.3);
	set_position(0.999);
	set_resolution(kMaxModes);
		previous_position_ = 0.0;
	ratios_.Init();
	buzz_[0].Init(); buzz_[1].Init();
	std::fill(&weight_[0], &weight_[kMaxModes], 1.0);
}
inline int32_t Resonator::ComputeMaterial(const CexMaterial& c) {
	ratios_.Update(c, structure_);
	double q = 500.0 * Interpolate(tables().lut_4_decades, damping_, 256.0);
	double q_loss = brightness_ * (2.0 - brightness_) * 0.85 + 0.15;
	int32_t num_modes = 0;
	for (int32_t i = 0; i < std::min(c.m.n, resolution_); ++i) {
		double partial_frequency = frequency_ * ratios_.r[i];
		if (partial_frequency >= 0.45) break;
		num_modes = i + 1;
		f_[i].set_f_q<FREQUENCY_FAST>(
				partial_frequency, 1.0 + partial_frequency * std::min(q * c.m.decay[i], 3000000.0));
		weight_[i] = c.m.gain[i] / ratios_.r[i];
		q_loss += 0.075 * (1.0 - q_loss);
		q *= q_loss;
	}
	if (num_modes & 1) {
		f_[num_modes].Init();
		f_[num_modes].set_f_q<FREQUENCY_FAST>(0.01, 1.0);
		weight_[num_modes++] = 0.0;
	}
	return num_modes;
}
inline int32_t Resonator::ComputeFilters() {
	double stiffness = Interpolate(lut_stiffness, structure_, 256.0);
	double harmonic = frequency_;
	double stretch_factor = 1.0;
	double q = 500.0 * Interpolate(
			tables().lut_4_decades,
			damping_,
			256.0);
	double brightness_attenuation = 1.0 - structure_;
	brightness_attenuation *= brightness_attenuation;
	brightness_attenuation *= brightness_attenuation;
	brightness_attenuation *= brightness_attenuation;
	double brightness = brightness_ * (1.0 - 0.2 * brightness_attenuation);
	double q_loss = brightness * (2.0 - brightness) * 0.85 + 0.15;
	double q_loss_damping_rate = structure_ * (2.0 - structure_) * 0.1;
	int32_t num_modes = 0;
	for (int32_t i = 0; i < std::min(kMaxModes, resolution_); ++i) {
		double partial_frequency = harmonic * stretch_factor;
		if (partial_frequency >= 0.49) {
			partial_frequency = 0.49;
		} else {
			num_modes = i + 1;
		}
		f_[i].set_f_q<FREQUENCY_FAST>(
				partial_frequency,
				1.0 + partial_frequency * q);
		stretch_factor += stiffness;
		if (stiffness < 0.0) {
			stiffness *= 0.93;
		} else {
			stiffness *= 0.9;
		}
		q_loss += q_loss_damping_rate * (1.0 - q_loss);
		harmonic += frequency_;
		q *= q_loss;
	}
	return num_modes;
}
inline void Resonator::Process(const double* in, double* out, double* aux, size_t size) {
	const CexMaterial* material = material_;
	const bool on = material && material->m.n > 0;
	if (!on && ratios_.from) {
		ratios_.Init();
		buzz_[0].Init(); buzz_[1].Init();
		std::fill(&weight_[0], &weight_[kMaxModes], 1.0);
	}
	const double buzz = on ? material->buzz : 0.0;
	int32_t num_modes = on ? ComputeMaterial(*material) : ComputeFilters();
	ParameterInterpolator position(&previous_position_, position_, size);
	while (size--) {
		CosineOscillator amplitudes;
			double freq = position.Next();
		amplitudes.Init<COSINE_OSCILLATOR_APPROXIMATE>(freq);
		double input = *in++ * 0.125;
		double odd = 0.0;
		double even = 0.0;
		amplitudes.Start();
		for (int32_t i = 0; i < num_modes;) {
			odd += amplitudes.Next() * weight_[i] * f_[i].Process<FILTER_MODE_BAND_PASS>(input);
			++i;
			even += amplitudes.Next() * weight_[i] * f_[i].Process<FILTER_MODE_BAND_PASS>(input);
			++i;
		}
		if (buzz > 0.0) {
			odd = buzz_[0].Process(odd, buzz, sr_);
			even = buzz_[1].Process(even, buzz, sr_);
		}
		*out++ = odd;
		*aux++ = even;
	}
}
inline constexpr size_t kDelayLineSize = 2048;
class DampingFilter {
	public:
	void Init() {
		x_ = 0.0;
		x__ = 0.0;
		brightness_ = 0.0;
		brightness_increment_ = 0.0;
		damping_ = 0.0;
		damping_increment_ = 0.0;
	}
	inline void Configure(double damping, double brightness, size_t size) {
		if (!size) {
			damping_ = damping;
			brightness_ = brightness;
			damping_increment_ = 0.0;
			brightness_increment_ = 0.0;
		} else {
			double step = 1.0 / static_cast<double>(size);
			damping_increment_ = (damping - damping_) * step;
			brightness_increment_ = (brightness - brightness_) * step;
		}
	}
	inline double Process(double x) {
		double h0 = (1.0 + brightness_) * 0.5f;
		double h1 = (1.0 - brightness_) * 0.25f;
		double y = damping_ * (h0 * x_ + h1 * (x + x__));
		x__ = x_;
		x_ = x;
		brightness_ += brightness_increment_;
		damping_ += damping_increment_;
		return y;
	}
	private:
	double x_;
	double x__;
	double brightness_;
	double brightness_increment_;
	double damping_;
	double damping_increment_;
};
typedef DelayLine<double, kDelayLineSize> StringDelayLine;
typedef DelayLine<double, kDelayLineSize / 2> StiffnessDelayLine;
class String {
	public:
	double now() const { return out_sample_[0]; }
	Random rng_;
	void Init(bool enable_dispersion, double sr);
	void Process(const double* in, double* out, double* aux, size_t size);
	inline void set_frequency(double frequency) {
		frequency_ = frequency;
	}
	inline void set_frequency(double frequency, double coefficient) {
		frequency_ += coefficient * (frequency - frequency_);
	}
	inline void set_dispersion(double dispersion) {
		dispersion_ = dispersion;
	}
	inline void set_brightness(double brightness) {
		brightness_ = brightness;
	}
	inline void set_damping(double damping) {
		damping_ = damping;
	}
	inline void set_position(double position) {
		position_ = position;
	}
	inline StringDelayLine* mutable_string() { return &string_; }
	private:
	template<bool enable_dispersion>
	void ProcessInternal(const double* in, double* out, double* aux, size_t size);
	double frequency_;
	double dispersion_;
	double brightness_;
	double damping_;
	double position_;
	double delay_;
	double clamped_position_;
	double previous_dispersion_;
	double previous_damping_compensation_;
	bool enable_dispersion_;
	bool enable_iir_damping_;
	double dispersion_noise_;
	double sr_;
	double src_phase_;
	double out_sample_[2];
	double aux_sample_[2];
	double curved_bridge_;
	StringDelayLine string_;
	StiffnessDelayLine stretch_;
	DampingFilter fir_damping_filter_;
	Svf iir_damping_filter_;
	DCBlocker dc_blocker_;
};
inline void String::Init(bool enable_dispersion, double sr) {
	sr_ = sr;
	enable_dispersion_ = enable_dispersion;
	string_.Init();
	stretch_.Init();
	fir_damping_filter_.Init();
	iir_damping_filter_.Init();
	set_frequency(220.0 / sr_);
	set_dispersion(0.25);
	set_brightness(0.5);
	set_damping(0.3);
	set_position(0.8);
	delay_ = 1.0 / frequency_;
	clamped_position_ = 0.0;
	previous_dispersion_ = 0.0;
	dispersion_noise_ = 0.0;
	curved_bridge_ = 0.0;
	previous_damping_compensation_ = 0.0;
	out_sample_[0] = out_sample_[1] = 0.0;
	aux_sample_[0] = aux_sample_[1] = 0.0;
	dc_blocker_.Init(1.0 - 20.0 / sr_);
}
template<bool enable_dispersion>
inline void String::ProcessInternal(
		const double* in,
		double* out,
		double* aux,
		size_t size) {
	double delay = 1.0 / frequency_;
	delay = std::clamp(delay, 4.0, kDelayLineSize - 4.0);
	double src_ratio = delay * frequency_;
	if (src_ratio >= 0.9999) {
		src_phase_ = 1.0;
		src_ratio = 1.0;
	}
	double clamped_position = 0.5 - 0.98 * std::abs(position_ - 0.5);
	ParameterInterpolator delay_modulation(
			&delay_, delay, size);
	ParameterInterpolator position_modulation(
			&clamped_position_, clamped_position, size);
	ParameterInterpolator dispersion_modulation(
			&previous_dispersion_, dispersion_, size);
	double lf_damping = damping_ * (2.0 - damping_);
	double rt60 = 0.07 * SemitonesToRatio(lf_damping * 96.0) * sr_;
	double rt60_base_2_12 = std::max(-120.0 * delay / src_ratio / rt60, -127.0);
	double damping_coefficient = SemitonesToRatio(rt60_base_2_12);
	double brightness = brightness_ * brightness_;
	double noise_filter = SemitonesToRatio((brightness_ - 1.0) * 48.0);
	double damping_cutoff = std::min(
			24.0 + damping_ * damping_ * 48.0 + brightness_ * brightness_ * 24.0,
			84.0);
	double damping_f = std::min(frequency_ * SemitonesToRatio(damping_cutoff), 0.499);
	if (damping_ >= 0.95) {
		double to_infinite = 20.0 * (damping_ - 0.95);
		damping_coefficient += to_infinite * (1.0 - damping_coefficient);
		brightness += to_infinite * (1.0 - brightness);
		damping_f += to_infinite * (0.4999 - damping_f);
		damping_cutoff += to_infinite * (128.0 - damping_cutoff);
	}
	fir_damping_filter_.Configure(damping_coefficient, brightness, size);
	iir_damping_filter_.set_f_q<FREQUENCY_ACCURATE>(damping_f, 0.5);
	ParameterInterpolator damping_compensation_modulation(
			&previous_damping_compensation_,
			1.0 - Interpolate(lut_svf_shift, damping_cutoff, 1.0),
			size);
	while (size--) {
		src_phase_ += src_ratio;
		if (src_phase_ > 1.0) {
			src_phase_ -= 1.0;
			double delay = delay_modulation.Next();
			double comb_delay = delay * position_modulation.Next();
			delay *= damping_compensation_modulation.Next();
			delay -= 1.0;
			double s = 0.0;
			if (enable_dispersion) {
				double noise = 2.0 * rng_.GetDouble() - 1.0;
				noise *= 1.0 / (0.2 + noise_filter);
				dispersion_noise_ += noise_filter * (noise - dispersion_noise_);
				double dispersion = dispersion_modulation.Next();
				double stretch_point = dispersion <= 0.0
						? 0.0
						: dispersion * (2.0 - dispersion) * 0.475;
				double noise_amount = dispersion > 0.75
						? 4.0 * (dispersion - 0.75)
						: 0.0;
				double bridge_curving = dispersion < 0.0
						? -dispersion
						: 0.0;
				noise_amount = noise_amount * noise_amount * 0.025;
				double ac_blocking_amount = bridge_curving;
				bridge_curving = bridge_curving * bridge_curving * 0.01;
				double ap_gain = -0.618 * dispersion / (0.15 + std::abs(dispersion));
				double delay_fm = 1.0;
				delay_fm += dispersion_noise_ * noise_amount;
				delay_fm -= curved_bridge_ * bridge_curving;
				delay *= delay_fm;
				double ap_delay = delay * stretch_point;
				double main_delay = delay - ap_delay;
				if (ap_delay >= 4.0 && main_delay >= 4.0) {
					s = string_.ReadHermite(main_delay);
					s = stretch_.Allpass(s, ap_delay, ap_gain);
				} else {
					s = string_.ReadHermite(delay);
				}
				double s_ac = s;
				dc_blocker_.Process(&s_ac, 1);
				s += ac_blocking_amount * (s_ac - s);
				double value = std::abs(s) - 0.025;
				double sign = s > 0.0 ? 1.0 : -1.5;
				curved_bridge_ = (std::abs(value) + value) * sign;
			} else {
				s = string_.ReadHermite(delay);
			}
			s += *in;
			s = fir_damping_filter_.Process(s);
			s = iir_damping_filter_.Process<FILTER_MODE_LOW_PASS>(s);
				string_.Write(s);
			out_sample_[1] = out_sample_[0];
			aux_sample_[1] = aux_sample_[0];
			out_sample_[0] = s;
			aux_sample_[0] = string_.Read(comb_delay);
		}
		*out++ += Crossfade(out_sample_[1], out_sample_[0], src_phase_);
		*aux++ += Crossfade(aux_sample_[1], aux_sample_[0], src_phase_);
		in++;
	}
}
inline void String::Process(const double* in, double* out, double* aux, size_t size) {
	if (enable_dispersion_) {
		ProcessInternal<true>(in, out, aux, size);
	} else {
		ProcessInternal<false>(in, out, aux, size);
	}
}
class FMVoice {
	public:
	double level() const { return gain_; }
	void Init(double sr);
	void Process(
			const double* in,
			double* out,
			double* aux,
			size_t size);
	inline void set_frequency(double frequency) {
		carrier_frequency_ = frequency;
	}
	inline void set_ratio(double ratio) {
		ratio_ = ratio;
	}
	inline void set_brightness(double brightness) {
		brightness_ = brightness;
	}
	inline void set_damping(double damping) {
		damping_ = damping;
	}
	inline void set_position(double position) {
		position_ = position;
	}
	inline void set_feedback_amount(double feedback_amount) {
		feedback_amount_ = feedback_amount;
	}
	inline void TriggerInternalEnvelope() {
		amplitude_envelope_ = 1.0;
		brightness_envelope_ = 1.0;
	}
	inline double SineFm(uint32_t phase, double fm) const {
		phase += (static_cast<uint32_t>((fm + 4.0) * 536870912.0)) << 3;
		uint32_t integral = phase >> 20;
		double fractional = static_cast<double>(phase << 12) / 4294967296.0;
		double a = tables().lut_sine[integral];
		double b = tables().lut_sine[integral + 1];
		return a + (b - a) * fractional;
	}
	private:
	double sr_;
	double carrier_frequency_;
	double ratio_;
	double brightness_;
	double damping_;
	double position_;
	double feedback_amount_;
	double previous_carrier_frequency_;
	double previous_modulator_frequency_;
	double previous_brightness_;
	double previous_damping_;
	double previous_feedback_amount_;
	double amplitude_envelope_;
	double brightness_envelope_;
	double gain_;
	double fm_amount_;
	uint32_t carrier_phase_;
	uint32_t modulator_phase_;
	double previous_sample_;
	Follower follower_;
};
inline void FMVoice::Init(double sr) {
	sr_ = sr;
	set_frequency(220.0 / sr_);
	set_ratio(0.5);
	set_brightness(0.5);
	set_damping(0.5);
	set_position(0.5);
	set_feedback_amount(0.0);
	previous_carrier_frequency_ = carrier_frequency_;
	previous_modulator_frequency_ = carrier_frequency_;
	previous_brightness_ = brightness_;
	previous_damping_ = damping_;
	previous_feedback_amount_ = feedback_amount_;
	amplitude_envelope_ = 0.0;
	brightness_envelope_ = 0.0;
	carrier_phase_ = 0;
	modulator_phase_ = 0;
	gain_ = 0.0;
	fm_amount_ = 0.0;
	follower_.Init(
			8.0 / sr_,
			160.0 / sr_,
			1600.0 / sr_);
}
inline void FMVoice::Process(const double* in, double* out, double* aux, size_t size) {
	double envelope_amount = damping_ < 0.9 ? 1.0 : (1.0 - damping_) * 10.0;
	double amplitude_rt60 = 0.1 * SemitonesToRatio(damping_ * 96.0) * sr_;
	double amplitude_decay = 1.0 - std::pow(0.001, 1.0 / amplitude_rt60);
	double brightness_rt60 = 0.1 * SemitonesToRatio(damping_ * 84.0) * sr_;
	double brightness_decay = 1.0 - std::pow(0.001, 1.0 / brightness_rt60);
	double ratio = Interpolate(lut_fm_frequency_quantizer, ratio_, 128.0);
	double modulator_frequency = carrier_frequency_ * SemitonesToRatio(ratio);
	if (modulator_frequency > 0.5) {
		modulator_frequency = 0.5;
	}
	double feedback = (feedback_amount_ - 0.5) * 2.0;
	ParameterInterpolator carrier_increment(
			&previous_carrier_frequency_, carrier_frequency_, size);
	ParameterInterpolator modulator_increment(
			&previous_modulator_frequency_, modulator_frequency, size);
	ParameterInterpolator brightness(
			&previous_brightness_, brightness_, size);
	ParameterInterpolator feedback_amount(
			&previous_feedback_amount_, feedback, size);
	uint32_t carrier_phase = carrier_phase_;
	uint32_t modulator_phase = modulator_phase_;
	double previous_sample = previous_sample_;
	while (size--) {
		double amplitude_envelope, brightness_envelope;
		follower_.Process(
				*in++,
				&amplitude_envelope,
				&brightness_envelope);
		brightness_envelope *= 2.0 * amplitude_envelope * (2.0 - amplitude_envelope);
		SLOPE(amplitude_envelope_, amplitude_envelope, 0.05, amplitude_decay);
		SLOPE(brightness_envelope_, brightness_envelope, 0.01, brightness_decay);
		double brightness_value = brightness.Next();
		brightness_value *= brightness_value;
		double fm_amount_min = brightness_value < 0.5
				? 0.0
				: brightness_value * 2.0 - 1.0;
		double fm_amount_max = brightness_value < 0.5
				? 2.0 * brightness_value
				: 1.0;
		double fm_envelope = 0.5 + envelope_amount * (brightness_envelope_ - 0.5);
		double fm_amount = std::clamp((fm_amount_min + fm_amount_max * fm_envelope) * 2.0, 0.0, 4.0);   // con ingressi oltre 1 cresceva fino a rompersi
		SLEW(fm_amount_, fm_amount, 0.005 + fm_amount_max * 0.015);
		double phase_feedback = feedback < 0.0 ? 0.5 * feedback * feedback : 0.0;
		modulator_phase += static_cast<uint32_t>(4294967296.0 * \
			modulator_increment.Next() * (1.0 + previous_sample * phase_feedback));
		carrier_phase += static_cast<uint32_t>(4294967296.0 * \
				carrier_increment.Next());
		double feedback = feedback_amount.Next();
		double modulator_fb = feedback > 0.0 ? 0.25 * feedback * feedback : 0.0;
		double modulator = SineFm(modulator_phase, modulator_fb * previous_sample);
		double carrier = SineFm(carrier_phase, fm_amount_ * modulator);
		ONE_POLE(previous_sample, carrier, 0.1);
		double gain = 1.0 + envelope_amount * (amplitude_envelope_ - 1.0);
		ONE_POLE(gain_, gain, 0.005 + 0.045 * fm_amount_);
		*out++ = (carrier + 0.5 * modulator) * gain_;
		*aux++ = 0.5 * modulator * gain_;
	}
	carrier_phase_ = carrier_phase;
	modulator_phase_ = modulator_phase;
	previous_sample_ = previous_sample;
}
enum ResonatorModel {
	RESONATOR_MODEL_MODAL,
	RESONATOR_MODEL_SYMPATHETIC_STRING,
	RESONATOR_MODEL_STRING,
	RESONATOR_MODEL_FM_VOICE,
	RESONATOR_MODEL_SYMPATHETIC_STRING_QUANTIZED,
	RESONATOR_MODEL_STRING_AND_REVERB,
	RESONATOR_MODEL_LAST
};
inline constexpr int32_t kMaxPolyphony = 4;
inline constexpr int32_t kNumStrings = kMaxPolyphony * 2;
class Part {
	public:
	// per il pannello: ampiezza dei modi, delle corde o della voce FM di una voce
	void levels(int voice, double* to, int n) const
	{
		if (voice >= polyphony_) return;
		if (model_ == RESONATOR_MODEL_MODAL) for (int i = 0; i < std::min(n, 64 / polyphony_ - 4); ++i) to[i] = resonator_[voice].level(i);
		else if (model_ == RESONATOR_MODEL_FM_VOICE) to[0] = fm_voice_[voice].level();
		else for (int i = 0; voice + i * polyphony_ < (model_ == RESONATOR_MODEL_STRING || model_ == RESONATOR_MODEL_STRING_AND_REVERB ? polyphony_ : kNumStrings); ++i) to[i] = std::abs(string_[voice + i * polyphony_].now());
	}
	void Init(uint16_t* reverb_buffer, double sr);
	void set_material(const CexMaterial* m) { for (auto& r : resonator_) r.set_material(m); }
	void scramble(uint32_t k) { for (auto& p : plucker_) p.rng_.state ^= k; for (auto& s : string_) s.rng_.state ^= k; }      // copie diverse, rumori diversi
	void Clear() { dirty_ = true; reverb_.Clear(); }
	int32_t active_voice() const { return active_voice_; }
	void Process(
			const PerformanceState& performance_state,
			const Patch& patch,
			const double* in,
			double* out,
			double* aux,
			size_t size);
	inline bool bypass() const { return bypass_; }
	inline void set_bypass(bool bypass) { bypass_ = bypass; }
	inline int32_t polyphony() const { return polyphony_; }
	inline void set_polyphony(int32_t polyphony) {
		int32_t old_polyphony = polyphony_;
		polyphony_ = std::min(polyphony, kMaxPolyphony);
		for (int32_t i = old_polyphony; i < polyphony_; ++i) {
			note_[i] = note_[0] + i * 0.05;
		}
		dirty_ = true;
	}
	inline ResonatorModel model() const { return model_; }
	inline void set_model(ResonatorModel model) {
		if (model != model_) {
			model_ = model;
			dirty_ = true;
		}
	}
	private:
	void ConfigureResonators();
	void RenderModalVoice(
			int32_t voice,
			const PerformanceState& performance_state,
			const Patch& patch,
			double frequency,
			double filter_cutoff,
			size_t size);
	void RenderStringVoice(
			int32_t voice,
			const PerformanceState& performance_state,
			const Patch& patch,
			double frequency,
			double filter_cutoff,
			size_t size);
	void RenderFMVoice(
			int32_t voice,
			const PerformanceState& performance_state,
			const Patch& patch,
			double frequency,
			double filter_cutoff,
			size_t size);
	inline double Squash(double x) const {
		if (x < 0.5) {
			x *= 2.0;
			x *= x;
			x *= x;
			x *= x;
			x *= x;
			x *= 0.5;
		} else {
			x = 2.0 - 2.0 * x;
			x *= x;
			x *= x;
			x *= x;
			x *= x;
			x = 1.0 - 0.5 * x;
		}
		return x;
	}
	void ComputeSympatheticStringsNotes(
			double tonic,
			double note,
			double parameter,
			double* destination,
			size_t num_strings);
	bool bypass_;
	bool dirty_;
	ResonatorModel model_;
	int32_t num_voices_;
	int32_t active_voice_;
	uint32_t step_counter_;
	int32_t polyphony_;
	Resonator resonator_[kMaxPolyphony];
	String string_[kNumStrings];
	CosineOscillator lfo_[kNumStrings];
	FMVoice fm_voice_[kMaxPolyphony];
	Svf excitation_filter_[kMaxPolyphony];
	DCBlocker dc_blocker_[kMaxPolyphony];
	Plucker plucker_[kMaxPolyphony];
	double note_[kMaxPolyphony];
	NoteFilter note_filter_;
	double resonator_input_[kMaxBlockSize];
	double sympathetic_resonator_input_[kMaxBlockSize];
	double noise_burst_buffer_[kMaxBlockSize];
	double out_buffer_[kMaxBlockSize];
	double aux_buffer_[kMaxBlockSize];
	Reverb reverb_;
	Limiter limiter_;
	static double model_gains_[RESONATOR_MODEL_LAST];
		double sr_;
		double a3_;
};
inline void Part::Init(uint16_t* reverb_buffer, double sr) {
		sr_ = sr;
		a3_ = (440.0 / sr_);
	active_voice_ = 0;
	std::fill(&note_[0], &note_[kMaxPolyphony], 0.0);
	bypass_ = false;
	polyphony_ = 1;
	model_ = RESONATOR_MODEL_MODAL;
	dirty_ = true;
	for (int32_t i = 0; i < kMaxPolyphony; ++i) {
		excitation_filter_[i].Init();
		plucker_[i].Init(); plucker_[i].rng_.state = 0x9e3779b9u * (uint32_t) (i + 1); string_[i * 2].rng_.state = 0x85ebca6bu * (uint32_t) (i + 1); string_[i * 2 + 1].rng_.state = 0xc2b2ae35u * (uint32_t) (i + 1);
		dc_blocker_[i].Init(1.0 - 10.0 / sr_);
		resonator_[i].Init(sr_);
	}
	reverb_.Init(reverb_buffer);
	limiter_.Init();
	note_filter_.Init(
										sr_ / kMaxBlockSize,
			0.001,
			0.010,
			0.050,
			0.004);
}
inline void Part::ConfigureResonators() {
	if (!dirty_) {
		return;
	}
	switch (model_) {
		case RESONATOR_MODEL_MODAL:
			{
				int32_t resolution = 64 / polyphony_ - 4;
				for (int32_t i = 0; i < polyphony_; ++i) {
					resonator_[i].Init(sr_);
					resonator_[i].set_resolution(resolution);
				}
			}
			break;
		case RESONATOR_MODEL_SYMPATHETIC_STRING:
		case RESONATOR_MODEL_STRING:
		case RESONATOR_MODEL_SYMPATHETIC_STRING_QUANTIZED:
		case RESONATOR_MODEL_STRING_AND_REVERB:
			{
				double lfo_frequencies[kNumStrings] = {
					0.5, 0.4, 0.35, 0.23, 0.211, 0.2, 0.171
				};
				for (int32_t i = 0; i < kNumStrings; ++i) {
					bool has_dispersion = model_ == RESONATOR_MODEL_STRING || \
							model_ == RESONATOR_MODEL_STRING_AND_REVERB;
					string_[i].Init(has_dispersion, sr_);
						double f_lfo = double(kMaxBlockSize) / sr_;
					f_lfo *= lfo_frequencies[i];
					lfo_[i].Init<COSINE_OSCILLATOR_APPROXIMATE>(f_lfo);
				}
				for (int32_t i = 0; i < polyphony_; ++i) {
					plucker_[i].Init();
				}
			}
			break;
		case RESONATOR_MODEL_FM_VOICE:
			{
				for (int32_t i = 0; i < polyphony_; ++i) {
					fm_voice_[i].Init(sr_);
				}
			}
			break;
		default:
			break;
	}
	if (active_voice_ >= polyphony_) {
		active_voice_ = 0;
	}
	dirty_ = false;
}
inline constexpr double stringChords[kMaxPolyphony][11][8] = {
	{
		{ -12.0, -0.01, 0.0,  0.01, 0.02, 11.98, 11.99, 12.0 },
		{ -12.0, -5.0,  0.0,  6.99, 7.0,  11.99, 12.0,  19.0 },
		{ -12.0, -5.0,  0.0,  5.0,  7.0,  11.99, 12.0,  17.0 },
		{ -12.0, -5.0,  0.0,  3.0,  7.0,   3.01, 12.0,  19.0 },
		{ -12.0, -5.0,  0.0,  3.0,  7.0,   3.01, 10.0,  19.0 },
		{ -12.0, -5.0,  0.0,  3.0, 14.0,   3.01, 10.0,  19.0 },
		{ -12.0, -5.0,  0.0,  3.0,  7.0,   3.01, 10.0,  17.0 },
		{ -12.0, -5.0,  0.0,  2.0,  7.0,   9.0,  16.0,  19.0 },
		{ -12.0, -5.0,  0.0,  4.0,  7.0,  11.0,  14.0,  19.0 },
		{ -12.0, -5.0,  0.0,  4.0,  7.0,  11.0,  10.99, 19.0 },
		{ -12.0, -5.0,  0.0,  4.0,  7.0,  11.99, 12.0,  19.0 }
	},
	{
		{ -12.0, 0.0,  0.01, 12.0 },
		{ -12.0, 6.99, 7.0,  12.0 },
		{ -12.0, 5.0,  7.0,  12.0 },
		{ -12.0, 3.0, 11.99, 12.0 },
		{ -12.0, 3.0, 10.0,  12.0 },
		{ -12.0, 3.0, 10.0,  14.0 },
		{ -12.0, 3.0, 10.0,  17.0 },
		{ -12.0, 2.0,  9.0,  16.0 },
		{ -12.0, 4.0, 11.0,  14.0 },
		{ -12.0, 4.0,  7.0,  11.0 },
		{ -12.0, 4.0,  7.0,  12.0 },
	},
	{
		{ 0.0, -12.0 },
		{ 0.0, 2.0 },
		{ 0.0, 3.0 },
		{ 0.0, 4.0 },
		{ 0.0, 5.0 },
		{ 0.0, 7.0 },
		{ 0.0, 9.0 },
		{ 0.0, 10.0 },
		{ 0.0, 11.0 },
		{ 0.0, 12.0 },
		{ -12.0, 12.0 }
	},
	{
		{ 0.0, -12.0 },
		{ 0.0, 2.0 },
		{ 0.0, 3.0 },
		{ 0.0, 4.0 },
		{ 0.0, 5.0 },
		{ 0.0, 7.0 },
		{ 0.0, 9.0 },
		{ 0.0, 10.0 },
		{ 0.0, 11.0 },
		{ 0.0, 12.0 },
		{ -12.0, 12.0 }
	}
};
inline void Part::ComputeSympatheticStringsNotes(
		double tonic,
		double note,
		double parameter,
		double* destination,
		size_t num_strings) {
	double notes[9] = {
			tonic,
			note - 12.0,
			note - 7.01955,
			note,
			note + 7.01955,
			note + 12.0,
			note + 19.01955,
			note + 24.0,
			note + 24.0 };
	const double detunings[4] = {
			0.013,
			0.011,
			0.007,
			0.017
	};
	if (parameter >= 2.0) {
		int32_t chord_index = parameter - 2.0;
		const double* chord = stringChords[polyphony_ - 1][chord_index];
		for (size_t i = 0; i < num_strings; ++i) {
			destination[i] = chord[i] + note;
		}
		return;
	}
	size_t num_detuned_strings = (num_strings - 1) >> 1;
	size_t first_detuned_string = num_strings - num_detuned_strings;
	for (size_t i = 0; i < first_detuned_string; ++i) {
		double note = 3.0;
		if (i != 0) {
			note = parameter * 7.0;
			parameter += (1.0 - parameter) * 0.2;
		}
		MAKE_INTEGRAL_FRACTIONAL(note);
		note_fractional = Squash(note_fractional);
		double a = notes[note_integral];
		double b = notes[note_integral + 1];
		note = a + (b - a) * note_fractional;
		destination[i] = note;
		if (i + first_detuned_string < num_strings) {
			destination[i + first_detuned_string] = destination[i] + detunings[i & 3];
		}
	}
}
inline void Part::RenderModalVoice(
		int32_t voice,
		const PerformanceState& performance_state,
		const Patch& patch,
		double frequency,
		double filter_cutoff,
		size_t size) {
	if (performance_state.internal_exciter &&
			voice == active_voice_ &&
			performance_state.strum) {
		resonator_input_[0] += 0.25 * SemitonesToRatio(
				filter_cutoff * filter_cutoff * 24.0) / filter_cutoff;
	}
	excitation_filter_[voice].Process<FILTER_MODE_LOW_PASS>(
			resonator_input_, resonator_input_, size);
	Resonator& r = resonator_[voice];
	r.set_frequency(frequency);
	r.set_structure(patch.structure);
	r.set_brightness(patch.brightness * patch.brightness);
	r.set_position(patch.position);
	r.set_damping(patch.damping);
	r.Process(resonator_input_, out_buffer_, aux_buffer_, size);
}
inline void Part::RenderFMVoice(
		int32_t voice,
		const PerformanceState& performance_state,
		const Patch& patch,
		double frequency,
		double filter_cutoff,
		size_t size) {
	FMVoice& v = fm_voice_[voice];
	if (performance_state.internal_exciter &&
			voice == active_voice_ &&
			performance_state.strum) {
		v.TriggerInternalEnvelope();
	}
	v.set_frequency(frequency);
	v.set_ratio(patch.structure);
	v.set_brightness(patch.brightness);
	v.set_feedback_amount(patch.position);
	v.set_position( 0.0);
	v.set_damping(patch.damping);
	v.Process(resonator_input_, out_buffer_, aux_buffer_, size);
}
inline void Part::RenderStringVoice(
		int32_t voice,
		const PerformanceState& performance_state,
		const Patch& patch,
		double frequency,
		double filter_cutoff,
		size_t size) {
	int32_t num_strings = 1;
	double frequencies[kNumStrings];
	if (model_ == RESONATOR_MODEL_SYMPATHETIC_STRING ||
			model_ == RESONATOR_MODEL_SYMPATHETIC_STRING_QUANTIZED) {
		num_strings = 2 * kMaxPolyphony / polyphony_;
		double parameter = model_ == RESONATOR_MODEL_SYMPATHETIC_STRING
				? patch.structure
				: 2.0 + performance_state.chord;
		ComputeSympatheticStringsNotes(
				performance_state.tonic + performance_state.fm,
				performance_state.tonic + note_[voice] + performance_state.fm,
				parameter,
				frequencies,
				num_strings);
		for (int32_t i = 0; i < num_strings; ++i) {
			frequencies[i] = SemitonesToRatio(frequencies[i] - 69.0) * a3_;
		}
	} else {
		frequencies[0] = frequency;
	}
	if (voice == active_voice_) {
		const double gain = 1.0 / Sqrt(static_cast<double>(num_strings) * 2.0);
		for (size_t i = 0; i < size; ++i) {
			resonator_input_[i] *= gain;
		}
	}
	excitation_filter_[voice].Process<FILTER_MODE_LOW_PASS>(
			resonator_input_, resonator_input_, size);
	if (performance_state.internal_exciter) {
		if (voice == active_voice_ && performance_state.strum) {
			plucker_[voice].Trigger(frequency, filter_cutoff * 8.0, patch.position);
		}
		plucker_[voice].Process(noise_burst_buffer_, size);
		for (size_t i = 0; i < size; ++i) {
			resonator_input_[i] += noise_burst_buffer_[i];
		}
	}
	dc_blocker_[voice].Process(resonator_input_, size);
	std::fill(&out_buffer_[0], &out_buffer_[size], 0.0);
	std::fill(&aux_buffer_[0], &aux_buffer_[size], 0.0);
	double structure = patch.structure;
	double dispersion = structure < 0.24
			? (structure - 0.24) * 4.166
			: (structure > 0.26 ? (structure - 0.26) * 1.35135 : 0.0);
	for (int32_t string = 0; string < num_strings; ++string) {
		int32_t i = voice + string * polyphony_;
		String& s = string_[i];
		double lfo_value = lfo_[i].Next();
		double brightness = patch.brightness;
		double damping = patch.damping;
		double position = patch.position;
		double glide = 1.0;
		double string_index = static_cast<double>(string) / static_cast<double>(num_strings);
		const double* input = resonator_input_;
		if (model_ == RESONATOR_MODEL_STRING_AND_REVERB) {
			damping *= (2.0 - damping);
		}
		if (string > 0 && performance_state.internal_exciter) {
			brightness *= (2.0 - brightness);
			brightness *= (2.0 - brightness);
			damping = 0.7 + patch.damping * 0.27;
			double amount = (0.5 - std::fabs(0.5 - patch.position)) * 0.9;
			position = patch.position + lfo_value * amount;
			glide = SemitonesToRatio((brightness - 1.0) * 36.0);
			input = sympathetic_resonator_input_;
		}
		s.set_dispersion(dispersion);
		s.set_frequency(frequencies[string], glide);
		s.set_brightness(brightness);
		s.set_position(position);
		s.set_damping(damping + string_index * (0.95 - damping));
		s.Process(input, out_buffer_, aux_buffer_, size);
		if (string == 0) {
			double gain = 0.2 / static_cast<double>(num_strings);
			for (size_t i = 0; i < size; ++i) {
				double sum = out_buffer_[i] - aux_buffer_[i];
				sympathetic_resonator_input_[i] = gain * sum;
			}
		}
	}
}
inline constexpr int32_t kPingPattern[] = {
	1, 0, 2, 1, 0, 2, 1, 0
};
inline void Part::Process(
		const PerformanceState& performance_state,
		const Patch& patch,
		const double* in,
		double* out,
		double* aux,
		size_t size) {
	if (bypass_) {
		std::copy(&in[0], &in[size], &out[0]);
		std::copy(&in[0], &in[size], &aux[0]);
		return;
	}
	ConfigureResonators();
	note_filter_.Process(
			performance_state.note,
			performance_state.strum);
	if (performance_state.strum) {
		note_[active_voice_] = note_filter_.stable_note();
		if (polyphony_ > 1 && polyphony_ & 1) {
			active_voice_ = kPingPattern[step_counter_ % 8];
			step_counter_ = (step_counter_ + 1) % 8;
		} else {
			active_voice_ = (active_voice_ + 1) % polyphony_;
		}
	}
	note_[active_voice_] = note_filter_.note();
	std::fill(&out[0], &out[size], 0.0);
	std::fill(&aux[0], &aux[size], 0.0);
	for (int32_t voice = 0; voice < polyphony_; ++voice) {
		double cutoff = patch.brightness * (2.0 - patch.brightness);
		double note = note_[voice] + performance_state.tonic + performance_state.fm;
		double frequency = SemitonesToRatio(note - 69.0) * a3_;
		double filter_cutoff_range = performance_state.internal_exciter
			? frequency * SemitonesToRatio((cutoff - 0.5) * 96.0)
			: 0.4 * SemitonesToRatio((cutoff - 1.0) * 108.0);
		double filter_cutoff = std::min(voice == active_voice_
			? filter_cutoff_range
			: (10.0 / sr_), 0.499);
		double filter_q = performance_state.internal_exciter ? 1.5 : 0.8;
		excitation_filter_[voice].set_f_q<FREQUENCY_DIRTY>(filter_cutoff, filter_q);
		if (voice == active_voice_) {
			std::copy(&in[0], &in[size], &resonator_input_[0]);
		} else {
			std::fill(&resonator_input_[0], &resonator_input_[size], 0.0);
		}
		if (model_ == RESONATOR_MODEL_MODAL) {
			RenderModalVoice(
					voice, performance_state, patch, frequency, filter_cutoff, size);
		} else if (model_ == RESONATOR_MODEL_FM_VOICE) {
			RenderFMVoice(
					voice, performance_state, patch, frequency, filter_cutoff, size);
		} else {
			RenderStringVoice(
					voice, performance_state, patch, frequency, filter_cutoff, size);
		}
		if (polyphony_ == 1) {
			for (size_t i = 0; i < size; ++i) {
				out[i] += out_buffer_[i];
				aux[i] += aux_buffer_[i];
			}
		} else {
			double* destination = voice & 1 ? aux : out;
			for (size_t i = 0; i < size; ++i) {
				destination[i] += out_buffer_[i] - aux_buffer_[i];
			}
		}
	}
	if (model_ == RESONATOR_MODEL_STRING_AND_REVERB) {
		for (size_t i = 0; i < size; ++i) {
			double l = out[i];
			double r = aux[i];
			out[i] = l * patch.position + (1.0 - patch.position) * r;
			aux[i] = r * patch.position + (1.0 - patch.position) * l;
		}
		reverb_.set_amount(0.1 + patch.damping * 0.5);
		reverb_.set_diffusion(0.625);
		reverb_.set_time(0.35 + 0.63 * patch.damping);
		reverb_.set_input_gain(0.2);
		reverb_.set_lp(0.3 + patch.brightness * 0.6);
		reverb_.Process(out, aux, size);
		for (size_t i = 0; i < size; ++i) {
			aux[i] = -aux[i];
		}
	}
	limiter_.Process(out, aux, size, model_gains_[model_]);
}
inline double Part::model_gains_[] = {
	1.4,
	1.0,
	1.4,
	0.7,
	1.0,
	1.4,
};
class Strummer {
	public:
	void Init(double ioi, double sr, double sr_) {
		onset_detector_.Init(
				8.0 / sr_,
				160.0 / sr_,
				1600.0 / sr_,
				sr,
				ioi);
		inhibit_timer_ = static_cast<int32_t>(ioi * sr);
		inhibit_counter_ = 0;
		previous_note_ = 69.0;
	}
	void Process(
			const double* in,
			size_t size,
			PerformanceState* performance_state) {
		bool has_onset = in && onset_detector_.Process(in, size);
		bool note_changed = std::fabs(performance_state->note - previous_note_) > 0.4;
		int32_t inhibit_timer = inhibit_timer_;
		if (performance_state->internal_strum) {
			bool has_external_note_cv = !performance_state->internal_note;
			bool has_external_exciter = !performance_state->internal_exciter;
			if (has_external_note_cv) {
				performance_state->strum = note_changed;
			} else if (has_external_exciter) {
				performance_state->strum = has_onset;
				inhibit_timer *= 4;
			} else {
				performance_state->strum = false;
			}
		}
		if (inhibit_counter_) {
			--inhibit_counter_;
			performance_state->strum = false;
		} else {
			if (performance_state->strum) {
				inhibit_counter_ = inhibit_timer;
			}
		}
			previous_note_ = performance_state->note;
	}
	private:
	double previous_note_;
	int32_t inhibit_counter_;
	int32_t inhibit_timer_;
	OnsetDetector onset_detector_;
};
enum EnvelopeShape {
	ENVELOPE_SHAPE_LINEAR,
	ENVELOPE_SHAPE_QUARTIC
};
enum EnvelopeFlags {
	ENVELOPE_FLAG_RISING_EDGE = 1,
	ENVELOPE_FLAG_FALLING_EDGE = 2,
	ENVELOPE_FLAG_GATE = 4
};
class StringSynthEnvelope {
	public:
	double value() const { return value_; }
	void Init() {
		set_ad(0.1, 0.001);
		segment_ = num_segments_;
		phase_ = 0.0;
		start_value_ = 0.0;
		value_ = 0.0;
	}
	inline double Process(uint8_t flags) {
		if (flags & ENVELOPE_FLAG_RISING_EDGE) {
			start_value_ = segment_ == num_segments_ ? level_[0] : value_;
			segment_ = 0;
			phase_ = 0.0;
		} else if (flags & ENVELOPE_FLAG_FALLING_EDGE && sustain_point_) {
			start_value_ = value_;
			segment_ = sustain_point_;
			phase_ = 0.0;
		} else if (phase_ >= 1.0) {
			start_value_ = level_[segment_ + 1];
			++segment_;
			phase_ = 0.0;
		}
		bool done = segment_ == num_segments_;
		bool sustained = sustain_point_ && segment_ == sustain_point_ &&
				flags & ENVELOPE_FLAG_GATE;
		double phase_increment = 0.0;
		if (!sustained && !done) {
			phase_increment = rate_[segment_];
		}
		double t = phase_;
		if (shape_[segment_] == ENVELOPE_SHAPE_QUARTIC) {
			t = 1.0 - t;
			t *= t;
			t *= t;
			t = 1.0 - t;
		}
		phase_ += phase_increment;
		value_ = start_value_ + (level_[segment_ + 1] - start_value_) * t;
		return value_;
	}
	inline void set_ad(double attack, double decay) {
		num_segments_ = 2;
		sustain_point_ = 0;
		level_[0] = 0.0;
		level_[1] = 1.0;
		level_[2] = 0.0;
		rate_[0] = attack;
		rate_[1] = decay;
		shape_[0] = ENVELOPE_SHAPE_LINEAR;
		shape_[1] = ENVELOPE_SHAPE_QUARTIC;
	}
	inline void set_ar(double attack, double decay) {
		num_segments_ = 2;
		sustain_point_ = 1;
		level_[0] = 0.0;
		level_[1] = 1.0;
		level_[2] = 0.0;
		rate_[0] = attack;
		rate_[1] = decay;
		shape_[0] = ENVELOPE_SHAPE_LINEAR;
		shape_[1] = ENVELOPE_SHAPE_LINEAR;
	}
	private:
	double level_[4];
	double rate_[4];
	EnvelopeShape shape_[4];
	int16_t segment_;
	double start_value_;
	double value_;
	double phase_;
	uint16_t num_segments_;
	uint16_t sustain_point_;
};
enum OscillatorShape {
	OSCILLATOR_SHAPE_BRIGHT_SQUARE,
	OSCILLATOR_SHAPE_SQUARE,
	OSCILLATOR_SHAPE_DARK_SQUARE,
	OSCILLATOR_SHAPE_TRIANGLE,
};
class StringSynthOscillator {
	public:
	inline void Init() {
		phase_ = 0.0;
		phase_increment_ = 0.01;
		filter_state_ = 0.0;
		high_ = false;
		next_sample_ = 0.0;
		next_sample_saw_ = 0.0;
		gain_ = 0.0;
		gain_saw_ = 0.0;
	}
	template<OscillatorShape shape, bool interpolate_pitch>
	inline void Render(
			double target_increment,
			double target_gain,
			double target_gain_saw,
			double* out,
			size_t size) {
		if (target_increment >= 0.17) {
			target_gain *= 1.0 - (target_increment - 0.17) * 12.5;
			if (target_increment >= 0.25) {
				return;
			}
		}
		double phase = phase_;
		ParameterInterpolator phase_increment(
				&phase_increment_,
				target_increment,
				size);
		ParameterInterpolator gain(&gain_, target_gain, size);
		ParameterInterpolator gain_saw(&gain_saw_, target_gain_saw, size);
		double next_sample = next_sample_;
		double next_sample_saw = next_sample_saw_;
		double filter_state = filter_state_;
		bool high = high_;
		while (size--) {
			double this_sample = next_sample;
			double this_sample_saw = next_sample_saw;
			next_sample = 0.0;
			next_sample_saw = 0.0;
			double increment = interpolate_pitch
					? phase_increment.Next()
					: target_increment;
			phase += increment;
			double sample = 0.0;
			const double pw = 0.5;
			if (!high && phase >= pw) {
				double t = (phase - pw) / increment;
				this_sample += ThisBlepSample(t);
				next_sample += NextBlepSample(t);
				high = true;
			}
			if (phase >= 1.0) {
				phase -= 1.0;
				double t = phase / increment;
				double a = ThisBlepSample(t);
				double b = NextBlepSample(t);
				this_sample -= a;
				next_sample -= b;
				this_sample_saw -= a;
				next_sample_saw -= b;
				high = false;
			}
			next_sample += phase < pw ? 0.0 : 1.0;
			next_sample_saw += phase;
			if (shape == OSCILLATOR_SHAPE_TRIANGLE) {
				const double integrator_coefficient = increment * 0.125;
				this_sample = 64.0 * (this_sample - 0.5f);
				filter_state += integrator_coefficient * (this_sample - filter_state);
				sample = filter_state;
			} else if (shape == OSCILLATOR_SHAPE_DARK_SQUARE) {
				const double integrator_coefficient = increment * 2.0;
				this_sample = 4.0 * (this_sample - 0.5f);
				filter_state += integrator_coefficient * (this_sample - filter_state);
				sample = filter_state;
			} else if (shape == OSCILLATOR_SHAPE_BRIGHT_SQUARE) {
				const double integrator_coefficient = increment * 2.0;
				this_sample = 2.0 * this_sample - 1.0;
				filter_state += integrator_coefficient * (this_sample - filter_state);
				sample = (this_sample - filter_state) * 0.5;
			} else {
				this_sample = 2.0 * this_sample - 1.0;
				sample = this_sample;
			}
			this_sample_saw = 2.0 * this_sample_saw - 1.0;
			*out++ += sample * gain.Next() + this_sample_saw * gain_saw.Next();
		}
		high_ = high;
		phase_ = phase;
		next_sample_ = next_sample;
		next_sample_saw_ = next_sample_saw;
		filter_state_ = filter_state;
	}
	private:
	static inline double ThisBlepSample(double t) {
		return 0.5 * t * t;
	}
	static inline double NextBlepSample(double t) {
		t = 1.0 - t;
		return -0.5 * t * t;
	}
	bool high_;
	double phase_;
	double phase_increment_;
	double next_sample_;
	double next_sample_saw_;
	double filter_state_;
	double gain_;
	double gain_saw_;
};
template<size_t num_harmonics>
class StringSynthVoice {
	public:
	void Init() {
		for (size_t i = 0; i < num_harmonics; ++i) {
			oscillator_[i].Init();
		}
	}
	void Render(
			double frequency,
			const double* amplitudes,
			size_t summed_harmonics,
			double* out,
			size_t size) {
		oscillator_[0].template Render<OSCILLATOR_SHAPE_DARK_SQUARE, true>(
				frequency, amplitudes[0], amplitudes[1], out, size);
		amplitudes += 2;
		for (size_t i = 1; i < summed_harmonics; ++i) {
			frequency *= 2.0;
			oscillator_[i].template Render<OSCILLATOR_SHAPE_BRIGHT_SQUARE, false>(
					frequency, amplitudes[0], amplitudes[1], out, size);
			amplitudes += 2;
		}
	}
	private:
	StringSynthOscillator oscillator_[num_harmonics];
};
inline constexpr int32_t kMaxStringSynthPolyphony = 4;
inline constexpr int32_t kStringSynthVoices = 12;
inline constexpr int32_t kMaxChordSize = 8;
inline constexpr int32_t kNumHarmonics = 3;
inline constexpr int32_t kNumFormants = 3;
enum FxType {
	FX_FORMANT,
	FX_CHORUS,
	FX_REVERB,
	FX_FORMANT_2,
	FX_ENSEMBLE,
	FX_REVERB_2,
	FX_LAST
};
struct VoiceGroup {
	double tonic;
	StringSynthEnvelope envelope;
	int32_t chord;
	double structure;
};
class StringSynthPart {
	public:
	double level(int group) const { return group_[group].envelope.value(); }
	void Init(uint16_t* reverb_buffer, double sr);
	int32_t active_group() const { return active_group_; }
	void Process(
			const PerformanceState& performance_state,
			const Patch& patch,
			const double* in,
			double* out,
			double* aux,
			size_t size);
	inline void set_polyphony(int32_t polyphony) {
		int32_t old_polyphony = polyphony_;
		polyphony_ = std::min(polyphony, kMaxStringSynthPolyphony);
		for (int32_t i = old_polyphony; i < polyphony_; ++i) {
			group_[i].tonic = group_[0].tonic + i * 0.01;
		}
		if (active_group_ >= polyphony_) {
			active_group_ = 0;
		}
	}
	inline void set_fx(FxType fx_type) {
		if ((fx_type % 3) != (fx_type_ % 3)) {
			clear_fx_ = true;
		}
		fx_type_ = fx_type;
	}
	private:
	double sr_;
	void ProcessEnvelopes(double shape, uint8_t* flags, double* values);
	void ComputeRegistration(double gain, double registration, double* amplitudes);
	void ProcessFormantFilter(double vowel, double shift, double resonance,
														double* out, double* aux, size_t size);
	StringSynthVoice<kNumHarmonics> voice_[kStringSynthVoices];
	VoiceGroup group_[kMaxStringSynthPolyphony];
	Svf formant_filter_[kNumFormants];
	Ensemble ensemble_;
	Reverb reverb_;
	Chorus chorus_;
	Limiter limiter_;
	int32_t num_voices_;
	int32_t active_group_;
	uint32_t step_counter_;
	int32_t polyphony_;
	int32_t acquisition_delay_;
	FxType fx_type_;
	NoteFilter note_filter_;
	double filter_in_buffer_[kMaxBlockSize];
	double filter_out_buffer_[kMaxBlockSize];
	bool clear_fx_;
};
inline void StringSynthPart::Init(uint16_t* reverb_buffer, double sr) {
	sr_ = sr;
	active_group_ = 0;
	acquisition_delay_ = 0;
	polyphony_ = 1;
	fx_type_ = FX_ENSEMBLE;
	for (int32_t i = 0; i < kStringSynthVoices; ++i) {
		voice_[i].Init();
	}
	for (int32_t i = 0; i < kMaxStringSynthPolyphony; ++i) {
		group_[i].tonic = 0.0;
		group_[i].envelope.Init();
	}
	for (int32_t i = 0; i < kNumFormants; ++i) {
		formant_filter_[i].Init();
	}
	limiter_.Init();
	reverb_.Init(reverb_buffer);
	chorus_.Init(reverb_buffer);
	ensemble_.Init(reverb_buffer);
	note_filter_.Init(
										sr_ / kMaxBlockSize,
			0.001,
			0.005,
			0.050,
			0.004);
}
inline constexpr int32_t kRegistrationTableSize = 11;
inline constexpr double registrations[kRegistrationTableSize][kNumHarmonics * 2] = {
	{ 1.0, 0.0, 0.0, 0.0, 0.0, 0.0 },
	{ 1.0, 1.0, 0.0, 0.0, 0.0, 0.0 },
	{ 1.0, 0.0, 1.0, 0.0, 0.0, 0.0 },
	{ 1.0, 0.1, 0.0, 0.0, 1.0, 0.0 },
	{ 1.0, 0.5, 1.0, 0.0, 1.0, 0.0 },
	{ 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 },
	{ 0.0, 1.0, 1.0, 1.0, 1.0, 0.0 },
	{ 0.0, 0.5, 1.0, 0.0, 1.0, 0.0 },
	{ 0.0, 0.0, 1.0, 0.0, 1.0, 0.0 },
	{ 0.0, 0.0, 0.0, 0.0, 1.0, 0.0 },
	{ 0.0, 0.0, 0.0, 0.0, 0.0, 1.0 },
};
inline void StringSynthPart::ComputeRegistration(
		double gain,
		double registration,
		double* amplitudes) {
	registration *= (kRegistrationTableSize - 1.001);
	MAKE_INTEGRAL_FRACTIONAL(registration);
	double total = 0.0;
	for (int32_t i = 0; i < kNumHarmonics * 2; ++i) {
		double a = registrations[registration_integral][i];
		double b = registrations[registration_integral + 1][i];
		amplitudes[i] = a + (b - a) * registration_fractional;
		total += amplitudes[i];
	}
	for (int32_t i = 0; i < kNumHarmonics * 2; ++i) {
		amplitudes[i] = gain * amplitudes[i] / total;
	}
}
inline constexpr double synthChords[kMaxStringSynthPolyphony][kNumChords][kMaxChordSize] = {
	{
		{ -12.0, -0.01,  0.0,  0.01,  0.02, 11.99, 12.0, 24.0 },
		{ -12.0, -5.01, -5.0,  0.0,   7.0,  12.0,  19.0, 24.0 },
		{ -12.0, -5.0,   0.0,  5.0,   7.0,  12.0,  17.0, 24.0 },
		{ -12.0, -5.0,   0.0,  0.01,  3.0,  12.0,  19.0, 24.0 },
		{ -12.0, -5.01, -5.0,  0.0,   3.0,  10.0,  19.0, 24.0 },
		{ -12.0, -5.0,   0.0,  3.0,  10.0,  14.0,  19.0, 24.0 },
		{ -12.0, -5.01, -5.0,  0.0,   3.0,  10.0,  17.0, 24.0 },
		{ -12.0, -5.0,   0.0,  2.0,   9.0,  16.0,  19.0, 24.0 },
		{ -12.0, -5.0,   0.0,  4.0,  11.0,  14.0,  19.0, 24.0 },
		{ -12.0, -5.0,   0.0,  4.0,   7.0,  11.0,  19.0, 24.0 },
		{ -12.0, -5.0,   0.0,  4.0,   7.0,  12.0,  19.0, 24.0 },
	},
	{
		{ -12.0, -0.01,  0.0,  0.01, 12.0,  12.01 },
		{ -12.0, -5.01, -5.0,  0.0,   7.0,  12.0  },
		{ -12.0, -5.0,   0.0,  5.0,   7.0,  12.0  },
		{ -12.0, -5.0,   0.0,  0.01,  3.0,  12.0  },
		{ -12.0, -5.01, -5.0,  0.0,   3.0,  10.0  },
		{ -12.0, -5.0,   0.0,  3.0,  10.0,  14.0  },
		{ -12.0, -5.0,   0.0,  3.0,  10.0,  17.0  },
		{ -12.0, -5.0,   0.0,  2.0,   9.0,  16.0  },
		{ -12.0, -5.0,   0.0,  4.0,  11.0,  14.0  },
		{ -12.0, -5.0,   0.0,  4.0,   7.0,  11.0  },
		{ -12.0, -5.0,   0.0,  4.0,   7.0,  12.0  },
	},
	{
		{ -12.0, 0.0,  0.01, 12.0 },
		{ -12.0, 6.99, 7.0,  12.0 },
		{ -12.0, 5.0,  7.0,  12.0 },
		{ -12.0, 3.0, 11.99, 12.0 },
		{ -12.0, 3.0,  9.99, 10.0 },
		{ -12.0, 3.0, 10.0,  14.0 },
		{ -12.0, 3.0, 10.0,  17.0 },
		{ -12.0, 2.0,  9.0,  16.0 },
		{ -12.0, 4.0, 11.0,  14.0 },
		{ -12.0, 4.0,  7.0,  11.0 },
		{ -12.0, 4.0,  7.0,  12.0 },
	},
	{
		{ 0.0,  0.01, 12.0 },
		{ 0.0,  7.0,  12.0 },
		{ 5.0,  7.0,  12.0 },
		{ 0.0,  3.0,  12.0 },
		{ 0.0,  3.0,  10.0 },
		{ 3.0, 10.0,  14.0 },
		{ 3.0, 10.0,  17.0 },
		{ 2.0,  9.0,  16.0 },
		{ 4.0, 11.0,  14.0 },
		{ 4.0,  7.0,  11.0 },
		{ 4.0,  7.0,  12.0 },
	}
};
inline void StringSynthPart::ProcessEnvelopes(
		double shape,
		uint8_t* flags,
		double* values) {
	double decay = shape;
	double attack = 0.0;
	if (shape < 0.5) {
		attack = 0.0;
	} else {
		attack = (shape - 0.5) * 2.0;
	}
		double period = sr_ / kMaxBlockSize;
	double attack_time = SemitonesToRatio(attack * 96.0) * 0.005 * period;
	double decay_time = SemitonesToRatio(decay * 84.0) * 0.180 * period;
	double attack_rate = 1.0 / attack_time;
	double decay_rate = 1.0 / decay_time;
	for (int32_t i = 0; i < polyphony_; ++i) {
		double drone = shape < 0.98 ? 0.0 : (shape - 0.98) * 55.0;
		if (drone >= 1.0) drone = 1.0;
		group_[i].envelope.set_ad(attack_rate, decay_rate);
		double value = group_[i].envelope.Process(flags[i]);
		values[i] = value + (1.0 - value) * drone;
	}
}
inline constexpr int32_t kFormantTableSize = 5;
inline constexpr double formants[kFormantTableSize][kNumFormants] = {
	{ 700, 1100, 2400 },
	{ 500, 1300, 1700 },
	{ 400, 2000, 2500 },
	{ 600, 800, 2400 },
	{ 300, 900, 2200 },
};
inline void StringSynthPart::ProcessFormantFilter(
		double vowel,
		double shift,
		double resonance,
		double* out,
		double* aux,
		size_t size) {
	for (size_t i = 0; i < size; ++i) {
		filter_in_buffer_[i] = out[i] + aux[i];
	}
	std::fill(&out[0], &out[size], 0.0);
	std::fill(&aux[0], &aux[size], 0.0);
	vowel *= (kFormantTableSize - 1.001);
	MAKE_INTEGRAL_FRACTIONAL(vowel);
	for (int32_t i = 0; i < kNumFormants; ++i) {
		double a = formants[vowel_integral][i];
		double b = formants[vowel_integral + 1][i];
		double f = a + (b - a) * vowel_fractional;
		f *= shift;
			formant_filter_[i].set_f_q<FREQUENCY_DIRTY>(f / sr_, resonance);
		formant_filter_[i].Process<FILTER_MODE_BAND_PASS>(
				filter_in_buffer_,
				filter_out_buffer_,
				size);
		const double pan = i * 0.3 + 0.2;
		for (size_t j = 0; j < size; ++j) {
			out[j] += filter_out_buffer_[j] * pan * 0.5;
			aux[j] += filter_out_buffer_[j] * (1.0 - pan) * 0.5;
		}
	}
}
struct ChordNote {
	double note;
	double amplitude;
};
inline void StringSynthPart::Process(
		const PerformanceState& performance_state,
		const Patch& patch,
		const double* in,
		double* out,
		double* aux,
		size_t size) {
	uint8_t envelope_flags[kMaxStringSynthPolyphony];
	std::fill(&envelope_flags[0], &envelope_flags[polyphony_], 0);
	note_filter_.Process(performance_state.note, performance_state.strum);
	if (performance_state.strum) {
		group_[active_group_].tonic = note_filter_.stable_note();
		envelope_flags[active_group_] = ENVELOPE_FLAG_FALLING_EDGE;
		active_group_ = (active_group_ + 1) % polyphony_;
		envelope_flags[active_group_] = ENVELOPE_FLAG_RISING_EDGE;
		acquisition_delay_ = 3;
	}
	if (acquisition_delay_) {
		--acquisition_delay_;
	} else {
		group_[active_group_].tonic = note_filter_.note();
		group_[active_group_].chord = performance_state.chord;
		group_[active_group_].structure = patch.structure;
		envelope_flags[active_group_] |= ENVELOPE_FLAG_GATE;
	}
	double envelope_values[kMaxStringSynthPolyphony];
	ProcessEnvelopes(patch.damping, envelope_flags, envelope_values);
	std::copy(&in[0], &in[size], &aux[0]);
	std::copy(&in[0], &in[size], &out[0]);
	int32_t chord_size = std::min(kStringSynthVoices / polyphony_, kMaxChordSize);
	for (int32_t group = 0; group < polyphony_; ++group) {
		ChordNote notes[kMaxChordSize];
		double harmonics[kNumHarmonics * 2];
		ComputeRegistration(
				envelope_values[group] * 0.25,
				patch.brightness,
				harmonics);
		for (int32_t i = 0; i < chord_size; ++i) {
			double n = synthChords[polyphony_ - 1][group_[group].chord][i];
			notes[i].note = n;
			notes[i].amplitude = n >= 0.0 && n <= 17.0 ? 1.0 : 0.7;
		}
		for (int32_t chord_note = 0; chord_note < chord_size; ++chord_note) {
			double note = 0.0;
			note += group_[group].tonic;
			note += performance_state.tonic;
			note += performance_state.fm;
			note += notes[chord_note].note;
			double amplitudes[kNumHarmonics * 2];
			for (int32_t i = 0; i < kNumHarmonics * 2; ++i) {
				amplitudes[i] = notes[chord_note].amplitude * harmonics[i];
			}
			int32_t num_harmonics = polyphony_ >= 2 && chord_note < 2
					? kNumHarmonics - 1
					: kNumHarmonics;
				for (int32_t i = num_harmonics; i < kNumHarmonics; ++i) {
				amplitudes[2 * (num_harmonics - 1)] += amplitudes[2 * i];
				amplitudes[2 * (num_harmonics - 1) + 1] += amplitudes[2 * i + 1];
			}
			double frequency = SemitonesToRatio(note - 69.0) * (440.0 / sr_);
			voice_[group * chord_size + chord_note].Render(
					frequency,
					amplitudes,
					num_harmonics,
					(group + chord_note) & 1 ? out : aux,
					size);
		}
	}
	if (clear_fx_) {
		reverb_.Clear();
		clear_fx_ = false;
	}
	switch (fx_type_) {
		case FX_FORMANT:
		case FX_FORMANT_2:
			ProcessFormantFilter(
					patch.position,
					fx_type_ == FX_FORMANT ? 1.0 : 1.1,
					fx_type_ == FX_FORMANT ? 25.0 : 10.0,
					out,
					aux,
					size);
			break;
		case FX_CHORUS:
			chorus_.set_amount(patch.position);
			chorus_.set_depth(0.15 + 0.5 * patch.position);
			chorus_.Process(out, aux, size);
			break;
		case FX_ENSEMBLE:
			ensemble_.set_amount(patch.position * (2.0 - patch.position));
			ensemble_.set_depth(0.2 + 0.8 * patch.position * patch.position);
			ensemble_.Process(out, aux, size);
			break;
		case FX_REVERB:
		case FX_REVERB_2:
			reverb_.set_amount(patch.position * 0.5);
			reverb_.set_diffusion(0.625);
			reverb_.set_time(fx_type_ == FX_REVERB
				? (0.5 + 0.49 * patch.position)
				: (0.3 + 0.6 * patch.position));
			reverb_.set_input_gain(0.2);
			reverb_.set_lp(fx_type_ == FX_REVERB ? 0.3 : 0.6);
			reverb_.Process(out, aux, size);
			break;
		default:
			break;
	}
	for (size_t i = 0; i < size; ++i) {
		aux[i] = -aux[i];
	}
	limiter_.Process(out, aux, size, 1.0);
}
#undef MAKE_INTEGRAL_FRACTIONAL
#undef ONE_POLE
#undef SLOPE
#undef SLEW
#undef TAIL
}
#if defined(_MSC_VER)
 #pragma warning(pop)
#endif
