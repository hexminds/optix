---
title: Technology Selection
doc_id: TECH-SELECTION
version: 0.3
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: true
---

# Technology Selection

Decisions about the languages, build systems, package metadata, documentation stack, and verification tools used by optix. Each decision records why it was chosen and what was rejected.

## Language

**C99 or later, plus a C++20 wrapper.** The library core is C so it can be embedded in C projects and in systems without a C++ runtime. `src/CMakeLists.txt` requests `c_std_99` publicly and `cxx_std_20` privately for `optix_cpp.cpp`. Public headers use `extern "C"` guards so C++ consumers see the C ABI.

Rejected: a C++-only implementation (violates the C99 target and INV-07); a C89 implementation (no `stdint.h`/`stdbool.h` guarantees needed by `optix_types.h`).

## Runtime dependencies

**None.** Only the C standard library is used. Allocators, validators, type converters, and callbacks are supplied by the caller through function pointers defined in installed headers. This is INV-05 and INV-08.

Rejected: a third-party argument parser (defeats the project), a third-party string/vector library (introduces a runtime dependency and breaks embedded use).

## Build and packaging

| Tool | Role | Evidence |
| --- | --- | --- |
| CMake 3.20+ | Primary build, install, package config, CTest registration | `CMakeLists.txt`, `src/CMakeLists.txt`, `tests/CMakeLists.txt` |
| pkg-config | Consumer discovery through `optix.pc` | `optix.pc.in` |
| Conan | Package recipe and CMake property bridge | `conanfile.py` |
| vcpkg | Port metadata | `vcpkg.json` |
| xmake | Direct build and package recipe | `xmake.lua`, `xmake-package.lua` |
| Meson | Alternative build definition | `meson.build`, `meson_options.txt` |

CMake owns the canonical source list (`OPTIX_SOURCES`) and public header list. The other definitions mirror it; when they drift, CMake is the reference and the other files must be corrected.

Rejected: Bazel and Premake (not used by the existing consumer base, and would add a second canonical source list without benefit).

## Documentation

**VitePress 1.6.4** publishes the user site from `docs/index.md`, `docs/guide/`, `docs/api/`, and `docs/examples/`. The internal engineering baseline in `docs/development/` is excluded through `srcExclude`. `vitepress-plugin-llms` 1.14.0 generates LLM-friendly output. The site is built with **Node.js 24 LTS and npm** (`docs/package-lock.json`, `npm ci`, `npm run docs:build`); Bun is no longer used. Node is VitePress's reference runtime and is already required on developer machines.

Rejected: Doxygen as the primary site (the existing hand-written guides carry more usage context than generated API pages); keeping internal engineering pages in the published tree (mixes two audiences); Bun or pnpm/Yarn for the site (an extra JavaScript toolchain without a measured benefit; see ADR-0011).

## Verification tooling

- **CTest** drives 25 standalone test executables registered in `tests/CMakeLists.txt`.
- **cmocka 2.0.2** (Apache-2.0) is vendored under `tests/vendor/cmocka/` as a static library for all default tests. It was chosen for C99/MSVC support, fixtures, typed assertions, and honest failure exit codes; it is a test-only dependency and is not installed or linked into the library. `FetchContent` was rejected to keep CI offline-capable after the unused googletest fetch was removed.
- **Python 3 standard library** drives `tests/check_docs.py`, `tests/doc_version.py`, and `tools/check_context_budget.py`. They use `argparse`, not a third-party CLI library.
- **CI** uses GitHub Actions with a 7-job matrix including ASan and UBSan runs (`.github/workflows/ci.yml`).

Rejected: Unity (weaker typed-assert/mock story), Criterion (fork isolation is awkward on the MSVC job), GoogleTest (C++ framework for a C99 library), and pytest/third-party CLI frameworks for the gates (would violate INV-05 for helper scripts).

## Versioning

The library is at `0.1.0` in `CMakeLists.txt`, `conanfile.py`, `vcpkg.json`, `xmake-package.lua`, and `meson.build`.
