---
title: Process Documents
doc_id: PROCESS-README
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: false
---

# Process Documents

This directory holds the operational rules for AI-assisted development. [`AGENTS.md`](../../AGENTS.md) is the contract summary; these documents expand it.

| Document | Answers |
| --- | --- |
| [`ai-workflow.md`](ai-workflow.md) | Task lifecycle, session startup, context loading, closing actions |
| [`task-card.md`](task-card.md) | Task card template, states, whitelist, design requirements |
| [`session-handoff.md`](session-handoff.md) | When and how to write handoffs; retention |
| [`change-control.md`](change-control.md) | L0–L3 change levels and document sync order |
| [`tdd-policy.md`](tdd-policy.md) | Test-first forms, check-script self-tests, failure handling |
| [`definition-of-ready.md`](definition-of-ready.md) | When a task may start changing code |
| [`definition-of-done.md`](definition-of-done.md) | When a task, batch, or stage is complete |
| [`notification-protocol.md`](notification-protocol.md) | When to ask, when to proceed, how to report |
| [`document-versioning.md`](document-versioning.md) | Version semantics and the commit lock |
| [`branching-strategy.md`](branching-strategy.md) | Branch model, commit granularity, push rules |

Conflict order: `AGENTS.md` first, then this directory as specified in `AGENTS.md` §1. When two process documents disagree, record a deviation and ask; do not silently reconcile them.
