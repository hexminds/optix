---
card_id: TC-029
title: Add a vendored optix dependency mode to optix init
level: L2
status: Done
owner: maintainers
created: 2026-12-07
related_adr: [ADR-0012]
related_task: [P1 — Product work]
related_inv: [INV-05]
---

# TC-029 Add a vendored optix dependency mode to optix init

## Goal

`optix init --optix-vendor` generates a project whose optix sources live at
`third_party/optix`, so configure and build need no network and no
`build/_deps` download. The existing FetchContent and `find_package` modes are
unchanged.

## Basis

- ADR-0012 (amended by this card) and FR-027.
- Maintainer request: put optix under the source tree instead of downloading
  into `build/`.
- Maintainer choices: `third_party/optix` and a source copy, not a submodule.

## Change level and rationale

L2. A new CLI flag and a new generated CMake path are added; the public
scaffolding surface grows but existing flags keep their behavior.

## Design (mandatory before coding)

1. **Change points and files**
   - `tools/optix_cli.py`: add `--optix-vendor` (mutually exclusive with
     `--optix-package`), a `vendor` field on `ProjectSpec`, a CMake vendor
     block, and a `vendor_sources()` helper.
   - `tests/check_optix_init.py`: one vendor case.
   - `docs/guide/project-scaffolding.md` and the `zh-CN` mirror: flag, layout,
     and offline-build notes.
   - ADR-0012 amendment, FR-027 evidence, traceability, status, log, handoff,
     CHANGELOG.
2. **Approach**
   - The generated root CMakeLists sets `OPTIX_BUILD_TESTS`, `OPTIX_BUILD_EXAMPLES`,
     `OPTIX_BUILD_BENCHMARKS` and `OPTIX_INSTALL` to `OFF`, then calls
     `add_subdirectory(third_party/optix EXCLUDE_FROM_ALL)`.
   - `vendor_sources()` detects a local checkout from the module location
     (`<module>/../..` contains `CMakeLists.txt` and `src/optix_parser.c`). If
     present, it copies the allowlist `CMakeLists.txt`, `LICENSE`, `cmake/`,
     `include/`, `src/` with `shutil`. Otherwise it downloads
     `https://github.com/hexminds/optix/archive/refs/tags/<tag>.tar.gz` with
     `urllib` and extracts the same allowlist with `tarfile`, rejecting paths
     outside it.
   - Copying goes through a temporary directory and then `copytree`, so a
     failed download does not leave a half-written project. `--force` replaces
     an existing `third_party/optix`.
   - The interactive dependency question gains `vendor`; the tag question also
     applies to vendor downloads.
3. **Compatibility and impact**
   - Default FetchContent and `--optix-package` are unchanged.
   - Vendor mode adds roughly the size of the optix source tree to the
     generated project, but no runtime dependency and no new library code.
   - The generated project must still enable C and CXX because optix compiles
     both.
4. **Rejected alternatives**
   - Git submodule: needs Git and `--recursive` clones; not self-contained.
   - `src/vendor` or root `vendor`: less conventional for C/C++ than
     `third_party`.
   - Symlink or `FETCHCONTENT_SOURCE_DIR_OPTIX`: keeps the `build/_deps` layout
     and is not portable.
5. **Verification**
   - Red then green: `python tests/check_optix_init.py` (13 cases).
   - Generated vendor project configures and builds with networking unused,
     then passes CTest 1/1.
   - A copy of `optix_cli.py` outside the repository exercises the download
     path against `v0.1.0`.
   - `check_docs`, `doc_version --check`, `check_context_budget`, VitePress.

## Allowed files (whitelist)

- `tools/optix_cli.py`
- `tests/check_optix_init.py`
- `docs/adr/0012-project-scaffolding-tool.md`
- `docs/guide/project-scaffolding.md`
- `docs/zh-CN/guide/project-scaffolding.md`
- `docs/development/requirements.md`
- `docs/development/traceability.md`
- `docs/development-status.md`
- `docs/development-log.md`
- `CHANGELOG.md`
- `.ai/task-cards/TC-029-vendor-optix-sources.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261207-04.md`
- `.ai/sessions/INDEX.md`

## Test plan (written before implementation)

- Added case: `init --optix-vendor --yes` writes
  `third_party/optix/include/optix/optix.h` and
  `third_party/optix/src/optix_parser.c`, emits
  `add_subdirectory(third_party/optix EXCLUDE_FROM_ALL)`, and emits no
  FetchContent.
- Red stage: the case fails because the flag does not exist.
- Green stage: 13/13 cases.
- Manual: configure/build/CTest the vendor project with no
  `FETCHCONTENT_SOURCE_DIR_OPTIX` and no download in the build tree; inspect
  `build/_deps` is absent.

## Acceptance

- [x] Red stage observed
- [x] Green stage 13/13
- [x] Vendored project builds and passes CTest offline
- [x] Download path works from a copy outside the repository
- [x] FetchContent and package modes unchanged
- [x] Documentation gates and site build pass

## Documents to synchronize

- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] ADR-0012, FR-027, traceability
- [x] EN/ZH guide
- [x] `CHANGELOG.md`
- [x] Session handoff and both indexes

## Actual changes / Deviations (fill in on completion)

- `tools/optix_cli.py`: added `io` and the vendor helpers. The first download
  attempt passed the HTTP response directly to `tarfile`, which raised `seek`;
  the fix buffers the archive in `io.BytesIO` before extraction.
- The vendor block also forces `OPTIX_INSTALL` off so a consumer install does
  not install the vendored library.
- `--force` replaces an existing `third_party/optix`; the guide states this.
- No deviation from the approved design.
