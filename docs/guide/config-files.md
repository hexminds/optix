---
title: "Config Files"
description: "Loading arguments from JSON, INI, YAML, and TOML config files"
---

# Config Files

optix supports loading option values from configuration files, providing a convenient way to set defaults without command-line flags.

## Overview

Configuration files allow users to persist commonly-used options. The precedence order is:

1. **Command-line arguments** (highest priority)
2. **Environment variables**
3. **Configuration files**
4. **Lazy defaults**
5. **Declared defaults** (lowest priority)

A configuration-file value outranks a lazy default, because a persisted value is a decision while a lazy default is a fallback the code computes (ADR-0006).

## Loading Config Files

```c
optix_error_code err = optix_load_config(parser, "config.ini");
if (err != OPTIX_OK) {
    fprintf(stderr, "Failed to load config: %s\n", optix_error_string(err));
}
```

## Supported Formats

### INI Format

```ini
# This is a comment
[general]
verbose = true
output = result.txt
count = 42

[advanced]
log-level = debug
timeout = 30
```

### Key-Value Format

```
# Lines starting with # are comments
verbose = true
output = result.txt
count = 42
log-level = debug
```

### Boolean Values

Boolean options accept:

- `true`, `false`
- `yes`, `no`
- `on`, `off`
- `1`, `0`

## Example

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "Application with config");

    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose mode", "verbose");
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Repeat count", "count");

    /* Load config file (before parsing) */
    optix_load_config(parser, ".myapp.conf");

    /* Parse command line (overrides config file values) */
    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    const char *output = optix_get_string(result, "output");
    bool verbose = optix_get_bool(result, "verbose");
    int count = optix_get_int(result, "count");

    printf("Output: %s\n", output ? output : "(none)");
    printf("Verbose: %s\n", verbose ? "yes" : "no");
    printf("Count: %d\n", count);

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Config File Search

optix does not automatically search for config files. You should implement the search pattern appropriate for your application:

```c
void load_config(struct optix *parser) {
    /* Check current directory */
    if (optix_load_config(parser, ".myapp.conf") == OPTIX_OK) {
        return;
    }

    /* Check home directory */
    const char *home = getenv("HOME");
    if (home) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/.myapp.conf", home);
        optix_load_config(parser, path);
    }
}
```

## Notes

- A config-file value is used when the option is not given on the command line; it does not mark the option as given
- Command-line arguments always override config file values
- Environment variables (when configured) override config file values
- A config file value overrides a lazy default and a declared default
- Loading a config file leaves the declared default intact, so `--json` and the man page still report it
- If the config file doesn't exist, `optix_load_config` returns an error (which you can safely ignore)
