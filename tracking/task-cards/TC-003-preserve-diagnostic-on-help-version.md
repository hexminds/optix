---
card_id: TC-003
title: Preserve parser diagnostics when help or version actions are parsed
level: L0
status: Done
owner: maintainers
created: 2026-12-05
related_adr: [ADR-0002]
related_task: [BUG-004]
related_inv: [INV-01, INV-06]
---

# TC-003 Preserve parser diagnostics when help or version actions are parsed

## Goal

After this task, `prog --nam foo --version` and `prog --nam foo --help` keep the abbreviation diagnostic and a non-`OPTIX_OK` result, so callers cannot execute on the parsed command.

## Basis

- Spec clause: `docs/adr/0002-abbreviation-warning-policy.md` Decision and Consequences; INV-01 and INV-06.
- Design section: `docs/guide/internals.md` → Error Handling; `src/optix_parser.c` → `optix_parse()`.
- ADR: ADR-0002 (Accepted); this card implements its existing "do not execute" consequence, not a new policy.
- Defect: `.ai/bug-log.md` BUG-004.

## Change level and rationale

L0: a bug fix matching an existing, accepted definition. The public contract is already fixed by ADR-0002; the implementation currently contradicts it. No public header, diagnostic string, option spelling, or CLI contract changes.

## Design (mandatory before coding)

1. **Change points and files**: `src/optix_action.c` removes the two assignments that reset `result->error_code` to `OPTIX_OK` in `action_help()` and `action_version()`. `tests/test_abbreviation.c` adds two regression cases and registers them in its `CMUnitTest` array. The governed records (`BUG-004`, status, log, handoff) and this card's index record the fix and verification.
2. **Approach**: keep the existing result object and first-diagnostic rule. `optix_action_perform()` remains the single dispatch point; help and version actions may print or signal an early-stop code but must not mutate the diagnostic state. `optix_parse()` continues to be the only place that finalises `OPTIX_OK` after the whole token stream and the post-parse checks. No allocator, ownership, or API change is needed.
3. **Compatibility and impact**: no public header, exported symbol, help text, diagnostic text, exit code, or generated documentation changes. Existing abbreviation, action, command and CTest cases must remain green. The fix restores the documented "check `optix_result_error_code()` and do not execute" behavior.
4. **Rejected alternatives and why**: (a) Make help/version stop parsing immediately — rejected because it changes the documented no-automatic-help contract and short-circuits ADR-0002's "continue parsing" requirement. (b) Reset the error only when it is already `OPTIX_OK` — rejected as redundant mutation that invites the same defect to return; the action layer should not own diagnostic state at all. (c) Record a new ADR — rejected because ADR-0002 already specifies the contract.
5. **Verification**: new cases `test_abbreviation_diagnostic_survives_version_action` and `test_abbreviation_diagnostic_survives_help_action` assert a non-`OPTIX_OK` result and that the original `--nam` diagnostic survives. Expected values come from ADR-0002 Decision, not from implementation output. Red stage runs `ctest -R '^test_abbreviation$'`; green stage runs the same case, then full Debug and Release CTest with `OPTIX_WERROR=ON`.

## Allowed files (whitelist)

- `src/optix_action.c`
- `tests/test_abbreviation.c`
- `.ai/task-cards/TC-003-preserve-diagnostic-on-help-version.md`
- `.ai/task-cards/INDEX.md`
- `.ai/bug-log.md`
- `.ai/sessions/SESSION-20261205-01.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change any file outside the whitelist.
- Do not edit generated artifacts, user guides, public headers, or the ADR.
- Do not weaken assertions, skip cases, or change expected values to obtain a green result.
- Do not commit without explicit authorization; follow `AGENTS.md` §8 and §9.

## Test plan (written before implementation)

- Added/modified tests: `tests/test_abbreviation.c` — `test_abbreviation_diagnostic_survives_version_action`, `test_abbreviation_diagnostic_survives_help_action`.
- Red-stage command and expected failure: configure/build the Debug tree with `OPTIX_WERROR=ON`, then `ctest --test-dir build/debug -R '^test_abbreviation$' --output-on-failure`; both new cases must fail because `optix_result_error_code()` returns `OPTIX_OK`.
- Failure paths: abbreviated long option followed by a version action; abbreviated long option followed by a help action; existing exact-name and ambiguous cases act as regression controls.

## Acceptance

- [x] Red stage: `ctest --test-dir build/debug -R '^test_abbreviation$' --output-on-failure` failed 2 of 8 cases with `10 != 0` for the two new cases.
- [x] Green stage: the same command passed 8/8 after the implementation.
- [x] Full verification per the corresponding row of AGENTS.md §2.2: Debug and Release clean builds with `OPTIX_WERROR=ON`, CTest 26/26 in each.
- [x] Generated artifacts regenerated and checked where applicable: none involved.
- [x] Controlled documents version-bumped once in this task: status 1.2 -> 1.3, log 0.7 -> 0.8.
- [x] Commit message includes type prefix and anchor: `f2eb6ef` `fix(parser): TC-003 preserve diagnostics through help/version actions`.
- [x] No new compiler warnings from the changed project sources; pre-existing vendored cmocka and D9025 warnings remain.

## Documents to synchronize

- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `.ai/bug-log.md` BUG-004 closure
- [x] `.ai/sessions/SESSION-20261205-02.md`
- [x] `.ai/task-cards/INDEX.md`

## Actual changes / Deviations (fill in on completion)

- `src/optix_action.c`: removed both `result->error_code = OPTIX_OK` assignments and added an ADR-0002 comment; no public API or diagnostic text changed.
- `tests/test_abbreviation.c`: added `test_abbreviation_diagnostic_survives_version_action` and `test_abbreviation_diagnostic_survives_help_action`; both assert the abbreviation code and original `--nam` diagnostic survive a later help/version action.
- Record tree: `.ai/bug-log.md` BUG-004 closed, `.ai/task-cards/INDEX.md` indexed TC-003, status and log version-bumped, session handoff appended.
- Red evidence: 2 of 8 `test_abbreviation` cases failed with `10 != 0` before the fix. Green evidence: 8/8 pass after the fix; full Debug and Release CTest 26/26 in each with `OPTIX_WERROR=ON`.
- Deviations: none. Committed as `f2eb6ef` after the user authorized the commit and public remote.
