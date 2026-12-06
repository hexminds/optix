---
card_id: TC-025
title: Recognize a subcommand only at the first non-option token
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0010]
related_task: [follow-up to BUG-018: command placement]
related_inv: [INV-01, INV-04]
---

# TC-025 Recognize a subcommand only at the first non-option token

## Goal

After this task, a declared subcommand is dispatched only when it is the first
non-option token of the parent parse. `prog commit child` and
`prog -v commit child` dispatch `commit`; `prog a commit child` treats all
three tokens as positional values. Global options may still precede the
command, and `--` still forces positional parsing.

## Basis

- ADR-0010 is `Accepted` and amends the command-placement consequence of
  ADR-0009.
- Measured on 2026-12-06: git, npm, cargo, and go all treat the first
  non-option token as the command; docker and kubectl document the same shape;
  argparse binds a subparser to its registration position. Optix currently
  dispatches a command at any token before `--`.
- INV-04 makes command-line acceptance part of the public contract.

## Change level and rationale

L2. The accepted command lines and the dispatch of declared subcommands change.
No public symbol, header type, or ABI changes. ADR-0010 is accepted first.

## Design (mandatory before coding)

1. **Change points and files**:
   - `src/optix_parser.c`: track whether a positional token has been consumed
     and gate the command branch on that state.
   - `tests/test_greedy_positional.c`: flip the command-after-value case and
     add the command-after-global-option case.
   - `tests/test_commands.c`: add the same rule for a fixed positional.
   - `docs/guide/subcommands.md`, `docs/zh-CN/guide/subcommands.md`: state the
     first-non-option rule and the `--` escape.
   - `docs/guide/positional.md`, `docs/zh-CN/guide/positional.md`: replace the
     "command even after values" bullet.
   - `docs/guide/getopt-comparison.md`,
     `docs/zh-CN/guide/getopt-comparison.md`: correct the command clause.
   - `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`: correct the
     greedy-positional paragraph.
   - `docs/adr/0010-subcommand-first-non-option.md`,
     `docs/adr/0009-greedy-positional-continuation.md`,
     `docs/adr/README.md`, `docs/README.md`: decision, amendment, and indexes.
   - `CHANGELOG.md`, `.ai/bug-log.md`, `.ai/task-cards/TC-025-...`,
     `.ai/task-cards/INDEX.md`, `docs/development-status.md`,
     `docs/development-log.md`, `.ai/sessions/SESSION-20261206-23.md`,
     `.ai/sessions/INDEX.md`: records.

2. **Approach**: add a `bool positional_seen` local to `optix_parse()`. The
   command branch also requires `!positional_seen`. Set the flag when a
   `parse_positional()` call advances `i`, both in the main loop and in the
   response-file loop. `NARGS_0` and a `QUESTION` slot that consumes nothing do
   not set it. The `--` branch needs no change because it never returns to the
   command branch.

3. **Compatibility and impact**: `prog a commit child` changes from "dispatch
   `commit`" to "three positional values" (or an overflow error for fixed
   slots). `prog -v commit child`, `prog commit child`, and
   `prog a -- commit child` are unchanged. Response-file behavior is unchanged
   except that a positional value from a file now also closes the command
   window. No public header or diagnostic change.

4. **Rejected alternatives**: see ADR-0010 — keep the reserved-word rule;
   require the command at `argv[1]`; reject mixed parsers at registration.

5. **Verification**:
   - `test_star_command_after_value_is_positional`: `prog a commit child`
     returns `OPTIX_OK`, `files=[a,commit,child]`, `childfile` is NULL.
   - `test_star_command_after_flag`: `prog -v commit child` dispatches
     `commit`, `childfile=child`, parent `files` is empty, `verbose` set.
   - `test_star_command_after_value_option`: `prog -o out commit child`
     dispatches, `output=out`, `childfile=child`.
   - `test_fixed_command_after_value_is_positional` in `test_commands.c`:
     `prog a commit` with one fixed positional reports
     `OPTIX_ERROR_UNEXPECTED_ARGUMENT` and performs no callback.
   - Existing `prog commit child`, `prog a -- commit child`, and response-file
     cases keep their expectations.
   - Expected values come from ADR-0010 and the existing accessor contract.
   - Then full Debug and Release CTest, pinned
     `clang-format --dry-run --Werror`, `tests/check_docs.py`, and
     `tests/doc_version.py --check`.

## Allowed files

- `src/optix_parser.c`
- `tests/test_greedy_positional.c`, `tests/test_commands.c`
- `docs/guide/subcommands.md`, `docs/zh-CN/guide/subcommands.md`
- `docs/guide/positional.md`, `docs/zh-CN/guide/positional.md`
- `docs/guide/getopt-comparison.md`, `docs/zh-CN/guide/getopt-comparison.md`
- `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`
- `docs/adr/0010-subcommand-first-non-option.md`,
  `docs/adr/0009-greedy-positional-continuation.md`, `docs/adr/README.md`,
  `docs/README.md`
- `CHANGELOG.md`, `.ai/bug-log.md`
- `.ai/task-cards/TC-025-subcommand-first-non-option.md`,
  `.ai/task-cards/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`
- `.ai/sessions/SESSION-20261206-23.md`, `.ai/sessions/INDEX.md`

## Explicitly forbidden

- Editing any file outside the whitelist.
- Changing greedy continuation or response-file expansion semantics.
- Hand-editing generated artifacts or weakening existing assertions.
- General prohibitions in `AGENTS.md` section 8.

## Test plan (written before implementation)

- Modified: `test_star_command_after_value` becomes
  `test_star_command_after_value_is_positional`.
- Added: `test_star_command_after_flag`, `test_star_command_after_value_option`,
  and `test_fixed_command_after_value_is_positional`.
- Red stage: the two "after value" cases must fail against the current parser
  because it dispatches `commit`; the command-first guards must pass.
- Failure paths: fixed-slot overflow is asserted through
  `OPTIX_ERROR_UNEXPECTED_ARGUMENT`; the callback must not run.

## Acceptance

- [x] Red stage: the modified and new cases are observed failing (2 of 15 in
      `test_greedy_positional`, 1 of 11 in `test_commands`).
- [x] Green stage: the new expectations pass and the command-first cases still
      pass (15/15 and 11/11).
- [x] Full verification per the parser-core row of AGENTS.md section 2.2
      (Debug and Release CTest 33/33 each).
- [x] English and Chinese documentation state the same rule.
- [x] Controlled documents version-bumped once in this task.
- [x] No new compiler warnings (only the pre-existing vendored cmocka C4819
      warnings on this code page).
- [ ] Commit only if authorized (not applicable: no commit was authorized).

## Documents to synchronize

- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `docs/adr/README.md`
- [x] `CHANGELOG.md`
- [x] `.ai/sessions/INDEX.md`

## Actual changes / Deviations (fill in on completion)

- `src/optix_parser.c`: added a `positional_seen` flag in `optix_parse()`;
  set when a positional call advances `i`, including in the response-file
  loop; the command branch requires `!positional_seen`.
- `tests/test_greedy_positional.c`: 15 cases; the command-after-value case now
  expects three positional values, and the command-after-flag and
  command-after-value-option guards were added. Red stage 2 failed / 13 passed;
  green 15/15.
- `tests/test_commands.c`: 11 cases; added the fixed-positional case that
  asserts `OPTIX_ERROR_UNEXPECTED_ARGUMENT` and no callback. Red 1 failed;
  green 11/11.
- Documentation: both locales of `guide/subcommands.md`,
  `guide/positional.md`, `guide/getopt-comparison.md`, and
  `guide/usage-guide.md`; `CHANGELOG.md`; ADR-0010; ADR-0009 amendment banner
  and version 0.2; `docs/adr/README.md` 1.0; `docs/README.md` 1.3;
  `docs/development-status.md` 1.36; `docs/development-log.md` 1.36; BUG-018
  wording; `SESSION-20261206-23.md` and its index.
- Verification: Debug and Release CTest 33/33 each; pinned clang-format 22.1.3
  `--dry-run --Werror` exit 0; `check_docs` 40 docs / 39 ids / 176 links /
  423 refs / 10 ADRs / 38 indexed / 339 text files / 76 localized pages;
  `doc_version` 4 changed, 0 stale, 0 skipped; VitePress built 151 Markdown
  files.
- Deviation during red-stage setup: `make_command_parser()` initially omitted
  the `-o` option, so the command-after-value-option guard failed for the
  wrong reason. The option was added before the red evidence was recorded.
- No commit was authorized in this session.
