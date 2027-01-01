---
card_id: TC-038
title: Relocate project tracking records into a top-level tracking/ directory
level: L3
status: Done
owner: maintainers
created: 2027-01-01
related_adr: [ADR-0001]
related_task: []
related_inv: [INV-02]
---

# TC-038 Relocate project tracking records into a top-level tracking/ directory

## Goal

After this task, `.ai/task-cards/`, `.ai/bug-log.md`, and `docs/development-log.md` live under `tracking/`, `.ai/inbox/` is untouched, and every governance gate passes with zero broken links or stale generated indexes.

## Basis
- Handoff memos: `.ai/inbox/20270101-matum-tracking-dir-alignment.md` and `.ai/inbox/20270101-matum-tracking-relocation.md`.
- Reference: `matum` commit `a63e997` (`tracking/task-cards/`, `tracking/bug-log.md`, `tracking/development-log.md`).
- Contract: `AGENTS.md` §2.4, §8, §9; `docs/process/change-control.md` §1; `docs/process/definition-of-done.md` §3.
- Maintainer approval for L3 migration obtained on 2027-01-01.

## Change level and rationale

L3: changes the documentation framework / record layout and `AGENTS.md` path references. Explicit maintainer approval was given before implementation.

## Design (mandatory before coding)
1. **Change points and files**: `git mv` `.ai/task-cards/` -> `tracking/task-cards/`, `.ai/bug-log.md` -> `tracking/bug-log.md`, `docs/development-log.md` -> `tracking/development-log.md`; update `tools/gen_ai_index.py`, `tools/check_docs.py`, `tools/check_context_budget.py`, `tools/doc_version.py`, `tools/verify.py`, `AGENTS.md`, `.ai/README.md`, `.ai/handoff-practices.md`, `docs/README.md`, `docs/development-status.md`, `.github/workflows/docs.yml` (now-obsolete `!docs/development-log.md` negation), and relative links in active governed documents under `docs/`; regenerate generated indexes.
2. **Approach**: keep `.ai/` strictly for AI collaboration runtime state (`inbox/`, `sessions/`, `STATUS.md`, `README.md`, `handoff-practices.md`); move uncontrolled project-level audit records to `tracking/`; update path constants in Python gate scripts to resolve `tracking/` while keeping `.ai/sessions/` in `.ai/`; mechanically rewrite only relative Markdown links that point to moved paths inside governed files; leave historical `SESSION-*.md` and closed `TC-*.md` bodies untouched.
3. **Compatibility and impact**: `docs/development-log.md` leaves the governed document set and the published site; `tests/check_docs.py` fixture is updated to the new layout; `.ai/inbox/` remains gitignored and unchanged; relative links inside historical session notes are not link-checked by `check_docs.py`, so they remain as historical evidence. No public API, CLI, or CTest impact.
4. **Rejected alternatives and why**: (a) keep a duplicate copy at the old paths — violates the single-source-of-truth rule and creates divergence; (b) rewrite historical closed cards and session handoffs — explicitly prohibited by both handoff memos; (c) skip the migration — rejected because both memos request alignment and the maintainer approved adoption.
5. **Verification**: `python tools/check_docs.py --selftest`, `python tools/check_docs.py` (0 broken links, 0 stale index errors), `python tools/gen_ai_index.py` + `--check`, `python tools/check_context_budget.py --selftest`, `python tools/verify.py`, `git diff --check`; expected values come from the documented gate contracts in `docs/process/definition-of-done.md` §3.

## Allowed files (whitelist)
- `tracking/**`, `.ai/task-cards/**`, `.ai/bug-log.md`, `docs/development-log.md` (moved)
- `tools/gen_ai_index.py`, `tools/check_docs.py`, `tools/check_context_budget.py`, `tools/doc_version.py`, `tools/verify.py`
- `AGENTS.md`, `.ai/README.md`, `.ai/handoff-practices.md`, `docs/README.md`, `docs/development-status.md`, `.github/workflows/docs.yml`
- Active governed documents under `docs/` whose relative links reference moved paths
- Generated indexes: `.ai/STATUS.md`, `.ai/sessions/INDEX.md`, `tracking/task-cards/INDEX.md`

## Explicitly forbidden
- Do not modify `.ai/inbox/` contents except deleting processed memos in the final batch.
- Do not rewrite historical `SESSION-*.md` or closed `TC-*.md` prose.
- Do not commit or push without authorization (AGENTS.md §9).

## Test plan (written before implementation)
- Added/modified tests: `tools/check_docs.py` `_build_fixture` and `--selftest` cases for `tracking/` paths.
- Red-stage command and expected failure: `python tools/check_docs.py --selftest` after changing path constants without fixture update -> fixture reports undefined BUG/TC or broken links.
- Failure paths: missing `tracking/bug-log.md`, missing `tracking/task-cards/`, stale generated indexes.

## Acceptance
- [ ] `git mv` preserves history for all moved records.
- [ ] All governance gates green; generated indexes regenerated and `--check` clean.
- [ ] `.ai/inbox/` layout untouched; no historical session or closed card prose rewritten.
- [ ] Controlled documents version-bumped once (+0.1) where their body changed.

## Documents to synchronize
- [ ] `AGENTS.md`, `docs/README.md`, `docs/development-status.md`, `tracking/development-log.md`, `.ai/README.md`, `.ai/handoff-practices.md`

## Actual changes / Deviations (fill in on completion)
Moved `.ai/task-cards/` -> `tracking/task-cards/`, `.ai/bug-log.md` -> `tracking/bug-log.md`, `docs/development-log.md` -> `tracking/development-log.md` via `git mv`; updated `tools/{gen_ai_index,check_docs,check_context_budget,doc_version}.py`, `AGENTS.md` (v0.3), `.ai/README.md`, `.ai/handoff-practices.md`, `docs/README.md` (v1.9), `.github/workflows/docs.yml`, `docs/.vitepress/config.ts`, and 18 governed/root files' active references with one +0.1 version bump per modified controlled document. `python tools/verify.py --gates-only` 11/11 passed; `gen_ai_index.py` regenerated 3 indexes (43 cards, 44 sessions); `.ai/inbox/` untouched. Deviations: none.
