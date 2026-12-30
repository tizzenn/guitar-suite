# Guitar Suite — MPC standalone effect prototype

Guitar Suite targets the official inMusic MPC Plugin Builder SDK 1.2 and standalone Akai MPC hardware. It is not a generic desktop VST3 plugin.

## Current signal path

1. Stereo input trim with smoothed gain.
2. Adjustable hysteretic input noise gate with a smoothed attenuation floor.
3. Input high-pass and preamp bandwidth filtering.
4. 2x oversampled nonlinear preamp stage with three selectable generic curves: symmetric tanh, asymmetric tanh and firmer rational soft clipping.
5. Optional second cascaded waveshaping stage, also inside the 2x oversampled block.
6. Envelope-based supply-sag approximation with attack/release behaviour.
7. Output low-pass and broad bass/mid/treble amp tone controls.
8. Dedicated cabinet-tone shaping: speaker-band high/low cuts, body and presence filters.
9. Optional short 512-tap cabinet FIR response slot; identity by default and no bundled IR assets.
10. Latency-aligned dry/wet Mix and smoothed Bypass.

The reported nonlinear-stage latency remains 15 host samples. Filter, curve and second-stage activation/Drive transitions are smoothed over approximately 15 ms. The plugin uses fixed DSP state and no dynamic allocation in the sample-processing path.

## Amp voices and factory programs

Fourteen selectable parameter-set voices and fourteen editable factory programs are exposed through the MPC choice parameter and menu overlay:

- Modern Tight
- Modern Lead
- Thrash Edge
- Doom / Sludge
- British Classic Crunch
- Vintage Combo Breakup
- Gritty Punk
- American Clean
- Blackface Clean
- British Chime
- British Hot-Rodded Lead
- American Modern High Gain
- Boutique Smooth Overdrive
- Grunge

The four dedicated metal directions are Modern Tight, Modern Lead, Thrash Edge and Doom / Sludge. Grunge is a separate raw, mid-forward alternative voice with a looser low end than the tight metal channels.

Voices can select different nonlinear curves and optional cascaded gain settings, and each has distinct preamp, sag and cabinet-tone starting points. These are still parameter-set models on a shared DSP engine, not independent circuit simulations or commercial amplifier clones. The second stage is a generic waveshaper, not a physical tube stage.

The Drive control is a 0–200% multiplier over each voice's own base gain. Gate is a 0–100% threshold control, referenced to the post-Input-trim signal; factory programs use conservative amounts for high-gain voices and leave clean voices off. Factory programs include a starting Output trim, but their loudness has not yet been level-matched by controlled DI reamping.

## Cabinet status and limitations

The dedicated cabinet-tone filters provide a useful speaker-band starting response but are not a measured cabinet/microphone capture. The 512-tap FIR foundation is configurable outside the audio callback, but at 48 kHz it covers only about 10.7 ms. It is not a production-length cabinet IR engine, no IR files are bundled, and no IR selector is exposed in the MPC UI.

Still not implemented:
- Circuit-specific preamp stages, phase inverter, valve power-stage and output-transformer models.
- Speaker-load interaction and measured cabinet/microphone IR library.
- Production-length partitioned convolution.
- Advanced routing.

## Build and install

The current successful SDK 1.2 build produces both ARM32 and ARM64 plugin binaries. **MPC Live II uses the ARM64 binary.**

- [Download the validated MPC SDK package](https://github.com/tizzenn/guitar-suite/actions/runs/52836009104/artifacts/18275829535)
- The package is a GitHub Actions artifact, not a public release; GitHub retains it for 14 days.
- Copy the generated plugin output folder into the MPC drive's `VST2 Plugins` folder, following the SDK's install notes.
- On the MPC, use MPC OS 3.10.1 or later and enable External Plugin Support / Enhancements as required by the device settings.

## Validation

- [x] Host-independent DSP regression tests pass, including multi-frequency/level alias sweeps, nonlinear curves, interrupted transitions, cabinet tone response, gate behaviour and all fourteen amp-voice configurations.
- [x] Official inMusic MPC Plugin SDK 1.2 build succeeds for ARM32 and ARM64.
- [x] Official package validator: 0 errors, 0 warnings.
- [ ] Load and test in MPC Desktop.
- [ ] Load and test on physical MPC Live II.
- [ ] Verify mono/stereo routing, parameter changes, state/preset recall and bypass on hardware.
- [ ] Measure CPU, memory, latency and long-duration stability on hardware.
- [ ] Level-match all factory programs with DI reamping and listening tests.

This remains an engineering prototype until the physical-device and sonic-validation gates are complete.
