---
card_id: TC-027
title: Add an optix init project scaffolding tool
level: L3
status: Done
owner: maintainers
created: 2026-12-07
related_adr: [ADR-0012]
related_task: [P1 — Product work]
related_inv: [INV-05]
---

# TC-027 Add an optix init project scaffolding tool

## Goal

After this task, `python tools/optix init [DIRECTORY]` creates a layered C or
C++ CMake project that builds against optix and passes its CTest smoke test.
The command prompts for project name, language, build system, and dependency
mode; every answer can be supplied as a flag, and `-y` accepts defaults.

## Basis

- Scope: `docs/development/scope.md` -> Out of scope (library-level prompting
  and code generation); amended by this card and ADR-0012.
- Requirement: FR-027 in `docs/development/requirements.md`.
- Design: ADR-0012 (Accepted).
- Existing integration facts: `README.md` -> Installation (FetchContent and
  `optix::static`), `cmake/optix-config.cmake.in`, `src/CMakeLists.txt`.

## Change level and rationale

L3. The tool extends the product surface beyond the library and its packaging,
and it adds interactive prompting and project generation to the project scope.
ADR-0012 is Accepted by the maintainer's explicit request in this turn.

## Design (mandatory before coding)

1. **Change points and files**
   - `tools/optix`: new Python 3 standard-library CLI with `init`; argparse
     subcommands, prompt helpers, name validation, and a build-system registry.
   - `tests/check_optix_init.py`: new end-to-end gate that invokes the tool in
     temporary directories and asserts the generated tree.
   - `.github/workflows/ci.yml`: run the new gate next to `check_docs.py`.
   - `docs/guide/project-scaffolding.md` and its `docs/zh-CN` mirror: user
     documentation for the command.
   - `docs/.vitepress/config.ts` and `docs/.vitepress/locales/zh-CN.ts`: add
     the page to both locale sidebars.
   - ADR, scope, requirements, traceability, status, log, handoff, CHANGELOG.
2. **Approach**
   - `init` resolves a `ProjectSpec` (name, lang, build system, dependency mode,
     tag) from flags, then prompts only for unanswered fields when stdin is a
     terminal; `-y` and non-TTY input take defaults.
   - `BUILD_SYSTEMS` maps `cmake` to a renderer that returns a path-to-content
     mapping. Adding Meson later means adding one renderer entry, not changing
     the CLI.
   - The CMake renderer emits a root `CMakeLists.txt`, `src/app.*`,
     `src/main.*`, `include/<name>/app.*`, `tests/CMakeLists.txt`,
     `tests/test_app.*`, `.gitignore`, and `README.md`.
   - FetchContent is the default; `--optix-package` emits
     `find_package(optix 0.1 CONFIG REQUIRED)`. Both modes select
     `optix::static` when present and fall back to `optix::optix`.
   - The tool never deletes files. It refuses a non-empty target unless
     `--force` is given, and writes UTF-8 with `\n` endings.
3. **Compatibility and impact**
   - No library source, public header, ABI, or installed artifact changes.
   - New CLI surface: `optix init` flags and exit codes; documented in both
     locales. `optix` as a command name is confined to the repository tool.
   - New gate adds a CI step; existing CTest is unaffected.
4. **Rejected alternatives**
   - Shell script: not portable to the supported Windows matrix.
   - Committed static template directory: cannot prompt, validate, or switch
     dependency mode without duplicating trees.
   - Packaged `pyproject.toml` entry point: extra packaging metadata and an
     install step for no first-version benefit.
5. **Verification**
   - `python tests/check_optix_init.py` (red first, then green).
   - Generated C and C++ projects configure, build, and pass `ctest` with
     `-DFETCHCONTENT_SOURCE_DIR_OPTIX=<checkout>`.
   - A package-mode project configures and builds against a staged install.
   - `check_docs.py`, `doc_version.py --check`, `check_context_budget.py`, and
     the VitePress build.

## Allowed files (whitelist)

- `tools/optix`
- `tests/check_optix_init.py`
- `.github/workflows/ci.yml`
- `docs/adr/0012-project-scaffolding-tool.md`
- `docs/adr/README.md`
- `docs/README.md`
- `docs/development/scope.md`
- `docs/development/requirements.md`
- `docs/development/traceability.md`
- `docs/guide/project-scaffolding.md`
- `docs/zh-CN/guide/project-scaffolding.md`
- `docs/.vitepress/config.ts`
- `docs/.vitepress/locales/zh-CN.ts`
- `docs/development-status.md`
- `docs/development-log.md`
- `.ai/task-cards/TC-027-project-scaffolding-tool.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261207-01.md`
- `.ai/sessions/INDEX.md`
- `CHANGELOG.md`

## Explicitly forbidden

- Editing library sources, headers, tests, CTest registration, or build targets.
- Installing the tool with the library or adding a runtime dependency.
- Hand-editing generated site output.
- Changing files outside the whitelist; general prohibitions in `AGENTS.md` §8.

## Test plan (written before implementation)

- Added: `tests/check_optix_init.py` with cases for C layout, C++ layout,
  FetchContent tag, package mode, non-empty refusal, `--force`, unsupported
  build system, invalid name, `init --help`, and non-TTY defaults.
- Red stage: `python tests/check_optix_init.py` fails because `tools/optix`
  does not exist (all cases error with a missing-file exit).
- Green stage: the same command passes every case.
- Failure paths: non-empty directory, invalid name, unsupported build system,
  malformed flag values.

## Acceptance

- [x] Red stage: `python tests/check_optix_init.py` failed all 11 cases with 34 assertions before `tools/optix` existed.
- [x] Green stage: the same command passed 11/11 after implementation.
- [x] Full verification per AGENTS.md §2.2 (CLI-visible behavior row): success and failure cases in the gate, docs synced, generated C/C++/package builds and CTest run.
- [x] Generated projects build and pass CTest in FetchContent and `find_package` modes.
- [x] Controlled documents version-bumped once in this task.
- [ ] Commit message includes type prefix and anchor: no commit was authorized in this session.
- [x] No new compiler warnings: no library C/C++ file changed.

## Documents to synchronize

- [ ] `docs/development-status.md`
- [ ] `docs/development-log.md`
- [ ] `docs/development/scope.md`, `requirements.md`, `traceability.md`
- [ ] `docs/adr/README.md`, `docs/README.md`
- [ ] `docs/guide/project-scaffolding.md` (EN + ZH), sidebars
- [ ] `CHANGELOG.md`

## Actual changes / Deviations (fill in on completion)

- Added `tools/optix` with `init`, an argparse command surface, prompt helpers,
  name validation, non-empty refusal, `--force`, a CMake renderer registry, and
  C/C++ templates.
- Added `tests/check_optix_init.py` (11 cases) and wired it into CI next to
  `check_docs.py`.
- Added the English and Chinese scaffolding guides and both sidebar entries.
- Updated ADR-0012, the ADR index, scope, requirements (FR-027), traceability,
  the document map, CHANGELOG, status, log, card index, and handoff.
- **Deviation**: the first C++ project emitted `LANGUAGES CXX` and CMake failed
  with `No known features for C compiler` because optix compiles C sources.
  The renderer now emits `LANGUAGES C CXX` for a C++ project and the test
  asserts it. This is an implementation detail, not a change to the accepted
  decision.
- No commit was made; the working tree is left for review.
