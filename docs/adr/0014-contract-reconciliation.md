---
title: Reconcile requirement claims with documented behavior
adr_id: ADR-0014
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2026-12-12
source_of_truth: false
---

# ADR-0014 Reconcile requirement claims with documented behavior

## Context

INV-01 requires the specification, the implementation and the tests to describe
the same behavior. Four cases currently disagree:

1. `docs/api/actions.md:20-21` says `OPTIX_HELP` means "Print help and exit"
   and `OPTIX_VERSION` means "Print version and exit". In the implementation,
   `action_help()` returns 1 without printing (`src/optix_action.c:408-413`),
   `action_version()` prints and returns 2 (`src/optix_action.c:415-422`), and
   the parser treats both values as "continue with the next token"
   (`src/optix_parser.c:439-443`, `464-468`).
2. `optix_format_usage()` always emits `usage: <prog> ...` and never reads
   `parser->usage` (`src/optix_format.c:71-82`), so a string set through
   `optix_set_usage()` cannot change the output.
3. `optix_register_type()` stores a handler in a global table
   (`src/optix_plugin.c:15-46`), but no parser path invokes
   `optix_type_parse_fn`; the symbol appears only in `optix_plugin.c`.
4. `docs/development/traceability.md:43` cites `examples/cpp_basic.cpp` as
   FR-025 evidence, but that example includes only `<optix/optix.h>` and uses
   the C API (`examples/cpp_basic.cpp:16`).

`docs/guide/usage-guide.md:1440-1442` already records the first three gaps as
current limitations, while `docs/development/requirements.md` and the
traceability matrix still mark the affected requirements as covered. The
priority order in `AGENTS.md` section 1 places requirements above code, so the
disagreement cannot be resolved by editing one side silently
(`AGENTS.md` section 10).

The project is at 0.1.0 and ADR-0004 makes precision the first design goal:
a capability that does not work should be described as absent, not implied.

## Decision

Narrow FR-005, FR-010 and FR-020 to the behavior that exists and is documented
in `docs/guide/usage-guide.md` section 30, record each remaining gap as a gap in
the traceability matrix, and treat implementation of those gaps as separate
future cards. Correct the FR-025 evidence to `tests/test_cpp.cpp` and the C++
wrapper delivered by TC-033.

## Consequences

- Requirements, traceability, API reference and tests agree; no runtime
  behavior changes.
- The three gaps remain open but become explicit, bounded and discoverable
  from the API pages that describe the affected features.
- Characterization tests freeze the current behavior deliberately. A future
  implementation card must update the tests and the contract together, which
  is the intended INV-01 workflow.
- Requirement identifiers stay stable, so existing links and cards remain
  valid.
- If the maintainer prefers implementation, this ADR is rejected and one card
  per gap is opened instead; the documentation change in TC-034 does not
  proceed.

## Alternatives considered

- Implement all four gaps in one card - spans the action, parser, formatter,
  plugin and C++ modules, and violates "one card is one module plus one type of
  change". Rejected.
- Edit the code to match the requirement text without an ADR - this is an L2
  behavior change with no design. Rejected.
- Delete the "Current limitations" section - it is the only accurate statement
  today and removing it would hide the gap. Rejected.
- Leave traceability as `Covered` - violates INV-01 and the acceptance rule in
  `docs/development/requirements.md:62-63`. Rejected.

## Verification

TC-034 implements the decision. It updates `requirements.md`,
`traceability.md`, the English and zh-CN pages for actions, plugin and format,
and adds characterization cases to `tests/test_format.c`. The decision is
implemented when `tests/check_docs.py` and `tests/doc_version.py --check`
pass, Debug and Release CTest pass, and the VitePress build succeeds. This ADR
must be `Accepted` by the maintainer before TC-034 moves to `Confirmed`.

## Status history

- 2026-12-07: Proposed
- 2026-12-12: Accepted
