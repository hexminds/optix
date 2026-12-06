---
card_id: TC-016
title: Rank a config-file value above a lazy default
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0006]
related_task: [input contract, Q-3]
related_inv: [INV-01, INV-03]
---

# TC-016 Rank a config-file value above a lazy default

## Goal

After this task a value read by `optix_load_config()` outranks a lazy default and a declared default, and stays below the environment: the effective order is token > environment > config file > lazy default > declared default. With all four sources present the result is the environment value; with config, lazy, and declared present it is the config value; with lazy and declared it is the lazy value. A config load no longer overwrites the declared default, so help, the man page, and `--json` keep reporting the author's default. This closes open question Q-3 in `docs/development/input-contract.md` §5.

## Basis

- ADR-0006 (Accepted 2026-12-06) authorizes the rank and records the rejected alternatives.
- `docs/development/input-contract.md` §2 row 6 records that a config value is written to `option->default_value` and ranked below a lazy default; row 9 states the same; §3 states the chain as "token > environment > lazy default > config value > declared default"; §5 lists Q-3 with the deciding card still missing.
- `src/optix_parser.c:651` (`apply_defaults()`) is the only resolution point; it contains two identical three-source blocks, one over `parser->options` and one over `parser->positionals`.
- `src/optix_config.c:158-166` writes the parsed line into `opt->default_value`, which is why config inherits the declared default's rank.
- Measured 2026-12-06 with `build/probe-q3/probe.exe` (one `-o/--out`, config `out = from-config`, declared `from-declared`, lazy `from-lazy`): all three present yield `from-lazy`; without the lazy default the same setup yields `from-config`.

## Change level and rationale

L2: the change is language-visible (a value that used to win now loses) and it fixes a precedence that two user-documentation pages describe loosely, so it needs the ADR-0006 decision accepted before the card. Verification follows the "CLI-visible behaviour" and "core parser" rows of `AGENTS.md` §2.2: failing test first, module test, full Debug and Release CTest, and a documentation sync. No public header, symbol, error code, or exported struct changes.

## Design (mandatory before coding)

1. **Change points and files**: `src/optix_internal.h` adds `char *config_value;` to `struct optix_option` next to `default_value`; `src/optix_config.c` writes that slot instead of `default_value`; `src/optix_parser.c` replaces the two duplicated source chains with one static helper that reads environment, config, lazy, declared in that order; `src/optix_argument.c` frees the new slot in both loops of `optix_free()`; `tests/test_config_precedence.c` is new and registered in `tests/CMakeLists.txt` and `tests/meson.build`.

2. **Approach**: one slot, one helper.

   ```
   static const char *unset_value(struct optix_option *opt, const optix_value *val)
   ```

   returns `val->string_value` when the environment already recorded one, then `opt->config_value`, then the result of `opt->lazy_default_fn(opt->lazy_default_data)` when a function is set, then `opt->default_value`. `apply_defaults()` keeps its two loops and its `!val || !val->is_set` guard, and calls the helper instead of repeating the chain. `optix_load_config()` frees `opt->config_value` and stores the new copy there, so repeated loads stay last-wins and the declared default is never destroyed. `optix_option_set_default()` is untouched and keeps meaning "the author's declared default". Ownership stays with the parser allocator, matching every other owned string on the option.

3. **Compatibility and impact**: no header under `include/` changes and `struct optix_option` is internal, so no ABI or source-compatibility effect for consumers. Behaviour changes for a parser that loads a config file and also sets a lazy default on the same destination (config now wins) and for a parser that loads a config file and reads the declared default through `--json`, the man page, or help (the declared default is now reported instead of the config value). `tests/test_config.c` loads config without a lazy default and asserts the config value, which still holds; `tests/test_lazy.c` sets no config, so its four cases are unaffected. `docs/guide/advanced.md:246` loads a config file in a larger example but declares no lazy default.

4. **Rejected alternatives and why**: (a) reorder `lazy_default_fn` below `default_value` — rejected, it kills lazy defaults whenever a static default exists and still cannot separate config from declared; (b) keep the order and document it — rejected, the operator's persisted value would stay weaker than a computed fallback; (c) diagnose config-plus-lazy as a conflict — rejected, the combination is ordinary and erroring would break working setups; (d) write both slots — rejected, it destroys the declared default reported by help, man page, and JSON.

5. **Verification**: `tests/test_config_precedence.c` with eleven cases — environment plus config plus lazy plus declared yields the environment value; config plus lazy plus declared yields config; config plus declared without a lazy default yields config; lazy plus declared yields lazy; declared alone yields declared; a token overrides the environment value; two loads with different files yield the last file's value; a config key matching no destination changes nothing; a config key spelling a positional destination leaves that positional's lazy default in place (config keys match options only); the JSON schema still reports the declared default after a config load; and a counting allocator shows every allocation freed after `optix_free()`, which covers the new slot's ownership. Expected values come from ADR-0006, `docs/development/input-contract.md` §2 rows 5, 6, 9 and §3, and the probe measurement above. Full Debug and Release CTest follow.

## Allowed files (whitelist)

- `src/optix_internal.h`
- `src/optix_config.c`
- `src/optix_parser.c`
- `src/optix_argument.c`
- `tests/test_config_precedence.c`
- `tests/CMakeLists.txt`
- `tests/meson.build`
- `docs/development/input-contract.md`
- `docs/api/config.md`
- `docs/api/lazy.md`
- `docs/zh-CN/api/config.md`
- `docs/zh-CN/api/lazy.md`
- `docs/guide/config-files.md`
- `docs/guide/lazy.md`
- `docs/zh-CN/guide/config-files.md`
- `docs/zh-CN/guide/lazy.md`
- `docs/development/traceability.md`
- `docs/README.md`
- `docs/adr/0006-config-before-lazy-default.md`
- `docs/adr/README.md`
- `CHANGELOG.md`
- `.ai/task-cards/TC-016-config-precedence.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261206-12.md`
- `.ai/sessions/INDEX.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change how a token or an environment variable is recorded, and do not let any default set the given flag.
- Do not touch the optional-argument rules (TC-012), the terminator (TC-013), the numeric positional rule (TC-014), or subcommand value transfer (TC-010).
- Do not add a public setter for the config slot; config values arrive only through `optix_load_config()`.
- Do not weaken or rewrite existing tests; if one encodes the old rank, stop and record it as a design deviation.
- Do not edit generated site output by hand; regenerate it.
- Do not commit or push without explicit authorization.

## Test plan (written before implementation)

- Added tests: `tests/test_config_precedence.c` with the eleven cases in Design item 5.
- Red-stage command and expected failure: `ctest --test-dir build/cmake-modern-debug -R '^test_config_precedence$' --output-on-failure`; against the current tree the config-over-lazy case, the environment-over-config case (expected to pass), the token-over-environment case (expected to pass) and the declared-default-after-load case must fail exactly where the old chain ranks config as a declared default.
- Failure paths: config plus lazy, config plus declared, two sequential loads, a key with no matching destination, and a positional that shares a spelling with a config key.

## Acceptance

- [x] Red stage at 2026-12-06T20:23:00+08:00: the first ten cases ran against the unchanged tree; 7 passed and 3 failed — `test_config_outranks_lazy`, `test_second_config_wins` (both expected `from-config`, received `from-lazy`) and `test_json_schema_keeps_declared_default` (the schema reported `from-config` because the load had overwritten `default_value`).
- [x] Green stage at 2026-12-06T20:25:00+08:00: 11/11 pass, including the counting-allocator case; Debug CTest 32/32 and Release CTest 32/32.
- [x] CLI/JSON row: `build/probe-q3/probe.exe` rebuilt against the new library prints `out=from-config` in both scenarios with and without a lazy default; the JSON schema case keeps `from-declared` and never shows `from-config`.
- [x] Controlled documents bumped once (`input-contract.md` 0.4 to 0.5, `traceability.md` 0.7 to 0.8, `docs/README.md` 0.8 to 0.9, snapshot 1.22 to 1.23, chronicle 1.22 to 1.23, ADR index 0.5 to 0.6); Q-3 recorded as resolved in §5 and §6.
- [x] Commit message includes type prefix and anchor; committed as `7e87aa9` (27 files, 668 insertions, 58 deletions) and pushed to `origin/master`.
- [x] No new compiler warnings: only the pre-existing vendored-cmocka C4819 code-page notices appear, and both build trees keep `OPTIX_WERROR=ON`.

## Documents to synchronize

- [x] `docs/development/input-contract.md` (§2 rows 6 and 9, §3, §5 Q-3, §6 status table)
- [x] `docs/api/config.md`, `docs/api/lazy.md` and both `zh-CN` mirrors
- [x] `docs/guide/config-files.md`, `docs/guide/lazy.md` and both `zh-CN` mirrors
- [x] `docs/development/traceability.md` (FR-015 and FR-022 cite the new test)
- [x] `docs/adr/README.md`, `docs/README.md`, `CHANGELOG.md`
- [x] `docs/development-status.md`, `docs/development-log.md`
- [x] `.ai/task-cards/INDEX.md`, `.ai/sessions/`

## Actual changes / Deviations (fill in on completion)

- `src/optix_internal.h`: `struct optix_option` gained `char *config_value` beside `default_value`; the struct is defined only here, so no public header, ABI or symbol changed.
- `src/optix_config.c`: the matching loop in `optix_load_config()` now frees and replaces `config_value`, leaving the declared default intact and keeping last-file-wins for repeated loads.
- `src/optix_parser.c`: `apply_defaults()` keeps its two loops and its `!val || !val->is_set` guard, and both call the new `unset_value(opt, val)` helper, which reads environment, config, lazy, declared in that order. The duplicated three-source blocks are gone.
- `src/optix_argument.c`: both loops of `optix_free()` release `config_value`.
- `tests/test_config_precedence.c` (new, eleven cases) is registered in `tests/CMakeLists.txt` and `tests/meson.build`.
- Deviation (test-only, no behaviour change): the ownership case first used the internal `optix_new_with_allocator()`, which has no declaration in scope for a test that includes only `<optix/optix.h>`; the compiler assumed an `int` return, the pointer was truncated, and cmocka reported exception 11. Rewritten to `optix_set_default_allocator()`, matching `tests/test_memory.c`, and the balance assertion passes.
- Design fix, not a backfill: the whitelist gained `docs/README.md`. `check_docs` rejected the batch because the new ADR was a governed document absent from the document map; the map is the authoritative index, so it had to be updated in the same change.
- Not resolved: the Meson target is registered but unexecuted because Meson is not installed here; the local ASan tree has no test targets, so sanitizer coverage stays CI-only.
