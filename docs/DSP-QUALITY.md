# DSP and Audio Quality Requirements

Quality is a measured and listened-to outcome, not a feature count.

## Cabinet response prototype

A bounded 512-tap time-domain FIR stage now sits at the end of the AmpPreamp
chain. Its impulse response is copied into fixed storage through an explicit
configuration call intended for a non-audio thread or safe setup boundary.
The sample loop uses fixed arrays only and performs no allocation or locking.
An identity impulse is used by default, so the stage is transparent until an
IR is supplied.

This is an engineering foundation, not a finished cabinet simulator:
- At 48 kHz, 512 taps cover only about 10.7 ms.
- The direct convolution cost grows linearly with tap count and must be profiled
  on the MPC ARM target before shipping useful IR lengths.
- No cabinet IR assets are bundled and no factory cabinet choices are exposed.
- A production-length cabinet engine will require measured ARM performance and
  likely a partitioned/block convolution implementation.

Tests verify impulse response, tap bounds, rejection of non-finite IR data,
identity fallback, and AmpPreamp integration. They do not establish sonic
quality or real-time performance on MPC Live II.

## Core requirements

- Floating-point internal processing with deliberate headroom.
- Oversampling for nonlinear stages where tests show aliasing is otherwise audible.
- High-quality anti-alias filtering with documented latency and CPU cost.
- Stable, smooth parameter changes.
- Correct gain staging and no accidental clipping between modules.
- Noise and hum handling that does not damage transients or tone.
- Correct mono/stereo behaviour and phase-aware parallel mixing.
- Sample-rate and block-size robustness.

## Nonlinear modelling

Investigate several approaches rather than committing prematurely:

- Carefully designed waveshaping and circuit-inspired nonlinear stages.
- Dynamic preamp and power-stage models with level-dependent response.
- Multi-stage saturation with controllable bias/asymmetry where musically useful.
- Neural amp models only after evaluating licensing, deployment constraints, memory, CPU, latency, and sound quality on MPC Live II.

Do not claim equivalence to commercial reference hardware without controlled listening tests.

## Cabinet and acoustic convolution

- Support high-quality impulse responses, with documented sample rate, length, channel format, and license.
- Provide sensible internal factory content only when redistribution rights are clear.
- Test convolution CPU and memory budgets on the actual device.
- Cabinet IRs represent cabinet/microphone capture responses; they do not replace amplifier saturation or dynamic amp modelling.
- Acoustic body modelling is a separate optional process and must not be confused with ordinary guitar cabinet simulation.

## Dynamics and instrument preservation

- Bass: preserve low-frequency fundamentals and offer parallel saturation.
- Spanish guitar and ukulele: preserve attack and natural body; resonance suppression must be controllable and avoid broad tonal damage.
- Electric guitar: retain playing dynamics and guitar-volume interaction where the model supports it.

## Validation protocol

For every major DSP module:

1. Unit-test numerical behaviour and edge cases.
2. Check frequency response, gain, phase, noise, and clipping.
3. Test aliasing with high-frequency and high-level signals.
4. Measure CPU, memory, and latency at target sample rates/block sizes.
5. Level-match blind or controlled listening comparisons.
6. Test single notes, chords, palm-muted notes, hard/soft picking, fingerstyle, bends, sustained notes, and silence/noise.
7. Repeat on MPC Live II hardware.

Maintain a test log with device, MPC OS, plugin build, sample rate, buffer/block size, CPU observation, latency, and listening notes.


## Initial soft-saturation and 2x oversampling prototype

The first nonlinear primitive is a normalized, symmetric tanh waveshaper with a bounded linear Drive multiplier. It is a building block for a preamp path, not a complete amplifier model.

Implemented:
- 2x oversampling around the nonlinear stage.
- 31-tap Blackman-windowed half-band FIR interpolation and decimation.
- Fixed-size per-channel history; no allocation or locking in the audio callback.
- 15 host-sample reported latency, with the dry path delayed by the same amount for phase-aligned Mix and Bypass.
- A spectral regression test using a 0.8-amplitude sine at 0.2 cycles/sample and Drive 16. The test requires the folded third-harmonic component at 0.4 cycles/sample to be at least 20 dB below the non-oversampled reference, while keeping the fundamental within 10%.

Known limitations:
- The spectral regression includes a stringent 20 dB alias-reduction point plus a broader sweep across three near-Nyquist third-harmonic frequencies, two input levels and all three waveshaper curves. It is still not a substitute for a high-rate offline reference or listening tests.
- CPU cost has not yet been measured on the MPC Live II processor. Desktop CI timings are not a substitute for target-device profiling.
- Its full-scale normalization raises small-signal gain as Drive increases; use Input and Output staging and level-matched comparisons when evaluating it.
- It still has no circuit-specific bias, tube-stage topology, phase inverter, output transformer, speaker-load interaction, or cabinet response.
- A separate envelope-based supply-sag approximation is now integrated after the oversampled preamp stage; it is deliberately not described as a complete valve power-stage model.
- No claim of commercial amp equivalence is made.

Next validation work:
1. Add frequency and input-level sweeps to the alias and passband tests.
2. Compare 2x and 4x alias rejection and CPU cost; retain 2x unless 4x gives an audible/meaningful improvement within the MPC CPU budget.
3. Measure peak/RMS gain and level-match listening tests before choosing defaults.
4. Add a preamp-stage model with level-dependent response and controls that remain musically predictable.
5. Profile on MPC Live II hardware and document real CPU headroom, latency, and stability.


## Second-order filter primitives

A real-time-safe RBJ biquad primitive is now available for the forthcoming amp signal chain:
- Low-pass and high-pass sections for pre/post distortion bandwidth shaping.
- Peaking EQ sections for the amp tone controls and focused voicing.
- Double-precision coefficient design with bounded sample rate, frequency, Q and gain inputs.
- Direct-form-II-transposed sample processing with fixed state, denormal flushing and non-finite recovery.
- Coefficients are designed/configured outside the sample loop; the audio callback only evaluates the filter recurrence.

The filters are unit-tested for DC rejection, high-frequency rejection, a +6 dB peaking response and recovery after invalid input. They are now used by the `AmpPreamp` signal path. Their stability and response still need broader sweeps and listening validation before being used for production amp voicings.


## First filtered amp-preamp chain

The `AmpPreamp` signal path now combines:
- Input high-pass filtering for low-frequency tightening before distortion.
- Preamp bandwidth limiting before the nonlinear stage.
- The existing 2x oversampled saturation primitive.
- Post-stage low-pass filtering and three broad bass/mid/treble peaking controls.

Its settings are bounded and filter coefficients are designed/configured at a block boundary, outside the per-sample processing loop. Coefficient changes are then linearly interpolated over 15 ms in the sample path to reduce discontinuities when switching amp voices. The sample path uses fixed state and no allocation. Regression coverage checks finite output, reset/silence stability and that a deliberately different voicing produces a measurable output change.

The MPC plugin wrapper now runs one `AmpPreamp` instance per channel. Its smoothed Drive parameter is passed per sample without recalculating filter coefficients in the audio loop; the oversampler supplies the 15-sample delayed dry signal used by Mix and Bypass. A regression test covers the dynamic-drive overload and dry-path latency. This is still only the first filtered preamp building block: it is not a complete amp model and has no dedicated power-stage dynamics, sag, cabinet IR or speaker interaction. The MPC SDK build and official validator must pass on this integration commit, and physical MPC Live II testing remains outstanding. The four metal voices must be built as genuinely different gain/dynamic/filter configurations and validated with reamping and listening, not just by assigning four EQ curves.


## Initial amp-voicing parameter sets

The `AmpVoicing.hpp` header now provides starting settings for Modern Tight, Modern Lead, Thrash Edge and Doom / Sludge, plus British Classic Crunch, Vintage Combo Breakup and Gritty Punk. DSP regression tests render the four metal configurations through the current filtered-preamp prototype and verify that each pair produces a measurable difference. These are deliberately labelled parameter-set prototypes: the current engine still shares one nonlinear topology and does not yet model separate circuit stages, power-stage dynamics, sag, speaker interaction or cabinets. The profiles are not yet exposed as selectable MPC presets and are not hardware-validated.


## Dynamic power-stage supply-sag prototype

A fixed-state `PowerStageSag` stage now follows the 2x-oversampled preamp saturation. It tracks signal envelope with separately configured attack/release times and applies bounded, level-dependent gain reduction as a lightweight supply-droop approximation. Its coefficients are configured outside the sample loop; processing performs no allocation or locking. The stage is explicitly not a valve circuit, phase inverter, output transformer or speaker-load model. Tests cover sustained-load gain reduction, release recovery and non-finite input containment. The sag profiles are starting points and require level-matched listening and MPC ARM profiling.


## Amp-voice transition smoothing

The RBJ biquad now supports fixed-duration coefficient interpolation. AmpPreamp applies new filter targets over 15 ms, while the MPC wrapper smooths each voice's base Drive over 20 ms and keeps the user Drive control as a 0–200% multiplier. This avoids an abrupt filter/gain retune when selecting a different voice without running two complete amp chains in parallel. Regression tests exercise a large low-pass retune for bounded, finite output. This is click-reduction work, not a substitute for listening tests on MPC hardware.

## Multiple nonlinear preamp curves

The oversampled preamp stage now supports three selectable waveshaper curves:
- Symmetric normalized tanh for smoother, even-handed saturation.
- Biased asymmetric tanh with zero-input offset compensation for a more uneven clipping response.
- A rational soft-clip curve with a firmer knee.

Amp voicings select among these curves as part of their starting settings; the oversampling and anti-alias filter remain common. The curves are bounded and have no dynamic allocation in the sample loop. Regression tests check asymmetry, zero-input DC behaviour, finite/bounded output at high Drive, and that the alternate curves differ from the symmetric baseline.

These are deliberately lightweight nonlinear topologies, not transistor/tube circuit simulations. Switching the selected curve is currently a topology change at the next safe settings boundary; it is not yet crossfaded between parallel nonlinear paths. They need level-matched DI reamping and listening before their voicing assignments or defaults can be considered final.

## Cascaded preamp gain stages

The oversampled nonlinear block now supports an optional second waveshaping stage after the first. Both stages run at the same 2x rate before the decimation filter, so the added stage does not add another 15-sample host latency. It is disabled by default in generic settings and selectively enabled in higher-gain, crunch, grunge, punk, and breakup voicings with separate stage-two Drive and curve settings.

Regression coverage checks that enabling the second stage changes the response, that both paths remain finite, and that all exposed voices retain their expected first-stage topology assignments. This is a more useful foundation for cascaded preamp gain than simply increasing a single Drive value, but it remains a pair of generic waveshapers rather than a circuit-specific multi-stage amplifier model. The extra nonlinear evaluations have not yet been profiled on MPC Live II; CPU measurement and level-matched DI reamping are required before finalizing these settings.

### Nonlinear topology transition handling

Primary and secondary saturation curves now morph between the three supported curves over the same 15 ms transition window used by the amp filters. The optional second stage also ramps its wet contribution and Drive when being enabled, disabled or retargeted. The morph uses fixed three-element weight arrays and fixed filter state; it adds no host-rate latency and allocates no memory in the audio callback. Regression tests exercise interrupted topology changes and stage-two activation/deactivation.

During a curve transition, more than one waveshaper may be evaluated for each oversampled point. This is a temporary CPU increase, and the worst-case transition cost has not yet been profiled on MPC Live II. The transition logic reduces abrupt changes; it does not prove that every rapid preset switch is perceptually click-free.

## Dedicated cabinet-tone stage

A speaker-response filter stage now sits after the amp tone controls and before the optional cabinet FIR. It provides bounded, smoothed high-pass and low-pass filtering plus broad body and presence shaping. Each amp voicing has its own starting cabinet-response settings. The stage is deliberately described as cabinet-tone approximation, not an impulse-response or physical speaker model. The short FIR remains an optional final coloration slot and still has no factory IR content.

Regression tests verify that changing cabinet response alters the output while keeping it finite. Frequency-response sweeps, measured cabinet IR comparisons, and level-matched listening are still required; the current filter shapes are engineering starting points, not final speaker matches.

## Hysteretic input noise gate

A lightweight input gate now sits before the amp preamp filters and nonlinear stages. It uses a smoothed envelope detector, separate open/close thresholds (hysteresis), a configurable attenuation floor, and independent detector/gain attack-release timing. The gate can be disabled completely and is designed to attenuate idle noise rather than hard-mute individual samples.

The MPC wrapper exposes Gate as a 0–100% control; factory programs use conservative starting amounts for higher-gain voices and leave clean programs disabled. The threshold is relative to the post-Input-trim signal, so users should set Input first and then adjust Gate just high enough to reduce idle noise without cutting sustained notes or soft picking. Regression tests cover disabled transparency, low-level attenuation, signal opening, hysteresis hold, release/closing, and non-finite recovery.

The gate is a downward expander prototype, not a studio denoiser. Its defaults still require testing with real pickups, the Yamaha AG03 MK2 input chain, and the user's actual noise floor.
