# Task Cards

One file per task card, named `TC-<three-digit-number>-<slug>.md`. Numbers are continuous and never reused. Cards are retained permanently.

- Template and rules: `docs/process/task-card.md`.
- Yellow-zone and above work requires a `status: Confirmed` card before implementation; the "Design" section is mandatory before coding (`AGENTS.md` §2.1).
- "Allowed files" is a whitelist; any crossing must be explained in the handoff record.
- On completion, fill in "Actual changes / Deviations" and cross-check with the handoff record; every handoff must name its card number.
- Cards generally follow the work packages in `docs/plan/roadmap.md`; a batch of related tests or one capability may be combined into a single card.

The mechanism was adopted on 2026-12-04 together with the collaboration model; the first card is `TC-001-adopt-collaboration-model.md`. Earlier work is recorded in git history and is not back-filled with cards.
