---
card_id: TC-009
title: Add an opt-in arena allocator adapter
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0003]
related_task: [memory optimization]
related_inv: [INV-03, INV-04, INV-05, INV-07]
---

# TC-009 Add an opt-in arena allocator adapter

## Goal

Provide an opt-in, library-provided arena whose `optix_allocator` view can be supplied to parser creation, without changing the existing allocator ABI or the default allocation behavior.

## Basis

- ADR-0003 is `Accepted` and explicitly permits this additive public API. It rejects changing `optix_allocator` and making the arena the default.
- TC-007 measured parser construction at 32 allocations / 3,472 bytes; the remaining churn comes from repeated small allocations and allocate-copy-free growth.
- [`INV-05`](../../docs/development/scope.md) forbids a new runtime dependency; [`INV-03`](../../docs/development/scope.md) defines the API by installed headers; [`INV-07`](../../docs/development/scope.md) requires identical behavior across compilers and C/C++ consumption.

## Change level and rationale

L2: this adds exported symbols and an installed header. It does not change any existing signature, diagnostic, error code or default behavior, but the API docs, both locale mirrors, the C/C++ consumer checks and the mapping in `docs/development/traceability.md` must be synchronized.

## Design (mandatory before coding)

1. **Change points and files**: `include/optix/optix_arena.h` declares an opaque `optix_arena` with `create`, `destroy`, `reset`, `bytes_used` and an `optix_arena_allocator()` view. `include/optix/optix.h` includes the new header. `src/optix_arena.c` implements a bump allocator over `malloc`-backed blocks, registered in `src/CMakeLists.txt` and `meson.build`; xmake already globs `src/*.c` and Conan consumes CMake, so neither needs a source-list edit. `tests/test_arena.c` is registered in both test build files. `docs/api/memory.md`, `docs/zh-CN/api/memory.md`, both usage guides, the traceability matrix and `CHANGELOG.md` document the additive API and its lifetime rule.
2. **Approach**: use a monotonic block allocator with a caller-selectable block size and a documented default. Round requests up using a conservative C99-compatible alignment constant derived from `sizeof(void *)` and `sizeof(double)` rather than C11 `max_align_t`. The `free` callback is a no-op because individual allocations are not reclaimed; `reset` returns all blocks to the arena's free list without releasing the backing blocks, and `destroy` returns everything to the C runtime. The returned `optix_allocator` is a borrowed view stored inside the arena, so its address remains stable for the arena's lifetime. `bytes_used` exists so tests can verify reuse without inspecting internals. The arena is not thread-safe, matching the existing global allocator contract.
3. **Compatibility and impact**: the arena is opt-in; callers that never include or use it see byte-for-byte identical behavior. `optix_allocator` keeps its three fields, so no ABI change occurs. New exported symbols require the shared-library export list to remain consistent across CMake and Meson. Diagnostics and error codes are untouched. The arena must outlive every parser and result created from it; resetting it earlier invalidates them, and both user-guide locales must state this.
4. **Rejected alternatives and why**: (a) add an optional `realloc` callback to `optix_allocator` — rejected by ADR-0003 as a public ABI break; (b) make the arena the default allocator — rejected because resetting or destroying it would silently invalidate results; (c) allocate one arena per result — rejected as too invasive for this step and likely to duplicate backing blocks; (d) use a third-party allocator — rejected by INV-05.
5. **Verification**: red first, `tests/test_arena.c` must fail against the tree without `optix_arena.c`. Green tests cover allocator routing through a counting wrapper, reuse after `reset`, zero-allocation failure behavior, and lifetime documentation examples. The staged install must expose `optix_arena.h` and compile both a C99 and a C++20 consumer. Full Debug and Release CTest with `OPTIX_WERROR=ON`, Meson tests, `tests/check_docs.py`, `tests/doc_version.py --check`, `tools/check_context_budget.py`, a VitePress build and the staged-install consumer chain must all pass.

## Allowed files (whitelist)

- `include/optix/optix_arena.h`
- `include/optix/optix.h`
- `src/optix_arena.c`
- `src/CMakeLists.txt`
- `meson.build`
- `tests/test_arena.c`
- `tests/CMakeLists.txt`
- `tests/meson.build`
- `docs/api/memory.md`
- `docs/zh-CN/api/memory.md`
- `docs/guide/usage-guide.md`
- `docs/zh-CN/guide/usage-guide.md`
- `docs/development/traceability.md`
- `CHANGELOG.md`
- `.ai/task-cards/TC-009-arena-allocator.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261206-01.md`
- `.ai/sessions/SESSION-20261206-02.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change `optix_allocator` or any existing exported signature.
- Do not make the arena the default allocator or alter existing parse results.
- Do not call the C runtime allocator directly from library code outside `src/optix_arena.c` in this batch; helper cleanup belongs to a separate card.
- Do not weaken tests, skip gates or commit without explicit authorization.

## Test plan (written before implementation)

- Red: register `test_arena.c` and run `ctest --test-dir build/debug -R '^test_arena$' --output-on-failure`; the module must fail to link before the new source exists.
- Green: the same command passes, then full Debug and Release CTest, Meson tests, the staged-install C/C++ consumers and all governance gates.

## Acceptance

- [x] Red evidence: `cmake --build build/debug --target test_arena` failed with C2065 "`optix_arena`: undeclared identifier" and unresolved arena functions before the new source existed.
- [x] Green stage: `ctest --test-dir build/debug -R '^test_arena$' --output-on-failure` passed 4/4; all existing tests unchanged.
- [x] Full Debug and Release CTest 27/27 with `OPTIX_WERROR=ON`; Meson compile and test 27/27 under Clang/Ninja; staged-install C99 and C++20 consumers both compiled and ran (`arena=408 ok`, `arena=256 ok`).
- [x] Both API/usage locales, traceability FR-012 and `CHANGELOG.md` synchronized; VitePress build produced 151 pages with both memory pages returning HTTP 200.
- [x] No existing public contract or default behavior changed.
- [x] Commit message includes type prefix and anchor: `ff39174` pushed to `origin/master`.

## Documents to synchronize

- [x] `.ai/task-cards/INDEX.md`
- [x] `.ai/sessions/SESSION-20261206-01.md`
- [x] `.ai/sessions/SESSION-20261206-02.md`
- [x] `docs/development-status.md`
- [x] `docs/development-log.md`

## Actual changes / Deviations (fill in on completion)

- Added `include/optix/optix_arena.h`, `src/optix_arena.c` and the umbrella include. The arena is a lazily allocated bump allocator with a C99-compatible alignment constant, a no-op `free` callback, `reset` block reuse, `bytes_used` diagnostics, and a stable borrowed allocator view.
- Registered the new source and `tests/test_arena.c` in CMake and Meson; xmake globs sources and Conan consumes CMake, so neither needed a source-list edit.
- Synchronized both memory API pages, both usage-guide locales, traceability FR-012 and the changelog with the lifetime and thread-safety rules.
- The first VitePress command used the repository root and failed while parsing the excluded ADR template; re-running with `docs` as the explicit VitePress root succeeded. No source or configuration defect was found; the site serves at `/optix/` with 151 pages.
- The batch was committed as `ff39174` and pushed after explicit authorization; the card is `Done`. The post-commit handoff exceeded 8 KB, so the TC-009 sections were moved verbatim into `SESSION-20261206-02.md` and indexed; no text was deleted.
