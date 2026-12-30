# Guitar Suite — Quality Standard

**Status:** engineering standard for development; thresholds marked as targets are provisional until measured on MPC Live II.
**Scope:** every effect, instrument profile, preset, and release candidate.
**Principle:** a successful build is not evidence of good sound. An effect is not labelled validated or reference-grade until it passes the relevant technical and listening tests.

## 1. Evidence and provenance

Every effect must have a short design record containing:

- Intended audible behaviour and the problem it solves.
- DSP method and assumptions.
- Primary technical references (papers, books, standards, or well-documented open-source implementations).
- Provenance and licence of any source code, model weights, impulse responses, samples, or training captures.
- What is original, adapted, or externally supplied.
- Known limitations and controls that materially affect the sound.

Preferred foundations include Julius O. Smith's *Physical Audio Signal Processing* (CCRMA), DAFX literature, AES publications, and documentation/source from established open-source DSP projects. Neural Amp Modeler is a research/reference candidate for amplifier modelling, not an automatic dependency or a guarantee of MPC suitability.

Do not copy proprietary algorithms, factory presets, captures, IRs, or model weights without explicit permission and compatible licensing. A reference implementation may inform the design without being copied. Keep third-party notices and licence obligations with relevant assets.

## 2. Engineering requirements

### General audio correctness

- No NaN, infinity, denormal-related runaway, out-of-bounds access, or undefined behaviour for valid host inputs.
- Handle supported sample rates, block sizes, mono/stereo layouts, parameter automation, and reset/reprepare cycles.
- Smooth parameters where discontinuities could click; document intentionally stepped controls.
- Avoid unintended DC offset, clipping, channel imbalance, and gain jumps.
- Define latency and tail behaviour accurately for the host.
- Document headroom and nominal input/output levels. Never assume every instrument or mixer delivers the same level.

### Effect-specific measurements

Choose measurements appropriate to the effect; do not impose one THD target on effects whose purpose is distortion.

- **Linear effects (EQ, filters, clean delay paths):** frequency response, phase where relevant, gain accuracy, passband ripple, cutoff/Q accuracy, channel matching.
- **Nonlinear effects (drive, distortion, fuzz, amp stages):** transfer curves, harmonic spectrum, intermodulation, level-dependent response, aliasing, DC behaviour, and dynamic response.
- **Dynamics (compressors, gates, limiters):** threshold, ratio, attack/release, knee, detector behaviour, gain-reduction accuracy, recovery and pumping.
- **Time/modulation effects:** delay-time accuracy, modulation range/rate/depth, feedback stability, interpolation artefacts, stereo behaviour and noise.
- **Reverb/convolution/cabinets:** impulse-response integrity, frequency/time response, truncation/windowing artefacts, predelay, stereo correlation, CPU and memory.
- **Noise-sensitive stages:** noise floor and hum susceptibility at documented gain settings.

### Aliasing and oversampling

For nonlinear processing, measure alias products with swept sines and high-frequency test tones at multiple input levels. Compare base-rate processing against oversampled variants and a high-rate offline reference. Select oversampling/filter quality based on measured audibility, CPU and latency; do not add oversampling blindly to linear stages.

### Numerical robustness

Test NaN/Inf parameter inputs, extreme values, denormals, silence, full-scale and over-range signals, rapid automation, zero-frame blocks, and repeated prepare/reset. Clamp or reject invalid values at API boundaries and keep audio-thread work bounded and allocation-free.

## 3. Listening protocol

Every effect must be auditioned with level-matched comparisons. Loudness differences must not be mistaken for quality differences.

Test material should include:

- Electric guitar: clean picking, chords, palm-muted attacks, sustained notes, volume-knob changes and different pickup outputs.
- Spanish/classical guitar: fingerstyle, strumming, transients, body resonance and pickup piezo harshness where applicable.
- Bass: low fundamentals, note articulation, slap/pluck, sustained notes and clean-low-end preservation.
- Ukulele: strumming, fingerpicking, transient behaviour and pickup resonance.

Use dry/wet, bypass, and reference comparisons at matched perceived loudness. Test quiet and loud playing, single notes and dense chords, and more than one source. Keep source recordings and conditions documented so comparisons are repeatable.

Blind or ABX comparisons are valuable when practical, but are not a substitute for checking musical usefulness and absence of artefacts. Record listening findings, not just a pass/fail checkbox.

## 4. Reference comparisons

Compare against appropriate real-world reference equipment or software only when access and licensing permit. Match input level, output loudness, gain staging, cabinet/IR, sample rate, and other relevant settings. State where an exact match is not expected.

Do not claim equivalence to named commercial products from subjective resemblance alone. Distinguish behavioural reference, measured match (with documented tolerances), and blind listening result (with conditions and limitations).

## 5. MPC Live II constraints and validation

The target is MPC Live II using the official inMusic MPC Plugin Builder SDK and supported external-plugin format. Desktop success is an intermediate check, not proof of hardware compatibility.

For each release candidate, record on the actual MPC Live II:

- MPC OS and SDK/toolchain versions, plugin build identifier and hardware test date.
- Sample rate, buffer/block conditions and routing.
- CPU load under representative and worst-case presets.
- Memory use, load time, latency and any reported tail.
- Stability during extended playback, preset changes, automation, bypass and project save/reopen.
- Audio artefacts, glitches, dropouts, crashes or parameter-state failures.

No effect is hardware-validated until tested on the physical target. If hardware testing is unavailable, label the result **desktop-tested only**.

## 6. Quality levels

- **Experimental:** builds and runs in its current test environment; sound and edge cases are not yet fully validated.
- **Technically validated:** relevant automated tests and measurements pass; no known critical defects; listening review is documented.
- **MPC validated:** technically validated plus tested on physical MPC Live II for CPU, memory, latency, stability and sound.
- **Reference:** MPC validated, repeatable comparisons against declared references completed, and listening results documented. This is a high bar, not a marketing adjective.

A preset inherits the status of its weakest critical processing component and must also pass its own gain-staging, clipping, and musical-use checks.

## 7. Release gates

A release must not be promoted merely because CI is green. Required gates:

1. Unit, regression and robustness tests pass.
2. Effect-specific measurement suite passes and results are archived.
3. Listening review is completed and recorded.
4. Presets are checked for safe levels, headroom, noise and unintended clipping.
5. SDK plugin build and manifest/UI validation pass.
6. Physical MPC Live II validation is complete, or the release is explicitly marked desktop-only.
7. Dependencies, licences, third-party notices and asset provenance are reviewed.

## 8. Test reports

Store reproducible reports under docs/quality/ or an equivalent test-artifact location. Each report should identify the commit, build configuration, test signals, sample rate, measurement method, expected tolerance, actual result and reviewer. Keep raw plots/audio captures where useful and legally distributable.

## 9. Foundational references

- Julius O. Smith, *Physical Audio Signal Processing*, Stanford CCRMA: https://ccrma.stanford.edu/~jos/pasp/
- DAFX — Digital Audio Effects research and publications: https://www.dafx.de/
- Audio Engineering Society (AES): https://www.aes.org/
- Neural Amp Modeler source and documentation (research/reference candidate): https://github.com/sdatkinson/NeuralAmpModeler

These references are starting points, not endorsements of every implementation or proof that a technique will fit the MPC hardware.
