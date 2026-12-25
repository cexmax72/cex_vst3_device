// Copyright 2014 Emilie Gillet.
//
// Author: Emilie Gillet (emilie.o.gillet@gmail.com)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// 
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
// 
// See http://creativecommons.org/licenses/MIT/ for more information.
//
// -----------------------------------------------------------------------------
//
// Resonator.

#include "elements/dsp/resonator.h"

#include "stmlib/dsp/dsp.h"
#include "stmlib/dsp/cosine_oscillator.h"

#include "elements/dsp/dsp.h"
#include "elements/resources.h"

#include <iostream>

#if defined(_MSC_VER) && defined(_M_X64)
#include <intrin.h>
#include <immintrin.h>
#define CEX_WIDE 1
#else
#define CEX_WIDE 0
#endif

namespace elements {

using namespace std;
using namespace stmlib;

// cex: does this computer have AVX (and the system saves its registers)?
static bool HasAvx() {
#if CEX_WIDE
  int r[4];
  __cpuid(r, 1);
  return (r[2] & (1 << 27)) && (r[2] & (1 << 28)) && (_xgetbv(0) & 6) == 6;
#else
  return false;
#endif
}
#ifdef CEX_NO_AVX
static const bool kAvx = false;
#else
static const bool kAvx = HasAvx();
#endif

// cex: y(n) = k y(n-1) - y(n-2), as CosineOscillator, seen from the start: y(0) = 0.5, y(-1) = k / 4
static inline double CosineK(double frequency) {
  double sign = 16.0;
  frequency -= 0.25;
  if (frequency < 0.0) {
    frequency = -frequency;
  } else if (frequency > 0.5) {
    frequency -= 0.5;
  } else {
    sign = -16.0;
  }
  return sign * frequency * (1.0 - 2.0 * frequency);
}

void Resonator::Init() {
  fill(&s1_[0], &s1_[kMaxModes], 0.0);
  fill(&s2_[0], &s2_[kMaxModes], 0.0);
  fill(&last_[0], &last_[4], -1.0);
  same_ = last_modes_ = 0;
  for (size_t i = 0; i < kMaxModes; ++i) {
    f_[i].Init();
  }

  for (size_t i = 0; i < kMaxBowedModes; ++i) {
    f_bow_[i].Init();
    d_bow_[i].Init();
  }
  
    set_frequency(220.0 / Dsp::getSr());
    // set_frequency(220.0 / kSampleRate);
  set_geometry(0.25);
  set_brightness(0.5);
  set_damping(0.3);
  set_position(0.999);
  set_resolution(kMaxModes);
    previous_position_ = 0.0;
  
  bow_signal_ = 0.0;
  ratios_.Init();   // cex
  buzz_.Init();
  fill(&weight_[0], &weight_[kMaxModes], 1.0);
    
    // vb
    lp_bow.Init();
    lp_bow.set_f<FREQUENCY_EXACT>(0.45);
}

// cex: the modes of a material. Damping and Brightness work as in ComputeFilters (geometry 0.5), Geometry is Inharm.
size_t Resonator::ComputeMaterial(const CexMaterial& c) {
  ratios_.Update(c, geometry_);
  double q = 500.0 * Interpolate(lut_4_decades, damping_ * 0.8, 256.0);
  double q_loss = brightness_ * (2.0 - brightness_) * 0.85 + 0.15;
  size_t num_modes = 0;
  for (size_t i = 0; i < min(static_cast<size_t>(c.m.n), resolution_); ++i) {
    double partial_frequency = frequency_ * ratios_.r[i];
    if (partial_frequency >= 0.37) break;
    num_modes = i + 1;
    filtFreqs_[i] = partial_frequency;
    f_[i].set_f_q<FREQUENCY_FAST>(
        partial_frequency, 1.0 + partial_frequency * min(q * c.m.decay[i], 3000000.0));
    // the peak of a struck band-pass goes with its frequency: with 1 / ratio the levels are those of the table
    weight_[i] = c.m.gain[i] / ratios_.r[i];
    if (i < kMaxBowedModes) {
      size_t period = 1.0 / partial_frequency;
      while (period >= kMaxDelayLineSize) period >>= 1;
      d_bow_[i].set_delay(period);
      f_bow_[i].set_g_q(f_[i].g(), 1.0 + partial_frequency * 1500.0);
    }
    q_loss += 0.075 * (1.0 - q_loss);
    q *= q_loss;
  }
  return num_modes;
}

size_t Resonator::ComputeFilters() {
  // cex: with the same settings twice in a row (odd and even modes) the coefficients are already there
  const double now[4] = { frequency_, geometry_, brightness_, damping_ };
  if (std::equal(now, now + 4, last_)) {
    if (same_ >= 2) { ++clock_divider_; return last_modes_; }
    ++same_;
  } else {
    std::copy(now, now + 4, last_);
    same_ = 1;
  }
  ++clock_divider_;
  double stiffness = Interpolate(lut_stiffness, geometry_, 256.0);
    //std::cout << "stiffness: " << stiffness << "\n";
  double harmonic = frequency_;
  double stretch_factor = 1.0; 
  double q = 500.0 * Interpolate(
      lut_4_decades,
      damping_ * 0.8,
      256.0);
  double brightness_attenuation = 1.0 - geometry_;
  // Reduces the range of brightness when geometry is very low, to prevent
  // clipping.
  brightness_attenuation *= brightness_attenuation;
  brightness_attenuation *= brightness_attenuation;
  brightness_attenuation *= brightness_attenuation;
  double brightness = brightness_ * (1.0 - 0.2 * brightness_attenuation);
  double q_loss = brightness * (2.0 - brightness) * 0.85 + 0.15;
  double q_loss_damping_rate = geometry_ * (2.0 - geometry_) * 0.1;

  size_t num_modes = 0;
  for (size_t i = 0; i < min(kMaxModes, resolution_); ++i) {
    // Update the first 24 modes every time (2kHz). The higher modes are
    // refreshed as a slowest rate.
    bool update = i <= 24 || ((i & 1) == (clock_divider_ & 1));
    double partial_frequency = harmonic * stretch_factor;
    if (partial_frequency >= 0.37) {    // vb, was: 0.49 // 0.37
      partial_frequency = 0.37;
    } else {
      num_modes = i + 1;
    }
      // vb, add filter freq array for information outlet
      filtFreqs_[i] = partial_frequency;
      
    if (update) {
        f_[i].set_f_q<FREQUENCY_FAST>(        // TODO: vb: also try FREQUENCY_EXACT
          partial_frequency,
          1.0 + partial_frequency * q);
      if (i < kMaxBowedModes) {     //min(kMaxBowedModes, num_modes)
        size_t period = 1.0 / partial_frequency;
        while (period >= kMaxDelayLineSize) period >>= 1;
        d_bow_[i].set_delay(period);
        f_bow_[i].set_g_q(f_[i].g(), 1.0 + partial_frequency * 1500.0);
      }
    }
    stretch_factor += stiffness;
    if (stiffness < 0.0) {
      // Make sure that the partials do not fold back into negative frequencies.
      stiffness *= 0.93;
    } else {
      // This helps adding a few extra partials in the highest frequencies.
      stiffness *= 0.98;
    }
    // This prevents the highest partials from decaying too fast.
    q_loss += q_loss_damping_rate * (1.0 - q_loss);
    harmonic += frequency_;
    q *= q_loss;
  }
  last_modes_ = num_modes;
  return num_modes;
}

void Resonator::Process(
    const double* bow_strength,
    const double* in,
    double* center,
    double* sides,
    size_t size) {
  const CexMaterial* material = cex_material();             // cex
  const bool on = material && material->m.n > 0;
  if (!on && ratios_.from) {                                // back to the original formula
    ratios_.Init();
    buzz_.Init();
    same_ = 0;
    last_[0] = -1.0;
    fill(&weight_[0], &weight_[kMaxModes], 1.0);
  }
  const double buzz = on ? material->buzz.load(std::memory_order_relaxed) : 0.0;
  size_t num_modes = on ? ComputeMaterial(*material) : ComputeFilters();
  for (size_t i = 0; i < num_modes; ++i) {     // cex
    g_[i] = f_[i].g(); r_[i] = f_[i].r(); h_[i] = f_[i].h();
  }

  // Linearly interpolate position. This parameter is extremely sensitive to
  // zipper noise.
  double position_increment = (position_ - previous_position_) / size;
  if (kAvx) Render<true>(bow_strength, in, center, sides, size, num_modes, position_increment, on ? material : nullptr, buzz);
  else Render<false>(bow_strength, in, center, sides, size, num_modes, position_increment, on ? material : nullptr, buzz);
}

template<bool wide>
void Resonator::Render(const double* bow_strength, const double* in, double* center, double* sides,
    size_t size, size_t num_modes, double position_increment, const CexMaterial* material, double buzz) {
  const bool on = material != nullptr;
  const size_t num_banded_wg = min(kMaxBowedModes, num_modes);
  while (size--) {
      double s = 0.0;         // vb: init with zero, so we can easier mute later

    // 0.5 Hz LFO used to modulate the position of the stereo side channel.
    lfo_phase_ += modulation_frequency_;
    if (lfo_phase_ >= 1.0) {
      lfo_phase_ -= 1.0;
    }
    previous_position_ += position_increment;
    double lfo = lfo_phase_ > 0.5 ? 1.0 - lfo_phase_ : lfo_phase_;
    CosineOscillator amplitudes;
    CosineOscillator aux_amplitudes;
    amplitudes.Init<COSINE_OSCILLATOR_APPROXIMATE>(previous_position_);
    aux_amplitudes.Init<COSINE_OSCILLATOR_APPROXIMATE>(
        modulation_offset_ + lfo);
  
    // Render normal modes.
    double input = *in++ * 0.125;
    double sum_center = 0.0;
    double sum_side = 0.0;

    // Note: For a steady sound, the correct way of simulating the effect of
    // a pickup is to use a comb filter. But it sounds very flange-y when
    // modulated, even mildly, and incur a slight delay/smearing of the
    // attacks.
    // Thus, we directly apply the comb filter in the frequency domain by
    // adjusting the amplitude of each mode in the sum. Because the
    // partials may not be in an integer ratios, what we are doing here is
    // approximative when the stretch factor is non null.
    // It sounds interesting nevertheless.
    amplitudes.Start();
    aux_amplitudes.Start();
    size_t i = 0;
#if CEX_WIDE
    if (wide && num_modes >= 4) {       // cex: four modes at a time
      const double ka = CosineK(previous_position_), kb = CosineK(modulation_offset_ + lfo);
      alignas(32) double a[8], b[8];      // y(-4) ... y(3) of the two oscillators
      a[4] = b[4] = 0.5; a[3] = ka * 0.25; b[3] = kb * 0.25;
      for (int n = 5; n < 8; ++n) { a[n] = ka * a[n - 1] - a[n - 2]; b[n] = kb * b[n - 1] - b[n - 2]; }
      for (int n = 2; n >= 0; --n) { a[n] = ka * a[n + 1] - a[n + 2]; b[n] = kb * b[n + 1] - b[n + 2]; }
      const double ka2 = ka * ka - 2.0, kb2 = kb * kb - 2.0;
      const __m256d ka4 = _mm256_set1_pd(ka2 * ka2 - 2.0), kb4 = _mm256_set1_pd(kb2 * kb2 - 2.0);
      const __m256d half = _mm256_set1_pd(0.5), x = _mm256_set1_pd(input);
      __m256d a1 = _mm256_load_pd(a), a0 = _mm256_load_pd(a + 4), b1 = _mm256_load_pd(b), b0 = _mm256_load_pd(b + 4);
      __m256d sc = _mm256_setzero_pd(), ss = sc;
      for (; i + 4 <= num_modes; i += 4) {
        const __m256d g = _mm256_loadu_pd(g_ + i);
        const __m256d s1 = _mm256_loadu_pd(s1_ + i), s2 = _mm256_loadu_pd(s2_ + i);
        const __m256d hp = _mm256_mul_pd(_mm256_sub_pd(_mm256_sub_pd(x, s2),
            _mm256_mul_pd(_mm256_add_pd(_mm256_loadu_pd(r_ + i), g), s1)), _mm256_loadu_pd(h_ + i));
        const __m256d gh = _mm256_mul_pd(g, hp), bp = _mm256_add_pd(gh, s1);
        const __m256d gb = _mm256_mul_pd(g, bp), lp = _mm256_add_pd(gb, s2);
        _mm256_storeu_pd(s1_ + i, _mm256_add_pd(gh, bp));
        _mm256_storeu_pd(s2_ + i, _mm256_add_pd(gb, lp));
        const __m256d v = _mm256_mul_pd(bp, _mm256_loadu_pd(weight_ + i));
        sc = _mm256_add_pd(sc, _mm256_mul_pd(v, _mm256_add_pd(a0, half)));
        ss = _mm256_add_pd(ss, _mm256_mul_pd(v, _mm256_add_pd(b0, half)));
        const __m256d a2 = _mm256_sub_pd(_mm256_mul_pd(ka4, a0), a1), b2 = _mm256_sub_pd(_mm256_mul_pd(kb4, b0), b1);
        a1 = a0; a0 = a2; b1 = b0; b0 = b2;
      }
      alignas(32) double t[4];
      _mm256_store_pd(t, sc); sum_center = t[0] + t[1] + t[2] + t[3];
      _mm256_store_pd(t, ss); sum_side = t[0] + t[1] + t[2] + t[3];
      _mm256_store_pd(a, a0); _mm256_store_pd(b, b0);
      for (int n = 0; i < num_modes; ++i, ++n) {          // the last one, two or three
        const double hp = (input - (r_[i] + g_[i]) * s1_[i] - s2_[i]) * h_[i], bp = g_[i] * hp + s1_[i];
        s1_[i] = g_[i] * hp + bp;
        const double lp = g_[i] * bp + s2_[i];
        s2_[i] = g_[i] * bp + lp;
        sum_center += bp * weight_[i] * (a[n] + 0.5);
        sum_side += bp * weight_[i] * (b[n] + 0.5);
      }
    }
#endif
    for (; i < num_modes; i++) {
      const double hp = (input - (r_[i] + g_[i]) * s1_[i] - s2_[i]) * h_[i], bp = g_[i] * hp + s1_[i];
      s1_[i] = g_[i] * hp + bp;
      const double lp = g_[i] * bp + s2_[i];
      s2_[i] = g_[i] * bp + lp;
      s = bp * weight_[i];
      sum_center += s * amplitudes.Next();
      sum_side += s * aux_amplitudes.Next();
    }
    *sides++ = sum_side - sum_center;
    
    // Render bowed modes.
    double bow_signal = 0.0;
    input += bow_signal_;
    amplitudes.Start();
    for (size_t i = 0; i < num_banded_wg; ++i) {
      s = 0.99 * d_bow_[i].Read();
      bow_signal += s;
      s = f_bow_[i].Process<FILTER_MODE_BAND_PASS_NORMALIZED>(input + s);
      //d_bow_[i].Write(s);
        d_bow_[i].Write(lp_bow.Process<FILTER_MODE_LOW_PASS>(s));   // vb, prevent high freq ringing
      sum_center += s * amplitudes.Next() * 8.0 * (on ? material->m.gain[i] : 1.0);
    }
    bow_signal_ = BowTable(bow_signal, *bow_strength++);
    if (buzz > 0.0) sum_center = buzz_.Process(sum_center, buzz, Dsp::getSr());   // cex
    *center++ = sum_center;
  }
}

}  // namespace elements
