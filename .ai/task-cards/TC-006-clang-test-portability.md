---
card_id: TC-006
title: Make the affected tests compile under Clang with MSVC headers
level: L0
status: Done
owner: maintainers
created: 2026-12-05
related_adr: []
related_task: [mirror builds]
related_inv: [INV-07]
---

# TC-006 Make the affected tests compile under Clang with MSVC headers

## Goal

After this task, `meson compile -C build/meson-options5` builds all 26 C tests and `test_cpp` under Clang 23.1.4 with MSVC/Windows SDK headers, and `meson test` plus the full CMake CTest set pass.

## Basis

- Defect: `.ai/bug-log.md` BUG-005, reproduced by `meson compile` after TC-005. Exact failures: `getenv` undeclared in `tests/test_lazy.c:13`; `_putenv_s` undeclared in `tests/test_thread.c:40,48`; two `void(void)` callbacks at `tests/test_basic.c:113,115` registered as cmocka's `void(void **)`.
- Spec clause: INV-07 (identical behavior across compilers) and `docs/process/tdd-policy.md` (a bug fix needs a reproducing case).
- Design section: `tests/test_lazy.c`, `tests/test_thread.c`, `tests/test_basic.c` and `tests/meson.build`.

## Change level and rationale

L0: bug fix matching an existing contract. No library source, public header, diagnostic, test expectation or build option changes; only missing declarations and two callback signatures are corrected.

## Design (mandatory before coding)

1. **Change points and files**: `tests/test_lazy.c` and `tests/test_thread.c` include `<stdlib.h>` for the C runtime functions they call. `tests/test_basic.c` changes `test_parse_free_null()` and `test_free_null()` to cmocka's `void (**state)` signature and marks the unused parameter. Card, bug ledger, status, log and handoff record the verification.
2. **Approach**: keep every assertion and test name unchanged. On non-Windows platforms `setenv`/`unsetenv` also come from `<stdlib.h>`, so one include covers both branches. The two callbacks already ignore their arguments; only the signature changes.
3. **Compatibility and impact**: CMake/MSVC compiles the same sources with `/W4`; these declarations are valid there too. No generated artifact, user documentation or Meson definition changes. All 26 CTest names and their expected results stay identical.
4. **Rejected alternatives and why**: (a) add `-Wno-implicit-function-declaration` or cast the callbacks in Meson — masks real type errors in every test; (b) replace `_putenv_s` with `setenv` on Windows — changes runtime behavior and is not portable to the MSVC CRT; (c) drop the three targets from the Meson option — hides the defect instead of fixing it.
5. **Verification**: red evidence is the measured compile failure in BUG-005. Green: incremental `meson compile -C build/meson-options5` reaches zero failures, `meson test -C build/meson-options5 --no-rebuild` passes the three affected executables (and the full Meson suite where runnable), then clean Debug and Release CMake builds with `OPTIX_WERROR=ON` pass CTest 26/26. Expected values come from the existing test assertions, not from compiler output.

## Allowed files (whitelist)

- `tests/test_lazy.c`
- `tests/test_thread.c`
- `tests/test_basic.c`
- `.ai/task-cards/TC-006-clang-test-portability.md`
- `.ai/task-cards/INDEX.md`
- `.ai/bug-log.md`
- `.ai/sessions/SESSION-20261205-02.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change any file outside the whitelist.
- Do not weaken or remove assertions, rename tests or change expected values.
- Do not suppress compiler diagnostics to obtain a green build.
- Do not commit without explicit authorization.

## Test plan (written before implementation)

- Red command and result: `python -m mesonbuild.mesonmain compile -C build/meson-options5` failed on `test_lazy.c`, `test_thread.c` and `test_basic.c`.
- Green commands: the same compile; `meson test -C build/meson-options5 --no-rebuild test_lazy test_thread test_basic`; full CMake CTest in Debug and Release with `OPTIX_WERROR=ON`.

## Acceptance

- [x] Red evidence recorded in BUG-005 with the exact Meson compile failures.
- [x] Meson incremental compile of all optional targets reached zero failures.
- [x] Meson test 26/26 under Clang with MSVC headers; CMake CTest 26/26 in clean Debug and Release builds with `OPTIX_WERROR=ON`.
- [x] No assertion, test name or compiler flag weakened.
- [x] Commit message includes type prefix and anchor: `fix(tests): TC-006 make tests portable to Clang`.

## Documents to synchronize

- [x] `.ai/bug-log.md` BUG-005 closure
- [x] `.ai/task-cards/INDEX.md`
- [x] `.ai/sessions/SESSION-20261205-02.md`
- [x] `docs/development-status.md`
- [x] `docs/development-log.md`

## Actual changes / Deviations (fill in on completion)

- `tests/test_lazy.c` and `tests/test_thread.c`: added `<stdlib.h>`; the same include declares `setenv`/`unsetenv` off Windows.
- `tests/test_basic.c`: `test_parse_free_null()` and `test_free_null()` now accept `void **state` and ignore it, matching `CMUnitTestFunction`.
- Deviations: none. The red stage was the already-recorded Meson compile failure in BUG-005; no new assertion was added because the reproducing cases already existed and failed to compile.
