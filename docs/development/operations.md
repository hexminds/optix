---
title: Operations
doc_id: OPERATIONS
version: 0.5
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Operations

Build, test, install, CI, and release facts for optix. Commands assume a POSIX shell unless stated otherwise; Windows equivalents use the same CMake generator flags.

## Prerequisites

| Requirement | Version | Source |
| --- | --- | --- |
| C compiler | C99 or later (GCC 4.8+, Clang 3.0+, MSVC 2015+) | `README.md` §Prerequisites |
| C++ compiler | C++20, only for `src/optix_cpp.cpp` and C++ consumers | `CMakeLists.txt` |
| CMake | 3.20+ | `CMakeLists.txt` |
| Python 3 | Standard library only, for local gates | `tools/check_docs.py` and friends |
| Node/VitePress | Only for the documentation site | `docs/package.json` |

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Primary CMake options (from `CMakeLists.txt`): `OPTIX_BUILD_SHARED`, `OPTIX_BUILD_STATIC`, `OPTIX_BUILD_TESTS`, `OPTIX_BUILD_EXAMPLES`, `OPTIX_BUILD_BENCHMARKS`, `OPTIX_INSTALL`, `OPTIX_WERROR`. Defaults are recorded in `README.md` §Build Options.

Alternative build definitions exist in `meson.build` (`meson_version >= 0.60.0`), `xmake.lua`, `conanfile.py`, and `vcpkg.json`. CMake owns the canonical source list; treat the others as mirrors.

## Test

```bash
cmake -B build -DOPTIX_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

`tests/CMakeLists.txt` registers 24 C test binaries (including `test_main.c`) plus the C++20 `test_cpp` target (25 CTest entries). Every default test uses the vendored cmocka 2.0.2 framework under `tests/vendor/cmocka/` (Apache-2.0, static `optix-cmocka` target, no network fetch); `CMakeLists.txt` detects the required platform headers and functions with standard CMake checks. `test_quick.c` provides a fast subset through `CMakeLists_test_quick.cmake` and is independent of cmocka.

Local documentation and governance gates (or run `python tools/verify.py --docs-only`):

```bash
python tools/check_docs.py --selftest && python tools/check_docs.py
python tools/doc_version.py --selftest && python tools/doc_version.py --check
python tools/check_copyright.py --selftest && python tools/check_copyright.py
python tools/check_commit_msg.py --selftest
python tools/gen_ai_index.py --check
python tools/check_context_budget.py --selftest && python tools/check_context_budget.py --boot
```

The `.githooks/pre-commit` hook runs all eleven checks, and `.githooks/commit-msg` runs `tools/check_commit_msg.py`. Both are opt-in per clone: `git config core.hooksPath .githooks`.

`check_docs.py` validates frontmatter, unique document ids, ADR numbering, relative links, index coverage, referenced identifiers, and the English-only rule: it scans every text file in the repository and fails on CJK characters outside the Unicode-example allowlist (`docs/guide/unicode.md`, `docs/api/unicode.md`) and the localized user site (`docs/zh-*`, `docs/.vitepress/locales/zh-*`). It also enforces locale parity: every published English page under `docs/` must have a `docs/zh-Hans/` counterpart at the same relative path, and every Chinese page must have an English original.

## Install and package layout

`cmake --install build` installs headers from `include/optix/` to `${CMAKE_INSTALL_INCLUDEDIR}/optix`, the shared and/or static library, and:

| Artifact | Generated from |
| --- | --- |
| `optix-config.cmake` | `cmake/optix-config.cmake.in` |
| `optix-config-version.cmake` | `write_basic_package_version_file` |
| `optix-targets.cmake` | `install(EXPORT optix-targets ...)` with namespace `optix::` |
| `optix.pc` | `optix.pc.in` |

The config template includes `optix-targets.cmake` and declares `check_required_components(optix)`. Imported targets are `optix::optix` (shared) and `optix::static` (static). Consumer examples use FetchContent, add_subdirectory, xmake, Conan, and vcpkg — see `README.md` §Installation.

## CI

`.github/workflows/ci.yml` runs a 7-job matrix: Linux GCC Debug/Release, Linux Clang Debug, Linux Clang ASan, Linux Clang UBSan, macOS Clang, and Windows MSVC. `.github/workflows/docs.yml` builds the VitePress site. Both target the `master` branch, which is also the required initial branch for this repository.

## Local environment constraints (as of 2026-12-04)

This section records observations from one development machine for reproducibility. It is **not** a project requirement: contributors may use GCC, Clang, macOS, or a different Visual Studio version. Machine-specific tool inventories are kept in gitignored local notes, not in this repository.

- `cmake`, `ctest`, and `cl` are not on PATH in the recorded shell. A full Release build (CMake 4.3.1 + Ninja + MSVC 14.52, `/W4`, zero warnings), 22/22 CTest cases, `cmake --install` to a staging prefix, and a downstream `find_package(optix)` consumer linking `optix::optix` and `optix::static` were executed on 2026-12-04.
- The Visual Studio CMake generator does not work in the sandbox because `reg.exe` is blocked; `-G Ninja -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl` is the working form. `Launch-VsDevShell.ps1` sets the MSVC `INCLUDE`/`LIB` but not the Windows SDK paths, which must be added manually. Machine details are in the gitignored `.local/environment.md`, never in tracked documents.
- `docs/node_modules` was installed with `npm install --no-package-lock` and `npx vitepress build` produced 149 HTML pages plus a sitemap with zero dead links and zero warnings. Both locales were checked in the built output: `<html lang>` is `en`/`zh-Hans`, and `hreflang` carries `en`, `zh-Hans`, and `x-default`. `srcExclude` excludes `development/**`, `process/**`, `plan/**`, `adr/**`, `README.md`, `development-status.md`, `development-log.md`, and the translation tracker.
- `vitepress preview` caches its file list: rebuilding while the server is running makes the new asset hashes return 404 and pages render unstyled. Stop the server before building, then restart it.
- Measured gate results and boot-token counts are recorded in `docs/development-status.md`; do not copy them from an earlier run.

## Release checklist

1. Confirm version consistency across `CMakeLists.txt`, `conanfile.py`, `vcpkg.json`, `xmake-package.lua`, and `meson.build`; all currently declare `0.1.0`.
2. Run Debug and Release CTest on a machine with CMake, plus the seven local gates.
3. Build the VitePress site to verify `srcExclude` and links.
4. Update `CHANGELOG.md`, `docs/development-status.md`, and `docs/development-log.md`.
5. Obtain explicit commit/tag authorization before any Git operation; the repository is not yet initialized.
