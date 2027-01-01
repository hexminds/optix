---
title: Development Status
doc_id: STATUS
version: 1.62
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Development Status

> **Snapshot date: 2027-01-01.** This is the current-state snapshot; it is rewritten as a whole after each batch. The full history is in [`tracking/development-log.md`](../tracking/development-log.md) (append-only, **do not read whole**; use `grep -n '^## '`). The document map is [`README.md`](README.md).
>
> **Session startup (P0)**: run `python tools/check_context_budget.py --boot` first (exit code 1 above 20,000 tokens; report the number to the user before continuing) -> this file in full -> newest handoff in `.ai/sessions/` -> locate relevant sections via `README.md` and read only 1–3 segments. Never read `tracking/development-log.md` whole.

## Current stage: `master` at core C11 CLI parsing, i18n, `optix init`, and aligned cross-repo governance (ADR-0015 / ADR-0016 / TC-038–046)

- **Completed**: the AI collaboration model (2026-12-04), the optix rename, the engineering baseline, the VitePress site, the staged-install consumer chain and the bilingual usage guide; local AI memory was promoted into the governed tree and `master` initialized on 2026-12-05.
- **Completed**: TC-002/ADR-0002 abbreviation policy (`40fc07e`); TC-003/TC-004 diagnostic preservation and the context-size gate (`f2eb6ef`, `cfa7f9a`); the pre-commit size gate was repaired rather than bypassed.
- **Repository state**: `master` tracks `origin/master` at `https://github.com/hexminds/optix`; CI was repaired by TC-017; the commit list is authoritative in `git log`.
- **Library baseline**: CMake + CTest; Debug and Release configurations are the supported verification paths; C99+ and C++20 consumers must compile.

| Date | Card | Content |
| --- | --- | --- |
| 2026-12-04 | TC-001 / G2 baseline | Governance contract, rename to optix, engineering baseline, `docs/README.md` map, and `CHANGELOG.md` delivered; self-tests green (`SESSION-20261204-01.md`). |
| 2026-12-04 | Language and site | English-only CJK gate; palette and full-width theme; 149-page build, zero dead links, both locales and three widths verified. |
| 2026-12-04 | Build baseline | CMake + Ninja + MSVC Release, `/W4` clean, CTest 22/22, staged `find_package` consumer; workflows retargeted to `master`. |
| 2026-12-04 | Coverage gaps closed | Added `test_complete`, `test_unicode`, and `test_cpp` for FR-023/024/025; CTest 25/25. Fixed the C++ `cxx_std_20` requirement and unicode header comments. |
| 2026-12-05 | cmocka test framework | Vendored cmocka 2.0.2 replaced `test_framework.h`; all 25 tests migrated. Narrowed two allocator-snapshot tests after a latent crash; CTest 25/25 Release, `OPTIX_WERROR=ON`. |
| 2026-12-05 | Complete usage guide | Added `usage-guide.md` and its zh-Hans mirror: 30 sections, 28 compiled snippets, both locales linked. Gates and the 151-page build pass. |
| 2026-12-05 | TC-002 / ADR-0002 | Correctness-first abbreviation policy: every non-exact prefix warns, lists candidates, is never applied, and blocks execution. Added `optix_complete_matches()`, a demo, and six tests; CTest 26/26; BUG-003 closed; `40fc07e`. |
| 2026-12-05 | BUG-002 closure | Reproduced the allocator-snapshot scenario three ways; none crashed. Restored the two tests and closed BUG-002 as not reproducible; CTest 26/26; `cc382eb`. |
| 2026-12-05 | TC-003 / BUG-004 | Help and version actions no longer clear an earlier parser diagnostic. Two red tests first failed with `10 != 0`; both pass after the fix, with full Debug and Release CTest 26/26 in each and `OPTIX_WERROR=ON`. Committed as `f2eb6ef`. |
| 2026-12-05 | TC-004 / pre-commit | Context-size gate now skips dependency and generated trees; a red-first selftest covers it. The oversized `SESSION-20261205-01.md` was split into `SESSION-20261205-02.md` with all text preserved. Committed as `cfa7f9a`. |
| 2026-12-05 | Remote publication | Created the public `hexminds/optix` repository after an explicit option-card choice, added `origin`, and pushed the six existing `master` commits. |
| 2026-12-05 | TC-005 / Meson mirror | Repaired Meson metadata: compiler language IDs, vendored config format, `werror` scope, and missing test/example/benchmark files. Default and optional builds succeed; three Clang sources remain as BUG-005; `0681ad8`. |
| 2026-12-05 | README copyright | Root `README.md` license line now matches `LICENSE`: `Copyright (c) 2026 HexMinds`. |
| 2026-12-05 | TC-006 / BUG-005 | Added the missing standard headers and corrected two cmocka callback signatures; Meson test 26/26 under Clang with MSVC headers and CMake CTest 26/26 in Debug and Release. |
| 2026-12-06 | TC-007 | Right-sized the result namespace and dropped the long-option name copy on success. Measured parse 11 allocs / 1,287 B -> 8 / 764; response-file 19 / 1,517 -> 16 / 994. CTest 26/26 in Debug and Release; committed as `0a98d51`. |
| 2026-12-06 | TC-008 / ADR-0003 | Memory strategy ADR: opt-in arena adapter, unchanged `optix_allocator` ABI, ownership transfer on matching allocators, helpers routed through the resolved allocator. Accepted; no code changed; `673a400` pushed. |
| 2026-12-06 | TC-009 | Added the opt-in arena adapter and allocator view without changing `optix_allocator`. Red (unresolved symbols) then green 4/4; Debug/Release CTest 27/27, Meson test 27/27. `ff39174`. |
| 2026-12-06 | TC-010 | Subcommand values transfer ownership when allocators match by fields; mixed allocators keep deep-copy. Red 1/3, green 3/3; Debug/Release CTest 28/28; Meson unexecuted (no tool). `e3241c8`. |
| 2026-12-06 | ADR-0004 / BUG-006 | Precision made the first design goal: ADR-0004 with four testable rules, added to `scope.md` -> Principles and both indexes; BUG-006 recorded but unfixed. No code changed; gates pass. |
| 2026-12-06 | TC-011 | Added [`development/input-contract.md`](development/input-contract.md): four-state model, nine-source matrix, precedence, diagnostics, Q-1 to Q-3. The short-option rule fixes the optional-argument contract. No code changed; `check_docs` green; `e3241c8`. |
| 2026-12-06 | TC-012 / BUG-006 | Optional-argument options: value only from the same argv element, one leading `=` separates, `-vt`/`-vta` fail with `OPTIX_ERROR_OPTION_NOT_STANDALONE`, and `optix_was_given()` uses a dedicated flag. `test_optional_arg` 18/18; CTest 29/29; BUG-006 closed; `e3241c8`. |
| 2026-12-06 | TC-013 / BUG-007 | A bare `--` ends option scanning, so `-- -t`, `-- -5` and `-- --tag=x` store literal tokens and response files behave the same. `test_double_dash` 9/9; CTest 30/30; docs synced; BUG-007 closed; `e3241c8`. |
| 2026-12-06 | ADR-0005 / TC-014 | Numeric tokens such as `-5` fill positional slots when no declared short option matches; `-q` still fails. `test_negative_positional` 13/13; CTest 31/31; `9fee7e3`. |
| 2026-12-06 | ADR-0006 / TC-016 | Config-file values rank below environment and above defaults: token > environment > config > lazy > declared. `test_config_precedence` 11/11; CTest 32/32; `7e87aa9`. |
| 2026-12-06 | TC-017 / CI repair | Fixed strict-C99 `fileno`, cmocka/`<ios>` include order, 4,002 formatting violations (3,245 vendored), and a missing Pages site. Debug/Release 32/32; BUG-009 to BUG-012; `2a5acec`. |
| 2026-12-06 | TC-018 / BUG-013 | `test_thread` freezes parsers before `optix_free()`, a documented no-op, so leak detection is off for that one binary; the other 31 keep it. `1706e4e`; all 11 CI jobs passed. |
| 2026-12-06 | TC-019 / BUG-014 | Repaired the docs lockfile, whose `argparse@2.0.1` entry had been renamed to a nonexistent `optix@2.0.1`; frozen install and the site build pass; `2c230f1`. |

| 2026-12-06 | TC-020 / docs deploy | `Deploy Docs` runs only when published content changes; `on.push.paths` covers `docs/**` plus one negation per `srcExclude` entry, and `workflow_dispatch` still forces one. `7fadaa2`. |
| 2026-12-06 | ADR-0007 / TC-021 | A subcommand callback runs only after its parser returns `OPTIX_OK`; a failed subparse keeps its error and values, no side effect. Red `0 != 1` then green; Debug/Release CTest 32/32; `c0ce98f`. |
| 2026-12-06 | P1 test depth | Added golden help/usage/version, JSON content, and six C++ wrapper cases; exposed BUG-015 (JSON typed values) and BUG-016 (C++ numeric getters), both fixed; BUG-017 logged open. Debug/Release 32/32; `21591ac`. |
| 2026-12-06 | ADR-0008 / TC-023 | Zero-argument options accept only their bare form: `--verbose=1`, `--verbose=`, `-v=1`, `-v=` fail with `OPTIX_ERROR_UNEXPECTED_ARGUMENT`; required/optional `=` forms unchanged. Red 3/3 then green; Debug/Release CTest 32/32; docs synced. |
| 2026-12-06 | getopt guide | Dedicated EN/ZH getopt and getopt_long comparison page: shared-behavior matrix, nine differences with runnable examples, migration checklist, and error-code mapping. Corrected documented getopt values for `-t=x` / `-t==x`; sidebar and VitePress build verified. |
| 2026-12-06 | ADR-0009 / TC-024 | Greedy positionals (`STAR`/`PLUS`) continue across interleaved options, `--`, and response files (`a -v b` -> `[a,b]`). `test_greedy_positional.c` red 9/13; Debug/Release CTest 33/33; BUG-018 fixed; placement later amended by ADR-0010. |
| 2026-12-06 | ADR-0010 / TC-025 | A subcommand is recognized only at the first non-option token (git, npm, cargo, go, docker, kubectl). Red 2/15 and 1/11; green 15/15 and 11/11; Debug/Release CTest 33/33; both locales updated. |
| 2026-12-06 | subcommands guide | Documented the first-non-option rule, the measured placement table for git, npm, cargo, go, docker, kubectl, and argparse, the design rationale, and the interactions with `--`, response files, parent options, and unknown commands in both locales. |
| 2026-12-06 | ADR-0011 / TC-026 | Docs toolchain moved from Bun to Node.js 24 LTS + npm (`package-lock.json` replaces `bun.lock`, CI `setup-node` + `npm ci`). Build 152 pages / 153 HTML / 152 sitemap; deploy succeeded, site 200; `setup-node@v4` Node 20 deprecation annotation. |
| 2026-12-07 | ADR-0012 / TC-027 | Added `tools/optix init`, a stdlib scaffolder for layered C/C++ CMake projects (prompts, flag overrides, `-y`, FetchContent default, `--optix-package`, renderer registry). `check_optix_init.py` 11/11; generated C/C++ and package-mode projects build; EN/ZH guide added. |
| 2026-12-07 | ADR-0012 / TC-028 | `optix init` runs without a `python` prefix: logic moved to `tools/optix_cli.py`, with `tools/optix` and `tools/optix.cmd` launchers plus an installable `optix` script. `check_optix_init` 12/12; `.cmd` launcher and installed `--version`/`init` verified. |
| 2026-12-07 | BUG-019 | Published annotated tag `v0.1.0` at `1027c83` (missing before, so FetchContent projects failed at checkout); a fresh project now clones the tag, builds 62/62, CTest 1/1. |
| 2026-12-07 | ADR-0012 / TC-029 / TC-032 / FR-027 | Vendored sources are the default (copied to `third_party/optix`, `add_subdirectory(... EXCLUDE_FROM_ALL)`); `--optix-fetchcontent` opts into downloads. `check_optix_init` 13/13; default project built offline, CTest 1/1. |
| 2026-12-07 | argparse guide | Dedicated EN/ZH argparse/getopt comparison page (three-way matrix, optional-value, abbreviation, numeric-token differences, decision guide). cofyc/argparse re-checked against v1.0.0/v1.1.0; 157-page build verified. |
| 2026-12-12 | ADR-0013 / TC-033 | Completed the C++ wrapper: `Group::add_option()`, `Group::add_positional()`, `Option::validator()` create options and run `std::function` validators via an internal per-parser registry; no C API, symbol or layout change. Four new cases; `test_cpp` 15/15; Debug/Release CTest 33/33; BUG-017 closed. |
| 2026-12-12 | ADR-0014 / TC-034 | Reconciled requirement claims with implemented behavior: FR-005, FR-010 and FR-020 narrowed to guide §30, FR-025 evidence corrected to `tests/test_cpp.cpp`; the traceability matrix records the HELP/VERSION and custom-type dispatch gaps instead of `Covered`. The actions, plugin and format API pages and their zh-Hans mirrors link to guide §30; three characterization cases freeze the behavior in `tests/test_format.c`. No `src/` change. |
| 2026-12-12 | Locale rename | `zh-CN` → `zh-Hans` (Simplified), `zh-TW` → `zh-Hant` (Traditional); `75c0bf0`. |
| 2026-12-12 | Meson mirror (MSVC) | Verified the Meson mirror on the current MSVC host: `tests/meson.build` cmocka feature detection now mirrors CMake (`snprintf`/`vsnprintf` with a `stdio.h` prefix, an MSVC `_snprintf*` block, and `HAVE_BUILTIN_ALIGN_DOWN` via `cc.links`). `meson compile` 50/50 (default + tests + examples + benchmarks); `meson test` 32/32. |
| 2026-12-13 | xmake + Conan mirrors (MSVC) | Verified the xmake and Conan mirrors on the current MSVC host. `xmake.lua` repaired (valid `set_kind("static")`, `set_basename("optix")`, `$(builddir)`, `cxx20`, `OPTIX_STATIC_DEFINE`); `xmake` builds `build-xmake/optix.lib` (829,392 bytes). `conan create .` (Conan 2.35.0, Visual Studio 18 2026) packages `optix.lib` plus 26 headers and the CMake/pkg-config files. |
| 2026-12-13 | INV-01 / INV-07 / refactor | BUG-020 (unreadable response file now diagnosed, not dropped), BUG-021 (mutex conflicts now count only `given` tokens), BUG-022 (negative-number classification is locale-independent — no `strtod`). Extracted a shared `dispatch_token()` and replaced two truncatable fixed stack buffers with heap buffers sized from the actual content. Debug/Release CTest 33/33; `1e89606`, `317f53e`, `85971f9`, `da6118d`. |
| 2026-12-13 | INV-07 locale test | Added `test_negative_decimal_locale_independent` to `tests/test_negative_positional.c`: sets a comma-decimal locale, proves it took effect, and asserts `-1.5` still parses as a positional. Skips when no comma-decimal locale is installed. `test_negative_positional` 14/14; Debug/Release CTest 33/33; `578183c`. |
| 2026-12-15 | ADR-0015 / TC-035 | Pruned Optix on `dev` to core C99/C11 CLI parsing, `optix_i18n`, and `optix init`: removed 12 `.c`/`.cpp` modules, 13 public headers, 13 tests, 5 examples, and Meson/xmake/Conan/vcpkg/pkg-config mirrors; moved `@file` response-file loader into `optix_parser.c` and updated `optix init` C++ template to `<optix/optix.h>`. Debug/Release CTest 20/20 (`OPTIX_WERROR=ON`), `check_optix_init.py` 13/13. |
| 2027-01-01 | TC-036 / TC-037 | Fast-forwarded `master` to `dev` (`8f0d538`); ignored `.ai/inbox/*`; replaced `LICENSE` with Apache-2.0, added `NOTICE`, `tools/check_copyright.py`, SPDX headers on 72 owned files, and the tri-repo Python gate baseline. |
| 2027-01-01 | TC-038–043 / ADR-0016 | Processed seven `matum` handoff memos: moved task cards, bug ledger and development log to `tracking/`; added `README.zh-Hans.md`, removed third-party sponsor badges, aligned SPDX headers (Copyright-first + blank lines, 76 files) and `setup-node@v7`; added `ADR-0016` (macOS arm64 in scope, native verification pending); added the four-element tech-selection gate and `check_docs.py` selftest cases; fixed BUG-023; synced `README.md` and `docs/development/operations.md` with ADR-0015 (CMake only, 10 examples, 20 CTest entries). `verify.py` 12/12 green; committed as `27e14df` (not pushed). |
| 2027-01-01 | TC-044 / ADR-0016 | macOS CI job renamed to `macOS Clang (arm64 native)` with an explicit `uname -m == arm64` assertion; `8289b2f`. |
| 2027-01-01 | TC-045 / BUG-024 / BUG-025 | Removed the duplicate `optix_validate_fn` typedef and reformatted 61 owned files with pinned `clang-format 22.1.3`; CI run `53154512307` all-green (11/11 jobs), promoting ADR-0016 native `arm64` to verified (`3240082`, `0243303`). |
| 2027-01-01 | TC-046 | Deleted 52 removed-module VitePress pages (EN+zh pairs), pruned stale usage-guide sections and sidebars, and fixed residual references; pushed as `bda6b80`; CI run `53157139528` and Deploy Docs run `53157139501` both green. |
| 2027-01-01 | Record closeout | Normalized completed card statuses (TC-033, TC-034, TC-044, TC-045, TC-046 to `Done`), recorded the TC-046 remote observations, and refreshed the status snapshot and handoff. |

## Key facts (basis for planning)

- **Sources**: `src/*.c` (15 C files), `include/optix/*.h` (14 headers). Public API is defined by installed headers under `include/optix/`.
- **Tests**: `tests/*.c`, registered through `tests/CMakeLists.txt`; `ctest --test-dir build-dev-debug --output-on-failure` runs them. CTest counts 20 cmocka binaries, each Debug and Release; all use vendored cmocka 2.0.2 (`tests/vendor/cmocka/`).
- **User docs**: VitePress under `docs/` (`index.md`, `guide/`, `api/`, `examples/`), excluded from the governed document set and from gate checks. `docs/development/` is governed and excluded from publication via `srcExclude`.
- **Builds**: CMake (`CMakeLists.txt`). CI matrix covers Linux GCC/Clang (with ASan/UBSan), macOS Clang (arm64 native, asserts `uname -m == arm64`), and Windows MSVC.
- **Dependencies**: C standard library only; helper scripts use the Python 3 standard library only (INV-05).
- **Developer tooling**: `tools/optix_cli.py` implements the Python 3 standard-library scaffolder for layered C/C++ CMake projects. It runs through `tools/optix` or `tools/optix.cmd` without a `python` prefix, and `pyproject.toml` declares an installable `optix` console script. It is not installed with the library; `tests/check_optix_init.py` covers its command surface, and generated C, C++, and package-mode projects were built and CTest-run.
- **AI collaboration records**: `AGENTS.md` is the single entry point; `tracking/` holds task cards, `bug-log.md` and `development-log.md`; `.ai/` holds handoffs, generated indexes, `handoff-practices.md`, and the gitignored `inbox/` dropbox; `docs/development-status.md` holds the current-state snapshot. `.workbuddy/` and `.local/` are tool-local / machine-local with no project state.

## Next steps (suggested order)

1. For product changes, start with `AGENTS.md` §2, `docs/process/ai-workflow.md` §3, and `docs/development/README.md`.

## Open items

| Item | Current state | Destination |
| --- | --- | --- |
| VitePress user docs sync | Closed (TC-046): 52 removed-module pages deleted in EN+zh pairs, stale usage-guide sections and prose repaired, sidebars cleaned; local `vitepress build` green; pushed as `bda6b80` with CI run `53157139528` and Deploy Docs run `53157139501` green | `tracking/task-cards/TC-046-vitepress-docs-sync.md` |
| macOS arm64 verification | Closed: `ADR-0016` v0.3 promotes native `arm64` to "verified" — the `macOS Clang (arm64 native)` job (with the `uname -m == arm64` assertion) was observed green in CI run `53154512307` (commit `3240082`), 11/11 jobs green; `x86_64` compatibility target | `docs/adr/0016-macos-arm64-supported-target.md`, `tracking/task-cards/TC-044-macos-arm64-native-check.md`, `tracking/task-cards/TC-045-repair-master-ci.md` |
| Master CI repair (TC-045) | Closed: BUG-024 (duplicate `optix_validate_fn` typedef) and BUG-025 (53-file clang-format drift) fixed; remote CI run `53154512307` all-green (Formatting, Linux GCC/Release, Install and Consumer all recovered) | `tracking/bug-log.md`, `tracking/task-cards/TC-045-repair-master-ci.md` |
| Commit state | `master` tracks `origin/master` through `bda6b80`; the record-closeout batch is uncommitted pending explicit commit authorization | `AGENTS.md` §9 |
| Prose width | Fluid; `--optix-content-max` in `theme/custom.css` can cap it | Decision needed from the user |
| Bug ledger | BUG-001 through BUG-025 closed; BUG-024/BUG-025 fixed the CI-breaking duplicate typedef and formatting drift | `tracking/bug-log.md` |
| Historical completed work | Baseline docs, CTest baseline (20/20 post-prune), mirror experiments, abbreviation contract (TC-002/003), allocator work (TC-007/009/010), INV-01/07 fixes (BUG-020/021/022) are recorded in the append-only chronicle | `tracking/development-log.md`, `tracking/task-cards/` |
