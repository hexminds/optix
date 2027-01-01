---
title: Reject abbreviated long options with a non-blocking warning
adr_id: ADR-0002
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# ADR-0002 Reject abbreviated long options with a non-blocking warning

## Context

`parse_long_option()` currently accepts any unique prefix of a registered long option and silently applies that option's action. It also contains a defect: the `ambiguous` flag is set on the *first* non-exact prefix match, so even a unique abbreviation is reported as `OPTIX_ERROR_AMBIGUOUS_OPTION`, and the diagnostic lists no candidates. Measurements on 2026-12-05 reproduced `options.exe --nam foo` and `--n foo` both printing `Error: option is ambiguous` while `name` was the only match.

The user compared this with glibc `getopt_long`, cofyc/argparse, and the upstream `argparse-c`, then chose a policy that prioritizes correctness over guessing: a prefix that is not an exact full name must never be applied, whether it matches one option or several. The user further decided that parsing must continue after such a token and that the program must not execute on the result. [`INV-06`](../development/scope.md) requires a stable error code per diagnostic; [`INV-04`](../development/scope.md) makes diagnostic text part of the public contract.

## Decision

An exact long-option name is the only form that applies an action. Any token whose name is a proper prefix of one or more registered long options is rejected with a warning that lists every full candidate; parsing continues to the end of `argv`, but the returned result carries a non-`OPTIX_OK` code so the caller does not execute the command. Shell completion exposes only full option names, so the suggested spelling can never trigger the warning.

## Consequences

- The unique-abbreviation path changes from "silently apply" to "warn and block". Programs that relied on abbreviations must switch to full names; shell completion is the documented migration path.
- Two diagnostics are distinguished: a single prefix match yields `OPTIX_ERROR_ABBREVIATED_OPTION` (new code appended to the enum), and multiple prefix matches yield `OPTIX_ERROR_AMBIGUOUS_OPTION`. Both are written to stderr in a stable format and stored in the result.
- Because parsing continues, a later diagnostic does not replace the first one: post-parse validation is skipped once a diagnostic exists.
- `src/optix_types.h`, `src/optix_error.c`, `src/optix_parser.c`, the four completion generators, both usage-guide locales, `tracking/bug-log.md`, and the status/traceability records must change in the same batch.
- A runtime completion helper lets applications offer the same full-name candidates the parser accepts; a new example demonstrates the warning and the helper together.

## Alternatives considered

- **Resolve a unique abbreviation silently (glibc behavior)** — rejected: the user explicitly required that a single match also warn and not execute.
- **Stop parsing at the first abbreviation** — rejected: the user chose "continue parsing, but do not execute" so all diagnostics can be collected in one run.
- **Warn to stderr but return `OPTIX_OK`** — rejected: a successful result would let callers execute the command, violating "correctness first".
- **Return the existing `OPTIX_ERROR_AMBIGUOUS_OPTION` for both cases** — rejected: `INV-06` wants a stable code per diagnostic category, and "abbreviated" and "ambiguous" are different categories.

## Verification

- TC-002 records the red/green evidence and the full verification matrix.
- `tests/test_abbreviation.c` covers unique abbreviation, multiple candidates, exact match, continued parsing, and the non-executable result; `tests/test_complete.c` covers full-name-only candidates.
- Full Debug and Release CTest, `OPTIX_WERROR=ON`, `tests/check_docs.py`, `tests/doc_version.py --check`, and a VitePress build must all pass.

## Status history

- 2026-12-05: Proposed, then Accepted per the user's explicit design answers in this turn (continue parsing but do not execute; enhance completion and add a demo; record the decision in an ADR and both guide locales).
