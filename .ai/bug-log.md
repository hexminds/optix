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

## BUG-006 — `OPTIX_NARGS_QUESTION` on an option is treated as a required argument (fixed)

- **Date**: 2026-12-06T17:13:46+08:00
- **Symptom**: an option registered with `OPTIX_NARGS_QUESTION` cannot be used without a value: `--tag` and `-t` both return `option requires an argument`. When text follows, the token is consumed whether or not the user meant it as a value: `-t -I/x` stores `-I/x` as the tag and never parses `-I`; `-t file1.txt` steals the positional; `-t --tag=x` stores the whole token. The documented contract says the argument is optional.
- **Trigger**: `build/cmake-modern-debug/examples/arrays.exe`, whose `-t/--tag` is registered with `OPTIX_NARGS_QUESTION` at `examples/arrays.c:31`; reproduced with `--tag`, `-t`, `-t -I/x`, `-t file1.txt`, `-t --tag=x`; `-tfoo` and `--tag=bar` behave correctly.
- **Root cause**: the "takes no value" test in both option parsers omits `OPTIX_NARGS_QUESTION`: `src/optix_parser.c:381` (long) and `src/optix_parser.c:432` (short) test only `OPTIX_NARGS_0` plus the zero-argument actions, so `?` falls into the value-required branch at `src/optix_parser.c:393-403` and `src/optix_parser.c:443-465`, which consumes the next argv element unconditionally. `parse_positional()` implements the optional case correctly at `src/optix_parser.c:511-522`. The header at `include/optix/optix_types.h:145` and `src/optix_argument.c:204` both treat `?` as optional, so the two paths disagree (INV-01).
- **Fix**: fixed by TC-012 under ADR-0004 and `docs/development/input-contract.md` §2. `parse_short_option()` and `parse_long_option()` now branch on `OPTIX_NARGS_QUESTION` before the required-value path: the value comes from the same argv element (one leading `=` is a separator), the next element is never consumed, and an optional-argument option that shares its word with an earlier option letter returns the new `OPTIX_ERROR_OPTION_NOT_STANDALONE`. A `given` flag on `optix_value`, set only when a token supplies the option, backs the new `optix_was_given()` accessor.
- **Verification**: 2026-12-06T19:07:42+08:00. `tests/test_optional_arg.c` has 18 cases covering `-t`, `-ta`, `-tI`, `-t=`, `-t==`, `-vt`, `-vta`, `-t -I inc`, `--tag`, `--tag=`, `--tag v`, `-I=foo`, `-I =foo`, and the given-flag states; all 18 pass. `arrays.exe` now prints `Tag: (none)` for `-t`, `foo` for `-tfoo`, an empty tag for `-t=`, `=` for `-t==`, `foo` for `-I=foo`, and keeps `inc` as the include value for `-t -I inc`. Full Debug and Release CTest 28/28 each.
- **Verification**: measured on 2026-12-06 against the prebuilt Debug example; no code, test, or build file was changed when the defect was recorded. Governance gates re-run after the record update.
- **Lesson**: an enum value shared by two surfaces is only implemented when both surfaces branch on it. The `?` case was implemented for positionals and assumed implicitly for options; the header comment and the `required = false` flag made the gap invisible to review because both describe intent, not the parsing path.

## BUG-007 — `--` does not suppress the option-shape heuristic (fixed)

- **Date**: 2026-12-06T19:15:52+08:00
- **Symptom**: `arrays -- -t` fails with `unexpected positional argument` instead of storing `-t` in the positional list, while `arrays -- foo` works. The user guide states that everything after `--` is positional, so the documented rule and the behavior disagree.
- **Trigger**: `build/cmake-modern-debug/examples/arrays.exe`; `-- -t` and `-- -5` fail; `-- foo` succeeds.
- **Root cause**: both `--` branches in `src/optix_parser.c` hand the remaining tokens to `parse_positional()`, which still applies `arg[0] == '-'` in the `OPTIX_NARGS_STAR`/`PLUS` loop and the `OPTIX_NARGS_QUESTION` branch. The terminator therefore ends option dispatch but not the shape heuristic, so an option-shaped token finds no slot and the next call overflows the positional list.
- **Fix**: fixed by TC-013. `parse_positional()` takes an internal `positional_only` flag; the two `--` branches pass `true` and every other call site passes `false`. With the flag set, the greedy loop no longer breaks on `-` tokens and the `?` positional branch consumes instead of skipping. Nothing else changed: an empty slot still returns `OPTIX_ERROR_UNEXPECTED_ARGUMENT`, `+` still requires at least one token, and the terminator is never stored.
- **Verification**: `tests/test_double_dash.c` has nine cases covering `-- -t`, `-- -5`, `-- --tag=x`, ordered collection (`a`, `-b`, `c`), a trailing `--`, `-t -- -x`, a response file containing `--` and `-t`, overflow with a single positional, and a single-slot fill. Red stage failed 6 of 9 before the change; green passes 9/9. `arrays -- -t` now prints `[0] -t`, `-- -5` prints `[0] -5`, and `-- a -b` collects both. Full Debug and Release CTest 30/30 each.
- **Lesson**: a terminator has two jobs — stop option dispatch and stop option-shaped classification. Implementing only the first leaves the second path free to disagree with the documented promise.

## BUG-008 — an interrupted VitePress build turns the language gate red (fixed)

- **Date**: 2026-12-06T19:53:00+08:00
- **Symptom**: after `npx vitepress build` aborted in `prepareOutDir`, `python tests/check_docs.py` failed with about ninety `non-English text` errors, all under `docs/.vitepress/.temp/` (`zh-CN_guide_usage-guide.md.js` and siblings), and the text-file count jumped from 308 to 421.
- **Trigger**: any failed or interrupted build that leaves `docs/.vitepress/.temp/` behind; reproduced in this session when the build was stopped by the sandbox bulk-delete guard.
- **Root cause**: `tests/check_docs.py` excludes `node_modules`, `dist`, and other generated trees, but not `.vitepress/.temp`, which holds per-page JS modules derived from the zh-CN sources. The gate therefore reads build scratch files as if they were repository prose.
- **Fix**: fixed by TC-015. `SKIP_DIRS` in `tests/check_docs.py` gained `".temp"`, matching the existing name-only entries (`dist`, `cache`, `build`). Both consumers filter by directory name — `text_files()` prunes `dirnames` in the walk, and `skipped_path()` tests every path segment — so one entry covers the language scan and every path-shaped check. `.vitepress` as a whole was deliberately **not** added, because that would also hide `theme/`, `config.ts` and `custom.css` source from the language gate.
- **Verification**: probe method. With `docs/.vitepress/.temp/probe-zh.md` (19 CJK characters) in place, the gate exits 1 with `non-English text (19 CJK characters)` naming that path and reports 310 text files. After the `SKIP_DIRS` entry, the same probe still in place yields `check_docs: ok` with 309 text files (308 baseline plus the new TC-015 card). The probe was then removed; `--selftest` passes its 12 injected error classes and the three gates are green. TC-015 holds the full evidence.
- **Lesson**: a gate that walks the tree must name every build scratch directory, or its result depends on whether the last build finished. The skip entry also has to stay as narrow as the problem: skipping `.vitepress` wholesale would have been a shorter fix that silently stopped checking the theme source.

## BUG-009 — a strict C99 build hides `fileno`, so every POSIX CI job stops at `optix_color.c` (fixed)

- **Date**: 2026-12-06T20:39:31+08:00
- **Symptom**: nine CI jobs fail at the same line — `src/optix_color.c:21: error: implicit declaration of function 'fileno' [-Wimplicit-function-declaration]` on gcc, and `call to undeclared function 'fileno'; ISO C99 and later do not support implicit function declarations` on clang. Linux GCC, Linux GCC Release, Linux Clang, ASAN, UBSAN, macOS, Coverage, Install and Consumer and Static Analysis all stop there.
- **Trigger**: any strict-C99 POSIX build. Every local build to date was MSVC, where `_WIN32` maps `fileno` to `_fileno` through `io.h`, so the defect never appeared on this machine.
- **Root cause**: the project compiles as strict C99, so `__STRICT_ANSI__` is defined and glibc declares `fileno` only under `__USE_POSIX`, which requires a feature-test macro. `src/optix_color.c` defined none and called `fileno(stdout)` from `detect_tty()`.
- **Fix**: fixed by TC-017. A guarded `#define _POSIX_C_SOURCE 200809L` now sits above the first include, skipped when `_WIN32` is defined or when the consumer already selected a POSIX level; no other line changed.
- **Verification**: MSVC Debug and Release CTest stay 32/32, which proves the Windows path is untouched. The POSIX proof is the CI run on the commit that carries this entry, because no Linux or macOS toolchain exists on this machine; the failure mode is a compile-time declaration, not a runtime behavior, so a green build is the complete proof.
- **Lesson**: a POSIX-only call inside an `#else` branch still needs the feature-test macro, and a platform that maps the symbol away (`_fileno`) hides the gap from every local build. A cross-platform job that has never passed is unverified, not "probably fine".

## BUG-010 — cmocka's `fail()` macro breaks the C++ standard library headers (fixed)

- **Date**: 2026-12-06T20:39:31+08:00
- **Symptom**: `tests/test_cpp.cpp` fails to compile on Windows MSVC (`cmocka.h:5810:22: error: expected identifier before string constant [-Wtemplate-body]`) and on macOS Clang (`.../c++/v1/ios:347:30: error: expected parameter declarator`), while the same file compiles nowhere that includes `<ios>` after `cmocka.h`.
- **Trigger**: `tests/test_cpp.cpp` line 3, `#include <cmocka.h>` placed above `optix.hpp` and the C++ standard headers.
- **Root cause**: `tests/vendor/cmocka/include/cmocka.h:5810` defines `#define fail() _fail(__FILE__, __LINE__)`, and `std::ios_base` declares a member named `fail`. Every `<ios>` declaration `bool fail() const;` is rewritten into `bool _fail("...", 0) const;`, so the error surfaces inside the standard library, not in our code.
- **Fix**: fixed by TC-017. `optix.hpp` and the C++ standard headers are parsed first, `cmocka.h` last, with a comment naming the collision so the order is not "tidied" back.
- **Verification**: the MSVC `test_cpp` target builds again and Debug/Release CTest stay 32/32; the macOS proof is the CI run, since libc++ is not available here.
- **Lesson**: a C mocking library that works purely through object-like macros cannot be included before C++ headers whose interfaces contain those names. The error location (inside `<ios>`) is a hint about the mechanism, not about the guilty file.

## BUG-011 — the Formatting gate reports 4,002 violations and has never passed (fixed)

- **Date**: 2026-12-06T20:39:31+08:00
- **Symptom**: the `Formatting` job fails on every run since the 2026-12-05 baseline with 4,002 `-Wclang-format-violations`, exit code 123 from `xargs`, and no push has ever been green.
- **Trigger**: `clang-format==22.1.3 --dry-run --Werror` over `find src include tests examples`.
- **Root cause**: two independent causes. (1) The `find` includes `tests/vendor/`, so 3,245 of the violations are vendored cmocka (`cmocka.c` 1,595, `cmocka.h` 1,546, `cmocka_private.h` 92, `cmocka_pbc.h` 12). (2) The 757 violations in 14 first-party files are baseline drift: the sources were hand-written in a style that `.clang-format` (`BasedOnStyle: LLVM`, `IndentWidth: 4`, attached braces) does not produce, concentrated in the C++ surface (`optix.hpp` 351, `optix_cpp.cpp` 214, `test_cpp.cpp` 56, `cpp_basic.cpp` 47). Counts are identical under 23.1.4, so this is not a version skew.
- **Fix**: fixed by TC-017. The first-party set was reformatted with the pinned 22.1.3 and the gate now prunes `tests/vendor`; `.clang-format` itself was not changed, so the config remains the contract.
- **Verification**: `clang-format --dry-run --Werror` over the non-vendor set returns zero violations under both 22.1.3 and 23.1.4; `git status --short tests/vendor` is empty; Debug and Release CTest stay 32/32, which is the evidence that the reformatted C++ surface still behaves.
- **Lesson**: a gate that was merged without ever being made green is indistinguishable from a broken gate, and every later commit pays for it. Prove a new check passes on the tree it lands with, and scope it to the code the project owns.

## BUG-012 — Deploy Docs fails at `configure-pages` because the repository has no Pages site (fixed)

- **Date**: 2026-12-06T20:39:31+08:00
- **Category**: environment
- **Symptom**: every `Deploy Docs` run ends in the first step after checkout: `##[error]Get Pages site failed. Please verify that the repository has Pages enabled and configured to build using GitHub Actions ... Error: Not Found - https://docs.github.com/rest/pages/pages#get-a-apiname-pages-site`. The deploy job never runs.
- **Trigger**: `actions/configure-pages@v6` on a repository whose Pages site was never created; `gh api repos/hexminds/optix/pages` also returned 404.
- **Root cause**: Pages is a repository setting, not something the workflow can assume. The workflow was written with `permissions: pages: write` and an Actions artifact upload, but the site itself was never enabled, so the REST lookup 404s before any build happens.
- **Fix**: fixed by enabling the site with `build_type: workflow` (`gh api -X POST repos/hexminds/optix/pages -f build_type=workflow`), which reported `html_url: https://hexminds.github.io/optix/` and `source: master`. The workflow file kept its existing `configure-pages` call; `enablement: true` was rejected because it hides a repository setting inside a workflow.
- **Verification**: the API now returns the site record instead of 404; the proof that the workflow reaches its deploy step is the `Deploy Docs` run on the commit that carries this entry.
- **Lesson**: a publishing workflow depends on two things — the file and the repository setting — and only the file is version-controlled. Document the setting when the workflow lands, or the first run reports it as a code error.



## BUG-013 — the ASan job fails on a leak the contract permits (fixed)

- **Date**: 2026-12-06T20:50:02+08:00
- **Category**: test-infrastructure
- **Symptom**: after TC-017 unblocked compilation, `Linux Clang ASAN` became the only red job: `test_thread` exits non-zero with `SUMMARY: AddressSanitizer: 9299 byte(s) leaked in 46 allocation(s)`, all of it reported as `Indirect leak`. The other 31 test binaries pass. Nothing in the library changed; the leak has existed since the freeze semantics were introduced.
- **Trigger**: any run of the ASan job. LeakSanitizer runs at process exit on Linux and cannot be satisfied by a test that intentionally leaves objects alive.
- **Root cause**: `test_thread` has five cases that call `optix_freeze(parser)` and then `optix_free(parser)`, and `optix_free()` returns immediately for a frozen parser (`src/optix_argument.c:43-45`). The contract is explicit — `docs/guide/usage-guide.md` states that `optix_free()` is a no-op on a frozen parser and repeats it under "Current limitations" — so the tests use the API correctly and the memory cannot be reclaimed. Measured composition with a size probe (`sizeof(struct optix)=216`, `sizeof(struct optix_option)=200`): 5 parsers at 216 B = 1,080, 5 option arrays at 8 x 200 B = 8,000, and 36 small strings = 219, which sums to the reported 9,299 B / 46 blocks. Every block is reachable only from a leaked parser, which is why the report classifies all of them as indirect.
- **Fix**: leak detection is disabled for that one binary — `set_tests_properties(test_thread PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")` in `tests/CMakeLists.txt`, mirrored in `tests/meson.build` with `env:`. The alternative, dropping the guard in `optix_free()` so a frozen parser can be destroyed, is a public API change and was rejected for this batch: it needs its own ADR and card, and it would not make the existing tests leak-free so much as redefine freeze to mean "immutable but collectable".
- **Verification**: the property is attached to exactly one of the 32 tests in each of the Debug and Release trees (`ctest --show-only=json-v1`), and both trees still pass 32/32. The proof for the leak itself is the `Linux Clang ASAN` job on the commit that carries this entry, because this machine has no LeakSanitizer.
- **Lesson**: a sanitizer report is evidence only after the contract is read. Here the memory was never lost — it was held by an object the documented API forbids destroying — so the gate was wrong, not the code. Exempt the narrowest possible scope (one binary) and say why in the file, so the exemption is not mistaken for debt.



## BUG-014 — `docs/bun.lock` names a package that does not exist, so the docs build cannot install (fixed)

- **Date**: 2026-12-06T21:05:00+08:00
- **Category**: build
- **Symptom**: `Deploy Docs` fails at `Install dependencies` with `error: GET https://registry.npmjs.org/optix/-/optix-2.0.1.tgz - 404`, so the site never builds and never deploys. Local `npx vitepress build` succeeds because `docs/node_modules` already exists, which is why the defect stayed invisible.
- **Trigger**: any fresh `bun install` in `docs/`. It had never run before, because `Deploy Docs` used to stop one step earlier at `configure-pages` (BUG-012).
- **Root cause**: the lockfile from the baseline commit `452963f` contains three references to a package `optix@2.0.1` — a package entry and one dependency each under `js-yaml` and `markdown-it`. `npm view optix versions` lists only 0.1.0, 1.0.0 and 1.1.0, and the entry's integrity hash is byte-identical to `argparse@2.0.1` (`sha512-8+9Wq…`), while the string `argparse` appears nowhere in the file. The entry also sits between `algoliasearch` and `bail`, which is exactly where `argparse` sorts. The lockfile had the dependency `argparse` renamed to `optix`; no package by that name was ever resolved.
- **Fix**: renamed the three references back to `argparse` in `docs/bun.lock` (three lines, no other byte changed). `bun install --frozen-lockfile` then reports `1 package installed` and a plain `bun install` reports `Checked 209 installs across 256 packages (no changes)`, which also proves no other entry is fabricated.
- **Verification**: `bun run docs:build` completes in 21.37 s and emits 151 HTML pages plus the sitemap; the lock diff is three lines. The published proof is the `Deploy Docs` run on the commit that carries this entry.
- **Lesson**: a lockfile is generated data and must be proven by a clean install, not by a build that reuses an existing `node_modules`. When one entry disagrees with its declared dependencies, the whole file is suspect until `--frozen-lockfile` succeeds.



## Known limitations (not bugs)

Behavior that is intentional by design and should not be re-investigated as a defect is registered here:

- Current unimplemented behaviours are listed in the "Current limitations" section of `docs/guide/usage-guide.md` (no automatic `-h`/`--help`, `OPTIX_HELP` is a no-op, `OPTIX_VERSION` does not stop parsing, `optix_set_usage()` is ignored by the formatter, custom type handlers are not dispatched, `optix_utf8_strlen()` counts code points rather than display columns, `optix_free()` does not free a frozen parser, and the config reader only handles `KEY = VALUE`). Treat a change to one of these as a contract change requiring a task card and an ADR, not as a regression.
