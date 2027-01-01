---
card_id: TC-018
title: Exempt the frozen-parser tests from LeakSanitizer instead of changing the freeze contract
level: L1
status: Done
owner: maintainers
created: 2026-12-06
related_adr: []
related_task: [CI repair follow-up]
related_inv: [INV-01]
---

# TC-018 Exempt the frozen-parser tests from LeakSanitizer instead of changing the freeze contract

## Goal

After this task the `Linux Clang ASAN` job passes without any change to library behavior. `test_thread` reports `9,299 byte(s) leaked in 46 allocation(s)` because five of its cases freeze a parser and then call `optix_free()`, and the documented contract makes that call a no-op for a frozen parser. The narrowest repair is to disable leak detection for that one test binary, in both build systems, with the reason written where the exemption lives.

## Basis

- `AGENTS.md` §2.2 (build configuration must be verified on every available generator, no new warnings) and §2.6 (a defect is recorded before it is fixed); `docs/process/change-control.md` §1: a test-infrastructure repair with no contract change is L1, so a card suffices and no ADR is required.
- Evidence, 2026-12-06: run `47650763284` on `2a5acec` — 11 of 12 task groups green, `Linux Clang ASAN` red with `test_thread` exiting 8 and `SUMMARY: AddressSanitizer: 9299 byte(s) leaked in 46 allocation(s)`, every block labelled `Indirect leak`; the other 31 test binaries pass.
- Contract text: `docs/guide/usage-guide.md` states that `optix_free()` on a frozen parser is a no-op and repeats it under "Current limitations"; the guard is `src/optix_argument.c:43-45` (`if (!parser || parser->frozen) return;`).
- Affected cases in `tests/test_thread.c`: `test_freeze_unfreeze` (:13 freeze, :15 free), `test_threadsafe_parse` (:27, :36), `test_freeze_rejects_mutation` (:62, :89), `test_env_does_not_mutate_parser` (:100, :116), `test_threadsafe_no_args` (:126, :134).
- Leak composition, measured with a size probe built against the Debug static library (`build/sz.c`): `sizeof(struct optix)=216`, `sizeof(struct optix_option)=200`. Five parsers at 216 B give 1,080; five option arrays at 8 slots x 200 B (`ensure_capacity`, `src/optix_argument.c:119`) give 8,000; 36 strings totalling 219 B account for the rest — 9,299 B in 46 blocks, matching the report exactly.

## Change level and rationale

L1. Two test-build files change; no source file, header, exported symbol, error code, build option or document under the governed set changes. The exemption is a statement about the verification gate, not about the library, and the contract it defers to already ships.

## Design (mandatory before coding)

1. **Change points and files**: `tests/CMakeLists.txt` gains one `set_tests_properties(test_thread PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")` with a comment naming the five cases and the contract clause; `tests/meson.build` mirrors it with `test(name, exe, env: ['ASAN_OPTIONS=detect_leaks=0'])` for that one name.

2. **Approach**: scope the exemption to the single binary that contains the contract-permitted leak, and record why at the point of change. The property is set unconditionally rather than only under a sanitizer configuration, because neither build system has a sanitizer option — CI injects `-fsanitize=address` through `CMAKE_C_FLAGS` — and `ASAN_OPTIONS` is ignored by binaries that do not link the sanitizer runtime. Reading the property list is therefore enough to see the exemption; no hidden configuration branch decides it.

3. **Compatibility and impact**: no library change; a consumer cannot observe this. The other 31 test binaries keep leak detection, which is where a genuine leak would appear. `ctest --show-only=json-v1` proves the property reaches exactly one test in each of the Debug and Release trees.

4. **Rejected alternatives**:
   - Remove the `frozen` guard in `optix_free()` so a frozen parser can be destroyed: an API-visible behavior change that contradicts both usage guides, needs ADR-0007 and an L2 card, and redefines "frozen" as "immutable but collectable" — a design question, not a gate repair, and it would not make the current tests leak-free under the old reading.
   - Split the five freeze cases into their own binary and exempt only that: cleaner in principle, but it doubles a test process to isolate behavior that is already isolated by the file, and it changes the CTest count for a cosmetic gain.
   - Move the freeze cases onto an arena-backed allocator so nothing reaches `malloc`: hides the same allocations from LeakSanitizer everywhere and makes the allocator contract of the test less representative.
   - Leave the job red and only log BUG-013: accepts a permanently red pipeline for a path the documentation permits.

5. **Verification**: property visible on exactly one test in each tree (`ctest --show-only=json-v1` piped through a filter); Debug and Release CTest 32/32; `check_docs`, `doc_version --check`, context budget. The proof for the leak itself is the `Linux Clang ASAN` job on the pushed commit, because this machine has no LeakSanitizer.

## Allowed files

- `tests/CMakeLists.txt`
- `tests/meson.build`
- `.ai/bug-log.md`, `.ai/task-cards/TC-018-leaksanitizer-freeze-exemption.md`, `.ai/task-cards/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`
- `.ai/sessions/SESSION-20261206-14.md`, `.ai/sessions/INDEX.md`

## Acceptance

- [x] `ASAN_OPTIONS=detect_leaks=0` is attached to `test_thread` and to no other test, in both build systems.
- [x] Debug and Release CTest 32/32 after the change.
- [x] BUG-013 records symptom, root cause, measured composition, fix and lesson.
- [ ] The `Linux Clang ASAN` job passes on the pushed commit.
- [ ] Commit message carries the type prefix and the card anchor; push after authorization.

## Actual changes / Deviations (fill in on completion)

- Implemented as designed; no deviation. `tests/meson.build` receives the mirror even though Meson has no sanitizer configuration, so a reader of either build file finds the same statement.
