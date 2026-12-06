---
title: Complete Usage Guide
description: A verified, example-driven guide to every optix feature, from installation to advanced extensions
---

# Complete Usage Guide

This guide is the practical companion to the [API reference](../api/overview). Every example below uses the public API as it is implemented in this release, and every C example is a complete program that can be compiled and run.

> [!IMPORTANT]
> optix does **not** install `-h` / `--help` automatically. Add your own help option and call `optix_print_help()` yourself. See [Help, usage, and version output](#help-usage-and-version-output).

## Contents

- [1. Install and link](#_1-install-and-link)
- [2. The five-step lifecycle](#_2-the-five-step-lifecycle)
- [3. Options and argument syntax](#_3-options-and-argument-syntax)
- [4. Positional arguments](#_4-positional-arguments)
- [5. Types and value access](#_5-types-and-value-access)
- [6. Actions](#_6-actions)
- [7. Defaults, required options, and choices](#_7-defaults-required-options-and-choices)
- [8. Validators](#_8-validators)
- [9. Groups and mutual exclusion](#_9-groups-and-mutual-exclusion)
- [10. Subcommands](#_10-subcommands)
- [11. Callbacks](#_11-callbacks)
- [12. Help, usage, and version output](#help-usage-and-version-output)
- [13. Error handling](#_13-error-handling)
- [14. Environment variables and configuration files](#_14-environment-variables-and-configuration-files)
- [15. Response files](#_15-response-files)
- [16. Shell completion](#_16-shell-completion)
- [17. Unicode](#_17-unicode)
- [18. Custom allocators](#_18-custom-allocators)
- [19. Colored output](#_19-colored-output)
- [20. Thread safety](#_20-thread-safety)
- [21. Lazy defaults](#_21-lazy-defaults)
- [22. Batch registration](#_22-batch-registration)
- [23. JSON export](#_23-json-export)
- [24. Man page generation](#_24-man-page-generation)
- [25. Internationalization](#_25-internationalization)
- [26. Custom type registration](#_26-custom-type-registration)
- [27. C++ wrapper](#_27-c-wrapper)
- [28. Version queries](#_28-version-queries)
- [29. Testing a parser](#_29-testing-a-parser)
- [30. Current limitations](#_30-current-limitations)
- [31. Differences from getopt and getopt_long](#_31-differences-from-getopt-and-getopt-long)

## 1. Install and link

### From source with CMake

```bash
git clone https://github.com/hexminds/optix.git
cmake -S optix -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake --install build --prefix /path/to/prefix
```

### As a project dependency

```cmake
include(FetchContent)
FetchContent_Declare(optix
  GIT_REPOSITORY https://github.com/hexminds/optix.git
  GIT_TAG v0.1.0)
FetchContent_MakeAvailable(optix)

target_link_libraries(myapp PRIVATE optix::static)  # or optix::optix for the shared library
```

After installation, use `find_package`:

```cmake
find_package(optix CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE optix::optix)   # shared
# target_link_libraries(myapp PRIVATE optix::static) # static
```

With pkg-config:

```bash
cc myapp.c -o myapp $(pkg-config --cflags --libs optix)
```

The umbrella header is `<optix/optix.h>`. The C++ wrapper is a separate header, `<optix/optix.hpp>`, and requires C++20.

## 2. The five-step lifecycle

Every program follows the same shape: create a parser, define arguments, parse, read values, free both objects.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  /* 1. Create */
  struct optix *parser = optix_new("copy", "Copy one file");

  /* 2. Define */
  struct optix_option *verbose =
      optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Enable verbose output", "verbose");
  optix_option_set_action(verbose, OPTIX_STORE_TRUE);
  optix_add_option(parser, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Output file", "output");
  optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Input file", "input");

  /* 3. Parse */
  struct optix_result *result = optix_parse(parser, argc, argv);
  if (!result) {
    optix_free(parser);
    return 1;
  }
  if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    optix_result_free(result);
    optix_free(parser);
    return 1;
  }

  /* 4. Read */
  const char *input = optix_get_string(result, "input");
  const char *output = optix_get_string(result, "output");
  printf("input=%s output=%s verbose=%s\n",
         input ? input : "(none)",
         output ? output : "(none)",
         optix_get_bool(result, "verbose") ? "true" : "false");

  /* 5. Free */
  optix_result_free(result);
  optix_free(parser);
  return 0;
}
```

```bash
./copy -v -o out.txt in.txt
# input=in.txt output=out.txt verbose=true
```

The last argument to `optix_add_option()` / `optix_add_positional()` is the **destination key** used by `optix_get_*()`, not the help metavar. Use `optix_option_set_metavar()` if you want a different placeholder in help output.

## 3. Options and argument syntax

Options may have a short name, a long name, or both. Pass `0` for no short name and `NULL` for no long name.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("syntax", "Option syntax demo");

  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose output", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);
  struct optix_option *o =
      optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Output file", "output");
  optix_option_set_metavar(o, "FILE");
  optix_add_option(p, 0, "color", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Color mode", "color"); /* long form only */

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  printf("verbose=%d output=%s color=%s\n",
         optix_get_bool(r, "verbose"),
         optix_get_string(r, "output") ? optix_get_string(r, "output") : "-",
         optix_get_string(r, "color") ? optix_get_string(r, "color") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./syntax -o out.txt --color=auto -v
./syntax -v -o out.txt
./syntax -v --color auto
./syntax -- -o             # everything after -- is positional
```

- `--name=value` is accepted for long options.
- A bare `--` ends option scanning: everything after it is positional, even `-t`, `-5`, or `--tag=x` that would otherwise be read as an option.
- A token that is entirely a number and names no declared short option is positional without `--`: `-5`, `-0.5`, `-.5`, `-1`, `-1.44`, and `-1e3` all fill a positional slot; `-- -1.44` is the explicit spelling. Typos stay errors (`-q`, `-5x`, `-inf`), a number with no free slot reports `unexpected positional argument`, and declaring `'1'` as a short option restores the option reading.
- Short flags can be combined (`-vv`), and a short option with a value accepts `-oFILE`.
- In a cluster, the first letter that needs a value consumes the rest of the word; if it is the last letter, it takes the next token. With `-a` (no value) and `-b FILE`, `-ab 1`, `-ab1`, and `-ab=1` all set `a` and store `1` in `b`. With `-b` first, `-ba 1` stores `a` in `b` and leaves `1` as a positional. A word ending in a value-taking option with no following token fails with `option requires an argument`.
- An option with `OPTIX_NARGS_QUESTION` does not join a cluster: it must be the first letter of its word, takes the rest of the word (or the text after `=`), and never consumes the next token. `-t` means no value, `-t=` means empty, and `-vt` is rejected with `OPTIX_ERROR_OPTION_NOT_STANDALONE`.
- A zero-argument option with the default `OPTIX_STORE` action does **not** become a boolean `true`; set `OPTIX_STORE_TRUE` (or `OPTIX_COUNT`) explicitly. Such an option accepts only its bare form: `--verbose=1` and `-v=1` fail with `OPTIX_ERROR_UNEXPECTED_ARGUMENT`.

The full set of forms, assuming `-v` is a flag, `-o`/`-b` take a value, and `-t`/`--tag` have an optional value:

| Form | Meaning | Example |
| --- | --- | --- |
| `-v` | short flag | `-v` |
| `-o FILE` | short option, value in the next token | `-o out.txt` |
| `-oFILE` | short option, value attached to the word | `-oout.txt` |
| `-o=FILE` | short option, one leading `=` stripped | `-o=out.txt` stores `out.txt` |
| `-ab 1` / `-ab1` / `-ab=1` | cluster; the trailing value-taking option gets `1` | `a` set, `b=1` |
| `--output FILE` | long option, value in the next token | `--output out.txt` |
| `--output=FILE` | long option, value attached with `=` | `--output=out.txt` |
| `--tag` / `--tag=` / `--tag=FILE` | optional long value: absent, empty, or `FILE` | `--tag=auto` |
| `-t` / `-tFILE` / `-t=` | optional short value: absent, attached, or empty | `-tauto` |
| `--` | end of option scanning | `-- -5` |
| `--verbose=1` | zero-argument option with attached text: rejected | `OPTIX_ERROR_UNEXPECTED_ARGUMENT` |
| `-1`, `-1.44` | negative positional when `'1'` is not declared | `prog -1.44` |
| `prog input.txt -v` | option after a positional (GNU-style) | `v` is set |

Name lookup happens before the numeric rule: declaring `-1` or `-o` changes how the matching token is read.

## 4. Positional arguments

Positional arguments are consumed in registration order. `OPTIX_NARGS_1` is required; `OPTIX_NARGS_QUESTION` and `OPTIX_NARGS_STAR` are optional.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("files", "Positional arguments demo");
  optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Source file", "src");
  optix_add_positional(p, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                       "Destination file", "dst");
  optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                       "Extra files", "extra");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  const char *dst = optix_get_string(r, "dst");
  printf("src=%s dst=%s\n", optix_get_string(r, "src"), dst ? dst : "(none)");
  size_t n = optix_get_count(r, "extra");
  for (size_t i = 0; i < n; i++) {
    printf("extra[%zu]=%s\n", i, optix_get_string_at(r, "extra", i));
  }
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./files a.txt b.txt c.txt d.txt
# src=a.txt dst=b.txt
# extra[0]=c.txt
# extra[1]=d.txt
```

## 5. Types and value access

| Type | Getter | Accepted values |
| --- | --- | --- |
| `OPTIX_TYPE_NONE` | `optix_get_bool` | no value; pair with `OPTIX_STORE_TRUE` |
| `OPTIX_TYPE_STRING` | `optix_get_string` | any UTF-8 bytes |
| `OPTIX_TYPE_INT` | `optix_get_int` | signed decimal |
| `OPTIX_TYPE_UINT` | `optix_get_uint` | unsigned decimal |
| `OPTIX_TYPE_FLOAT` | `optix_get_float` | floating point |
| `OPTIX_TYPE_DOUBLE` | `optix_get_double` | floating point |
| `OPTIX_TYPE_BOOL` | `optix_get_bool` | `true/false`, `1/0`, `yes/no`, `on/off` |
| `OPTIX_TYPE_ENUM` | `optix_get_enum` | one of the configured choices |

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("types", "Type demo");

  struct optix_option *flag =
      optix_add_option(p, 'f', "flag", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Boolean switch", "flag");
  optix_option_set_action(flag, OPTIX_STORE_TRUE);
  optix_add_option(p, 's', "str", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "String", "str");
  optix_add_option(p, 'i', "int", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Integer", "int");
  optix_add_option(p, 'u', "uint", OPTIX_NARGS_1, OPTIX_TYPE_UINT, "Unsigned", "uint");
  optix_add_option(p, 'r', "ratio", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Float", "ratio");
  optix_add_option(p, 'd', "double", OPTIX_NARGS_1, OPTIX_TYPE_DOUBLE, "Double", "double");
  optix_add_option(p, 'b', "bool", OPTIX_NARGS_1, OPTIX_TYPE_BOOL, "Bool", "bool");

  const char *choices[] = {"json", "csv", "text"};
  struct optix_option *fmt =
      optix_add_option(p, 'F', "format", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Format", "format");
  optix_option_set_choices(fmt, choices, 3);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  printf("flag=%d str=%s int=%d uint=%u\n",
         optix_get_bool(r, "flag"),
         optix_get_string(r, "str") ? optix_get_string(r, "str") : "-",
         optix_get_int(r, "int"), optix_get_uint(r, "uint"));
  printf("ratio=%.2f double=%.3f bool=%d format=%s\n",
         optix_get_float(r, "ratio"), optix_get_double(r, "double"),
         optix_get_bool(r, "bool"),
         optix_get_enum(r, "format") ? optix_get_enum(r, "format") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./types -f -s hello -i -42 -u 7 -r 0.5 -d 3.14159 -b yes -F json
# flag=1 str=hello int=-42 uint=7
# ratio=0.50 double=3.142 bool=1 format=json
```

## 6. Actions

Actions control what happens when an option is matched.

| Action | Effect | Read with |
| --- | --- | --- |
| `OPTIX_STORE` | Store the value (default) | matching getter |
| `OPTIX_STORE_CONST` | Store the value set by `optix_option_set_const()` | `optix_get_string` |
| `OPTIX_STORE_TRUE` | Set boolean true | `optix_get_bool` |
| `OPTIX_STORE_FALSE` | Set boolean false | `optix_get_bool` |
| `OPTIX_APPEND` | Append each occurrence to a list | `optix_get_count` / `optix_get_string_at` |
| `OPTIX_COUNT` | Increment an integer per occurrence | `optix_get_int` |
| `OPTIX_EXTEND` | Append values from a multi-value occurrence | `optix_get_count` |
| `OPTIX_HELP` | Reserved; currently does not print help | see section 12 |
| `OPTIX_VERSION` | Prints the library version but does not stop parsing | see section 12 |

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("actions", "Action demo");

  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);
  struct optix_option *q =
      optix_add_option(p, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Quiet", "quiet");
  optix_option_set_action(q, OPTIX_STORE_FALSE);
  struct optix_option *c =
      optix_add_option(p, 'c', "color", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Color mode", "color");
  optix_option_set_action(c, OPTIX_STORE_CONST);
  optix_option_set_const(c, "always");
  struct optix_option *d =
      optix_add_option(p, 'd', "debug", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Debug level", "debug");
  optix_option_set_action(d, OPTIX_COUNT);
  struct optix_option *I =
      optix_add_option(p, 'I', "include", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Include path", "include");
  optix_option_set_action(I, OPTIX_APPEND);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  printf("verbose=%d quiet=%d color=%s debug=%d\n",
         optix_get_bool(r, "verbose"), optix_get_bool(r, "quiet"),
         optix_get_string(r, "color") ? optix_get_string(r, "color") : "-",
         optix_get_int(r, "debug"));
  size_t n = optix_get_count(r, "include");
  for (size_t i = 0; i < n; i++) {
    printf("include[%zu]=%s\n", i, optix_get_string_at(r, "include", i));
  }
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./actions -v -ddd -I /src -I /usr/include --color
# verbose=1 quiet=0 color=always debug=3
# include[0]=/src
# include[1]=/usr/include
```

## 7. Defaults, required options, and choices

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("config", "Constraint demo");

  struct optix_option *out =
      optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Output file", "output");
  optix_option_set_default(out, "result.txt");
  optix_option_set_metavar(out, "FILE");

  struct optix_option *token =
      optix_add_option(p, 't', "token", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "API token", "token");
  optix_option_set_required(token, true);

  const char *modes[] = {"fast", "safe", "exact"};
  struct optix_option *mode =
      optix_add_option(p, 'm', "mode", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Mode", "mode");
  optix_option_set_choices(mode, modes, 3);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("output=%s token=%s mode=%s\n",
         optix_get_string(r, "output"), optix_get_string(r, "token"),
         optix_get_enum(r, "mode") ? optix_get_enum(r, "mode") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./config --token abc --mode safe
# output=result.txt token=abc mode=safe
./config --token abc --mode wrong
# Error: invalid choice 'wrong' (choose from fast, safe, exact)
```

## 8. Validators

A validator has the signature `bool (*)(const char *value, char *error_buf, size_t size)`. Built-in helpers cover integer/float ranges and glob-style patterns.

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static bool validate_prefix(const char *value, char *error_buf, size_t size)
{
  if (strncmp(value, "app-", 4) != 0) {
    snprintf(error_buf, size, "must start with 'app-'");
    return false;
  }
  return true;
}

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("validators", "Validator demo");

  struct optix_option *name =
      optix_add_option(p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Name", "name");
  optix_option_set_validator(name, validate_prefix);

  struct optix_option *level =
      optix_add_option(p, 'l', "level", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                       "Level (1-10)", "level");
  optix_option_set_range_int(level, 1, 10);

  struct optix_option *file =
      optix_add_option(p, 'f', "file", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Output file (*.txt)", "file");
  optix_option_set_pattern(file, "*.txt");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("name=%s level=%d file=%s\n",
         optix_get_string(r, "name"), optix_get_int(r, "level"),
         optix_get_string(r, "file") ? optix_get_string(r, "file") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./validators --name app-a --level 5 --file out.txt
# name=app-a level=5 file=out.txt
./validators --name app-a --level 50 --file out.txt
# Error: value 50 out of range [1, 10]
```

`optix_option_set_range_float()` and `optix_validate_nonempty()` are also available.

## 9. Groups and mutual exclusion

Groups only change help layout. A mutex enforces that at most one of its options is present.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("groups", "Group demo");

  struct optix_group *io = optix_add_group(p, "I/O options", "Input and output");
  struct optix_option *in =
      optix_add_option(p, 'i', "input", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Input file", "input");
  struct optix_option *out =
      optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Output file", "output");
  optix_group_add_option(io, in);
  optix_group_add_option(io, out);

  struct optix_mutex *m = optix_add_mutex(p, NULL);
  struct optix_option *fast =
      optix_add_option(p, 'f', "fast", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Fast mode", "fast");
  optix_option_set_action(fast, OPTIX_STORE_TRUE);
  struct optix_option *slow =
      optix_add_option(p, 's', "slow", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Slow mode", "slow");
  optix_option_set_action(slow, OPTIX_STORE_TRUE);
  optix_mutex_add_option(m, fast);
  optix_mutex_add_option(m, slow);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("fast=%d slow=%d\n", optix_get_bool(r, "fast"), optix_get_bool(r, "slow"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./groups -i a.txt -f
# fast=1 slow=0
./groups -f -s
# Error: conflicting options in mutually exclusive group
```

## 10. Subcommands

Each subcommand owns a parser. Its parsed values are copied into the parent result.

```c
#include <optix/optix.h>
#include <stdio.h>

static int did_commit = 0;
static int did_push = 0;

static void on_commit(struct optix *parser, void *data)
{
  (void)parser;
  (void)data;
  did_commit = 1;
}

static void on_push(struct optix *parser, void *data)
{
  (void)parser;
  (void)data;
  did_push = 1;
}

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("gitlike", "Mini VCS");
  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);

  struct optix_command *commit = optix_add_command(p, "commit", "Record changes", on_commit);
  optix_add_positional(optix_command_get_parser(commit), OPTIX_NARGS_1,
                       OPTIX_TYPE_STRING, "Message", "message");
  struct optix_command *push = optix_add_command(p, "push", "Upload changes", on_push);
  optix_add_option(optix_command_get_parser(push), 'r', "remote", OPTIX_NARGS_1,
                   OPTIX_TYPE_STRING, "Remote name", "remote");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("commit=%d push=%d verbose=%d message=%s remote=%s\n",
         did_commit, did_push, optix_get_bool(r, "verbose"),
         optix_get_string(r, "message") ? optix_get_string(r, "message") : "-",
         optix_get_string(r, "remote") ? optix_get_string(r, "remote") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./gitlike -v commit "initial import"
# commit=1 push=0 verbose=1 message=initial import remote=-
./gitlike push --remote origin
# commit=0 push=1 verbose=0 message=- remote=origin
```

Callbacks receive the parser and the `data` pointer supplied at registration time. They fire while the option or subcommand is matched, not after parsing finishes.

## 11. Callbacks

```c
#include <optix/optix.h>
#include <stdio.h>

static int saw_flag = 0;

static void on_flag(struct optix *parser, void *data)
{
  (void)parser;
  saw_flag += *((int *)data);
}

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("callback", "Callback demo");
  int step = 2;
  struct optix_option *f =
      optix_add_option(p, 'f', "flag", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Trigger callback", "flag");
  optix_option_set_action(f, OPTIX_STORE_TRUE);
  optix_option_set_callback(f, on_flag, &step);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("saw_flag=%d\n", saw_flag);
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./callback -f -f
# saw_flag=4
```

## Help, usage, and version output

optix never adds `-h` / `--help` for you. Register it as a `OPTIX_STORE_TRUE` option and call the formatter after a successful parse. `OPTIX_HELP` is reserved and currently prints nothing; `OPTIX_VERSION` prints the library version but does not terminate parsing.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("helppdemo", "Help formatting demo");
  optix_set_epilog(p, "Report bugs to bugs@example.com");

  struct optix_option *h =
      optix_add_option(p, 'h', "help", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Show this help", "help");
  optix_option_set_action(h, OPTIX_STORE_TRUE);
  struct optix_option *V =
      optix_add_option(p, 'V', "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Show version", "version");
  optix_option_set_action(V, OPTIX_STORE_TRUE);
  optix_add_positional(p, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                       "Input file", "input");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  if (optix_get_bool(r, "help")) {
    optix_print_help(p);
  } else if (optix_get_bool(r, "version")) {
    optix_print_version(p);
  } else {
    printf("input=%s\n",
           optix_get_string(r, "input") ? optix_get_string(r, "input") : "-");
  }
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./helppdemo --help            # prints generated usage, options, and epilog
./helppdemo --version         # prints 0.1.0
./helppdemo [OPTIONS] FILE    # optix_print_usage(p) can be called at any time
```

`optix_set_prefix_chars(p, "/")` switches to slash-style options. `optix_set_usage()` stores a custom string but the current formatter still generates the usage line automatically; shape it with `optix_set_prog()` and `optix_option_set_metavar()` instead.

## 13. Error handling

`optix_parse()` always returns a result object (except on allocation failure). Check the code before reading values. Long options produce a "did you mean" hint for close matches.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("errors", "Error handling demo");
  optix_add_option(p, 'c', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count", "count");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r) {
    fprintf(stderr, "Error: out of memory\n");
    optix_free(p);
    return 1;
  }

  optix_error_code code = optix_result_error_code(r);
  if (code != OPTIX_OK) {
    fprintf(stderr, "Error %d (%s): %s\n", (int)code,
            optix_error_string(code), optix_result_error(r));
    optix_print_usage(p);
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  printf("count=%d\n", optix_get_int(r, "count"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./errors --count abc
# Error 4 (invalid value): invalid integer value 'abc'
./errors --cont 3
# Error 1 (unknown error): unknown option '--cont', did you mean '--count'?
```

## 14. Environment variables and configuration files

Environment variables override config-file values; command-line arguments override both. Load configuration before freezing the parser.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("settings", "Env and config demo");
  optix_set_env_prefix(p, "SETTINGS");

  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Output file", "output");
  struct optix_option *t =
      optix_add_option(p, 't', "timeout", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                       "Timeout", "timeout");
  optix_option_set_env(t, "APP_TIMEOUT"); /* explicit name overrides prefix */

  if (optix_load_config(p, "settings.conf") != OPTIX_OK) {
    fprintf(stderr, "Error: cannot load settings.conf\n");
    optix_free(p);
    return 1;
  }

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("output=%s timeout=%d\n",
         optix_get_string(r, "output") ? optix_get_string(r, "output") : "-",
         optix_get_int(r, "timeout"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```text
# settings.conf
output = from-file.txt
timeout = 10
```

```bash
SETTINGS_OUTPUT=from-env.txt APP_TIMEOUT=20 ./settings settings.conf
# output=from-env.txt timeout=20
SETTINGS_OUTPUT=from-env.txt APP_TIMEOUT=20 ./settings settings.conf --output cli.txt
# output=cli.txt timeout=20
```

The config format is `name = value`, one entry per line. Lines beginning with `#` are comments and `[section]` headers are ignored. With prefix `SETTINGS`, option `--output-file` maps to `SETTINGS_OUTPUT_FILE`.

## 15. Response files

Enable a prefix character and pass `@filename` to expand whitespace-separated tokens from a file. `#` starts a comment.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("response", "Response file demo");
  optix_set_fromfile_prefix_chars(p, "@");

  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Output", "output");
  optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Inputs", "inputs");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("verbose=%d output=%s inputs=%zu\n", optix_get_bool(r, "verbose"),
         optix_get_string(r, "output") ? optix_get_string(r, "output") : "-",
         optix_get_count(r, "inputs"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```text
# args.rsp
--verbose --output result.txt
a.txt b.txt
```

```bash
./response @args.rsp
# verbose=1 output=result.txt inputs=2
```

## 16. Shell completion

```c
#include <optix/optix.h>
#include <string.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("complete", "Completion demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");

  if (argc > 2 && strcmp(argv[1], "--completion") == 0) {
    if (strcmp(argv[2], "zsh") == 0)
      optix_complete_zsh(p, argc, argv);
    else if (strcmp(argv[2], "fish") == 0)
      optix_complete_fish(p, argc, argv);
    else if (strcmp(argv[2], "powershell") == 0)
      optix_complete_powershell(p, argc, argv);
    else
      optix_complete_bash(p, argc, argv);
    optix_free(p);
    return 0;
  }

  struct optix_result *r = optix_parse(p, argc, argv);
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./complete --completion bash > complete.bash
source complete.bash
```

Pass `"bash"`, `"zsh"`, `"fish"`, or `"powershell"` as the argument for the desired shell script.

### Full-name-only completion

Parsing never applies an abbreviated long option. A spelling that is not an exact registered name prints a warning to stderr, sets a diagnostic code, and continues parsing so later options are still examined. A unique prefix sets `OPTIX_ERROR_ABBREVIATED_OPTION`; multiple matches set `OPTIX_ERROR_AMBIGUOUS_OPTION` and list every candidate. Check `optix_result_error_code()` and do not execute the command when it is not `OPTIX_OK`.

```c
const char *matches[16];
size_t n = optix_complete_matches(p, "--nam", matches, 16);
/* n == 1, matches[0] == "--name" */
```

Returned pointers stay valid until the next call to `optix_complete_matches()`; copy them if they must be retained. The `completion` example combines this helper with the warning policy:

```bash
./completion --completion --nam
# --name
./completion --completion
# --name
# --port
# --verbose
# --version
./completion --nam foo
# complete-demo: warning: option '--nam' is abbreviated; use '--name'
# error: option '--nam' is abbreviated; use '--name'
./completion --name foo --port 80
# name=foo
# port=80
```

## 17. Unicode

All optix strings are UTF-8 byte strings and are stored unchanged. `optix_utf8_strlen()` counts Unicode code points, not terminal columns; it does not implement East Asian display width.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("unicode-demo", "UTF-8 demo");
  optix_add_option(p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Name", "name");

  printf("code points in two accented letters: %zu\n",
         optix_utf8_strlen("\xc3\xa9\xc3\xa9"));

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("name=%s\n", optix_get_string(r, "name") ? optix_get_string(r, "name") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./unicode-demo --name $'caf\xc3\xa9'
# code points in two accented letters: 2
```

On Windows, use a UTF-8 terminal code page (`chcp 65001`) for correct display. optix does not validate that input byte strings are well-formed UTF-8.

## 18. Custom allocators

Set the default allocator before creating parsers, keep the allocator object alive for the whole process, and restore the built-in allocator before exit.

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

static size_t allocations = 0;

static void *counting_alloc(size_t size, void *user_data)
{
  (void)user_data;
  allocations++;
  return malloc(size);
}

static void counting_free(void *ptr, void *user_data)
{
  (void)user_data;
  free(ptr);
}

int main(int argc, const char **argv)
{
  static optix_allocator allocator = {counting_alloc, counting_free, NULL};
  optix_set_default_allocator(&allocator);

  struct optix *p = optix_new("alloc", "Allocator demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
  struct optix_result *r = optix_parse(p, argc, argv);

  printf("allocations=%zu output=%s\n", allocations,
         (r && optix_get_string(r, "output")) ? optix_get_string(r, "output") : "-");
  optix_result_free(r);
  optix_free(p);
  optix_set_default_allocator(NULL);
  return 0;
}
```

The default allocator is global state and is not thread-safe. Do not change it while any parser or result is alive. In this release, do not combine a custom default allocator with the global type registry or i18n registry (see [Current limitations](#_30-current-limitations)).

### 18.1 Opt-in arena

An arena groups parser allocations into one ownership domain. Unlike the global allocator, it is intended to be reset between batches of work. Create it, pass its allocator view to the library, and destroy it after every parser and result is freed.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void)
{
  optix_arena *arena = optix_arena_create(64 * 1024);
  optix_set_default_allocator(optix_arena_allocator(arena));

  struct optix *p = optix_new("arena", "Arena demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
  const char *argv[] = {"arena", "--output", "file.txt"};
  struct optix_result *r = optix_parse(p, 3, argv);
  printf("%s\n", optix_get_string(r, "output"));

  optix_result_free(r);
  optix_free(p);
  optix_set_default_allocator(NULL);
  optix_arena_destroy(arena);
  return 0;
}
```

`optix_arena_reset()` keeps one block and discards all allocations made since creation or the previous reset. Never reset or destroy an arena while a parser or result created from it is still alive. The arena is not thread-safe, and its `free` callback is a no-op.

## 19. Colored output

Color support is opt-in and writes ANSI sequences (or Win32 equivalents) through `optix_print_colored()`.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void)
{
  optix_color_enable(1);
  printf("enabled=%d\n", optix_color_enabled());
  optix_print_colored(stdout, "success", OPTIX_COLOR_GREEN);
  optix_print_colored(stderr, "warning", OPTIX_COLOR_YELLOW);
  printf("\n");
  optix_color_enable(0);
  return 0;
}
```

## 20. Thread safety

A parser is not thread-safe while it is being configured. Freeze it first, then use `optix_parse_threadsafe()` from multiple threads; each thread owns its result.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("threads", "Frozen parser demo");
  optix_add_option(p, 'i', "id", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Worker id", "id");
  optix_freeze(p);

  printf("frozen=%d\n", optix_is_frozen(p));
  struct optix_result *r = optix_parse_threadsafe(p, argc, argv);
  if (!r) {
    printf("parse_threadsafe rejected an unfrozen parser\n");
    optix_free(p);
    return 1;
  }
  printf("id=%d\n", optix_get_int(r, "id"));
  optix_result_free(r);
  return 0;
}
```

Note that `optix_free()` is a no-op on a frozen parser, and that mutating functions become no-ops after freezing. If you need per-run cleanup, give each thread its own parser instead.

## 21. Lazy defaults

A lazy default is computed only when the option is absent from the command line. The callback returns a string that optix copies into the result.

```c
#include <optix/optix.h>
#include <stdio.h>

static const char *make_default(void *user_data)
{
  static char buffer[32];
  int base = *((int *)user_data);
  snprintf(buffer, sizeof(buffer), "host-%d", base);
  return buffer;
}

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("lazy", "Lazy default demo");
  int base = 7;
  struct optix_option *host =
      optix_add_option(p, 'H', "host", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Host name", "host");
  optix_option_set_lazy_default(host, make_default, &base);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("host=%s\n", optix_get_string(r, "host") ? optix_get_string(r, "host") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./lazy
# host=host-7
./lazy --host other
# host=other
```

## 22. Batch registration

`optix_option_def` lets you register many similar options in one call. Field order is: short name, long name, destination, help, metavar, default value, nargs, type, action, required.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("batch", "Batch registration demo");
  optix_option_def defs[] = {
      {'v', "verbose", "verbose", "Verbose", NULL, NULL,
       OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_STORE_TRUE, false},
      {'q', "quiet", "quiet", "Quiet", NULL, NULL,
       OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_STORE_TRUE, false},
      {'j', "jobs", "jobs", "Parallel jobs", "N", "4",
       OPTIX_NARGS_1, OPTIX_TYPE_INT, OPTIX_STORE, false},
  };
  if (optix_add_options_batch(p, defs, sizeof(defs) / sizeof(defs[0])) != 0) {
    fprintf(stderr, "Error: batch registration failed\n");
    optix_free(p);
    return 1;
  }

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("verbose=%d quiet=%d jobs=%d\n", optix_get_bool(r, "verbose"),
         optix_get_bool(r, "quiet"), optix_get_int(r, "jobs"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./batch -v -j 8
# verbose=1 quiet=0 jobs=8
```

## 23. JSON export

Export either the parser schema or the parsed values to a `FILE *`, or to a named file.

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("jsondemo", "JSON export demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");

  if (argc > 1 && strcmp(argv[1], "--schema") == 0) {
    optix_export_json_schema(p, stdout);
    optix_free(p);
    return 0;
  }

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  optix_export_json_values(r, stdout);
  printf("\n");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./jsondemo --schema        # prints the parser schema
./jsondemo --output a.txt  # prints the parsed values as JSON
```

`optix_export_json_schema_file()` and `optix_export_json_values_file()` write to a path instead of a stream.

## 24. Man page generation

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void)
{
  struct optix *p = optix_new("manual", "A tiny command");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Output file", "output");
  optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file", "input");
  optix_generate_manpage(p, stdout);
  optix_free(p);
  return 0;
}
```

```bash
./manual > manual.1
man ./manual.1
```

`optix_generate_manpage_file(p, "manual.1")` writes directly to a file.

## 25. Internationalization

Translations are global registrations keyed by locale. Set the active locale before printing help.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  optix_i18n_set("es", OPTIX_MSG_USAGE, "Uso");
  optix_i18n_set("es", OPTIX_MSG_OPTIONS, "Opciones");
  optix_i18n_set("es", OPTIX_MSG_POSITIONAL, "Argumentos posicionales");

  struct optix *p = optix_new("i18ndemo", "Demostracion");
  optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                   "Salida detallada", "verbose");
  optix_set_locale("es");

  struct optix_result *r = optix_parse(p, argc, argv);
  printf("locale=%s usage=%s options=%s\n", optix_get_locale(),
         optix_i18n_get(OPTIX_MSG_USAGE), optix_i18n_get(OPTIX_MSG_OPTIONS));
  optix_print_help(p);
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

The lookup order is active locale, then English, then the key string. Available keys are `OPTIX_MSG_USAGE`, `OPTIX_MSG_OPTIONS`, `OPTIX_MSG_POSITIONAL`, `OPTIX_MSG_COMMANDS`, `OPTIX_MSG_HELP`, `OPTIX_MSG_VERSION`, `OPTIX_MSG_ERROR`, `OPTIX_MSG_REQUIRED`, `OPTIX_MSG_INVALID`, `OPTIX_MSG_MISSING`, `OPTIX_MSG_UNEXPECTED`, and `OPTIX_MSG_CONFLICT`.

## 26. Custom type registration

The registration API exists, but this release does **not** dispatch registered handlers during parsing. Use `OPTIX_TYPE_STRING` with a validator or convert manually after parsing, as shown in [Validators](#_8-validators).

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static bool parse_tag(const char *value, void *output, char *error_buf, size_t size)
{
  if (strlen(value) < 2) {
    snprintf(error_buf, size, "tag too short");
    return false;
  }
  *(const char **)output = value;
  return true;
}

int main(void)
{
  if (optix_register_type("tag", parse_tag) != 0) {
    fprintf(stderr, "Error: registration failed\n");
    return 1;
  }
  printf("registered=1\n");
  optix_unregister_type("tag");
  return 0;
}
```

At most 32 custom types can be registered, and registration is not thread-safe.

## 27. C++ wrapper

Include `<optix/optix.hpp>` and use `optix_c::Parser`. It returns `std::optional` values and frees resources through RAII.

```cpp
#include <optix/optix.hpp>
#include <iostream>

int main(int argc, const char **argv)
{
  optix_c::Parser parser("cppdemo", "C++ wrapper demo");
  parser.add_option('v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                    "Verbose", "verbose")
      .action(OPTIX_STORE_TRUE)
      .required(false);
  parser.add_option('o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                    "Output file", "output")
      .metavar("FILE");
  parser.add_positional(OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file", "input");

  auto result = parser.parse(argc, argv);
  if (result.has_error()) {
    std::cerr << "Error: " << result.error() << '\n';
    return 1;
  }

  std::cout << "verbose=" << result.get_bool("verbose").value_or(false)
            << " output=" << result.get_string("output").value_or("-")
            << " input=" << result.get_string("input").value_or("-") << '\n';
  return 0;
}
```

```bash
./cppdemo -v -o out.txt in.txt
# verbose=1 output=out.txt input=in.txt
```

`Parser::add_group()` and `Parser::add_mutex()` expose the group and mutex wrappers. Compile with `cxx_std_20` or later.

## 28. Version queries

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void)
{
  int major = 0, minor = 0, patch = 0;
  optix_version(&major, &minor, &patch);
  printf("runtime=%s compile-time=%s components=%d.%d.%d\n",
         optix_version_string(), OPTIX_VERSION_STRING, major, minor, patch);
#if OPTIX_VERSION_NUM(0, 1, 0) <= OPTIX_VERSION_NUM(OPTIX_VERSION_MAJOR, OPTIX_VERSION_MINOR, OPTIX_VERSION_PATCH)
  printf("version is at least 0.1.0\n");
#endif
  return 0;
}
```

## 29. Testing a parser

Tests use vendored cmocka. Build them with `OPTIX_BUILD_TESTS=ON` and run `ctest --test-dir build --output-on-failure`. A parser test is just a normal C test:

```c
#include <optix/optix.h>
#include <stddef.h>
#include <cmocka.h>

static void test_flag_is_set(void **state)
{
  (void)state;
  struct optix *p = optix_new("test", NULL);
  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);

  const char *argv[] = {"test", "--verbose"};
  struct optix_result *r = optix_parse(p, 2, argv);

  assert_int_equal(OPTIX_OK, optix_result_error_code(r));
  assert_true(optix_get_bool(r, "verbose"));
  optix_result_free(r);
  optix_free(p);
}

int main(void)
{
  const struct CMUnitTest tests[] = {cmocka_unit_test(test_flag_is_set)};
  return cmocka_run_group_tests(tests, NULL, NULL);
}
```

Prefer a synthetic `argv` array over mutating the real process arguments, and always free the result and parser.

## 30. Current limitations

These are properties of the current implementation, not usage advice:

- No `-h` / `--help` is installed automatically; `OPTIX_HELP` is currently a no-op and `OPTIX_VERSION` prints but does not stop parsing.
- `optix_set_usage()` records a string but the formatter does not use it yet.
- The custom type registry stores handlers but does not dispatch them during parsing.
- `optix_utf8_strlen()` counts code points, not terminal display columns.
- `optix_free()` does not free a frozen parser.
- Replacing the global default allocator and then calling `optix_register_type()` or `optix_i18n_set()` can crash; keep the default allocator for programs that use those registries.
- The config reader handles `KEY = VALUE` files only; JSON, INI sections, YAML, and TOML are not parsed as configuration formats.

## 31. Differences from getopt and getopt_long

optix implements the common `getopt`/`getopt_long` command-line syntax but resolves several ambiguous cases differently and reports failures through the result object. The comparison assumes `-v` is a flag, `-o`/`--output` require a value, and `-t`/`--tag` have an optional value.

| Situation | getopt / getopt_long | optix |
| --- | --- | --- |
| Required short value | `-o file`, `-ofile` | same |
| Required short value with `=` | `-o=file` gives `"=file"` | `-o=file` gives `"file"` |
| Required long value | `--output file`, `--output=file` | same |
| Optional long value | `--tag`, `--tag=value`; never the next token | same |
| Optional short value | `-t`, `-tvalue`; never the next token | same |
| Short cluster | `-ab 1` gives `a`, `b=1` | same |
| `--` terminator | ends option scanning | same |
| Negative number | `-1` is an option unless `--` or a leading `-`/`+` in `optstring` | positional when `'1'` is not declared and the token is a number |
| No-argument long option with `=value` | error: option does not allow an argument | error: option does not take an argument |
| Unique long prefix | accepted silently | warning plus `OPTIX_ERROR_ABBREVIATED_OPTION`; value not applied; the run fails |
| Ambiguous long prefix | error | error listing the candidates; value not applied |
| Options after positionals | GNU getopt permutes; POSIX `+` stops at the first positional | options are recognized anywhere before `--` |
| Single-dash long name | `getopt_long_only` accepts it; plain `getopt` reads a short cluster | always a short cluster; no long-only mode |
| Unknown option | returns `?`; the caller decides whether to continue | `OPTIX_ERROR_UNKNOWN` with a did-you-mean hint; parsing stops |
| State | global `optind`, `optarg`, `optopt` | one `optix_result` per parse |
| Built-in features | none | types, required, choices, environment/config, response files, subcommands, help/JSON/manpage |

```bash
# The same in both
prog --output out.txt
prog --output=out.txt
prog -o out.txt
prog -oout.txt
prog -v -- -1.44
prog --verbose=1    # both reject: the option takes no argument

# optix resolves these differently
prog -o=out.txt      # optix: out.txt; getopt: =out.txt
prog -1.44           # optix: positional; getopt: option '1'
prog --out out.txt   # optix: warning + error (abbreviated), value not applied
prog input.txt -v    # optix: v is an option; POSIX getopt stops at input.txt
```

An unknown option stops parsing and keeps the first diagnostic in `optix_result`. An abbreviated long option is the exception: it sets the error but scanning continues, so the result still fails. Check `optix_result_error_code()` once, after `optix_parse()`, instead of testing each token.

### 31.1 Replacing a getopt loop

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

## Next steps

- [API reference](../api/overview) - the complete function index
- [Examples](../examples/) - short, focused walkthroughs
- [FAQ](./faq) - common questions and answers
