---
title: Session Handoff Protocol
doc_id: PROCESS-SESSION-HANDOFF
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Session Handoff Protocol

## 1. Why this is mandatory

AI sessions do not share context. **Code survives; rationale does not.** Without handoffs, a new session only sees code, so rejected designs are re-proposed, temporary decisions harden into constraints, and completed work is confused with pending work.

The project also has `tracking/development-log.md` (batch-level chronicle) and `docs/development-status.md` (snapshot), but neither records within-turn temporary decisions and deviations. Handoffs fill that layer.

## 2. Division of labour

| Document | Answers | Granularity | Maintenance |
| --- | --- | --- | --- |
| `.ai/sessions/SESSION-*.md` | What happened this turn, why, and where it deviated | Per turn | New file, append-only |
| `docs/development-status.md` | Where are we now, what is next | Per batch | Rewrite as a whole |
| `tracking/development-log.md` | How the project got here | Per batch | Append |
| `tracking/bug-log.md` | Defect symptom / cause / fix / lesson | Per defect | Append |

Write each fact in exactly one place: the handoff holds "this turn" detail; the log references the handoff ID instead of retelling it.

## 3. When to write

| Occasion | Requirement |
| --- | --- |
| Every AI collaboration turn ends | Mandatory |
| Context is about to switch or compress | Mandatory |
| A deviation, temporary decision, or open issue appears | Mandatory, at that moment |
| Waiting for a user decision | Mandatory; state who decides what |
| Only questions asked, no files changed | May be skipped |

Name the file `SESSION-<YYYYMMDD>-<two-digit-number>.md` in `.ai/sessions/`; it is committed.

**Timestamp format (mandatory)**: every instant uses ISO 8601 with seconds and timezone, `YYYY-MM-DDTHH:MM:SS+08:00`; a range is written `<start> ~ <end>`. Pure date fields (frontmatter `date`, card `created`) stay `YYYY-MM-DD`. Historical records are not rewritten; this rule applies only to new records.

Status values:

| Status | Meaning | Required fields |
| --- | --- | --- |
| `Complete` | All goals met, verification and doc sync done | Test evidence, doc-sync check |
| `Partial` | Clear open items or deviations, but work can continue | "Open / blocked" and "First action next turn" |
| `Blocked` | User decision or environment issue prevents progress | Blocker and who decides what |

## 4. Template

```markdown
---
session_id: SESSION-20261204-01
date: 2026-12-04
author: maintainers + AI
milestone: <stage>
related_cards: [TC-00x]
related_adr: [ADR-NNNN]
status: Complete | Partial | Blocked
---

# SESSION-20261204-01

## Time
<YYYY-MM-DDTHH:MM:SS+08:00> ~ <YYYY-MM-DDTHH:MM:SS+08:00>

## Goal of this turn
<One sentence.>

## Actual changes
| File | Change | Link |
| --- | --- | --- |
| <path> | <what changed> | ADR-NNNN / work package |

## Decisions made
- <decision>: rationale <...>; captured in ADR <...>

## Temporary decisions and deviations
- <departure from docs or undeclared workaround; "None" if empty>

## Open / blocked
- <issue, who decides, next action>

## Bug records
- <BUG-NNN plus one sentence; details in tracking/bug-log.md; "None" if empty>

## Test evidence
- Commands: <commands actually run>
- Results: <pass / fail / SKIP counts and reasons>
- Verification not run: <reason; never silently omit>

## Document synchronization
- [ ] development-status.md
- [ ] tracking/development-log.md
- [ ] Design / process documents
- [ ] Generated artifacts regenerated

## Required reading next turn
1. `AGENTS.md`
2. `.ai/sessions/<this file>`
3. <documents touched this turn>

## First action next turn
<Concrete and executable; not "continue development".>
```

## 5. Opening protocol (new session)

1. Read `AGENTS.md` (red lines and verification matrix).
2. Read `docs/development-status.md` (current state).
3. Read the newest handoff in `.ai/sessions/` via `INDEX.md`.
4. Check that the previous turn's "Test evidence" and "Document synchronization" are complete.
5. Restate: current stage, active task, open questions, known deviations.
6. Wait for confirmation before acting.

**Forbidden**: skipping the handoff, or treating the previous turn's temporary decision as an established architecture.

## 6. Retention

- **Archive, never delete**: `git rm` or physical deletion of a handoff violates `AGENTS.md` §8 ("deleting documents").
- **Archive monthly**: after a month boundary, move the prior month to `.ai/sessions/archive/<YYYY-MM>/`.
- **Index**: `.ai/sessions/INDEX.md` is the only retrieval entry (date / session / subject / location); add a row after writing a new record.
- Records with "Deviations" or "Temporary decisions" are retained permanently; archiving does not break references.
- Size: 8 KB per record (`tools/check_context_budget.py` gate). Put detail in the log and keep the handoff to conclusions and pointers.
