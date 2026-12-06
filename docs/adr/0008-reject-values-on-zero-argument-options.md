---
title: Reject an attached value on a zero-argument option
adr_id: ADR-0008
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# ADR-0008 Reject an attached value on a zero-argument option

## Context

An option registered as `OPTIX_NARGS_0` declares that it takes no value. The
long-option parser nevertheless accepts `--verbose=1`, passes the text `1` to
the option action, and continues; a `STORE_TRUE` action ignores it, so
`--verbose=0` also sets the flag. The same branch treats
`OPTIX_STORE_TRUE`, `OPTIX_STORE_FALSE`, `OPTIX_COUNT`, `OPTIX_HELP`, and
`OPTIX_VERSION` as value-less regardless of `nargs`, so the loose acceptance
also applies to those actions.

The short-option parser is stricter but confusing: `-v=1` leaves `=` to be
looked up as another short option and fails with `unknown option '-='`.
`getopt_long` rejects an argument on a `no_argument` option, and the precision
principle in ADR-0004 requires the parser to reject a form it cannot interpret
rather than silently ignore part of the command line.

## Decision

A long option that takes no value rejects an attached `=text` with
`OPTIX_ERROR_UNEXPECTED_ARGUMENT` and the message
`option '--verbose' does not take an argument`, whether the text is empty or
not. The bare form `--verbose` remains valid. A short zero-argument option
followed by `=` in the same word (`-v=1`, `-v=`) is rejected with the same code
and the message `option '-v' does not take an argument`.

Options that require a value (`OPTIX_NARGS_1`) and options with an optional
value (`OPTIX_NARGS_QUESTION`) keep their current forms, including
`--output=`, `--tag=`, and `-t=`.

## Consequences

- `--verbose`, `--verbose=`, and `--verbose=1` no longer share one outcome:
  only the bare form succeeds.
- A script that used `--flag=1` as a synonym for `--flag` now fails instead of
  having its text silently discarded. This is a deliberate CLI-visible change;
  the project is at 0.1.0 and never documented the synonym.
- Long and short zero-argument options now report the same category and wording
  for the same mistake, removing the `unknown option '-='` diagnostic.
- No public symbol, header type, or ABI changes. The error category already
  exists in `optix_error_code`.
- The syntax matrix, current limitations, getopt comparison, and the three-state
  input contract must state the rejected forms.

## Alternatives considered

- **Keep accepting and ignoring the text.** Rejected: `--force=0` would still
  enable force, which is a silent misinterpretation, and the behavior
  contradicts the meaning of `OPTIX_NARGS_0`.
- **Interpret `=true|false|1|0` as a boolean.** Rejected: it adds a second
  boolean syntax that does not apply to `COUNT`, `HELP`, or `VERSION`, and
  still diverges from `getopt_long`.
- **Reject only non-empty text.** Rejected: `--verbose=` is equally
  unsupported, and accepting it would preserve the ambiguity.
- **Tighten only the long form.** Rejected: it would leave short and long
  options with different diagnostics for the same contract violation.

## Verification

- `tests/test_options.c` covers the bare long and short forms, rejected
  `--verbose=1`, rejected `--verbose=`, rejected `-v=1`, and unchanged
  `--output=file` and `--tag=` handling.
- The error code and message come from this ADR and the existing
  `OPTIX_ERROR_UNEXPECTED_ARGUMENT` definition.
- Full Debug and Release CTest, the pinned `clang-format --dry-run --Werror`
  check, and `tests/check_docs.py` must stay green.

## Status history

- 2026-12-06: Proposed and accepted on the maintainer's explicit approval of
  the strict-rejection option and the corrected bare-form rule.
