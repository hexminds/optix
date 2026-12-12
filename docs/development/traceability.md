---
title: Traceability
doc_id: TRACEABILITY
version: 1.2
status: Accepted
owner: maintainers
last_reviewed: 2026-12-12
source_of_truth: true
---

# Traceability

Maps every requirement in [`requirements.md`](requirements.md) to implementation and verification. "Covered" means both columns contain a real artifact. Where no dedicated test exists, the gap is stated rather than hidden.

## Requirement to artifact matrix

| ID | Implementation | Verification | Status |
| --- | --- | --- | --- |
| FR-001 | `src/optix_parser.c`, `src/optix_argument.c` | `tests/test_basic.c` | Covered |
| FR-002 | `src/optix_argument.c` | `tests/test_options.c`, `tests/test_optional_arg.c`, `tests/test_negative_positional.c` | Covered |
| FR-003 | `src/optix_argument.c` | `tests/test_positional.c`, `tests/test_double_dash.c`, `tests/test_negative_positional.c` | Covered |
| FR-004 | `src/optix_parser.c`, `src/optix_validator.c` | `tests/test_types.c`, `tests/test_errors.c` | Covered |
| FR-005 | `src/optix_action.c` | `tests/test_actions.c`, `tests/test_format.c` | Gap: automatic action |
| FR-006 | `src/optix_group.c` | `tests/test_groups.c` | Covered |
| FR-007 | `src/optix_mutex.c` | `tests/test_groups.c` | Covered (mutex cases share the group test binary) |
| FR-008 | `src/optix_command.c` | `tests/test_commands.c` | Covered |
| FR-009 | `src/optix_namespace.c` | `tests/test_basic.c`, `tests/test_types.c`, `tests/test_optional_arg.c` | Covered |
| FR-010 | `src/optix_format.c` | `tests/test_format.c` | Covered (manual formatter) |
| FR-011 | `src/optix_error.c`, `src/optix_internal.c`, `src/optix_parser.c` | `tests/test_errors.c`, `tests/test_suggestions.c`, `tests/test_abbreviation.c` | Covered |
| FR-012 | `src/optix_memory.c`, `src/optix_arena.c`, `src/optix_namespace.c`, `src/optix_parser.c`, `include/optix/optix_arena.h` | `tests/test_memory.c`, `tests/test_arena.c`, `tests/test_subcommand_memory.c` | Covered |
| FR-013 | `src/optix_color.c` | `tests/test_color.c` | Covered |
| FR-014 | `src/optix_thread.c` | `tests/test_thread.c` | Covered |
| FR-015 | `src/optix_lazy.c`, `src/optix_parser.c` | `tests/test_lazy.c`, `tests/test_config_precedence.c` | Covered |
| FR-016 | `src/optix_batch.c` | `tests/test_batch.c` | Covered |
| FR-017 | `src/optix_json.c` | `tests/test_json.c` | Covered |
| FR-018 | `src/optix_manpage.c` | `tests/test_manpage.c` | Covered |
| FR-019 | `src/optix_i18n.c` | `tests/test_i18n.c` | Covered |
| FR-020 | `src/optix_plugin.c` | `tests/test_plugin.c` | Gap: dispatch |
| FR-021 | `src/optix_validator.c`, `src/optix_validator_extra.c` | `tests/test_validators_extra.c` | Covered |
| FR-022 | `src/optix_config.c`, `src/optix_parser.c` | `tests/test_config.c`, `tests/test_config_precedence.c` | Covered |
| FR-023 | `src/optix_complete.c` | `tests/test_complete.c`, `tests/test_abbreviation.c`, `examples/completion.c`, `docs/guide/shell-completion.md` | Covered |
| FR-024 | `src/optix_unicode.c` | `tests/test_unicode.c`, `docs/guide/unicode.md` | Covered |
| FR-025 | `src/optix_cpp.cpp`, `include/optix/optix.hpp` | `tests/test_cpp.cpp` | Covered |
| FR-026 | `src/optix_version.c`, `include/optix/optix_version.h` | `tests/test_main.c` | Covered |
| FR-027 | `tools/optix_cli.py`; `tools/optix`; `tools/optix.cmd`; `pyproject.toml` | `tests/check_optix_init.py` (13 cases); generated C/C++ projects built and CTest-run; installed `optix-cli` console script run from another directory; default vendored project built offline with no `build/_deps`; `--optix-fetchcontent` still emits FetchContent | Covered |
| NFR-001 | `CMakeLists.txt`, `optix.hpp` | CI matrix (`.github/workflows/ci.yml`) | Covered |
| NFR-002 | `.github/workflows/ci.yml` | 7 CI jobs incl. ASan/UBSan | Covered |
| NFR-003 | `CMakeLists.txt`, `conanfile.py`, `vcpkg.json` | Dependency lists; `tools/check_context_budget.py` uses stdlib only | Covered |
| NFR-004 | `include/optix/optix_types.h`, `src/optix_error.c` | `tests/test_errors.c`, `tests/check_docs.py` id-reference check | Covered |
| NFR-005 | `benchmarks/benchmark.c` | Measured numbers in `README.md` §Benchmarks | Covered (single machine, MSVC 19.44 x64) |
| NFR-006 | `CMakeLists.txt`, `optix.pc.in`, `conanfile.py`, `vcpkg.json`, `xmake.lua`, `meson.build` | Staged install plus a downstream `find_package(optix)` consumer; see [`operations.md`](operations.md) | Covered for CMake on 2026-12-04; Meson/xmake metadata still unverified |
| NFR-007 | `docs/package.json`, `docs/.vitepress/config.ts` | `.github/workflows/docs.yml` | Covered: VitePress build produced 149 pages, zero dead links; `hreflang` and locale pairs verified |
| NFR-008 | `tools/check_context_budget.py` | `python tools/check_context_budget.py --boot` | Covered: 7,047 / 20,000 tokens measured 2026-12-04 |

## Gap notes

- **FR-005 — `Gap: automatic action`**: `OPTIX_HELP` prints nothing and `OPTIX_VERSION` prints the version without stopping parsing. This behavior is frozen by `test_help_action_prints_nothing_and_continues` and `test_version_action_prints_and_continues` in `tests/test_format.c`. A future card must implement the automatic help/version behavior and update those cases together with the contract.
- **FR-010 — `Covered (manual formatter)`**: help, usage, and version output is produced only by the manual `optix_print_help`, `optix_print_usage`, and `optix_print_version` functions. A string set through `optix_set_usage()` is not yet honored; that gap is frozen by `test_custom_usage_is_ignored`.
- **FR-020 — `Gap: dispatch`**: `optix_register_type()` stores a handler in a global table, but parsing never invokes it. `tests/test_plugin.c` pins registration success only; a future card must implement dispatch and extend both the contract and the tests.

## Test registration

`tests/CMakeLists.txt` registers 25 C test executables from `tests/test_*.c` (including `test_main.c`) plus the C++20 `test_cpp` target, for 26 CTest entries. All tests use the vendored [cmocka](https://cmocka.org/) 2.0.2 framework (`tests/vendor/cmocka/`, Apache-2.0); `assert_*` failures use `longjmp` and produce a real non-zero exit code. `test_quick.c` and `CMakeLists_test_quick.cmake` provide a fast subset outside the default set and do not use cmocka.

## Adding a requirement

1. Add an FR/NFR row in [`requirements.md`](requirements.md) with acceptance evidence.
2. Add the matching row here with real implementation and verification paths.
3. If no verification artifact exists, mark the gap; do not write "covered".
4. Update `docs/development-status.md` with the measured result after running the checks.
