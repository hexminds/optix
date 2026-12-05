---
title: Roadmap
doc_id: PLAN-ROADMAP
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: true
---

# Roadmap

This file defines work packages and acceptance criteria. A task card must name the work package it belongs to; a stage is complete only when that package's criteria have measured evidence ([`definition-of-done.md`](../process/definition-of-done.md) §4).

## Work packages

| Package | Scope | Acceptance | Status |
| --- | --- | --- | --- |
| G1 — Governance skeleton | Contract, process docs, `.ai/` records, gates, status/log, ADR skeleton | All gate self-tests pass; repository checks pass; no source-project terms in new files; handoff records measured results | Complete (2026-12-04) |
| G2 — Baseline documents | `docs/development/` semantic pages (scope, glossary, requirements, tech-selection, architecture, traceability, security, operations), `docs/README.md`, `CHANGELOG.md` | Each page contains real project facts; `check_docs.py` covers `docs/development/**`; all gates green | Complete (2026-12-04) |
| P1 — Product work (placeholder) | Future library features and fixes, each with its own card | Per `AGENTS.md` §2.2 verification matrix | Not started |

## Rules

- A package's scope or acceptance criteria changes only with a task card and, for L2/L3, an ADR.
- Do not mark a package complete on the basis of intent; use measured results in [`development-status.md`](../development-status.md) and the matching log entry.
- Package names are stable; renaming one requires a `+0.1` bump of this document and of every card that references it.
