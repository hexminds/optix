---
card_id: TC-021
title: Invoke a subcommand callback only after a successful subparse
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0007]
related_task: [comparison-driven backlog: subcommand callbacks on failed subparses]
related_inv: [INV-01, INV-04]
---

# TC-021 Invoke a subcommand callback only after a successful subparse

## Goal

After this task, a subcommand callback runs only when the subcommand's own
arguments parsed successfully. A failed subparse still returns its error code
and message through the parent result and still transfers any values parsed
before the failure, but no callback side effect occurs.

## Basis

- ADR-0007 is `Accepted` and decides the rule.
- FR-008 dispatches subcommands through `optix_add_command` and
  `optix_command_get_parser`; its evidence is `tests/test_commands.c`.
- Measured on 2026-12-06: `git commit --unknown` returns
  `OPTIX_ERROR_UNKNOWN` and still sets the callback flag. The new red test
  failed with `0 != 1` before any source change.

## Change level and rationale

L2. Observable public-API behavior changes: whether a caller-supplied callback
runs on a failed parse. No header type, symbol, error code, or diagnostic text
changes, but ADR-0007 is required and accepted first.

## Design (mandatory before coding)

1. **Change points and files**:
   - `src/optix_parser.c`: capture the sub-result error state, then gate the
     callback on it.
   - `tests/test_commands.c`: add the failing-on-`--unknown` case and register
     it.
   - `include/optix/optix_command.h`: state the success condition for callback
     invocation.
   - `docs/api/commands.md`, `docs/zh-CN/api/commands.md`: mirror the header
     contract.
   - `docs/adr/0007-subcommand-callback-on-success.md`,
     `docs/adr/README.md`, `.ai/task-cards/TC-021-subcommand-callback-on-success.md`,
     `.ai/task-cards/INDEX.md`: decision and authorization records.

2. **Approach**: in the matched-subcommand branch, evaluate
   `sub->error_code == OPTIX_OK` before `optix_free_result(sub)` and store it in
   a local boolean. Keep value transfer and error propagation unchanged. After
   freeing the sub-result, invoke `cmd->callback` only when the boolean is true.
   The parser's allocator and ownership paths are untouched.

3. **Compatibility and impact**: no ABI change; `optix_callback_fn` and
   `struct optix_command` keep their layouts. Existing success-path tests
   (`test_subcommand_callback`, `test_multiple_subcommands`) must still observe
   exactly one callback. The failure path now differs, and the header plus the
   English and Chinese API pages state the new condition. No golden output or
   example changes.

4. **Rejected alternatives**: see ADR-0007 — keep invoking unconditionally;
   extend the callback signature with a result/error; skip the value transfer
   on failure. All were rejected for the reasons recorded there.

5. **Verification**: `test_subcommand_callback_skipped_on_failure` (red before
   the change, green after) plus the existing success-path callback tests.
   Expected values come from ADR-0007 and the documented error codes. Then run
   full Debug and Release CTest, the pinned `clang-format --dry-run --Werror`
   check, and `tests/check_docs.py`.

## Allowed files

- `src/optix_parser.c`
- `tests/test_commands.c`
- `include/optix/optix_command.h`
- `docs/api/commands.md`, `docs/zh-CN/api/commands.md`
- `docs/adr/0007-subcommand-callback-on-success.md`, `docs/adr/README.md`
- `.ai/task-cards/TC-021-subcommand-callback-on-success.md`,
  `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261206-17.md`, `.ai/sessions/INDEX.md`
- `docs/development-log.md`

## Acceptance

- [x] A failed subparse returns its error and leaves the callback uncalled.
- [x] A successful subparse still calls the callback exactly once.
- [x] Header and both API pages state the success condition.
- [x] Debug and Release CTest pass, including the new case.
- [x] `clang-format --dry-run --Werror` and `tests/check_docs.py` pass.

## Actual changes / Deviations (fill in on completion)

- `src/optix_parser.c`: captured `sub_ok` before freeing the sub-result and
  gated `cmd->callback` on it. Value transfer and error propagation unchanged.
- `tests/test_commands.c`: new `test_subcommand_callback_skipped_on_failure`.
  Red first: `0 != 1` at the callback-flag assertion; green after the change.
  The existing success-path callback tests still pass.
- `include/optix/optix_command.h`, `docs/api/commands.md`,
  `docs/zh-CN/api/commands.md`: callback timing now states the success
  condition.
- Verification: Debug CTest 32/32 and Release CTest 32/32; pinned
  `clang-format --dry-run --Werror` exit 0; `check_docs` 37 docs / 171 links /
  372 refs / 7 ADRs / 35 indexed.
- Deviation: no commit was made; the maintainer has not authorized one in this
  session. The record therefore carries no commit hash.
