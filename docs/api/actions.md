---
title: "Actions API"
description: "Option actions determine how parsed values are stored or what side effects occur."
---

# Actions API

Option actions determine how parsed values are stored or what side effects occur.

## Available Actions

| Action | Description |
|--------|-------------|
| `OPTIX_STORE` | Store the value (default) |
| `OPTIX_STORE_CONST` | Store a constant value |
| `OPTIX_STORE_TRUE` | Store `true` (flag) |
| `OPTIX_STORE_FALSE` | Store `false` (flag) |
| `OPTIX_APPEND` | Append value to a list |
| `OPTIX_COUNT` | Increment a counter |
| `OPTIX_HELP` | Reserved; prints nothing and continues parsing |
| `OPTIX_VERSION` | Prints the version and continues parsing |
| `OPTIX_EXTEND` | Extend list with multiple values |

> **Note**: `OPTIX_HELP` and `OPTIX_VERSION` do not exit. See [Current limitations](../guide/usage-guide.md#_30-current-limitations).

## Usage

### Store (Default)

```c
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "output");
```

### Store True / Store False

```c
/* --verbose sets verbose to true */
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose output", "verbose");

/* --no-color sets color to false */
optix_add_option(parser, 0, "no-color", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Disable color", "color");
optix_option_set_action(/* ... */, OPTIX_STORE_FALSE);
```

### Store Const

```c
struct optix_option *opt = optix_add_option(
    parser, 0, "mode", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
    "Special mode", "mode");
optix_option_set_action(opt, OPTIX_STORE_CONST);
optix_option_set_const(opt, "special");
```

### Append

```c
optix_add_option(parser, 'I', "include", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Include path", "includes");
optix_option_set_action(/* ... */, OPTIX_APPEND);

/* -I foo -I bar → includes = ["foo", "bar"] */
```

### Count

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbosity level", "verbose");
optix_option_set_action(/* ... */, OPTIX_COUNT);

/* -v → 1, -vv → 2, -vvv → 3 */
```

### Extend

```c
optix_add_option(parser, 'e', "exclude", OPTIX_NARGS_STAR,
                    OPTIX_TYPE_STRING, "Exclude patterns", "excludes");
optix_option_set_action(/* ... */, OPTIX_EXTEND);

/* --exclude foo bar baz → excludes = ["foo", "bar", "baz"] */
```

### Help / Version

```c
optix_add_option(parser, 'h', "help", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Show help", NULL);
optix_option_set_action(/* ... */, OPTIX_HELP);

optix_add_option(parser, 'V', "version", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Show version", NULL);
optix_option_set_action(/* ... */, OPTIX_VERSION);
```
