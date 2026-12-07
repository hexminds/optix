---
title: "getopt and getopt_long Comparison"
description: "How optix compares with getopt and getopt_long, with a runnable example for every shared behavior and every difference."
---

# getopt and getopt_long Comparison

This page is for two situations: you are porting an existing `getopt` or
`getopt_long` program, or you need to know whether a command line that works
with one parser behaves the same with the other. Every difference below has a
concrete command line and the value each parser produces. A companion
[argparse comparison](./argparse-comparison) page adds cofyc/argparse and
consolidates the three-way picture.

The examples assume:

- `-v` / `--verbose` takes no value
- `-o` / `--output` requires a value
- `-t` / `--tag` has an optional value
- `-a` and `-b` are flags, unless stated otherwise

## Different starting point

`getopt` is a loop over a global iterator. `optix` declares the command line
once, then parses into a result object.

```c
/* getopt_long */
int c;
while ((c = getopt_long(argc, argv, "vo:t::", longopts, NULL)) != -1) {
    switch (c) {
    case 'v': verbose = 1; break;
    case 'o': output = optarg; break;
    case 't': tag = optarg; break;
    case '?': return 1;
    }
}
for (; optind < argc; optind++)
    inputs[input_count++] = argv[optind];
```

```c
/* optix */
struct optix *p = optix_new("prog", NULL);
struct optix_option *verbose =
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", "verbose");
optix_option_set_action(verbose, OPTIX_STORE_TRUE);
optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                 "Output file", "output");
optix_add_option(p, 't', "tag", OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                 "Tag", "tag");
optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                     "Input files", "inputs");

struct optix_result *r = optix_parse(p, argc, argv);
if (optix_result_error_code(r) != OPTIX_OK) {
    fprintf(stderr, "%s\n", optix_result_error(r));
    return 1;
}
int is_verbose = optix_get_bool(r, "verbose");
const char *output = optix_get_string(r, "output");
const char *tag = optix_get_string(r, "tag");
size_t input_count = optix_get_count(r, "inputs");
```

The rest of this page compares the command-line syntax those two programs
accept.

## At a glance

| Behavior | getopt / getopt_long | optix |
| --- | --- | --- |
| `-o file`, `-ofile` | value `file` | same |
| `--output file`, `--output=file` | value `file` | same |
| `-t`, `-tvalue` | optional value, never the next token | same |
| `--tag`, `--tag=value` | optional value, never the next token | same |
| `-ab 1` (a flag, b required) | `a` set, `b=1` | same |
| `-ba 1` (b required) | `b=a`, `1` positional | same |
| `--` | ends option scanning | same |
| `-o=file` | `=file` | `file` |
| `-1.44` | option word starting with `1` | positional if numeric |
| `--out` for `--output` | accepted as a unique prefix | rejected |
| Optional short option in a cluster | allowed | rejected |
| Options after a positional | GNU permutes, POSIX `+` stops | recognized before `--` |
| `-output` | `getopt_long_only` accepts it | short cluster |
| Unknown option | returns `?`, loop may continue | error, parsing stops |
| State | global `optind` / `optarg` / `optopt` | one result per parse |

The sections below explain each row that is not marked "same".

## What behaves the same

These command lines produce the same interpretation in both parsers.

```bash
prog -o file.txt          # required short value, separate token
prog -ofile.txt           # required short value, attached
prog --output file.txt    # required long value, separate token
prog --output=file.txt    # required long value, after '='
prog -ab 1                # a is a flag, b consumes the next token
prog -ab1                 # a is a flag, b takes the attached 1
prog -ba 1                # b takes "a"; 1 is positional
prog --tag                # optional value absent
prog --tag=release        # optional long value after '='
prog -t                   # optional short value absent
prog -trelease            # optional short value attached
prog -v -- -1.44          # everything after -- is positional
```

Two more cases have the same outcome but different reporting:

- `prog --verbose=1` is rejected by both. `getopt_long` returns `?`;
  optix reports `OPTIX_ERROR_UNEXPECTED_ARGUMENT` with
  `option '--verbose' does not take an argument`.
- `prog --output` at the end is rejected by both. `getopt_long` returns `?`
  or `:`; optix reports `OPTIX_ERROR_MISSING_ARGUMENT`.

A required value consumes the next token even when it looks like an option:

```bash
prog --output --verbose
```

Both parsers store `--verbose` as the output value; it is not parsed as a
flag. Use `--output=--verbose` if that is the intended name, or reorder the
arguments.

## Difference 1: `=` on a short option

`getopt` treats everything after the option letter as the value. A `=` is
**not** a separator for short options. `optix` removes one leading `=`.

| Input | getopt | optix |
| --- | --- | --- |
| `-o=file.txt` | `=file.txt` | `file.txt` |
| `-o=x` | `=x` | `x` |
| `-o==x` | `==x` | `=x` |
| `-o=` | `=` | empty string |
| `-o =file.txt` | `=file.txt` | `=file.txt` |

The last row is a separate token; neither parser strips anything there. The
difference exists only when `=` is attached to the option word. The same rule
applies to an optional value: `-t=` gives `"="` in getopt and an empty string
in optix, while `-t=release` gives `"=release"` and `"release"`.

Long options are not affected: `--output=file.txt` gives `file.txt` in both
parsers, and `--output=` gives an empty string in both.

For an option that takes no value, both parsers reject an attached value, but
the diagnostics differ:

```bash
prog --verbose=1
# getopt_long: '?' (the option takes no argument)
# optix: OPTIX_ERROR_UNEXPECTED_ARGUMENT

prog -v=1
# getopt: v takes no value, so '?' for the '=' character
# optix: option '-v' does not take an argument
```

Do not write `-o=file` if the intent is a portable command line; use
`-o file` or `-ofile`, which work in both parsers.

## Difference 2: negative numbers

With a plain `optstring`, `getopt` looks up the character after `-` as an
option letter. A negative number therefore starts with an unknown option.

`optix` treats a token as a positional value when it starts with `-`, the
first character is a digit or `.`, the whole token parses as a number, and
that first character is not a declared short option.

| Input | getopt | optix |
| --- | --- | --- |
| `-1` | unknown option `1` | positional value `-1` |
| `-1.44` | unknown option `1` | positional value `-1.44` |
| `-.5` | unknown option `.` | positional value `-.5` |
| `-1e3` | unknown option `1` | positional value `-1e3` |
| `-1x` | unknown option `1` | unknown option `-1` (not a complete number) |
| `-- -1.44` | positional `-1.44` | positional `-1.44` |

```bash
prog -1.44                 # optix: one positional; getopt: unknown option
prog -- -1.44              # both: one positional
prog -1.44 -1              # optix: two positionals
```

If the program declares a short option named `1`, the declaration wins:

```c
optix_add_option(p, '1', NULL, OPTIX_NARGS_0, OPTIX_TYPE_NONE, ...);
```

```bash
prog -1                    # optix: option '1', not a positional
```

This is why a numeric input usually needs no escaping in optix, while a
`getopt` program often documents `--` for negative values.

## Difference 3: long option abbreviations

`getopt_long` accepts any unique prefix of a long option. `optix` accepts only
the full name and reports an error for a prefix.

Assume `--output` and `--verbose` are declared.

| Input | getopt_long | optix |
| --- | --- | --- |
| `--out file.txt` | matches `--output`, value `file.txt` | warning plus `OPTIX_ERROR_ABBREVIATED_OPTION`; value consumed but not applied |
| `--verb` | matches `--verbose` | same abbreviation error |
| `--out=file.txt` | matches `--output` | abbreviation error; value not applied |
| `--output file.txt` | exact match | exact match |

```bash
prog --out file.txt
# getopt_long: output=file.txt
# optix: warning "option '--out' is abbreviated; use '--output'"
#        OPTIX_ERROR_ABBREVIATED_OPTION, output is not set, parse fails
```

The value that the full option would have consumed is still consumed, so it
does not become a positional argument. An abbreviation is therefore a hard
error, not a fallback.

Ambiguous prefixes fail in both parsers, but the messages differ. With
`--color` and `--config` declared:

```bash
prog --co red
# getopt_long: '?' (ambiguous), caller decides how to report it
# optix: OPTIX_ERROR_AMBIGUOUS_OPTION
#        "option '--co' is ambiguous; possibilities: '--color', '--config'"
```

Porting note: if users rely on `--out` as a shorthand, either keep the long
name short in the new interface or add an explicit alias; optix will not infer
it.

## Difference 4: optional short option in a cluster

`getopt` allows an optional-value option anywhere in a short cluster.
`optix` requires an optional-value option to be the **first** letter of its
word.

Assume `-v` is a flag and `-t` takes an optional value.

| Input | getopt | optix |
| --- | --- | --- |
| `-t` | `t` with no value | same |
| `-trelease` | `t=release` | same |
| `-vt` | `v` set, `t` with no value | `OPTIX_ERROR_OPTION_NOT_STANDALONE` |
| `-vtrelease` | `v` set, `t=release` | `OPTIX_ERROR_OPTION_NOT_STANDALONE` |

```bash
prog -vt
# getopt: v is a flag, t has no value
# optix: error, because "vt" could also be read as t="v"

prog -t -v
# both: t has no value, v is a flag
```

The restriction exists because `-vt` is ambiguous once characters may be
either flags or an optional value. Split the options if you need both:

```bash
prog -v -t
```

## Difference 5: options after positional arguments

GNU `getopt` permutes `argv` by default and keeps looking for options after a
positional. POSIX mode (an `optstring` starting with `+`, or
`POSIXLY_CORRECT`) stops at the first positional.

`optix` never reorders `argv`. Fixed positionals (`OPTIX_NARGS_0` through
`OPTIX_NARGS_3` and `OPTIX_NARGS_QUESTION`) accept an option before, after, or
between values. A greedy positional (`OPTIX_NARGS_STAR` or `OPTIX_NARGS_PLUS`)
accepts the same placements and resumes collecting values after the option, so
the value order is preserved.

Assume `input.txt` and `extra.txt` are positional values.

| Input | getopt (GNU) | getopt (POSIX `+`) | optix |
| --- | --- | --- | --- |
| `input.txt -v` | `v` is an option | `-v` is positional | `v` is an option |
| `input.txt -- -v` | `-v` is positional | `-v` is positional | `-v` is positional |
| `-v input.txt` | `v` set | `v` set | `v` set |
| `input.txt -v extra.txt` (one `STAR`) | both values after `optind` | `-v` is positional | `[input.txt, extra.txt]`, `v` set |
| `input.txt -- extra.txt` (one `STAR`) | both values | both values | both values |

```bash
prog input.txt -v
# GNU getopt: v is an option; argv is permuted
# POSIX getopt: scanning stops at input.txt
# optix: v is an option; argv is untouched

prog input.txt -v extra.txt
# greedy STAR: files = [input.txt, extra.txt]; v is set
```

If a program relies on POSIX "stop at the first positional", optix has no
per-parse switch for that. Use `--` at the point where option scanning should
end.

A greedy positional also keeps the top-level dispatch order: a response file
after a value is still expanded. A declared subcommand, however, is recognized
only at the first non-option token; after a positional value it is an ordinary
value. Write `--` to force positional parsing.

## Difference 6: single-dash long names

`getopt_long_only` accepts `-output` as the long option `--output`. Plain
`getopt` treats it as a short cluster, and so does optix.

Assume `-o` requires a value and `-v` is a flag.

| Input | getopt | getopt_long_only | optix |
| --- | --- | --- | --- |
| `-output file.txt` | `o=utput`; `file.txt` is positional | `--output=file.txt` | `o=utput`; `file.txt` is positional |
| `-verbose` | `v` set, then unknown `e` | `--verbose` | `v` set, then unknown `e` |
| `-v` | flag | flag | flag |

```bash
prog -output file.txt
# getopt: o is "utput"; file.txt is a positional
# getopt_long_only: output is "file.txt"
# optix: o is "utput"; file.txt is a positional
```

There is no long-only mode in optix. Use two dashes for long options, or
declare the short option explicitly.

## Difference 7: unknown and ambiguous options

`getopt` returns `?` and leaves the decision to the caller; a loop can record
the error and continue. `optix` stores the first diagnostic in the result and
stops parsing for an unknown option.

```c
/* getopt: the caller controls continuation and printing */
while ((c = getopt_long(argc, argv, "vo:", longopts, NULL)) != -1) {
    if (c == '?') {
        fprintf(stderr, "invalid option\n");
        return 1;
    }
}
```

```c
/* optix: one check after parsing */
struct optix_result *r = optix_parse(p, argc, argv);
if (optix_result_error_code(r) != OPTIX_OK) {
    fprintf(stderr, "%s\n", optix_result_error(r));
    return 1;
}
```

| Situation | getopt_long | optix |
| --- | --- | --- |
| Unknown option | `?`, caller prints; `optopt` holds the letter | `OPTIX_ERROR_UNKNOWN`; message includes a did-you-mean hint |
| Ambiguous prefix | `?`, message printed unless `opterr=0` | `OPTIX_ERROR_AMBIGUOUS_OPTION`; message lists the candidates |
| Unique abbreviation | accepted | `OPTIX_ERROR_ABBREVIATED_OPTION`; scanning continues but the result fails |
| Zero-argument option with `=` | `?` | `OPTIX_ERROR_UNEXPECTED_ARGUMENT` |

Only the abbreviation and ambiguity paths continue scanning; an unknown
option stops immediately. In all cases, check the result once after
`optix_parse()` rather than testing each token.

`optix` does not print most parse errors itself. It stores the message in the
result; the application decides whether and where to print it. The abbreviation
warning is the exception: it is written to stderr when it is detected.

## Difference 8: global state versus a result object

`getopt` keeps `optind`, `optarg`, and `optopt` in global state. Nested or
repeated parsing needs `optind = 1` (or `0` on some platforms), and two threads
cannot use the global iterator safely.

`optix` returns an independent `optix_result`:

```c
struct optix_result *first = optix_parse(p, argc1, argv1);
struct optix_result *second = optix_parse(p, argc2, argv2);
/* Values are read from each result; no global index is involved. */
```

| getopt | optix |
| --- | --- |
| `optarg` | `optix_get_string()` / typed getters by destination key |
| `optind` positional loop | `optix_add_positional()` plus `optix_get_count()` and `optix_get_string_at()` |
| `optopt` | option name in the diagnostic, where applicable |
| `opterr = 0` | do not print `optix_result_error()`; the message is still stored |
| `optind = 1` reset | not needed; each parse has its own result |

`getopt` may permute `argv`; optix never modifies the array or the strings.

## Difference 9: repeated options and validation

`getopt` returns each occurrence, so accumulation is manual. `optix` can
accumulate in the result.

```bash
prog -vvv
```

```c
/* getopt */
case 'v': verbose_count++; break;

/* optix: OPTIX_COUNT */
int verbose_count = optix_get_int(r, "verbose");
```

```bash
prog -I include -I vendor
```

```c
/* optix: OPTIX_APPEND */
size_t count = optix_get_count(r, "include");
for (size_t i = 0; i < count; i++)
    printf("%s\n", optix_get_string_at(r, "include", i));
```

Typing and validation are not part of `getopt`:

```bash
prog --count abc
# getopt: optarg = "abc"; atoi() silently yields 0 unless you check
# optix: OPTIX_TYPE_INT rejects it with OPTIX_ERROR_INVALID_VALUE
```

`optix` also supports required options, choices, range validators, environment
fallbacks, config files, response files, subcommands, and help/JSON/manpage
output; `getopt` leaves all of these to the application.

## Replacing a getopt loop

The two programs at the top of this page are equivalent in behavior for the
common cases. The mapping is:

| getopt / getopt_long | optix |
| --- | --- |
| `getopt_long()` plus `switch` | `optix_add_option()` then `optix_parse()` and `optix_get_*()` |
| `optarg` | value by destination key |
| `optind` positional loop | `optix_add_positional()` plus typed getters |
| `'?'` or `':'` from `getopt` | `optix_result_error_code()` and `optix_result_error()` |
| Manual repeat handling | `OPTIX_APPEND` or `OPTIX_COUNT` |
| Manual range checks | `OPTIX_TYPE_*`, choices, validators |
| `getenv()` fallback | `optix_option_set_env()` and `optix_load_config()` |
| Hand-written usage text | `optix_print_help()` (opt-in; no automatic `-h`) |
| `optind = 1` before a second parse | one result per parse; no reset |

A porting checklist:

1. Declare every short and long name; there is no abbreviation fallback.
2. Replace `-o=value` with `-o value` or `-ovalue` if the command line must be
   portable.
3. Add `--` before negative positional values only if they could collide with a
   declared short option that is a digit.
4. Replace each `case` with a destination key and a getter.
5. Replace manual accumulation with `OPTIX_COUNT` or `OPTIX_APPEND`.
6. Replace `opterr` handling with one check of `optix_result_error()`.
7. Do not rely on `getopt_long_only` or on POSIX stop-at-first-positional.

## Error-code mapping

| getopt result | optix error |
| --- | --- |
| `?` for an unknown option | `OPTIX_ERROR_UNKNOWN` |
| `?` for an ambiguous prefix | `OPTIX_ERROR_AMBIGUOUS_OPTION` |
| `?` or `:` for a missing value | `OPTIX_ERROR_MISSING_ARGUMENT` |
| `?` for an argument on a no-argument option | `OPTIX_ERROR_UNEXPECTED_ARGUMENT` |
| accepted unique prefix | `OPTIX_ERROR_ABBREVIATED_OPTION` |
| optional option not first in a cluster | `OPTIX_ERROR_OPTION_NOT_STANDALONE` |

`getopt` returns a character and leaves the message to you. `optix` returns a
stable code and stores a message; both are available from the result after one
parse.

## Related documentation

- [Options](./options) — the `=` rules in detail
- [Error handling](./error-handling) — reading and printing diagnostics
- [API: options](../api/options) — option registration and syntax
- [Complete usage guide](./usage-guide) — the full syntax matrix
