# DSP and Audio Quality Requirements

Quality is a measured and listened-to outcome, not a feature count.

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
