---
title: Admit a numeric exception for positional values
adr_id: ADR-0005
version: 0.3
status: Accepted
owner: maintainers
last_reviewed: 2026-12-13
source_of_truth: true
---

# ADR-0005 Admit a numeric exception for positional values

## Context

ADR-0004 made precision the first design goal and, in its Consequences, decided that a token beginning with `-` has no exemption: a negative number is read as an option, and a caller who wants `-5` in a positional slot must write `-- -5`. That consequence is binding, so the reading `basic -5` → `unknown option '-5'` is currently a documented limitation rather than a defect.

The limitation is measurable and it costs every caller the same two characters. Measured on 2026-12-06 with `build/cmake-modern-debug/examples/basic.exe`, which declares one `OPTIX_NARGS_1` positional:

```
$ ./basic.exe -5          Error: unknown option '-5'
$ ./basic.exe -0.5        Error: unknown option '-0'
$ ./basic.exe -- -5       Input:  -5
$ ./basic.exe -o -5 x     Output: -5          (option-value position, unaffected)
```

Two facts about the tree decide how the exception may be written:

- Short option names are not validated against a character class (`src/optix_argument.c:139`), so `-5` *can* legitimately be a declared option. A numeric exception must therefore not be unconditional.
- `optix_find_option_short()` (`src/optix_argument.c:346`) answers the declaration question exhaustively, in bounded time, for any character.

ADR-0004's Alternatives rejected the Python `argparse` rule because the reading there depends on the shape of an *unrelated* token: `nargs="?"` steals a positional whenever the pending token does not start with `-`, so a value the user never wrote can be consumed with no diagnostic. That objection is about *inference under a pending value*, not about shape as such. A rule that only asks whether the token itself can possibly be an option — answered by the declaration table plus a whole-token parse — produces one reading rather than a guess.

## Decision

optix treats a token as a short-option cluster only when the character after `-` names a declared short option. A token that is not such a cluster, and whose whole spelling is a number (a `-` followed by a digit or `.`, fully parsed as a decimal number by a locale-independent ASCII grammar — digits, an optional fraction, and an optional `e`/`E` exponent — with at least one digit present), is a positional value. The numeric test is decided by byte comparison alone, never by `strtod`, so a process locale cannot change the reading. Every other `-`-prefixed token keeps its current diagnostic.

This amends ADR-0004's Consequences: the negative-number limitation holds only while the declaration table cannot prove the token is not an option.

## Consequences

- ADR-0004 rule 4 now reads with a second admissible resolver: an explicit separator, *or* an exhaustive proof that the alternative reading does not exist. The proof must be exhaustive (declaration lookup, whole-token parse) and must be decided by the token alone; anything weaker remains a guess and is still forbidden.
- `basic -5` stores `-5` in the first positional slot; `-0.5`, `-.5`, `-1e3` and `-0x1f` behave the same way. `-- -5` keeps working and remains the spelling that needs no reasoning at all.
- Typos stay errors: `-q` and `-5x` still produce `OPTIX_ERROR_UNKNOWN`, and `-inf` is not numeric by this grammar because the character after `-` is not a digit or `.`.
- A declared digit option wins over the numeric reading: with `'5'` registered, `-5` is an option cluster, so the rule never overrides an explicit declaration.
- The overflow diagnostic changes for a command that declares no free positional slot: `-5` becomes `OPTIX_ERROR_UNEXPECTED_ARGUMENT` (`unexpected positional argument`) instead of `OPTIX_ERROR_UNKNOWN`, because the token is not an option at all. This is user-visible and must reach `CHANGELOG.md` and the contract page.
- `docs/development/input-contract.md` §2 row 3 and §5 Q-1 close; both usage-guide editions gain the rule; `docs/development/traceability.md` cites the new test; TC-014 carries the implementation and the verification.

## Alternatives considered

- **Keep ADR-0004's stance and only document `--`.** Rejected: it charges every caller a separator for a token that provably cannot be an option, and the resulting diagnostic names a spelling (`unknown option '-5'`) that the user never intended as an option.
- **Any unregistered `-X` token becomes a positional.** Rejected: it silences genuine typos (`-q` for `-t`) by turning them into positional values, which breaks ADR-0004 rules 1 and 3 — the failure mode the whole ADR set exists to prevent.
- **Accept only integers (`-[0-9]+`).** Rejected: floats are the common case for offsets and deltas; a grammar that rejects `-0.5` while accepting `-5` makes the rule harder to state and to remember without buying any precision.
- **Decide by whether a positional slot is free.** Rejected: the same token would then have two readings depending on unrelated state, contradicting ADR-0004 rule 1 and making the diagnostic depend on parse order.
- **Validate short option names to letters only, then exempt digits.** Rejected: it removes a capability (digit options) to avoid writing one condition, and would break any existing parser that registers one.

## Verification

- TC-014 implements the rule in one predicate reused by the top-level dispatch, the response-file dispatch, and the two positional predicates.
- `tests/test_negative_positional.c` covers: `-5`, `-0.5`, `-.5`, `-1e3` stored as positional values; a declared `'5'` option taking precedence; `-q` and `-5x` and `-inf` still rejected with `OPTIX_ERROR_UNKNOWN`; no free slot yielding `OPTIX_ERROR_UNEXPECTED_ARGUMENT`; greedy `*` collection; the `?` skip predicate; and the `-- -5` and `-o -5` regressions.
- `tests/test_negative_positional.c` also carries `test_negative_decimal_locale_independent`, which sets a comma-decimal locale (`de_DE`, `fr_FR`, `German_Germany.1252`, ...) with `setlocale(LC_NUMERIC, ...)`, proves the locale took effect (`strtod("-1.5", &end)` under it leaves the `.` unconsumed), and asserts that `-1.5` still lands in the positional slot through the ASCII-only grammar; the case restores the original locale and `skip()`s when no comma-decimal locale is installed.
- `tests/check_docs.py`, `tests/doc_version.py --check`, the context-budget gate, and full Debug and Release CTest must stay green; the ADR index must list this record.

## Status history

- 2026-12-06T19:37:14+08:00: Proposed and accepted on the maintainer's explicit instruction, choosing a new record over amending ADR-0004, after the conflict with ADR-0004's Consequences was raised in the same session.
- 2026-12-13T11:39:28+08:00: Decision wording amended (BUG-022 / INV-07) to remove the `strtod` reference: the whole-token numeric test is now a locale-independent ASCII grammar, because `strtod` honours `LC_NUMERIC` and let a process locale change the classification of `-1.5` and similar tokens. The observable rule (digit/`.` prefix, whole-token decimal parse, at least one digit) is unchanged.
- 2026-12-13T13:12:28+08:00: Verification amended (version 0.3) to record the empirical locale check that version 0.2 left open: `test_negative_decimal_locale_independent` in `tests/test_negative_positional.c` sets a comma-decimal locale, proves it took effect, and asserts the ASCII grammar still classifies `-1.5` as a positional. The "byte comparison alone" guarantee now has a runnable test rather than only a construction argument.
