---
card_id: TC-012
title: Implement the optional-argument contract for short and long options
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0004]
related_task: [precision and input contract]
related_inv: [INV-01, INV-03, INV-04, INV-06]
---

# TC-012 Implement the optional-argument contract for short and long options

## Goal

After this task, an option registered with `OPTIX_NARGS_QUESTION` behaves as the contract in [`docs/development/input-contract.md`](../../docs/development/input-contract.md) §2 requires: it takes its value from the same argv element, it never consumes the next element, it is rejected when another option letter precedes it in that element, one leading `=` is a separator for every short option, and `optix_was_given()` distinguishes "never supplied" from "supplied without a value". BUG-006 closes with this card.

## Basis

- ADR-0004 (Accepted) fixes the four rules; input-contract §2 row 1 and row 2 fix the per-source behavior, §6 lists what is currently wrong.
- BUG-006 records the measured gap and the command lines that produce it.
- Current code: `src/optix_parser.c:381` (long) and `:432` (short) test only `OPTIX_NARGS_0` and the value-less actions, so `QUESTION` falls through to the "consume" branch at `:393-403` and `:443-450`; the positional branch at `:511` already implements the skip-if-option rule.
- `src/optix_internal.h:88` defines `optix_value`, whose `is_set` is set by `action_store()` and again by `apply_defaults()` (`src/optix_parser.c:555`); `src/optix_config.c:39` stores environment values with `is_set` false. A `given` answer therefore needs its own field.
- `src/optix_error.c:3` maps codes to strings through `error_strings[]`, so a new code is a table entry plus an enum value.

## Change level and rationale

L2: this changes parser core code, a documented CLI contract, a diagnostic string, the public header surface (one new function), and the exported error-code enum. ADR-0004 already decides the principle, so this card records only the implementation. Verification therefore needs failing tests first, full Debug and Release CTest, C and C++ consumer compilation, and documentation sync.

## Design (mandatory before coding)

1. **Change points and files**: `include/optix/optix_types.h` appends `OPTIX_ERROR_OPTION_NOT_STANDALONE` after `OPTIX_ERROR_ABBREVIATED_OPTION`. `src/optix_error.c` appends its string to `error_strings[]`. `include/optix/optix_namespace.h` declares `bool optix_was_given(const struct optix_result *, const char *)` with a comment covering the three observable states and the callback-destination case. `src/optix_internal.h` adds `bool given;` to `optix_value`. `src/optix_namespace.c` implements the accessor and makes value creation zero the new field. `src/optix_parser.c` implements the short-option rule, the long-option rule, and marks `given` only on token-driven stores. `src/optix_format.c`, `src/optix_manpage.c`, and `src/optix_complete.c` are touched only if they render or cluster `?` options incorrectly; each change must be named in the deviation section. `tests/test_optional_arg.c` is new and registered in `tests/CMakeLists.txt` and `tests/meson.build`. `docs/api/options.md`, `docs/zh-CN/api/options.md`, `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`, `docs/development/input-contract.md` §6, `docs/development/traceability.md`, and `CHANGELOG.md` are synchronized.

2. **Approach**: in `parse_short_option()`, for `nargs == OPTIX_NARGS_QUESTION` evaluate three cases in order — `ptr != arg + 1` returns `OPTIX_ERROR_OPTION_NOT_STANDALONE` with the message `optional-argument option '-t' must be the first option letter of its word`; `*(ptr + 1) == '\0'` performs the action with `NULL`; otherwise the remainder is the value after removing at most one leading `=`. The word is then finished: never look at `argv[optind + 1]`. For every other short option keep the current value sources, but strip at most one leading `=` from a value that comes from the same element, never from a separate element. In `parse_long_option()`, `?` without `=` performs with `NULL` and does not consume the next element; with `=` the text after the first `=` is the value, including the empty string. Marking: after a successful store driven by a token (short, long, or positional), resolve the destination value and set `given = true`; `apply_defaults()`, `optix_load_env()`, and `optix_load_config()` never set it. `optix_was_given()` returns `val && val->given`, and returns false for options with a callback destination because they produce no value. Error precedence: `NOT_STANDALONE` is raised during token scanning, before any conversion or validation of that token.

3. **Compatibility and impact**: five visible behavior changes, all required by the contract — `-t` and `--tag` become valid and yield `no value`; `-t v` and `--tag v` stop consuming `v`, which becomes a positional; `-vta` and `-vt` are rejected; `-t=` yields `""`; `-I=foo` yields `"foo"`. `option requires an argument` no longer appears for `?` options; it remains for `OPTIX_NARGS_1`. New exported symbol and enum value: header-versus-implementation consistency test, API docs sync, and C99 plus C++20 consumer compilation are mandatory. The enum addition is append-only, so existing numeric values do not move. `examples/arrays.c` needs no source change, but its documented sample output changes and the usage-guide snippets that show `-t file` must be rewritten. Any existing test that relies on `?` consuming the next element must be updated with the contract as its source of truth; the deviation section must name it.

4. **Rejected alternatives and why**: (a) the two-branch rule that keeps `-vt` legal — rejected by the maintainer: an optional-argument option must not share its word with another option at all; (b) stripping `=` only for `?` options — rejected because `-t=x` and `-I=x` would then disagree in the same syntactic position; (c) keeping `-t=` as the literal `"="` — rejected because `--tag=` already means empty and the two forms would disagree; (d) a tri-state enum or an out-parameter getter instead of `optix_was_given()` — rejected as a larger public surface with no reduction in call count; (e) reusing `OPTIX_ERROR_INVALID_ARGUMENT` — rejected because it makes this diagnostic indistinguishable from a type failure; (f) deriving "given" from `is_set` — rejected because environment and default paths also set it; (g) an `argparse`-style lookahead that treats any non-option token as the value — rejected by ADR-0004 rule 4.

5. **Verification**: `tests/test_optional_arg.c` must contain at least these cases with expected values taken from input-contract §2 and ADR-0004: `-t` → given, `NULL`; `-ta` → `"a"`; `-tI` → `"I"` with `-I` not parsed; `-t=a` → `"a"`; `-t=` → `""`; `-t==` → `"="`; `-vt` → `NOT_STANDALONE`; `-vta` → `NOT_STANDALONE`; `--tag` → given, `NULL`; `--tag=` → `""`; `--tag v` → `NULL` plus positional `v`; `-I=foo` → `"foo"`; `-I -foo` → `"-foo"` (a separate element is never stripped); and `was_given` across absent-with-default, environment, and config-file cases. A callback-destination case asserts `optix_was_given()` is false. Red stage: run the new test before the parser change and record the failing count. Green stage: the same test plus full Debug and Release CTest, staged-install C/C++ consumers, `check_docs`, `doc_version --check`, `context-budget`, the VitePress build, and the manpage and completion tests.

## Allowed files (whitelist)

- `include/optix/optix_types.h`
- `include/optix/optix_namespace.h`
- `src/optix_internal.h`
- `src/optix_error.c`
- `src/optix_namespace.c`
- `src/optix_parser.c`
- `src/optix_format.c`
- `src/optix_manpage.c`
- `src/optix_complete.c`
- `tests/test_optional_arg.c`
- `tests/CMakeLists.txt`
- `tests/meson.build`
- `docs/api/options.md`
- `docs/zh-CN/api/options.md`
- `docs/guide/usage-guide.md`
- `docs/zh-CN/guide/usage-guide.md`
- `docs/development/input-contract.md`
- `docs/development/traceability.md`
- `CHANGELOG.md`
- `.ai/task-cards/TC-012-optional-argument-rules.md`
- `.ai/task-cards/INDEX.md`
- `.ai/bug-log.md`
- `.ai/sessions/SESSION-20261206-07.md`
- `.ai/sessions/INDEX.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change the positional `-` heuristic (`-5`) or the `--` treatment; they are Q-1 and Q-2 and belong to other cards.
- Do not change required-argument consumption, default application order, environment or config precedence, or lazy-default ranking (Q-3).
- Do not add abbreviation support, prefix matching, or any shape-based lookahead.
- Do not alter the JSON export shape, the arena or allocator code, or the subcommand ownership path.
- Do not hand-edit `docs/.vitepress/dist` or any generated artifact; regenerate it.
- Do not weaken or delete existing tests to make the build green; update a test only when the contract says its old expectation was wrong, and record it.
- Do not commit or push without explicit authorization.

## Test plan (written before implementation)

- Added tests: `tests/test_optional_arg.c` with one case per line of the matrix above, plus the callback-destination and given-flag cases.
- Red-stage command and expected failure: `ctest --test-dir build/debug -R '^test_optional_arg$' --output-on-failure`; every `?` case must fail against the current parser — `-t` returns `OPTIX_ERROR_MISSING_ARGUMENT`, `-t v` takes the positional, `-vta` is accepted, `-t=` yields `"="`, `-I=foo` yields `"=foo"`, and `optix_was_given()` does not exist yet, so the test file must fail to link before the header change.
- Failure paths: mixing `?` after a no-argument option, mixing after another `?` option (`-qp`), `--tag` followed by an option-looking token, empty value versus no value, a callback destination, and a default plus an absent option.
- Existing tests reviewed for the old behavior: any case that asserted `?` consumption must be rewritten, and the card records which file changed and why.

## Acceptance

- [ ] Red stage: not captured before implementation. The first build attempt never reached compilation because CMake regeneration started a sandbox-blacklisted `reg.exe`; the test was therefore compiled after the code change. Recorded as a TDD evidence gap, not a pass.
- [x] Green stage at 2026-12-06T19:12:12+08:00: after a CMake regeneration and full rebuild, `ctest -R test_optional_arg` passed 1/1 and Debug CTest passed 29/29; Release CTest also passed 29/29.
- [x] Public header changes: `optix_was_given()` is declared in `optix_namespace.h` and implemented in `optix_namespace.c`; `OPTIX_ERROR_OPTION_NOT_STANDALONE` is appended to the enum and mapped in `error_strings[]`; API docs updated in both locales. Staged install at `build/stage-tc012` produced C99 and C++20 consumers, each linked against both the shared and static library, and all four printed `was_given ok`.
- [x] CLI-visible row: the new test asserts `OPTIX_ERROR_OPTION_NOT_STANDALONE` plus the message text for `-vt` and `-vta`, and asserts `OPTIX_OK` for `-t` and `--tag`, so `option requires an argument` no longer fires for `?`.
- [x] Generated artifacts: VitePress rebuilt successfully at 2026-12-06T19:12:12+08:00 ("build complete in 39.51s").
- [x] Controlled documents: `docs/development/input-contract.md` 0.1 to 0.2; `docs/api/options.md` and both usage-guide editions carry no version field, so nothing to bump; `traceability.md`, `docs/README.md`, the snapshot and the chronicle were bumped earlier in the uncommitted batch and were not bumped twice.
- [x] BUG-006 closed in `.ai/bug-log.md` with this card as the fix evidence.
- [x] No new compiler warnings from the changed sources; the only warnings are the pre-existing vendored cmocka C4819/C4267/C4996 set.
- [x] Commit message includes type prefix and anchor; committed as `e3241c8` with the TC-010 to TC-013 batch and pushed to `origin/master`.

## Documents to synchronize

- [x] `docs/api/options.md`, `docs/zh-CN/api/options.md`
- [x] `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`
- [x] `docs/development/input-contract.md` §6
- [x] `docs/development/traceability.md`
- [x] `CHANGELOG.md`
- [x] `.ai/bug-log.md`
- [x] `docs/development-status.md`, `docs/development-log.md`
- [x] `.ai/task-cards/INDEX.md`, `.ai/sessions/`

## Actual changes / Deviations (fill in on completion)

- Implemented the short-option rule in `parse_short_option()`: `nargs == OPTIX_NARGS_QUESTION` is checked before the value-required branch, `p - 1 != arg + 1` returns `OPTIX_ERROR_OPTION_NOT_STANDALONE`, an empty remainder performs with `NULL`, and otherwise one leading `=` is stripped. Other short options keep their old value sources but now strip one leading `=` from a same-element value only.
- Implemented the long-option rule: `--tag` performs with `NULL` and does not consume the next element; `--tag=` supplies the empty string.
- Added `given` to `optix_value` (`src/optix_internal.h`), set it through `mark_given()` only on token-driven stores in the parser, and copied it in `optix_value_copy()` so deep-copied subcommand values keep the flag. `optix_was_given()` reads it and returns false for a NULL name or a callback destination.
- Added `OPTIX_ERROR_OPTION_NOT_STANDALONE` at the end of `optix_error_code` and the matching `error_strings[]` entry, so existing numeric values are unchanged.
- Added `tests/test_optional_arg.c` with 18 cases and registered it in `tests/CMakeLists.txt` and `tests/meson.build`.
- Deviation (resolved): the sandbox blocked the `reg.exe` that CMake regeneration starts, so the first green run used a hand-linked binary. The gap was closed at 2026-12-06T19:12:12+08:00 by re-running the configure step with the sandbox disabled for that command: Debug and Release each rebuilt and passed CTest 29/29, so the CMake registration is now exercised; the Meson registration remains unexecuted because Meson is not installed.
- Deviation (TDD evidence): the red stage was not observed. The same sandbox block stopped the first build before compilation, and after it was worked around the parser change had already been written; the 18 assertions therefore have no pre-fix failing run. This is recorded as a gap rather than backfilled with a synthetic failure.
- Deviation (resolved): the staged-install consumers and the VitePress build were re-run after the sandboxed block was cleared: four consumers (C99 and C++20, shared and static) printed `was_given ok`, and the site build completed in 39.51s.
- Version note: `docs/README.md` (0.6), `docs/development/traceability.md` (0.6), `docs/development-status.md` (1.17) and `docs/development-log.md` (1.12) were already bumped in the uncommitted TC-010 batch, so this card appended without a second bump. `docs/development/input-contract.md` was bumped once, 0.1 to 0.2.
- Not resolved: `Q-1` (`-5`), `Q-2` (`-- -t`) and `Q-3` (config versus lazy default) stay open for their own cards.
