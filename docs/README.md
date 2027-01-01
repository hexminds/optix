---
title: Governance Document Index
doc_id: INDEX
version: 1.9
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Governance Document Index

> **This file is a map, not the content authority.** The authoritative location of each fact is in the "Single source of truth" column and in [`AGENTS.md`](../AGENTS.md) §6. When documents conflict, follow [`AGENTS.md`](../AGENTS.md) §1 and record a deviation — do not silently reconcile them.

This index covers the **governed documents**: the collaboration contract, process and plan records, ADRs, the current-state snapshot, and the engineering baseline in `development/`. The VitePress user documentation (`docs/index.md`, `docs/guide/`, `docs/api/`, `docs/examples/`) is published to users and is intentionally outside the governed set; `development/` is governed but excluded from publication.

## 1. Document map

| File | Content | Status | Single source of truth |
| --- | --- | --- | --- |
| [`AGENTS.md`](../AGENTS.md) | AI collaboration contract: priority, verification matrix, permissions, red lines | Accepted | No (summary; details in `process/`) |
| This file (`README.md`) | Governance document map, frontmatter convention, maintenance rules | Accepted | Yes (map) |
| [`development-status.md`](development-status.md) | Current state snapshot, next steps, open items | Accepted | Yes (current state) |
| [`tracking/development-log.md`](../tracking/development-log.md) | Append-only chronicle | Accepted | Yes (history) |
| [`process/README.md`](process/README.md) | Process document directory index | Accepted | No |
| [`process/ai-workflow.md`](process/ai-workflow.md) | Task lifecycle, context loading, closing actions | Accepted | Yes (workflow) |
| [`process/task-card.md`](process/task-card.md) | Task card template and rules | Accepted | No (template) |
| [`process/session-handoff.md`](process/session-handoff.md) | Handoff rules and template | Accepted | Yes (handoff protocol) |
| [`process/change-control.md`](process/change-control.md) | L0–L3 levels, document sync order | Accepted | Yes (change levels) |
| [`process/tdd-policy.md`](process/tdd-policy.md) | Test-first policy and failure handling | Accepted | Yes (TDD) |
| [`process/definition-of-ready.md`](process/definition-of-ready.md) | When a task may start | Accepted | Yes (DoR) |
| [`process/definition-of-done.md`](process/definition-of-done.md) | When a task is complete | Accepted | Yes (DoD) |
| [`process/notification-protocol.md`](process/notification-protocol.md) | When to ask / proceed / report | Accepted | Yes (interaction) |
| [`process/document-versioning.md`](process/document-versioning.md) | Version semantics and commit lock | Accepted | Yes (versioning) |
| [`process/branching-strategy.md`](process/branching-strategy.md) | Branch, commit, push rules | Accepted | Yes (branches) |
| [`plan/roadmap.md`](plan/roadmap.md) | Work packages and acceptance criteria | Accepted | Yes (plan) |
| [`plan/risks.md`](plan/risks.md) | Risk register | Accepted | Yes (risks) |
| [`adr/README.md`](adr/README.md) | Decision record index | Accepted | No (index) |
| [`adr/0000-template.md`](adr/0000-template.md) | ADR skeleton with required sections | Accepted | No (template) |
| [`adr/0001-ai-collaboration-model.md`](adr/0001-ai-collaboration-model.md) | Decision to adopt this governance model | Accepted | Yes (decision) |
| [`adr/0002-abbreviation-warning-policy.md`](adr/0002-abbreviation-warning-policy.md) | Correctness-first policy for abbreviated long options | Accepted | Yes (decision) |
| [`adr/0003-memory-ownership-strategy.md`](adr/0003-memory-ownership-strategy.md) | Memory ownership and allocation strategy | Accepted | Yes (decision) |
| [`adr/0004-precision-before-convenience.md`](adr/0004-precision-before-convenience.md) | Precision-first principle and its four parsing rules | Accepted | Yes (decision) |
| [`adr/0005-numeric-positional-exception.md`](adr/0005-numeric-positional-exception.md) | Numeric exception for positional values, amending ADR-0004 | Accepted | Yes (decision) |
| [`adr/0006-config-before-lazy-default.md`](adr/0006-config-before-lazy-default.md) | Rank a configuration value above a lazy default | Accepted | Yes (decision) |
| [`adr/0007-subcommand-callback-on-success.md`](adr/0007-subcommand-callback-on-success.md) | Invoke a subcommand callback only after a successful subparse | Accepted | Yes (decision) |
| [`adr/0008-reject-values-on-zero-argument-options.md`](adr/0008-reject-values-on-zero-argument-options.md) | Reject an attached value on a zero-argument option | Accepted | Yes (decision) |
| [`adr/0009-greedy-positional-continuation.md`](adr/0009-greedy-positional-continuation.md) | Let greedy positionals continue across interleaved options | Accepted | Yes (decision) |
| [`adr/0010-subcommand-first-non-option.md`](adr/0010-subcommand-first-non-option.md) | Recognize a subcommand only at the first non-option token | Accepted | Yes (decision) |
| [`adr/0011-node-npm-docs-toolchain.md`](adr/0011-node-npm-docs-toolchain.md) | Use Node.js and npm for the documentation site | Accepted | Yes (decision) |
| [`adr/0012-project-scaffolding-tool.md`](adr/0012-project-scaffolding-tool.md) | Add a project scaffolding tool | Accepted | Yes (decision) |
| [`adr/0013-complete-cpp-wrapper.md`](adr/0013-complete-cpp-wrapper.md) | Complete the C++ wrapper Group and validator surface | Accepted | Yes (decision) |
| [`adr/0014-contract-reconciliation.md`](adr/0014-contract-reconciliation.md) | Reconcile requirement claims with documented behavior | Accepted | Yes (decision) |
| [`adr/0015-core-scope-pruning.md`](adr/0015-core-scope-pruning.md) | Prune Optix to core C11 CLI parsing, i18n, and project scaffolding | Accepted | Yes (decision) |
| [`adr/0016-macos-arm64-supported-target.md`](adr/0016-macos-arm64-supported-target.md) | Include macOS arm64 (Apple Silicon) in the supported target scope | Accepted | Yes (decision) |
| [`development/README.md`](development/README.md) | Engineering documentation index | Accepted | No (index) |
| [`development/scope.md`](development/scope.md) | Mission, scope, non-goals, INV-01–08 | Accepted | Yes (scope) |
| [`development/glossary.md`](development/glossary.md) | Canonical domain terminology | Accepted | Yes (terminology) |
| [`development/requirements.md`](development/requirements.md) | FR/NFR identifiers and acceptance | Accepted | Yes (requirements) |
| [`development/tech-selection.md`](development/tech-selection.md) | Language, build, package, docs stack decisions | Accepted | Yes (selection) |
| [`development/architecture.md`](development/architecture.md) | Layering, modules, data flow, public API | Accepted | Yes (design) |
| [`development/input-contract.md`](development/input-contract.md) | Three-state contract per value source, precedence, diagnostics, open questions | Accepted | Yes (input contract) |
| [`development/traceability.md`](development/traceability.md) | Requirement → implementation → verification | Accepted | Yes (coverage) |
| [`development/security.md`](development/security.md) | Trust boundaries and threat model | Accepted | Yes (security) |
| [`development/operations.md`](development/operations.md) | Build, test, install, CI, release, constraints | Accepted | Yes (operations) |
| [`development/site-theme.md`](development/site-theme.md) | Documentation-site color tokens, light palette, derived dark palette, VitePress variable mapping | Accepted | Yes (visual theme) |

Engineering baseline documents use lowercase kebab-case names without numeric prefixes; only ADRs keep `0001-…` numbering. The earlier `[planned]` baseline placeholders are now represented by the `development/` pages above. Verification-matrix guidance previously marked as `testing.md` is covered by `operations.md` §Test and §Local environment constraints; no separate file is planned.

## 2. Reading order

1. First turn: `AGENTS.md` -> this file -> `development-status.md` -> newest handoff in `.ai/sessions/`.
2. Before a task: `process/ai-workflow.md` §3 context matrix -> the specific process document for the task type; for product work add `development/README.md` -> `scope.md` -> `requirements.md` -> `architecture.md` -> `traceability.md`.
3. Before a commit: `process/definition-of-done.md` §3 commands -> run the pre-commit gates.

## 3. Status values

| Status | Meaning |
| --- | --- |
| `Draft` | Not yet reviewed or not binding |
| `Accepted` | Binding for current work |
| `Deprecated` | Superseded; points to a replacement |

ADRs use `Proposed | Accepted | Superseded | Deprecated | Rejected`; only `Accepted` is binding.

## 4. Frontmatter convention

Every governed Markdown document begins with:

```yaml
---
title: Document title
doc_id: UPPER-CASE-IDENTIFIER
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: YYYY-MM-DD
source_of_truth: true | false
---
```

ADRs use `adr_id: ADR-NNNN` instead of `doc_id`. `version` is `x.y`; `last_reviewed` is a pure date. Instant timestamps (in handoffs and the bug ledger) use ISO 8601 with seconds and timezone, `YYYY-MM-DDTHH:MM:SS+08:00`.

`owner` names the party accountable for the document, and it is required on every governed file. This project has one maintainer group, so the value is always `maintainers`, and `tests/check_docs.py` validates only that the field is non-empty. Narrowing it to an enumeration, or splitting it per module, was considered and deliberately deferred on 2026-12-06: with a single accountable party either change would add a constraint that carries no information. Treat the constant value as a decision, not as an unfinished field.

## 5. Maintenance

- A body change requires a `+0.1` version bump in the same commit ([`process/document-versioning.md`](process/document-versioning.md)).
- Every governed document is written in English; the rule and its two exceptions are in [`../CONTRIBUTING.md`](../CONTRIBUTING.md) → "Language", summarized in [`AGENTS.md`](../AGENTS.md) §2.4.
- `docs/README.md` must list every governed document; `tests/check_docs.py` enforces this.
- Historical facts go into `tracking/development-log.md` (append-only); current facts stay in `development-status.md`.
- Local machine state is not part of this set and is gitignored: `.workbuddy/` (one tool's runtime, now a pointer only — project facts belong in `tracking/`, `.ai/` and `docs/`) and `.local/` (tool-neutral per-machine notes such as `.local/environment.md`, referenced from `AGENTS.md` §2.3).
