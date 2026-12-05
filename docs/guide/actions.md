---
title: Actions
description: Custom actions for options
---

# Actions

Actions let you customize what happens when an option is encountered during parsing.

## Built-in Actions

### Store (Default)

The default action stores the value:

```c
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "FILE");
// Stores the value provided
```

### Store True

Sets the flag to true when encountered:

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);
// Sets verbose to 1 when -v is used
```

### Store False

Sets the flag to false when encountered:

```c
optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Quiet mode", NULL);
// Use with custom logic to set verbose to 0
```

### Count

Increments a counter each time the option is used:

```c
// For repeated flags like -vvv
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Increase verbosity", NULL);
// -v = 1, -vv = 2, -vvv = 3
```

## Custom Actions

### Append Action

Collect multiple values into a list:

```c
optix_add_option(parser, 'I', "include", OPTIX_NARGS_STAR,
                    OPTIX_TYPE_STRING, "Include paths", "PATH");

// Usage: prog -I path1 -I path2 -I path3
// Result: include = ["path1", "path2", "path3"]
```

### Const Action

Use a constant value when the option is present:

```c
optix_add_option(parser, 'd', "debug", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Debug mode", NULL);
// Sets a constant value when -d is used
```

## Example: Verbosity Levels

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("app", "Application with verbosity");

    /* -v can be used multiple times */
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Increase verbosity (use multiple times)", NULL);

    optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Quiet mode", NULL);

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return 0;
    }

    int verbosity = optix_get_int(result, "verbose");
    int quiet = optix_get_bool(result, "quiet");

    if (quiet) {
        verbosity = 0;
    }

    if (verbosity >= 3) {
        printf("DEBUG: Very detailed output\n");
    }
    if (verbosity >= 2) {
        printf("INFO: Detailed output\n");
    }
    if (verbosity >= 1) {
        printf("INFO: Basic output\n");
    }

    printf("Verbosity level: %d\n", verbosity);

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Next Steps

- [Validators](./validators) - Custom validation logic
- [Groups](./groups) - Grouping related arguments
- [API: Actions](../api/actions) - Complete API reference
