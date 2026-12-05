# `.ai/` — AI Collaboration Runtime Records

This directory is **version-controlled** collaboration history, not a cache. Do not add it to `.gitignore`.

| Path | Purpose | Lifetime |
| --- | --- | --- |
| `task-cards/` | One task card per implementation task (created before work, archived when done) | Retained permanently for audit |
| `sessions/` | Session handoff records (written at the end of every AI collaboration turn or context switch) | Last 30 days plus the last handoff of every stage |
| `bug-log.md` | Bug ledger (symptom / root cause / fix / verification / lesson), this repository's code only | Append-only, retained permanently |

## Why these files are committed

The largest source of drift in AI-assisted development is not code, it is **lost context**: a new session does not know why a design was chosen, which decisions were temporary, and which constraints are hard. Task cards and handoffs keep rationale under review and under diff alongside the code.

## Rules

- File names: task cards `TC-<three-digit-number>-<slug>.md`; handoffs `SESSION-<YYYYMMDD>-<two-digit-number>.md`.
- Templates: `docs/process/task-card.md` and `docs/process/session-handoff.md`.
- A card's "Allowed files" list is a whitelist; AI contributors must not cross it.
- A handoff must contain: actual changes, open issues, required reading next turn, and deviations (if any).
- Division of labour with `docs/`: `development-status.md` answers "where are we now", `development-log.md` answers "how did we get here", this directory answers "what happened in this specific turn".

## Relationship with `.workbuddy/` and `.local/`

Two directory trees are gitignored local state and must not be changed back to tracked:

- **`.workbuddy/`** — the local runtime of one AI tool. Since 2026-12-05 it holds no project facts: the dated memory logs were promoted into this directory and `docs/`, then deleted, and a single pointer file tells future sessions to write here instead. Never reintroduce a parallel state store there.
- **`.local/`** — per-machine notes that any agent may read, currently `.local/environment.md` (toolchain paths and shell initialisation). The path is deliberately tool-neutral and is referenced from `AGENTS.md` §2.3 so a contributor using a different assistant still finds it.

Conclusions with lasting value belong here (process and decisions) or in `docs/` (environment constraints and current state), with machine-specific values stripped. Cross-repository inbox items are deleted once handled.

## History

This directory was introduced on 2026-12-04 when the collaboration model was adopted. Earlier work is recorded in git history; it is not migrated or rewritten.
