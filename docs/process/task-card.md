---
title: Task Card Template and Rules
doc_id: PROCESS-TASK-CARD
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: false
---

# Task Card (Task Card)

A task card is the **authorization boundary** for one implementation task: what may change, on what basis, with what design, and what counts as done. It is not a to-do list. Name it `TC-<three-digit-number>-<slug>.md`, store it in `tracking/task-cards/`, and retain it permanently.

## 1. Rules

- Green-zone actions (checks, added tests, wording, formatting) may skip a card; **yellow zone and above require a `status: Confirmed` card before implementation code** (permissions in `AGENTS.md` §4).
- The L0–L3 meanings and triggers are in [`change-control.md`](change-control.md) §1; the card records only the conclusion.
- Card states: `Draft` = design not fixed or not authorized; `Confirmed` = approved to implement; `Done` = accepted and archived; `Abandoned` = dropped, with reason and replacement card at the end.
- **"Design" is mandatory before coding**. If it cannot be filled, DoR has failed ([`definition-of-ready.md`](definition-of-ready.md) §5) and work must not start.
- One card is normally **one module plus one type of change**; split cross-module work.
- "Allowed files" is a whitelist; any crossing must be explained in the handoff.
- "Acceptance" must reference the corresponding row of the `AGENTS.md` §2.2 verification matrix; do not downgrade it.
- L2/L3 tasks require an `Accepted` ADR number; the card describes only the implementation approach and does not restate the ADR rationale.
- When generated artifacts are involved, list the generator and check script; only sources may be edited, never outputs.
- **TDD evidence is an acceptance item**: record the red-stage command and failure count, and the green-stage command and pass count. Missing evidence means the test was not written first.
- Cards touching controlled documents list the target version bumps; one task performs one `+0.1` bump per document and one commit.
- Every card records `tech_selection_sync: <path §x.y | N/A + reason>`: when an ADR is accepted in the same batch, its four-element discussion and complete positive/negative examples go into `docs/development/tech-selection.md`; on implementation close, backfill final diagnostics, boundary differences, and actual regression case paths.
- If implementation diverges from design, **fix the design first** and write a "Deviation" entry; never backfill the design to match the code.
- On close, fill "Actual changes / Deviations" and cross-check with the handoff.

## 2. Template

```markdown
---
card_id: TC-001
title: <one-sentence goal>
level: L0 | L1 | L2 | L3
status: Draft | Confirmed | Done | Abandoned
owner: maintainers
created: YYYY-MM-DD
related_adr: [ADR-NNNN]
related_task: [<work package>]
related_inv: [INV-01]
tech_selection_sync: <docs/development/tech-selection.md §x.y | N/A + reason>
---

# TC-001 <one-sentence goal>

## Goal
<Describe which command's which output changes after this task.>

## Basis
- Spec clause: `docs/01-charter.md` §x / INV-xx
- Design section: `docs/guide/internals.md` / `include/optix/<header>.h`
- ADR: <Accepted required for L2/L3>
- Plan item: `docs/plan/roadmap.md` <work package>

## Change level and rationale
<Classify per change-control.md §1 and state why.>

## Design (mandatory before coding)
1. **Change points and files**: <one sentence per file.>
2. **Approach**: <data structures / API / parsing path / ownership; which module is reused, where the new function lives.>
3. **Compatibility and impact**: <public headers, CLI contract, diagnostics, generated docs; which existing tests and Goldens are affected.>
4. **Rejected alternatives and why**: <at least one.>
5. **Verification**: <test names plus expected-value source.>

## Allowed files (whitelist)
- <path>
- <path>

## Explicitly forbidden
- <e.g. do not edit files outside the whitelist; do not hand-edit generated docs>
- <general prohibitions: AGENTS.md §8>

## Test plan (written before implementation)
- Added/modified tests: <file + case name>
- Red-stage command and expected failure: <command + case name + assertion difference>
- Failure paths: <negative cases covered by this batch>

## Acceptance
- [ ] Red stage: test written first and observed failing (command + failure count)
- [ ] Green stage: relevant tests green after implementation (command + pass count)
- [ ] Full verification per the corresponding row of AGENTS.md §2.2
- [ ] Generated artifacts regenerated and checked where applicable
- [ ] Controlled documents version-bumped once in this task
- [ ] `tech_selection_sync` satisfied (ADR acceptance same-batch write; implementation close backfill)
- [ ] Commit message includes type prefix and anchor
- [ ] No new compiler warnings

## Documents to synchronize
- [ ] `docs/development-status.md`
- [ ] `tracking/development-log.md`
- [ ] <design / spec sections, ADR index>

## Actual changes / Deviations (fill in on completion)
<Change list, red/green evidence, version bumps, differences from design and why, open issues; write "None" if empty.>
```

## 3. Relationship to handoffs

A task card records **authorization and design**; a handoff in `.ai/sessions/` records **what actually happened**. When they disagree, the handoff's "Deviations" section is the audit entry point; [`change-control.md`](change-control.md) §4 decides whether to add an ADR or revert. A handoff must name its card number; implementation code without a card (where a card is required) is an unauthorized change under `AGENTS.md` §8 item 1.
