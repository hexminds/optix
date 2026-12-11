---
title: Complete the C++ wrapper Group and validator surface
adr_id: ADR-0013
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2026-12-12
source_of_truth: false
---

# ADR-0013 Complete the C++ wrapper Group and validator surface

## Context

BUG-017 records that three documented C++ methods silently discard their work.
`Group::add_option()` passes `nullptr` as the parser, so the C constructor
returns NULL (`src/optix_cpp.cpp:96-98`,
`src/optix_argument.c:144-145`). `Group::add_positional()` ignores every
argument and returns `Option(nullptr)` (`src/optix_cpp.cpp:105-112`).
`Option::validator()` discards the supplied `std::function` and installs a
bridge that always returns `true` (`src/optix_cpp.cpp:78-83`, `21-27`).

INV-03 states that the public API is defined by the installed headers and the
user documentation, not by incidental implementation details.
`include/optix/optix.hpp:114-175` documents all three methods as working API,
FR-025 requires a C++20 RAII wrapper, and `docs/guide/usage-guide.md` section
27 exposes `Parser::add_group()` to users. A wrapper that compiles but silently
does nothing is worse than an absent method because both the compiler and the
documentation claim the capability.

Two implementation constraints matter:

1. The C validator type `optix_validate_fn` has no user-data parameter
   (`include/optix/optix_validator.h:38-39`), so a `std::function` cannot be
   carried by the C function pointer alone.
2. The C structures already carry ownership information: `struct optix_group`
   and `struct optix_option` both store `owner`
   (`src/optix_internal.h:41`, `116-123`), and a thread-local validator context
   already identifies the option being validated
   (`src/optix_action.c:104-114`, `src/optix_internal.h:201-202`).

The project depends only on the C standard library (INV-05), compiles as
C++20, and prefers no public ABI change without a reason.

## Decision

Complete the three methods inside the C++ wrapper without changing the C API,
any exported symbol, or any public C++ class layout. Recover the owning parser
from `optix_group::owner` and `optix_option::owner`, and store `std::function`
validators in a per-parser C++ state referenced by a new internal `void *`
field on `struct optix`.

## Consequences

- The three methods behave as their header comments describe, and no public
  header signature or class layout changes; the C ABI is untouched.
- A validator function is copied into the parser and lives until the parser is
  destroyed, so a temporary `std::function` at the call site is safe.
- Installing a validator after `optix_freeze()` stays a no-op, matching
  `optix_option_set_validator()`; the header states "install before freeze".
- The internal `struct optix` field is invisible to consumers and is zeroed by
  the existing calloc in `optix_new_with_allocator()`.
- The C++ bridge depends on the internal thread-local validator context; a
  future change to that mechanism must update the bridge in the same change.
- `docs/guide/usage-guide.md` section 27, its zh-CN mirror and the header
  comments must describe the lifetime rule and the grouped-option usage.
- BUG-017 is closed when the tests in TC-033 pass.

## Alternatives considered

- Have `Group` store a `Parser *` - this changes the C++ class layout and
  leaves the public raw-handle constructor unable to create options. Rejected
  because `struct optix_group::owner` already provides the parser.
- Add a public C `optix_option_set_validator_ctx(option, fn, void *ctx)` -
  cleaner for C callers, but it expands the C surface for a C++-only need.
  Rejected for this decision; a separate C-level need can propose it.
- Use a global map keyed by the option pointer - avoids the internal field but
  introduces process-wide mutable state, parser-address reuse hazards and
  cleanup coupling. Rejected.
- Restrict `validator()` to a captureless function pointer - avoids storage
  but changes the documented `std::function` signature. Rejected.
- Remove the three methods from the public API - smaller code, but the
  installed header, FR-025 and the guide promise them. Rejected.

## Verification

TC-033 implements the decision. Its tests are
`test_group_add_option`, `test_group_add_positional`,
`test_validator_accepts` and `test_validator_rejects` in
`tests/test_cpp.cpp`. The decision is implemented only when Debug and Release
CTest pass, `clang-format --dry-run --Werror` is clean for the touched files,
and `tests/check_docs.py` plus `tests/doc_version.py --check` pass. This ADR
must be `Accepted` before TC-033 moves to `Confirmed`.

## Status history

- 2026-12-07: Proposed
- 2026-12-12: Accepted
