---
title: Development Status
doc_id: STATUS
version: 1.15
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# Development Status

> **Snapshot date: 2026-12-06.** This is the current-state snapshot; it is rewritten as a whole after each batch. The full history is in [`development-log.md`](development-log.md) (append-only, **do not read whole**; use `grep -n '^## '`). The document map is [`README.md`](README.md).
>
> **Session startup (P0)**: run `python tools/check_context_budget.py --boot` first (exit code 1 above 20,000 tokens; report the number to the user before continuing) -> this file in full -> newest handoff in `.ai/sessions/` -> locate relevant sections via `README.md` and read only 1–3 segments. Never read `development-log.md` whole.

## Current stage: published on master, allocation baseline reduced

- **Completed**: the AI collaboration model was introduced on 2026-12-04 — `AGENTS.md`, ten process documents, `.ai/` records, three local gates, and this snapshot. The project was then renamed to optix and the engineering baseline in `docs/development/` was written with real project facts. The library, its CTest suite, the VitePress site, the staged-install consumer chain and the complete bilingual usage guide have all been executed and verified. On 2026-12-05 the local AI memory was promoted into the governed record tree and a git repository was initialized on `master`.
- **Completed**: TC-002 / ADR-0002 was committed as `40fc07e` after the baseline `452963f`. Every abbreviated long spelling warns, lists candidates, continues parsing and blocks execution; shell completion offers full names only. On 2026-12-05 the two allocator-snapshot tests were restored to their original tag-allocator semantics and BUG-002 was closed as not reproducible against the current tree.
- **Completed**: TC-003 and TC-004 were committed as `f2eb6ef` and `cfa7f9a` after the user authorized a commit and a public remote. `https://github.com/hexminds/optix` was created and `master` pushed. The first commit attempt was rejected by the pre-commit hook; the size gate was repaired instead of bypassed and the oversized handoff was split without deleting text.
- **Repository state**: `master` tracks `origin/master` at `https://github.com/hexminds/optix`; every local commit is pushed. The working tree holds the uncommitted TC-009 implementation batch and a pre-existing deletion of `.github/FUNDING.yml` that was not part of TC-007 or TC-008. The commit list is authoritative in `git log`; this snapshot deliberately does not freeze a count that the next documentation commit would invalidate.
- **Library baseline**: CMake + CTest; Debug and Release configurations are the supported verification paths; C99+ and C++20 consumers must compile.

| Date | Card | Content |
| --- | --- | --- |
| 2026-12-04 | TC-001 / ADR-0001 | Adopt the governance skeleton: contract, process docs, runtime records, gates, status/log. Gates: 20 docs / 19 ids / 86 links / 34 refs / 1 ADR checked; 10 injected error classes detected; all three self-tests green; pre-commit hook 7/7; startup ~4,864 / 20,000 tokens; reference-project term scan clean. Details in `.ai/sessions/SESSION-20261204-01.md`. |
| 2026-12-04 | G2 (baseline) | Project renamed to optix; index renamed to `docs/README.md`; eight engineering baseline pages plus `CHANGELOG.md` added. Gates: 29 docs / 28 ids / 139 links / 55 refs / 1 ADR checked, 27 indexed; all self-tests green; startup ~5,716 / 20,000 tokens. Full detail in `development-log.md`. |
| 2026-12-04 | Language policy | English-only rule documented in `CONTRIBUTING.md` → "Language" and `AGENTS.md` §2.4, enforced by a repository-wide CJK scan (check 7 of `check_docs.py`, 248 text files, allowlist for two Unicode examples). Gates: 29 docs / 143 links / 55 refs, 11 injected error classes, startup ~6,163 / 20,000 tokens. |
| 2026-12-04 | Site theme | Palette applied in `.vitepress/theme/custom.css` with light and dark `--vp-c-*` mappings and two `theme-color` tags in `config.ts`; VitePress build and browser checks pass. Source: [`development/site-theme.md`](development/site-theme.md). |
| 2026-12-04 | Build baseline | First full build: CMake 4.3.1 + Ninja + MSVC 14.52 Release, 26 sources, `/W4` zero warnings and `OPTIX_WERROR=ON` clean; CTest 22/22 pass; staged `cmake --install` plus a downstream `find_package(optix)` consumer linking both `optix::optix` and `optix::static`. Seven build defects fixed (archive-name collision, missing `EXPORT_NAME static`, unused googletest fetch, missing `ARCHIVE_OUTPUT_DIRECTORY`, hardcoded pkg-config prefix, duplicated `/W3`, `node_modules` walked by the locale gate). |
| 2026-12-04 | Site layout | Full-width custom VitePress theme added (`theme/index.ts`, `theme/custom.css`); 149 HTML pages, sitemap, zero dead links; `hreflang` and `<html lang>` verified in both locales; layout measured at 2560 / 1280 / 900 CSS px. |
| 2026-12-04 | Repair pass | CI and docs workflows retargeted from `main` to the required initial branch `master`, with all repository references synchronized; a Chinese comment in `.clang-format` that turned the gate red was removed; probe artefacts deleted and ignore rules extended. |
| 2026-12-04 | Coverage gaps closed | Added `tests/test_complete.c`, `tests/test_unicode.c`, and `tests/test_cpp.cpp` for FR-023/024/025; CTest 25/25 pass. The C++ target needed an explicit `cxx_std_20`; `optix_unicode.h` comments were corrected to describe codepoint counting rather than display width. |
| 2026-12-05 | cmocka test framework | Replaced the home-grown `test_framework.h` with vendored cmocka 2.0.2 (Apache-2.0) under `tests/vendor/cmocka/`; all 25 default tests migrated to `assert_*`, `cmocka_unit_test`, and `cmocka_run_group_tests`, so assertion failures now yield a real non-zero exit instead of the old framework's false `[PASS]`. Two allocator-snapshot tests were narrowed after cmocka exposed a latent crash when the process-global default allocator is changed around `optix_register_type` / `optix_i18n_set`. CTest 25/25 pass in Release and `OPTIX_WERROR=ON` is clean. |
| 2026-12-05 | Complete usage guide | Added `docs/guide/usage-guide.md` and its zh-CN mirror: 30 sections, 28 complete snippets compiled and run with MSVC, both locales linked from navigation and README. Gates and the 151-page VitePress build are green. Documented drift is recorded as "Current limitations", not silently repeated. |
| 2026-12-05 | TC-002 / ADR-0002 | Implemented the correctness-first abbreviation policy: every non-exact prefix warns, lists candidates, is never applied, and blocks execution while parsing continues. Added `optix_complete_matches()`, the `completion` demo and six dedicated tests. Debug and Release CTest 26/26; BUG-003 closed; committed as `40fc07e`. |
| 2026-12-05 | BUG-002 closure | Reproduced the historical allocator-snapshot scenario three ways against the current tree (pure C with a valid allocator, pure C with the original tag allocator, and the original tests under cmocka); none crashed. Restored the two tests to their original allocator-ownership assertions and closed BUG-002 as not reproducible. Debug and Release CTest 26/26 with `OPTIX_WERROR=ON`; committed as `cc382eb`. |
| 2026-12-05 | TC-003 / BUG-004 | Help and version actions no longer clear an earlier parser diagnostic. Two red tests first failed with `10 != 0`; both pass after the fix, with full Debug and Release CTest 26/26 in each and `OPTIX_WERROR=ON`. Committed as `f2eb6ef`. |
| 2026-12-05 | TC-004 / pre-commit | Context-size gate now skips dependency and generated trees; a red-first selftest covers it. The oversized `SESSION-20261205-01.md` was split into `SESSION-20261205-02.md` with all text preserved. Committed as `cfa7f9a`. |
| 2026-12-05 | Remote publication | Created the public `hexminds/optix` repository after an explicit option-card choice, added `origin`, and pushed the six existing `master` commits. |
| 2026-12-05 | TC-005 / Meson mirror | Measured and repaired Meson metadata: valid compiler language IDs, `cmake` format for the vendored config, `werror` scoped to the library only, and missing `tests/`, `examples/`, `benchmarks/` build files. Default and optional configurations succeed; staged install verified; three test sources still fail under Clang and are recorded as BUG-005. Committed as `0681ad8`. |
| 2026-12-05 | README copyright | Root `README.md` license line now matches `LICENSE`: `Copyright (c) 2026 HexMinds`. |
| 2026-12-05 | TC-006 / BUG-005 | Added the missing standard headers and corrected two cmocka callback signatures; Meson test 26/26 under Clang with MSVC headers and CMake CTest 26/26 in Debug and Release. |
| 2026-12-06 | TC-007 | Right-sized the result namespace and removed the long-option name copy on the success path. The measured parse scenario dropped from 11 allocations / 1,287 bytes to 8 / 764 bytes; response-file parsing from 19 / 1,517 to 16 / 994. Full Debug and Release CTest 26/26; committed as `0a98d51` and pushed. |
| 2026-12-06 | TC-008 / ADR-0003 | Drafted the remaining memory strategy as an ADR: opt-in arena adapter, unchanged `optix_allocator` ABI, subcommand value transfer on matching allocators, and internal helpers routed through the resolved allocator. The user accepted it explicitly at 2026-12-06T01:47:38+08:00; no code changed; committed as `673a400` and pushed. |
| 2026-12-06 | TC-009 | Added the opt-in arena adapter and its allocator view without changing `optix_allocator`. Red test failed with unresolved arena symbols, then passed 4/4; Debug and Release CTest 27/27, Meson test 27/27, staged-install C/C++ consumers and the 151-page VitePress build all pass. |
| 2026-12-05 | Stage handoff | Marked the session complete, closed all three bug-ledger entries, corrected stale statements in the handoff and status snapshot, and queued mirror build verification as the next agent's first action. |
| 2026-12-05 | Cross-agent records | Promoted `.workbuddy/memory/` conclusions into `.ai/sessions/SESSION-20261205-01.md`, `.ai/bug-log.md` and both engineering snapshots; rewrote pointers; deleted duplicated local logs. Initialized git on `master` with no commit. |

## Key facts (basis for planning)

- **Sources**: `src/*.c`, `include/optix/*.h`, `src/optix_cpp.cpp`. Public API is defined by installed headers under `include/optix/`.
- **Tests**: `tests/*.c`, registered through `tests/CMakeLists.txt`; `ctest --test-dir build --output-on-failure` runs them. The 26 default tests use vendored cmocka 2.0.2 (`tests/vendor/cmocka/`); `test_quick.c` stays standalone.
- **User docs**: VitePress under `docs/` (`index.md`, `guide/`, `api/`, `examples/`), excluded from the governed document set and from gate checks. `docs/development/` is governed and excluded from publication via `srcExclude`.
- **Builds**: CMake primary (`CMakeLists.txt`), with Meson, xmake, and Conan metadata also present. CI matrix covers Linux GCC/Clang (with ASan/UBSan), macOS Clang, and Windows MSVC.
- **Dependencies**: C standard library only; helper scripts use the Python 3 standard library only (INV-05).
- **AI collaboration records**: `AGENTS.md` is the single entry point; `.ai/` holds handoffs, cards and the bug ledger; `docs/development-status.md` and `docs/development-log.md` hold state and history. `.workbuddy/` is a tool-local runtime with no project state, and `.local/environment.md` holds per-machine toolchain facts only.

## Next steps (suggested order)

1. Commit TC-009 after explicit authorization; then open the subcommand ownership card derived from ADR-0003.
2. Execute xmake and Conan with their real toolchains; vcpkg and `conanfile.py` currently have only static validation. Do not change their metadata without a reproducible failure.
3. Decide the prose-width cap (`--optix-content-max` in `theme/custom.css`) if the current fluid column is too wide on large displays; rebuild and verify both locales.
4. Continue the comparison-driven backlog: subcommand callbacks on failed subparses, response-file diagnostics, configurable option ordering, and built-in help/version semantics. Each needs a design decision before code.
5. Decide the fate of the pre-existing `.github/FUNDING.yml` deletion before any unrelated commit.
6. For any product change, start with `AGENTS.md` §2, the context matrix in `process/ai-workflow.md` §3, and the engineering baseline in `development/README.md`.

## Open items

| Item | Current state | Destination |
| --- | --- | --- |
| Baseline docs | Completed on 2026-12-04 as `docs/development/` semantic pages; no numeric prefixes remain outside ADRs | `docs/README.md` §1 |
| CTest baseline | Completed 2026-12-05: 26/26 pass in Debug and Release with MSVC 14.52, `OPTIX_WERROR=ON` clean | `development-log.md` |
| VitePress build | Completed 2026-12-05: 151 pages, sitemap, zero dead links; both locales checked in built output | `development-log.md` |
| Mirror build systems | Meson default and optional targets configure and compile with Clang/Ninja; staged install contains headers and `optix.pc`; Meson test 26/26 after TC-006. `OPTIX_BUILD_BENCHMARKS=ON` built and ran with CMake/MSVC. `vcpkg.json` is valid JSON and `conanfile.py` parses, but neither tool nor xmake was available, so those three remain statically checked only. | Execute xmake/Conan where available |
| Prose width | Fully fluid; at 2560 CSS px the reading column is ~1874px. `--optix-content-max` in `theme/custom.css` can cap it without affecting the rest of the full-width layout. | Decision needed from the user |
| Abbreviation contract | Completed 2026-12-05 under TC-002 / ADR-0002 and TC-003; BUG-003 and BUG-004 closed, verified in both builds and committed as `40fc07e` and `f2eb6ef`. | `.ai/task-cards/TC-002-abbreviation-warning.md`, `.ai/task-cards/TC-003-preserve-diagnostic-on-help-version.md`, `.ai/bug-log.md` |
| AI memory promotion | Completed 2026-12-05: durable conclusions are in `.ai/` and `docs/`; the oversized handoff was split into `SESSION-20261205-02.md` with all text preserved | `.ai/sessions/INDEX.md` |
| Allocator snapshots | BUG-002 closed on 2026-12-05 as not reproducible; both snapshot tests restored and passing in Debug and Release | `.ai/bug-log.md` |
| Allocation footprint | TC-007 right-sized the value array and removed the successful long-option name copy; measured parse scenario 11 allocs / 1,287 bytes -> 8 / 764 bytes, response-file parse 19 / 1,517 -> 16 / 994. Committed as `0a98d51`. The remaining strategy is ADR-0003 (`Proposed`) | `.ai/task-cards/TC-007-reduce-parse-allocations.md`, `docs/adr/0003-memory-ownership-strategy.md` |
| Memory design | ADR-0003 is `Accepted`; TC-009 implemented the opt-in arena adapter and is verified but uncommitted. Subcommand ownership transfer and helper cleanup still need cards | `.ai/task-cards/TC-009-arena-allocator.md`, `docs/adr/0003-memory-ownership-strategy.md` |
| Commit authorization | All local commits are pushed to `https://github.com/hexminds/optix` on `master`; the TC-009 implementation batch and the pre-existing `.github/FUNDING.yml` deletion are uncommitted | `.ai/sessions/SESSION-20261206-01.md` |
| Bug ledger | BUG-001 through BUG-005 closed; no open entry remains | `.ai/bug-log.md` |
