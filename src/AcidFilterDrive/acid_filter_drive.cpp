// AcidFilterDrive for Hothouse DIY DSP Platform
// Copyright (C) 2026 Alex G <https://github.com/oldschoolsysadmin>
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3 of the License. (Not "or later":
// acid_dsp.h is derived from OpenRB-338, which is GPL-3.0-only.)
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

// A TB-303 style resonant filter with an envelope follower, followed (or
// preceded) by a sine-fold waveshaper. All DSP lives in ../acid_dsp.h; this
// file only maps the Hothouse controls onto it.

#include "acid_dsp.h"
#include "daisysp.h"
#include "hothouse.h"

using clevelandmusicco::Hothouse;
using daisy::AudioHandle;
using daisy::Led;
using daisy::SaiHandle;

namespace {

// ---- Tuning constants (change these to taste) ------------------------------

// How many samples one coefficient update covers. The audio block is 48
// samples (1 ms); updating every 16 lets the envelope sweep the cutoff three
// times per block, which is smooth enough to sound continuous.
constexpr size_t kBlockSize = 48;
constexpr size_t kSubBlock = 16;

// ---- Gain staging ----------------------------------------------------------
//
// The Hothouse's analog stages are unity gain, and on the Daisy Seed digital
// full scale (1.0) is roughly 1.4 - 1.8 V peak depending on board revision.
// Instrument-level signals therefore sit well below 1.0. The distortion curves
// clip at +/-1, so we divide the input by the level we EXPECT to receive, run
// the effect around 1.0, and multiply it back on the way out. Without this the
// drive stage emits a full-scale signal no matter how quiet the input is.
//
// 0.2 of full scale is a peak of roughly 0.3 V: a firmly played guitar. Raise
// it if your loop runs hotter (less drive for a given knob position).
constexpr float kNominalPeak = 0.2f;

// Past this output level the effect is rounded off smoothly toward full scale
// instead of hitting the codec's hard clamp. Only extreme settings get here.
constexpr float kLimitKnee = 0.7f;

// Envelope follower output is ~0.03-0.2 for an instrument-level signal.
// Multiplying by this and taking the square root maps that to a usable 0..1
// sweep and evens out the difference between soft and hard picking.
constexpr float kEnvSensitivity = 4.0f;

// The filter loses a lot of level (it is built to trade bass for resonance),
// so we add this much gain back after it. 4.0 puts "filter only" at about the
// same loudness as bypass with the knobs at noon.
constexpr float kFilterMakeup = 4.0f;

// Cutoff knob range on the filter's 0..1 axis (see Tb303Coefs): roughly
// 100 Hz .. 5 kHz at low resonance. The envelope can push it up further.
constexpr float kCutoffMin = 0.30f;
constexpr float kCutoffMax = 0.85f;
constexpr float kCutoffCeiling = 0.95f;  // hard upper limit incl. envelope
constexpr float kCutoffFloor = 0.20f;

// Footswitch 1 "accent", modelled loosely on the 303's accent: a wider
// envelope sweep, a bit more resonance and a harder drive while it's on.
constexpr float kAccentEnvMul = 1.5f;
constexpr float kAccentReso = 0.15f;
constexpr float kAccentDriveMul = 1.4f;

// Toggle 1 picks the distortion curve. 0 means hard clip; the others are rows
// of the sine-fold table (see Shaper in acid_dsp.h for what they sound like).
constexpr int kShapeRowWarm = 6;   // soft saturation
constexpr int kShapeRowFold = 16;  // four-fold wavefolder

// Output trim per [routing toggle][distortion toggle], so that flipping a
// switch changes the tone and not the volume. Distortion raises average level
// (and the shaper curves have very different gains), and the filter takes some
// away again. Values come from a desktop measurement with a plucked-string
// signal peaking at kNominalPeak, knobs at noon; they are not tuned by ear.
constexpr float kOutputTrim[3][3] = {
    // clip  warm   fold
    {0.31f, 0.29f, 0.30f},  // filter -> drive
    {0.30f, 0.29f, 0.29f},  // drive -> filter
    {1.00f, 1.00f, 1.00f},  // filter only (distortion switch has no effect)
};

// ---- State -----------------------------------------------------------------

Hothouse hw;
Led led_bypass;
Led led_accent;

acid::Tb303Filter filter;
acid::EnvFollower follower;
acid::Shaper shaper;

bool bypass = true;
bool accent = false;
float wet_mix = 0.0f;  // 0 = dry, 1 = effect; glides so bypass doesn't click

// Smoothed copies of the knobs. The pots are read once per block and are a
// little noisy; a one-pole filter on them stops the cutoff "crackling".
float s_cutoff = 0.5f, s_reso = 0.0f, s_envmod = 0.0f, s_drive = 0.0f,
      s_level = 0.5f;

inline void Smooth(float& state, float target) {
  state += 0.15f * (target - state);
}

inline float Clamp(float x, float lo, float hi) {
  return x < lo ? lo : (x > hi ? hi : x);
}

// Distortion stage. `row` < 0 means hard clip, otherwise a shaper table row.
inline float Drive(float x, float gain, int row) {
  const float u = x * gain;
  return row < 0 ? Clamp(u, -1.0f, 1.0f) : shaper.Process(u, row);
}

// Transparent below kLimitKnee, then a tanh curve that approaches 1.0.
inline float SoftLimit(float x) {
  const float mag = std::fabs(x);
  if (mag <= kLimitKnee) return x;
  constexpr float kRoom = 1.0f - kLimitKnee;
  const float y = kLimitKnee + kRoom * std::tanh((mag - kLimitKnee) / kRoom);
  return x < 0.0f ? -y : y;
}

// ---- Audio -----------------------------------------------------------------

void AudioCallback(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out,
                   size_t size) {
  hw.ProcessAllControls();

  bypass ^= hw.switches[Hothouse::FOOTSWITCH_2].RisingEdge();
  accent ^= hw.switches[Hothouse::FOOTSWITCH_1].RisingEdge();

  Smooth(s_cutoff, hw.knobs[Hothouse::KNOB_1].Process());
  Smooth(s_reso, hw.knobs[Hothouse::KNOB_2].Process());
  Smooth(s_envmod, hw.knobs[Hothouse::KNOB_3].Process());
  Smooth(s_drive, hw.knobs[Hothouse::KNOB_4].Process());
  Smooth(s_level, hw.knobs[Hothouse::KNOB_5].Process());
  const float decay_knob = hw.knobs[Hothouse::KNOB_6].Process();

  // KNOB_6 sets how long the filter takes to close after a note: 30 ms .. 1 s,
  // exponential so the short end has enough resolution.
  follower.SetRelease(0.03f * std::pow(33.3f, decay_knob));

  // Toggle 1: distortion curve.
  int row = -1;
  switch (hw.GetToggleswitchPosition(Hothouse::TOGGLESWITCH_1)) {
    case Hothouse::TOGGLESWITCH_UP: row = -1; break;  // hard clip
    case Hothouse::TOGGLESWITCH_MIDDLE: row = kShapeRowWarm; break;
    default: row = kShapeRowFold; break;
  }
  // Toggle 2: which way the envelope moves the cutoff.
  float env_dir = 0.0f;
  switch (hw.GetToggleswitchPosition(Hothouse::TOGGLESWITCH_2)) {
    case Hothouse::TOGGLESWITCH_UP: env_dir = 1.0f; break;      // opens
    case Hothouse::TOGGLESWITCH_MIDDLE: env_dir = 0.0f; break;  // static
    default: env_dir = -1.0f; break;                            // closes
  }
  // Toggle 3: routing. UP = filter -> drive (like the original's channel
  // strip), MIDDLE = drive -> filter, DOWN = filter only.
  const auto routing = hw.GetToggleswitchPosition(Hothouse::TOGGLESWITCH_3);

  // Per-block control values derived from the smoothed knobs.
  const float base_cutoff = kCutoffMin + (kCutoffMax - kCutoffMin) * s_cutoff;
  const float reso = Clamp(s_reso + (accent ? kAccentReso : 0.0f), 0.0f, 1.0f);
  const float env_depth =
      0.55f * s_envmod * (accent ? kAccentEnvMul : 1.0f) * env_dir;
  // 0 .. +36 dB relative to the nominal input level.
  const float drive_gain =
      std::pow(60.0f, s_drive) * (accent ? kAccentDriveMul : 1.0f);
  const float level = 4.0f * s_level * s_level;  // unity at noon, +12 dB max

  // One factor that turns the effect's internal signal back into output level.
  // Both toggle enums run 0..2 (up, middle, down), so they index the table.
  const int shape = hw.GetToggleswitchPosition(Hothouse::TOGGLESWITCH_1);
  const float out_gain = kNominalPeak * level * kOutputTrim[routing][shape];

  for (size_t start = 0; start < size; start += kSubBlock) {
    const size_t n = std::min(kSubBlock, size - start);

    // One cutoff/resonance update per sub-block, driven by the envelope the
    // follower has reached so far. The follower listens to the DRY input so
    // the sweep doesn't change when you turn the drive up.
    const float env = std::sqrt(Clamp(follower.value() * kEnvSensitivity,
                                      0.0f, 1.0f));
    const float cutoff = Clamp(base_cutoff + env_depth * env, kCutoffFloor,
                               kCutoffCeiling);
    filter.SetTarget(cutoff, reso, static_cast<int>(n));

    for (size_t i = start; i < start + n; ++i) {
      const float dry = in[0][i];
      follower.Process(dry);

      float x = dry / kNominalPeak;  // 1.0 = an expected-level peak
      if (routing == Hothouse::TOGGLESWITCH_MIDDLE) {
        x = Drive(x, drive_gain, row);  // drive first...
        x = filter.Process(x) * kFilterMakeup;
      } else {
        x = filter.Process(x) * kFilterMakeup;
        if (routing == Hothouse::TOGGLESWITCH_UP) {
          x = Drive(x, drive_gain, row);  // ...or filter first
        }
      }
      const float wet = SoftLimit(x * out_gain);

      // Glide between dry and wet over ~10 ms so the footswitch is silent.
      wet_mix += 0.002f * ((bypass ? 0.0f : 1.0f) - wet_mix);
      out[0][i] = out[1][i] = dry + (wet - dry) * wet_mix;
    }
  }
}

}  // namespace

int main() {
  hw.Init();
  hw.SetAudioBlockSize(kBlockSize);
  hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);
  const float sample_rate = hw.AudioSampleRate();

  filter.Init(sample_rate);
  follower.Init(sample_rate);

  led_bypass.Init(hw.seed.GetPin(Hothouse::LED_2), false);
  led_accent.Init(hw.seed.GetPin(Hothouse::LED_1), false);

  hw.StartAdc();
  hw.StartAudio(AudioCallback);

  while (true) {
    hw.DelayMs(10);

    led_bypass.Set(bypass ? 0.0f : 1.0f);
    led_bypass.Update();
    led_accent.Set(accent ? 1.0f : 0.0f);
    led_accent.Update();

    // Hold BOTH footswitches for 2 seconds to drop into the DFU bootloader.
    // Tapping either one still toggles accent or bypass.
    hw.CheckResetToBootloader();
  }
  return 0;
}
