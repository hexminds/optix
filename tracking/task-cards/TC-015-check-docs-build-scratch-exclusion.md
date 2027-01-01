---
card_id: TC-015
title: Exclude VitePress build scratch from the language gate
level: L1
status: Done
owner: maintainers
created: 2026-12-06
related_adr: []
related_task: [documentation framework robustness]
related_inv: []
---

# TC-015 Exclude VitePress build scratch from the language gate

## Goal

After this task, an interrupted `npx vitepress build` cannot fail `python tests/check_docs.py`. Today the build leaves `docs/.vitepress/.temp/`, which holds per-page JS modules generated from the zh-CN sources; the language gate reads them as repository prose and reports roughly ninety `non-English text` errors while the text-file count jumps from 308 to 421. After this task the gate skips that directory by name, so the scan result no longer depends on whether the last build finished.

## Basis

- `.ai/bug-log.md` BUG-008 (opened 2026-12-06T19:53:00+08:00) records the symptom, the trigger, the root cause and the note that "a gate change needs one [card]".
- `tests/check_docs.py:90` declares `SKIP_DIRS`, a set of **directory names** consulted in two places: `text_files()` filters `dirnames` with it at `tests/check_docs.py:108`, and `skipped_path()` tests every path segment against it at `tests/check_docs.py:157`.
- The set already carries the sibling build outputs `dist`, `cache`, `build`, `builddir`, `out` and `node_modules`, but not `.temp`.
- `user_pages()` is unaffected: it already skips any first segment beginning with `.` at `tests/check_docs.py:167`, which is why only `text_files()` was polluted.
- Measured 2026-12-06T19:53:00+08:00: with `docs/.vitepress/.temp` present, `check_docs` reported 421 text files and ninety `non-English text` errors; after the directory was moved aside it reported 308 text files and `ok`.

## Change level and rationale

L1: a scanner-internal exclusion with no contract change. It does not alter which documents are governed, which checks run, or any version gate, so `change-control.md` §1 requires a task card and no ADR. The verification-matrix row for "documentation framework" still applies: reproduce the failure first, then prove the fix, then run all three gates.

## Design (mandatory before coding)

1. **Change points and files**: `tests/check_docs.py` gains one entry in `SKIP_DIRS`. No other source file changes. Records change in `.ai/bug-log.md` (BUG-008 → closed), `.ai/task-cards/TC-015-*.md`, `.ai/task-cards/INDEX.md`, the chronicle and the handoff; `docs/development-status.md`'s bug-ledger row is rewritten in place because the snapshot has 242 bytes of headroom.

2. **Approach**: add `".temp"` to `SKIP_DIRS`, matching the existing style of name-only entries. Because both consumers match by segment, one entry covers `text_files()` and `skipped_path()`. VitePress scratch does not need a path predicate: `.temp` appears only at `docs/.vitepress/.temp` in this repository, and the repo has no other directory of that name.

3. **Compatibility and impact**: the governed document set is unchanged, so `doc_version` and the index check are untouched. Text-file and localized-page counts return to their clean values (308 and 75). Nothing is weakened: a real governed source file named `.temp` would still be checked, because the exclusion is a directory, and adding such a directory is not a thing the repository does. The gate's own `--selftest` must still pass, since it injects errors through temporary roots.

4. **Rejected alternatives and why**: (a) skip `.vitepress` wholesale — rejected because that also hides `theme/`, `config.ts` and `custom.css` source from the language gate, trading one blind spot for a bigger one; (b) make `SKIP_DIRS` a prefix list and add `.vitepress/.temp` — rejected as a mechanism change for a one-line problem, and inconsistent with the existing name-based entries; (c) delete `.temp` before every gate run — rejected because it makes correctness depend on remembering a cleanup step, which is exactly the failure mode BUG-008 describes; (d) check only files known to the index — rejected, it would stop the gate from catching stray prose anywhere in the tree.

5. **Verification**: create `docs/.vitepress/.temp/probe-zh.md` containing CJK text and run `python tests/check_docs.py`. Red stage: the run must fail with a `non-English text` error naming that path and report 309 text files. Green stage after the change: the same run reports `ok` and 308 text files with the probe still in place. Then remove the probe and run the three gates plus `--selftest`. Expected values come from the BUG-008 measurement above.

## Allowed files (whitelist)

- `tests/check_docs.py`
- `.ai/task-cards/TC-015-check-docs-build-scratch-exclusion.md`
- `.ai/task-cards/INDEX.md`
- `.ai/bug-log.md`
- `docs/development-status.md`
- `docs/development-log.md`
- `.ai/sessions/SESSION-20261206-11.md`
- `.ai/sessions/INDEX.md`

## Explicitly forbidden

- Editing `docs/.vitepress/**` sources, the theme, or the VitePress configuration.
- Adding `.vitepress` to `SKIP_DIRS` or changing the matching mechanism from names to prefixes.
- Touching `docs/process/**`, `docs/adr/**` or `AGENTS.md`; this card changes a script, not a rule.
- AGENTS.md §8 prohibitions, in particular weakening assertions or fabricating test evidence.

## Test plan (written before implementation)

- Added/modified tests: none in `tests/`; the evidence is the real gate run plus its `--selftest`, which covers frontmatter, id, link and reference classes.
- Red-stage command and expected failure: `python tests/check_docs.py` with the probe present → exit non-zero, one `non-English text` error for `docs/.vitepress/.temp/probe-zh.md`, text-file count 309.
- Failure paths: the probe must be CJK-only so the language rule, not a frontmatter rule, is what fails; the probe lives under a git-ignored directory so the work tree stays clean.
- Green-stage command and expected pass: same command after adding `.temp` → `ok`, 308 text files; then `python tests/check_docs.py --selftest`, `python tests/doc_version.py --check`, `python tools/check_context_budget.py`.

## Acceptance

- [x] Red stage recorded with the probe in place: exit 1, `non-English text (19 CJK characters)` naming `docs/.vitepress/.temp/probe-zh.md`, 310 text files (308 baseline plus this card plus the probe; the planned 309 assumed the probe would be the only addition, which was wrong).
- [x] Green stage recorded with the probe still in place: `ok`, 309 text files.
- [x] Probe removed; work tree clean apart from the intended changes.
- [x] `check_docs --selftest` passes all 12 injected error classes; `doc_version --check` reports 0 stale; the context budget is ok.
- [x] BUG-008 closed in `.ai/bug-log.md` with the fix and the verification line.
- [x] Chronicled; card and index status set to `Done`.

## Documents to synchronize

- `.ai/bug-log.md`
- `.ai/task-cards/INDEX.md`
- `docs/development-status.md` (bug-ledger row, equal-length rewrite)
- `docs/development-log.md`
- `.ai/sessions/SESSION-20261206-11.md` and `.ai/sessions/INDEX.md`

## Actual changes / Deviations (fill in on completion)

- `tests/check_docs.py`: one line added to `SKIP_DIRS` — `".temp"`, between `".local"` and `"build"`. Nothing else in the script changed: the matching mechanism stays name-based, `user_pages()` is untouched, and the governed set is unaffected.
- Line references after the edit: `SKIP_DIRS` now spans lines 90–102; `text_files()` prunes `dirnames` at line 109; `skipped_path()` tests segments at line 158. The card's Basis cites the pre-edit numbers 108 and 157.
- Deviation (count, not behavior): the test plan predicted 309 text files at the red stage, but the measured value was 310, because this card is itself a new English text file in the tree. The green stage therefore reports 309, which matches the plan's green figure only by coincidence — it is "308 baseline plus this card". Both numbers are recorded as measured.
- No source, header, CMake, Meson or generated file touched; no warning risk, since only a string literal was added to a set literal.

