---
title: Branching and Commit Strategy
doc_id: PROC-BRANCH
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: true
---

# Branching and Commit Strategy

> This file defines the branch model, commit granularity, and push rules. The commit-message format is authoritative in [`AGENTS.md`](../../AGENTS.md) §9; this file adds branch-level conventions.

## 1. Current situation

- The repository has not been initialized yet; the initial branch will be `master` when it is created.
- CI runs on pushes and pull requests to `master` (`.github/workflows/ci.yml`, `docs.yml`).
- Pushing to a remote requires explicit user authorization in that turn.

These are descriptions of the current state, not ideals.

## 2. Default workflow

```
dev ──●──●──●──●──>   one batch of changes = one (or two) commits
```

- Work locally on the current branch by default; do not create feature branches for ordinary work.
- After a batch, verify per [`definition-of-done.md`](definition-of-done.md) §3 and commit.
- If a commit hash needs to be recorded in docs, make a separate `docs(...)` commit; do not amend history.

## 3. When to open a branch

| Situation | Branch | Note |
| --- | --- | --- |
| Exploratory approach that may be discarded | `exp/<topic>` | Conclusion goes into an ADR before deleting the branch |
| Comparing two implementations | `exp/<topic>-<variant>` | Record the comparison before deletion |
| User-requested isolated large refactor | `feat/<topic>` | Must be fully green before merging back |

Names use kebab-case without personal prefixes. Delete branches after merging to avoid stale branches.

## 4. Commit rules

- **Format**: `<type>(<scope>): <anchor> <description>`, blank line, then bullets.
- `type` is one of `feat | fix | perf | refactor | test | docs | build | ci | chore | style | revert`.
- The anchor (`TC-x` / `ADR-x` / `INV-xx` / version change) is mandatory for traceability.
- One batch per commit; unrelated fixes get their own commit, not mixed in.
- The pre-commit hook runs docs gates automatically; a red hook means fix content, never `--no-verify`.

## 5. Push and remote

- **Pushing requires explicit user authorization for that turn** (`AGENTS.md` §8).
- Before pushing, show `git log --oneline origin/<branch>..<branch>` so the user can see the scale.
- Never force-push to a branch others may reference; never force-push `master`.
- Creating, renaming, or deleting remote repositories also requires approval.

## 6. Rollback

| Goal | Do | Do not |
| --- | --- | --- |
| Undo uncommitted changes | `git restore <file>` after confirming ownership | `git checkout -- .` over user changes |
| Undo a committed but unpushed change | A new reverting commit | `reset --hard` |
| Undo a pushed change | New commit plus explanation | `push --force` |
| Inspect an old state | `git switch --detach <sha>` | Commit directly on detached HEAD |

## 7. Relationship to change levels

L2/L3 changes need an `Accepted` ADR, but the ADR follows the same branch and commit rules: commit the ADR first (`docs(adr): ...`), then the implementation, so the decision can be traced independently.
