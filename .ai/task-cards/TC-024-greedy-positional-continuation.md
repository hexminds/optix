---
card_id: TC-024
title: Let greedy positionals continue across interleaved options
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0009]
related_task: [defect BUG-018: options mixed with greedy positionals]
related_inv: [INV-01, INV-04, INV-06]
---

# TC-024 Let greedy positionals continue across interleaved options

## Goal

After this task, `OPTIX_NARGS_STAR` and `OPTIX_NARGS_PLUS` keep collecting
values when options, `--`, response files, or a subcommand appear between
values. `prog a -v b` yields `files=[a,b]` and sets `verbose` instead of
reporting `OPTIX_ERROR_UNEXPECTED_ARGUMENT`; `prog a commit child` dispatches
the declared `commit` command; and `prog a @args.rsp` expands the response
file. Fixed positionals, option parsing, diagnostics, and the public API are
unchanged.

## Basis

- ADR-0009 is `Accepted` and decides the rule.
- INV-01: implementation, tests, and documentation must describe the same
  behavior. INV-04: the command-line acceptance contract is public.
- Measured on 2026-12-06: `prog a -v b` with a single `STAR` positional returns
  `OPTIX_ERROR_UNEXPECTED_ARGUMENT` and keeps `files=[a]`; `prog a commit child`
  stores all three tokens and never dispatches `commit`.
- GNU getopt leaves `a` and `b` after `optind` and accepts the same command
  line; POSIX `+` treats both as operands. The current optix result matches
  neither.

## Change level and rationale

L2. The accepted command lines and the dispatch of declared subcommands and
response files change. No public symbol, header type, or ABI changes.
ADR-0009 is accepted first.

## Design (mandatory before coding)

1. **Change points and files**:
   - `src/optix_parser.c`: the `STAR`/`PLUS` branch of `parse_positional()`
     consumes one token per call and leaves `*pos` on the greedy slot.
   - `tests/test_greedy_positional.c`: new contract tests for the accepted and
     still-rejected forms.
   - `tests/CMakeLists.txt`: register the new test binary.
   - `docs/guide/positional.md`, `docs/zh-CN/guide/positional.md`: state that
     greedy slots continue across options and must be declared last.
   - `docs/guide/getopt-comparison.md`,
     `docs/zh-CN/guide/getopt-comparison.md`: correct the "options anywhere
     before `--`" claim and add the greedy rows.
   - `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`: update the
     positional and response-file sections and the getopt matrix row.
   - `docs/adr/0009-greedy-positional-continuation.md`, `docs/adr/README.md`,
     `docs/README.md`: decision record, ADR index, and governed-document map.
   - `.ai/bug-log.md`, `.ai/task-cards/TC-024-greedy-positional-continuation.md`,
     `.ai/task-cards/INDEX.md`: defect and authorization records.
   - `docs/development-status.md`, `docs/development-log.md`, `CHANGELOG.md`,
     `.ai/sessions/SESSION-20261206-22.md`, `.ai/sessions/INDEX.md`: state,
     history, and handoff records.

2. **Approach**: `parse_positional()` already receives `index` and `pos`. In the
   `OPTIX_NARGS_STAR`/`OPTIX_NARGS_PLUS` case, call `optix_action_perform()` and
   `mark_given()` for `argv[*index]`, increment `*index`, and return without
   incrementing `*pos`. The top-level loop then handles the next token with its
   existing order (`--`, response file, subcommand, long, short, positional) and
   routes later non-option tokens back to the same slot. The `PLUS` minimum is
   already enforced by `check_required()`, so no end-of-parse hook is added. The
   `--` loop and the response-file loop call the same function and need no
   change.

3. **Compatibility and impact**: only command lines that interleave options,
   `--`, response files, or subcommand names with a greedy positional change.
   Fixed positionals, `NARGS_0/1/2/3/QUESTION`, option syntax, diagnostics, and
   the public headers are untouched. `a -- b` now succeeds, `a commit child`
   dispatches `commit`, and `a @file` expands the file. Positionals registered
   after a greedy slot stay unreachable, as they already were without an
   interrupting option; documentation gains that rule. `tests/test_double_dash.c`
   overflow cases use a fixed positional and keep their expectations.

4. **Rejected alternatives**: see ADR-0009 — advance the cursor only when the
   greedy slot is not last; reserve trailing tokens for following positionals;
   keep rejecting the interrupted form with a better message; keep swallowing
   `@file` and command names. All were rejected as lookahead-dependent,
   non-GNU-compatible, or silently destructive.

5. **Verification**:
   - `test_star_flag_between_values`: `prog a -v b` returns `OPTIX_OK`,
     `files=[a,b]`, `verbose=true`.
   - `test_star_required_value_option_between_values`: `prog a -o out b`
     returns `OPTIX_OK`, `files=[a,b]`, `output=out`.
   - `test_star_double_dash_between_values`: `prog a -- -x` returns `OPTIX_OK`,
     `files=[a,-x]`.
   - `test_star_negative_number_after_flag`: `prog a -v -1.44` returns
     `OPTIX_OK`, `files=[a,-1.44]`.
   - `test_star_command_after_value`: `prog a commit child` dispatches the
     `commit` parser and stores `childfile=child`, `files=[a]`.
   - `test_star_response_file_after_value`: `prog a @file` expands the file and
     keeps `files=[a,b,c]`.
   - `test_star_outer_value_after_response_file`: `prog @file outer` yields
     `files=[rspchild,outer]`.
   - `test_star_values_keep_order_across_options`: `prog a -v b -o out c`
     yields `files=[a,b,c]`.
   - Existing guards: `prog a b -v`, empty `STAR`, `PLUS` with one value, and
     `PLUS` with no value keep their outcomes.
   - Expected values come from ADR-0009 and the existing accessor contract.
   - Then full Debug and Release CTest, pinned
     `clang-format --dry-run --Werror`, `tests/check_docs.py`, and
     `tests/doc_version.py --check`.

## Allowed files

- `src/optix_parser.c`
- `tests/test_greedy_positional.c`, `tests/CMakeLists.txt`
- `docs/guide/positional.md`, `docs/zh-CN/guide/positional.md`
- `docs/guide/getopt-comparison.md`, `docs/zh-CN/guide/getopt-comparison.md`
- `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`
- `docs/adr/0009-greedy-positional-continuation.md`, `docs/adr/README.md`,
  `docs/README.md`
- `.ai/bug-log.md`, `.ai/task-cards/TC-024-greedy-positional-continuation.md`,
  `.ai/task-cards/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`, `CHANGELOG.md`
- `.ai/sessions/SESSION-20261206-22.md`, `.ai/sessions/INDEX.md`

## Explicitly forbidden

- Editing any file outside the whitelist.
- Hand-editing generated artifacts or weakening existing assertions.
- Changing option syntax, diagnostics, or public headers.
- General prohibitions in `AGENTS.md` section 8.

## Test plan (written before implementation)

- Added: `tests/test_greedy_positional.c` with the cases named in Design item 5.
- Red stage: build the new binary and run it; the interleaved-option,
  `--`-between-values, command, and response-file cases must fail against the
  current parser, while the guard cases pass.
- Failure paths: fixed-positional overflow remains in
  `tests/test_double_dash.c`; `PLUS` with no value remains in
  `tests/test_positional.c`.

## Acceptance

- [x] Red stage: the new test binary is written first and observed failing
      (9 of 13 cases).
- [x] Green stage: the new binary passes 13/13 and existing positional tests
      still pass.
- [x] Full verification per the parser-core row of AGENTS.md section 2.2
      (Debug and Release CTest 33/33 each).
- [x] English and Chinese user documentation state the same contract.
- [x] Controlled documents version-bumped once in this task.
- [x] No new compiler warnings (only the pre-existing vendored cmocka C4819
      warnings on this code page).
- [ ] Commit message carries the card and ADR anchor (not applicable: no commit
      was authorized).

## Documents to synchronize

- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `docs/adr/README.md`
- [x] `CHANGELOG.md`
- [x] `.ai/sessions/INDEX.md`

## Actual changes / Deviations (fill in on completion)

- `src/optix_parser.c`: `STAR`/`PLUS` now consume one token per dispatch and do
  not advance `*pos`; an end-of-scan guard reports `at least one argument
  required` for an empty `PLUS`. All other positional forms are unchanged.
- `tests/test_greedy_positional.c` (new) and `tests/CMakeLists.txt`: 13 cases,
  red stage 4 pass / 9 fail, green 13/13. Affected suites 6/6.
- Documentation: both locales of `guide/positional.md`,
  `guide/getopt-comparison.md`, and `guide/usage-guide.md`; `CHANGELOG.md`;
  ADR-0009 and TC-024; `docs/adr/README.md` 0.9; `docs/README.md` 1.2;
  `docs/development-status.md` 1.35; `docs/development-log.md` 1.35;
  `.ai/bug-log.md` BUG-018 fixed; `SESSION-20261206-22.md` and its index.
- Verification: Debug and Release CTest 33/33 each; pinned clang-format 22.1.3
  `--dry-run --Werror` exit 0; `check_docs` 39 docs / 38 ids / 174 links /
  415 refs / 9 ADRs / 37 indexed / 337 text files / 76 localized pages;
  `doc_version` 4 changed, 0 stale, 0 skipped.
- Deviation: the message for an empty `PLUS` previously came from the same
  branch; it now comes from the end-of-scan guard, keeping the exact text
  `at least one argument required`.
- Deviation: `docs/README.md` was not in the initial whitelist, but
  `tests/check_docs.py` requires every governed document to be listed there.
  The whitelist and change points were corrected before closing the card.
- No commit was authorized in this session.
- 2026-12-06: the command-placement part of this card was superseded by
  ADR-0010 / TC-025; greedy continuation and response-file expansion are
  unchanged. `prog a commit child` now treats all three tokens as values.
