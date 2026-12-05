---
card_id: TC-002
title: Reject abbreviated long options with a non-blocking warning and complete with full names
level: L2
status: Confirmed
owner: maintainers
created: 2026-12-05
related_adr: [ADR-0002]
related_task: [—]
related_inv: [INV-01, INV-04, INV-06]
---

# TC-002 Reject abbreviated long options with a non-blocking warning and complete with full names

## Goal

After this task, `prog --nam foo` prints `warning: option '--nam' is abbreviated; use '--name'` and returns a non-`OPTIX_OK` result without resolving the value; `prog --ver` lists all full candidates; `prog --name foo` is unchanged; and shell completion offers only full names.

## Basis

- User request of 2026-12-05: add an ambiguity warning that only informs and does not execute, warn even for a single match, keep parsing, enhance tab completion with a demo, and record the design in an ADR plus both guide locales.
- [`ADR-0002`](../../docs/adr/0002-abbreviation-warning-policy.md) — Accepted.
- `AGENTS.md` §2.1 (design before code), §2.2 (verification matrix), §3 INV-01/04/06.

## Change level and rationale

L2: the change alters a public CLI contract (which option spellings are accepted), adds one diagnostic enum value and one exported completion helper, and changes diagnostic text and exit-result semantics. An Accepted ADR is attached.

## Design (mandatory before coding)

1. **Change points and files**:
   - `include/optix/optix_types.h`: append `OPTIX_ERROR_ABBREVIATED_OPTION` after the current last enumerator; no existing value changes.
   - `src/optix_error.c`: append the matching diagnostic string in the same order.
   - `src/optix_parser.c`: rewrite `parse_long_option()` to collect prefix matches first, accept only an exact name, and on abbreviation print a stable warning, set the result error, and advance the index without applying an action; in `optix_parse()` stop post-parse validation once a diagnostic is set so it is not overwritten.
   - `include/optix/optix_complete.h`, `src/optix_complete.c`: add `optix_complete_matches()` returning up to `capacity` full candidate names that begin with a prefix; a helper used by the demo.
   - `examples/completion.c`, `examples/CMakeLists.txt`: add a runnable demo combining warning and full-name completion.
   - `tests/test_abbreviation.c`, `tests/CMakeLists.txt`: add dedicated coverage.
   - `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`: document the contract, warning format, error codes, and demo.
   - `docs/development-status.md`, `docs/development/traceability.md`, `.ai/bug-log.md`, `.ai/sessions/`, `docs/development-log.md`: record state, coverage, the confirmed defect, and the handoff.

2. **Approach**: Match collection is local to `parse_long_option()`; it uses a fixed `matches[64]` array on the C stack with a separate `match_count` so excess candidates are counted but not named. Exact match wins immediately and follows the original action path. For a proper prefix, build a diagnostic message: with one candidate `warning: option '--X' is abbreviated; use '--full'`, with several `warning: option '--X' is ambiguous; possibilities: '--a', '--b'`. Print to stderr with the parser program name, set `OPTIX_ERROR_ABBREVIATED_OPTION` or `OPTIX_ERROR_AMBIGUOUS_OPTION` via `optix_set_error()` (which copies the message using the result allocator), advance `*index` by one (and by one more when the matched option takes a value and no `=` was attached, so the orphan token is not parsed as a positional), and return 0 so the loop continues. No allocator choice changes. `optix_parse()` adds a guard after the main loop: if `result->error_code != OPTIX_OK`, return the result before `apply_defaults()` / `check_required()` / `check_mutex_conflicts()` so the first diagnostic survives. `optix_complete_matches()` copies only complete `--long_name` strings into a caller buffer, never prefixes or short forms, and returns the number written; it allocates nothing.

3. **Compatibility and impact**: Public headers change (new error code and new exported function), CLI-visible diagnostic text and accepted spellings change, and both guide locales plus API docs must be updated. Existing `test_suggestions.c` and `test_complete.c` must still pass; `test_abbreviation.c` is new. ABI: the enum append and a new function are additive; no existing enum value or signature changes. The docs gate and version gate must be re-run.

4. **Rejected alternatives and why**: silently resolve a unique prefix (rejected — the user required a warning for a single match); stop at the first bad token (rejected — the user chose to continue parsing); warn but return `OPTIX_OK` (rejected — would let the caller execute); reuse `OPTIX_ERROR_AMBIGUOUS_OPTION` for both categories (rejected — INV-06 wants a stable code per category).

5. **Verification**: Red stage runs `ctest -R 'test_abbreviation|test_complete'` before implementation and records failing assertions. Green stage runs the same after implementation. Full matrix: CMake Debug and Release builds with `OPTIX_WERROR=ON`, full CTest, C and C++ consumer compile via the example, `tests/check_docs.py`, `tests/doc_version.py --check`, and `npx vitepress build`. Expected values come from the user's chosen contract and `AGENTS.md` §3, not from implementation output.

## Allowed files (whitelist)

- `include/optix/optix_types.h`, `include/optix/optix_complete.h`
- `src/optix_error.c`, `src/optix_parser.c`, `src/optix_complete.c`
- `examples/completion.c`, `examples/CMakeLists.txt`
- `tests/test_abbreviation.c`, `tests/CMakeLists.txt`
- `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`
- `docs/adr/0002-abbreviation-warning-policy.md`, `docs/adr/README.md`
- `docs/development-status.md`, `docs/development/traceability.md`, `docs/development-log.md`
- `.ai/task-cards/TC-002-abbreviation-warning.md`, `.ai/task-cards/INDEX.md`, `.ai/bug-log.md`, `.ai/sessions/`

## Explicitly forbidden

- No edits outside the whitelist; no hand-editing of VitePress `dist/` output.
- No new runtime dependency (INV-05); no lowering of warnings; no weakening of existing assertions.
- No commit: the repository was initialized on `master` on 2026-12-05, but the user has not authorized a commit.

## Test plan (written before implementation)

- Added tests: `tests/test_abbreviation.c` with `test_unique_abbreviation_warns_and_blocks`, `test_ambiguous_abbreviation_lists_candidates`, `test_exact_name_is_unaffected`, `test_parsing_continues_after_abbreviation`, `test_no_value_applied_for_abbreviation`; extend `tests/test_complete.c` with `test_completion_matches_full_names_only`.
- Red-stage command: `ctest --test-dir build/ninja -R 'test_abbreviation|test_complete' --output-on-failure`; expected failure is a compile/link error for the new symbols or failing assertions on error code and message.
- Failure paths: unique prefix, multiple prefixes, exact name, later valid option after a bad token, and prefix with `=` attached.

## Acceptance

- [x] Red stage: `cmake --build build/ninja --target test_abbreviation` failed on missing public symbols; the first runnable build showed 2/6 failures.
- [x] Green stage: `test_abbreviation.exe` 6/6 pass after implementation.
- [x] Full verification per AGENTS.md §2.2: clean Debug and Release builds, `OPTIX_WERROR=ON`, CTest 26/26 in both, C and C++ consumers built via examples, docs gates all green.
- [x] Generated artifacts regenerated: VitePress rebuilt with the new guide subsection.
- [x] Controlled documents version-bumped: status 0.9, log 0.4, traceability 0.4.
- [x] No new compiler warnings from optix sources; the only warning is the pre-existing vendored cmocka `strerror` deprecation.
- [x] Both guide locales updated with byte-identical code blocks.

## Documents to synchronize

- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `docs/development/traceability.md`, `docs/adr/README.md`, `.ai/bug-log.md`
- [x] `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`

## Actual changes / Deviations

- Implemented the design as amended below; added `examples/completion.c` and registered it in `examples/CMakeLists.txt`.
- **Deviation (design amended before green implementation)**: version 1 of the design said to advance `*index` by one and leave the following token alone. The red-stage run showed that for `--nam foo`, the orphan `foo` was parsed as a positional argument and overwrote the abbreviation diagnostic with `OPTIX_ERROR_UNEXPECTED_ARGUMENT`, and `--port 8080` was never reached. The Design section above now requires consuming the value token that the full option would have consumed; no action is applied to it. This was recorded in the design before the green run, not backfilled after the fact.
