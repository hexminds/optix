---
title: Definition of Ready (DoR)
doc_id: PROC-DOR
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Definition of Ready (DoR)

> This file answers one question: **when may a task start changing code.** It pairs with [`definition-of-done.md`](definition-of-done.md): DoR prevents starting with insufficient information, DoD prevents closing with insufficient verification.

## 1. Why DoR is needed

Most rework in this project does not come from wrong code but from **no shared idea of what "done" looks like** at start. For example, "add a new option type" can mean adding an enum value, adding conversion logic, adding a validator, documenting it in `docs/api/`, or all of these. Aligning after implementation is expensive.

## 2. Six readiness conditions

All six must hold; if any fails, fill the gap or tell the user.

| # | Condition | Test | If not met |
| --- | --- | --- | --- |
| 1 | Goal is decidable | One sentence says which command's which output changes | Ask the user; do not guess |
| 2 | Scope has a boundary | Can list what this task will **not** do | Narrow scope or split the card |
| 3 | Basis is checkable | Can point to a spec clause, ADR, or existing file path | Read first, then ask; do not rely on memory |
| 4 | Verification is fixed | Can name the test case, check script, or external reference | Add a test plan before starting |
| 5 | Authorization level is fixed | Classified L0–L3 by [`change-control.md`](change-control.md) §1 | L2/L3: obtain authorization first |
| 6 | Context is loaded | Required documents per [`ai-workflow.md`](ai-workflow.md) §3 are read | Keep reading; do not infer |

Item 1 is the most often skipped and the most expensive. "Make `--verbose` accept a count up to 3" is decidable; "improve the parser" is not.

## 3. Additional criteria by task type

| Task type | Additional prerequisites |
| --- | --- |
| Core parser / validator | A currently failing case with actual vs expected output |
| Public API addition | A consumer snippet that fails to compile or link today |
| CLI behavior | Expected stdout, stderr, and exit code before implementation |
| Generator / check script | Current artifact diff (non-empty) and check-script exit-code contract |
| Docs only | Which gate judges it (`check_docs.py` / `doc_version.py` / `check_context_budget.py`) |

## 4. Four ways to look ready without being ready

1. **A name with no contract.** Knowing the option name but not its accepted values, default, error behavior, or interaction with other options.
2. **A contract with no compatibility decision.** Changing an existing default without saying which users and Goldens are affected.
3. **An implementation with no Golden.** Using the implementation's own output as the expected value (`tdd-policy.md` §6).
4. **Scope containing "also".** "Also fix the help formatter" makes scope undecidable; split it into its own card or a Non-goal.

## 5. Relationship to task cards

The six conditions are exactly what the "Basis" and "Verification" columns of [`task-card.md`](task-card.md) require. If those columns cannot be filled, DoR has failed. Cards are created in `tracking/task-cards/` before implementation and never deleted.

## 6. Exception

An exploratory change the user explicitly asks to "try and see" may skip conditions 2 and 4, but the handoff must state "exploratory, unverified" and the work must not be committed to `master` without separate authorization (see [`branching-strategy.md`](branching-strategy.md) §3).
