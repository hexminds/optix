---
title: "Lazy Defaults"
description: "Compute default values on demand at parse time instead of declaring static defaults"
---

# Lazy Defaults

Lazy defaults allow you to compute default values on demand at parse time, rather than specifying static defaults upfront. This is useful when the default depends on runtime state like environment variables, the current directory, or other options.

## How It Works

When an option is not provided on the command line, the lazy default function is called to compute the value. The function receives user data (set at registration time) and returns a string that is used as the option's value.

## Example

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

// Lazy default that reads from an environment variable
static const char *env_default(void *user_data) {
    const char *env_name = (const char *)user_data;
    const char *val = getenv(env_name);
    return val ? val : "unknown";
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "App with lazy defaults");

    struct optix_option *opt = optix_add_option(
        parser, 'o', "output", OPTIX_NARGS_1,
        OPTIX_TYPE_STRING, "Output file", "output");

    // Set lazy default: falls back to OUTPUT_FILE env var
    optix_option_set_lazy_default(opt, env_default, "OUTPUT_FILE");

    struct optix_result *result = optix_parse(parser, argc, argv);

    // If --output was not given, the lazy function was called
    const char *output = optix_get_string(result, "output");
    printf("Output: %s\n", output ? output : "(none)");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Behavior

- Lazy defaults are evaluated **after** parsing, during the apply_defaults phase
- If an option was explicitly set on the command line, the lazy function is **not** called
- If both a static default and a lazy default are set, the lazy default takes precedence
- A config-file value outranks a lazy default; the full order is command line, environment, config file, lazy default, declared default (ADR-0006)
- Setting `fn` to `NULL` clears the lazy default

## API

```c
void optix_option_set_lazy_default(struct optix_option *option,
                                      optix_lazy_default_fn fn,
                                      void *user_data);
```

| Parameter | Description |
|-----------|-------------|
| `option` | The option to configure |
| `fn` | The lazy default function, or `NULL` to clear |
| `user_data` | Opaque pointer passed to `fn` on each invocation |

The lazy default function signature is:

```c
typedef const char *(*optix_lazy_default_fn)(void *user_data);
```
