---
title: Security Posture
doc_id: SECURITY
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: true
---

# Security Posture

This page describes optix's current security-relevant behavior. It is not a certification or a threat-model sign-off. Facts come from the installed headers, `src/`, and the CI configuration.

## Trust boundaries

| Input | Boundary | Who controls it |
| --- | --- | --- |
| `argv` | Process command line | The process launcher / user |
| Environment variables | Prefix set by `optix_set_env_prefix`; per-option names set by `optix_option_set_env` | Process environment |
| Config file | Flat KEY=VALUE file passed to `optix_load_config` | Caller chooses the path and file contents |
| Allocator callbacks | `optix_set_default_allocator` | Embedding application |
| Validators, type callbacks, callbacks | `optix_option_set_validator`, `optix_register_type`, `optix_option_set_callback` | Embedding application |
| Locale / translation strings | `optix_set_locale`, `optix_i18n_set` | Embedding application |

Anything supplied through these boundaries is untrusted from the library's point of view: it is data, not code, and it must not be interpreted as a format string or executed.

## Threats and mitigations

| Threat | Mitigation in the current design | Evidence |
| --- | --- | --- |
| Malformed or truncated `argv` tokens | Token consumption is bounded by `argc`; conversion failure sets `OPTIX_ERROR_INVALID_VALUE` rather than writing partial values | `src/optix_parser.c`, `tests/test_errors.c` |
| Missing or extra values | Dedicated codes `OPTIX_ERROR_MISSING_ARGUMENT`, `OPTIX_ERROR_TOO_MANY_ARGUMENTS`, `OPTIX_ERROR_UNEXPECTED_ARGUMENT` | `include/optix/optix_types.h`, `tests/test_errors.c` |
| Conflicting or ambiguous options | `OPTIX_ERROR_AMBIGUOUS_OPTION`, `OPTIX_ERROR_CONFLICT`, backed by mutex-group checks | `src/optix_mutex.c`, `tests/test_groups.c` |
| Allocation failure | `OPTIX_ERROR_OUT_OF_MEMORY`; parse returns a result with the error code, callers must check it | `src/optix_memory.c`, `tests/test_memory.c` |
| Invalid parser configuration | `OPTIX_ERROR_INVALID_CONFIG`; null inputs return `NULL` at API entry | `src/optix_parser.c`, `tests/test_config.c` |
| Malformed UTF-8 in help text | Width calculation is the only Unicode operation; text is not decoded into fixed-size buffers | `src/optix_unicode.c`, `docs/guide/unicode.md` |
| Concurrent mutation of a parser | `optix_freeze` makes the parser immutable; `optix_parse_threadsafe` rejects unfrozen parsers | `src/optix_thread.c`, `tests/test_thread.c` |
| Caller data interpreted as formatting directives | Contract: caller-supplied strings are values, never format strings | `include/optix/optix_format.h`, `src/optix_format.c` |
| Memory errors under fuzzing/sanitizers | CI runs Clang ASan and UBSan jobs on Linux Debug builds | `.github/workflows/ci.yml` |

## What optix does not protect against

- **File and environment trust.** optix reads the config path and environment values the caller supplies. It does not check file ownership, permissions, symlinks, or environment provenance. Callers in privileged processes must do that themselves.
- **Callback behavior.** Custom allocators, validators, and type handlers are caller code. A misbehaving callback can corrupt state; optix cannot validate it.
- **Application policy.** optix reports parse errors through `optix_error_code`; it does not decide whether the application should exit, retry, or log.
- **Content of translated strings.** Translation callbacks are caller-controlled and are part of the application's trust domain.

## Diagnostic stability

Error codes and user-visible diagnostic text are a public contract (INV-04, INV-06). Changing a code or message requires updating `optix_error_code`, `optix_error_string`, the affected tests, and user documentation in the same change. `tests/check_docs.py` verifies that referenced `INV-xx` and `ADR-NNNN` identifiers exist.

## Reporting a vulnerability

Use `.github/ISSUE_TEMPLATE/config.yml` and `SECURITY.md` at the repository root for the current reporting path. Do not publish exploit details in a normal issue.
