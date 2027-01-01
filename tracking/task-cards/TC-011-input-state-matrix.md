---
card_id: TC-011
title: Write the three-state input matrix for every value source
level: L1
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0004]
related_task: [precision and input contract]
related_inv: [INV-01, INV-04, INV-06]
---

# TC-011 Write the three-state input matrix for every value source

## Goal

After this task, `docs/development/input-contract.md` exists as the authoritative three-state matrix (value present / no value / ambiguous) for all nine value sources — short options, long options, positionals, `--`, environment variables, config files, response files, subcommands, and lazy defaults — with the short-option row fixed to the confirmed rule and every undecided cell naming its open question instead of staying blank.

## Basis

- [ADR-0004](../../docs/adr/0004-precision-before-convenience.md) is `Accepted` and fixes the four rules this matrix must express: one reading per token; "no value" is a distinct state from "empty value"; conversion follows declared-type rules only; ambiguity is removed by explicit separators, never by inference.
- BUG-006 in [`.ai/bug-log.md`](../bug-log.md) records the measured gap: `OPTIX_NARGS_QUESTION` on an option behaves as a required argument because `src/optix_parser.c:381` and `:432` do not test for `QUESTION`, while the positional branch at `:511` does.
- Measured baseline for the short-option row, from `build/cmake-modern-debug/examples/arrays.exe`: `-tfoo` gives `"foo"`, `-tI` gives `"I"` and never parses `-I`, `-t -I inc` gives `"-I"` and swallows the option, `-t` alone reports `option requires an argument`, `-t file1.txt` takes the positional, `-t -- foo` takes `"--"`, `-I=foo` gives `"=foo"`. Long options behave the same way: `--tag file1.txt file2.txt` sets `tag` to `file1.txt` and leaves only `file2.txt` positional. `-- foo` passes `foo` as positional, but `-- -t` fails with `unexpected positional argument`, which is the same `arg[0] == '-'` heuristic on the positional path. `basic -5` reports `unknown option '-5'`.
- Defaults and environment are not "given": `src/optix_config.c` stores an environment value with `is_set` left `false`, `optix_load_config()` writes `option->default_value`, and `apply_defaults()` in `src/optix_parser.c:555` runs `optix_action_perform()`, which sets `is_set` back to `true`. A `was_given` answer therefore cannot be derived from `is_set`; it needs a flag set only when a token supplies the option.
- Response files are a real source: `optix_load_response_file()` in `src/optix_config.c:202` splices tokens into `argv` before the parse loop, gated by `fromfile_prefix_chars`.
- [`INV-01`](../../docs/development/scope.md) requires spec, implementation, and tests to describe one behavior; [`INV-04`](../../docs/development/scope.md) makes diagnostics a contract; [`INV-06`](../../docs/development/scope.md) requires a stable code per diagnostic.
- Sources enumerated by [`requirements.md`](../../docs/development/requirements.md): FR-002, FR-003, FR-008, FR-015, FR-022.

## Change level and rationale

L1: this task writes a specification page and adds index rows. It changes no code, header, exported symbol, diagnostic string, Golden output, or test registration, so the docs-only row of `AGENTS.md` §2.2 applies. The behavior it specifies is implemented by the L2 card that follows, and ADR-0004 already supplies the required decision; reserving the error-code name here creates no symbol. BUG-006 stays open until that L2 card lands.

## Design (mandatory before coding)

1. **Change points and files**: `docs/development/input-contract.md` is new and holds the state model, the nine-row matrix, the precedence order, the diagnostics table, and the open-question register. `docs/README.md` gains its governed-document row. `docs/development/README.md` gains its entry in the documents table and reading order. `.ai/task-cards/INDEX.md`, `docs/development-status.md`, `docs/development-log.md`, `.ai/sessions/SESSION-20261206-06.md`, and `.ai/sessions/INDEX.md` record the task and its outcome.

2. **Approach**: define four states before any row — `absent` (the source never supplied the option), `no value` (supplied without a value), `empty` (supplied with a zero-length value), `value` (supplied with a non-empty value) — and state that `no value` and `empty` are observably different through `optix_was_given()` plus the getters. The page records that `was_given` is backed by a dedicated `given` flag rather than `is_set`, because environment values are stored with `is_set` false and `apply_defaults()` sets it back to true; the Phase B card owns that implementation. Each matrix row then answers five columns: value source, how a value arrives, the no-value outcome, the ambiguity risk and its resolution, and the diagnostic code with its message. The short-option row is written to the confirmed rule: an option with `OPTIX_NARGS_QUESTION` must be the first option letter of its argv element (`p == argv[optind] + 1`), any preceding option letter in the same word is `OPTIX_ERROR_OPTION_NOT_STANDALONE`, the remainder of the word is its value, one leading `=` is a separator for every short option (`-t=`, `-t=v`, `-t==`), and `-t -I v` leaves `-t` without a value instead of consuming `-I`. The long-option row keeps `--tag=v` and `--tag=`, and records `--tag v` as `tag` plus positional `v`. The positional row records the `-5` heuristic as an open question with two candidate resolutions (numeric-form exception, or documented rejection of negative values). The environment and config rows state precedence against the command line, and the lazy-default row states whether a default makes `absent` observable. Rows that cannot be decided from code and tests are marked `Open` with the question, the affected entry point, and the card that will decide it — never guessed.

3. **Compatibility and impact**: no code, header, symbol, diagnostic, Golden, or test changes, so no CTest run is required. The new page is a governed document: `check_docs` counts it, requires its frontmatter and its `docs/README.md` row, and `docs/README.md` is already at 0.6 in the uncommitted TC-010 batch, so this task adds a row without a second version bump and records that in the handoff. `docs/development/README.md` moves 0.2 to 0.3. The page is English only: `development/**` is excluded from the VitePress build, so no `docs/zh-CN/` mirror is required.

4. **Rejected alternatives and why**: (a) put the matrix into `requirements.md` — rejected because requirements keeps one identifier per obligation, while a 9×5 matrix is design detail that would triple the table and blur FR identifiers; (b) extend `architecture.md` §Parse flow — rejected because that section describes module flow, not normative per-source behavior, and mixing the two makes both pages harder to keep true; (c) publish the matrix as machine-readable JSON only — rejected because the open questions and the rejected resolutions need prose that a data file cannot carry; (d) build the Phase C gate script now — rejected because a gate written before the specified behavior exists would freeze current bugs as expectations; (e) write only the short-option row and defer the rest — rejected because the remaining rows are exactly where the same ambiguity recurs, and a one-row page invites the false conclusion that other sources were reviewed.

5. **Verification**: `tests/check_docs.py`, `tests/doc_version.py --check`, `tools/check_context_budget.py`, and `tools/check_context_budget.py --boot` must pass. Matrix completeness is checked by review against this list: nine rows present; every row answers all five columns; every `absent` / `no value` / `empty` / `value` state named in the state model appears at least once with its observable API; every `Open` cell names a question plus the deciding card; the short-option row matches the confirmed rule and each of its eleven command lines matches the measured baseline in BUG-006 or the new rule. Expected values for the short-option row come from ADR-0004, BUG-006, and the `arrays.exe` measurements listed under Basis.

## Allowed files (whitelist)

- `docs/development/input-contract.md`
- `docs/README.md`
- `docs/development/README.md`
- `.ai/task-cards/TC-011-input-state-matrix.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261206-06.md`
- `.ai/sessions/INDEX.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change `src/`, `include/`, `tests/`, `examples/`, `benchmarks/`, or any Golden file.
- Do not change `docs/adr/0004-precision-before-convenience.md`; the four implementation decisions are recorded there by the Phase B card, next to the code they govern.
- Do not close BUG-006, and do not describe the `QUESTION` behavior as fixed anywhere.
- Do not add `OPTIX_ERROR_OPTION_NOT_STANDALONE` to any header or error table.
- Do not create `docs/zh-CN/development/` pages; `development/**` is not published.
- Do not resolve the `-5` positional question inside this card; record it as `Open`.
- Do not hand-edit generated output, skip gates, or commit without explicit authorization.

## Test plan (written before implementation)

- Added tests: none; this is a docs-only change, so the "Core parser" and "CLI-visible behavior" rows of `AGENTS.md` §2.2 do not apply.
- Red-stage equivalent: `python tests/check_docs.py` must fail with `docs/README.md: governed document not listed: input-contract.md` before the index row is added, proving the registration requirement is real rather than assumed.
- Green-stage command: `python tests/check_docs.py && python tests/doc_version.py --check && python tools/check_context_budget.py`.
- Failure paths reviewed by hand: a row missing the ambiguity column, an `Open` cell without a question, a short-option row that contradicts the measured `-tI` and `-I=foo` results, and a precedence claim that the code does not support.

## Acceptance

- [x] Red stage, before the index rows: `python tests/check_docs.py` exited 1 with `✗ docs/README.md: governed document not listed: input-contract.md` (34 docs / 33 ids / 159 links / 296 text files), proving the registration rule is enforced rather than assumed.
- [x] Green stage at 2026-12-06T18:50:00+08:00: `check_docs` ok (34 docs / 33 ids / 162 links / 210 refs / 4 ADRs / 32 indexed / 296 text files / 75 localized pages); `doc_version --check` 4 changed, 0 stale; `context-budget` ok with startup 9,668 / 20,000 tokens.
- [x] Matrix completeness review passes: nine rows, all five columns answered, all four states observable and named, `Q-1` to `Q-3` each name a question and a deciding card, and the short-option row matches the confirmed rule plus the measured baseline.
- [x] Nine rows present; no row silently omits a state. The `--` row records the measured `-- -t` failure instead of claiming the terminator works.
- [x] `docs/development/README.md` bumped 0.2 to 0.3 with `last_reviewed` 2026-12-06; the `docs/README.md` row was added at its existing 0.6, reason recorded under Deviations.
- [x] No code, header, test, Golden, ADR, or BUG-006 status change; `git status` shows only whitelisted paths for this task plus the pre-existing batches.
- [ ] Commit message includes type prefix and anchor; commit and push are not authorized in this turn.

## Documents to synchronize

- [x] `docs/development/input-contract.md`
- [x] `docs/README.md`
- [x] `docs/development/README.md`
- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `.ai/task-cards/INDEX.md`
- [x] `.ai/sessions/SESSION-20261206-06.md`
- [x] `.ai/sessions/INDEX.md`

## Actual changes / Deviations (fill in on completion)

- Wrote `docs/development/input-contract.md` (0.1) with the four-state model, the nine-source matrix, the precedence order, the diagnostics table, the `Q-1` to `Q-3` open register, and the implementation-status table that names BUG-006 rather than describing the `QUESTION` path as fixed.
- Added the governed-document row to `docs/README.md` and the document/reading-order rows to `docs/development/README.md` (0.2 -> 0.3).
- Deviation (design amended before implementation): the matrix grew from eight to nine rows when `optix_load_response_file()` was found at `src/optix_config.c:202`; response files were added as source 7 and the reading order, `9×5` wording and acceptance count were corrected in the card before the page was written.
- Deviation (design amended before implementation): the state model states that `was_given` must be backed by a dedicated `given` flag, not `is_set`, because environment values are stored with `is_set` false and `apply_defaults()` at `src/optix_parser.c:555` performs the store action for defaults, which sets `is_set` true. The Phase B card owns the flag.
- Version note: `docs/README.md` stays at 0.6 because it was already bumped in the uncommitted TC-010 batch; `docs/development-status.md` (1.17) and `docs/development-log.md` (1.12) append without a second bump for the same reason. This follows the rule applied to that batch instead of bumping a document twice before one commit.
- Not resolved here, recorded as Open: `Q-1` negative positionals, `Q-2` the `--` heuristic, `Q-3` config-file value versus lazy-default precedence.
