---
title: Operations
doc_id: OPERATIONS
version: 0.8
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
| C++ compiler | C++20, only for C++ consumers of the `extern "C"` headers | `include/optix/optix.h` |
| CMake | 3.20+ | `CMakeLists.txt` |
| Python 3 | Standard library only, for local gates | `tools/check_docs.py` and friends |
| Node/VitePress | Only for the documentation site | `docs/package.json` |

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Primary CMake options (from `CMakeLists.txt`): `OPTIX_BUILD_SHARED`, `OPTIX_BUILD_STATIC`, `OPTIX_BUILD_TESTS`, `OPTIX_BUILD_EXAMPLES`, `OPTIX_BUILD_BENCHMARKS`, `OPTIX_INSTALL`, `OPTIX_WERROR`. Defaults are recorded in `README.md` §Build Options. CMake is the only build definition (ADR-0015).

## Test

```bash
cmake -B build -DOPTIX_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

`tests/CMakeLists.txt` registers 20 C test binaries (including `test_main.c`), each built against the vendored cmocka 2.0.2 framework under `tests/vendor/cmocka/` (Apache-2.0, static `optix-cmocka` target, no network fetch). `CMakeLists.txt` detects the required platform headers and functions with standard CMake checks.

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

`check_docs.py` validates frontmatter, unique document ids, ADR numbering, relative links, index coverage, referenced identifiers, the English-only rule, locale parity, and technology-selection sync. The English-only rule scans every text file and fails on CJK outside the allowlist (`README.zh-Hans.md`, `docs/guide/unicode.md`, `docs/api/unicode.md`, `docs/zh-*`, `docs/.vitepress/locales/zh-*`, and the gitignored cross-repo dropbox `.ai/inbox/`). Locale parity requires a `docs/zh-Hans/` counterpart for every published English page. `check_tech_selection_sync()` requires every ADR declaring `tech_selection:` in frontmatter to have a matching section in `docs/development/tech-selection.md` with all four elements and at least two complete fenced code blocks (or `N/A: <reason>`).

## Install and package layout

`cmake --install build` installs headers from `include/optix/` to `${CMAKE_INSTALL_INCLUDEDIR}/optix`, the shared and/or static library, and:

| Artifact | Generated from |
| --- | --- |
| `optix-config.cmake` | `cmake/optix-config.cmake.in` |
| `optix-config-version.cmake` | `write_basic_package_version_file` |
| `optix-targets.cmake` | `install(EXPORT optix-targets ...)` with namespace `optix::` |

The config template includes `optix-targets.cmake` and declares `check_required_components(optix)`. Imported targets are `optix::optix` (shared) and `optix::static` (static). Consumer examples use FetchContent and add_subdirectory — see `README.md` §Installation.

## CI

`.github/workflows/ci.yml` runs a 7-job matrix: Linux GCC Debug/Release, Linux Clang Debug, Linux Clang ASan, Linux Clang UBSan, macOS Clang (arm64 native), and Windows MSVC. The macOS job uses `macos-latest` with no Intel-specific runner label and asserts `uname -m == arm64` before building; per [`ADR-0016`](../adr/0016-macos-arm64-supported-target.md), `arm64` (Apple Silicon) is approved into scope with native `arm64` verification pending an observed green run, and `x86_64` remains a compatibility target. `.github/workflows/docs.yml` builds the VitePress site. Both target the `master` branch, which is also the required initial branch for this repository.

## Local environment constraints (as of 2026-12-04)

This section records observations from one development machine for reproducibility. It is **not** a project requirement: contributors may use GCC, Clang, macOS, or a different Visual Studio version. Machine-specific tool inventories are kept in gitignored local notes, not in this repository.

- `cmake`, `ctest`, and `cl` are not on PATH in the recorded shell. A full Release build (CMake 4.3.1 + Ninja + MSVC 14.52, `/W4`, zero warnings), 22/22 CTest cases, `cmake --install` to a staging prefix, and a downstream `find_package(optix)` consumer linking `optix::optix` and `optix::static` were executed on 2026-12-04.
- The Visual Studio CMake generator does not work in the sandbox because `reg.exe` is blocked; `-G Ninja -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl` is the working form. `Launch-VsDevShell.ps1` sets the MSVC `INCLUDE`/`LIB` but not the Windows SDK paths, which must be added manually. Machine details are in the gitignored `.local/environment.md`, never in tracked documents.
- `docs/node_modules` was installed with `npm install --no-package-lock` and `npx vitepress build` produced 149 HTML pages plus a sitemap with zero dead links and zero warnings. Both locales were checked in the built output: `<html lang>` is `en`/`zh-Hans`, and `hreflang` carries `en`, `zh-Hans`, and `x-default`. `srcExclude` excludes `development/**`, `process/**`, `plan/**`, `adr/**`, `README.md`, `development-status.md`, and the translation tracker.
- `vitepress preview` caches its file list: rebuilding while the server is running makes the new asset hashes return 404 and pages render unstyled. Stop the server before building, then restart it.
- Measured gate results and boot-token counts are recorded in `docs/development-status.md`; do not copy them from an earlier run.

## Release checklist

1. Confirm version consistency across `CMakeLists.txt` and `pyproject.toml` (both currently `0.1.0`) and the tagged release.
2. Run Debug and Release CTest on a machine with CMake, plus `python tools/verify.py`.
3. Build the VitePress site to verify `srcExclude` and links.
4. Update `CHANGELOG.md`, `docs/development-status.md`, and `tracking/development-log.md`.
5. Obtain explicit commit/tag authorization before any Git operation; `master` tracks `origin/master`.
