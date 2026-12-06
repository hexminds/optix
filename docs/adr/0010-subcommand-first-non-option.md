---
title: Recognize a subcommand only at the first non-option token
adr_id: ADR-0010
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# ADR-0010 Recognize a subcommand only at the first non-option token

## Context

ADR-0009 made a greedy positional continue across interleaved options and kept
the existing precedence of the top-level scan: any declared command name before
`--` is dispatched, even after a positional value. As a result,
`prog a commit child` runs the `commit` subcommand and keeps only `a` in the
parent's `files` list.

That precedence is an outlier. Measured on 2026-12-06:

| Tool | Command | Result |
| --- | --- | --- |
| git 2.56.1 | `git foo status` | `git: 'foo' is not a git command` |
| npm 12.2.3 | `npm notacommand install` | `Unknown command: "notacommand"` |
| cargo 1.99.1 | `cargo foo build` | `error: no such command: 'foo'` |
| go 1.23.4 | `go foo build` | `go foo: unknown command` |
| git | `git -C . status` | global option before the command works |
| go | `go -C . version` | global option before the command works |

The published syntax follows the same rule: `cargo [options] command [args]`
and `kubectl [command] [TYPE] [NAME] [flags]`. Docker uses
`docker [OPTIONS] COMMAND`. Python argparse is position-based: a subparser
occupies its registration position, so a positional registered before it must
come first, but the command is still not recognized at an arbitrary later
token. The usage guide's help shape is also `prog [OPTIONS] COMMAND [ARGS...]`.

The current rule therefore differs from mainstream CLIs and from the documented
help shape. It also means a file named like a command cannot be passed after a
positional value without `--`.

## Decision

A declared subcommand is dispatched only when it is the **first non-option
token** of the parent parse. Global options and their values may precede it.
Once a positional token has been consumed, later command names are ordinary
positional values. `--` still disables command recognition for the rest of the
command line.

A positional token consumed from a response file counts as a consumed
positional, so a command name after that response file is also a value. Tokens
inside a response file still do not dispatch subcommands, which is unchanged.

## Consequences

- `prog commit child` and `prog -v commit child` dispatch `commit`.
- `prog a commit child` and `prog a -v commit child` no longer dispatch; with a
  `STAR` positional they store `[a, commit, child]`, and with fixed slots the
  extra tokens may overflow with `OPTIX_ERROR_UNEXPECTED_ARGUMENT`.
- `prog a -- commit child` is unchanged: `--` forces positional parsing.
- A parser that declares both parent positionals and subcommands now requires
  the command first; parent positional values cannot precede the command.
- ADR-0009's consequence that a subcommand is dispatched after positional
  values is amended. Its decision about greedy continuation is unchanged.
- No public header, ABI, or diagnostic change.

## Alternatives considered

- **Keep the reserved-word rule from ADR-0009.** Rejected: it is an outlier,
  surprises users, and steals file names that match a command.
- **Require the command literally at `argv[1]`.** Rejected: global options
  before the command (`git -C repo commit`, `prog -v commit`) are common, and
  the first non-option token already handles them without a special case.
- **Reject parsers that mix parent positionals and subcommands at registration
  time.** Rejected: it is stricter than needed and would also reject valid
  parsers that only use options before the command.

## Verification

- `tests/test_greedy_positional.c`: a command after a value is positional; a
  command after a flag or a value-taking global option is still dispatched;
  `--` still forces positional parsing.
- `tests/test_commands.c`: the same rule with a fixed positional.
- Full Debug and Release CTest, pinned `clang-format --dry-run --Werror`,
  `tests/check_docs.py`, and `tests/doc_version.py --check`.

## Status history

- 2026-12-06: Proposed and accepted on the maintainer's explicit choice of the
  mainstream first-non-option rule after the measured comparison with git, npm,
  cargo, go, docker, kubectl, and argparse.
