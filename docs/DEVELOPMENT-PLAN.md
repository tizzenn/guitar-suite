# Development Plan

## Milestone 0 — foundation and SDK verification
- [x] Establish product direction and target hardware.
- [x] Record MPC Plugin SDK as the primary plugin route.
- [x] Define instrument profiles, workflow modes, and sound-quality principles.
- [x] Obtain and inspect the official MPC Plugin SDK 1.2 and its license; keep the SDK external to this repository.
- [x] Confirm MPC Live II support, minimum MPC OS 3.10.1, ARM32/ARM64 targets, VST-style ABI wrapper, packaging, and deployment procedure from official documentation.
- [x] Confirm SDK 1.2 desktop build support; the installed MPC Desktop version and actual desktop loading still need confirmation.
- [x] Pin SDK 1.2 to upstream commit `0e1866d2bb7d7527b4a1bde532aa754516bd0544` in CI.

## Milestone 1 — minimal host integration
- [x] Build the official StereoDelay reference example through the pinned SDK.
- [x] Build Guitar Suite for ARM32 and ARM64 and pass the official validator (0 errors, 0 warnings).
- [x] Produce and upload a validated MPC plugin package as a CI artifact.
- [ ] Load and validate in MPC Desktop.
- [ ] Install and validate on physical MPC Live II.
- [ ] Verify audio input/output, parameter changes, preset/state recall, bypass, and plugin lifecycle on a real host.
- [ ] Record CPU, memory, latency, and stability on target hardware.

## Milestone 2 — DSP foundation
- [x] Create the host-independent DSP core and unit-test harness.
- [x] Implement input trim, smoothed gain, RBJ filters, finite-value guards, and stereo-safe processing.
- [x] Define real-time callback rules: fixed storage, no allocation/locks, bounded work, and latency-aligned dry/wet paths.
- [x] Add regression coverage for alias reduction, filter response, topology changes, cabinet-tone response, and all fourteen amp-voice configurations.
- [x] Add allocation-free input/output peak and RMS metering in the DSP core, with finite-safe ballistics and dB conversion.\n- [ ] Expose meter values in the MPC host UI and calibrate levels on physical MPC Live II.
- [ ] Measure baseline and worst-case CPU on MPC Live II.

## Milestone 3 — acoustic and bass foundations
- [ ] Implement transparent acoustic conditioning.
- [ ] Add optional resonance control and transient-preserving dynamics.
- [ ] Add bass-safe parallel processing and saturation.
- [ ] Validate Spanish guitar, ukulele, and bass input cases.

## Milestone 4 — electric amp and cabinet engine
- [x] Implement a 2x oversampled nonlinear preamp stage with three selectable generic curves.
- [x] Add an optional second cascaded gain stage inside the same oversampled block.
- [x] Smooth curve, filter and second-stage activation/Drive transitions without adding host-rate latency.
- [x] Add an envelope-based supply-sag approximation.
- [x] Add dedicated per-voice cabinet-tone filtering and a bounded 512-tap FIR foundation.
- [x] Expose fourteen amp-voicing parameter sets and fourteen editable factory programs in the MPC wrapper.
- [ ] Implement circuit-specific preamp and power-stage behaviour beyond generic waveshaping and sag.
- [ ] Implement production-length partitioned cabinet IR convolution and licensed/original factory IR content.
- [ ] Compare 2x/4x oversampling and validate aliasing/dynamic response on hardware.
- [ ] Level-match the factory programs using DI reamping and controlled listening.

## Milestone 5 — effects and workflow
- [ ] Add modulation, filters, delay, reverb, compression, and creative effects.
- [x] Add an adjustable hysteretic input noise gate to the electric amp prototype.
- [ ] Implement Quick, Advanced, and Studio workflows.
- [ ] Implement Q-Link macro mapping and preset management.
- [ ] Prototype Style Morph and validate transition costs.

## Milestone 6 — content and release hardening
- [ ] Create a smaller high-quality preset core before expanding toward 80–120.
- [ ] Audit all IRs, captures, libraries, and other content licenses.
- [ ] Run regression, performance, and long-duration stability tests.
- [ ] Document installation, limitations, and supported MPC OS versions.

## Release gates

No milestone is considered complete based only on compiling or passing the SDK validator. A release candidate must load and behave correctly on physical MPC Live II, meet measured performance limits, and pass documented listening and stability tests. The current Guitar Suite build is an engineering prototype, not yet MPC-validated or reference-grade.
