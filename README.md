# Guitar Suite

A high-quality, multi-instrument audio effects plugin designed primarily for standalone Akai MPC hardware, with the MPC Live II as the first target.

**Project status:** fourteen selectable amp voicings, three 2x-oversampled nonlinear curves, an optional cascaded second gain stage, smoothed topology transitions, adjustable hysteretic input gate, filter/EQ, dedicated cabinet-tone shaping, envelope-based sag approximation, and a short cabinet FIR prototype are in the repository. DSP regression CI is passing. The SDK 1.2 build and official validator have passed on the first nonlinear-topology revision; the cabinet-tone/cascaded-stage revision has now passed a fresh SDK 1.2 build and official validator (0 errors, 0 warnings), with ARM32 and ARM64 plugin binaries packaged. No physical MPC Live II listening or performance validation has been completed.

## Product goals

- Studio-grade sound quality before effect-count marketing.
- Straightforward **Quick**, **Advanced**, and **Studio** workflows.
- Distinct profiles for electric guitar, Spanish/classical guitar, bass, and ukulele, plus a universal mode.
- Broad musical coverage: rock, pop, grunge, singer-songwriter, metal, funk, blues, indie, punk, jazz, soul, ambient, and experimental sounds.
- A curated initial target of roughly 80–120 genuinely distinct presets, subject to listening and performance validation.
- MPC-native workflow, including Q-Link-friendly parameter mapping and preset recall.
- Efficient real-time processing, low latency, controlled aliasing, and robust stability on MPC hardware.

## Platform and plugin format policy

The primary target is the **official inMusic MPC Plugin Builder SDK** and its MPC-compatible external-plugin format/build target. This is not interchangeable with an ordinary desktop VST2 or VST3 binary.

The first hardware target is **MPC Live II**. The SDK supports the 32-bit ARM MPC family, including Live II, and documents MPC Desktop builds. The workflow is to validate a minimal plugin in MPC Desktop first, then test on actual MPC Live II hardware. A desktop build is a development aid, not proof of standalone compatibility.

This policy remains in force until a demonstrably better option is found and verified on the target hardware.

> SDK availability, supported MPC OS versions, ABI/toolchain requirements, packaging, and redistribution terms must be verified against the current official Akai SDK documentation before implementation. Do not guess these details or commit SDK binaries/source without permission to redistribute them.

## Instrument profiles

- **Electric guitar:** amp and power-stage modelling, cabinet/IR processing, drive, distortion, fuzz, modulation, delay, reverb, filters.
- **Spanish/classical guitar:** transparent acoustic conditioning, resonance control, transient preservation, dynamics, tonal shaping, ambience, creative processing.
- **Bass:** clean low-frequency preservation, compression, parallel saturation, bass-oriented amp/cab options, octave and filter effects.
- **Ukulele:** dedicated acoustic voicing, piezo/resonance management, transient preservation, dynamics, ambience, and creative effects.
- **Universal:** flexible processing without instrument-specific correction.

Profiles are starting configurations, not restrictions. Any suitable effect may be used on any instrument.

## Workflow

- **Quick:** a small, consistent set of performance controls.
- **Advanced:** editable modules and signal-chain settings.
- **Studio:** detailed routing, parallel paths, IR selection, and advanced processing.

Style Morph is a planned feature for smooth transitions between compatible sounds. Its feasibility and CPU/memory cost must be validated on hardware.

## Sound-quality principles

1. Prioritize listening tests over preset count.
2. Use oversampling and anti-aliasing where nonlinear processing requires them.
3. Preserve pick/finger transients and instrument dynamics.
4. Keep bass fundamentals intact when adding saturation.
5. Make acoustic body/resonance modelling optional and avoid artificial coloration by default.
6. Level-match comparisons and test multiple playing techniques.
7. Measure latency, CPU, memory, noise, and stability on the target device.
8. Treat neural approaches (including NAM-style models) as candidates only if their licensing, runtime cost, latency, and sound quality are acceptable.

## Repository layout

```
.
├── README.md
├── LICENSE
├── CMakeLists.txt
├── include/guitarsuite/dsp/
├── src/dsp/
├── tests/dsp/
├── plugins/GuitarSuite/
├── .github/workflows/
└── docs/
    ├── ARCHITECTURE.md
    ├── DSP-QUALITY.md
    ├── PRESETS-AND-UX.md
    └── DEVELOPMENT-PLAN.md
```

## License

The project is intended to be licensed under **GPL-3.0-only**. Third-party SDKs, libraries, impulse responses, captures, and presets retain their own licenses; GPL licensing of this repository does not grant rights to redistribute those assets.

## Current milestone

**Milestone 2 — DSP foundation / Milestone 4 — electric amp engine:** the MPC SDK reference build and Guitar Suite validator have passed on an earlier revision; DSP core tests are passing on the latest implementation. Current work is expanding the tested cascaded nonlinear preamp toward a complete amp + cabinet chain. The four dedicated metal voicings and the broader classic amp palette are specified in [AMP-VOICING-PLAN.md](docs/AMP-VOICING-PLAN.md). Hardware validation on MPC Live II remains outstanding.
