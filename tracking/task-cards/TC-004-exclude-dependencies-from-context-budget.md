---
card_id: TC-004
title: Exclude dependency and build trees from the context-size gate
level: L0
status: Done
owner: maintainers
created: 2026-12-05
related_adr: []
related_task: [governance tooling]
related_inv: [INV-05]
---

# TC-004 Exclude dependency and build trees from the context-size gate

## Goal

`python tools/check_context_budget.py` measures only first-party governed context. Files under installed dependency or generated build trees must not fail the pre-commit gate.

## Basis

- Spec clause: `docs/process/session-handoff.md` → "Size: 8 KB per record" and `docs/process/definition-of-done.md` §3 (the full gate must pass before commit).
- Defect evidence: the TC-003 commit attempt was rejected by `.githooks/pre-commit` because `docs/node_modules/*/README.md` (six files, 39.8–68.3 KB) were measured as if they were `docs/README.md`.
- Design section: `tools/check_context_budget.py` → `measure()` and `selftest()`.

## Change level and rationale

L0: a bug fix matching an existing definition. The gate is intended to size the repository's own startup context; third-party package documentation is data, not governed context. No public API, CLI flag, or verification matrix change.

## Design (mandatory before coding)

1. **Change points and files**: `tools/check_context_budget.py` filters discovered paths in `measure()` and adds one `selftest()` fixture under `docs/node_modules/`. This card, its index entry, the handoff split and the governed snapshots record the repair.
2. **Approach**: keep the five existing `RULES` and the rglob behavior that allows archived sessions/cards to be measured. Reject a discovered path when any relative parent part is `node_modules`, `.git`, `build`, `dist`, `vendor`, or `.vitepress`. `--boot` and `estimate_tokens()` stay unchanged because they already read explicit first-party files.
3. **Compatibility and impact**: the gate's printed file counts may decrease; no threshold is relaxed and no first-party file is skipped. `check_docs.py` already applies the same dependency-tree exclusion. Existing self-tests and the three boot checks must remain green; no C, C++ or user-doc change is involved.
4. **Rejected alternatives and why**: (a) hard-code only `docs/node_modules` — silently breaks again for nested dependencies; (b) raise the document-map cap above 68 KB — hides genuine snapshot bloat and changes a governed threshold; (c) remove the full gate from `.githooks/pre-commit` — weakens DoD §3 and is forbidden by AGENTS.md §9.
5. **Verification**: add a selftest fixture with an oversized `docs/node_modules/dep/README.md` while the real `docs/README.md` is small; the new assertion must fail before the fix and pass after it. Then run `python tools/check_context_budget.py --selftest`, the full check, `--boot`, and the other two gate self-tests. Expected values come from the documented purpose of the gate, not from implementation output.

## Allowed files (whitelist)

- `tools/check_context_budget.py`
- `.ai/task-cards/TC-004-exclude-dependencies-from-context-budget.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261205-01.md`
- `.ai/sessions/SESSION-20261205-02.md`
- `.ai/sessions/INDEX.md`
- `docs/development-status.md`
- `docs/development-log.md`

## Explicitly forbidden

- Do not change any file outside the whitelist.
- Do not relax a size cap or bypass the pre-commit hook.
- Do not delete a handoff; split it so all text remains reachable.
- Do not commit without explicit authorization.

## Test plan (written before implementation)

- Added tests: one `selftest()` case using a 200-byte `docs/node_modules/dep/README.md` against a 100-byte cap.
- Red command: `python tools/check_context_budget.py --selftest`; expected failure is the new dependency-exclusion assertion.
- Green command: the same command, followed by the full gate, `--boot` and the other two self-tests.

## Acceptance

- [x] Red stage: `python tools/check_context_budget.py --selftest` reported `dependency README should be excluded from the document map`, exit 1.
- [x] Green stage: the same selftest reported `selftest: ok (small / oversized / archived / new)`.
- [x] Full context-budget check, `--boot`, and both other gate self-tests pass; document map now measures 4 first-party files, largest 7.2 KB.
- [x] No cap changed and no first-party file excluded.
- [x] Commit message includes type prefix and anchor: `cfa7f9a` `fix(build): TC-004 exclude dependencies from context budget`.

## Documents to synchronize

- [x] `.ai/sessions/SESSION-20261205-02.md`
- [x] `.ai/sessions/INDEX.md`
- [x] `docs/development-status.md`
- [x] `docs/development-log.md`

## Actual changes / Deviations (fill in on completion)

- `tools/check_context_budget.py`: added `EXCLUDED_PARTS` and `is_first_party()`, filtered discovered paths in `measure()`, and added the oversized dependency-README selftest. All five caps are unchanged.
- `SESSION-20261205-01.md` was split into `SESSION-20261205-02.md`; both follow-ups were moved verbatim, so no handoff text was deleted. Startup estimate fell from ~9,495 to ~8,400 tokens.
- Deviations: none. The first TC-003 commit attempt was rejected by this gate; the gate was repaired rather than bypassed.
