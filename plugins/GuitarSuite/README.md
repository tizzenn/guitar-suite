# Guitar Suite — MPC host prototype

This is the first MPC SDK wrapper prototype. It is intentionally limited to input trim, output trim, dry/wet mix, and bypass so host integration can be validated before the larger DSP engine is introduced.

## Build

Build with the current official inMusic MPC Plugin Builder SDK. Follow its Getting Started guide and build/validation commands; do not compile this source as an ordinary desktop VST.

The SDK build tooling and headers are not vendored in this repository. Clone the official SDK, copy this folder to its `plugins/GuitarSuite` directory, then run `python tools/build.py plugins/GuitarSuite`. Confirm the exact command and validator output against the SDK version in use before treating the build as release-ready.

## Validation checklist

- [ ] SDK validator accepts the manifest and UI.
- [ ] Build succeeds for MPC Live II 32-bit ARM.
- [ ] Loads in MPC 3.11 Desktop as an External Plugin.
- [ ] Loads in MPC Live II with MPC OS 3.10.1+ and External Plugin Support enabled.
- [ ] Mono and stereo routing behave correctly.
- [ ] Parameter changes are smooth and state/preset recall works.
- [ ] No clipping or unexpected level changes at unity settings.
- [ ] CPU, memory, latency, and long-duration stability are measured on hardware.

This prototype is not the finished Guitar Suite sound engine.
