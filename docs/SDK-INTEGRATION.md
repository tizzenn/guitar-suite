# MPC Plugin Builder SDK Integration

## Official SDK pinned for the initial prototype

- Repository: https://github.com/inmusic-software/mpc-plugin-builder-sdk
- SDK release: **1.2**
- Reviewed upstream commit: `0e1866d2bb7d7527b4a1bde532aa754516bd0544`
- License: **MIT** (SDK repository license; bundled fonts in `tools/fonts/` have separate OFL terms).
- Project license remains **GPL-3.0-only**. Do not copy SDK files into this repository unless their individual license and attribution requirements are preserved.

This is a reviewed upstream revision for reproducibility. The CI workflow has built the reference example and Guitar Suite against this exact commit; physical-host validation remains outstanding. Before release, re-check upstream for fixes and deliberately update the pinned revision.

## Supported hardware and plugin format

The official SDK documentation lists MPC Live II in the 32-bit ARM MPC family. It builds the appropriate ARM32 library for MPC Live II and also supports the newer 64-bit MPC family from the same plugin source.

An MPC external plugin is a Linux shared library implementing the VST 2.4 binary interface, packaged in an MPC plugin folder with a `plugin.json` manifest and optional JSON UI skin files. It is not interchangeable with an ordinary desktop VST2 or VST3 binary.

Standalone external-plugin support requires MPC OS 3.10.1 or later, with Enable Enhancements and External Plugin Support enabled. Third-party plugins execute inside the MPC process without a sandbox and can destabilize or crash the host.

## Desktop validation

SDK 1.2 documents desktop builds for MPC 3.11 on Windows and macOS (Intel and Apple silicon). The official MPC 3.11 software guide also documents loading plugins built with the MPC Plugin SDK.

Desktop validation is an intermediate step, not proof of standalone compatibility. Confirm the installed MPC Desktop version before attempting this step; the user's actual Desktop build has not yet been confirmed.

## Build environment and official first test

The SDK Getting Started guide specifies:
- macOS, Windows, or Linux development machine.
- Python 3.9 or newer.
- The SDK build script downloads its Zig cross-compiler on first use (approximately 50 MB).
- Official reference build: `python tools/build.py examples/StereoDelay`.
- Desktop build: `python tools/build.py examples/StereoDelay --desktop`.
- Desktop installation: `python tools/mpc_local.py install examples/StereoDelay`.

The reference build must finish with its validator reporting OK before Guitar Suite integration is treated as SDK-verified.

## Host contract points that affect our implementation

- MPC effect inserts use two inputs and two outputs.
- Audio is 32-bit float, planar/non-interleaved, at 44.1 kHz.
- Process calls may contain fewer frames than the announced maximum.
- Processing is normally in place: read all input samples for a frame before writing output samples for that frame.
- The audio callback must not allocate, lock, log, access files, or block.
- Parameter changes may be concurrent with processing; use the SDK's parameter/state mechanisms.
- Effects receive no MIDI.
- The MPC does not open a plugin's own editor window; UI and Q-Link controls are described by JSON skins.
- The SDK framework handles denormals around process calls.

## Safe integration policy

- Treat the official inMusic repository at the pinned revision as the source of truth.
- Do not copy SDK implementation files into this GPL-3.0-only project unless their license explicitly permits that redistribution and all notices are retained.
- Keep the SDK as an external development dependency.
- Record the exact upstream commit used for every release build.
- Do not commit generated binaries, SDK toolchains, proprietary captures, IRs, or model weights.
- Keep our DSP implementation separate from SDK host glue.
- Build and test the upstream StereoDelay example before declaring the toolchain verified.
- Build Guitar Suite with the SDK's official scripts and require the SDK validator to finish OK.
- Validate first in MPC Desktop, then on physical MPC Live II.

## Current project evidence

- MPC Live II support and the minimum standalone firmware requirement: **documented upstream**.
- SDK 1.2 release and reviewed commit: **identified and pinned in this document**.
- MPC Desktop support: **documented upstream for MPC 3.11**.
- SDK reference example built by the repository's MPC SDK CI workflow: **passed**.
- Guitar Suite SDK build: **passed for ARM32 and ARM64** against SDK 1.2.
- Official validator: **0 errors, 0 warnings**; confirms all seven parameter handles are in range and the Gate Shift Q-Link maps to parameter 6.
- Latest validated source commit: `fa2ed94c`.
- [Latest gate-enabled MPC package artifact](https://github.com/tizzenn/guitar-suite/actions/runs/52836009104/artifacts/18275829535) (GitHub Actions retention: 14 days).
- MPC Desktop load: **not yet tested**.
- Physical MPC Live II load/audio/performance: **not yet tested**.

The next validation action is to install the ARM64 package on MPC Live II (or first load it in a supported MPC Desktop installation), then verify audio routing, Gate/Amp parameter behaviour, preset recall, bypass, CPU headroom, latency and long-duration stability.
