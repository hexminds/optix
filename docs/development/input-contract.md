---
title: Input Contract
doc_id: INPUT-CONTRACT
version: 0.6
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# Input Contract

Authoritative statement of how every value source maps onto option and positional state, under the four rules of [ADR-0004](../adr/0004-precision-before-convenience.md). Each source answers three questions: how a value arrives, what "no value" means, and how ambiguity is resolved. Where the implementation disagrees with this page, the disagreement is listed in §6 and tracked by a task card rather than smoothed over.

## 1. State model

Four states; every source must be describable in them.

| State | Meaning | Observable |
| --- | --- | --- |
| `absent` | no source supplied the option | `optix_was_given()` false; the getter returns a default or `NULL` |
| `no value` | a token supplied the option without a value | `optix_was_given()` true; getter `NULL` |
| `empty` | a token supplied a zero-length value | `optix_was_given()` true; getter `""` |
| `value` | a token supplied a non-empty value | `optix_was_given()` true; getter non-empty |

Four rules hold for every source:

- **R1**: state is decided before type conversion; a conversion never changes state.
- **R2**: `no value` and `empty` are distinct; a string option may legitimately receive `""`.
- **R3**: only a token makes an option *given*. Declared defaults, lazy defaults, config-file values, and environment variables supply values but leave the given flag false.
- **R4**: an ambiguous token is rejected with a diagnostic; it is never resolved by guessing from token shape, from whether a trailing character happens to be a registered option letter, or from lookahead.

`optix_was_given(const struct optix_result *, const char *)` was introduced by TC-012. It reads a dedicated `given` flag rather than `is_set`, because `apply_defaults()` in `src/optix_parser.c:555` performs the store action for defaults, which sets `is_set` back to true. The flag is set only when a token supplies the option, so `absent` and `no value` stay distinguishable.

## 2. Value source matrix

| # | Source | How a value arrives | No-value outcome | Ambiguity and resolution | Diagnostic |
| --- | --- | --- | --- | --- | --- |
| 1 | Short option | remainder of the same argv element, with one leading `=` used as separator: `-tv` → `"v"`, `-t=v` → `"v"`, `-t==v` → `"=v"`, `-t=` → `""` | the option is the last letter of its word (`-t`); the next argv element is never consumed, so `-t -I v` leaves `-t` without a value and parses `-I` | an option with `OPTIX_NARGS_QUESTION` must be the first option letter of its word (`p == argv[optind] + 1`); `-vt` and `-vta` are rejected; trailing characters are always the value even when they spell registered letters (`-tI` → `"I"`, `-I` is not parsed); a zero-argument letter rejects an attached `=...` (`-v=1`, `-v=` → `option '-v' does not take an argument`) | `OPTIX_ERROR_OPTION_NOT_STANDALONE`; `OPTIX_ERROR_UNEXPECTED_ARGUMENT` for a zero-argument letter with `=`; `-t` alone is not an error |
| 2 | Long option | only after `=`: `--tag=v` → `"v"`, `--tag=` → `""` | `--tag` alone; `--tag v` leaves `v` as a positional | abbreviations are rejected, full names only; a zero-argument long option rejects `--verbose=1` and `--verbose=` | `OPTIX_ERROR_ABBREVIATED_OPTION`; `OPTIX_ERROR_UNEXPECTED_ARGUMENT` (`option '--verbose' does not take an argument`) |
| 3 | Positional | a token not consumed as an option; a `-` token counts as an option only when its first letter names a declared short option or its spelling is not a whole number | a `?` positional is skipped when the next token really is an option, and consumes a numeric `-` token; `*` and `+` accept zero or more tokens | a whole-number token whose first letter names no declared short option is a positional value (`-5`, `-0.5`, `-.5`, `-1e3`); every other unregistered `-` token stays a diagnostic (`-q`, `-5x`, `-inf`); a bare token matching a command name is dispatched as a subcommand before positional matching | `OPTIX_ERROR_UNKNOWN` (`unknown option '-q'`), `OPTIX_ERROR_UNEXPECTED_ARGUMENT` (`unexpected positional argument`, also for a numeric token with no free slot), `OPTIX_ERROR_MISSING_ARGUMENT` |
| 4 | `--` | every following token is forced to positional parsing, whatever its spelling | not applicable | none: the terminator ends option scanning, so `-t`, `-5` and `--tag=x` are data; a token that overflows the positional list still fails | `OPTIX_ERROR_UNEXPECTED_ARGUMENT` |
| 5 | Environment | `OPTIX_<PREFIX>_<DEST>` or an explicitly named variable; the string is copied into the result with `is_set` left false, and only for options with a destination | an unset variable has no effect; a variable never overrides a value already recorded as set | an empty variable supplies `empty`, not `no value` | none |
| 6 | Config file | flat `KEY=VALUE` lines; the value is written to `option->config_value`, a slot separate from the declared default; matching surrounding quotes are stripped | a missing key has no effect; unknown keys are ignored | key matches `dest` or long name, first match wins; ranked below environment and above a lazy default | `OPTIX_ERROR_INVALID_CONFIG` for an unreadable file |
| 7 | Response file | `@file` tokens are spliced into `argv` before the parse loop when `fromfile_prefix_chars` is set | an empty file contributes no token | spliced tokens follow every rule above, so they count as given; a `--` inside the file ends option scanning for the spliced tokens | inherits the diagnostic of whichever spliced token fails |
| 8 | Subcommand | tokens after the command name are parsed by the child parser, and child values transfer into the parent result | not applicable | a bare token equal to a command name is dispatched before positional matching, so a positional value with that spelling needs `--` | child diagnostic, surfaced unchanged |
| 9 | Defaults (declared or lazy) | computed at parse time only when the option is not given | with no default the option stays `absent` | a config-supplied value outranks a lazy default, which outranks a declared default; defaults never set the given flag | `OPTIX_ERROR_INVALID_VALUE` (`invalid default value for '<name>'`) |

## 3. Precedence

Token > environment > config value > lazy default > declared default.

Derived from `apply_defaults()`: an environment value arrives as `string_value` and is used first, then `config_value` (written only by `optix_load_config()`), then `lazy_default_fn`, then `default_value`. ADR-0006 fixed the rank of the middle two; before it, config shared the `default_value` slot and therefore lost to a lazy default.

## 4. Diagnostics

| Code | Message shape | Emitted by |
| --- | --- | --- |
| `OPTIX_ERROR_OPTION_NOT_STANDALONE` | `optional-argument option '-t' must be the first option letter of its word` | short-option parsing |
| `OPTIX_ERROR_MISSING_ARGUMENT` | `option requires an argument` | current `?` behavior; must not survive for `?` after Phase B |
| `OPTIX_ERROR_UNKNOWN` | `unknown option '-q'` | a `-` token that is not a whole number and names no declared short option |
| `OPTIX_ERROR_UNEXPECTED_ARGUMENT` | `unexpected positional argument`; `option '-v' does not take an argument`; `option '--verbose' does not take an argument` | positional overflow, a numeric `-` token with no free slot, `--` followed by a token with no free slot, and an attached `=` value on a zero-argument option |
| `OPTIX_ERROR_ABBREVIATED_OPTION` | per ADR-0002 | long-option resolution |
| `OPTIX_ERROR_INVALID_CONFIG` | per `optix_load_config()` | unreadable config file |
| `OPTIX_ERROR_INVALID_VALUE` | `invalid default value for '<name>'` | default conversion failure |

## 5. Questions raised and settled

Each question below was opened with this page and closed by its own decision and card; none may be settled by implementation accident.

| ID | Question | Affected source | Resolution |
| --- | --- | --- | --- |
| Q-1 | How should a negative number be accepted as a positional value? | positional | ADR-0005 and TC-014: a whole-number token whose first letter names no declared short option is a positional value |
| Q-2 | Does `--` suppress the option-shape heuristic? | positional, `--` | TC-013: every post-terminator token is positional |
| Q-3 | Should a config-file value override a lazy default? | config, defaults | ADR-0006 and TC-016: yes; the chain is token > environment > config > lazy > declared |

## 6. Implementation status

TC-012 implemented rows 1 and 2 as written; the rows below record what changed and what still deviates.

| Contract point | Previous behavior | Status |
| --- | --- | --- |
| `?` option with no value (short and long) | reported `option requires an argument`, because `src/optix_parser.c:381` and `:432` did not test `OPTIX_NARGS_QUESTION` | fixed: `-t` and `--tag` now yield `no value`; the diagnostic is gone for `?` |
| `?` option combined with another option | `-vta` was accepted as `v` plus `t = "a"` | fixed: rejected with `OPTIX_ERROR_OPTION_NOT_STANDALONE` |
| `?` option consuming the next element | `-t v` took `v`, `--tag v` took `v` | fixed: both leave `v` as a positional |
| `-t=` | yielded `"="` | fixed: yields `""`; `-t==` yields `"="` |
| `-I=foo` | yielded `"=foo"` | fixed: yields `"foo"`; a separate token `-I =foo` still yields `"=foo"` |
| "Was it given?" | no accessor existed, and `is_set` was also set by default application | fixed: `optix_was_given()` reads the dedicated `given` flag |
| Positional `-5` without `--` | option-shaped tokens rejected (Q-1) | fixed by TC-014 (ADR-0005): a whole-number token naming no declared short option is a positional value; `-q`, `-5x` and `-inf` stay `OPTIX_ERROR_UNKNOWN`, and a numeric token with no free slot reports `OPTIX_ERROR_UNEXPECTED_ARGUMENT` |
| `--` followed by `-t`, `-5`, `--tag=x` | reported `unexpected positional argument` | fixed by TC-013: every post-terminator token is positional |
| Config value versus lazy default | config was written into `default_value`, so a lazy default silently won (Q-3) | fixed by TC-016 (ADR-0006): config has its own slot and ranks directly below environment, and the declared default is no longer overwritten |
