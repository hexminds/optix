---
title: Notification and Interaction Protocol
doc_id: PROC-NOTIFY
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Notification and Interaction Protocol

> This file defines **when AI should interrupt the user, when to proceed alone, and how to report**. Two goals: decision points are never missed, and process noise does not interrupt.

## 1. Three tiers

| Tier | Trigger | Handling |
| --- | --- | --- |
| **Blocking (A)** | Insufficient information to decide the goal; two spec sources conflict; verification environment unavailable with no workaround; L3 authorization needed | Ask immediately with 2–4 clickable options and their consequences; stop guessing |
| **Confirm (B)** | Direction choice before starting; commit/push/delete or other irreversible action; change touches files outside task scope; relaxing a test or skipping verification | Ask **before** the action; do nothing until confirmed |
| **Inform (C)** | A stage completed; an unrelated but harmless issue found; a routine expected command was run | Collect into the stage report; do not interrupt for each item |

Decision order: ask "if I guess wrong here, is the cost irreversible?" If yes, tier A. If no, ask "does this cross a boundary?" If yes, tier B. Otherwise tier C.

## 2. Hard prohibitions

1. **A stated default is not authorization.** Saying "I will proceed with X by default" and then doing it is an unauthorized boundary-crossing action. Wait for an explicit choice or an explicit "go with the default". If a choice card is not answered, stop and restate the options in text — do not treat silence as consent.
2. **Do not swallow a decision with "later".** Anything needing user judgement is either asked in this turn or written into `docs/development-status.md` "Open items"; it must not live only in conversation.
3. **Do not report progress repeatedly in a long task.** No mid-task chatter; only at stage boundaries and exceptions.
4. **Do not fabricate execution results.** Do not write "should pass" for commands not run or "basically passed" for failed commands.

## 3. Question format

- Options must be **clickable cards**, not "1/2/3, reply with a number".
- Each option states what it does and its consequence; no empty labels like "Recommended plan A".
- Put the recommended option first with a concrete reason, without hiding the real trade-off.
- Multi-select must be stated explicitly; mutually exclusive options must not be in one multi-select.
- Give enough known information first so the user only has to judge, not research.

## 4. Report format

Use [`definition-of-done.md`](definition-of-done.md) §7: changes / scope / added tests / commands / results / open issues. Additional requirements:

- Write measured numbers (`215/215`, `3726 checks`), not "passed".
- Every open issue must have an owner: named file or next turn.
- Deviations get their own paragraph with the reason; do not bury them in prose.
- State explicitly when an action was not performed (no commit, no push), so the user does not assume it was.

## 5. Silent-execution range

The following are tier C and need no per-item confirmation, but must be listed in the report:

- Reading files, running read-only checks, creating temporary build directories.
- Running tests and gate scripts.
- Writing temporary scripts and logs under `temp/`.
- Updating `docs/development-status.md`, `tracking/development-log.md`, and `.ai/sessions/*` — these are mandatory closing actions of `AGENTS.md`, not scope-crossing changes.

## 6. Exception handling

| Situation | Action |
| --- | --- |
| Gate script itself errors (not a content problem) | Decide environment vs script defect; record environment issues in `tracking/bug-log.md`; fix script defects |
| Build environment unavailable | Report the exact error and workarounds tried; never treat "environment problem" as "test passed" |
| A larger design problem is found | Tier A; do not fix it in this batch (`AGENTS.md` §8 item 9) |
| User instruction conflicts with a doc | Name the two sources and ask the user to decide; do not silently reconcile them |
