# Development Plan

## Milestone 0 — foundation and SDK verification
- [x] Establish product direction and target hardware.
- [x] Record MPC Plugin SDK as the primary plugin route.
- [x] Define instrument profiles, workflow modes, and sound-quality principles.
- [ ] Obtain and inspect the current official Akai MPC Plugin SDK package and license.
- [x] Confirm MPC Live II support, minimum MPC OS 3.10.1, 32-bit ARM target, VST2.4 ABI wrapper, packaging, and deployment procedure from official documentation.
- [x] Confirm from SDK 1.2 and MPC 3.11 documentation that desktop builds are supported; the installed MPC Desktop version still needs confirmation.
- [ ] Record SDK version and toolchain reproducibly.

## Milestone 1 — minimal host integration
- [ ] Build the smallest valid SDK example without custom DSP.
- [ ] Load and validate in MPC Desktop.
- [ ] Install and validate on physical MPC Live II.
- [ ] Verify audio input/output, parameter changes, preset/state recall, bypass, and plugin lifecycle.
- [ ] Record CPU, memory, latency, and stability.

## Milestone 2 — DSP foundation
- [x] Create initial host-independent DSP core and unit-test harness.
- [ ] Complete input/output trim, meters, smoothing, filters, and safe gain staging (input/output trim, smoothing, RBJ filters, the first filtered preamp, and an envelope-based supply-sag prototype are integrated in the MPC wrapper; meters, broader parameter controls, and hardware validation remain).
- [ ] Establish real-time thread-safety rules and automated tests.
- [ ] Measure baseline CPU and latency.

## Milestone 3 — acoustic and bass foundations
- [ ] Implement transparent acoustic conditioning.
- [ ] Add optional resonance control and transient-preserving dynamics.
- [ ] Add bass-safe parallel processing and saturation.
- [ ] Validate Spanish guitar, ukulele, and bass input cases.

## Milestone 4 — electric amp and cabinet engine
- [x] Prototype a 2x oversampled nonlinear stage and integrate the first filtered preamp chain into the MPC wrapper; 4x comparison, circuit-specific modelling beyond the initial sag approximation, and cabinet IR remain.
- [ ] Compare modelling approaches through controlled listening.
- [ ] Implement cabinet IR convolution after resource and CPU budgets are known.
- [ ] Validate dynamic response and aliasing on hardware.

## Milestone 5 — effects and workflow
- [ ] Add modulation, filters, delay, reverb, compression, and creative effects.
- [ ] Implement Quick, Advanced, and Studio workflows.
- [ ] Implement Q-Link macro mapping and preset management.
- [ ] Prototype Style Morph and validate transition costs.

## Milestone 6 — content and release hardening
- [ ] Create a smaller high-quality preset core before expanding toward 80–120.
- [ ] Audit all IRs, captures, libraries, and other content licenses.
- [ ] Run regression, performance, and long-duration stability tests.
- [ ] Document installation, limitations, and supported MPC OS versions.

## Release gates

No milestone is considered complete based only on compiling. A release candidate must load and behave correctly on physical MPC Live II, meet measured performance limits, and pass documented listening and stability tests.
