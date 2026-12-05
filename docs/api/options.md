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
