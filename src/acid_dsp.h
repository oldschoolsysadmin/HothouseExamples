// acid_dsp.h - TB-303-style filter, sine-fold waveshaper and envelope follower
// SPDX-License-Identifier: GPL-3.0-only
//
// The filter topology, coefficient formulas and waveshaper table below are
// ported from OpenRB-338 (https://github.com/pingw33n/OpenRB-338), which is
// "Copyright (C) 2026 the OpenRB-338 authors" and licensed GPL-3.0-only:
//   - crates/orb-engine/src/tables/mod.rs  tb303_filter(), dist_shaper()
//   - crates/orb-engine/src/tb303.rs       voice sample loop, DC blocker
// Because the source is GPL-3.0-only (not "or later"), this header is too.
// This is a re-expression for a live-audio pedal, NOT a bit-exact port: the
// original is a sequencer-driven synth voice, this runs on guitar/line input.
//
// Plain C++ with no libDaisy/DaisySP dependency on purpose, so it can be unit
// tested on a desktop compiler and shared by several Hothouse projects.

#pragma once

#include <algorithm>
#include <cmath>

namespace acid {

constexpr float kPi = 3.14159265358979f;

// The original engine runs at 44.1 kHz. Every "cycles per sample" value that
// comes out of its formulas is rescaled by kRefRate / sample_rate so that a
// given cutoff means the same number of Hz on the Hothouse's 48 kHz clock.
constexpr float kRefRate = 44100.0f;

// ---------------------------------------------------------------------------
// TB-303 filter
// ---------------------------------------------------------------------------
//
// Signal flow per sample (same as the original's voice loop):
//
//   x -> one-pole low-pass -> 2-pole resonant low-pass -> DC blocker -> out
//         s = c3*s + x        y = g*s + c0*y1 - c1*y2      o = (y-y1) + dc*o
//
// A one-pole (6 dB/oct) in series with a two-pole (12 dB/oct) is what gives
// the 303 its 18 dB/oct slope. The DC blocker is a ~100 Hz one-pole high-pass
// (it will thin out bass notes, as the real thing does).

struct FilterCoefs {
  float c0 = 0.0f;  // 2-pole feedback on y[n-1]  (= 2 * r * cos(w))
  float c1 = 0.0f;  // 2-pole feedback on y[n-2]  (= r^2)
  float g = 0.0f;   // input gain, normalises DC gain (shrinks as Q rises)
  float c3 = 0.0f;  // one-pole feedback
};

// Compute coefficients for a cutoff position and resonance, both 0..1.
//
// Why compute instead of tabulating like the original? The original builds a
// 1024 (cutoff) x 8 (resonance) table once. On the Daisy that is 128 KB of
// RAM, and we would still have to interpolate between resonance rows. The
// formulas are just a few exp/cos calls, so evaluating them directly (a few
// times per millisecond) is cheaper in memory and gives continuous resonance.
inline FilterCoefs Tb303Coefs(float cutoff, float resonance,
                              float sample_rate) {
  cutoff = std::min(std::max(cutoff, 0.0f), 1.0f);
  resonance = std::min(std::max(resonance, 0.0f), 1.0f);

  const double rf = resonance * 7.0;  // the original's resonance "row" 0..7
  const double t = resonance;         // rf / 7

  // Cutoff axis: 1602:1 exponential span (~10.7 octaves). `cutoff` is the
  // original's table index divided by 1023. aw nudges the frequency up with
  // resonance to compensate for the resonant peak sitting below w.
  const double aw = t * 0.4 + 0.6;
  double w = 0.4 * aw * std::exp((cutoff - 1.0) * std::log(1602.0));
  w *= kRefRate / sample_rate;  // cycles per sample -> same Hz at our rate

  // Q (called d here, as in the original). At low cutoffs Q stays low and
  // gently rises with resonance (m94); at high cutoffs it follows an
  // exponential law reaching ~29 (pm). q blends between the two, so the filter
  // squeals more when it is open - characteristic of the 303.
  const double idx = cutoff * 1023.0;
  double q = idx * idx * 1.953125e-6 - 0.3;
  q = std::min(std::max(q, 0.0), 1.0);
  const double pm = std::pow(1.78, rf) * 0.52;
  const double m94 = rf / 6.0 + 0.5;
  const double d = q * pm + (1.0 - q) * m94;
  const double inv_d = 1.0 / d;

  // Poles at radius exp(-pi*w/d) and angle 2*pi*w.
  const double two_pi = 6.283185308;
  const double c0 = 2.0 * std::exp(-0.5 * two_pi * w * inv_d) *
                    std::cos(two_pi * w);
  const double c1 = std::exp(-two_pi * w * inv_d);
  const double c3 = std::exp((t * 0.85 + 0.15) * -two_pi * w);

  // DC gain of the whole chain is 1 / ((dq + 1) * 0.8): resonance eats bass.
  // The original clamps dq to 3 only once d > 4, which makes the gain jump
  // ~2 dB as the knob crosses Q=4. Clamping at 3 instead keeps it continuous.
  const double dq = std::min(d, 3.0);
  const double g = (1.0 - c3) * (c1 + 1.0 - c0) / ((dq + 1.0) * 0.8);

  FilterCoefs k;
  k.c0 = static_cast<float>(c0);
  k.c1 = static_cast<float>(c1);
  k.g = static_cast<float>(g);
  k.c3 = static_cast<float>(c3);
  return k;
}

class Tb303Filter {
 public:
  void Init(float sample_rate) {
    sample_rate_ = sample_rate;
    // The original's DC-blocker pole (0.98585 at 44.1 kHz), moved so the
    // corner stays at the same frequency at our sample rate.
    dc_ = std::pow(0.985853374f, kRefRate / sample_rate);
    Reset();
    cur_ = target_ = Tb303Coefs(0.5f, 0.0f, sample_rate_);
  }

  void Reset() { s_ = y1_ = y2_ = o_ = 0.0f; }

  // Aim the coefficients at a new cutoff/resonance and glide there linearly
  // over the next `ramp_samples` calls to Process(). Ramping avoids the
  // zipper noise you get from stepping filter coefficients once per block.
  void SetTarget(float cutoff, float resonance, int ramp_samples) {
    target_ = Tb303Coefs(cutoff, resonance, sample_rate_);
    ramp_left_ = std::max(ramp_samples, 1);
    const float inv = 1.0f / static_cast<float>(ramp_left_);
    step_.c0 = (target_.c0 - cur_.c0) * inv;
    step_.c1 = (target_.c1 - cur_.c1) * inv;
    step_.g = (target_.g - cur_.g) * inv;
    step_.c3 = (target_.c3 - cur_.c3) * inv;
  }

  float Process(float x) {
    if (ramp_left_ > 0) {
      cur_.c0 += step_.c0;
      cur_.c1 += step_.c1;
      cur_.g += step_.g;
      cur_.c3 += step_.c3;
      if (--ramp_left_ == 0) cur_ = target_;  // land exactly, no drift
    }
    // The 1e-15 keeps the recursive states out of denormal range when the
    // input goes silent; the DC blocker removes it again.
    s_ = cur_.c3 * s_ + x + 1e-15f;
    const float y = cur_.g * s_ + cur_.c0 * y1_ - cur_.c1 * y2_;
    o_ = (y - y1_) + dc_ * o_;
    y2_ = y1_;
    y1_ = y;
    return o_;
  }

 private:
  float sample_rate_ = 48000.0f;
  float dc_ = 0.985f;
  FilterCoefs cur_, target_, step_;
  int ramp_left_ = 0;
  float s_ = 0.0f, y1_ = 0.0f, y2_ = 0.0f, o_ = 0.0f;
};

// ---------------------------------------------------------------------------
// Sine-fold waveshaper (the original's "distortion" insert)
// ---------------------------------------------------------------------------
//
// 32 transfer curves of 256 points, indexed by "shape". Each curve is
// a sine whose frequency grows with the square of the shape index, faded into
// a quadratic ramp at the edges: low rows behave like a gentle saturator, high
// rows fold the waveform back on itself (wavefolder / ring-ish grit).
// Input is looked up at 128 + 126*u with linear interpolation; the curve ends
// at +/-~179, so we divide by kPeak to get roughly +/-1 out.

class Shaper {
 public:
  static constexpr int kRows = 32;
  static constexpr int kPoints = 256;
  static constexpr float kPeak = 0.7f * 256.0f;  // 179.2: curve's max height

  Shaper() { Build(); }

  // Curve `row` (0..31) applied to u in roughly [-1, 1]; beyond that the
  // curve's end value is held, i.e. it hard-limits.
  float Process(float u, int row) const {
    row = std::min(std::max(row, 0), kRows - 1);
    float v = 128.0f + 126.0f * u;
    v = std::min(std::max(v, 0.0f), 254.0f);
    const int i = static_cast<int>(v);
    const float frac = v - static_cast<float>(i);
    const float* w = table_[row];
    return (w[i] + (w[i + 1] - w[i]) * frac) * (1.0f / kPeak);
  }

 private:
  void Build() {
    for (int t = 0; t < kRows; ++t) {
      // Same inc formula as the original's sub_10011210, with its slightly
      // truncated pi constants kept verbatim (they only matter to bit-exact
      // reproduction, but changing them buys nothing either).
      const double tt = static_cast<double>(t) * t;
      const double inc = (tt * (1.0 / 961.0)) * 0.3926987648 + 0.0030679591;
      double ph = 0.0, y = 0.0;
      float* row = table_[t];
      for (int e = 128; e < 256; ++e) {
        // y == z in the original (both step by 1/128), so y*z is y^2.
        const double v =
            (std::sin(ph) * 256.0 * (1.0 - y) + y * y * 256.0) * 0.7;
        row[e] = static_cast<float>(v);
        row[256 - e] = static_cast<float>(-v);  // odd symmetry about 128
        y += 1.0 / 128.0;
        ph += inc;
      }
      row[0] = -row[255];
    }
  }

  float table_[kRows][kPoints];
};

// ---------------------------------------------------------------------------
// Envelope follower
// ---------------------------------------------------------------------------
//
// A live input has no note-on event to start the 303's decay envelope, so we
// derive one from the signal: a rectifier + one-pole smoother with a fast
// attack and an adjustable release. Pick a note and the filter snaps open,
// then falls back over the release time, just like the 303's envelope mod.

class EnvFollower {
 public:
  void Init(float sample_rate) {
    sample_rate_ = sample_rate;
    attack_ = TimeToCoef(0.001f);
    SetRelease(0.2f);
    env_ = 0.0f;
  }

  void SetRelease(float seconds) { release_ = TimeToCoef(seconds); }

  float Process(float x) {
    const float rect = std::fabs(x);
    const float coef = rect > env_ ? attack_ : release_;
    env_ = coef * env_ + (1.0f - coef) * rect + 1e-15f;
    return env_;
  }

  float value() const { return env_; }

 private:
  // One-pole coefficient that reaches ~63% of a step in `seconds`.
  float TimeToCoef(float seconds) const {
    return std::exp(-1.0f / (std::max(seconds, 1e-4f) * sample_rate_));
  }

  float sample_rate_ = 48000.0f;
  float attack_ = 0.0f, release_ = 0.0f, env_ = 0.0f;
};

}  // namespace acid
