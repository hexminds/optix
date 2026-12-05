---
title: Define memory ownership and allocation strategy
adr_id: ADR-0003
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# ADR-0003 Define memory ownership and allocation strategy

## Context

TC-007 reduced the successful-parse allocation count, but the remaining hot spots are structural rather than isolated copies. A counting-allocator probe measured a parser with eight options plus one positional at 32 allocations / 3,472 bytes to build; parsing three long options plus a positional now costs 8 / 764 bytes. The parser still grows its option and positional arrays with an allocate-copy-free sequence because `optix_realloc()` cannot use the platform `realloc`; subcommand results are deep-copied value by value into the parent and the sub-result is then freed; `optix_levenshtein_distance()` allocates a full distance matrix with raw `malloc` for each candidate option and bypasses the configured allocator.

Three constraints apply. [`INV-05`](../development/scope.md) forbids a new runtime dependency, so any arena must be implemented in the library itself using only the C standard library. [`INV-03`](../development/scope.md) defines the public API by installed headers, so changing the `optix_allocator` struct would be an ABI break. [`INV-04`](../development/scope.md) makes diagnostics part of the contract, so allocation changes must not alter messages or error codes. The user asked for a design decision before implementing arena support, an optional `realloc` callback, or subcommand ownership transfer.

## Decision

Keep the existing `optix_allocator` struct and the default malloc-style ownership unchanged; add an optional library-provided arena adapter whose lifetime outlives every parser and result created with it, transfer subcommand result values into the parent by pointer ownership when the two results use the same allocator, and require every internal helper to use the resolved allocator or bounded stack storage instead of raw `malloc`.

## Consequences

- Applications that opt into the arena get one backing allocation strategy for parser construction and repeated parses; freeing or resetting the arena invalidates every parser and result created from it, so that lifetime rule must be documented in both user-guide locales.
- The public `optix_allocator` struct is not extended, so existing C and C++ consumers remain ABI-compatible. Arena support is additive: a new installed header, a new source file, and entries in the CMake, Meson, xmake and Conan packaging lists.
- Growth inside an arena still allocates a new block and abandons the old one until the next arena reset. That is intentional: it removes copy-free churn without introducing an in-place `realloc` callback. With the default allocator the old allocate-copy-free path remains.
- Subcommand parsing no longer allocates a key and a string copy for every value when the child and parent use the same allocator; mixed-allocator cases keep the current deep-copy path, so behavior is preserved.
- The Levenshtein helper and the fixed 1 KB usage buffer stop bypassing or over-reserving the heap. They are error-path and formatting improvements, not a change to any diagnostic string.
- Two future implementation cards, plus updates to the API reference, both usage-guide locales, the traceability matrix, the C/C++ consumer tests and both build mirrors, are required before the decision can be considered implemented.

## Alternatives considered

- **Add an optional `realloc` callback to `optix_allocator`** — rejected: it changes a public struct and therefore the ABI, while an arena adapter achieves the same copy reduction without touching the existing contract.
- **Make the arena the default allocator** — rejected: it changes ownership semantics for every caller and would invalidate results when a transient arena is destroyed; opt-in keeps the current contract intact.
- **Borrow `argv` strings in `optix_result`** — rejected: results would become invalid as soon as the caller frees `argv`, breaking the documented result lifetime and `test_result_outlives_parser`.
- **Always deep-copy subcommand values** — rejected: the measured implementation duplicates every key and value before immediately freeing the source, which is avoidable when allocators match.
- **Leave raw `malloc` in internal helpers** — rejected: an injected allocator is the documented way to control parser memory; a hidden heap allocation defeats that contract without any compatibility benefit.

## Verification

- ADR-0003 is written as `Proposed`; it becomes binding only after the user explicitly accepts it. No implementation code may rely on it before that.
- The arena implementation card covers a red-first counting-allocator test for parser construction and repeated parses, plus a C and a C++ consumer compile against the installed headers.
- The subcommand ownership card covers transfer with matching allocators and a mixed-allocator fallback test; both preserve every value and error code.
- Internal-helper cleanup is covered by a test that routes all allocations through the counting allocator during an unknown-option diagnostic and a help-format call.
- Full Debug and Release CTest with `OPTIX_WERROR=ON`, Meson tests, `tests/check_docs.py`, `tests/doc_version.py --check`, `tools/check_context_budget.py`, a VitePress build, and the staged-install consumer chain must all pass.

## Status history

- 2026-12-06: Proposed after the allocation review and TC-007; awaiting explicit user acceptance.
- 2026-12-06T01:47:38+08:00: Accepted by the user's explicit option-card choice; implementation cards may now be opened.
