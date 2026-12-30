# Guitar Suite — MPC host prototype

Guitar Suite targets the Akai MPC Plugin SDK 1.2 and MPC Live II standalone. It is not a generic desktop VST build.

## Current signal path

- Input trim with smoothed gain.
- Input high-pass and preamp bandwidth filtering.
- 2x oversampled nonlinear saturation.
- Envelope-based supply-sag approximation with attack/release behaviour.
- Output low-pass and broad bass/mid/treble shaping.
- Latency-aligned dry/wet Mix and smoothed Bypass.
- Stereo processing with one fixed DSP instance per channel.

The MPC interface exposes fourteen selectable amp-voicing parameter sets and fourteen editable factory programs, including four dedicated metal directions: Modern Tight, Modern Lead, Thrash Edge and Doom / Sludge. These are DSP prototypes, not finished circuit models.

## Not yet implemented or validated

- Circuit-specific multi-stage preamp and power-amp models.
- Phase-inverter, output-transformer and speaker-load interaction.
- Cabinet impulse-response loading and convolution.
- Performance profiling and listening validation on physical MPC Live II.
- Long-duration hardware stability and preset/state-recall verification.

Do not interpret the envelope-based sag approximation as a complete valve power-stage model, or the voicing parameter sets as commercial amplifier clones.

## Selectable amp voices and factory programs

The MPC wrapper now exposes thirteen selectable DSP voicings through an MPC choice parameter and a menu overlay: Modern Tight, Modern Lead, Thrash Edge, Doom / Sludge, British Classic Crunch, Vintage Combo Breakup, Gritty Punk, American Clean, Blackface Clean, British Chime, British Hot-Rod Lead, American Modern High Gain and Boutique Smooth Overdrive and Grunge. Grunge is a separate raw, mid-forward alternative voice with a looser low end than the tight metal channels. The selected voicing updates both stereo amp channels at the start of the processing block, not inside the sample loop.

Fourteen initial factory programs are included as editable starting points, one per voicing, including Grunge Wall. The Drive control is a 0–200% multiplier over each voice's own base gain, so selecting a clean voice does not inherit the high-gain saturation of a metal preset. These are parameter-set prototypes, not finished independently modelled amplifiers. Switching voicings currently changes filter and sag settings; it does not yet switch distinct nonlinear circuit topologies or cabinet IRs.

## Cabinet response status

A configurable 512-tap mono FIR foundation is now integrated at the end of each channel's amp chain. IR data is copied into fixed storage through a setup/configuration call, outside the audio callback. The default response is identity. This is only a short-response prototype (about 10.7 ms at 48 kHz); it is not yet a useful full-length cabinet IR library or a partitioned convolution engine. No IR files are bundled, and no cabinet selector is exposed in the MPC UI.

## Build

Build with the pinned official inMusic MPC Plugin Builder SDK 1.2. The SDK is intentionally not vendored in this repository. Follow its Getting Started guide and use its build and validation tooling.

## Validation checklist

- [x] Official SDK validator accepts the current plugin package (latest successful run is linked from the repository Actions tab).
- [x] Build succeeds for the SDK's supported MPC ARM targets.
- [ ] Load and test in MPC Desktop.
- [ ] Load and test on physical MPC Live II with MPC OS 3.10.1+ and External Plugin Support enabled.
- [ ] Verify mono/stereo routing, parameter changes, state/preset recall and bypass.
- [ ] Measure CPU, memory, latency and long-duration stability on hardware.

This remains an engineering prototype until the physical-device release gates are complete.
