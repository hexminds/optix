---
card_id: TC-033
title: Implement the C++ Group option creation and validator callbacks
level: L2
status: Confirmed
owner: maintainers
created: 2026-12-07
related_adr: [ADR-0013]
related_task: [BUG-017 closure, FR-025 evidence]
related_inv: [INV-01, INV-03]
---

# TC-033 Implement the C++ Group option creation and validator callbacks

## Goal

After this task, `optix_c::Group::add_option()`,
`optix_c::Group::add_positional()` and `optix_c::Option::validator()` perform
the behavior their header comments describe. The change is observable through
the C++ API only; no C API signature, exported symbol, public class layout or
diagnostic code changes.

## Prerequisite (blocker)

ADR-0013 must be written and reach `status: Accepted` before this card moves
to `Confirmed`. The ADR decides the C++-only storage mechanism for
`std::function` validators. This card records the implementation approach only.

## Basis

- BUG-017 is open: `.ai/bug-log.md` lines 213-222.
- INV-03: the public API is defined by the installed headers and the user
  documentation, not by incidental implementation details.
- `include/optix/optix.hpp` lines 114-175 document the three methods as
  working API. `docs/guide/usage-guide.md` section 27 exposes
  `Parser::add_group()` to users.
- Measured on 2026-12-07:
  - `Group::add_option()` passes `nullptr` to `optix_add_option()`
    (`src/optix_cpp.cpp:96-98`); `optix_add_option()` returns NULL when the
    parser is NULL (`src/optix_argument.c:144-145`).
  - `Group::add_positional()` discards all arguments and returns
    `Option(nullptr)` (`src/optix_cpp.cpp:105-112`).
  - `Option::validator()` discards `fn` and installs `validator_bridge`, which
    always returns `true` (`src/optix_cpp.cpp:78-83`, `21-27`).
- The owning parser is already recoverable without changing `Group`:
  `struct optix_group` stores `owner` (`src/optix_internal.h:116-123`) and
  `struct optix_option` stores `owner` (`src/optix_internal.h:41`).
- A thread-local validator context already identifies the option being
  validated: `optix_set_validator_context()` is called before the C validator
  runs (`src/optix_action.c:104-114`), and `optix_get_validator_context()` is
  declared in `src/optix_internal.h:201-202`.

## Change level and rationale

L2. Observable C++-API behavior changes: methods that silently discarded work
start creating options and invoking validators. There is no public header
signature change, no exported C symbol and no public class layout change. An
accepted ADR is required because the change is visible to users.

## Design (mandatory before coding)

1. **Change points and files**:
   - `src/optix_cpp.cpp`: implement `Group::add_option()`,
     `Group::add_positional()`, `Option::validator()` and the real validator
     bridge; allocate, release and transfer the per-parser validator state in
     the `Parser` constructor, destructor, move constructor and move
     assignment.
   - `src/optix_internal.h`: add one internal `void *cpp_state` field to
     `struct optix`; it is zeroed by the existing calloc in
     `optix_new_with_allocator()` (`src/optix_argument.c:19`).
   - `tests/test_cpp.cpp`: add the four cases listed in the Test plan.
   - `include/optix/optix.hpp`: documentation comments only. State that the
     validator is copied into the parser, lives until parser destruction, and
     must be installed before the parser is frozen.
   - `docs/guide/usage-guide.md` and `docs/zh-CN/guide/usage-guide.md`:
     section 27 shows a grouped option and a validator, and states the
     lifetime rule.
   - On completion: `.ai/bug-log.md` (close BUG-017),
     `docs/development-status.md`, `docs/development-log.md`,
     `.ai/sessions/`, `.ai/task-cards/INDEX.md`.

2. **Approach**:
   - Group creation: derive the parser with
     `struct optix *owner = handle_ ? handle_->owner : nullptr;`, call
     `optix_add_option(owner, ...)` or `optix_add_positional(owner, ...)`,
     then call `optix_group_add_option(handle_, opt)` and return `Option(opt)`.
     `Group` keeps its current single `handle_` member.
   - Validator storage: define in `optix_cpp.cpp`
     `struct ParserState { std::unordered_map<struct optix_option *,
     ValidatorFn> validators; };`. `Parser` allocates one `ParserState` and
     stores it in `handle_->cpp_state`; the destructor deletes it and clears
     the field before calling `optix_free()`; move construction and move
     assignment move the C handle, so the state follows the parser. A small
     file-local `release_parser(struct optix *)` helper performs
     "delete state, clear field, `optix_free()`" and is used by the destructor
     and move assignment.
   - `Option::validator(fn)`: return unchanged when `handle_` is NULL or its
     owner is frozen, because the C setter is a documented no-op then
     (`optix_option_is_mutable`, `src/optix_internal.h:146-148`). Otherwise
     store `std::move(fn)` in `state->validators[handle_]` and call
     `optix_option_set_validator(handle_, validator_bridge)`.
   - Bridge: read `struct optix_option *opt = optix_get_validator_context()`;
     if it or its owner is NULL, return `true`; fetch the owner's
     `cpp_state`; find `opt`; call the stored function with the value converted
     to `std::string`; on failure copy the returned message into `error_buf`
     with `std::snprintf` and return `false`. An empty message falls back to
     the existing "validation failed" text in `src/optix_action.c:110`.
   - Errors: the C layer still reports `OPTIX_ERROR_INVALID_VALUE`; no new
     error code or message format is introduced by the wrapper.
   - Thread safety: validator installation is a configuration-time operation.
     `optix_parse_threadsafe()` only performs read-only map lookups, which is
     consistent with the documented rule that the parser must not be
     configured while other threads use it. The header note states this.

3. **Compatibility and impact**:
   - No C API change, no exported C symbol, no public class layout change.
     `struct optix` is opaque to consumers; the new field is internal and
     zero-initialized.
   - Existing tests do not call the three methods (BUG-017 records that the
     P1 tests deliberately avoid them), so no assertion is weakened.
   - `docs/api/groups.md` and `docs/api/validators.md` describe the C API and
     remain valid. The guide's C++ section gains the new behavior.
   - `OPTIX_STATIC_DEFINE` and shared/static builds are unaffected because no
     new symbol is exported.
   - Frozen parsers: installing a validator after `optix_freeze()` remains a
     no-op, matching the C API; the header states "install before freeze".

4. **Rejected alternatives**:
   - Have `Group` store a `Parser *`: this changes the C++ class layout and
     leaves the public raw-handle constructor unable to create options.
     Rejected because `struct optix_group::owner` already provides the parser.
   - Add a public C `optix_option_set_validator_ctx(option, fn, void *ctx)`:
     cleaner for C callers, but it expands the C surface for a C++-only need.
     Rejected for this card; a future C-level need can propose it separately.
   - Use a global map keyed by option pointer: avoids the internal field but
     introduces process-wide mutable state, parser-address reuse hazards and
     cleanup coupling. Rejected.
   - Restrict `validator()` to a captureless function pointer: avoids storage
     but changes the documented `std::function` signature. Rejected.
   - Remove the three methods from the public API: smaller code, but the
     installed header, FR-025 and the guide promise them. Rejected.

5. **Verification**:
   - `tests/test_cpp.cpp::test_group_add_option`: parse `--extra v` through a
     group-created option and assert `get_string("extra") == "v"`.
   - `tests/test_cpp.cpp::test_group_add_positional`: parse `file.txt`
     through a group-created positional and assert
     `get_string("input") == "file.txt"`.
   - `tests/test_cpp.cpp::test_validator_accepts`: a validator that accepts
     `"ok"` leaves the result error-free.
   - `tests/test_cpp.cpp::test_validator_rejects`: `--num bad` returns
     `OPTIX_ERROR_INVALID_VALUE` and the message written by the validator.
   - Expected values come from the header comments, guide section 27,
     `docs/api/groups.md`, `docs/api/validators.md` and the documented
     `OPTIX_ERROR_INVALID_VALUE` in `docs/api/errors.md`.
   - Then run full Debug and Release CTest, pinned
     `clang-format --dry-run --Werror`, `python tests/check_docs.py` and
     `python tests/doc_version.py --check`.

## Allowed files (whitelist)

- `src/optix_cpp.cpp`
- `src/optix_internal.h`
- `tests/test_cpp.cpp`
- `include/optix/optix.hpp` (documentation comments only)
- `docs/guide/usage-guide.md`, `docs/zh-CN/guide/usage-guide.md`
- `.ai/bug-log.md`, `.ai/task-cards/TC-033-cpp-wrapper-group-validator.md`,
  `.ai/task-cards/INDEX.md`
- `.ai/sessions/`, `.ai/sessions/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`

## Explicitly forbidden

- Do not change any C public header, exported symbol, error code, diagnostic
  text or CLI contract.
- Do not write or modify ADR-0013 in this card; it is a prerequisite.
- Do not hand-edit generated artifacts; re-generate and re-check them.
- Do not weaken, delete or skip existing tests to obtain a green run.
- Do not change files outside the whitelist; any crossing is recorded as a
  deviation in `.ai/sessions/`.
- All general prohibitions in `AGENTS.md` section 8 apply.

## Test plan (written before implementation)

- Added tests: `tests/test_cpp.cpp::test_group_add_option`,
  `test_group_add_positional`, `test_validator_accepts`,
  `test_validator_rejects`.
- Red-stage command and expected failure:
  `ctest --test-dir build -R test_cpp --output-on-failure`.
  - `test_group_add_option` fails because the group option was never
    registered (the parse returns `OPTIX_ERROR_UNKNOWN`).
  - `test_group_add_positional` fails because no `input` value is stored.
  - `test_validator_rejects` fails because the bridge always returns `true`
    and the result stays `OPTIX_OK`.
- Failure paths covered: a validator that rejects a value, a group option and
  a group positional, and the frozen-parser no-op path (checked by code
  inspection; no test freezes a parser before configuring it).

## Acceptance

- [x] Red stage recorded: the four cases written first and observed failing,
      with the failure count and the first failing assertion. Three failed as
      the plan predicts — `test_group_add_option` (`OPTIX_ERROR_UNKNOWN`),
      `test_group_add_positional` (no `input` value), `test_validator_rejects`
      (bridge returned `true`, result stayed `OPTIX_OK`); `test_validator_accepts`
      passed because the stub bridge always accepts.
- [x] Green stage recorded: `test_cpp` passes, including the four new cases
      (15/15).
- [x] Full verification per the "core parser / public header" row of
      `AGENTS.md` section 2.2: Debug and Release CTest 33/33 each, C and C++
      tests compiled, header docs synced.
- [x] No new compiler warnings; `OPTIX_WERROR=ON` clean. `optix_cpp.cpp` builds
      warning-free; the only warnings are the pre-existing vendored cmocka
      `C4267`/`C4996`/`C4819` set, excluded from `OPTIX_WERROR` by design.
- [x] `clang-format --dry-run --Werror` passes for every touched source file.
- [x] `python tests/check_docs.py` and `python tests/doc_version.py --check`
      pass (2 changed, 0 stale).
- [x] BUG-017 is closed with symptom, root cause, fix and verification.
- [x] Controlled documents are version-bumped once in this task
      (status 1.43->1.44, log 1.43->1.44).
- [ ] Commit message includes a type prefix and the `TC-033` anchor. Pending
      user commit authorization; no commit was made in this session.

## Documents to synchronize

- [x] `docs/development-status.md` (+0.1) and `docs/development-log.md` (+0.1)
- [x] `docs/guide/usage-guide.md` and `docs/zh-CN/guide/usage-guide.md`
- [x] `.ai/bug-log.md` (BUG-017 closure entry)
- [x] `.ai/sessions/` handoff and `.ai/sessions/INDEX.md`
- [x] `.ai/task-cards/INDEX.md`

## Actual changes / Deviations (fill in on completion)

Implementation followed ADR-0013 exactly: an internal per-parser
`std::function` registry stored in the opaque `cpp_state` field, bridged by the
thread-local validator context; no C API/ABI, exported symbol or public class
layout change. No deviations. The `Option::validator()` header doc comment and
both locale usage guides (section 27) were expanded to state the validator
lifetime rule (copied into the parser, valid until parser destruction, install
before freeze).
