---
title: Requirements
doc_id: REQUIREMENTS
version: 0.5
status: Accepted
owner: maintainers
last_reviewed: 2026-12-12
source_of_truth: true
---

# Requirements

This is the authoritative list of what optix is required to do. Each item has an identifier used by [`traceability.md`](traceability.md). Acceptance means the behavior is observable through the public API or documented output and has verification evidence.

## Functional requirements

| ID | Requirement | Acceptance evidence |
| --- | --- | --- |
| FR-001 | Create, configure, and release a parser; set program name, description, epilog, usage, and prefix characters. | `optix_new`, `optix_free`, setters in `optix_argument.h`; `tests/test_basic.c` |
| FR-002 | Register short and long options with type, action, nargs, default, const, choices, help text, and required flag. | `optix_add_option` and `optix_option_set_*`; `tests/test_options.c` |
| FR-003 | Register positional arguments with the same type/action/nargs model. | `optix_add_positional`; `tests/test_positional.c` |
| FR-004 | Convert tokens to STRING, INT, UINT, FLOAT, DOUBLE, BOOL, and ENUM; reject invalid conversions with a stable code. | `optix_types.h` enum; `tests/test_types.c`, `tests/test_errors.c` |
| FR-005 | Perform STORE, STORE_CONST, STORE_TRUE, STORE_FALSE, APPEND, COUNT, and EXTEND actions; HELP and VERSION are reserved — HELP is a no-op and VERSION prints the version without stopping parsing (see [`usage-guide.md`](../guide/usage-guide.md) §30). | `optix_action.h` behavior; `tests/test_actions.c`, `tests/test_format.c` |
| FR-006 | Organize options into named help groups. | `optix_add_group`, `optix_group_add_option`; `tests/test_groups.c` |
| FR-007 | Enforce mutual exclusion between designated options. | `optix_add_mutex`, `optix_mutex_add_option`; `tests/test_groups.c` |
| FR-008 | Dispatch git-style nested subcommands with their own parsers. | `optix_add_command`, `optix_command_get_parser`; `tests/test_commands.c` |
| FR-009 | Return typed values from a result, including indexed access for repeated values. | `optix_get_*` and `optix_get_*_at`; `tests/test_types.c`, `tests/test_basic.c` |
| FR-010 | Produce help, usage, and version output from parser configuration through the manual formatter functions; a usage string set with `optix_set_usage()` is not yet honored (see [`usage-guide.md`](../guide/usage-guide.md) §30). | `optix_print_help`, `optix_print_usage`, `optix_print_version`; `tests/test_format.c` |
| FR-011 | Report failures through `optix_error_code` and `optix_result_error`, including did-you-mean suggestions. | `optix_error.h`; `tests/test_errors.c`, `tests/test_suggestions.c` |
| FR-012 | Allow a caller-supplied default allocator for all library allocations. | `optix_set_default_allocator`; `tests/test_memory.c` |
| FR-013 | Emit colored output when enabled, and report whether color is enabled. | `optix_color_*`; `tests/test_color.c` |
| FR-014 | Freeze a parser and parse concurrently through the threadsafe entry point. | `optix_freeze`, `optix_parse_threadsafe`; `tests/test_thread.c` |
| FR-015 | Compute option defaults lazily at parse time. | `optix_option_set_lazy_default`; `tests/test_lazy.c` |
| FR-016 | Register several options from a descriptor batch. | `optix_add_options_batch`; `tests/test_batch.c` |
| FR-017 | Export JSON schema and parsed JSON values to a stream or a file. | `optix_export_json_*`; `tests/test_json.c` |
| FR-018 | Generate a man page from parser configuration to a stream or a file. | `optix_generate_manpage*`; `tests/test_manpage.c` |
| FR-019 | Select a locale and translate built-in help strings. | `optix_set_locale`, `optix_i18n_*`; `tests/test_i18n.c` |
| FR-020 | Register and unregister custom value types; registered handlers are stored but not dispatched during parsing (see [`usage-guide.md`](../guide/usage-guide.md) §30). | `optix_register_type`, `optix_unregister_type`; `tests/test_plugin.c` |
| FR-021 | Attach custom validators and use the provided range/pattern/non-empty validators. | `optix_option_set_validator`, `optix_validate_*`; `tests/test_validators_extra.c` |
| FR-022 | Read default values from prefixed environment variables and flat KEY=VALUE config files. | `optix_set_env_prefix`, `optix_option_set_env`, `optix_load_config`; `tests/test_config.c` |
| FR-023 | Generate completion scripts for Bash, Zsh, Fish, and PowerShell. | `optix_complete_*`; `docs/guide/shell-completion.md` |
| FR-024 | Measure UTF-8 string width for help alignment. | `optix_utf8_strlen`; `docs/guide/unicode.md` |
| FR-025 | Provide a C++20 RAII wrapper over the C API. | `include/optix/optix.hpp`, `src/optix_cpp.cpp`; `tests/test_cpp.cpp` |
| FR-026 | Report the library version at compile time and run time. | `optix_version.h`; `tests/test_main.c` |
| FR-027 | Provide `optix init`, an interactive-or-flag-driven scaffolding tool that generates a layered C or C++ CMake project using optix, vendoring the sources under `third_party/optix` by default, optionally fetching a pinned release with `--optix-fetchcontent`, or consuming an installed package. The command runs from the repository without a `python` prefix and can be installed as an `optix` console script from the `optix-cli` distribution. | `tools/optix_cli.py`; `tools/optix`; `tools/optix.cmd`; `pyproject.toml`; `tests/check_optix_init.py`; `docs/guide/project-scaffolding.md` |

## Non-functional requirements

| ID | Requirement | Acceptance evidence |
| --- | --- | --- |
| NFR-001 | Compile as C99 or later and as C++20 from the installed headers. | `CMakeLists.txt` compile features; CI matrix in [`operations.md`](operations.md) |
| NFR-002 | Behave identically on Windows, Linux, and macOS, including x86_64 and aarch64. | 7-job CI matrix in `.github/workflows/ci.yml` |
| NFR-003 | Depend on the C standard library only at runtime; helper scripts use the Python 3 standard library only. | INV-05; `CMakeLists.txt`, `conanfile.py`, `vcpkg.json` |
| NFR-004 | Give every diagnostic a stable code and a documented category. | INV-06; `optix_error_code`, `optix_error_string` |
| NFR-005 | Keep parsing overhead negligible for interactive CLIs. | `benchmarks/benchmark.c`, measured numbers in `README.md` §Benchmarks |
| NFR-006 | Install through CMake package config and pkg-config, with Conan, vcpkg, xmake, and Meson metadata present. | `CMakeLists.txt` install rules, `optix.pc.in`, `conanfile.py`, `vcpkg.json`, `xmake.lua`, `meson.build` |
| NFR-007 | Keep user documentation buildable as a VitePress site. | `docs/package.json`, `docs/.vitepress/config.ts`, `.github/workflows/docs.yml` |
| NFR-008 | Keep boot-time context for AI collaboration under 20,000 tokens. | `tools/check_context_budget.py --boot`; measured in `docs/development-status.md` |

## Acceptance rules

- A requirement is "covered" only when both an implementation reference and a verification reference exist. Documentation alone is not coverage.
- Where a requirement has no dedicated test (FR-023, FR-024, FR-025), [`traceability.md`](traceability.md) records the gap explicitly rather than claiming coverage.
- Changing a requirement identifier or acceptance criterion is a governed change; update this file, the traceability matrix, and affected tests in the same change.
