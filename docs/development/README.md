---
title: Engineering Documentation Index
doc_id: DEV-INDEX
version: 0.3
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: false
---

# Engineering Documentation Index

This directory contains optix's internal engineering baseline. These pages are **not published** to the VitePress site: `docs/.vitepress/config.ts` excludes `development/**`. User-facing material lives in [`docs/index.md`](../index.md), [`guide/`](../guide/overview.md), [`api/`](../api/overview.md), and [`examples/`](../examples/index.md). The governance map for all controlled documents is [`docs/README.md`](../README.md).

## Documents

| Document | Role | Single source of truth |
| --- | --- | --- |
| [`scope.md`](scope.md) | Mission, in-scope / out-of-scope, invariants INV-01–08 | Yes (scope and invariants) |
| [`glossary.md`](glossary.md) | Canonical definitions of domain terms | Yes (terminology) |
| [`requirements.md`](requirements.md) | FR/NFR identifiers and acceptance criteria | Yes (requirements) |
| [`tech-selection.md`](tech-selection.md) | Language, build, package, and documentation stack decisions | Yes (selection rationale) |
| [`architecture.md`](architecture.md) | Layering, module ownership, data flow, public API surface | Yes (design) |
| [`input-contract.md`](input-contract.md) | State model, value-source matrix, precedence, and open questions per input path | Yes (input contract) |
| [`traceability.md`](traceability.md) | FR/NFR → implementation → verification matrix | Yes (coverage) |
| [`security.md`](security.md) | Trust boundaries, threat model, mitigations | Yes (security posture) |
| [`operations.md`](operations.md) | Build, test, install, CI, release, and local constraints | Yes (operations) |
| [`site-theme.md`](site-theme.md) | Documentation-site color tokens, light and dark palettes, VitePress variable mapping | Yes (visual theme) |

## Reading order

1. [`scope.md`](scope.md) — what the project is and is not.
2. [`glossary.md`](glossary.md) — what the words mean.
3. [`requirements.md`](requirements.md) — what behavior is required.
4. [`architecture.md`](architecture.md) — how the code is organized to deliver it.
5. [`input-contract.md`](input-contract.md) — how each value source maps onto the four states.
6. [`traceability.md`](traceability.md) — where each requirement is implemented and verified.

[`security.md`](security.md) and [`operations.md`](operations.md) are reference pages read on demand.

## Maintenance

- Each page states its scope, current facts, limits, and fact sources; do not add placeholder sections.
- Facts come from installed headers (`include/optix/`), implementation (`src/`), tests (`tests/`), and CI (`.github/workflows/`). When code and prose disagree, the code plus its tests are the evidence and the document must be corrected.
- These pages are governed by `tests/check_docs.py`; a new page must have frontmatter, a unique `doc_id`, and an entry in [`docs/README.md`](../README.md).
