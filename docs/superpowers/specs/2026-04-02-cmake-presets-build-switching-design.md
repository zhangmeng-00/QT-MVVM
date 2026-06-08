# CMake Presets Build Switching Design

## Goal

Make the project switch cleanly between 32-bit and 64-bit builds, while supporting both `Debug` and `Release`, from both VS Code CMake Tools and the command line.

## Problem

The project currently mixes two configuration models:

- VS Code `cmake-variants.json`
- manual `ARCH` logic in `CMakeLists.txt`

That combination allows the same `build` directory to be reused across incompatible generator platforms. Once a Visual Studio build tree is configured for one platform, reusing it for the other platform causes errors such as `Release|x64` not existing in a `Win32` solution.

## Decision

Use `CMakePresets.json` as the single source of truth for:

- generator selection
- architecture selection
- Qt toolchain path selection
- build directory selection
- named build entry points

Architecture-specific binary directories will be:

- `build/vs2019-x86`
- `build/vs2019-x64`

`Debug` and `Release` remain Visual Studio multi-config configurations inside each architecture directory.

## Configuration Model

Two configure presets:

- `vs2019-x86`
- `vs2019-x64`

Four build presets:

- `vs2019-x86-debug`
- `vs2019-x86-release`
- `vs2019-x64-debug`
- `vs2019-x64-release`

VS Code will be configured to always use CMake Presets so it does not fall back to `cmake-variants.json`.

## CMake Changes

- Remove the `CMAKE_GENERATOR_PLATFORM` override from `CMakeLists.txt`
- Keep a lightweight `ARCH` cache variable only as a validation hint
- Add configuration-time checks so `ARCH`, Visual Studio platform, and Qt path do not drift apart

This ensures platform selection happens where CMake expects it: at preset/generator selection time, not inside project logic.

## Verification

Successful verification means:

- `cmake --preset vs2019-x86`
- `cmake --build --preset vs2019-x86-debug`
- `cmake --build --preset vs2019-x86-release`
- `cmake --preset vs2019-x64`
- `cmake --build --preset vs2019-x64-debug`
- `cmake --build --preset vs2019-x64-release`

all resolve to the correct architecture-specific build directory and no longer fail with a platform-combination mismatch in `ZERO_CHECK.vcxproj`.
