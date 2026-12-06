---
title: "Options API"
description: "Create and configure options and positional arguments."
---

# Options API

Creating and configuring options and positional arguments.

## Adding Options

### `optix_add_option`

```c
struct optix_option *optix_add_option(
    struct optix *parser,
    char short_name,
    const char *long_name,
    optix_nargs nargs,
    optix_type type,
    const char *help,
    const char *dest);
```

Add an optional argument. At least one of `short_name` or `long_name` must be provided.

**Parameters:**
- `short_name` — Single-character short option (e.g., 'v'), or 0
- `long_name` — Long option name without prefix (e.g., "verbose"), or NULL
- `nargs` — Number of arguments expected
- `type` — Value type
- `help` — Help text
- `dest` — Destination name (NULL for auto-generated)

**Returns:** Option pointer for further configuration, or NULL on failure.

### Optional arguments (`OPTIX_NARGS_QUESTION`)

An option registered with `OPTIX_NARGS_QUESTION` takes its value from the same argv element and never from the next one:

- `-tvalue` and `-t=value` both supply `value`; `-t` supplies no value; `-t=` supplies the empty string; `-t==value` supplies `=value`.
- Long form: `--tag=value`, `--tag=` (empty), `--tag` (no value). A following token is never consumed, so `--tag file` parses `file` as a positional.
- One leading `=` is a separator for every short option, so `-I=path` equals `-Ipath`. A value passed as a separate token is used verbatim: `-I =path` stores `=path`.
- This differs from GNU getopt, which treats the whole attached text after the option letter as the value: `-t=x` yields `"=x"`, `-t==x` yields `"==x"`, and `-t=` yields `"="`. optix removes one leading `=` instead, so the same inputs yield `"x"`, `"=x"`, and `""`. A zero-argument option accepts only its bare form: `-a=` and `-a=1` fail with `option '-a' does not take an argument`, and the long form `--verbose=1` fails with `option '--verbose' does not take an argument` (`OPTIX_ERROR_UNEXPECTED_ARGUMENT`).

| Input | optix | GNU getopt |
| --- | --- | --- |
| `-t=` | empty string | `"="` |
| `-t==x` | `"=x"` | `"==x"` |
| `-t=x` | `"x"` | `"=x"` |
| `-a=` (`a` takes no value) | `option '-a' does not take an argument` | invalid option `=` |
| `--verbose=1` (no value) | `option '--verbose' does not take an argument` | option does not allow an argument |
| `-I =path` | `"=path"` | `"=path"` |

- The option must be the first option letter of its word. `-vt` and `-vta` fail with `OPTIX_ERROR_OPTION_NOT_STANDALONE`, because both readings of such a word are valid.
- `optix_was_given()` reports whether a token supplied a destination, which separates "no value" from "never supplied". Defaults, lazy defaults, environment variables, and config-file values never count as given.

Anything after a bare `--` is a positional value, including `-t`, `-5`, and `--tag=x`. The terminator ends option scanning for the rest of that command line, or for the rest of a response file that contains it.

A token that begins with `-` is read as a short-option cluster only when its first letter names a declared short option. A token that names no declared option but is entirely a number — `-5`, `-0.5`, `-.5`, `-1`, `-1.44`, `-1e3` — is a positional value, so a positional such as a count or an offset accepts a negative number without `--`; `-- -1.44` is the explicit spelling. Every other unregistered token keeps its diagnostic: `-q`, `-5x`, and `-inf` fail with `OPTIX_ERROR_UNKNOWN`, and a numeric token that finds no free positional slot fails with `OPTIX_ERROR_UNEXPECTED_ARGUMENT`. Registering `-5` (or `'1'`) as an option restores the option reading, because a declaration always wins.

### `optix_add_positional`

```c
struct optix_option *optix_add_positional(
    struct optix *parser,
    optix_nargs nargs,
    optix_type type,
    const char *help,
    const char *dest);
```

Add a positional argument.

## Option Configuration

### `optix_option_set_default`

```c
void optix_option_set_default(struct optix_option *option,
                                 const char *default_value);
```

Set the default value.

### `optix_option_set_const`

```c
void optix_option_set_const(struct optix_option *option,
                               const char *const_value);
```

Set the constant value for `STORE_CONST` actions.

### `optix_option_set_choices`

```c
void optix_option_set_choices(struct optix_option *option,
                                 const char **choices,
                                 size_t count);
```

Restrict to allowed choices (sets type to ENUM).

### `optix_option_set_required`

```c
void optix_option_set_required(struct optix_option *option,
                                  bool required);
```

Mark as required.

### `optix_option_set_metavar`

```c
void optix_option_set_metavar(struct optix_option *option,
                                 const char *metavar);
```

Set the metavar in help output.

### `optix_option_set_action`

```c
void optix_option_set_action(struct optix_option *option,
                                optix_action action);
```

Override the default action.

### `optix_option_set_callback`

```c
void optix_option_set_callback(struct optix_option *option,
                                  optix_callback_fn callback,
                                  void *data);
```

Set a callback function.

### `optix_option_set_validator`

```c
void optix_option_set_validator(struct optix_option *option,
                                   optix_validate_fn validator);
```

Set a custom validator.

## Example

```c
struct optix_option *opt = optix_add_option(
    parser, 'o', "output", OPTIX_NARGS_1,
    OPTIX_TYPE_STRING, "Output file", "output");

optix_option_set_default(opt, "a.out");
optix_option_set_required(opt, true);
optix_option_set_metavar(opt, "FILE");
```
