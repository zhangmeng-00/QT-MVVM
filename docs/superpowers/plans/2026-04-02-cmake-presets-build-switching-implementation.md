# CMake Presets Build Switching Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make x86/x64 and Debug/Release switching reliable from both VS Code and the command line by standardizing on CMake Presets and isolated build directories.

**Architecture:** CMake Presets owns generator, architecture, Qt path, and binary directory selection. `CMakeLists.txt` stops mutating generator platform and only validates that the selected preset and the resolved toolchain agree.

**Tech Stack:** CMake, Visual Studio 2019 generator, VS Code CMake Tools, Qt 5.15.2 MSVC builds

---

### Task 1: Normalize Preset Definitions

**Files:**
- Modify: `CMakePresets.json`

- [ ] **Step 1: Write the failing reproduction command**

Run: `cmake --build "build" --config Release --target ALL_BUILD`
Expected: fail with a mismatched platform combination if the wrong cached tree is reused.

- [ ] **Step 2: Update configure presets**

Set:
- `binaryDir` to `build/vs2019-x86` and `build/vs2019-x64`
- `architecture` to `Win32` and `x64`
- matching Qt `CMAKE_PREFIX_PATH`

- [ ] **Step 3: Update build presets**

Keep four named build presets for `debug` and `release` across both architectures.

- [ ] **Step 4: Re-run configure commands**

Run:
- `cmake --preset vs2019-x86`
- `cmake --preset vs2019-x64`

Expected: each configure generates into its own binary directory.

### Task 2: Remove Conflicting Project-Level Platform Control

**Files:**
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Remove manual generator platform mutation**

Delete project logic that sets `CMAKE_GENERATOR_PLATFORM` and linker machine flags from `ARCH`.

- [ ] **Step 2: Add validation checks**

At configure time, validate:
- `ARCH=x86` maps to a 32-bit generator
- `ARCH=x64` maps to a 64-bit generator
- x86 does not point at the x64 Qt package
- x64 does not point at the x86 Qt package

- [ ] **Step 3: Re-run configure to verify checks stay green**

Run:
- `cmake --preset vs2019-x86`
- `cmake --preset vs2019-x64`

Expected: configure succeeds with matching preset/toolchain combinations.

### Task 3: Force VS Code Onto Presets

**Files:**
- Modify: `.vscode/settings.json`
- Optional cleanup: `.vscode/cmake-variants.json`

- [ ] **Step 1: Configure CMake Tools to use presets**

Set `cmake.useCMakePresets` to `always`.

- [ ] **Step 2: Remove settings that imply variant-driven directory selection**

Drop `cmake.buildDirectory` if it only exists for `${variant:ARCH}` expansion.

- [ ] **Step 3: Leave variants unused or remove them**

Keep or remove `.vscode/cmake-variants.json`, but the active path must no longer depend on it.

- [ ] **Step 4: Verify VS Code now targets preset directories**

Expected: configure/build logs should reference `build/vs2019-x86` or `build/vs2019-x64`, not the shared root `build`.

### Task 4: Verify Build Entry Points

**Files:**
- No source changes

- [ ] **Step 1: Verify x86 configure/build entry points**

Run:
- `cmake --preset vs2019-x86`
- `cmake --build --preset vs2019-x86-debug`
- `cmake --build --preset vs2019-x86-release`

- [ ] **Step 2: Verify x64 configure/build entry points**

Run:
- `cmake --preset vs2019-x64`
- `cmake --build --preset vs2019-x64-debug`
- `cmake --build --preset vs2019-x64-release`

- [ ] **Step 3: Record actual blockers separately from platform mismatch**

If builds fail after configure, separate platform-selection issues from unrelated compile/runtime environment issues such as missing Qt tools.
