---
title: Architecture Decision Record Index
doc_id: ADR-INDEX
version: 1.6
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: false
---

# Architecture Decision Records

Only ADRs with `status: Accepted` are binding. A `Proposed` ADR records a decision that has not been finalized; a `Rejected` or `Superseded` ADR is kept for history and points to its replacement.

| ADR | Title | Status | Date |
| --- | --- | --- | --- |
| [ADR-0001](0001-ai-collaboration-model.md) | Adopt an AI collaboration governance skeleton | Accepted | 2026-12-04 |
| [ADR-0002](0002-abbreviation-warning-policy.md) | Reject abbreviated long options with a non-blocking warning | Accepted | 2026-12-05 |
| [ADR-0003](0003-memory-ownership-strategy.md) | Define memory ownership and allocation strategy | Accepted | 2026-12-06 |
| [ADR-0004](0004-precision-before-convenience.md) | Make precision the first design goal | Accepted | 2026-12-06 |
| [ADR-0005](0005-numeric-positional-exception.md) | Admit a numeric exception for positional values | Accepted | 2026-12-06 |
| [ADR-0006](0006-config-before-lazy-default.md) | Rank a configuration value above a lazy default | Accepted | 2026-12-06 |
| [ADR-0007](0007-subcommand-callback-on-success.md) | Invoke a subcommand callback only after a successful subparse | Accepted | 2026-12-06 |
| [ADR-0008](0008-reject-values-on-zero-argument-options.md) | Reject an attached value on a zero-argument option | Accepted | 2026-12-06 |
| [ADR-0009](0009-greedy-positional-continuation.md) | Let greedy positionals continue across interleaved options | Accepted | 2026-12-06 |
| [ADR-0010](0010-subcommand-first-non-option.md) | Recognize a subcommand only at the first non-option token | Accepted | 2026-12-06 |
| [ADR-0011](0011-node-npm-docs-toolchain.md) | Use Node.js and npm for the documentation site | Accepted | 2026-12-06 |
| [ADR-0012](0012-project-scaffolding-tool.md) | Add a project scaffolding tool | Accepted | 2026-12-07 |
| [ADR-0013](0013-complete-cpp-wrapper.md) | Complete the C++ wrapper Group and validator surface | Accepted | 2026-12-12 |
| [ADR-0014](0014-contract-reconciliation.md) | Reconcile requirement claims with documented behavior | Accepted | 2026-12-12 |
| [ADR-0015](0015-core-scope-pruning.md) | Prune Optix to core C11 CLI parsing, i18n, and project scaffolding | Accepted | 2026-12-15 |
| [ADR-0016](0016-macos-arm64-supported-target.md) | Include macOS arm64 (Apple Silicon) in the supported target scope | Accepted | 2027-01-01 |

## Rules

- File names are `NNNN-slug.md` and `adr_id` must match the number in the file name; numbering is continuous from 0001.
- Use the [`0000-template.md`](0000-template.md) skeleton; every ADR has Context, Decision, Consequences, Alternatives, and Verification.
- New ADRs are added to this table in the same commit; `tests/check_docs.py` verifies coverage.
- L2/L3 work requires an `Accepted` ADR before implementation. Self-authorizing an ADR is prohibited (`AGENTS.md` §8).
