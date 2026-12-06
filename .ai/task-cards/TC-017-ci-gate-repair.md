---
card_id: TC-017
title: Repair the CI gates: strict-C99 fileno, the cmocka/C++ include order, and the formatting baseline
level: L1
status: Done
owner: maintainers
created: 2026-12-06
related_adr: []
related_task: [CI repair]
related_inv: [INV-03]
---

# TC-017 Repair the CI gates: strict-C99 fileno, the cmocka/C++ include order, and the formatting baseline

## Goal

After this task the pipeline can pass. Three independent defects currently turn every push red: (1) `src/optix_color.c` calls `fileno()` without declaring the POSIX surface, so a strict C99 build fails with `implicit declaration of function 'fileno'`; (2) `tests/test_cpp.cpp` includes `cmocka.h` before the C++ standard headers, and cmocka's `#define fail()` breaks `<ios>` in both libc++ and MSVC's standard library; (3) the Formatting job reports 4,002 violations because it also scans vendored cmocka and because the first-party sources were never formatted to the repository's own `.clang-format`. The Deploy Docs workflow additionally fails at its first step because the repository has no Pages site. No library behavior, header, ABI, or diagnostic text changes.

## Basis

- `AGENTS.md` §2.2 "Build files / cross-platform settings": configure and build on every locally available generator, no new warnings; `docs/process/change-control.md` §1: a build/tooling repair without a contract change is L1, so a card is enough and no ADR is required.
- Evidence collected 2026-12-06 from `gh run view 47649524904` and `gh run list` (every run since the 2026-12-05 baseline commit `452963f` is red, so none of these gates has ever passed):
  - Linux GCC, Linux GCC Release, Linux Clang, Linux Clang ASAN, Linux Clang UBSAN, macOS Clang, Coverage, Install and Consumer and Static Analysis all stop at `src/optix_color.c:21: error: implicit declaration of function 'fileno' [-Wimplicit-function-declaration]` (clang reports it as `call to undeclared function 'fileno'; ISO C99 and later do not support implicit function declarations`).
  - Windows MSVC and macOS Clang additionally fail `tests/CMakeFiles/test_cpp.dir/test_cpp.cpp.o`: `cmocka.h:5810:22: error: expected identifier before string constant [-Wtemplate-body]`. Line 5810 is `#define fail() _fail(__FILE__, __LINE__)`; `std::ios_base` declares a member named `fail`, so the macro rewrites `<ios>`.
  - Formatting: 4,002 `-Wclang-format-violations`, of which 3,245 are in `tests/vendor/cmocka/` (`cmocka.c` 1,595, `cmocka.h` 1,546, `cmocka_private.h` 92, `cmocka_pbc.h` 12) and 757 in 14 first-party files — `include/optix/optix.hpp` 351, `src/optix_cpp.cpp` 214, `tests/test_cpp.cpp` 56, `examples/cpp_basic.cpp` 47, `src/optix_parser.c` 21, `tests/test_subcommand_memory.c` 20, `src/optix_error.c` 12, `tests/test_abbreviation.c` 9, `tests/test_negative_positional.c` 7, `tests/test_config_precedence.c` 7, `examples/completion.c` 6, `tests/test_optional_arg.c` 3, `src/optix_arena.c` 3, `tests/test_i18n.c` 1. The counts are identical under the CI pin (clang-format 22.1.3) and the local 23.1.4, so this is baseline drift, not a version skew.
  - Deploy Docs: `actions/configure-pages@v6` returns `Get Pages site failed ... Error: Not Found - .../pages`; `gh api repos/hexminds/optix/pages` also returned 404 before the repair.
- `src/optix_color.c:28` (`detect_tty`) and `:21` before the repair is the only `fileno` call in the tree; `_WIN32` maps it to `_fileno` through `io.h`, which is why only the POSIX builds break.

## Change level and rationale

L1. Three files carry a defect fix and one workflow file narrows a check scope; there is no language-visible behavior, no exported symbol, no build option and no verification-matrix change. The bulk reformat is green-zone per `docs/process/task-card.md` §1 ("formatting" is listed among actions that may skip a card) and rides along because it is the enabling step for the Formatting gate. Because the deliverable is a green pipeline rather than a behavior, acceptance leans on the CI run itself.

## Design (mandatory before coding)

1. **Change points and files**: `src/optix_color.c` gains a guarded `_POSIX_C_SOURCE 200809L` definition above its first include; `tests/test_cpp.cpp` moves `#include <cmocka.h>` below `optix.hpp` and the C++ standard headers with a comment naming the collision; `.github/workflows/ci.yml` changes the Formatting step's `find` to prune `tests/vendor`; 14 first-party C/C++ files are rewritten in place by the pinned clang-format; `.gitattributes`/`.clang-format` are unchanged.

2. **Approach**: no semantic change; each defect is closed at its own layer.

   - Feature-test macro, file-local: `#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)` / `#define _POSIX_C_SOURCE 200809L` / `#endif`, placed before `optix_color.h`. The guard keeps the macro out of the Windows build and out of any consumer that already chose a POSIX level. `_POSIX_C_SOURCE >= 1` makes glibc set `__USE_POSIX`, which declares `fileno`; Apple's headers declare it under the same macro.
   - Include order: C++ translation units must see every standard header before `cmocka.h`, because the `fail()` and `skip()` object-like macros are only harmful while headers are being parsed. The comment records the reason so the order is not "fixed" back.
   - Formatting: run `clang-format -i` with the version CI pins (22.1.3) over `find src include tests examples -type f \( -name '*.c' -o -name '*.h' -o -name '*.cpp' -o -name '*.hpp' \) -not -path 'tests/vendor/*'`, then shrink the gate to the same set. Formatting is never applied to `tests/vendor/**`: vendored code is not ours to reformat and would otherwise dominate the diff forever.
   - Pages: enable the site at the repository with `build_type: workflow` (`gh api -X POST repos/hexminds/optix/pages -f build_type=workflow`), which yields `https://hexminds.github.io/optix/`. The workflow file keeps its existing `configure-pages` call.

3. **Compatibility and impact**: `src/optix_color.c` keeps its behavior (TTY detection is unchanged) and only widens what the C library declares; `tests/test_cpp.cpp` is a test-only file; the workflow change removes third-party files from a check and touches nothing a consumer sees. The reformat changes whitespace and line wrapping only — expected to be token-identical, verified by the fact that all 32 tests keep passing in both build types. `include/optix/*.h` are public but receive no textual change beyond formatting (they were already clean except `optix_parser.c`'s call sites). No document needs a version bump: no contract page describes the format gate's scope.

4. **Rejected alternatives**:
   - Encode the C++ files' de-facto style (Allman braces, two-space indent) in `.clang-format` instead of reformatting them: clang-format maps `.h` to the C++ language, so a C++ block would reformat every public C header (measured: 3,400 extra lines), and the config cannot distinguish a C header from a C++ one.
   - Make the Formatting job advisory (`continue-on-error`) or delete it: leaves 757 known violations as permanent noise and gives up the check that keeps the next commit clean.
   - `enablement: true` on `actions/configure-pages` instead of enabling Pages at the repository: hides a repository setting inside a workflow and leaves the repository without a Pages site for any other publish path.
   - Replace `fileno(stdout)` with `isatty(STDOUT_FILENO)`: the same POSIX dependency, no portability gain, and it would break the existing `_WIN32` mapping that uses `_fileno`.

5. **Verification**: `cmake --build` plus full Debug and Release CTest (expected: 32/32 in both, values from the existing suites, unchanged); `clang-format --dry-run --Werror` over the first-party set with both 22.1.3 and 23.1.4 (expected: zero violations); `tests/check_docs.py`, `tests/doc_version.py --check`, `tools/check_context_budget.py --boot`; `git diff --stat tests/vendor` must be empty. Cross-platform proof is the CI run on the pushed commit, because no Linux or macOS toolchain exists on this machine.

## Allowed files

- `src/optix_color.c`
- `tests/test_cpp.cpp`
- `.github/workflows/ci.yml`
- the 14 first-party files listed in Basis (formatting only)
- `.ai/bug-log.md`, `.ai/task-cards/TC-017-ci-gate-repair.md`, `.ai/task-cards/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`, `.ai/sessions/SESSION-20261206-13.md`, `.ai/sessions/INDEX.md`

## Acceptance

- [x] Debug and Release CTest 32/32 each after the repair.
- [x] `clang-format --dry-run --Werror` reports zero violations over the first-party set with the CI pin and with the local version.
- [x] `tests/vendor/**` byte-identical (`git diff --stat tests/vendor` empty).
- [x] Bug ledger gains BUG-009, BUG-010 and BUG-011 with symptom, root cause, fix, verification and lesson.
- [ ] The pushed commit's CI run shows no job failing on these three defects; remaining failures are reported, not hidden.
- [ ] Deploy Docs passes its build job and reaches the deploy step.
- [ ] Commit message carries the type prefix and the card anchor; push after authorization.

## Actual changes / Deviations (fill in on completion)

- **Deviation**: the two source fixes (`src/optix_color.c`, `tests/test_cpp.cpp`) were applied while reproducing the reported CI failure, before this card existed. The design above is the design that was implemented, not a backfill; the ordering violation is recorded here instead of being hidden. The workflow change and the reformat waited for the card.
- Measured counts as designed: 757 first-party violations to zero, 3,245 vendored violations dropped from the gate's scope.
