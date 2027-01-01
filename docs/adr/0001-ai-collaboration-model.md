---
title: Adopt an AI collaboration governance skeleton
adr_id: ADR-0001
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# ADR-0001 Adopt an AI collaboration governance skeleton

## Context

The repository has a mature library, test suite, CI matrix, and VitePress user documentation, but no explicit contract for AI-assisted contributions. Without a contract, design rationale is lost between sessions, verification depth varies between contributors, and commit quality depends on individual habit. A collaboration model with task cards, handoffs, a defect ledger, document versioning, and local commit gates addresses this. The user requested the model in this turn and specified that no trace of the reference repository may remain.

## Decision

Adopt a governance skeleton consisting of `AGENTS.md`, the ten `docs/process/` documents, the `.ai/` record tree, `docs/README.md`, `docs/development-status.md`, `tracking/development-log.md`, a minimal ADR set, and three local gate scripts — written in English and adapted to this library's domain.

## Consequences

- Every future AI-assisted task has an explicit authorization boundary and verification matrix.
- Contributors must run `git config core.hooksPath .githooks` once per clone for the local gates.
- The planned baseline documents (`01-charter.md`, `03-requirements.md`, and others) are referenced but not created; work that needs them requires a new card and decision.
- Documentation changes require `+0.1` version bumps, enforceable by `tests/doc_version.py --check`.

## Alternatives considered

- **Keep the existing contributing guide only** — rejected because it describes how to build and submit a patch but not how to preserve design rationale, authorize changes, or verify consistently.
- **Copy the reference repository's documents verbatim** — rejected because its domain terms and identifiers would leak into this project and its examples would describe behavior this library does not have.
- **Add the full requirement/design baseline in this turn** — rejected by the user's chosen scope (governance skeleton only).

## Verification

- TC-001 records the change scope and whitelist.
- `tests/check_docs.py --selftest`, `tests/doc_version.py --selftest`, and `tools/check_context_budget.py --selftest` prove the gates detect each injected error class.
- Repository-wide gate runs and a CMake/CTest baseline are recorded in `.ai/sessions/SESSION-20261204-01.md`.
- A grep over new files confirms no reference-project terms remain.

## Status history

- 2026-12-04: Accepted (user request in this turn).
