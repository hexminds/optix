---
title: <Decision title>
adr_id: ADR-XXXX
version: 0.1
status: Proposed
owner: maintainers
last_reviewed: YYYY-MM-DD
source_of_truth: false
tech_selection: <docs/development/tech-selection.md §x.y | N/A: <reason>>
---

# ADR-XXXX <Decision title>

## Context

<What is the situation, and what forces are in play? Name the constraints and the documents involved.>

## Decision

<One sentence stating the decision in the active voice.>

## Consequences

- <What becomes easier or harder after this decision.>
- <Which documents or contracts must be updated.>

## Alternatives considered

- <Alternative 1> — <why rejected>
- <Alternative 2> — <why rejected>

## Verification

<How we will know the decision was implemented: card number, test names, gate scripts.>

## Technology selection sync

- When this ADR moves to `Accepted`, write its background, alternatives, trade-offs, and complete positive/negative code examples into `docs/development/tech-selection.md` in the same batch (or set `tech_selection: N/A: <reason>` for pure license/governance decisions).
- On implementation close, backfill final diagnostic text, boundary differences, and actual regression case paths.

## Status history

- YYYY-MM-DD: Proposed
