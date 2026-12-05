---
title: Architecture
doc_id: ARCHITECTURE
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: true
---

# Architecture

This page describes the current structure of the code. The public API is defined by the installed headers in `include/optix/` (INV-03); internal structures live in `src/optix_internal.h` and are not part of the contract. Public declarations use `OPTIX_API` from `optix_export.h`; the shared build hides non-public symbols, and static consumers receive `OPTIX_STATIC_DEFINE` from the CMake target.

## System boundary

```
application
  ├── #include <optix/optix.h>          (C)  or <optix/optix.hpp> (C++20)
  ├── builds parser: optix_new -> optix_add_option / add_positional / add_group / add_command
  ├── optix_parse(argv) -> struct optix_result
  └── reads result: optix_get_* / optix_result_error_code -> optix_result_free
```

optix owns parser configuration and parse results; the caller owns `argv` and the application lifetime. Strings are copied into parser/result storage, so neither retains pointers into `argv`.

## Layering

| Layer | Files in `src/` | Responsibility |
| --- | --- | --- |
| Foundation | `optix_memory.c`, `optix_error.c`, `optix_version.c`, `optix_unicode.c`, `optix_internal.c`, `optix_internal.h` | Allocator indirection, error codes and strings, version data, UTF-8 width, shared helpers and internal structs |
| Model | `optix_argument.c`, `optix_group.c`, `optix_mutex.c`, `optix_command.c`, `optix_action.c`, `optix_validator.c`, `optix_validator_extra.c`, `optix_lazy.c`, `optix_batch.c` | Registration and configuration of options, positionals, groups, mutex groups, subcommands, actions, validators, lazy defaults, batches |
| Parse engine | `optix_parser.c`, `optix_namespace.c`, `optix_format.c`, `optix_config.c`, `optix_complete.c`, `optix_thread.c` | Token walk, type conversion, constraint checking, result construction, typed accessors, help output, env/config input, completion, freeze/threadsafe entry point |
| Extensions | `optix_i18n.c`, `optix_manpage.c`, `optix_json.c`, `optix_plugin.c`, `optix_color.c` | Translation, man page and JSON export, custom types, colored output |
| C++ wrapper | `optix_cpp.cpp` | RAII and method-chaining surface over the C API |

`optix_parse` is implemented in `optix_parser.c`. `optix_thread.c` declares it and implements `optix_freeze`, `optix_is_frozen`, and `optix_parse_threadsafe`; the threadsafe entry point refuses unfrozen parsers.

## Build layout

The top-level `CMakeLists.txt` owns project options, the warning policy, install rules, and package export, then adds `src/`, `tests/`, `examples/`, and `benchmarks/` as subdirectories. `src/CMakeLists.txt` defines the shared and static targets from the flat `src/` source set. Sources stay flat because the repository builds one library; a nested `src/optix/` becomes worthwhile only when a second library or tool target is added.

## Core objects

- **`struct optix`** — program name, description, epilog, usage, prefix characters, option and positional lists, groups, mutex groups, subcommands, env prefix, allocator, and the `frozen` flag.
- **`struct optix_option`** — short/long names, dest, nargs, type, action, default and const values, choices, callback, validator, help text, metavar, required flag.
- **`struct optix_result`** — a snapshot of values plus error code, error message, and selected subcommand. Access is through `optix_get_*` functions; `optix_result_free` releases it.

## Parse flow

1. `optix_parse` creates a result via `optix_result_new`.
2. Environment and config-file defaults are applied.
3. `argv` is scanned from index 1. `--` switches the rest of the scan to positional-only.
4. Long and short options are matched; nargs determines how many following tokens are consumed.
5. Tokens are converted to the declared type and passed through validators.
6. Actions store values into the result namespace.
7. Required options and mutex groups are checked.
8. Help/version actions produce output; errors set the result error code and message.

The same flow is used by `optix_parse_threadsafe`, which is only available after `optix_freeze` makes the parser immutable. Freezing rejects later configuration setters, subcommand parsers are created when commands are added, and environment overrides are stored in the parse result instead of being written back into the parser.

## Public API surface

`include/optix/optix.h` is the convenience header and includes the public modules: types, version, memory, error, argument, group, mutex, command, namespace, format, validator, validator-extra, color, lazy, complete, config, unicode, batch, thread, plugin, i18n, manpage, and json. `include/optix/optix.hpp` is the C++20 wrapper.

Representative counts from the headers: 17 functions in `optix_argument.h`, 12 in `optix_namespace.h`, 7 in `optix_validator_extra.h`, and 9 error codes in `optix_types.h`. Full signatures are in the headers, not in this page.

## Memory ownership

- The allocator can be replaced with `optix_set_default_allocator`; all library allocations go through it.
- Parser configuration lives for the parser's lifetime; results are independent objects.
- Callers never free strings returned by `optix_error_string` (static storage) or by result accessors (owned by the result).

## Verification map

Implementation files are linked to requirements and tests in [`traceability.md`](traceability.md). Build ownership and install rules are in [`operations.md`](operations.md); user-facing behavior is documented in [`../api/overview.md`](../api/overview.md) and [`../guide/internals.md`](../guide/internals.md).
