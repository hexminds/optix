# Bug Log

> **Append-only**: entries are added, never edited. Register a defect as soon as its root cause is confirmed; do not batch them up.

This ledger was opened on 2026-12-04 when the collaboration model was adopted. Earlier defects remain in git history; they are not migrated or rewritten.

## Recording rules (mandatory)

1. **When**: any defect found during development — reported by a user, found by self-check, exposed by a probe, or surfaced by CI — is registered as soon as the root cause is confirmed (or explicitly marked "undetermined"). A mistake in a test is not a defect; it is a normal red-stage correction, but an interface misuse worth remembering may be recorded as a "Lesson".
2. **Format**: one `## BUG-NNN` section with all six fields: Symptom / Trigger / Root cause / Fix / Verification / Lesson. If the cause is unknown, write `Undetermined (hypothesis: ...)` and keep updating the entry.
3. **Environment issues** (toolchain, build host, injected variables) are recorded here with `Category: environment`.
4. **Relationship to handoffs**: a handoff's "Bug records" section writes only `BUG-NNN` plus one sentence; details live here and are not duplicated.
5. **Prohibited**: turning a defect into a to-do that disappears; deleting or rewriting existing entries.
6. **Timestamps**: the `Date` field uses ISO 8601 with seconds and timezone, `YYYY-MM-DDTHH:MM:SS+08:00`.
7. **Numbering**: assigned in discovery order; a number is never changed or reused.

Entry fields:

```
Symptom / Trigger / Root cause / Fix / Verification / Lesson
```

## BUG-001 — VitePress preview serves a stale asset list (closed)

- **Date**: 2026-12-04T17:20:00+08:00
- **Category**: environment
- **Symptom**: after a rebuild, preview pages reference a new hashed CSS file that returns 404 and render unstyled; a rebuild attempted while preview is running can fail while clearing `dist/assets`.
- **Trigger**: `npx vitepress preview --port 4173` stays alive across `npx vitepress build`.
- **Root cause**: preview caches the file list and holds handles on `dist/assets`; the sandbox safe-delete shim cannot clear files held open.
- **Fix**: stop the preview process before every build, then restart it after the build.
- **Verification**: rebuilding 149 and later 151 HTML pages with preview stopped succeeded; after restart both locale guide URLs returned HTTP 200 and the site was styled.
- **Lesson**: treat preview as a consumer of a build snapshot, not a live file watcher. Do not diagnose this as a CSS or theme defect.

## BUG-002 — SIGSEGV when the process-global allocator is replaced (closed)

- **Date**: 2026-12-05T02:37:48+08:00
- **Closed**: 2026-12-05T23:17:24+08:00
- **Symptom**: replacing the process-global default allocator and then calling `optix_register_type` / `optix_i18n_set` crashes with SIGSEGV.
- **Trigger**: the two allocator-snapshot tests exposed it after the cmocka migration; a cmocka-free standalone program was reported to reproduce it.
- **Root cause**: not reproducible against the current tree. The library snapshots the active allocator into each registration entry (`src/optix_plugin.c:31`, `src/optix_i18n.c:77`) and releases with that same snapshot, so allocation and release remain paired. The historical repro was recorded as a C++ target (`Linking CXX executable`) mixing `optix::static` with DLL link paths; a CRT or linkage mismatch is the more likely source of the crash.
- **Fix**: restored both allocator-snapshot tests to their original tag-allocator semantics. No library change was needed.
- **Verification**: pure-C repros with a valid tracked allocator and with the original tag allocator both exit 0; the original snapshot tests pass 2/2 under cmocka with `allocator_tag_mismatch == 0`; Debug and Release clean builds with `OPTIX_WERROR=ON` pass CTest 26/26.
- **Lesson**: reproduce a reported crash against the current tree before changing library code; mixed C/C++ targets and CRT or linkage settings can produce allocator crashes that resemble library defects. Keep the snapshot tests enabled: they are the direct coverage of the allocator-ownership contract.

## BUG-003 — Unique abbreviation reported as ambiguous (closed)

- **Date**: 2026-12-05T22:29:00+08:00
- **Symptom**: `options.exe --nam foo` and `--n foo` print `Error: option is ambiguous` although `name` is the only matching long option; no candidates are listed.
- **Trigger**: `parse_long_option()` sets `ambiguous` on the first non-exact prefix match and never clears it unless an exact name appears.
- **Root cause**: the match count is never computed; the flag conflates "one prefix hit" with "several prefix hits". The same code exists in the upstream `muhammad/argparse-c`, so this is inherited rather than introduced by the rename.
- **Fix**: implemented in ADR-0002 / TC-002 — warn on every non-exact prefix, list the full candidates, block execution while continuing to parse. See the resolution below.
- **Verification**: reproduced with `build/debug/examples/options.exe`; `tests/test_abbreviation.c` was written first and failed at the red stage because the new symbols did not exist.
- **Lesson**: count matches before deciding on ambiguity; the first prefix hit is not evidence of a conflict.

### Resolution (2026-12-05T23:03:36+08:00)

- Fixed under TC-002 / ADR-0002: `parse_long_option()` collects every prefix match, accepts only exact names, and emits a candidate-listing warning for any abbreviation. The result is non-`OPTIX_OK` so callers do not execute, while parsing continues. Verified by six dedicated tests and CTest 26/26 in Debug and Release. BUG-003 is closed.

## BUG-004 — Help/version actions clear an existing abbreviation diagnostic (closed)

- **Date**: 2026-12-05T23:25:47+08:00
- **Symptom**: a command line such as `prog --nam foo --version` can return `OPTIX_OK` even though `--nam` already printed an abbreviation or ambiguity warning. ADR-0002 requires the result to stay non-`OPTIX_OK` so the caller does not execute.
- **Trigger**: a non-exact long-option prefix sets `result->error_code`, and a later exact option uses the `OPTIX_HELP` or `OPTIX_VERSION` action.
- **Root cause**: `action_help()` and `action_version()` unconditionally set `result->error_code = OPTIX_OK` before returning their early-stop codes (`src/optix_action.c:389-405`). `optix_parse()` checks the accumulated diagnostic only after the token loop (`src/optix_parser.c:184-187`), so a later early-stop action erases it. The same reset exists in upstream `muhammad/argparse-c`; cofyc's help callback exits immediately and glibc has no equivalent action, so the three-way comparison alone does not expose the interaction.
- **Fix**: not applied in this analysis. The planned fix is to keep the first non-`OPTIX_OK` code in the help/version action path and add red tests for `--nam foo --version` and `--nam foo --help`.
- **Verification**: code-path evidence recorded; regression tests are not yet written. Full Debug and Release CTest must be run after the fix.
- **Lesson**: a structured action must never overwrite a parser diagnostic. "Continue parsing but do not execute" has to hold for every subsequent action, including early-stop actions.

### Resolution (2026-12-05T23:31:19+08:00)

- Fixed under TC-003: `action_help()` and `action_version()` no longer assign `OPTIX_OK` to `result->error_code`. The first diagnostic from the parser is preserved until `optix_parse()` finalises the result.
- Red evidence: `ctest --test-dir build/debug -R '^test_abbreviation$' --output-on-failure` failed 2 of 8 cases with `10 != 0` for both new cases.
- Green evidence: the same command passes 8/8; full Debug and Release CTest pass 26/26 in each with `OPTIX_WERROR=ON`.
- BUG-004 is closed.

## BUG-005 — Meson test sources fail under Clang with MSVC headers (closed)

- **Date**: 2026-12-05T23:46:50+08:00
- **Symptom**: after the Meson metadata repair, `meson compile -C build/meson-options5` still fails on three test objects under Clang 23.1.4 with MSVC/Windows SDK headers: `test_lazy.c`, `test_thread.c` and `test_basic.c`. The CMake/MSVC path remains green at CTest 26/26 in Debug and Release.
- **Trigger**: `meson setup -Dtests=true -Dexamples=true -Dbenchmarks=true` with `CC=clang`, `CXX=clang++`, C99 and warning level 3; optional targets other than these three objects compile and link.
- **Root cause**: latent test-source portability issues, not Meson metadata: `getenv()` is used without including `<stdlib.h>` in `tests/test_lazy.c:13`; `_putenv_s()` is undeclared in `tests/test_thread.c:40,48`; and `tests/test_basic.c:276-277` registers two `void(void)` functions as cmocka's `void(void **)` callback type. Clang treats these as errors; MSVC `/W4` does not.
- **Fix**: not applied in this batch. `docs/development-status.md` limits this step to metadata errors with reproducible evidence; changing test sources needs its own task card and a red/green verification.
- **Verification**: exact failures captured from the incremental compile; default Meson configure/build, optional configure, examples, benchmarks and staged install all succeeded. No library source or CMake behavior changed.
- **Lesson**: a second compiler exposes test-source defects that the primary MSVC path hides. Keep mirror-build metadata fixes separate from test-code fixes so the evidence stays attributable.

### Resolution (2026-12-05T23:52:06+08:00)

- Fixed under TC-006: `tests/test_lazy.c` and `tests/test_thread.c` include `<stdlib.h>` for `getenv` / `_putenv_s` / `setenv`; `tests/test_basic.c` uses cmocka's `void (void **)` signature for `test_parse_free_null` and `test_free_null`. No assertion, test name or compiler flag was changed.
- Green evidence: Meson incremental compile reached zero failures; `meson test --no-rebuild` passed 26/26 under Clang with MSVC headers; clean Debug and Release CMake builds with `OPTIX_WERROR=ON` passed CTest 26/26 in each. BUG-005 is closed.

## Known limitations (not bugs)

Behavior that is intentional by design and should not be re-investigated as a defect is registered here:

- Current unimplemented behaviours are listed in the "Current limitations" section of `docs/guide/usage-guide.md` (no automatic `-h`/`--help`, `OPTIX_HELP` is a no-op, `OPTIX_VERSION` does not stop parsing, `optix_set_usage()` is ignored by the formatter, custom type handlers are not dispatched, `optix_utf8_strlen()` counts code points rather than display columns, `optix_free()` does not free a frozen parser, and the config reader only handles `KEY = VALUE`). Treat a change to one of these as a contract change requiring a task card and an ADR, not as a regression.
