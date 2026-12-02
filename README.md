# NAVI

A streamlined Windows 98 / Y2K old-core edition of **Lain Phone** (`VST3` + `Standalone` audio plugin).

- **Designer:** Katuria (2026) — [katuria.fyi](https://katuria.fyi)
- **License:** [MIT](LICENSE)

## Features

- **Authentic Win98 Skeuomorphic UI:** `#C0C0C0` 3D bevelled controls, `#000080 → #1084D0` title bar, sunken CRT oscilloscope with lo-fi static grain & scanlines, and interactive menu/status bars.
- **Streamlined Controls:**
  - **Model:** 12 classic telephone, radio, and terminal device models (defaulting to `NAVI [接続]`).
  - **Mix:** 0%–100% latency-compensated dry/wet blend.
  - **Noise:** Analog line noise floor (hiss, 50Hz hum, carbon granule noise, rumble, whistle/buzz).
  - **Click:** Band-limited relay/digital click transients & packet-loss concealment (PLC) glitches.
  - **Crackle:** Pure Poisson-distributed static crackle bursts.
- **Enterprise-Grade DSP:** 2x polyphase IIR oversampled ADAA waveshaper, 4th/6th-order Butterworth line-band & peaking resonators, dual-release AGC compressor, and G.711 μ-law / dithered PCM / 1-bit CVSD codec simulation.

## Building (Windows)

Requires Visual Studio 2022 (MSVC), CMake, Ninja, and JUCE placed in `../external/JUCE`:

```bat
build.bat Navi_VST3
build.bat Navi_Standalone
build.bat NaviTests
```
