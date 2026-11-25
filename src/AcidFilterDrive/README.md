# AcidFilterDrive

Contributed by Alex G ([oldschoolsysadmin](https://github.com/oldschoolsysadmin))

## Description

A TB-303 style filter and overdrive for guitar or line-level audio. An envelope follower on the input plays the part of the 303's decay envelope: pick a note and the cutoff snaps open, then closes again over the time set by DECAY.

The DSP is lifted from the ReBirth-compatible engine in [OpenRB-338](https://github.com/pingw33n/OpenRB-338):

* **Filter** - a one-pole low-pass in series with a 2-pole resonant low-pass (18 dB/oct), followed by a ~100 Hz DC blocker. Cutoff spans about 100 Hz to 5 kHz from the knob. Resonance raises Q (up to ~29 at high cutoffs), pulls the passband level down and moves the cutoff, exactly as OpenRB-338's coefficient formulas do. The original builds these as a 1024 x 8 lookup table; here they are evaluated directly, so resonance is continuous.
* **Drive** - the original's sine-fold waveshaper (32 transfer curves; low rows saturate, high rows fold) plus its hard clipper.

All the DSP lives in [`../acid_dsp.h`](../acid_dsp.h) so other filter/drive combos can share it.

> [!NOTE]
> This is not a bit-exact port. OpenRB-338 renders a sequenced synth voice at 44.1 kHz; this runs on live input at 48 kHz (frequencies are rescaled to match), with an envelope follower instead of note events. Sound, controls and levels are still **unverified on hardware**: they have only been checked with desktop tests and an ARM build.

> [!IMPORTANT]
> OpenRB-338 is GPL-3.0-only, so `acid_dsp.h` and this project are GPL-3.0-only too (not "or later"). OpenRB-338 is a reimplementation of Propellerhead's ReBirth RB-338 and is not affiliated with or endorsed by them.

### Controls

| CONTROL | DESCRIPTION | NOTES |
|-|-|-|
| KNOB 1 | CUTOFF | Base cutoff, ~100 Hz to 5 kHz (exponential) |
| KNOB 2 | RESONANCE | More resonance = more squeal and less bass, as on the real thing |
| KNOB 3 | ENV MOD | How far the envelope moves the cutoff. Inactive with SWITCH 2 in the middle |
| KNOB 4 | DRIVE | Gain into the distortion, 0 to +36 dB relative to the nominal input level |
| KNOB 5 | LEVEL | Output level, unity at noon, +12 dB maximum |
| KNOB 6 | DECAY | Envelope release, 30 ms to 1 s |
| SWITCH 1 | DISTORTION | **UP** - hard clip<br/>**MIDDLE** - soft sine-shaper saturation<br/>**DOWN** - 4-fold wavefolder |
| SWITCH 2 | ENV DIRECTION | **UP** - envelope opens the filter<br/>**MIDDLE** - envelope off<br/>**DOWN** - envelope closes the filter |
| SWITCH 3 | ROUTING | **UP** - filter, then drive<br/>**MIDDLE** - drive, then filter<br/>**DOWN** - filter only (drive off) |
| FOOTSWITCH 1 | Accent | Tap to latch (LED 1). Wider envelope sweep, more resonance, harder drive |
| FOOTSWITCH 2 | Bypass | The bypassed signal is buffered. Dry/wet glides over ~10 ms, so switching is click-free |

Hold *both* footswitches for 2 seconds to reset the Daisy Seed to "flashable mode" (DFU).

### Levels

Built for instrument level in and out, including an instrument-level effects loop. The effect expects peaks of about 0.2 of digital full scale (roughly 0.3 V). With the knobs at noon and that input, every routing and distortion setting measures within 0.5 dB RMS of bypass on the desktop harness (plucked-string test signal).

The distorted modes compress, as distortion does: quieter playing comes out louder relative to bypass (about +4 to +5 dB at half the nominal level) and hotter playing quieter (about -6 dB at 2.5x). Use LEVEL to taste, or change `kNominalPeak` if your signal sits well away from the expected level. Extreme settings are soft-limited just below full scale.

### Tuning

The constants at the top of `acid_filter_drive.cpp` (nominal input level, output trims, envelope sensitivity, filter makeup gain, cutoff range, accent amounts, which shaper rows the switch selects) are the things most likely to need adjusting by ear.
