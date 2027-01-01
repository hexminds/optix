---
title: AI Collaboration Workflow
doc_id: PROCESS-AI-WORKFLOW
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# AI Collaboration Workflow

> **Relationship to [`AGENTS.md`](../../AGENTS.md)**: `AGENTS.md` is the contract summary (priority, permissions, levels, red lines); this file is the operational expansion — task lifecycle, context loading, and closing actions. Conflicts resolve in favour of `AGENTS.md`; this file adds no new constraints. The verification matrix is in `AGENTS.md` §2.2 (`docs/testing.md` is planned). Completion criteria are in [`definition-of-done.md`](definition-of-done.md).

## 1. Roles and permissions

This is a maintainer-led, AI-assisted project. The permission tiers describing what AI may decide alone are in `AGENTS.md` §4; this section does not duplicate them.

## 2. Task lifecycle

```
0. Read required documents (§2.1, §3)
1. Review the newest handoff in .ai/sessions/
2. Restate the goal and affected clauses; ask about anything ambiguous
3. Classify the change as L0-L3 (change-control.md §1)
4. L2/L3: obtain an Accepted ADR first; L0/L1 may proceed directly
5. Write design -> create task card (task-card.md §2 "Design" five items);
   yellow zone and above: wait for card status: Confirmed before coding
6. Implement: failing test first for core code (tdd-policy.md), then implementation
7. Verify: AGENTS.md §2.2 matrix
8. Close: sync docs, write handoff, report test results (§5)
9. Commit only with authorization (AGENTS.md §9)
```

### 2.1 Stage zero: new session startup

At the start of every new session (especially after "continue development"), follow this order. Do not skip steps from memory. **The only document that must be read in full is [`docs/development-status.md`](../development-status.md).**

Reading tiers:

- **Read in full**: `docs/development-status.md`, the newest handoff in `.ai/sessions/` (find it through [`INDEX.md`](../../.ai/sessions/INDEX.md)).
- **Read on demand**: [`docs/README.md`](../README.md) is the document map; [`docs/plan/roadmap.md`](../plan/roadmap.md) gives the current work package; `docs/guide/internals.md` gives module ownership. Locate the section, then read only 1–3 segments.
- **Do not read in full**: `tracking/development-log.md` (append-only chronicle), VitePress build output, `build*/` trees, or any generated artifact. Use `grep` to locate, then read by line number.
- **Reading method**: check `docs/README.md` first, then use `Read` with `offset`/`limit`. A single read should not exceed 150 lines; documents over 300 lines must not be read whole.
- **Size gate**: `python tools/check_context_budget.py` limits status to 20 KB, a handoff to 8 KB, a task card to 24 KB, and `AGENTS.md` to 16 KB. Overage means the detail belongs in the log, not in a snapshot.

```sh
python tools/check_context_budget.py
python tools/check_context_budget.py --boot
```

Ten steps plus the stage-zero hard gate:

0. **Measure startup cost**: `python tools/check_context_budget.py --boot`. It estimates tokens for `AGENTS.md` + status + newest handoff; exit code 1 above 20,000. Report the number to the user before deciding whether to continue; do not silently delete documents to slim it down.
1. **Read current state**: `docs/development-status.md` — stage, latest entries, next steps, open items. Search the log for earlier history; never read it whole.
2. **Read plan scope**: the relevant work package in `docs/plan/roadmap.md`; risks in `docs/plan/risks.md`.
3. **Read technical basis (only relevant sections)**: module ownership in `docs/guide/internals.md`, API contracts in `include/optix/`, verification in `AGENTS.md` §2.2.
4. **Check workspace**: `git status` should be clean; if it is not, confirm ownership before overwriting anything; check `git log --oneline -10`.
5. **Establish a baseline**: configure and build according to `CONTRIBUTING.md`, then run the full CTest suite. Do not start a feature if the baseline is not green.
6. **Confirm scope**: ask about ambiguous requirements or API design before coding; write a plan for multi-step tasks.
7. **Develop**: follow `AGENTS.md` §2.2 and [`tdd-policy.md`](tdd-policy.md).
8. **Close**: append this batch to `tracking/development-log.md`, rewrite `docs/development-status.md`, sync design and user docs, run the full verification matrix (docs-only changes are exempt), check [`definition-of-done.md`](definition-of-done.md).
9. **Commit**: check `git diff` for unrelated changes; use a `type(scope):` message with an anchor; authorization per `AGENTS.md` §9.
10. **Report**: use the format in [`definition-of-done.md`](definition-of-done.md) §7; confirm every open issue is in the status "Open items" table and the matching log entry.

Completed batches are recorded in `tracking/development-log.md`, `docs/development-status.md`, and git history. Do not repeat them or judge them from memory.

### 2.2 Stages one to five

| Stage | Key points |
| --- | --- |
| 1. Understand | Read relevant source, docs, and tests; define expected behavior and scope |
| 2. Design | Produce the "Design" section of the card: change points, approach, compatibility, rejected alternatives, verification |
| 3. Implement | Small verifiable changes; follow existing style; no unrelated refactor; add or update tests |
| 4. Build and test | Necessary build -> relevant tests -> full suite -> analyse failures -> cross-platform where needed. Mandatory, not optional |
| 5. Check and report | No unrelated changes; docs and implementation agree; status/log updated; report honestly |

## 3. Context loading matrix

| Task type | Required reading | On demand |
| --- | --- | --- |
| Any task (starting point) | `AGENTS.md`, `docs/development-status.md`, newest handoff | `docs/README.md` |
| Parser / validator / formatter change | `AGENTS.md` §2.2–§3, relevant header in `include/optix/`, matching test | `docs/guide/internals.md` |
| Public API or CLI change | `AGENTS.md` §3, `docs/process/change-control.md` §1, related ADR | API docs under `docs/api/` |
| Docs batch | `docs/README.md`, `AGENTS.md` §2.2, `docs/process/document-versioning.md` | Target documents |
| Build / cross-platform | `CONTRIBUTING.md`, `CMakeLists.txt`, `AGENTS.md` §3 INV-07 | `.github/workflows/ci.yml` |

Limit: at most 6 documents before starting a turn; explain why if more are needed.

## 4. Locating commands (avoid full reads)

```sh
grep -nE '^## |^### ' docs/plan/roadmap.md
grep -nE '^## ' tracking/development-log.md | tail -10
grep -n 'optix_argument_set' include/optix/*.h src/*.c | head
```

Large generated files must be accessed through `grep` or check scripts, never read whole.

## 5. Closing actions

Before the end of every turn:

1. `git diff` contains no unrelated changes.
2. Run the verification required by `AGENTS.md` §2.2; report using [`definition-of-done.md`](definition-of-done.md) §7.
3. Regenerate artifacts when affected.
4. Update `docs/development-status.md` (status, next step, open items).
5. Append a batch entry to `tracking/development-log.md`.
6. Write a handoff in `.ai/sessions/` using [`session-handoff.md`](session-handoff.md).
7. Register confirmed defects in `tracking/bug-log.md`.
8. Update `docs/plan/risks.md` when a risk item is touched.

## 6. Anti-patterns (stop when seen)

- Asserting a feature exists without reading code, docs, and tests.
- Claiming completion without building and testing; fabricating test results.
- Changing expected values, deleting cases, or weakening assertions to make tests pass.
- Hand-editing generated artifacts.
- Leaving open issues only in conversation instead of status/log.
- Refactoring unrelated modules in the same change.
- Treating a default behavior as an authorized action (see [`notification-protocol.md`](notification-protocol.md) §2).
