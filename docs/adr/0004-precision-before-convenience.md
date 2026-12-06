---
title: Make precision the first design goal
adr_id: ADR-0004
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# ADR-0004 Make precision the first design goal

## Context

optix turns `argv`, environment variables, and a KEY=VALUE file into typed values. Each of those surfaces can be read in more than one way when the input is under-specified, and the library has already been asked once to stop guessing: ADR-0002 made every non-exact long-option prefix a blocking diagnostic instead of an applied option. Two comparisons forced the general rule recorded here.

**Comparison 1 - glibc `getopt`.** An option declared `p::` takes an optional argument. `man 3 getopt` states that the argument is the text that follows the option letter in the *same* argv element (for example `-pvalue`), and that `optarg` is zero when that text is absent. There is no in-word ambiguity, because the rest of the element always belongs to the option. The neighbouring rule for a *required* argument is the opposite: the next argv element is consumed whatever it looks like, so `-n -1` stores `-1` as the argument of `-n` and the program never sees `-1` as an option (same page, NOTES). The mechanics are precise; the intent is not recoverable.

**Comparison 2 - this tree.** A read-only audit on 2026-12-06 found that optix implements only half of `OPTIX_NARGS_QUESTION` for options. `parse_short_option()` and `parse_long_option()` treat every option whose `nargs` is not `OPTIX_NARGS_0` as value-requiring (`src/optix_parser.c:381`, `src/optix_parser.c:432`), while `parse_positional()` implements the optional case (`src/optix_parser.c:511`). Measured on `build/cmake-modern-debug/examples/arrays.exe`, which registers `-t/--tag` with `OPTIX_NARGS_QUESTION`: `--tag` and `-t` fail with `option requires an argument`; `-t -I/x` stores `-I/x` as the tag and never parses `-I`; `-t file1.txt` consumes the positional; `-t --tag=x` stores the whole token. Meanwhile `include/optix/optix_types.h:145` documents the option as "Zero or one argument (the argument is optional)" and `src/optix_argument.c:204` marks it `required = false`. The defect is recorded as BUG-006.

Both cases share a shape: the parser accepts a token it cannot interpret unambiguously, resolves the ambiguity by a rule the caller cannot see, and then runs without a diagnostic while doing something the user did not write. That is the failure mode this decision rules out, on every surface, not only on this one defect.

## Decision

Precision is the first design goal of optix, ahead of convenience and ahead of matching another parser's behaviour: every token, value, and configuration entry has exactly one documented interpretation, and when the input is under-specified optix reports a diagnostic instead of inferring an interpretation.

Four operational rules follow. Each one is observable from outside, so each one can be tested:

1. **One reading per token.** A parsing path may not silently reinterpret a token it has already accepted, and no token is consumed as a value merely because a value was expected elsewhere.
2. **Absent is not empty.** "The user supplied no value" and "the user supplied an empty value" are distinct states with distinct results.
3. **No implicit conversion.** A value is converted only by the documented rule for its declared type; every other input produces a diagnostic with a stable error code (INV-06). No fallback, clamp, or best-effort guess.
4. **Ambiguity is resolved by the caller, not by the parser.** Where two readings are possible, the syntax must provide an explicit separator (attached form, `=`, `--`) and only the separated form is accepted; otherwise the input is rejected.

## Consequences

- Every parsing surface is specified and tested as a three-case matrix: value present, value absent, value ambiguous. Surfaces: short options, long options, positionals, the `--` terminator, environment variables, the config file, response files, and subcommands.
- `OPTIX_NARGS_QUESTION` must mean one thing for options and for positionals. The option path currently violates rules 1 and 2, so it needs the defect record (BUG-006), a fix card, and regression tests before the two paths can be called consistent (INV-01).
- Shipped convenience behaviour is measured against the rules instead of being preserved by default. Greedy collection by `*` and `+` stops at a token that looks like an option, which satisfies rule 4; a negative number that begins with `-` is not exempt, so an optional positional cannot receive one. That is a documented limitation, not a silent guess, and the limitation must appear in the user documentation rather than only in code. (Amended by [ADR-0005](0005-numeric-positional-exception.md): the limitation now holds only while the declaration table and a whole-token numeric parse cannot prove the token is not an option.)
- Diagnostics added to satisfy a rule are part of the public contract (INV-04): wording, error code, and category are decided together, and Golden output changes in the same batch.
- Where a rule cannot be satisfied without removing a documented behaviour, the change is L2 and needs its own ADR. This ADR does not by itself authorize changing any existing documented behaviour.
- The principle enters through `docs/development/scope.md` -> Principles, which outranks this ADR (AGENTS.md §1); task cards must state the three-case matrix for any new parsing surface (AGENTS.md §2.1).

## Alternatives considered

- **Adopt the glibc `getopt` rule set as the specification.** Rejected: its optional-argument rule is unambiguous, but its required-argument rule silently consumes the next token, which is exactly the behaviour rule 1 forbids.
- **Adopt the Python `argparse` rule (`nargs="?"` consumes the next token when the token does not start with `-`).** Rejected: the reading then depends on the *shape* of an unrelated token, so a positional can be stolen with no diagnostic, which contradicts rules 1 and 4.
- **Keep convenience first and document the caveats.** Rejected: that is the status quo that produced BUG-006; a caveat in prose does not stop a program from running differently from what the user wrote.
- **Declare optional arguments out of scope and support none of them.** Rejected: `?` is already in the public `optix_nargs` enum, in `docs/guide/` and in `examples/arrays.c`, so the surface exists and must be specified rather than deleted.

## Verification

- Binding through `docs/development/scope.md` -> Principles; `tests/check_docs.py` must stay green after every record change.
- Evidence for the immediate defect: BUG-006 holds the symptom, root cause, and the measured command lines; the fix requires red-first tests for `-t`, `-tfoo`, `-t -a`, `-t value`, `--tag`, and `--tag=`, plus full Debug and Release CTest.
- For any later surface, the design section of its task card must carry the three-case matrix, and the card's verification step must name the test that covers each case.

## Status history

- 2026-12-06T17:24:31+08:00: Proposed and accepted on the maintainer's explicit instruction for this principle in the same session; no separate review cycle was requested.
- 2026-12-06T19:39:52+08:00: Consequences amended by [ADR-0005](0005-numeric-positional-exception.md) — a numeric token whose character after `-` names no declared short option is a positional value. Rules 1 and 4 stand; rule 4 gains the exhaustive shape proof as a second admissible resolver.
