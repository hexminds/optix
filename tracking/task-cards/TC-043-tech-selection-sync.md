---
card_id: TC-043
title: Synchronize Accepted ADRs with the technology selection document via a gate
level: L2
status: Done
owner: maintainers
created: 2027-01-01
related_adr: [ADR-0001, ADR-0016]
related_task: []
related_inv: [INV-01, INV-02]
---

# TC-043 Synchronize Accepted ADRs with the technology selection document via a gate

## Goal

After this task, `docs/development/tech-selection.md` states the four-element + full positive/negative code-example writing principle and contains a complete example entry; the ADR template, task card template, and `AGENTS.md` delivery checklist require same-batch ADR-to-selection synchronization; `tools/check_docs.py` enforces the rule on newly Accepted technical ADRs with negative self-tests.

## Basis
- Handoff memo: `.ai/inbox/MATUM-20270101-tech-selection-adr-sync.md`; reference `matum` `be32236` / `a3e3a9e`.
- Contract: `AGENTS.md` §2.1, §2.2; `docs/process/change-control.md` §3; `docs/process/task-card.md`; `docs/process/definition-of-done.md`.

## Change level and rationale

L2: adds a verification gate and documentation synchronization requirement; scoped so existing Accepted ADRs are not retroactively invalidated (the rule applies to ADRs declaring `tech_selection:` in frontmatter, as mandated by the template, with `N/A: <reason>` exemption; historical ADRs without the field are grandfathered).

## Design (mandatory before coding)
1. **Change points and files**: `docs/development/tech-selection.md` gains the writing-principles section and a complete four-element example with at least two full fenced code blocks; `docs/adr/0000-template.md` gains a `Technology selection sync` field; `docs/process/task-card.md` gains a mandatory `Technology selection sync: <path §x.y | N/A + reason>` field and checklist item; `AGENTS.md` §2 step 8 adds the same-batch write and implementation-close backfill rule; `tools/check_docs.py` gains `check_tech_selection_sync()` plus `--selftest` negative cases; `tools/check_context_budget.py` rules if needed for any document size.
2. **Approach**: in `check_docs.py`, derive the set of gated ADRs from the `tech_selection:` frontmatter field (the template field) and check that `docs/development/tech-selection.md` contains an explicit link to each such ADR, the four required element labels (`Background and problem`, `Alternatives compared`, `Decision and trade-offs`, `Complete positive and negative examples`), and at least two complete fenced code blocks in the linked section; allow explicit `N/A: <reason>` for pure license/governance ADRs. Historical ADRs without the field are grandfathered so routine link maintenance does not create retroactive failures. Add dedicated positive and negative selftest cases for the new gate.
3. **Compatibility and impact**: only newly Accepted ADRs are gated so the 15 existing ADRs (and `ADR-0016`, which is explicitly `N/A: platform scope only, no new technology choice` in its frontmatter/link) do not fail retroactively; all governed docs stay English-only; no code or CTest impact.
4. **Rejected alternatives and why**: (a) gate all 15 historical ADRs — rejected because it would require rewriting historical decisions outside this handoff's scope; (b) enforce via a separate script — rejected because `tools/verify.py` and the pre-commit hook already run `check_docs.py --selftest` + `check_docs.py`, so integrating there gives immediate coverage without a new hook.
5. **Verification**: `python tools/check_docs.py --selftest` includes negative cases for missing selection section, missing four elements, and fewer than two fenced code blocks; `python tools/verify.py` green. Expected values come from the handoff memo §1 and §4.

## Allowed files (whitelist)
- `docs/development/tech-selection.md`, `docs/adr/0000-template.md`, `docs/adr/0016-macos-arm64-supported-target.md`, `docs/process/task-card.md`, `AGENTS.md`, `tools/check_docs.py`
- `docs/development-status.md`, `tracking/development-log.md`

## Explicitly forbidden
- Do not rewrite historical ADRs or weaken existing `check_docs.py` checks.
- Do not add CJK prose to governed English documents.

## Test plan (written before implementation)
- Added/modified tests: `tools/check_docs.py` `_selftest` cases `missing tech-selection section`, `missing four elements`, `fewer than two code blocks`, `N/A exemption`.
- Red-stage command and expected failure: `python tools/check_docs.py --selftest` after adding the gate function without selftest cases -> new negative cases fail to be detected.
- Failure paths: missing section heading, missing code blocks, unexempted new technical ADR.

## Acceptance
- [ ] Writing principles, complete example (four elements + >=2 fenced code blocks), and `N/A` exemption documented.
- [ ] ADR template, task card template, and `AGENTS.md` checklist updated.
- [ ] `check_docs.py --selftest` covers negative cases; `python tools/verify.py` green.

## Documents to synchronize
- [ ] `docs/development/tech-selection.md`, `docs/adr/0000-template.md`, `docs/process/task-card.md`, `AGENTS.md`, `docs/development-status.md`, `tracking/development-log.md`

## Actual changes / Deviations (fill in on completion)
Added the four-element + complete positive/negative code-example principle and a full Python 3 stdlib governance-gates example (two complete fenced code blocks) to `docs/development/tech-selection.md` (v0.4); updated `docs/adr/0000-template.md`, `docs/process/task-card.md` (v0.2), `docs/process/definition-of-done.md` (v0.3), and `AGENTS.md` §2 step 8; added `check_tech_selection_sync()` to `tools/check_docs.py` with 3 negative selftest cases and `N/A` exemption. `check_docs.py --selftest` 15 injected error classes; `verify.py --gates-only` 11/11 passed. Deviation (design fixed before completion): the gate was changed from `last_reviewed >= 2027-01-01` to presence of the `tech_selection:` frontmatter field because routine path-relinking version bumps on historical ADRs created false positives; `check_docs.py`, `tech-selection.md`, and this card were updated together.
