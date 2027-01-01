---
title: Scope, Principles and Invariants
doc_id: SCOPE
version: 0.6
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Scope, Principles and Invariants

## Mission

optix is a small, dependency-free C library for turning `argv` into typed values. It must be embeddable in applications that cannot afford a runtime dependency, and usable identically from C99 onward on Windows, Linux, and macOS. On macOS, `arm64` (Apple Silicon) is the mainstream target approved into scope and natively verified by the architecture-checked CI job, and `x86_64` (Intel) is a retained compatibility target; see [`ADR-0016`](../adr/0016-macos-arm64-supported-target.md).

## In scope

- Option and positional registration, short/long names, aliases, and configurable prefix characters.
- Type conversion for string, signed/unsigned integer, float, double, bool, and enum values.
- Actions (store, store-const, store-true/false, append, count, help, version, extend) and nargs (0, 1, 2, 3, `?`, `*`, `+`).
- Groups, mutually exclusive groups, nested subcommands, and required-option checks.
- Parse results with typed accessors, structured error codes and messages, and did-you-mean suggestions.
- Help/usage/version formatting and UTF-8 width handling.
- Custom allocators and response-file (`@file`) expansion.
- Internationalization (`optix_i18n`).
- Packaging through CMake (`CMakeLists.txt` package config).
- A separate developer tool, `tools/optix`, whose `init` subcommand scaffolds a
  layered C or C++ project using optix. The tool is Python standard-library
  only, is not installed with the library, and does not change the public API.

## Out of scope

- C++20 wrapper, environment/config-file loading, shell completion, JSON export, manpage generation, custom validators/plugins, batch registration, lazy defaults, arena adapter, color output, and freeze/threadsafe parsing (removed per ADR-0015).
- Owning the application's lifetime, exit path, or logging. Actions such as help/version print and return; the caller decides what to do next.
- Terminal UI, argument prompting, or interactive input **inside the library**.
  Interactive prompting exists only in the separate scaffolding tool described
  above and is never part of the installed API.
- A runtime dependency, generated parser code, or a parser-code generator.
  Project scaffolding is tooling output, not generated library code.
- Defining behavior that differs per platform. Platform-specific code exists only to implement the same behavior.

## Invariants

These are the authoritative INV-01–08 definitions summarized in `AGENTS.md` §3.

| ID | Statement |
| --- | --- |
| INV-01 | Specification, implementation, and tests describe the same behavior consistently. |
| INV-02 | Generated artifacts are never hand-edited; only re-generated and checked. |
| INV-03 | The public API is defined by the installed headers and user documentation, not by incidental implementation details. |
| INV-04 | Option names, help text, diagnostic text, and exit codes are a public contract. |
| INV-05 | The library depends only on the C standard library; build scripts depend only on CMake, and helper scripts only on the Python 3 standard library. |
| INV-06 | Every diagnostic has a stable error code and a documented category. |
| INV-07 | The library compiles as C99 or later and as C++20, and behaves identically on Windows, Linux, and macOS. |
| INV-08 | No new runtime dependency is introduced without an L2 decision. |

## Principles

**Precision comes first.** Every token, value, and configuration entry has exactly one documented interpretation; when the input is under-specified, optix reports a diagnostic instead of inferring one. No implicit conversion, fallback, or greedy consumption may make the program behave differently from what the user wrote, and "no value" is never the same state as "empty value". The four testable rules and the rejected alternatives are in [`ADR-0004`](../adr/0004-precision-before-convenience.md).

- **Header-defined contract.** Anything visible in `include/optix/` is public; anything only in `src/optix_internal.h` is not.
- **Caller-owned lifetime.** The parser and each parse result are separate objects with explicit creation and destruction; strings are copied, never borrowed from `argv`.
- **Stable diagnostics.** User-visible messages and the `optix_error_code` enum are part of the interface, not implementation detail.
- **One behavior everywhere.** A platform conditional is an implementation technique, never a reason for a semantic difference.

## Success criteria

- All FR/NFR items in [`requirements.md`](requirements.md) have evidence in [`traceability.md`](traceability.md).
- Debug and Release CTest runs are green on the CI matrix in [`operations.md`](operations.md).
- C and C++20 consumers compile against the installed headers without additional dependencies.
