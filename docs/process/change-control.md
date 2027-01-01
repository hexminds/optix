---
title: Change Control
doc_id: PROCESS-CHANGE-CONTROL
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Change Control

## 1. Change levels

| Level | Trigger | ADR | Confirmation |
| --- | --- | --- | --- |
| **L0** | Bug fix matching an existing definition, comment, formatting, added test, doc wording | No | None |
| **L1** | Internal implementation detail, local refactor with no contract change, reordering of planned tasks | No (task card is enough) | Task card |
| **L2** | Language-visible behavior, public API/CLI contract, new exported symbol, new runtime dependency, build-option change, verification-matrix change | **Required** | Task card + ADR |
| **L3** | `AGENTS.md` red lines, architecture invariants, project scope and non-goals, documentation framework itself | **Required** | ADR + explicit maintainer approval |

If unsure, use the higher level.

## 2. Level versus verification matrix

The change level decides "ADR and task card or not"; the verification matrix decides "which checks to run". Keep them separate:

| Change | Level | Required verification |
| --- | --- | --- |
| Doc wording, new section (no generated file) | L0/L1 | Docs-only row of `AGENTS.md` §2.2 |
| Parser / validator / formatter core code | L2 | Failing test first + module test + full CTest |
| Public header / exported API | L2 | Compile C and C++ consumers + API docs sync + full CTest |
| CLI-visible behavior, diagnostics, exit code | L2 | Success and failure Golden output + contract test + docs sync |
| CTest registration change | L1 | Update `tests/CMakeLists.txt` + full CTest |
| Configuration default / env var / config key | L2 | Default + priority test + docs + Goldens |

## 3. Document synchronization order

When one change touches several documents, update in this order so intermediate states are not mistaken for conclusions:

1. Code / data -> 2. Tests -> 3. Generated artifacts (re-generate) -> 4. Design docs -> 5. User documentation under `docs/guide|api/` -> 6. `docs/development-status.md` (snapshot) -> 7. `tracking/development-log.md` (chronicle) -> 8. `.ai/sessions/` (handoff) -> 9. ADR index (new ADRs).

Rationale: specs describe "what should be"; status and log describe "what is". Updating the former first keeps process state from being written as a conclusion.

## 4. When documents disagree

1. Stop implementation.
2. Record a deviation in the current handoff; if a task card exists, record it in the card's "Actual changes / Deviations".
3. State the two conflicting sources, the priority applied, and the suggested action (new ADR / fix document / revert code).
4. Wait for a decision. Do not pick one side and edit the other to look consistent.

## 5. When an ADR is needed but not finished

Write a `status: Proposed` ADR skeleton first (background plus one-sentence decision) and note "ADR not finalized" in the handoff. Do not use "we will add it later" as a reason to skip the record.

## 6. Rollback

- Roll back code with `revert`, never `reset --hard`.
- A version-bumped document is not downgraded because code was reverted; append a "Rolled back" note under the same ADR.
- Roll back a generated artifact by re-generating it, never by hand restoration.
