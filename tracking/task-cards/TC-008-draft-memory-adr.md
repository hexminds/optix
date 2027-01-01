---
card_id: TC-008
title: Draft the memory ownership and allocation strategy ADR
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0003]
related_task: [allocation review]
related_inv: [INV-03, INV-04, INV-05]
---

# TC-008 Draft the memory ownership and allocation strategy ADR

## Goal

Record a complete, reviewable ADR for the remaining allocation work before any of it is implemented, and mark it `Proposed` until the user explicitly accepts it.

## Basis

- The user selected "write the memory ADR" after TC-007 was pushed, so no implementation may depend on an unaccepted decision.
- `AGENTS.md` §8 forbids marking an ADR `Accepted` without authorization; `docs/process/change-control.md` §5 requires a `Proposed` record when an ADR is needed but not finalized.
- Measured evidence: parser construction 32 allocs / 3,472 bytes; post-TC-007 parse 8 / 764 bytes; response-file parse 16 / 994 bytes. Remaining hot spots are array growth, subcommand deep copies, and raw `malloc` in `optix_levenshtein_distance()`.

## Change level and rationale

L2: the ADR defines a future public API addition (an arena adapter) and ownership semantics. This task only writes governed documents; the card and a `Proposed` ADR are required before implementation cards can be opened.

## Design (mandatory before coding)

1. **Change points and files**: `docs/adr/0003-memory-ownership-strategy.md` is the new decision record; `docs/adr/README.md` and `docs/README.md` index it; `docs/development-status.md`, `docs/development-log.md` and the newest session handoff record the proposal state; this card and `.ai/task-cards/INDEX.md` make the work discoverable.
2. **Approach**: follow `docs/adr/0000-template.md` with Context, Decision, Consequences, Alternatives, Verification and Status history. The decision keeps `optix_allocator` unchanged, adds an opt-in arena adapter, transfers subcommand values when allocators match, and removes raw heap use from internal helpers. No source, header, test or build file is touched in this task.
3. **Compatibility and impact**: no public header, diagnostic text, behavior or generated artifact changes now. The index gains a `Proposed` row; only `Accepted` ADRs are binding, so this record cannot authorize code yet. Both user-guide locales and API docs are listed as future consequences, not changed here.
4. **Rejected alternatives and why**: (a) mark the ADR `Accepted` in this turn — prohibited without explicit authorization; (b) add a `realloc` callback to `optix_allocator` — public ABI break; (c) borrow `argv` strings — changes result lifetime; (d) make the arena the default — changes ownership for every caller.
5. **Verification**: `tests/check_docs.py` must verify ADR coverage and links, `tests/doc_version.py --check` must report no stale document, and `tools/check_context_budget.py` plus its self-test must stay green. Expected values come from the governed-document rules, not from ad hoc inspection.

## Allowed files (whitelist)

- `docs/adr/0003-memory-ownership-strategy.md`
- `docs/adr/README.md`
- `docs/README.md`
- `docs/development-status.md`
- `docs/development-log.md`
- `.ai/sessions/SESSION-20261206-01.md`
- `.ai/task-cards/TC-008-draft-memory-adr.md`
- `.ai/task-cards/INDEX.md`

## Explicitly forbidden

- Do not change library code, public headers, tests or build definitions.
- Do not mark ADR-0003 `Accepted` without explicit authorization.
- Do not weaken any governance gate or skip the handoff.
- Do not commit without explicit authorization.

## Test plan (written before implementation)

- Governance gates only: `check_docs.py`, `doc_version.py --check`, `check_context_budget.py` and all three self-tests. No CTest is required because no code changed.

## Acceptance

- [x] ADR-0003 contains all six template sections and stays `Proposed`.
- [x] The ADR index and governed document map list ADR-0003; all gate checks pass (`check_docs` 32 docs / 155 links / 156 refs / 3 ADRs, `doc_version --check` 0 stale, `check_context_budget` and all three self-tests green).
- [x] Status 1.10 -> 1.11, chronicle 1.5 -> 1.6, handoff and card index record the proposal.
- [x] No implementation code was written.
- [x] Commit message includes type prefix and anchor: `673a400` pushed to `origin/master`.

## Documents to synchronize

- [x] `docs/adr/README.md`
- [x] `docs/README.md`
- [x] `docs/development-status.md`
- [x] `docs/development-log.md`
- [x] `.ai/sessions/SESSION-20261206-01.md`
- [x] `.ai/task-cards/INDEX.md`

## Actual changes / Deviations (fill in on completion)

- Drafted `docs/adr/0003-memory-ownership-strategy.md` as `Proposed`; the decision keeps `optix_allocator` unchanged, adds an opt-in arena adapter, transfers subcommand values on matching allocators, and routes internal helpers through the resolved allocator or stack storage.
- Indexed the ADR in both `docs/adr/README.md` and the governed document map `docs/README.md`.
- The first gate run reported undefined `TC-009`/`TC-010` references and a missing document-map row. Future cards were described without reserved IDs, the ADR was added to `docs/README.md`, and `docs/README.md` was added to the card whitelist. No gate was bypassed.
- The user explicitly accepted ADR-0003 at 2026-12-06T01:47:38+08:00; its status, both indexes, the snapshot, chronicle and handoff were updated. The batch was committed as `673a400` and pushed after explicit authorization; the card is `Done`.
