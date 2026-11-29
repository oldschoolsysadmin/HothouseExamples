# Examples for Hothouse Digital Signal Processing Pedal Kit

**:wrench: [Hothouse Build Guide](https://github.com/clevelandmusicco/HothouseExamples/wiki/Cleveland-Music-Co.-Hothouse-DIY-Digital-Signal-Processing-Pedal-Kit-Build-Guide-(Stereo-Version)) | :rocket: [10-Minute Quick Start](https://github.com/clevelandmusicco/HothouseExamples/wiki/10%E2%80%90Minute-Quick-Start) | :page_facing_up: [Code Examples](https://github.com/clevelandmusicco/HothouseExamples/wiki/Hothouse-Examples) | :books: [Wiki](https://github.com/clevelandmusicco/HothouseExamples/wiki) | :question: [FAQ](https://github.com/clevelandmusicco/HothouseExamples/wiki/Frequently-Asked-Questions)**

The [Cleveland Music Co. Hothouse](https://clevelandmusicco.com/hothouse-diy-digital-signal-processing-platform-kit/) is a DIY pedal kit for the [Electrosmith Daisy Seed](https://electro-smith.com/products/daisy-seed). You can use the Hothouse to easily get your Daisy Seed DSP projects off the breadboard and onto your pedalboard, either by compiling and flashing any of the code in this repository, or by using the [Hothouse Flasher](https://clevelandmusicco.github.io/HothouseFlasher/) with the binaries from [the latest release](https://github.com/clevelandmusicco/HothouseExamples/releases). And of course, you can also [write your own DSP code](https://github.com/clevelandmusicco/HothouseExamples/wiki/Creating-your-own-effects) for the Hothouse, using C++, Arduino, Puredata/Plugdata, Max/MSP Gen~, and more. Helper scripts for [boot-strapping new effects](https://github.com/clevelandmusicco/HothouseExamples/wiki/Creating-your-own-effects#using-create_new_projpy), [building all the examples](https://github.com/clevelandmusicco/HothouseExamples/wiki/Using-the-build_examples.py-helper-script), and a [VS Code Dev Container](https://github.com/clevelandmusicco/HothouseExamples/wiki/Using-the-VS-Code-Dev-Container) configuration is included.

> [!TIP]
> **YES, THE HOTHOUSE IS COMPATIBLE WITH THE [SEED3!](https://docs.daisy.audio/hardware/Seed3/)**

<img src="./resources/hothouse-front-553px.png" alt="Cleveland Music Co. Hothouse Pedal" style="height:400px; width:400px;"/><img src="./resources/hothouse-kit-553px.png" alt="Cleveland Music Co. Hothouse Kit" style="height:400px; width:400px;"/>

This project is a collection of digital signal processing code examples that you can use to get started with the Hothouse. In the `src` directory are ready-to-compile effects you can flash to your Hothouse or modify as you wish. Also included is a [helper script](https://github.com/clevelandmusicco/HothouseExamples/wiki/Creating-your-own-effects) that creates a compilable, VS Code-ready "scaffolding" project for writing your own effects for the Hothouse from scratch.

If you're not familar with the Daisy Seed or its development environment, check out the [Electrosmith Daisy Ecosystem Wiki](https://github.com/electro-smith/DaisyWiki/wiki) to get yourself bootstrapped! Also be sure to bookmark the [Daisy Forum](https://forum.electro-smith.com/) and join the [Discord server](https://discord.gg/ByHBnMtQTR) to hang out with like-minded people committed to collective learning.

## Getting started

* [**Hothouse Build Guide**](https://github.com/clevelandmusicco/HothouseExamples/wiki/Cleveland-Music-Co.-Hothouse-DIY-Digital-Signal-Processing-Pedal-Kit-Build-Guide-(Stereo-Version)) - The official build documentation for the current Hothouse hardware. Whether you have a kit or a pre-assembled pedal, this page walks you through getting the Hothouse ready for programming.
* [**10-Minute Quick Start**](https://github.com/clevelandmusicco/HothouseExamples/wiki/10%E2%80%90Minute-Quick-Start) - Once you've got an assembled Hothouse pedal in-hand, this is your next stop. A guide that has you flashing the pedal and making noise in 10-minutes or less.
* [**List of Hothouse Examples**](https://github.com/clevelandmusicco/HothouseExamples/wiki/Hothouse-Examples) - A growing list of available examples, loosely-organized and with brief descriptions.
* [**Creating Your Own Effects**](https://github.com/clevelandmusicco/HothouseExamples/wiki/Creating-your-own-effects) - Ready to move on from the examples and roll your own effects? This page introduces the `create_new_proj.py` helper script and shares some basic DSP tips.
* [**Using the VS Code Dev Container**](https://github.com/clevelandmusicco/HothouseExamples/wiki/Using-the-VS-Code-Dev-Container) - Automated toolchain setup and isolated build environment in the VS Code IDE.
* [**Taking the Wampler Pedals Digital Pedal Course?**](https://github.com/clevelandmusicco/HothouseExamples/wiki/Using-the-Hothouse-With-Wampler-Pedals-'Build-Digital-Guitar-Effects'-Course) - Learn how to make the course examples (developed in Faust) to run on the Hothouse.
* [**About "Stereo" and "Mono" Audio Modes**](https://github.com/clevelandmusicco/HothouseExamples/wiki/About-%22Stereo%22-and-%22Mono%22-Audio-Modes) - _Mono-to-mono? Mono-to-stereo?_ What's all this then? Read about audio modes supported by the Hothouse and see code that implements each mode.
* [**Using the `build_examples.py` helper script**](https://github.com/clevelandmusicco/HothouseExamples/wiki/Using-the-build_examples.py-helper-script) - A brief explanation of how to use the helper script and why you might want to.
* [**Frequently Asked Questions**](https://github.com/clevelandmusicco/HothouseExamples/wiki/Frequently-Asked-Questions) - A growing list of questions and answers. Check here first if you're having trouble figuring something out.

## Open Source Hardware

The Hothouse is released as [Open Source Hardware](https://oshwa.org/resources/open-source-hardware-definition/) distributed under a [Creative Commons Attribution-ShareAlike 4.0 International license](https://creativecommons.org/licenses/by-sa/4.0/). If you're an avid DIYer familiar with the process of PCB fabrication using gerber, BOM, and CPL/Centroid files, you can find everything you need in the [open-source-pedals repo](https://github.com/clevelandmusicco/open-source-pedals). Whether you buy a retail kit or you get the boards fabricated and source the parts yourself, all the code in the HothouseExamples repo should work.

## Audio I/O and Signal Levels

Hardware facts worth knowing before you set gain staging in any effect. They come from the [open-source schematics](https://github.com/clevelandmusicco/open-source-pedals/tree/HEAD/hothouse), the datasheets linked below and libDaisy; none were measured on a pedal.

### Analog front end

In stereo wiring, left is the jack tip (`in[0]` / `out[0]`) and right is the ring (`in[1]` / `out[1]`).

| | Input | Output |
|-|-|-|
| Signal path | 2.2 µF coupling, 1 kΩ series with 1 nF to ground, unity-gain buffer, Daisy | Daisy, 3.3 kΩ / 2.2 nF low-pass (~22 kHz), unity-gain buffer, 100 Ω, 4.7 µF (100 kΩ to ground) |
| Impedance | ~1 MΩ (2 MΩ bias resistors to +5 V and ground) | ~100 Ω source |
| Gain | 0 dB | 0 dB in the passband |

The buffers (MCP6024) run from 5 V with a mid-supply bias, so they can swing about ±2.5 V. That exceeds the converters' range: the codec clips first. There is no analog gain control.

### Daisy Seed converters

libDaisy detects the board version and configures whichever codec it carries: AK4556 (original Seed), WM8731 (Seed 1.1) or PCM3060 (Rev 7 / Seed 2 DFM). Defaults are 24-bit at 48 kHz. In the audio callback ±1.0 is digital full scale, and output samples beyond it are hard-clamped.

| Level | Value | Source |
|-|-|-|
| Output at 0 dBFS | 1 Vrms | [Daisy Seed datasheet v1.0.5](https://www.electrokit.com/upload/product/41020/41020659/Daisy_Seed_datasheet_v1.0.5.pdf) (predates Rev 7) |
| Maximum input | 3.6 Vpp, "approx. 1Vrms" | Same datasheet |
| Rev 7 input full scale | ~3.7 Vpp | **Calculated**: [PCM3060](https://www.ti.com/lit/ds/symlink/pcm3060.pdf) full scale is 0.6 × VCC with a 10 kΩ input, with VCC = 4.5 V and 3.6 kΩ series resistors [as described by Daisy staff](https://community.daisy.audio/t/seed-audio-input-specs-on-data-sheet-rev-7/5987) |
| Rev 7 output at 0 dBFS | Not confirmed | |

As a working figure, **1.0 in code is about 1.4 to 1.8 V peak at the jack**, and a straight pass-through is close to unity gain ([forum bench test](https://community.daisy.audio/t/not-getting-line-levels-into-out-of-daisy-seed/2495), board version not stated).

### Gain staging for instrument level

* Instrument signals sit well below full scale. As a rule of thumb (it varies with pickups, playing and what feeds the pedal), expect peaks of 0.05 to 1 V, roughly 0.03 to 0.7 in code. 0.2 is a reasonable nominal peak to design around.
* Scale for nonlinear stages: divide by the nominal level before clipping or waveshaping and multiply by it afterwards. A stage that clips at ±1.0 otherwise puts out full scale, at least 14 dB above a 0.2 peak input.
* Set envelope follower sensitivity and thresholds relative to the same nominal level.
* Compare loudness against bypass with the knobs at noon, and keep boosts from running into the hard clamp.

## Third-Party Support

The Hothouse platform is supported by several popular DSP projects.

* [Faust](https://github.com/grame-cncm/faust) - Programming Language for Audio Applications and Plugins. The [faust2hothouse tool](https://github.com/grame-cncm/faust/tree/master-dev/architecture/hothouse) compiles a Faust DSP program for the Hothouse. The script produces a folder containing the C++ source code and a Makefile to compile it. It even implements MIDI over USB!
* [plugdata](https://plugdata.org/) - A visual programming environment for audio experimentation, prototyping and education. [plugdata is a free/open-source visual programming environment](https://github.com/plugdata-team/plugdata) based on pure-data. It allows you to create and manipulate audio systems using visual elements, rather than writing code. Exporting your Pd patch directly to the Hothouse is possible with plugdata, which uses [HVCC](https://github.com/Wasted-Audio/hvcc) and the [plugdata-heavy-toolchain](https://github.com/plugdata-team/plugdata-heavy-toolchain) to make the magic happen. Just select the Hothouse from the target board dropdown and you're off to the races!

| 💥 Also Good To Know 💥 |
|-------------------------|
| For the sake of simplicity, the examples in this repository are written with a focus on the use of [DaisySP classes](https://electro-smith.github.io/DaisySP/annotated.html) whenever available. There are lots of third-party libre and [open-source DSP libraries](https://search.brave.com/search?q=open+source+%28inpage%3Adsp+OR+inpage%3A%22digital+signal+processing%22%29+libraries&source=web) out there that provide more advanced processing, but using them can be complicated and daunting for the uninitiated. These examples are about demonstrating the use of the Hothouse itself with as little distraction as is reasonable. That's not to say there won't be more advanced projects added at a later date, though ... |
