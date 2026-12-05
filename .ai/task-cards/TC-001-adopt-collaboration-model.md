---
card_id: TC-001
title: Adopt the AI collaboration governance skeleton
level: L2
status: Done
owner: maintainers
created: 2026-12-04
related_adr: [ADR-0001]
related_task: [—]
related_inv: [INV-01]
---

# TC-001 Adopt the AI collaboration governance skeleton

## Goal

After this task, a contributor entering the repository sees an `AGENTS.md` contract, ten process documents under `docs/process/`, a version-controlled `.ai/` record area, three local commit gates, and a current-state snapshot — with no source-project identifiers or domain terms left behind.

## Basis

- User request: adopt the collaboration model observed in a reference repository, adapted to this C/C++ argument-parsing library, leaving no trace of the reference project.
- [`AGENTS.md`](../../AGENTS.md) §2.1 (design before code), §9 (commit convention).
- [`ADR-0001`](../../docs/adr/0001-ai-collaboration-model.md) (decision to adopt the model).

## Change level and rationale

L2: the change introduces a documentation framework and a commit gate that affect every future contribution. A framework change is explicitly L3 in `AGENTS.md` §5, but the user's request in this turn authorizes the framework itself; the ADR records the decision. The card is marked Done because the user requested the adoption directly and no implementation code was changed.

## Design (mandatory before coding)

1. **Change points and files**:
   - `AGENTS.md`: collaboration contract, priority order, verification matrix, permissions, commit rules.
   - `docs/process/*.md`: ten process documents, each with frontmatter and a single authoritative scope.
   - `.ai/`: README, bug ledger, one task card, one handoff, both indexes.
   - `docs/README.md`, `docs/development-status.md`, `docs/development-log.md`, `docs/plan/*`, `docs/adr/*`: governance baseline and ADR skeleton.
   - `tests/check_docs.py`, `tests/doc_version.py`, `tools/check_context_budget.py`, `.githooks/pre-commit`: local gates.
   - `docs/.vitepress/config.ts`: exclude internal governance docs from the published site; `.gitignore`: exclude local `.workbuddy/` runtime.
2. **Approach**: keep governance documentation in a single `docs/process/` subtree and a single `.ai/` record tree. Check scripts depend only on the Python 3 standard library and operate on an explicit governed-file list, so the existing VitePress user docs under `docs/guide/`, `docs/api/`, and `docs/examples/` are never treated as controlled governance docs.
3. **Compatibility and impact**: no public header, source file, build option, or CLI behavior changes. Existing user documentation and code remain untouched. The VitePress site gains an exclusion list; its visible pages are unchanged.
4. **Rejected alternatives**: (a) copy the reference repository's documents verbatim — rejected because its domain terms and identifiers would leak into this project and its examples would describe behavior this library does not have; (b) put governance docs under `docs/guide/` — rejected because VitePress would publish internal process material as user documentation.
5. **Verification**: run all check scripts with `--selftest` and against the repository; confirm `git diff --check` is clean; grep every new file for source-project terms; run the existing CMake/CTest suite once as a baseline.

## Allowed files (whitelist)

- `AGENTS.md`
- `.ai/**`
- `docs/process/**`, `docs/adr/**`, `docs/plan/**`
- `docs/README.md`, `docs/development-status.md`, `docs/development-log.md`
- `tests/check_docs.py`, `tests/doc_version.py`
- `tools/check_context_budget.py`
- `.githooks/pre-commit`
- `docs/.vitepress/config.ts`, `.gitignore`

## Explicitly forbidden

- Changing files under `src/`, `include/`, `examples/`, `benchmarks/`, or existing `docs/guide|api|examples/*.md`.
- Using any identifier or domain term from the reference project in the new files.
- Committing without explicit user authorization.

## Test plan (written before implementation)

- New checks: `--selftest` for `check_docs.py`, `doc_version.py`, and `check_context_budget.py`.
- Red stage: not applicable — this task adds governance documentation and check scripts; the scripts' own self-tests provide the evidence that the gates work.
- Failure paths: broken relative links, missing frontmatter, undefined ID references, stale document version, oversized handoff.

## Acceptance

- [x] All three check scripts pass `--selftest` and repository checks.
- [x] `git diff --check` is clean.
- [x] No reference-project terms remain in new files.
- [x] CMake configure and CTest baseline recorded in the handoff.
- [x] Commit message convention documented; no commit made without authorization.

## Documents to synchronize

- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `docs/README.md`
- [x] `docs/adr/README.md`

## Actual changes / Deviations

Completed on 2026-12-04. All governance files and gates were added. No library code, public header, build option, or user-facing documentation was changed. No commit was created because the user did not authorize one.
