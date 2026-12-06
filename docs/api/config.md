---
title: "Config API"
description: "Configuration file and environment variable support."
---

# Config API

Configuration file and environment variable support.

## Functions

### `optix_set_env_prefix`

```c
void optix_set_env_prefix(struct optix *parser, const char *prefix);
```

Set the environment variable prefix. When set, the parser checks for environment variables named `PREFIX_OPTIONNAME` for options not on the command line.

**Example:** With prefix "MYAPP" and option `--output-file`, the parser checks `MYAPP_OUTPUT_FILE`.

### `optix_option_set_env`

```c
void optix_option_set_env(struct optix_option *option,
                             const char *env_var);
```

Set a specific environment variable for an option (overrides prefix-based naming).

### `optix_load_config`

```c
optix_error_code optix_load_config(struct optix *parser,
                                         const char *filename);
```

Load option values from a configuration file.

**Supported formats:**
- Lines starting with `#` are comments
- `option = value` sets option values
- Sections `[section]` are ignored
- Boolean options: `option = true` or `option = false`

## Precedence Order

1. **Command-line arguments** (highest)
2. **Environment variables**
3. **Configuration files**
4. **Lazy defaults**
5. **Declared defaults** (lowest)

A configuration-file value outranks a lazy default: what the operator persisted is a decision, while a lazy default is a fallback the code computes when nothing else is known (ADR-0006). Loading a config file also leaves `default_value` untouched, so help, the man page, and `--json` keep reporting the declared default.

## Example

```c
#include <optix/optix.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "Application");

    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose mode", "verbose");
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Count", "count");

    /* Set environment prefix */
    optix_set_env_prefix(parser, "MYAPP");

    /* Load config file */
    optix_load_config(parser, ".myapp.conf");

    /* Parse command line (overrides env and config) */
    struct optix_result *result = optix_parse(parser, argc, argv);

    /* Access values */
    const char *output = optix_get_string(result, "output");
    bool verbose = optix_get_bool(result, "verbose");
    int count = optix_get_int(result, "count");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Environment Variable Naming

The environment variable name is derived by:
1. Converting the option name to uppercase
2. Replacing hyphens with underscores
3. Prepending the prefix

| Option | Prefix | Environment Variable |
|--------|--------|---------------------|
| `--output-file` | `MYAPP` | `MYAPP_OUTPUT_FILE` |
| `--verbose` | `MYAPP` | `MYAPP_VERBOSE` |
| `-o` | `MYAPP` | (uses long name if available) |

## Notes

- Config file values have lower precedence than command-line arguments
- If the config file doesn't exist, `optix_load_config` returns an error
- Environment variables override config file values
- The env prefix is copied internally
