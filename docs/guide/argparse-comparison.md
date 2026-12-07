---
title: "argparse and getopt Comparison"
description: "How optix compares with cofyc/argparse and glibc getopt/getopt_long, with a three-way summary and a concrete example for every shared behavior and every difference."
---

# argparse and getopt Comparison

This page compares optix with two widely used C argument parsers:
[cofyc/argparse](https://github.com/cofyc/argparse) and glibc
`getopt`/`getopt_long`. The optix-versus-getopt differences have their own
page ([getopt Comparison](./getopt-comparison)); this page adds the argparse
axis and consolidates the three-way picture.

The three libraries sit at different points on a "feature ↔ footprint"
spectrum: `getopt` is the minimal POSIX loop, `argparse` is a zero-allocation
declarative table, and optix is a production-oriented builder with a result
object. The rest of this page works through the concrete differences.

## At a glance

| Behavior | getopt / getopt_long | cofyc/argparse | optix |
| --- | --- | --- | --- |
| argv modified | yes (permutation) | no | no |
| short-option clustering | `-abc` = `-a -b -c` | flags cluster; a value option takes the rest | `-abc` = `-a -b -c` |
| `=` on a short option | kept (`-o=x` → `=x`) | kept (`-o=x` → `=x`) | stripped (`x`) |
| optional value | `::` (attached only) | not supported | `?` (attached only, must lead the word) |
| long-option abbreviation | accepts unique prefix | not supported | rejected with a warning |
| negative number as positional | no (treated as an option) | no (treated as an unknown option) | yes (numeric token) |
| unknown-option suggestion | no | no | did-you-mean (Levenshtein ≤ 3) |
| programmable error codes | no (`?` / `:`) | no | 12 codes |
| type conversion / validation | none | int / float / string / bool, no validation | 8 types + validators + ranges |
| subcommands | none | none (manual) | built in |
| env / config / `@file` | none | none | built in |
| completion / man page / i18n / JSON | none | none | built in |
| thread safety | no (global state) | single instance no | after `freeze` |
| allocation | none | none | yes (custom allocator / arena) |
| code footprint | one function family | two files | 20+ source files |

## Design model and state

`getopt` is a loop over a global iterator (`optind`, `optarg`, `opterr`,
`optopt`). Each call returns one character or code, and the caller owns a
`switch`. Because the state is global, `getopt` is not reentrant and cannot
safely parse in multiple threads.

`argparse` is a declarative static table (`struct argparse_option`) terminated
by `ARGPARSE_END`. Matched values are written directly into user variables
through a `void *value` pointer, and an optional callback runs after the
write. One `argparse_parse` call scans the whole command line. The state lives
in the `struct argparse` instance, so one instance cannot be shared across
threads, but each thread can own its instance.

optix separates the parser (`struct optix`) from the result
(`struct optix_result`). A parser is built with `optix_add_option` /
`optix_add_positional` / `optix_add_command`, then `optix_parse` returns an
independent result object queried by key. This separation is what makes optix
reentrant, `freeze`-able for concurrent parsing, and queryable by name.

## argv: permute, copy, or leave alone

- `getopt` (GNU default) **reorders the input** `argv` so options appear before
  positionals. This modifies the caller's array and cannot be used with
  `const char **` or read-only memory. `POSIXLY_CORRECT` (or a leading `+` in
  `optstring`) stops at the first non-option instead.
- `argparse` does **not** modify the original array; non-option arguments are
  copied into the `out` buffer and returned as the remaining list.
- optix does **not** modify the array at all. It accepts `const char **`, scans
  left to right, and fills positionals in declaration order through a position
  cursor.

## Short options: clustering and `=`

With `-a` and `-b` as flags, and `-o` requiring a value:

| Input | getopt | argparse | optix |
| --- | --- | --- | --- |
| `-ab` | `-a` and `-b` | `-a` and `-b` (both flags); value if `-a` takes one | `-a` and `-b` |
| `-ofile` | `o` = `file` | `o` = `file` | `o` = `file` |
| `-o file` | `o` = `file` | `o` = `file` | `o` = `file` |
| `-o=file` | `o` = `=file` | `o` = `=file` | `o` = `file` |

Two differences matter:

1. **Clustering.** All three parsers cluster zero-argument short options
   (`-ab`). In `argparse`, the first option that takes a value consumes the
   rest of the word, so a value option cannot be followed by more short
   options in the same dash.
2. **`=` on a short option.** Only optix treats `=` as a separator for short
   options, so `-o=file` yields `file`. `getopt` and `argparse` both keep it:
   `-o=file` yields `=file`.

## Optional arguments: the biggest difference

An optional value is "present or absent", not "present with a space". `getopt`
and optix both require the value to be **attached**, never taken from the next
token.

| Input | getopt (`t::`) | argparse | optix (`?`) |
| --- | --- | --- | --- |
| `-t` | value absent | n/a | value absent |
| `-tfoo` | value `foo` | n/a | value `foo` |
| `-t=foo` | value `=foo` | n/a | value `foo` |
| `--tag` | value absent | n/a | value absent |
| `--tag=x` | value `x` | n/a | value `x` |
| `--tag x` | value absent, `x` positional | n/a | value absent, `x` positional |

`argparse` has no optional-value form at all: an option either takes a value
or does not. optix adds one extra safety rule over `getopt`: an optional-value short
option must be the **first** letter of its word. `-vt` (a flag `v` followed by
optional `t`) is rejected with `OPTIX_ERROR_OPTION_NOT_STANDALONE`, because the
cluster has two valid readings. `getopt` permits that cluster and resolves it
implicitly.

For a long option, "attached" means after `=`. In
`parse_long_option`, the value is set once from
`eq ? eq + 1 : NULL`; the `OPTIX_NARGS_QUESTION` branch then only advances the
index past the option word itself and **never consumes the next element**. So
`--tag x` leaves `x` for the next rule (usually a positional). This matches the
GNU convention for `::`.

## Long options and abbreviations

| Input | getopt_long | argparse | optix |
| --- | --- | --- | --- |
| `--output file` | `file` | `file` | `file` |
| `--output=file` | `file` | `file` | `file` |
| `--out file` | unique prefix accepted | not supported | warning + `OPTIX_ERROR_ABBREVIATED_OPTION` |
| `--co x` (ambiguous) | error | not supported | `OPTIX_ERROR_AMBIGUOUS_OPTION`, lists candidates |

`getopt_long` accepts any unique prefix of a long option. `argparse` requires
the full name. optix accepts only the full name and reports a diagnostic for a
prefix — it neither silently accepts nor silently rejects: the value is still
consumed (so it does not leak into positionals) but not applied.

## `--`, a lone `-`, and negative numbers

| Input | getopt | argparse | optix |
| --- | --- | --- | --- |
| `--` | ends option scanning | ends option scanning | ends option scanning |
| `-` | positional | positional | positional |
| `-5` | option `5` (unknown → error) | unknown option (unless ignored) | positional value |

Negative numbers are where optix diverges most usefully. In
`token_is_option`, optix first checks whether the
first character is a declared short option (declaration wins), and otherwise
treats a token as a positional when it starts with `-`, begins with a digit or
`.`, and parses completely as a number (`-5`, `-0.5`, `-.5`, `-1e3`). `getopt`
and `argparse` both see a leading `-` and try to match an option, so numeric
input usually needs an explicit `--` with them.

## Unknown options and diagnostics

- `getopt`: fixed `invalid option -- 'x'` text (suppressed by `opterr=0`).
- `argparse`: a fixed `unknown option`-style message plus usage; no suggestion.
- optix: three levels — a `did-you-mean` candidate computed with a Levenshtein
  distance of at most 3 (`unknown option '--nam', did you mean '--name'?`), a
  candidate list for ambiguous prefixes, and a typed error code from the
  `optix_error_code` enum for every failure class. The first two return a
  single `?` code; optix lets a program branch on the specific error.

## Types, validation, and overflow

| | getopt | argparse | optix |
| --- | --- | --- | --- |
| conversion | none | `strtol` / `strtof` into user memory; v1.1.0 rejects `ERANGE` | `strtol` / `strtoul` with `errno` + range checks |
| choices / enum | none | none | `OPTIX_TYPE_ENUM` + `choices` |
| validators | none | none | `optix_validate_fn` |
| ranges / patterns | none | none | `range_min/max`, `pattern` |

`argparse` converts integers with `strtol` and floats with `strtof`; v1.1.0
rejects `ERANGE` and trailing garbage by calling `argparse_error`, while v1.0.0
still rejects trailing garbage. optix uses `strtol`/`strtoul` with `errno`
checks and `INT_MIN`/`INT_MAX` bounds, and reports an out-of-range value through
the result error code instead of exiting. Neither parser converts with `atoi`.

## Memory and thread safety

- `getopt`: no allocation, but global state and argv mutation.
- `argparse`: no allocation, no leaks, but values are written through bare
  `void *` pointers — the type contract is the user's responsibility, and one
  instance must not be parsed concurrently.
- optix: allocates a result object (strings and arrays), but supports a custom
  allocator and arena to bound allocation; a frozen parser is read-only and can
  be parsed concurrently, each call returning an independent result.

## Subcommands

`getopt` and `argparse` have no built-in subcommands; the caller re-dispatches
manually. optix attaches a full `struct optix *` to a command name
(`optix_add_command`); on a match it recursively parses through the sub-parser
and merges the sub-result back into the parent result, optionally invoking a
success callback.

## Decision guide

- **`getopt` / `getopt_long`** — for minimal, zero-dependency tools that need
  POSIX semantics and accept writing a `switch` loop.
- **cofyc/argparse** — for embedded or constrained targets where zero
  allocation and a small static table matter more than features.
- **optix** — for user-facing CLIs that need types, subcommands, validation,
  shell completion, i18n, and high-quality diagnostics, and can accept a larger
  library and a small per-parse allocation.

In one line: `getopt` is the smallest standard option, `argparse` is the
lightest declarative table, and optix is the most complete and diagnostic.
