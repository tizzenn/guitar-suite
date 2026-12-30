# MPC Plugin Builder SDK Integration

## Verified upstream

- Official repository: https://github.com/inmusic-software/mpc-plugin-builder-sdk
- Upstream README: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/main/README.md
- Getting started: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/main/GETTING_STARTED.md
- Overview: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/main/docs/overview.md
- Supported devices: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/main/docs/supported-devices.md
- Legal notes: https://github.com/inmusic-software/mpc-plugin-builder-sdk/blob/main/docs/faq-and-legal.md

The SDK documentation currently states that MPC Live II is supported in the 32-bit ARM device family, and that standalone external-plugin support requires MPC OS 3.10.1 or later with External Plugin Support enabled.

## Actual plugin format

An MPC external plugin is a Linux shared library implementing the VST 2.4 binary interface, packaged in an MPC plugin folder with a `plugin.json` manifest and optional JSON UI skin files. It is not a normal Windows/macOS/Linux desktop VST2 binary. The SDK provides a C++ framework that abstracts the host interface.

For MPC Live II, the relevant target is the 32-bit ARM build. The SDK build tooling can produce device-specific binaries; use the official build scripts rather than inventing compiler flags or ABI settings.

## Desktop validation

The current SDK documents desktop builds for MPC 3.11, with Windows and macOS plugin builds. Desktop support is useful for early validation, but it does not replace testing on physical MPC Live II hardware. Confirm the installed MPC Desktop version before attempting this step.

## Development environment

The SDK's Getting Started guide specifies a Mac, Windows, or Linux development computer with Python 3.9+ and an AI coding agent. Its build script downloads the required Zig cross-compiler on first use.

The documented first check is to build the SDK's StereoDelay example using its official build script. Do this before adding custom DSP.

## Safe integration policy

- Treat the official inMusic repository as the source of truth.
- Do not copy SDK implementation files into this GPL-3.0-only project unless their license explicitly permits that redistribution and the resulting combination is compatible.
- Keep the SDK as an external development dependency or submodule only after reviewing its license and update policy.
- Record the exact upstream commit/tag used for every release build.
- Do not commit generated binaries, SDK toolchains, or proprietary assets.
- Keep our DSP implementation separate from the SDK wrapper wherever the SDK permits.
- Build and test the minimal SDK example before beginning the Guitar Suite audio engine.
- Third-party plugins execute in-process and can crash or destabilize MPC. Save projects and test incrementally.

## Confirmed project target

**Primary hardware:** Akai MPC Live II (32-bit ARM).

**Minimum documented standalone requirement:** MPC OS 3.10.1 or later, with Enable Enhancements and External Plugin Support enabled.

**Desktop test route:** MPC 3.11 Desktop or later with compatible SDK desktop build support, subject to the installed platform/version.

**Next engineering action:** obtain the current SDK, inspect its exact license and build scripts, build the upstream StereoDelay example, then create a minimal Guitar Suite plugin skeleton.
