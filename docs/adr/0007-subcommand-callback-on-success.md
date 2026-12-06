---
title: Invoke a subcommand callback only after a successful subparse
adr_id: ADR-0007
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# ADR-0007 Invoke a subcommand callback only after a successful subparse

## Context

`optix_parse()` dispatches a matched subcommand by calling `optix_parse()` on
the command's parser, copying the values it produced into the parent result,
propagating any error code and message, and then invoking `cmd->callback`
unconditionally (`src/optix_parser.c:229-246`). The callback signature
`optix_callback_fn(struct optix *, void *)` receives no result and therefore
cannot observe that the subparse failed.

The current behavior is measurable: with a `commit` subcommand whose parser
rejects `--unknown`, `optix_parse()` returns `OPTIX_ERROR_UNKNOWN` and still
sets the callback flag. A callback is normally a side effect — writing a file,
starting a build, contacting a remote — so the call can act on a command line
the subparser has already rejected. The installed header states only that the
callback runs "when the subcommand is matched" (`include/optix/optix_command.h`
line 25), which does not require execution after a failed parse.

Comparable tools gate execution on validation: Click runs a command callback
only after its parameters validate successfully, and git never executes a
subcommand whose arguments failed to parse. The precision principle in
`docs/development/scope.md` and ADR-0004 also favours not running an action on
input the library has diagnosed as invalid.

## Decision

A subcommand callback is invoked only when the subcommand's own parse returned
`OPTIX_OK`. When that parse fails, the parent result carries the subcommand's
error code and message as it does today, and the callback is not called.

Values successfully parsed before the failure continue to be transferred to the
parent result, so callers can still inspect them; only the callback execution is
gated.

## Consequences

- `optix_parse()` records the subparse status before freeing the sub-result and
  uses it to gate the callback. No public header, symbol, struct layout, error
  code, or diagnostic text changes.
- Existing successful-dispatch tests keep their expectations: the callback
  still runs exactly once when the subcommand parses.
- Documentation that states callback timing is updated in
  `include/optix/optix_command.h`, `docs/api/commands.md`, and
  `docs/zh-CN/api/commands.md`.
- A callback can no longer be relied on to run for a rejected command line.
  Applications that used it to observe failed subcommands must inspect the
  result's error code instead, which is the documented failure channel.

## Alternatives considered

- **Keep invoking the callback on failure.** Rejected: the callback cannot see
  the error, so every adopter would repeat the same mistake and perform side
  effects for a command line the library already rejected.
- **Add a result or error parameter to the callback.** Rejected: it changes a
  public function-pointer type and breaks every existing callback, for a
  notification the parent result already provides.
- **Skip the value transfer when the subparse fails.** Rejected: it removes
  diagnostics and partial values callers may want, and changes more observable
  behavior than the defect requires.

## Verification

- `tests/test_commands.c::test_subcommand_callback_skipped_on_failure` uses a
  subparser that rejects `--unknown`, asserts a non-`OPTIX_OK` result, and
  asserts the callback flag stayed clear.
- `tests/test_commands.c::test_subcommand_callback` keeps the success path
  covered: the callback runs exactly once after a valid subparse.
- Full Debug and Release CTest, the pinned `clang-format` check, and
  `tests/check_docs.py` must stay green.

## Status history

- 2026-12-06: Proposed and accepted on the maintainer's explicit selection of
  the recommended subcommand-failure option in the comparison-driven backlog.
