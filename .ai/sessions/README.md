# Session Handoff Records

One record per AI collaboration turn, named `SESSION-<YYYYMMDD>-<two-digit-number>.md`.

- Template and rules: `docs/process/session-handoff.md`.
- Index: `INDEX.md` (date / session / subject / location). A new session reads only the latest record.
- Records "what happened in this turn"; `docs/development-status.md` records "where we are now", `docs/development-log.md` records "how we got here".
- **Archive, never delete**: after a month boundary, move the previous month's records to `.ai/sessions/archive/<YYYY-MM>/`.
- Records containing "Deviations" or "Temporary decisions" are retained permanently; archiving does not make them unreferenceable.
- Size limit: 8 KB per record (`tools/check_context_budget.py` gate). Put detail in the log and keep the handoff to conclusions and pointers.
