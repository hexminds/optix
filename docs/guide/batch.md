---
title: "Batch Registration"
description: "Register multiple options at once from an array of definitions"
---

# Batch Registration

Batch registration lets you register multiple options at once from an array of definitions, reducing repetitive `optix_add_option()` calls.

## Example

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "Batch-registered CLI");

    // Define options in an array
    optix_option_def defs[] = {
        { 'v', "verbose",  NULL, "Verbose output",      NULL,  NULL,
          OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_STORE, false },
        { 'o', "output",   NULL, "Output file",         "FILE", NULL,
          OPTIX_NARGS_1, OPTIX_TYPE_STRING, OPTIX_STORE, false },
        { 'n', "count",    NULL, "Repeat count",        "NUM",  "1",
          OPTIX_NARGS_1, OPTIX_TYPE_INT, OPTIX_STORE, false },
        { 'd', "debug",    NULL, "Debug mode",          NULL,  NULL,
          OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_STORE, false },
        { 'h', "help",     NULL, "Show help",           NULL,  NULL,
          OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_HELP, false },
    };

    // Register all at once
    optix_add_options_batch(parser, defs, sizeof(defs) / sizeof(defs[0]));

    struct optix_result *result = optix_parse(parser, argc, argv);
    // ... use results ...
    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Option Definition Structure

```c
typedef struct optix_option_def {
    char short_name;        // Short flag character, or 0
    const char *long_name;  // Long name without "--" prefix
    const char *dest;       // Destination key in result namespace
    const char *help;       // Help text
    const char *metavar;    // Metavar for help output
    const char *default_value; // Default value string
    optix_nargs nargs;   // Number of arguments
    optix_type type;     // Value type
    optix_action action; // Action to perform
    bool required;          // Whether option is required
} optix_option_def;
```

## API

```c
int optix_add_options_batch(struct optix *parser,
                                const optix_option_def *defs,
                                size_t count);
```

| Parameter | Description |
|-----------|-------------|
| `parser` | The parser to add options to |
| `defs` | Array of option definitions |
| `count` | Number of definitions in the array |

Returns `0` on success, `-1` on failure.

## Notes

- Each definition must have at least one of `short_name` or `long_name` set
- Options added via batch registration can be further configured with individual `optix_option_set_*()` calls
- On failure, options already registered in the batch remain registered
