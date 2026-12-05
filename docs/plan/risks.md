---
title: Risk Register
doc_id: PLAN-RISKS
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: true
---

# Risk Register

A risk is an uncertain event with a consequence for delivery. Each risk has a stable `RISK-NN` identifier; a task touching a risk updates its status here ([`ai-workflow.md`](../process/ai-workflow.md) §5).

| ID | Risk | Impact | Mitigation | Status |
| --- | --- | --- | --- | --- |
| RISK-01 | Governance documents drift from implementation | Contributors follow stale rules | Version bump on every body change; commit lock; status snapshot rewritten per batch | Open — monitored |
| RISK-02 | Gate scripts produce false confidence | A broken gate looks like a passed check | `--selftest` on every gate; a new rule requires a new self-test case | Open — monitored |
| RISK-03 | Internal process docs leak into the published VitePress site | Users see internal material | VitePress `srcExclude`; docs-only gate checks exclude user docs | Mitigated |
| RISK-04 | AI sessions lose rationale across context windows | Rejected designs reappear; temporary decisions harden | Mandatory handoffs per `process/session-handoff.md`; startup protocol reads the newest one | Open — monitored |
| RISK-05 | Local environment differences make Debug and Release diverge | A change passes one configuration but fails the other | Run both configurations for code changes; record exact commands and results | Open — monitored |
