---
card_id: TC-032
title: Default optix init to vendored sources
level: L2
status: Done
owner: maintainers
created: 2026-12-07
related_adr: [ADR-0012]
related_task: [P1 — Product work]
related_inv: [INV-05]
---

# TC-032 Default optix init to vendored sources

## Goal

`optix init` without a dependency flag copies optix into `third_party/optix`.
FetchContent becomes an explicit opt-in through `--optix-fetchcontent`, and
`--optix-package` is unchanged.

## Basis

- Maintainer decision: the generated project should be self-contained by
  default; configure and build must not download into `build/_deps`.
- Vendor mode was added in TC-029 but remained opt-in.

## Design

1. **Change points**
   - `tools/optix_cli.py`: add `--optix-fetchcontent`, make vendor the
     no-flag default, and carry the mode through `ProjectSpec`.
   - `tests/check_optix_init.py`: default-vendor assertions and explicit
     FetchContent cases.
   - EN/ZH guide, `tools/README.md`, ADR-0012, FR-027, traceability,
     CHANGELOG, status, log, handoff.
2. **Approach**
   - `vendor = not (package or fetchcontent)`. Rendering prefers vendor, then
     package, then FetchContent.
   - Keep `--optix-vendor` as an explicit alias for the default so existing
     scripts remain valid.
   - The interactive prompt defaults to `vendor` and lists
     `vendor/fetchcontent/package`.
3. **Compatibility and impact**
   - The command line is additive: `--optix-fetchcontent` is new and
     `--optix-vendor` keeps working.
   - Generated projects change by default: they include `third_party/optix`
     and build offline. Users who want the previous layout opt in.
   - The global command must be reinstalled to pick up the new default.
4. **Rejected alternatives**
   - Keep FetchContent default and document vendor: does not satisfy the
     maintainer request.
   - Remove `--optix-vendor`: breaks scripts that already use it.
   - Separate `optix init --vendor` subcommand: unnecessary surface.
5. **Verification**
   - Red before the flag exists; green `check_optix_init` 13/13.
   - Default project builds offline with no `build/_deps` and passes CTest.
   - `--optix-fetchcontent` still emits FetchContent and `GIT_TAG`.
   - Reinstalled global command creates a vendored project by default.
   - Documentation gates and site build pass.

## Allowed files

- `tools/optix_cli.py`
- `tests/check_optix_init.py`
- `tools/README.md`
- `docs/guide/project-scaffolding.md`
- `docs/zh-CN/guide/project-scaffolding.md`
- `docs/adr/0012-project-scaffolding-tool.md`
- `docs/development/requirements.md`
- `docs/development/traceability.md`
- `docs/development-status.md`
- `docs/development-log.md`
- `CHANGELOG.md`
- `.ai/task-cards/TC-032-default-vendor.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261207-05.md`
- `.ai/sessions/INDEX.md`

## Actual changes / Deviations

- `vendor` is now the no-flag default; `fetchcontent` is a new
  `ProjectSpec` field selected by `--optix-fetchcontent`. `--optix-vendor`
  remains as an explicit alias.
- Interactive mode defaults to `vendor` and lists
  `vendor/fetchcontent/package`.
- Tests were updated first: 29 failures before the flag existed, then 13/13.
- The default project built offline (34/34, CTest 1/1, no `build/_deps`,
  `Hello, World!`); `--optix-fetchcontent` built 62/62 with CTest 1/1 and
  `build/_deps` present.
- Reinstalled `optix-cli`; the global command now creates a vendored project
  by default and FetchContent with the opt-in flag.
- Rebuilt `dist/`: wheel 11,058 bytes, sdist 15,862 bytes; `twine check`
  passed both.
- No deviation from the design.
