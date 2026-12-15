---
title: Prune Optix to Core C11 CLI Parsing, i18n, and Project Scaffolding
adr_id: ADR-0015
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-15
source_of_truth: false
---

# ADR-0015 Prune Optix to Core C11 CLI Parsing, i18n, and Project Scaffolding

## Context

Optix is developed to serve C11 CLI toolchains in the HexMinds ecosystem—specifically
Tatum and Matum (`CMAKE_C_STANDARD 11`, `CMAKE_C_EXTENSIONS OFF`, CMake builds).
Over time the library accumulated 27 source files and multiple build/packaging
mirrors, including several extension modules that are either unused by Tatum/Matum,
redundant with their own configuration/theme subsystems, or incomplete (for example,
`optix_plugin.c` stores custom type handlers without parser dispatch per ADR-0014).

The maintainers have decided to focus Optix on three essential capabilities:
1. Core C99/C11 command-line argument parsing (options, positionals, types,
   actions, groups, mutex groups, subcommands, help/usage/version formatting,
   structured errors, UTF-8 width).
2. Internationalization (`optix_i18n`).
3. The `optix init` Python 3 stdlib project scaffolding tool (`tools/optix_cli.py`).

## Decision

Remove the non-essential extension modules from the public API, library build,
and test suite on the `dev` branch:

- **Removed C/C++ modules & public headers**:
  - `optix_cpp.cpp` / `optix.hpp` (FR-025: C++20 wrapper; Tatum and Matum are pure C11)
  - `optix_config.c` / `optix_config.h` (FR-022: flat KEY=VALUE config & env prefix)
  - `optix_complete.c` / `optix_complete.h` (FR-023: shell completion script generation)
  - `optix_json.c` / `optix_json.h` (FR-017: JSON schema/value export)
  - `optix_manpage.c` / `optix_manpage.h` (FR-018: man page generation)
  - `optix_validator.h` / `optix_validator_extra.c` / `optix_validator_extra.h` (FR-021: public custom & preset validators; `optix_validator.c` is retained internally for built-in `INT`/`UINT`/`FLOAT`/`DOUBLE`/`BOOL` type validation)
  - `optix_arena.c` / `optix_arena.h` (opt-in arena allocator adapter)
  - `optix_color.c` / `optix_color.h` (FR-013: ANSI/Win32 color output)
  - `optix_batch.c` / `optix_batch.h` (FR-016: batch option registration)
  - `optix_plugin.c` / `optix_plugin.h` (FR-020: unimplemented custom type dispatch)
  - `optix_thread.c` / `optix_thread.h` (FR-014: freeze / threadsafe parse)
  - `optix_lazy.c` / `optix_lazy.h` (FR-015: lazy default callback)
- **Retained core modules** (15 `.c` files):
  - `optix_memory.c`, `optix_error.c`, `optix_version.c`, `optix_unicode.c`,
    `optix_internal.c`, `optix_argument.c`, `optix_group.c`, `optix_mutex.c`,
    `optix_command.c`, `optix_action.c`, `optix_validator.c`, `optix_namespace.c`,
    `optix_format.c`, `optix_parser.c`, `optix_i18n.c`.
- **Tooling & build**:
  - Retain `tools/optix_cli.py`, `tools/optix`, `tools/optix.cmd`, and `pyproject.toml`,
    updating `optix init` to target C11/C99 projects without the removed C++20 wrapper.
  - Retain `CMakeLists.txt` as the primary build system; remove secondary build/package
    mirrors (`meson.build`, `meson_options.txt`, `*/meson.build`, `xmake.lua`,
    `xmake-package.lua`, `conanfile.py`, `vcpkg.json`, `optix.pc.in`).

## Consequences

- **Breaking public API change (L2)**: 13 public headers and their symbols are removed;
  `include/optix/optix.h` and `src/CMakeLists.txt` shrink accordingly.
- **Internal cleanup**: `optix_internal.h`, `optix_argument.c`, and `optix_parser.c`
  drop `frozen`, `lazy_default_*`, `config_value`, and `env_prefix` fields/branches.
- **Documentation & tests**: `docs/development/scope.md`, `requirements.md`,
  `architecture.md`, `traceability.md`, `tests/CMakeLists.txt`, and `examples/`
  must be updated in the same batch to preserve INV-01.
