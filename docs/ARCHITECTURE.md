# Architecture

## Guiding principle

One instrument-aware processor with reusable DSP modules, not four disconnected products. Instrument profiles configure sensible defaults and signal conditioning; they do not prevent cross-instrument experimentation.

## Signal-flow model

The engine should represent a user-editable directed signal graph. The initial reference chain is:

1. Input trim, metering, channel handling.
2. Instrument conditioning (optional profile module).
3. Dynamics and tone-shaping modules.
4. Drive and nonlinear amplifier stages.
5. Cabinet/IR convolution where appropriate.
6. Time, modulation, filter, and spatial effects.
7. Parallel/dry paths and output trim/limiting protection.

The final graph must support serial and parallel paths, bypass, parameter smoothing, deterministic preset recall, and safe reconfiguration without audio-thread allocation.

## Instrument profiles

### Electric guitar
Amp/preamp and power-stage behaviour, cabinet IRs, speaker/mic options, overdrive, distortion, fuzz, wah, modulation, delay, reverb, filters.

### Spanish/classical guitar
Transparent input conditioning, optional high-pass and notch/resonance control, transient-preserving dynamics, subtle saturation, acoustic tone shaping, ambience. Body modelling is optional and must not be enabled by default without a clear benefit.

### Bass
Preserve fundamentals; offer clean and parallel processed paths, bass-oriented dynamics and saturation, optional amp/cab voicing, octave and filter effects. Avoid high-pass or cabinet defaults that remove useful low end.

### Ukulele
Dedicated acoustic profile with selectable soprano/concert/tenor/baritone voicings as starting points, piezo/resonance management, transient preservation, dynamics, tonal shaping, ambience, and creative effects. Do not assume all ukuleles use the same pickup or tuning.

### Universal
No instrument-specific corrective processing unless explicitly enabled.

## User experience

- Quick: six to eight context-sensitive macro controls, consistent mappings where practical.
- Advanced: module-level controls and chain editing.
- Studio: detailed routing, parallel processing, IR and advanced parameter access.

Preset metadata should include instrument compatibility, style, gain character, tags, loudness-matched preview notes (where available), and required resources. Presets must not depend on unlicensed third-party captures or IRs.

## MPC integration

Use the official Akai MPC Plugin SDK and the exact supported target ABI/toolchain documented by Akai. Map the most useful macros to MPC Q-Links. Respect host parameter automation/state recall and plugin lifecycle requirements documented by the SDK.

Do not assume standard desktop VST compatibility means standalone MPC compatibility. Keep DSP core independent of host glue so it can be unit-tested, while the shipping wrapper remains the MPC SDK target.

## Real-time safety

- No heap allocation, file I/O, locks, or unbounded work on the audio thread.
- Smooth parameters and avoid zipper noise.
- Handle sample-rate changes, block-size changes, mono/stereo layouts, reset, and state restoration.
- Bound CPU use and convolution/model resource loading.
- Fail safely when optional resources are missing.
- Provide deterministic fallback settings and avoid denormal-related CPU spikes where relevant.
