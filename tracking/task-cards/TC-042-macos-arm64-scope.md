---
card_id: TC-042
title: Align platform scope documents with ADR-0016 macOS arm64 decision
level: L2
status: Done
owner: maintainers
created: 2027-01-01
related_adr: [ADR-0016]
related_task: []
related_inv: [INV-01, INV-07]
---

# TC-042 Align platform scope documents with ADR-0016 macOS arm64 decision

## Goal

After this task, `docs/development/scope.md`, `docs/development/requirements.md` (NFR-002), `docs/development/operations.md`, and `README.md` §Supported Platforms state the macOS `arm64` / `x86_64` status distinction from `ADR-0016` without claiming native `arm64` verification that has not been performed.

## Basis
- Handoff memo: `.ai/inbox/MATUM-20270101-adr-macos-arm64-support.md`; reference `matum` ADR-0054 v0.3.
- ADR: `ADR-0016` (`Accepted`, maintainer approval 2027-01-01).
- Contract: `AGENTS.md` §1, `docs/development/scope.md` INV-01 / INV-07.

## Change level and rationale

L2: platform scope and acceptance-evidence wording; `ADR-0016` was accepted first as required by `docs/process/change-control.md` §1.

## Design (mandatory before coding)
1. **Change points and files**: `docs/adr/README.md` registers `ADR-0016`; `docs/development/scope.md` adds the arm64 scope note under Mission / In scope; `docs/development/requirements.md` NFR-002 replaces the unqualified "7-job CI matrix" evidence with the actual macOS `macos-latest` job and explicit pending native arm64 verification; `docs/development/operations.md` clarifies the CI matrix platform/architecture coverage; `README.md` §Supported Platforms marks macOS `aarch64` as "In scope (Apple Silicon); native CI verification pending" rather than a plain "Yes".
2. **Approach**: edit only the platform-scope sentences; keep NFR-002's behavioral requirement intact; make status words explicit and consistent across all four places; bump each controlled document version by +0.1 once.
3. **Compatibility and impact**: no code, header, diagnostic, or build change; `docs/development-status.md` "Open items" records native arm64 verification as pending; `README.zh-Hans.md` mirrors only the concise entry, so no bilingual page parity impact.
4. **Rejected alternatives and why**: (a) leave NFR-002 as-is — rejected because it violates INV-01 by implying native aarch64 verification; (b) mark macOS arm64 as "Yes" in `README.md` — rejected for the same reason and explicitly prohibited by the handoff memo §3.2.
5. **Verification**: `python tools/verify.py` (ADR index coverage, reference checks, version bumps), `git grep -n "arm64\|aarch64\|Apple Silicon"` across the four documents confirms the delivered/pending distinction; expected values come from `ADR-0016` §Decision and §Verification.

## Allowed files (whitelist)
- `docs/adr/0016-macos-arm64-supported-target.md`
- `docs/adr/README.md`, `docs/development/scope.md`, `docs/development/requirements.md`, `docs/development/operations.md`, `README.md`, `docs/development-status.md`, `tracking/development-log.md`

## Explicitly forbidden
- Do not claim native arm64 CI verification or add a new CI matrix job in this card.
- Do not alter INV-07 or other INV statements.

## Test plan (written before implementation)
- Added/modified tests: governance gate `check_docs.py` ADR index/ref checks and `doc_version.py --check`.
- Red-stage command and expected failure: `python tools/check_docs.py` before updating `docs/adr/README.md` -> `docs/adr/README.md: index missing ADR-0016`.
- Failure paths: stale unqualified platform claims, missing version bumps.

## Acceptance
- [ ] `ADR-0016` Accepted and indexed; all four platform statements agree.
- [ ] `python tools/verify.py` green; native arm64 verification recorded as an open item.

## Documents to synchronize
- [ ] `docs/adr/README.md`, `docs/development/scope.md`, `docs/development/requirements.md`, `docs/development/operations.md`, `README.md`, `docs/development-status.md`, `tracking/development-log.md`

## Actual changes / Deviations (fill in on completion)
Added `docs/adr/0016-macos-arm64-supported-target.md` as `Accepted` with explicit maintainer approval and `tech_selection: N/A: platform scope only, no new technology choice`; registered it in `docs/adr/README.md` (v1.6); aligned `docs/development/scope.md` (v0.5), `requirements.md` (v0.7) NFR-002, `operations.md` (v0.6), `README.md` §Supported Platforms, and `docs/development-status.md`. Red stage `check_docs.py` reported `index missing ADR-0016` before the index update; final `verify.py --gates-only` 11/11 passed. Deviations: none; native `arm64` verification remains an open item per ADR-0016.
