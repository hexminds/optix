---
card_id: TC-023
title: Reject an attached value on a zero-argument option
level: L2
status: Done
owner: maintainers
created: 2026-12-06
related_adr: [ADR-0008]
related_task: [comparison-driven backlog: --verbose=1 strictness]
related_inv: [INV-01, INV-04, INV-06]
---

# TC-023 Reject an attached value on a zero-argument option

## Goal

After this task, a long option that takes no value accepts only its bare form.
`--verbose=1` and `--verbose=` fail with `OPTIX_ERROR_UNEXPECTED_ARGUMENT` and
`option '--verbose' does not take an argument`; the short form `-v=1` fails
with the same category and `option '-v' does not take an argument`. Value-taking
and optional-value options keep their current forms.

## Basis

- ADR-0008 is `Accepted` and decides the rule.
- INV-04 makes option syntax and diagnostic text a public contract; the current
  acceptance of `--verbose=1` contradicts `OPTIX_NARGS_0`.
- Measured on 2026-12-06: `--verbose=1` returns `OPTIX_OK` and sets the flag;
  `-v=1` returns `OPTIX_ERROR_UNKNOWN` with `unknown option '-='`.
- `getopt_long` reports an error for an argument on a `no_argument` option.

## Change level and rationale

L2. The command-line-visible acceptance and diagnostic text change. No public
symbol, header type, or ABI changes. ADR-0008 is accepted first.

## Design (mandatory before coding)

1. **Change points and files**:
   - `src/optix_parser.c`: reject an attached `=` value in the value-less long
     branch and an `=` immediately after a value-less short letter.
   - `tests/test_options.c`: add the red cases and the unchanged-value cases.
   - `docs/api/options.md`, `docs/zh-CN/api/options.md`: state the rejected
     forms next to the existing `=` rule.
   - `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`: update the
     syntax matrix, current limitations, and getopt comparison.
   - `docs/development/input-contract.md`: record the rejected forms in the
     command-line row.
   - `docs/CHANGELOG.md`: add the behavior change.
   - `docs/adr/0008-reject-values-on-zero-argument-options.md`,
     `docs/adr/README.md`, `.ai/task-cards/TC-023-reject-values-on-zero-argument-options.md`,
     `.ai/task-cards/INDEX.md`: decision and authorization records.
   - `docs/development-status.md`, `docs/development-log.md`,
     `.ai/sessions/`: status and handoff records.

2. **Approach**: in `parse_long_option`, the value-less branch runs before
   `optix_action_perform`; when `value != NULL` it sets
   `OPTIX_ERROR_UNEXPECTED_ARGUMENT`, formats the long name into a 256-byte
   message, and returns `-1`. In `parse_short_option`, the value-less branch
   checks whether the next character is `=` before performing the action; if so
   it sets the same code with the short name and returns `-1`. The existing
   optional-value branch stays first, so `--tag=` and `-t=` still mean an empty
   value. Allocations use `parser->allocator` like the surrounding diagnostics.

3. **Compatibility and impact**: command lines using `--flag=text` or `-v=text`
   now fail; bare flags, required values (`--output=file`), and optional values
   (`--tag=`, `-t=`) are unchanged. No golden files exist for these forms, so
   the new tests carry the expected message. The error code already exists; no
   enum or ABI change. Documentation in both languages and the internal input
   contract must agree with the parser.

4. **Rejected alternatives**: see ADR-0008 — keep accepting and ignoring;
   interpret a boolean value; reject only non-empty text; tighten only the long
   form. All were rejected because they preserve ambiguity or split the
   contract between short and long options.

5. **Verification**:
   - `test_long_flag_rejects_equals_value`: `--verbose=1` returns
     `OPTIX_ERROR_UNEXPECTED_ARGUMENT`, the exact message, and does not mark the
     option given.
   - `test_long_flag_rejects_empty_equals`: `--verbose=` fails the same way.
   - `test_long_flag_bare_form`: `--verbose` still returns `OPTIX_OK` and sets
     the flag.
   - `test_short_flag_rejects_equals_value`: `-v=1` returns the same code and
     `option '-v' does not take an argument`.
   - `test_long_required_equals_still_accepts`: `--output=file.txt` still
     stores `file.txt`; the existing optional-value tests still pass.
   - Expected values come from ADR-0008 and the existing error-code definition.
   - Then run full Debug and Release CTest, pinned
     `clang-format --dry-run --Werror`, and `tests/check_docs.py`.

## Allowed files

- `src/optix_parser.c`
- `tests/test_options.c`
- `docs/api/options.md`, `docs/zh-CN/api/options.md`
- `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`
- `docs/development/input-contract.md`
- `docs/CHANGELOG.md`
- `docs/adr/0008-reject-values-on-zero-argument-options.md`, `docs/adr/README.md`
- `.ai/task-cards/TC-023-reject-values-on-zero-argument-options.md`,
  `.ai/task-cards/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`, `.ai/sessions/`

## Acceptance

- [x] `--verbose` still succeeds and sets the flag.
- [x] `--verbose=1` and `--verbose=` fail with the ADR message.
- [x] `-v=1` fails with the short-form message.
- [x] Required and optional `=` forms are unchanged.
- [x] English and Chinese docs plus the input contract state the rule.
- [x] Debug and Release CTest, formatting, and `check_docs` pass.

## Actual changes / Deviations (fill in on completion)

- `src/optix_parser.c`: `parse_long_option()` rejects a non-NULL value in the
  value-less branch; `parse_short_option()` rejects `=` after a value-less
  letter. Both use `OPTIX_ERROR_UNEXPECTED_ARGUMENT` and the ADR message shape.
- `tests/test_options.c`: four new cases; red stage failed `3 != 0` twice and
  `3 != 1` once, then all 19 cases passed.
- Documentation: `docs/api/options.md`, both usage guides (syntax matrix,
  limitations, getopt comparison), `input-contract.md` 0.6, `CHANGELOG.md`,
  `docs/README.md`, and both indexes.
- Verification: Debug and Release CTest 32/32 each; pinned clang-format 22.1.3
  exit 0; `check_docs` 38 docs / 172 links / 393 refs / 8 ADRs.
- Deviation: no commit was authorized in this session; no commit hash is
  recorded.
