---
title: "Batch Registration API Reference"
description: "Register multiple options at once from an array of definitions."
---

# Batch Registration API Reference

Register multiple options at once from an array of definitions.

## Functions

### `optix_add_options_batch`

```c
int optix_add_options_batch(struct optix *parser,
                                const optix_option_def *defs,
                                size_t count);
```

Register multiple options at once. Returns 0 on success, -1 on failure.

## Structures

### `optix_option_def`

```c
typedef struct optix_option_def {
    char short_name;          // Short flag character, or 0
    const char *long_name;    // Long name without "--" prefix
    const char *dest;         // Destination key in result namespace
    const char *help;         // Help text
    const char *metavar;      // Metavar for help output
    const char *default_value; // Default value string
    optix_nargs nargs;     // Number of arguments
    optix_type type;       // Value type
    optix_action action;   // Action to perform
    bool required;            // Whether option is required
} optix_option_def;
```
