---
title: Let greedy positionals continue across interleaved options
adr_id: ADR-0009
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# ADR-0009 Let greedy positionals continue across interleaved options

> **Amended by ADR-0010 (2026-12-06):** a declared subcommand is now
> dispatched only at the first non-option token. The greedy-continuation rule
> in this ADR is unchanged; the statements below that let a command name after
> a positional value dispatch a subcommand are superseded.

## Context

`OPTIX_NARGS_STAR` and `OPTIX_NARGS_PLUS` are documented as greedy: they
collect every remaining non-option token. The implementation instead collects a
run inside one `parse_positional()` call, stops at the first option, and then
advances the positional cursor unconditionally. The cursor never moves back, so
every later non-option token overflows the positional list.

Measured on 2026-12-06 with `-v` as a flag, `-o/--output` taking a value, and a
single `OPTIX_NARGS_STAR` positional named `files`:

| Command line | Actual result |
| --- | --- |
| `prog a -v b` | `OPTIX_ERROR_UNEXPECTED_ARGUMENT`, `files=[a]` |
| `prog a -o out b` | same error, `output=out` |
| `prog a -- b` | same error, `files=[a]` |
| `prog a commit child` with a `commit` subcommand | command not dispatched; `files=[a,commit,child]` |
| `prog a @args.rsp` | `@args.rsp` stored literally, not expanded |
| response file holding `commit child` | command not dispatched; both tokens are positional |
| `prog @args.rsp outer` | response token advances the shared cursor; `outer` errors |

The top-level loop already applies the order `--` -> response file -> subcommand
-> long option -> short option -> positional to each token. The greedy branch
bypasses that order for the tokens it swallows, so a declared subcommand or a
response-file prefix is silently ignored once a greedy positional has started.

GNU `getopt` permutes `argv` and leaves the non-option operands after
`optind`, so an application collects `a` and `b` after `-v` without error.
POSIX `+` mode stops scanning at the first operand and treats `-v` and `b` as
operands. The current optix behavior matches neither, and the usage guide's
statement that options are recognized anywhere before `--` is false for greedy
positionals.

## Decision

A greedy positional consumes exactly one token per dispatch and stays the
current positional for the rest of the scan. Every token therefore passes
through the top-level order, which lets an option, `--`, a response-file prefix,
or a subcommand appear between two values, after which the next non-option token
resumes the same greedy slot. `OPTIX_NARGS_PLUS` keeps its existing
"at least one value" requirement through the required-positional check.

A greedy positional must be registered after every fixed positional argument.
Positionals registered after it are unreachable; that was already true when no
option interrupted the run, and this decision makes the behavior uniform.

## Consequences

- `prog a -v b` yields `files=[a,b]` and sets `verbose`; `prog a -- b` yields
  `files=[a,b]`; `prog a -o out b` yields `files=[a,b]` and `output=out`.
- A subcommand name is dispatched even after positional values:
  `prog a commit child` runs `commit`. Use `--` to pass a literal `commit` as a
  positional value.
- `prog a @args.rsp` expands the response file. Tokens inside a response file
  still do not dispatch subcommands, which is unchanged.
- Fixed-positional overflow after `--` still reports
  `OPTIX_ERROR_UNEXPECTED_ARGUMENT`; no new diagnostic or error code is added.
- A parser that registered another positional after `STAR`/`PLUS` cannot fill
  it. The user documentation must say that greedy positionals are declared
  last, and the getopt comparison must stop claiming options are recognized
  anywhere before `--`.
- No public header, ABI, or option-syntax change.

## Alternatives considered

- **Advance the cursor only when the greedy positional is not last.** Rejected:
  the meaning of a command line would depend on a lookahead over the remaining
  positional list, which is harder to document and still differs from getopt.
- **Reserve trailing tokens for following positionals (argparse style).**
  Rejected: it needs counting and lookahead across interleaved options and
  replaces the registration-order model; out of scope for this fix.
- **Keep rejecting the interrupted form but improve the diagnostic.** Rejected:
  it still rejects command lines that GNU getopt accepts, and the defect report
  asked for the GNU-compatible outcome.
- **Let a greedy run swallow `@file` and command names as before.** Rejected:
  it hides declared behavior and prevents response-file expansion after a value.

## Verification

- `tests/test_greedy_positional.c` covers option interruption for flags and
  value-taking options, `--` after a value, negative numeric values, command
  dispatch after a value, response-file expansion after a value, and outer
  continuation after a response file.
- Existing `tests/test_double_dash.c`, `tests/test_positional.c`, and
  `tests/test_optional_arg.c` cases keep their expectations.
- Full Debug and Release CTest, pinned `clang-format --dry-run --Werror`,
  `tests/check_docs.py`, and `tests/doc_version.py --check`.

## Status history

- 2026-12-06: Proposed and accepted on the maintainer's explicit approval of
  BUG-018 and the L2 fix scope: the greedy slot continues across interleaved
  options, and subcommand and response-file tokens are no longer swallowed.
- 2026-12-06: Amended by ADR-0010; command names after a positional value are
  ordinary positional values. Greedy continuation across options is unchanged.
