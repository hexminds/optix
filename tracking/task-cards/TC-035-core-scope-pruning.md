---
card_id: TC-035
title: Prune Optix to core C11 CLI parsing, i18n, and optix init
level: L2
status: Done
owner: maintainers
created: 2026-12-15
related_adr: [ADR-0015]
related_task: [core-pruning]
related_inv: [INV-01, INV-03, INV-04, INV-05, INV-07]
---

# TC-035 Prune Optix to core C11 CLI parsing, i18n, and optix init

## Goal
On the `dev` branch, remove the 12 non-essential extension modules (C++20 wrapper,
config, completion, JSON, manpage, extra validators, arena, color, batch, plugin,
thread, lazy) and secondary build mirrors, leaving a focused C99/C11 CLI parsing
library + `optix_i18n` + `optix init` scaffolding tool.

## Basis
- Spec clause: `docs/development/scope.md` (In scope / Out of scope), INV-01, INV-03
- Design section: `docs/development/architecture.md`, `include/optix/optix.h`
- ADR: `docs/adr/0015-core-scope-pruning.md` (`Accepted`)

## Change level and rationale
L2 (Red-zone) per `AGENTS.md` §4–5 and `docs/process/change-control.md` §1 because it
removes public headers, exported symbols, build options, and requirements from the
public contract.

## Design (mandatory before coding)
1. **Change points and files**:
   - `include/optix/optix.h` and `include/optix/`: remove the 13 extension headers (`optix.hpp`, `optix_arena.h`, `optix_batch.h`, `optix_color.h`, `optix_complete.h`, `optix_config.h`, `optix_json.h`, `optix_lazy.h`, `optix_manpage.h`, `optix_plugin.h`, `optix_thread.h`, `optix_validator.h`, `optix_validator_extra.h`) and their `#include` lines from `optix.h`.
   - `src/CMakeLists.txt` and `CMakeLists.txt`: remove the 12 `.c`/`.cpp` sources (keeping `optix_validator.c` for internal type validation), drop `cxx_std_20` / `CXX` language requirements, and clean up install rules.
   - `src/optix_internal.h`, `src/optix_argument.c`, `src/optix_action.c`, `src/optix_parser.c`: remove `frozen`, `lazy_default_*`, `config_value`, `env_prefix`, and `validator` struct fields and associated checks/fallbacks.
   - `tests/CMakeLists.txt` and `tests/`: remove the 13 test binaries targeting the pruned modules (`test_arena`, `test_color`, `test_thread`, `test_lazy`, `test_json`, `test_manpage`, `test_batch`, `test_plugin`, `test_validators_extra`, `test_config`, `test_config_precedence`, `test_complete`, `test_cpp`).
   - `tools/optix_cli.py` and `tests/check_optix_init.py`: update `optix init` to scaffold C projects cleanly (remove or gate C++20 optix.hpp template references if C++ is dropped).
   - `examples/` and `benchmarks/`: remove or update examples referencing pruned headers.
   - `docs/development/` (`scope.md`, `requirements.md`, `architecture.md`, `traceability.md`, `development-status.md`, `development-log.md`): mark removed FRs as removed/out-of-scope and record new test counts.
2. **Approach**:
   - Keep the 15 core C modules intact with zero semantic changes to option/positional/subcommand parsing, error codes, `optix_i18n`, or `optix_validator`.
   - Remove internal coupling cleanly (`frozen` guards in `optix_argument.c`/`optix_internal.h`, `config_value`/`lazy_default_fn` in `optix_parser.c`).
   - Keep `CMakeLists.txt` as the sole build system; remove `meson.build`, `meson_options.txt`, `*/meson.build`, `xmake.lua`, `xmake-package.lua`, `conanfile.py`, `vcpkg.json`, `optix.pc.in`.
3. **Compatibility and impact**:
   - Public API shrinks from 27 headers to 15 headers; downstream consumers (Tatum, Matum) are pure C11 and do not use the removed headers.
   - CTest suite shrinks from 33 binaries to 20 core binaries.
4. **Rejected alternatives and why**:
   - *Build-time CMake feature flags for each module*: rejected because keeping 12 dead/half-finished modules behind `OPTIX_ENABLE_*` options still leaves the codebase, headers, and tests cluttered, which is the exact problem being solved.
5. **Verification**:
   - Full Debug and Release CMake configure + build (`OPTIX_WERROR=ON`) + CTest (`20/20` core tests passing).
   - `python tests/check_optix_init.py` passing and generated C project compiling + passing CTest.

## Allowed files (whitelist)
- `CMakeLists.txt`, `src/CMakeLists.txt`, `tests/CMakeLists.txt`, `examples/CMakeLists.txt`
- `include/optix/*`, `src/*`, `tests/*`, `examples/*`, `tools/*`
- `docs/adr/0015-core-scope-pruning.md`, `docs/development/*`, `docs/development-status.md`, `docs/development-log.md`
- Root build-mirror files (`meson.build`, `meson_options.txt`, `xmake.lua`, `xmake-package.lua`, `conanfile.py`, `vcpkg.json`, `optix.pc.in`)

## Explicitly forbidden
- Do not modify core parsing semantics (`optix_parser.c` token/option/subcommand rules) beyond removing `config_value`/`lazy_default_fn`/`frozen` references.
- Do not touch `.clang-format` (user has uncommitted local changes).
- Do not commit without explicit user authorization (`AGENTS.md` §9).

## Acceptance
- [x] ADR-0015 marked `Accepted` and TC-035 marked `Confirmed` by user before implementation
- [x] Debug and Release CTest green with `OPTIX_WERROR=ON` and zero new warnings
- [x] `python tests/check_optix_init.py` green
- [x] `docs/development/` synced per INV-01

## Documents to synchronize
- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `docs/development/scope.md`, `docs/development/requirements.md`, `docs/development/architecture.md`

## Actual changes / Deviations (fill in on completion)
- Pruned 12 `.c`/`.cpp` modules (`arena`, `batch`, `color`, `complete`, `config`, `cpp`, `json`, `lazy`, `manpage`, `plugin`, `thread`, `validator_extra`), 13 public headers (including `optix_validator.h`), 13 test files, 5 example files, and secondary build mirrors (`meson*`, `xmake*`, `conanfile.py`, `vcpkg.json`, `optix.pc.in`).
- Retained `optix_validator.c` internally (moved `optix_validate_fn` + `optix_get_type_validator` into `optix_internal.h`) for built-in `INT`/`UINT`/`FLOAT`/`DOUBLE`/`BOOL` validation.
- Moved `optix_load_response_file` and `optix_free_response_file` from `optix_config.c` into `optix_parser.c` so `@file` response-file expansion continues to work.
- Updated `tools/optix_cli.py` `CPP_MAIN` and `tests/check_optix_init.py` to include `<optix/optix.h>` instead of the removed `optix.hpp`.
- Verification: Debug CMake + Ninja + MSVC (`OPTIX_WERROR=ON`) CTest 20/20 passed; Release CMake + Ninja + MSVC (`OPTIX_WERROR=ON`) CTest 20/20 passed; `python tests/check_optix_init.py` 13/13 passed.
