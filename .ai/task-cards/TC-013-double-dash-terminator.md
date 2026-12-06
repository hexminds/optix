---
card_id: TC-013
title: Make `--` force every following token to positional parsing
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0004]
related_task: [precision and input contract]
related_inv: [INV-01, INV-04]
---

# TC-013 Make `--` force every following token to positional parsing

## Goal

After this task, every token after `--` is positional regardless of its spelling: `-- -t` stores `-t` in the next positional slot instead of failing with `unexpected positional argument`, `-- -5` stores `-5`, and a `--` inside a response file behaves the same way. The option-shape heuristic (`arg[0] == '-'`) stops applying once the terminator is seen. The heuristic for tokens that never followed `--` (Q-1, `basic -5`) is out of scope.

## Basis

- `docs/development/input-contract.md` §2 row 4 states that `--` forces positional parsing and records the measured `-- -t` failure as open question Q-2.
- `docs/guide/usage-guide.md` already tells users that "everything after `--` is positional"; the current code does not honour that sentence, so the user documentation and the implementation disagree (INV-01).
- `src/optix_parser.c:63-72` and the response-file branch at `:85-97` hand every remaining token to `parse_positional()`, which re-applies the heuristic in the `OPTIX_NARGS_STAR`/`PLUS` loop and the `OPTIX_NARGS_QUESTION` branch.
- Measured on 2026-12-06 with `arrays.exe`: `-- foo` works, `-- -t` fails with `unexpected positional argument`.

## Change level and rationale

L2: this changes a CLI-visible rule, is user-documented behavior, and touches parser core code. ADR-0004 rule 1 and rule 4 already decide that a token's reading must be fixed by an explicit separator, so no new ADR is needed; the card records the implementation. Verification needs failing tests first, full Debug and Release CTest, and a docs sync.

## Design (mandatory before coding)

1. **Change points and files**: `src/optix_parser.c` passes a `positional_only` flag from the two `--` branches into `parse_positional()` and uses it to skip the `-` tests; `tests/test_double_dash.c` is new; `tests/CMakeLists.txt` and `tests/meson.build` register it; `docs/development/input-contract.md` §2 row 4 and §5 Q-2 move to resolved; `docs/api/options.md` and both usage-guide editions gain the explicit rule; `docs/development/traceability.md` FR-003 cites the new test; `CHANGELOG.md`, `.ai/bug-log.md` (BUG-007), the snapshot, the chronicle and the handoff are synchronized.

2. **Approach**: add a `bool positional_only` parameter to `parse_positional()`. In the two `--` branches of `optix_parse()` pass `true`; every existing call site passes `false`. Inside `parse_positional()`, the `OPTIX_NARGS_STAR`/`PLUS` loop consumes tokens without the `a[0] == '-'` break when the flag is set, and the `OPTIX_NARGS_QUESTION` branch consumes the token instead of skipping it. No other rule changes: an empty slot still yields `OPTIX_ERROR_UNEXPECTED_ARGUMENT`, a `+` positional still requires at least one token, and `--` itself is never stored. Subcommand dispatch stays where it is, because both `--` branches bypass it and hand tokens straight to positional parsing.

3. **Compatibility and impact**: only tokens after `--` change meaning; `-- foo`, `--tag v` and every non-terminated command line keep their current results. The new flag is internal, so no header, symbol, error code, or JSON shape changes. Existing tests that use `--` must keep passing; `test_positional.c` and `test_optional_arg.c` are the regression anchors. Both usage-guide editions already promise the new behavior, so their bullet lists need wording, not reversal.

4. **Rejected alternatives and why**: (a) special-case only tokens that look like registered options — rejected because it keeps the reading dependent on the registry instead of on the explicit separator; (b) strip a leading `-` from post-terminator tokens — rejected because it silently changes the value; (c) make `--` a parser field instead of a parameter — rejected because the flag must not leak into a later parse call or a subcommand parser; (d) treat `--` as a positional value — rejected because the terminator is syntax, not data.

5. **Verification**: `tests/test_double_dash.c` cases — `-- -t` stores `-t`; `-- -5` stores `-5`; `-- --tag=x` stores the literal token; `--` followed by two tokens fills a `*` positional in order; `--` as the last token is a no-op; `--tag -- -x` leaves `tag` without a value and stores `-x`; a response file containing `--` and `-t` stores `-t`; `--` with no free slot still reports `OPTIX_ERROR_UNEXPECTED_ARGUMENT`. Expected values come from input-contract §2 row 4, the usage-guide sentence, and ADR-0004 rules 1 and 4. Full Debug and Release CTest, `check_docs`, `doc_version --check`, context budget, and the VitePress build follow.

## Allowed files (whitelist)

- `src/optix_parser.c`
- `tests/test_double_dash.c`
- `tests/CMakeLists.txt`
- `tests/meson.build`
- `docs/api/options.md`
- `docs/zh-CN/api/options.md`
- `docs/guide/usage-guide.md`
- `docs/zh-CN/guide/usage-guide.md`
- `docs/development/input-contract.md`
- `docs/development/traceability.md`
- `CHANGELOG.md`
- `.ai/bug-log.md`
- `.ai/task-cards/TC-013-double-dash-terminator.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261206-08.md`
- `.ai/sessions/INDEX.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change the heuristic for tokens that did not follow `--`; `basic -5` stays as it is (Q-1).
- Do not change the optional-argument rules delivered by TC-012, including word-first, `=` separation, or the no-next-token rule.
- Do not change required-argument consumption, defaults, environment or config precedence, or the subcommand ownership path.
- Do not edit generated site output by hand; regenerate it.
- Do not weaken existing tests; update one only when the contract says its expectation was wrong, and record it.
- Do not commit or push without explicit authorization.

## Test plan (written before implementation)

- Added tests: `tests/test_double_dash.c` with the eight cases listed in Design item 5.
- Red-stage command and expected failure: `ctest --test-dir build/cmake-modern-debug -R '^test_double_dash$' --output-on-failure`; the `-- -t` and `-- -5` cases must fail with `OPTIX_ERROR_UNEXPECTED_ARGUMENT` and the response-file case must lose the token, all against the current parser.
- Failure paths: no free positional slot, `--` as the last token, a `--` that follows an optional-argument option, and a response file whose `--` appears after other tokens.

## Acceptance

- [x] Red stage: `ctest -R '^test_double_dash$'` failed 6 of 9 cases against the old parser (`-- -t`, `-- -5`, `-- --tag=x`, ordered collection, `-t -- -x`, and the response-file case).
- [x] Green stage at 2026-12-06T19:15:52+08:00: `test_double_dash` passed 9/9; Debug CTest 30/30 and Release CTest 30/30.
- [x] CLI-visible row: `-- -t`, `-- -5`, `-- --tag=x` store the literal token, a response file behaves the same, and overflow still returns `OPTIX_ERROR_UNEXPECTED_ARGUMENT` (guard case).
- [x] Generated artifacts: VitePress rebuilt after the documentation change (`build complete in 38.70s`).
- [x] Documents synchronized: `input-contract.md` 0.2 to 0.3; both API pages and both guides updated (no version field); `traceability.md`, the snapshot and the chronicle were already bumped in this uncommitted batch and were not bumped twice.
- [x] BUG-007 recorded and closed with this card as evidence.
- [x] No new compiler warnings beyond the pre-existing vendored cmocka set.
- [x] Commit message includes type prefix and anchor; committed as `e3241c8` with the TC-010 to TC-013 batch and pushed to `origin/master`.

## Documents to synchronize

- [ ] `docs/api/options.md`, `docs/zh-CN/api/options.md`
- [ ] `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`
- [ ] `docs/development/input-contract.md`
- [ ] `docs/development/traceability.md`
- [ ] `CHANGELOG.md`
- [ ] `.ai/bug-log.md`
- [ ] `docs/development-status.md`, `docs/development-log.md`
- [ ] `.ai/task-cards/INDEX.md`, `.ai/sessions/`

## Actual changes / Deviations (fill in on completion)

- Implemented `positional_only` in `parse_positional()` with `true` from the two `--` branches and `false` from the ordinary loop and the non-terminated response-file branch; no other parsing rule changed.
- Added `tests/test_double_dash.c` with nine cases and registered it in CMake and Meson. The test failed 6 of 9 before the change and passes 9/9 after; Debug and Release CTest are 30/30 each.
- Documentation: input-contract row 4 and §6 now describe the terminator as resolved and Q-2 is removed from the open list; `docs/api/options.md` and its zh-CN mirror gained a terminator paragraph; both usage guides gained the explicit bullet; FR-003 cites the new test; `CHANGELOG.md` records the change and the fix.
- Deviation: none in behavior. The Meson registration is present but unexecuted because Meson is not installed in this session.
- Version note: `traceability.md` (0.6), `docs/README.md` (0.6), the snapshot (1.17) and the chronicle (1.12) keep their earlier batch versions to avoid a second bump before one commit; `input-contract.md` moved 0.2 to 0.3 once.
- Not resolved: `Q-1` (a bare `-5` without `--`) and `Q-3` (config versus lazy default) stay open for their own cards.
