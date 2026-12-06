---
card_id: TC-010
title: Transfer subcommand result values when allocators match
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0003]
related_task: [memory optimization]
related_inv: [INV-03, INV-04, INV-05, INV-07]
---

# TC-010 Transfer subcommand result values when allocators match

## Goal

After this task, parsing a subcommand transfers value ownership from the child result into the parent result when both results use the same allocator, while mixed-allocator parses keep the existing deep-copy path and all values, diagnostics, and error codes remain unchanged.

## Basis

- ADR-0003 is `Accepted` and decides that subcommand result values are transferred by pointer ownership when the child and parent results use the same allocator; mixed-allocator cases keep the current deep-copy path.
- `src/optix_parser.c` currently copies every child key and value with `optix_result_get_or_create()` and `optix_value_copy()`, then calls `optix_free_result(sub)`, so the copied buffers are immediately redundant.
- `src/optix_result_new()` and `optix_new_with_allocator()` each store their own copy of the allocator, so allocator identity must be compared by function pointers and `user_data`, not by struct address.
- [`INV-04`](../../docs/development/scope.md) makes diagnostics and error codes a public contract; [`INV-03`](../../docs/development/scope.md) makes installed headers the API boundary; [`INV-05`](../../docs/development/scope.md) forbids new runtime dependencies; [`INV-07`](../../docs/development/scope.md) requires identical C/C++ behavior across platforms.

## Change level and rationale

L2: this changes parser core code and is explicitly decided by an accepted ADR. No public symbol, header, CLI contract, diagnostic string, or error code changes, so this is an internal ownership implementation rather than an API addition. Because it touches parser core code, the verification matrix requires a red-first test plus full Debug and Release CTest.

## Design (mandatory before coding)

1. **Change points and files**: `src/optix_internal.h` declares the allocator-equality and result-reserve helpers. `src/optix_memory.c` implements allocator equality by resolving NULL through `optix_resolve_allocator()` and comparing `alloc`, `free`, and `user_data`. `src/optix_namespace.c` adds a reserve helper that grows `result->values` with `optix_realloc()` and zeroes the new tail. `src/optix_parser.c` replaces the unconditional subcommand copy loop with a same-allocator transfer branch and keeps the mixed-allocator deep-copy branch unchanged. `tests/test_subcommand_memory.c` adds the three red/green cases. `tests/CMakeLists.txt` and `tests/meson.build` register the new test. `docs/api/memory.md`, `docs/zh-CN/api/memory.md` and `docs/development/traceability.md` record the ownership rule, and `CHANGELOG.md` records the allocation reduction.

2. **Approach**: add `bool optix_allocators_equal(const optix_allocator *, const optix_allocator *)` as an internal helper. Add `int optix_result_reserve(struct optix_result *, size_t extra)` that grows the value array only when needed, copies the old prefix with the existing `optix_realloc()`, zeroes the new slots, and updates `value_capacity`. In the subcommand branch of `optix_parse()`, compare `result->allocator` and `sub->allocator` with the new helper. For a match, walk the child values: if the key already exists in the parent, release the parent-owned `key`, `string_value`, and `array_values` with the parent allocator, then move the whole `optix_value` struct from the child into that parent slot; otherwise reserve a slot and move the struct. Zero each moved child slot and leave `sub->value_count` unchanged so the later `optix_free_result(sub)` sees only inert slots. Transfer `error_message` the same way by freeing the parent buffer and taking the child pointer, then setting the child pointer to NULL. Do not change which diagnostic wins, when the callback runs, or when parsing returns. For a mismatch, execute the current deep-copy loop verbatim. On reserve failure, set `OPTIX_ERROR_OUT_OF_MEMORY` with the existing message path, free the child result, and return the parent; any values already moved are owned by the parent and are safe to free there.

3. **Compatibility and impact**: no installed header, exported symbol, CLI output, diagnostic string, error code, or default allocator changes. Results still outlive their parser because transferred buffers were allocated by the same allocator that owns the parent result; the arena lifetime rule documented in TC-009 remains unchanged. Mixed-allocator parses still own independent copies, so their behavior is byte-for-byte identical. Existing `test_commands`, `test_memory`, and `test_arena` cases must remain green. The new test file is the only CTest registration change. The memory API pages and their zh-CN mirrors gain a short note about same-allocator subcommand transfer; code blocks and identifiers stay byte-identical across locales.

4. **Rejected alternatives and why**: (a) compare allocator struct addresses — rejected because parser and result objects each hold a private copy, so equal allocators have different addresses; (b) always deep-copy — rejected by ADR-0003 as avoidable duplication; (c) borrow child pointers without zeroing child slots — rejected because `optix_free_result(sub)` would double-free them; (d) add an `identity` or `realloc` field to `optix_allocator` — rejected by ADR-0003 as an ABI break; (e) expose a public allocator setter for child parsers — rejected as a contract change outside this card and unnecessary for the internal path.

5. **Verification**: add `test_subcommand_matching_allocator_transfers_values`, `test_subcommand_mixed_allocators_keep_deep_copy`, and `test_subcommand_transfer_preserves_diagnostic` in `tests/test_subcommand_memory.c`. Expected values come from ADR-0003 (transfer on matching allocators, deep copy otherwise), the existing result-lifetime test `test_result_outlives_parser`, and ADR-0002 / `tests/test_abbreviation.c` for diagnostic continuity. The matching case uses a counting allocator and asserts that the total allocation count for the parse is strictly lower than the same parse with a distinct child allocator, with at least two fewer allocations overall; the matching case sums both trackers because the equal allocator routes parent and child allocations to the same tracker. The mixed case uses two instrumented allocators and asserts that value strings returned by the parent are in the parent allocator's live-pointer set and not in the child allocator's live-pointer set. The diagnostic case uses a duplicate destination plus an abbreviated child option and asserts the final value is the child value and the error code remains `OPTIX_ERROR_ABBREVIATED_OPTION`. Full Debug and Release CTest with `OPTIX_WERROR=ON`, Meson tests, the staged-install C/C++ consumers, `tests/check_docs.py`, `tests/doc_version.py --check`, `tools/check_context_budget.py`, and a VitePress build must all pass.

## Allowed files (whitelist)

- `src/optix_internal.h`
- `src/optix_memory.c`
- `src/optix_namespace.c`
- `src/optix_parser.c`
- `tests/test_subcommand_memory.c`
- `tests/CMakeLists.txt`
- `tests/meson.build`
- `docs/api/memory.md`
- `docs/zh-CN/api/memory.md`
- `docs/development/traceability.md`
- `CHANGELOG.md`
- `.ai/task-cards/TC-010-subcommand-result-ownership.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261206-03.md`
- `.ai/sessions/SESSION-20261206-04.md`
- `.ai/sessions/INDEX.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change `optix_allocator`, any installed header, any exported symbol, or any CLI contract.
- Do not change diagnostic text, error codes, which diagnostic wins, callback timing, or result lifetime rules.
- Do not hand-edit generated artifacts, weaken tests, skip gates, or commit without explicit authorization.
- Do not touch the pre-existing `.github/FUNDING.yml` deletion.
- Do not fold the internal-helper cleanup (raw `malloc` in Levenshtein, fixed 1 KB usage buffer) into this card.

## Test plan (written before implementation)

- Added tests: `tests/test_subcommand_memory.c` with `test_subcommand_matching_allocator_transfers_values`, `test_subcommand_mixed_allocators_keep_deep_copy`, and `test_subcommand_transfer_preserves_diagnostic`.
- Red-stage command and expected failure: build and run `ctest --test-dir build/debug -R '^test_subcommand_memory$' --output-on-failure`; the matching-allocator allocation assertion must fail because both paths still deep-copy. The other two cases are guard tests expected to pass before and after.
- Failure paths: duplicate destination keys, child diagnostic transfer, reserve/growth failure through the existing OOM path, and mixed allocators with distinct `user_data`.
- Mixed-allocator setup is test-only: include `../src/optix_internal.h`, build the child parser with a second allocator before attaching it, and use live-pointer tracking in the allocator `user_data`; no public API is added for this.

## Acceptance

- [x] Red stage at 2026-12-06T16:54:28+08:00: `ctest --test-dir build/debug -R '^test_subcommand_memory$' --output-on-failure` failed 1 of 3 cases (`baseline_allocs >= matching_allocs + 2 is not true` at `tests/test_subcommand_memory.c:154`); the two guard cases passed.
- [x] Green stage at 2026-12-06T17:02:51+08:00: `ctest --test-dir build/debug -R '^test_subcommand_memory$' --output-on-failure` passed 3/3; temporary counting output measured 11 total allocations for the matching-allocator parse versus 17 for the mixed-allocator baseline.
- [x] Full CMake verification: Debug and Release builds with `OPTIX_WERROR=ON` each passed CTest 28/28. Staged install produced C99 consumers (`optix 0.1.0` from both shared and static) and C++20 consumers (`cpp consumer: alice` from both shared and static).
- [ ] Meson verification could not be executed: no `meson` executable is available in this session, and the existing Meson directories contain only configure metadata. The `tests/meson.build` registration was added but remains unexecuted; this is recorded as an open verification gap rather than a pass.
- [x] Generated artifacts: VitePress rebuilt 151 HTML pages plus sitemap and llms output after the bilingual memory-page edits.
- [x] Controlled documents: `docs/development/traceability.md` bumped 0.5 to 0.6; status and log remain at 1.17 / 1.12 from the uncommitted card-opening batch, so no document was bumped twice before commit.
- [x] Commit message includes type prefix and anchor; committed as `e3241c8` with the TC-010 to TC-013 batch and pushed to `origin/master`.
- [x] No new compiler warnings from changed sources. Pre-existing vendored-cmocka C4819 code-page warnings and CMake `/W3`→`/W4` override notices remain unchanged.
- [x] `.github/FUNDING.yml` remains untouched.

## Documents to synchronize

- [x] `docs/api/memory.md`
- [x] `docs/zh-CN/api/memory.md`
- [x] `docs/development/traceability.md`
- [x] `CHANGELOG.md`
- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `.ai/task-cards/INDEX.md`
- [x] `.ai/sessions/SESSION-20261206-03.md`
- [x] `.ai/sessions/SESSION-20261206-04.md`
- [x] `.ai/sessions/INDEX.md`

## Actual changes / Deviations (fill in on completion)

- Implemented `optix_allocators_equal()` in `src/optix_memory.c` and `optix_result_reserve()` in `src/optix_namespace.c`; both are internal and declared in `src/optix_internal.h`. `optix_result_get_or_create()` now reuses the reserve helper.
- `src/optix_parser.c` transfers whole `optix_value` structs and the error-message buffer when parent and child allocators compare equal by fields; duplicate parent keys release their old owned fields first. Mixed allocators keep the original deep-copy path.
- Added `tests/test_subcommand_memory.c` with three cases and registered it in CMake and Meson. The red stage failed 1/3 as designed; green passed 3/3.
- Deviation: the card originally described a parent-side allocation comparison. During the red stage this was corrected to a total-allocation comparison because an equal allocator routes parent and child allocations to the same tracker. The design section was amended before the green implementation, not backfilled after it.
- Deviation: the staged C++20 consumer first linked a Debug translation unit against the Release static library and hit `_ITERATOR_DEBUG_LEVEL`/`RuntimeLibrary` mismatch; reconfiguring the consumer with `CMAKE_BUILD_TYPE=Release` produced the required shared and static passes. The library itself needed no change.
- Open verification gap: Meson is not installed or discoverable in this session, so `tests/meson.build` registration is present but unexecuted. All other required checks passed.
