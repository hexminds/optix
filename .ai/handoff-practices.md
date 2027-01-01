# Cross-Repository Handoff Practices

> Local collaboration convention for the Hexminds native stack (`tatum`, `matum`, `atalanta`, `optix`).
> Cross-repo memos live in `.ai/inbox/` (gitignored except `.gitkeep`), while uncontrolled
> project tracking records live in `tracking/` (`task-cards/`, `bug-log.md`, `development-log.md`).

## Structure of a Handoff Memo

Use five sections:

1. **Facts**: owner decisions or verified cross-repo state.
2. **Basis**: concrete files, branches, or commits behind the request.
3. **Request**: ordered, actionable items scoped to this repository.
4. **Acceptance**: verifiable exit criteria (commands, files, branch state).
5. **Reply**: where to record completion before deleting the memo.

## Lifecycle

- Incoming memos are placed in `.ai/inbox/YYYY-MM-DD-<slug>.md`.
- Once processed, record completion in the task card (`tracking/task-cards/`) and session handoff
  under `.ai/sessions/`, regenerate indexes with `python tools/gen_ai_index.py`, and remove the memo.
- Never leave durable state only inside `.ai/inbox/` because it is not tracked in Git.
