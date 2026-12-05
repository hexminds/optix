---
card_id: TC-007
title: Reduce heap allocations on the successful parse path
level: L1
status: Done
owner: maintainers
created: 2026-12-06
related_adr: []
related_task: [allocation review]
related_inv: [INV-01, INV-05]
---

# TC-007 Reduce heap allocations on the successful parse path

## Goal

A successful parse no longer allocates a long-option name that is only needed for diagnostics, and the result namespace reserves at most as many value slots as the parser can produce (capped at the current 16-slot maximum). No public API, diagnostic text or behavior changes.

## Basis

- Measured with a counting allocator against `build/debug/lib/optix-static.lib`: parsing three long options plus one positional allocates 11 times / 1,287 bytes, of which the fixed 16-slot `optix_value` array is 1,024 bytes (about 80%).
- `src/optix_namespace.c:20-22` always reserves 16 value slots.
- `src/optix_parser.c:213` calls `optix_strndup()` for every long option and frees it at lines 295/303 even on the exact-match success path.
- The user selected the two P0 optimizations on 2026-12-06 after the comparison review.

## Change level and rationale

L1: internal implementation detail with no contract change. The allocator count and reserved bytes change, but every public result, error code, diagnostic string and option value stays identical. No ADR is required.

## Design (mandatory before coding)

1. **Change points and files**: `src/optix_namespace.c` derives `value_capacity` from `parser->option_count + parser->positional_count`, saturating at 16 and clamping to at least 1. `src/optix_parser.c` replaces the duplicated `name` string with length-aware comparisons against `option_str`/`name_len`; diagnostic branches format the name with `%.*s`. `tests/test_memory.c` adds two red-first allocation regressions. Card, index, status, log and handoff record the change.
2. **Approach**: add a static length-aware matcher in `optix_parser.c` used by both exact and prefix checks. Keep a single `printed_name_len` clamped to `INT_MAX` for `printf` precision. In `optix_result_new`, compute capacity with saturating arithmetic (`remaining = 16 - min(option_count, 16)`) so no overflow is possible. All existing growth and error paths remain unchanged.
3. **Compatibility and impact**: no installed header, exported symbol, CLI text, error code or generated documentation changes. The 16-slot ceiling is retained, so parsers with more than 16 potential values follow the old doubling path. Existing tests that do not inspect allocation counts must pass unchanged.
4. **Rejected alternatives and why**: (a) make `value_capacity` exactly the option count — a parser with hundreds of rarely used options would allocate tens of KB on every parse; (b) borrow `argv` strings instead of copying them — changes result lifetime and would invalidate results after the caller frees `argv`; (c) add an optional `realloc` callback to `optix_allocator` — public ABI change requiring an ADR and out of scope for this local optimization.
5. **Verification**: red tests in `tests/test_memory.c` assert (i) a two-option parse allocates fewer than 512 bytes in total through the counting allocator, and (ii) a two-option parse with two long options performs at most six library allocations. Expected values come from the measured 16-slot array (1,024 bytes) and the count of necessary allocations (result, values array, key and value per option). Green: `test_memory` passes, then full Debug and Release CTest with `OPTIX_WERROR=ON`, plus the three governance gates and their self-tests.

## Allowed files (whitelist)

- `src/optix_namespace.c`
- `src/optix_parser.c`
- `tests/test_memory.c`
- `.ai/task-cards/TC-007-reduce-parse-allocations.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261205-02.md`
- `.ai/sessions/SESSION-20261206-01.md`
- `.ai/sessions/INDEX.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change any public header, diagnostic string, error code or option value.
- Do not change global allocator behavior or add a public API.
- Do not weaken existing assertions or skip any gate.
- Do not commit without explicit authorization.

## Test plan (written before implementation)

- Red: `ctest --test-dir build/debug -R '^test_memory$' --output-on-failure` fails the two new cases against the unmodified library.
- Green: the same command passes, followed by clean Debug and Release builds with `OPTIX_WERROR=ON` and full CTest in each.

## Acceptance

- [x] Red stage: `ctest --test-dir build/debug -R '^test_memory$' --output-on-failure` failed two cases (`alloc_bytes < 512 is not true`, `alloc_count <= 6 is not true`) with 8 passed / 2 failed.
- [x] Green stage: the same command passed all 10 `test_memory` cases.
- [x] Full Debug and Release CTest 26/26 with `OPTIX_WERROR=ON`.
- [x] Governance gates and their self-tests green (`check_docs`, `doc_version`, `check_context_budget` plus all three self-tests).
- [x] No public contract or diagnostic text changed; all abbreviation tests pass unchanged.
- [x] Commit message includes type prefix and anchor: `0a98d51` pushed to `origin/master`.

## Documents to synchronize

- [x] `.ai/task-cards/INDEX.md`
- [x] `.ai/sessions/SESSION-20261205-02.md`
- [x] `.ai/sessions/SESSION-20261206-01.md`
- [x] `.ai/sessions/INDEX.md`
- [x] `docs/development-status.md`
- [x] `docs/development-log.md`

## Actual changes / Deviations (fill in on completion)

- `src/optix_namespace.c`: `value_capacity` now derives from the parser's option and positional counts with a saturating sum, clamped to 16 and at least 1.
- `src/optix_parser.c`: a static length-aware matcher handles exact and prefix long-option matches; diagnostics use `%.*s`; the temporary name duplicate and both frees are gone.
- `tests/test_memory.c`: the counting allocator tracks bytes; two regressions cover right-sized values and the absence of a name copy on the successful path.
- Measured after the change: the three-long-option-plus-positional scenario went from 11 allocs / 1,287 bytes to 8 allocs / 764 bytes; a response-file parse went from 19 / 1,517 to 16 / 994. Parser construction is unchanged at 32 allocs / 3,472 bytes.
- Deviation: the new handoff exceeded the 8 KB cap, so the TC-007 closure was moved verbatim into `SESSION-20261206-01.md` and indexed; no text was deleted. The batch was committed as `0a98d51` and pushed after explicit authorization.
