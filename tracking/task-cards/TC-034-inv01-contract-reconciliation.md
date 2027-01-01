---
card_id: TC-034
title: Reconcile requirement claims with documented behavior for help, usage, custom types and the C++ evidence
level: L2
status: Done
owner: maintainers
created: 2026-12-07
related_adr: [ADR-0014]
related_task: [INV-01 reconciliation]
related_inv: [INV-01, INV-03]
---

# TC-034 Reconcile requirement claims with documented behavior

## Goal

After this task, each requirement in the affected set states only behavior that
is implemented and verified, and every remaining gap is recorded as a gap with
a follow-up card instead of being marked `Covered`. No runtime behavior
changes. The deliverable is a consistent specification, traceability matrix,
API reference and characterization tests.

Affected set:

- FR-005 (HELP and VERSION actions).
- FR-010 (help, usage and version output).
- FR-020 (custom value type registration).
- FR-025 (C++20 RAII wrapper, acceptance evidence).

## Prerequisite (blocker)

ADR-0014 must be written and reach `status: Accepted` before this card moves to
`Confirmed`. For each gap the ADR decides one of two directions:

1. Narrow the requirement to the documented current behavior.
2. Keep the requirement and open a separate implementation card.

The recommended direction is (1) for FR-005, FR-010 and FR-020, and (2) only
for FR-025, whose behavior is delivered by TC-033. Under `AGENTS.md` section 10
this decision belongs to the maintainer; this card does not pick a side by
itself.

## Basis

- INV-01: specification, implementation and tests describe the same behavior
  consistently.
- Measured on 2026-12-07:
  - `docs/api/actions.md:20-21` says `OPTIX_HELP` means "Print help and exit"
    and `OPTIX_VERSION` means "Print version and exit". In the implementation,
    `action_help()` returns 1 without printing (`src/optix_action.c:408-413`),
    `action_version()` prints and returns 2 (`src/optix_action.c:415-422`), and
    the parser treats both return values as "continue with the next token"
    (`src/optix_parser.c:439-443`, `464-468`). `docs/guide/usage-guide.md:1440`
    already states the current limitation.
  - `optix_format_usage()` always emits `usage: <prog> ...` and never reads
    `parser->usage` (`src/optix_format.c:71-82`), so a string set through
    `optix_set_usage()` cannot change the output.
    `docs/guide/usage-guide.md:1441` states the current limitation.
  - `optix_register_type()` stores a handler in a global table
    (`src/optix_plugin.c:15-46`), but no parser path invokes
    `optix_type_parse_fn`; the symbol appears only in `optix_plugin.c`.
    `docs/guide/usage-guide.md:1442` states that handlers are not dispatched.
    `docs/api/plugin.md` describes the registry without that limitation.
  - FR-025 evidence in `docs/development/traceability.md:43` cites
    `examples/cpp_basic.cpp`, which includes only `<optix/optix.h>` and never
    uses the C++ wrapper (`examples/cpp_basic.cpp:16`).
- `docs/development/requirements.md:62-63` already requires a gap to be stated
  rather than claimed as coverage when no dedicated test exists.

## Change level and rationale

L2. The change edits the governed requirement text and its acceptance
evidence, and the user-facing API reference. Runtime behavior does not change,
but the specification and the documented contract do, so an accepted ADR is
required.

## Design (mandatory before coding)

1. **Change points and files**:
   - `docs/development/requirements.md`: keep the FR identifiers stable and
     narrow the expectation column for FR-005, FR-010 and FR-020 to the
     behavior that exists today; point FR-025 at `tests/test_cpp.cpp` and, once
     TC-033 is complete, at a C++ wrapper example instead of the C-only
     `examples/cpp_basic.cpp`.
   - `docs/development/traceability.md`: replace `Covered` with
     `Covered (manual formatter)`, `Gap: automatic action` and
     `Gap: dispatch`; correct the FR-025 evidence cell. Every gap names the
     follow-up requirement or card that would close it.
   - `docs/api/actions.md` and `docs/zh-CN/api/actions.md`: align the
     `OPTIX_HELP` and `OPTIX_VERSION` rows with the real contract and link to
     guide section 30.
   - `docs/api/plugin.md` and `docs/zh-CN/api/plugin.md`: state that
     registration stores a handler for later use, but parsing does not invoke
     it in 0.1.0.
   - `docs/api/format.md` and `docs/zh-CN/api/format.md`: state that a usage
     string set with `optix_set_usage()` is not yet used by the formatter.
   - `docs/guide/usage-guide.md` and its zh-CN mirror: add the section 30 link
     where the affected features are introduced; the limitation text itself
     stays unchanged.
   - `tests/test_format.c`: add characterization cases using the existing
     `capture_output()` pattern (`tests/test_format.c:23-60`) for the HELP and
     VERSION actions, plus a case showing that a custom usage string is not
     used by `optix_print_usage()`.
   - On completion: `docs/development-status.md`, `docs/development-log.md`,
     `.ai/sessions/`, `.ai/task-cards/INDEX.md`.

2. **Approach**:
   - Documentation-first, behavior-frozen. The card does not modify `src/`.
   - For HELP and VERSION, move the assertion from "the result is non-null"
     (`tests/test_actions.c:173-199`) to an explicit output-and-continuation
     check in `test_format.c`. The test redirects `stdout` while calling
     `optix_parse()`, because both actions run during parsing, then asserts
     the captured text and the result state.
   - For the usage override, the test sets a distinctive usage string, calls
     `optix_print_usage()`, and asserts that the output is the generated line,
     not the supplied string. This pins the documented limitation until a
     follow-up card changes it.
   - For FR-020, no behavior is pinned beyond registration success; the card
     only makes the limitation explicit in the API page and the traceability
     matrix.

3. **Compatibility and impact**:
   - No code path, error code, diagnostic or CLI output changes.
   - Requirement identifiers stay stable, so existing traceability and card
     links remain valid.
   - The API reference becomes accurate; the guide already carries the
     limitation text, so no contradictory statement is introduced.
   - Characterization tests freeze the current behavior deliberately. A future
     implementation card must update them together with the contract, which is
     the intended INV-01 workflow.

4. **Rejected alternatives**:
   - Implement all four gaps in this card: spans action, parser, formatter,
     plugin and C++ modules, and violates "one card is one module plus one type
     of change" (`docs/process/task-card.md` section 1). Rejected.
   - Edit the code to match the requirement text without an ADR: this is an L2
     behavior change with no design. Rejected.
   - Delete the "Current limitations" section: it is the only accurate
     statement today and removing it would hide the gap. Rejected.
   - Leave traceability as `Covered`: violates INV-01 and the acceptance rule
     in `docs/development/requirements.md:62-63`. Rejected.

5. **Verification**:
   - `python tests/check_docs.py` and `python tests/doc_version.py --check`
     pass with the new cross-references.
   - `ctest --test-dir build --output-on-failure` passes in Debug and Release,
     including the new characterization cases in `test_format.c`.
   - VitePress builds with the edited English and Chinese API pages; every
     edited English page has its zh-CN counterpart at the same relative path.
   - Expected values come from `docs/guide/usage-guide.md` section 30 and the
     implementation paths named in Basis. No Golden output changes are
     expected because no CLI output changes.

## Allowed files (whitelist)

- `docs/development/requirements.md`
- `docs/development/traceability.md`
- `docs/api/actions.md`, `docs/zh-CN/api/actions.md`
- `docs/api/plugin.md`, `docs/zh-CN/api/plugin.md`
- `docs/api/format.md`, `docs/zh-CN/api/format.md`
- `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`
- `tests/test_format.c`
- `.ai/task-cards/TC-034-inv01-contract-reconciliation.md`,
  `.ai/task-cards/INDEX.md`
- `.ai/sessions/`, `.ai/sessions/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`

## Explicitly forbidden

- Do not change `src/` or any public header; this card freezes behavior.
- Do not write or modify ADR-0014 in this card; it is a prerequisite.
- Do not change a requirement identifier; only wording and evidence may move.
- Do not weaken or delete existing tests; new tests are additive
  characterization.
- Do not change files outside the whitelist.
- All general prohibitions in `AGENTS.md` section 8 apply.

## Test plan (written before implementation)

- Added tests in `tests/test_format.c`:
  - `test_help_action_prints_nothing_and_continues`: parse `-H` with
    `OPTIX_HELP`; the captured output is empty and the result code is
    `OPTIX_OK`.
  - `test_version_action_prints_and_continues`: parse `--version` with
    `OPTIX_VERSION`; the captured output equals the runtime version string and
    the result code is `OPTIX_OK`.
  - `test_custom_usage_is_ignored`: after `optix_set_usage()`, captured
    `optix_print_usage()` output starts with `usage: <prog>` and does not
    contain the supplied string.
- Red-stage command and expected failure:
  `ctest --test-dir build -R test_format --output-on-failure`. The three cases
  are new and therefore absent before the change; the first run after adding
  them must fail on missing assertions only if the observed behavior differs
  from the guide. If a case passes immediately, it is still recorded as a
  characterization test, not as a green-stage implementation.
- Failure paths covered: the two actions and the usage override, which are the
  three user-visible claims that disagreed with the implementation.

## Acceptance

- [x] ADR-0014 is `Accepted` and names, per gap, "narrow" or "implement later".
- [x] Every affected requirement row matches the documented behavior.
- [x] Traceability no longer marks a gap as `Covered`.
- [x] English and zh-CN API pages agree and link to guide section 30.
- [x] Characterization tests pass and state the frozen behavior explicitly.
- [x] Debug and Release CTest pass; `check_docs` and `doc_version --check`
      pass; the VitePress build succeeds.
- [x] Controlled documents are version-bumped once in this task.
- [ ] Commit message includes a type prefix and the `TC-034` anchor.

## Documents to synchronize

- [x] `docs/development/requirements.md` (+0.1)
- [x] `docs/development/traceability.md` (+0.1)
- [x] `docs/development-status.md` (+0.1) and `docs/development-log.md` (+0.1)
- [x] `docs/api/actions.md`, `docs/api/plugin.md`, `docs/api/format.md` and
      their zh-CN counterparts
- [x] `docs/guide/usage-guide.md` and its zh-CN counterpart
- [ ] `.ai/sessions/` handoff and `.ai/sessions/INDEX.md`
- [x] `.ai/task-cards/INDEX.md`

## Actual changes / Deviations (fill in on completion)

- `docs/development/requirements.md` 0.4 -> 0.5; FR-005/FR-010/FR-020 narrowed,
  FR-025 evidence corrected to `tests/test_cpp.cpp`.
- `docs/development/traceability.md` 1.1 -> 1.2; FR-005 `Gap: automatic
  action`, FR-010 `Covered (manual formatter)`, FR-020 `Gap: dispatch`, FR-025
  evidence corrected; added a "Gap notes" section naming the follow-ups.
- `docs/api/{actions,plugin,format}.md` and their zh-CN mirrors link to guide
  section 30 and state the current limitations.
- `docs/guide/usage-guide.md` and its zh-CN mirror link the HELP/VERSION,
  usage-string and custom-type introductions to section 30.
- `tests/test_format.c` refactored `capture_output()` into a generic
  `capture_stdout()` and added `test_help_action_prints_nothing_and_continues`,
  `test_version_action_prints_and_continues`, and `test_custom_usage_is_ignored`.
- No `src/` or public header changed.
